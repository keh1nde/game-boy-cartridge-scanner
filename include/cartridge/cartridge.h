//
// cartridge.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function signatures for the bus abstraction layer
//
// Implemented by Kehinde Adeoso
//

#pragma once
#include "common/common.h"

enum class saveRAMSetting: uint8_t {
	ENABLED, // Enable Save RAM
	DISABLED, // Disable Save RAM
};


namespace Cartridge {
	/**
	 * Registers a newly inserted cartridge by reading and verifying its header and contents.
	 *
	 * @returns Ok if the cartridge is successfully read;
	 * NO_CARTRIDGE if the header checksum fails; VERIFY_FAILED if the global checksum fails.
	 */
	Status registerCartridge();

	/**
	 * Verify the cartridge by reading and checking its cartridge. Used for verifying the insertion of a cartridge
	 * before handling data.
	 *
	 *
	 * @param cart_header The header for the inserted cartridge. Read at the function call.
	 * @return OK if the cartridge is verified successfully; NO_CARTRIDGE if the header checksum fails; VERIFY_FAILED if
	 * the global checksum fails.
	 */
	// Status verifyCartridge();

	/**
	 * Streams a dump of the cartridge to the client in chunks; the client collects the data into its own buffer
	 * and turns it into a .gb or .gbc file.
	 *
	 * @return OK if successful; NO_CARTRIDGE if the header checksum fails; VERIFY_FAILED if the global checksum fails;
	 * NOT_SUPPORTED if there is no mapper for the current cartridge.
	 */
	Status dumpROM();

	/**
	 *
	 * @param setting The requested saveRAM setting; either ENABLED or DISABLED
	 * @return
	 */
	Status setSaveRAM(saveRAMSetting setting);

	/**
	 * Read the cartridge header (0x0100-0x014F) and check its checksum
	 *
	 * @param header_out Receives the 80 header bytes. Must hold at least 80 bytes
	 * @param checksum_valid Set to true if the header checksum matches
	 * @return OK if the header was read (even if the checksum failed); HEADER_READ_FAILED if it could not be read
	 */
	Status getHeader(uint8_t *header_out, bool &checksum_valid);

	/**
	 * Read bytes from a ROM bank. Selects the bank with the handler for the cartridge's mapper
	 * (ROM only, MBC1, MBC2, MBC3 or MBC5). Reads the header first if no cartridge is registered.
	 *
	 * @param bank The ROM bank (0 to the number of banks in the header - 1)
	 * @param offset The offset inside the bank (0x0000-0x3FFF)
	 * @param data_out Receives the bytes. Must hold at least length bytes
	 * @param length The number of bytes to read
	 * @return OK if successful; NOT_SUPPORTED if there is no handler for the mapper; InvalidArgument if the bank
	 * doesn't exist or the read runs past the bank; the registerCartridge status if the header can't be verified
	 */
	Status readROM(uint16_t bank, uint16_t offset, uint8_t *data_out, uint16_t length);

	/**
	 * Read bytes from save RAM. Not implemented yet.
	 *
	 * @return NOT_SUPPORTED
	 */
	Status readSave(uint8_t bank, uint16_t offset, uint8_t *data_out, uint16_t length);

	/**
	 * Write bytes to save RAM. Not implemented yet.
	 *
	 * @return NOT_SUPPORTED
	 */
	Status writeSave(uint8_t bank, uint16_t offset, const uint8_t *data, uint8_t length);

	/**
	 * Put the cartridge in a safe state before unplugging: turns save RAM off
	 * The bus is already idle with the data pins as inputs after every operation
	 *
	 * @return OK
	 */
	Status safeState();
}