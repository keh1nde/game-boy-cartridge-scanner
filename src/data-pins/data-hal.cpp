//
// data-hal.cpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the data pin abstraction layer
//
// Implemented by Kehinde Adeoso
//

#include "data-pins/data-hal.h"

#if defined(__AVR_ATmega328P__)
	// Uno R3 (ATmega328P) register code
constexpr uint8_t PORTD_MASK = 0xFC; // (0b11111100; D2 to D7 for Data bits 2-7; D0 and D1 are left unaltered)
constexpr uint8_t PORTB_MASK = 0x03; // (0b00000011; D8-D9 for Data bits 0-1)

namespace DataPins {
	void setRead() {
		DDRD &= ~PORTD_MASK;
		DDRB &= ~PORTB_MASK;
		PORTD |= PORTD_MASK;
		PORTB |= PORTB_MASK;
	}

	void setWrite() {
		DDRD |= PORTD_MASK;
		DDRB |= PORTB_MASK;
	}

	// Read combined 8-bit value (D8=bit 0, D9=bit 1, D2-D7=bits 2-7)
	uint8_t readByte() {
		return (PIND & PORTD_MASK) | (PINB & PORTB_MASK);
	}

	// Write 8-bit value to bus pins without disturbing other pins on Port D or B
	void writeByte(const uint8_t val) {
		PORTD = (PORTD & ~PORTD_MASK) | (val & PORTD_MASK);
		PORTB = (PORTB & ~PORTB_MASK) | (val & PORTB_MASK);
	}

	void setDirection(const Direction dir) {
		switch (dir) {
			case Direction::Input:
				setRead();
				break;
			case Direction::Output:
				setWrite();
				break;
		}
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