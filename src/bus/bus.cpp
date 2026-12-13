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
#include "timing/timing.hpp"

namespace {
	// Control variations (/WR, /RD, /CS, /RES, PHI)
	constexpr uint8_t idle_ctrl = 0b11110111; // Clear all control bits
	constexpr uint8_t save_idle_ctrl = 0b11010111;

	constexpr uint8_t write_ctrl = 0b01110111; // Assert Write control
	constexpr uint8_t read_ctrl = 0b10110111; // Assert Read control
	constexpr uint8_t res_ctrl = 0b11100111; // Assert Reset

	constexpr uint8_t save_write_ctrl = 0b01010111;
	constexpr uint8_t save_read_ctrl = 0b10010111;
}

Status Bus::readROM(const uint16_t addr, uint8_t &value) {
	if (addr < 0x0000 || addr > 0x7FFF) return Status::InvalidArgument;
	DataPins::setDirection(Direction::Input);

	// Control = 11110111 (/WR, /RD, /CS, /RES, PHI)
	ShiftRegister::sendTransmission(addr, read_ctrl);

	timing::waitAccessTime(); // wait 2us before continuing

	value = DataPins::readByte();

	ShiftRegister::sendTransmission(addr, idle_ctrl);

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
	timing::waitAccessTime();
	value = DataPins::readByte();

	// Sent to Idle
	ShiftRegister::sendTransmission(addr, idle_ctrl);
	DataPins::setDirection(Direction::Input);

	return Status::OK;
}

Status Bus::writeSaveRAM(const uint16_t addr, const uint8_t value) {
	if (addr < 0xA000 || addr > 0xBFFF) return Status::InvalidArgument;

	// Set Data to Output
	DataPins::setDirection(Direction::Output);

	// Drive byte to pins
	DataPins::writeByte(value);

	// Send data
	ShiftRegister::sendTransmission(addr, save_idle_ctrl); // idle + cs change

	ShiftRegister::sendTransmission(addr, save_write_ctrl); // write + cs change

	ShiftRegister::sendTransmission(addr, idle_ctrl); // idle + cs change
	DataPins::setDirection(Direction::Input); // return data pins to input

	return Status::OK;
}

