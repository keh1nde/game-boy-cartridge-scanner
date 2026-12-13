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
	Status registerCartridge(); // May or may not need data_out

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
}