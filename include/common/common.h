//
// common.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// written-by: Kehinde Adeoso
//

#pragma once
#include <HardwareSerial.h>
#include <stdint.h>

/**
 * Various statuses for use within the system. Used for status reporing.
 */
enum class Status : uint8_t {
	// General functions
	OK, /* The operation is successful. */
	InvalidControl, /* An invalid control sequence was passed to the function (e.g. WR = 0 && RD = 0) */
	InvalidArgument, /* An invalid argument was passed to the function (e.g. an address that is out of bounds) */
	InvalidPattern, /* to be done*/

	// Cartridge related functions
	NO_CARTRIDGE, /* No cartridge found. Used by cartridge related functions if the header checksum fails */
	VERIFY_FAILED, /* Either the header checksum or the cartridge checksum failed */
	NOT_SUPPORTED, /* There is no MBC handler for the inserted cartridge */
};

inline void raiseNotImplemented() {
	// TODO: I'm not sure what this function should do, so it and the caller are no-ops for now
}

// Control variations (/WR, /RD, /CS, /RES, PHI)
uint8_t idle_ctrl = 0b11110111; // Clear all control bits
uint8_t save_idle_ctrl = 0b11010111;

uint8_t write_ctrl = 0b01110111; // Assert Write control
uint8_t read_ctrl = 0b10110111; // Assert Read control
uint8_t cs_ctrl = 0b11010111; // Assert CS control
uint8_t res_ctrl = 0b11100111; // Assert Reset

uint8_t save_write_ctrl = 0b01010111;
uint8_t save_read_ctrl = 0b10010111;