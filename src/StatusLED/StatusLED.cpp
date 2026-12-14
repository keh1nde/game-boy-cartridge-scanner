//
// data-hal.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the data pin abstraction layer
//
// Implemented by Kehinde Adeoso
//

#include "../../include/status-leds/StatusLED.h"

#include <Arduino.h>



namespace {
	LED Inactive_LED = A0; // Corresponds to the Inactive LED
	LED Active_LED = A1; // Corresponds to the Active LED
	LED Error_LED = A2; // Corresponds to the Error LED
}


void StatusLED::initialize() {
	pinMode(Active_LED, OUTPUT);
	pinMode(Inactive_LED,OUTPUT);
	pinMode(Error_LED,OUTPUT);

	playPattern(LED_CTRL::SYSTEM_STARTUP);
}

Status StatusLED::playPattern(const LED_CTRL pattern) {
	digitalWrite(Inactive_LED, LOW);
	digitalWrite(Active_LED, LOW);
	digitalWrite(Error_LED, LOW);
	switch (pattern) {
		case LED_CTRL::RESET_LEDS:
			digitalWrite(Inactive_LED, LOW);
			digitalWrite(Active_LED, LOW);
			digitalWrite(Error_LED, LOW);
			break;
		case LED_CTRL::SYSTEM_ACTIVE:
			digitalWrite(Inactive_LED, LOW);
			digitalWrite(Active_LED, HIGH);
			digitalWrite(Error_LED, LOW);
			break;
		case LED_CTRL::SYSTEM_INACTIVE:
			digitalWrite(Active_LED, LOW);
			digitalWrite(Inactive_LED, HIGH);
			digitalWrite(Error_LED, LOW);

			break;
		case LED_CTRL::SYSTEM_ERROR:
			digitalWrite(Active_LED, LOW);
			digitalWrite(Inactive_LED, LOW);
			digitalWrite(Error_LED, HIGH);
			break;
		case LED_CTRL::SYSTEM_STARTUP:
			digitalWrite(Inactive_LED, HIGH); delay(100);
			digitalWrite(Inactive_LED, LOW); delay(100);

			digitalWrite(Active_LED, HIGH); delay(100);
			digitalWrite(Active_LED, LOW); delay(100);

			digitalWrite(Error_LED, HIGH); delay(100);
			digitalWrite(Error_LED, LOW); delay(100);

			digitalWrite(Active_LED, HIGH); delay(100);
			digitalWrite(Active_LED, LOW); delay(100);

			digitalWrite(Inactive_LED, HIGH); delay(100);
			digitalWrite(Inactive_LED, LOW); delay(100);
			break;
		default:
			return Status::InvalidArgument;
	}

	return Status::OK;
}