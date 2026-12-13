//
// Created by Kehinde Adeoso on 11/7/26.
//


#include <Arduino.h>

#include "status-leds/StatusLED.h"
#include "shiftregisters/shiftregisters.h"

void setup() {
	Serial.begin(115200);
	Serial.println("Program started\n");

	StatusLED::initialize();
	StatusLED::playPattern(LED_CTRL::SYSTEM_STARTUP);
	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
	Serial.println("StatusLEDs set InActive\n");

	delay(1000);

	StatusLED::playPattern(LED_CTRL::SYSTEM_ACTIVE);
	Serial.println("StatusLEDs set Active\n");

	delay(1000);

	StatusLED::playPattern(LED_CTRL::SYSTEM_ERROR);
	Serial.println("StatusLEDs set Error\n");

	delay(1000);

	StatusLED::playPattern(LED_CTRL::RESET_LEDS);
	Serial.println("StatusLEDs set Reset\n");

	delay(1000);

	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
	Serial.println("StatusLEDs set Inactive\n");

	delay(1000);

	Serial.println("Program OK\n");


}

void loop() {

}