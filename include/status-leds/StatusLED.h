//
//
// StatusLED.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the Status LED abstraction layer
//
// Implemented by Kehinde Adeoso
//

#pragma once
#include <pins_arduino.h>
#include <stdint.h>
#include "common/common.h"

using LED = uint8_t;

namespace StatusLED {
	LED Active_LED = A0; // Corresponds to the Active LED
	LED Inactive_LED = A1; // Corresponds to the Inactive LED
	LED Error_LED = A2; // Corresponds to the Error LED

	void initialize();

	Status playPattern(uint8_t pattern);

	void on(LED led);

	void off(LED led);
}