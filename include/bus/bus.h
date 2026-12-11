//
// bus.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the bus abstraction layer
//
// Implemented by Kehinde Adeoso
//
#pragma once
#include "common/common.h"

namespace Bus {
	/**
	 * Read ROM data from the cartridge
	 *
	 * @param addr The address being read from. Must be between 0x0000-0x7FFF
	 * @param value The value stored within the cartridge
	 * @return OK if the operation is successful, InvalidArgument if the address requested isn't valid.
	 */
	Status readROM(uint16_t addr, uint8_t &value);

	/**
	 * Write a value to the cartridge's MBC
	 *
	 * @param addr The address being written to. Must be between 0x0000-0x7FFF
	 * @param value The value being written into memory
	 * @return OK if the operation is successful, InvalidArgument if the address requested isn't valid.
	 */
	Status writeMBC(uint16_t addr, uint8_t value);

	/**
	 * Read a value from saveRAM
	 *
	 * @param addr The address being read from. Must be between 0xA000-0xBFFF
	 * @param value The value read from the address
	 * @return OK if successful, InvalidArgument if the address requested isn't valid.
	 */
	Status readSaveRAM(uint16_t addr, uint8_t &value);

	/**
	 * Write a value to saveRAM
	 *
	 * @param addr The address being read from. Must be between 0xA000-0xBFFF
	 * @param value The value being written to the address.
	 * @return OK if successful, InvalidArgument if the address requested isn't valid.
	 */
	Status writeSaveRAM(uint16_t addr, uint8_t value);

}
