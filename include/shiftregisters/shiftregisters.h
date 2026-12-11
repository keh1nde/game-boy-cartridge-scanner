//
// shift-registers.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function signatures for the shift registers
//
// Implemented by Kehinde Adeoso
//

#pragma once

#include <pins_arduino.h>

#include "shiftregisters.h"
#include "../common/common.h"

// The word currently loaded onto the shift registers
uint32_t currentWord = 0;
uint32_t previousWord = 0;

uint8_t shiftRegisterOut = 11; // D11 == COPI
uint8_t OE_CTRL = A5;
uint8_t LATCH = A4;
uint32_t SR_MAXIMUM_CLOCK = 25000000;




namespace ShiftRegister {
	/**
	 * Initialize the Shift Registers
	 */
	void initialize();

	/**
	 * Combines and address and a control word into a 24-bit word for transmission
	 *
	 * @param address The target address
	 * @param control The control bits for the Game Boy Cartridge
	 * @word The variable that will store the 24-bit word
	 *
	 * @returns OK if successful. INVALID_CONTROL if an invalid control bit combination is entered.
	 */
	Status sendTransmission(uint16_t address, uint8_t control);

	/**
	 * Read the currently loaded word
	 *
	 * @return The 24-bit word currently stored on the shift registers
	 */
	uint32_t currentWord();
}

