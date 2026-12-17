//
// protocol.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function signatures for the protocol layer
//
// Implemented by Kehinde Adeoso
//

#pragma once
#include <stdint.h>

enum class Command : uint8_t {
	PING = 0x01,
	GET_HEADER = 0x02,
	READ_ROM = 0x03,
	READ_SAVE = 0x04,
	WRITE_SAVE = 0x05,
	SAFE_STATE = 0x06,
};

enum class WireStatus : uint8_t {
	OK = 0x00,
	BAD_FRAME = 0x01,
	UNKNOWN_COMMAND = 0x02,
	BAD_ARGUMENTS = 0x03,
	NO_CARTRIDGE = 0x04,
	NO_SAVE_RAM = 0x05,
	OUT_OF_RANGE = 0x06,
	VERIFY_FAILED = 0x07,
	NOT_SUPPORTED = 0x08,
	CHECKSUM_FAILED = 0x09,
	HEADER_READ_FAILED = 0x0A,

};

namespace Protocol {
	void initialize();

	void process();

	uint16_t crc16(const uint8_t *data, uint16_t length, uint16_t crc = 0xFFFF);
}