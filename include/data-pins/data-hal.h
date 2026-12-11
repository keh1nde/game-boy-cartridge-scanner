//
// data-hal.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the data pin abstraction layer
//
// Implemented by Kehinde Adeoso
//

#pragma once

#include <Arduino.h>
#include "../common/common.h"

// Port D: D2 to D7 = bits 2 to 7. D0 and D1 are used for TX/RX and should not be set.
// Port B: D8 to D9 = bits 0 to 1. D10 to D13 are reserved for SPI

enum class Direction : uint8_t {
	Input = INPUT_PULLUP, // aka INPUT_PULLUP
	Output = OUTPUT
};

namespace DataPins {
	void initialize();

	void setDirection(Direction dir);

	void setRead();

	void setWrite();

	uint8_t readByte();

	void writeByte(uint8_t val);
}
