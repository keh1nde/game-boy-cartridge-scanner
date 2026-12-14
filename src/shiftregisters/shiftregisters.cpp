//
// shift-registers.cpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the shift registers
//
// Implemented by Kehinde Adeoso
//


#include "shiftregisters/shiftregisters.h"
#include "Arduino.h"
#include "SPI.h"

namespace {
	// The word currently loaded onto the shift registers
	uint32_t currentWord = 0;
	uint32_t previousWord = 0;

	uint8_t shiftRegisterOut = 11; // D11 == COPI
	uint8_t OE_CTRL = A4;
	uint8_t LATCH = A3;
	uint32_t SR_MAXIMUM_CLOCK = 25000000;
}

void ShiftRegister::initialize() {
	// initialize the LEDs, and run a test pattern
	// TODO: Insert the LED handler when ready

	// Set Latch to OUTPUT
	pinMode(LATCH, OUTPUT);

	// Set the /OE pin HIGH
	digitalWrite(OE_CTRL, HIGH);

	// Set /OE pin to OUTPUT
	pinMode(OE_CTRL, OUTPUT);
	// Initialize SPI
	SPI.begin();

	// Shift the idle word
	SPI.beginTransaction(SPISettings(
		1000000,
		MSBFIRST,
		SPI_MODE0)); // TODO: check SPI_MODE0 definition

	const uint8_t high_address = 0;
	const uint8_t low_address = 0;
	const uint8_t control = 0b11110111; // 0b11110111

	SPI.transfer(high_address);
	SPI.transfer(low_address);
	SPI.transfer(control);

	digitalWrite(LATCH, HIGH);
	digitalWrite(LATCH, LOW);

	SPI.endTransaction();

	// Set /OE low
	digitalWrite(OE_CTRL, LOW);

	// Print out
	if (Serial.available()) Serial.println(F("ShiftRegister initialized"));
}

Status ShiftRegister::sendTransmission(const uint16_t address, const uint8_t control) {
	// Note the control bit layout before starting implementation
	// The bit order is MSB-first
	// Address = 0000000000000000 + Control = 11110111 (/WR, /RD, /CS, /RES, PHI)


	// Check control word. If /RD and /WR are driven low, return INVALID_CONTROL
	const int write_bit = (control >> 7) & 1;
	const int read_bit = (control >> 6) & 1;
	const int chip_bit = (control >> 5) & 1;
	const int reset_bit = (control >> 4) & 1;

	if (!write_bit && !read_bit) return Status::InvalidControl;

	const uint8_t hi = address >> 8;
	const uint8_t lo = address & 0xff;

	SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
	SPI.transfer(hi);
	SPI.transfer(lo);
	SPI.transfer(control);
	SPI.endTransaction();

	// latch
	digitalWrite(LATCH, HIGH);
	digitalWrite(LATCH, LOW);

	// Return OK
	return Status::OK;
}