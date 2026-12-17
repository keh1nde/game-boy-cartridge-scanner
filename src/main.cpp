//
// Created by Kehinde Adeoso on 11/7/26.
//


#include <Arduino.h>

#include "cartridge/cartridge.h"
#include "data-pins/data-hal.h"
#include "status-leds/StatusLED.h"
#include "shiftregisters/shiftregisters.h"
#include "protocol/protocol.h"

static int  setting = 0;
static bool needsSend = true;   // send once at startup

void sendCurrent() {
	static const uint32_t patterns[] = { 0xABAB, 0xBABA, 0xDEAD};

	StatusLED::playPattern(LED_CTRL::SYSTEM_ACTIVE);
	Serial.print("Now sending 0x");
	Serial.print(patterns[setting], HEX);
	Serial.println(" out to SRs");
	ShiftRegister::sendTransmission(0, patterns[setting]);
	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
}

namespace {
	// The client sends a dump as many commands in a row. The Active LED stays on until no command
	// has arrived for this long, so it doesn't flicker (or briefly show Inactive) between chunks.
	constexpr unsigned long active_hold_ms = 500;

	bool isActive = false;
	unsigned long lastCommandTime = 0;
}

void setup() {
	Serial.begin(115200);
	StatusLED::initialize(); // Also plays the startup pattern
	ShiftRegister::initialize();
	DataPins::setDirection(Direction::Input);

	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
}

void loop() {
	if (Serial.available()) {
		if (!isActive) {
			StatusLED::playPattern(LED_CTRL::SYSTEM_ACTIVE);
			isActive = true;
		}

		Protocol::process();
		lastCommandTime = millis();
	}

	if (isActive && millis() - lastCommandTime > active_hold_ms) {
		StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
		isActive = false;
	}
}
