//
// data-hal.h
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the data pin abstraction layer
//
// Implemented by Kehinde Adeoso
//

#include "StatusLED.h"

#include <Arduino.h>

static void startPattern() {
	digitalWrite(A0, HIGH); delay(100);
	digitalWrite(A0, LOW); delay(100);

	digitalWrite(A1, HIGH); delay(100);
	digitalWrite(A1, LOW); delay(100);

	digitalWrite(A2, HIGH); delay(100);
	digitalWrite(A2, LOW); delay(100);
}


void StatusLED::initialize() {
	pinMode(Active_LED, OUTPUT);
	pinMode(Inactive_LED,OUTPUT);
	pinMode(Error_LED,OUTPUT);
}

// There's only one pattern though...
Status StatusLED::playPattern(const uint8_t pattern) {
	switch (pattern) {
		case 0:
			startPattern();
		default: return Status::InvalidArgument;
	}
}

void StatusLED::on(const LED led) {
	switch (led) {
		case Active_LED:
			digitalWrite(Active_LED, HIGH);
			break;
		case Inactive_LED:
			digitalWrite(Inactive_LED, HIGH);
			break;
		case Error_LED:
			digitalWrite(Error_LED, HIGH);
			break;
		default:
			break;
	}
}

void StatusLED::off(const LED led) {
	switch (led) {
		case Active_LED:
			digitalWrite(Active_LED, LOW);
			break;
		case Inactive_LED:
			digitalWrite(Inactive_LED, LOW);
			break;
		case Error_LED:
			digitalWrite(Error_LED, LOW);
			break;
		default:
			break;
	}
}