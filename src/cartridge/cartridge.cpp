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