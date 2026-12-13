//
// common.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// written-by: Kehinde Adeoso
//

#pragma once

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
	CHECKSUM_FAILED, /* The header checksum failed */
	HEADER_READ_FAILED, /* The header could not be read */
};

inline void raiseNotImplemented() {
	// TODO: I'm not sure what this function should do, so it and the caller are no-ops for now
}