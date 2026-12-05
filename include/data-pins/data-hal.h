//
// data-hal.cpp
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

#if defined(__AVR_ATmega328P__)
	// Uno R3 (ATmega328P) register code
constexpr uint8_t PORTD_MASK = 0xFC; // (0b11111100; D2 to D7 for Data bits 2-7; D0 and D1 are left unaltered)
constexpr uint8_t PORTB_MASK = 0x03; // (0b00000011; D8-D9 for Data bits 0-1)

namespace DataPins {
	static void setRead() {
		DDRD &= ~PORTD_MASK;
		DDRB &= ~PORTB_MASK;
		PORTD |= PORTD_MASK;
		PORTB |= PORTB_MASK;
	}

	static void setWrite() {
		DDRD |= PORTD_MASK;
		DDRB |= PORTB_MASK;
	}

	// Read combined 8-bit value (D8=bit 0, D9=bit 1, D2-D7=bits 2-7)
	static uint8_t readByte() {
		return (PIND & PORTD_MASK) | (PINB & PORTB_MASK);
	}

	// Write 8-bit value to bus pins without disturbing other pins on Port D or B
	static void writeByte(const uint8_t val) {
		PORTD = (PORTD & ~PORTD_MASK) | (val & PORTD_MASK);
		PORTB = (PORTB & ~PORTB_MASK) | (val & PORTB_MASK);
	}
}

#elif defined(ARDUINO_ARCH_RENESAS_UNO) || defined(ARDUINO_UNOR4_MINIMA)
// Uno R4 (Renesas RA4M1) register code
// None of these functions will be implemented until MVP is completed
namespace DataPins {
	static void setRead() {
		raiseNotImplemented();
	}

	static void setWrite() {
		raiseNotImplemented();
	}

	// Read combined 8-bit value (D8=bit 0, D9=bit 1, D2-D7=bits 2-7)
	static uint8_t readByte() {
		raiseNotImplemented();
	}

	// Write 8-bit value to bus pins without disturbing other pins on Port D or B
	static void writeByte(const uint8_t val) {
		raiseNotImplemented();
	}
}
#else
#error "Unsupported board architecture"
#endif


enum class Direction : uint8_t {
	Input, // aka INPUT_PULLUP
	Output
};

namespace DataPins {
	void initialize();

	void setDirection(Direction dir);
}
