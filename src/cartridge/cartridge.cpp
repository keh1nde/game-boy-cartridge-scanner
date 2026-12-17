//
// cartridge.cpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function signatures for the cartridge abstraction layer
//
// Implemented by Kehinde Adeoso
//

#include "cartridge/cartridge.h"
#include "bus/bus.h"
#include "common/common.h"
#include "cartridge/cartridge.h"

#include "data-pins/data-hal.h"

namespace {
	bool isRegistered = false;
	constexpr uint16_t bank_size = 0x4000; // Size of one ROM bank (16 KB)
	uint8_t cartHeader[80]{};

	Status readHeader() {
		for (uint16_t i = 0; i < 80; i++) {
			const Status current = Bus::readROM(0x0100 + i, cartHeader[i]);
			if (current == Status::InvalidArgument) return Status::HEADER_READ_FAILED;
		}

		return Status::OK;
	}

	Status verifyHeader() {
		uint8_t checksum = 0;
		for (uint16_t offset = 0x0034; offset <= 0x004C; offset++) {
			checksum = checksum - cartHeader[offset] - 1;
		}

		if (checksum != cartHeader[0x014D - 0x0100]) return Status::CHECKSUM_FAILED;

		return Status::OK;
	}

	// MBC register addresses (Gekkio, GB: Complete Technical Reference, chapters 14, 15 and 18)
	constexpr uint16_t mbc1_bank1 = 0x2000; // Lower 5 bits of the bank number
	constexpr uint16_t mbc1_bank2 = 0x4000; // Upper 2 bits of the bank number
	constexpr uint16_t mbc1_mode = 0x6000;
	constexpr uint16_t mbc2_romb = 0x2100; // A8 must be 1 to select ROMB
	constexpr uint16_t mbc3_romb = 0x2000; // 7-bit bank number
	constexpr uint16_t mbc5_romb0 = 0x2000; // Lower 8 bits of the bank number
	constexpr uint16_t mbc5_romb1 = 0x3000; // Bit 8 of the bank number

	uint8_t cartridgeType() {
		return cartHeader[0x0147 - 0x0100];
	}

	bool isMBC1() {
		return cartridgeType() >= 0x01 && cartridgeType() <= 0x03;
	}

	/**
	 * Number of ROM banks, from the ROM size byte (0x0148). 0 if the size code is unknown.
	 */
	uint16_t bankCount() {
		const uint8_t size_code = cartHeader[0x0148 - 0x0100];
		if (size_code > 8) return 0;

		return 2 << size_code; // 32 KB (2 banks) << size_code
	}

	// Bank selection, one function per mapper. Each sets base to the address the bank is read from.

	void selectBankROMOnly(const uint16_t bank, uint16_t &base) {
		base = (bank == 0) ? 0x0000 : 0x4000; // Only banks 0 and 1 exist
	}

	void selectBankMBC1(const uint16_t bank, uint16_t &base) {
		// MODE 1 makes banks 0x20, 0x40 and 0x60 readable from 0x0000-0x3FFF (Listing 14.1).
		// MBC1 multicarts are not handled.
		Bus::writeMBC(mbc1_mode, 0x01);
		Bus::writeMBC(mbc1_bank1, bank & 0x1F);
		Bus::writeMBC(mbc1_bank2, bank >> 5);

		base = (bank & 0x1F) ? 0x4000 : 0x0000;
	}

	void resetMBC1() {
		// Back to MODE 0 so 0x0000-0x3FFF (and the header) shows bank 0 again
		Bus::writeMBC(mbc1_bank2, 0x00);
		Bus::writeMBC(mbc1_mode, 0x00);
	}

	void selectBankMBC2(const uint16_t bank, uint16_t &base) {
		Bus::writeMBC(mbc2_romb, bank); // Listing 15.2
		base = (bank == 0) ? 0x0000 : 0x4000; // Writing 0 selects bank 1, so bank 0 is read from 0x0000
	}

	void selectBankMBC3(const uint16_t bank, uint16_t &base) {
		Bus::writeMBC(mbc3_romb, bank); // Same zero adjustment as MBC2 (Pan Docs)
		base = (bank == 0) ? 0x0000 : 0x4000;
	}

	void selectBankMBC5(const uint16_t bank, uint16_t &base) {
		Bus::writeMBC(mbc5_romb0, bank & 0xFF);
		Bus::writeMBC(mbc5_romb1, bank >> 8);
		base = 0x4000; // MBC5 has no zero adjustment: every bank, including 0, can be read here
	}

	/**
	 * Select a ROM bank using the handler for the cartridge's mapper
	 *
	 * @param bank The bank to select
	 * @param base Set to the address the bank can be read from (0x0000 or 0x4000)
	 * @return OK; NOT_SUPPORTED if there is no handler for the cartridge type
	 */
	Status selectBank(const uint16_t bank, uint16_t &base) {
		switch (cartridgeType()) {
			case 0x00: // ROM ONLY
			case 0x08: // ROM+RAM
			case 0x09: // ROM+RAM+BATTERY
				selectBankROMOnly(bank, base);
				return Status::OK;
			case 0x01: // MBC1
			case 0x02: // MBC1+RAM
			case 0x03: // MBC1+RAM+BATTERY
				selectBankMBC1(bank, base);
				return Status::OK;
			case 0x05: // MBC2
			case 0x06: // MBC2+BATTERY
				selectBankMBC2(bank, base);
				return Status::OK;
			case 0x0F: // MBC3+TIMER+BATTERY
			case 0x10: // MBC3+TIMER+RAM+BATTERY
			case 0x11: // MBC3
			case 0x12: // MBC3+RAM
			case 0x13: // MBC3+RAM+BATTERY
				selectBankMBC3(bank, base);
				return Status::OK;
			case 0x19: // MBC5
			case 0x1A: // MBC5+RAM
			case 0x1B: // MBC5+RAM+BATTERY
			case 0x1C: // MBC5+RUMBLE
			case 0x1D: // MBC5+RUMBLE+RAM
			case 0x1E: // MBC5+RUMBLE+RAM+BATTERY
				selectBankMBC5(bank, base);
				return Status::OK;
			default:
				return Status::NOT_SUPPORTED; // No handler for this mapper yet
		}
	}
}

Status Cartridge::registerCartridge() {
	isRegistered = false;

	const Status stat = readHeader();
	if (stat != Status::OK) return stat;

	const Status res = verifyHeader();
	if (res != Status::OK) return res;

	isRegistered = true;
	return Status::OK;
}

Status Cartridge::setSaveRAM(const saveRAMSetting setting) {
	if (setting == saveRAMSetting::ENABLED) {
		Status res = readHeader();
		if (res != Status::OK) {
			return Status::HEADER_READ_FAILED;
		}

		res = verifyHeader();
		if (res != Status::OK) {
			isRegistered = false;
			return Status::CHECKSUM_FAILED;
		}

		Bus::writeMBC(0x0000, 0x0A); // Activate save RAM
		return Status::OK;
	}

	if (setting == saveRAMSetting::DISABLED) {
		Bus::writeMBC(0x0000, 0x00);
		return Status::OK;
	}

	return Status::InvalidArgument;
}

Status Cartridge::getHeader(uint8_t *header_out, bool &checksum_valid) {
	const Status res = registerCartridge(); // Reads the header into cartHeader and checks it
	if (res == Status::HEADER_READ_FAILED) return res;

	checksum_valid = (res == Status::OK);

	for (uint16_t i = 0; i < 80; i++) {
		header_out[i] = cartHeader[i];
	}

	return Status::OK;
}

Status Cartridge::readROM(const uint16_t bank, const uint16_t offset, uint8_t *data_out, const uint16_t length) {
	// The cartridge type and ROM size come from the header
	if (!isRegistered) {
		const Status res = registerCartridge();
		if (res != Status::OK) return res;
	}

	if (bank >= bankCount()) return Status::InvalidArgument;
	if (offset >= bank_size || length > bank_size - offset) return Status::InvalidArgument;

	uint16_t base = 0;
	const Status selected = selectBank(bank, base);
	if (selected != Status::OK) return selected;

	Status res = Status::OK;
	for (uint16_t i = 0; i < length; i++) {
		res = Bus::readROM(base + offset + i, data_out[i]);
		if (res != Status::OK) break;
	}

	if (isMBC1()) resetMBC1();

	return res;
}

Status Cartridge::readSave(const uint8_t bank, const uint16_t offset, uint8_t *data_out, const uint16_t length) {
	// TODO: implement save RAM reads
	return Status::NOT_SUPPORTED;
}

Status Cartridge::writeSave(const uint8_t bank, const uint16_t offset, const uint8_t *data, const uint8_t length) {
	// TODO: implement save RAM writes
	return Status::NOT_SUPPORTED;
}

Status Cartridge::safeState() {
	return setSaveRAM(saveRAMSetting::DISABLED);
}
