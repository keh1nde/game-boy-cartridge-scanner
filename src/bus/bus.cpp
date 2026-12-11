//
// bus.cpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function signatures for the bus abstraction layer
//
// Implemented by Kehinde Adeoso
//

#include "common/common.h"
#include "bus/bus.h"
#include "data-pins/data-hal.h"
#include "shiftregisters/shiftregisters.h"

Status Bus::readROM(const uint16_t addr, uint8_t &value) {
	if (addr < 0x0000 || addr > 0x7FFF) return Status::InvalidArgument;
	DataPins::setDirection(Direction::Input);

	// Control = 11110111 (/WR, /RD, /CS, /RES, PHI)
	ShiftRegister::sendTransmission(addr, read_ctrl);

	value = DataPins::readByte();

	ShiftRegister::sendTransmission(addr, read_ctrl);

	return Status::OK;
}

Status Bus::writeMBC(const uint16_t addr, const uint8_t value) {
	if (addr < 0x0000 || addr > 0x7FFF) return Status::InvalidArgument;

	DataPins::setDirection(Direction::Output);

	// Write byte
	DataPins::writeByte(value);

	// Load value onto cartridge first.
	ShiftRegister::sendTransmission(addr, idle_ctrl);

	// Assert write
	ShiftRegister::sendTransmission(addr, write_ctrl);
	DataPins::writeByte(value);
	
	// Release /WR
	ShiftRegister::sendTransmission(addr, idle_ctrl);

	// Return to idle
	ShiftRegister::sendTransmission(addr, idle_ctrl);
	DataPins::setDirection(Direction::Input);

	return Status::OK;
}

Status Bus::readSaveRAM(const uint16_t addr, uint8_t &value) {
	if (addr < 0xA000 || addr > 0xBFFF) return Status::InvalidArgument;

	// Set direction to Input
	DataPins::setDirection(Direction::Input);

	// Send target address + /CS and /RD low
	ShiftRegister::sendTransmission(addr, save_read_ctrl);

	// Read byte
	value = DataPins::readByte();

	// Sent to Idle
	ShiftRegister::sendTransmission(addr, idle_ctrl);
	DataPins::setDirection(Direction::Output);

	return Status::OK;
}

Status Bus::writeSaveRAM(const uint16_t addr, uint8_t value) {
	if (addr < 0xA000 || addr > 0xBFFF) return Status::InvalidArgument;

	// Set Data to Output
	DataPins::setDirection(Direction::Output);

	// Drive byte to pins
	DataPins::writeByte(value);

	// Send data
	ShiftRegister::sendTransmission(addr, save_idle_ctrl); // idle + cs change

	ShiftRegister::sendTransmission(addr, save_write_ctrl); // write + cs change

	ShiftRegister::sendTransmission(addr, save_idle_ctrl); // idle + cs change

	// ShiftRegister::sendTransmission(addr, save_idle_ctrl); // Is this needed
	DataPins::setDirection(Direction::Input); // return data pins to input

	return Status::OK;
}

