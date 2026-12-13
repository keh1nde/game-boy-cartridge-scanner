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

enum class LED_CTRL : uint8_t {
	RESET_LEDS = 0, /* All LEDs are deactivated; Used before using other settings */
	SYSTEM_ACTIVE = 1, /* The Active LED is activated; Set when a cartridge is active */
	SYSTEM_INACTIVE = 2, /* The Inactive LED is activated; Set when a cartridge is not active */
	SYSTEM_ERROR = 3, /* The Error LED is activated; Set when the system encounters an error */
	SYSTEM_STARTUP = 4, /* The System Startup LED is activated; Set when the StatusLEDs complete initialization */
};

namespace StatusLED {

	void initialize();

	Status playPattern(LED_CTRL pattern);
}