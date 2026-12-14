//
// Created by Kehinde Adeoso on 11/7/26.
//


#include <Arduino.h>

#include "cartridge/cartridge.h"
#include "data-pins/data-hal.h"
#include "status-leds/StatusLED.h"
#include "shiftregisters/shiftregisters.h"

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

void setup() {
	Serial.begin(115200);
	Serial.println("Program started\n");

	StatusLED::initialize();
	StatusLED::playPattern(LED_CTRL::SYSTEM_STARTUP);
	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
	Serial.println("StatusLEDs set InActive\n");

	delay(1000);

	StatusLED::playPattern(LED_CTRL::SYSTEM_INACTIVE);
	Serial.println("StatusLEDs set Inactive\n");

	ShiftRegister::initialize();
	Serial.println("ShiftRegister OK\n");

	DataPins::setDirection(Direction::Input);
	DataPins::writeByte(0x55);

	Serial.println("DataPins OK\n");

	Status result = Cartridge::registerCartridge();
	if (result == Status::HEADER_READ_FAILED) Serial.println("Header read failed");
	else if (result == Status::CHECKSUM_FAILED) Serial.println("Checksum failed; Cartridge OK");
	else if (result == Status::OK) Serial.println("Checksum succeeded; Cartridge OK");

	const uint8_t byte = DataPins::readByte();
	Serial.print(byte, HEX);

	Serial.println("Program OK\n");
	Serial.println("Press any button to move to the next line, or clear to clear the shift registers\n");


}

void loop() {

}