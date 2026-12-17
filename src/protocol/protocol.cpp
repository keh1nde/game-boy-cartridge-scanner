//
// protocol.cpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the function implementations for the protocol layer
//
// Implemented by Kehinde Adeoso
//

#include "protocol/protocol.h"
#include "cartridge/cartridge.h"
#include <Arduino.h>

namespace {
	constexpr uint16_t crc_polynomial = 0x1021; // CRC-16/CCITT-FALSE polynomial

	constexpr uint8_t start_byte = 0xA5; // Command (client -> board)
	constexpr uint8_t response_start_byte = 0x5A; // Response (board -> client)

	constexpr uint16_t max_payload_length = 264; // Largest possible payload. Each command checks its own limit.
	constexpr unsigned long byte_timeout_ms = 100; // Drop a partial frame after this much silence

	// Reported by PING
	constexpr uint8_t protocol_version = 1;
	constexpr uint8_t fw_major = 0;
	constexpr uint8_t fw_minor = 1;

	constexpr uint16_t max_read_length = 256; // READ_ROM and READ_SAVE
	constexpr uint8_t max_write_length = 32; // WRITE_SAVE

	uint8_t payload[max_payload_length]; // Holds the payload of the current command
	uint8_t response[max_read_length]; // Holds the payload of the current response

	/**
	 * Wait for the next byte of a frame
	 *
	 * @param value The byte that was read
	 * @return true if a byte arrived, false if nothing arrived within byte_timeout_ms
	 */
	bool readFrameByte(uint8_t &value) {
		const unsigned long start = millis();

		while (!Serial.available()) {
			if (millis() - start > byte_timeout_ms) return false;
		}

		value = Serial.read();
		return true;
	}

	/**
	 * Send a response frame to the client
	 *
	 * @param status The status of the command. Sent in the type field, never in the payload
	 * @param data The returned data. Can be nullptr when length is 0 (e.g. error responses)
	 * @param length The number of bytes in data (<= 256)
	 */
	void sendResponse(const WireStatus status, const uint8_t *data, const uint16_t length) {
		const uint8_t type = static_cast<uint8_t>(status);
		const uint8_t length_low = length & 0xFF;
		const uint8_t length_high = length >> 8;

		// CRC covers type + length + payload, same as a command frame
		uint16_t crc = Protocol::crc16(&type, 1);
		crc = Protocol::crc16(&length_low, 1, crc);
		crc = Protocol::crc16(&length_high, 1, crc);
		crc = Protocol::crc16(data, length, crc);

		Serial.write(response_start_byte);
		Serial.write(type);
		Serial.write(length_low);
		Serial.write(length_high);
		if (length > 0) Serial.write(data, length);
		Serial.write(crc & 0xFF); // CRC, low byte first
		Serial.write(crc >> 8);
	}

	/**
	 * Read a 2-byte little-endian number from the payload
	 *
	 * @param index The position of the low byte
	 */
	uint16_t readPayload16(const uint16_t index) {
		return payload[index] | (payload[index + 1] << 8);
	}

	/**
	 * Convert a Status from the cartridge layer into the status sent to the client
	 */
	WireStatus toWireStatus(const Status status) {
		switch (status) {
			case Status::OK:
				return WireStatus::OK;
			case Status::InvalidArgument:
				return WireStatus::OUT_OF_RANGE;
			case Status::NO_CARTRIDGE:
				return WireStatus::NO_CARTRIDGE;
			case Status::VERIFY_FAILED:
				return WireStatus::VERIFY_FAILED;
			case Status::NOT_SUPPORTED:
				return WireStatus::NOT_SUPPORTED;
			case Status::CHECKSUM_FAILED:
				return WireStatus::CHECKSUM_FAILED;
			case Status::HEADER_READ_FAILED:
				return WireStatus::HEADER_READ_FAILED;
			default:
				return WireStatus::BAD_ARGUMENTS;
		}
	}

	// Command handlers. Each one reads its arguments from payload (length bytes long).

	void handlePing(const uint16_t length) {
		if (length != 0) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const uint8_t data[3] = {protocol_version, fw_major, fw_minor};
		sendResponse(WireStatus::OK, data, 3);
	}

	void handleGetHeader(const uint16_t length) {
		if (length != 0) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		bool checksum_valid = false;
		const Status res = Cartridge::getHeader(response, checksum_valid);
		if (res != Status::OK) {
			sendResponse(toWireStatus(res), nullptr, 0);
			return;
		}

		response[80] = checksum_valid ? 1 : 0; // 80 header bytes + 1 byte header-checksum-valid
		sendResponse(WireStatus::OK, response, 81);
	}

	void handleReadROM(const uint16_t length) {
		// bank (2), offset (2), length (2, <= 256)
		if (length != 6) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const uint16_t bank = readPayload16(0);
		const uint16_t offset = readPayload16(2);
		const uint16_t read_length = readPayload16(4);

		if (read_length == 0 || read_length > max_read_length) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const Status res = Cartridge::readROM(bank, offset, response, read_length);
		if (res != Status::OK) {
			sendResponse(toWireStatus(res), nullptr, 0);
			return;
		}

		sendResponse(WireStatus::OK, response, read_length);
	}

	void handleReadSave(const uint16_t length) {
		// bank (1), offset (2), length (2, <= 256)
		if (length != 5) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const uint8_t bank = payload[0];
		const uint16_t offset = readPayload16(1);
		const uint16_t read_length = readPayload16(3);

		if (read_length == 0 || read_length > max_read_length) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const Status res = Cartridge::readSave(bank, offset, response, read_length);
		if (res != Status::OK) {
			sendResponse(toWireStatus(res), nullptr, 0);
			return;
		}

		sendResponse(WireStatus::OK, response, read_length);
	}

	void handleWriteSave(const uint16_t length) {
		// bank (1), offset (2), length (1, <= 32), data
		if (length < 4) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const uint8_t bank = payload[0];
		const uint16_t offset = readPayload16(1);
		const uint8_t write_length = payload[3];

		// The data must be exactly write_length bytes long
		if (write_length == 0 || write_length > max_write_length || length != 4 + write_length) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const Status res = Cartridge::writeSave(bank, offset, &payload[4], write_length);
		sendResponse(toWireStatus(res), nullptr, 0); // Response payload is empty, even on success
	}

	void handleSafeState(const uint16_t length) {
		if (length != 0) {
			sendResponse(WireStatus::BAD_ARGUMENTS, nullptr, 0);
			return;
		}

		const Status res = Cartridge::safeState();
		sendResponse(toWireStatus(res), nullptr, 0);
	}
}

uint16_t Protocol::crc16(const uint8_t *data, const uint16_t length, uint16_t crc) {
	for (uint16_t i = 0; i < length; i++) {
		crc ^= static_cast<uint16_t>(data[i]) << 8; // Move the next byte into the top of the CRC

		// Work through the byte one bit at a time, MSB first
		for (uint8_t bit = 0; bit < 8; bit++) {
			if (crc & 0x8000) {
				crc = (crc << 1) ^ crc_polynomial;
			} else {
				crc = crc << 1;
			}
		}
	}

	return crc;
}

void Protocol::process() {
	// 1. Get the start byte. Anything else is skipped until a start byte arrives.
	if (!Serial.available()) return;

	const uint8_t entry = Serial.read();
	if (entry != start_byte) return;

	// 2. Read the header (type, length). The length is 2 bytes, low byte first.
	uint8_t command;
	uint8_t length_low;
	uint8_t length_high;

	// All partial frames
	if (!readFrameByte(command)) return;
	if (!readFrameByte(length_low)) return;
	if (!readFrameByte(length_high)) return;

	const uint16_t length = length_low | (length_high << 8);

	// 3. Check the length against the buffer size
	if (length > max_payload_length) {
		sendResponse(WireStatus::BAD_FRAME, nullptr, 0);
		return;
	}

	// 4. Read the payload, then the CRC (2 bytes, low byte first)
	for (uint16_t i = 0; i < length; i++) {
		if (!readFrameByte(payload[i])) return; // partial frame
	}

	uint8_t crc_low;
	uint8_t crc_high;

	if (!readFrameByte(crc_low)) return;
	if (!readFrameByte(crc_high)) return;

	const uint16_t received_crc = crc_low | (crc_high << 8);

	// 5. Verify the CRC. It covers type + length + payload.
	uint16_t crc = crc16(&command, 1);
	crc = crc16(&length_low, 1, crc);
	crc = crc16(&length_high, 1, crc);
	crc = crc16(payload, length, crc);

	if (crc != received_crc) {
		sendResponse(WireStatus::BAD_FRAME, nullptr, 0);
		return;
	}

	// 6. Call the handler for the command
	switch (static_cast<Command>(command)) {
		case Command::PING:
			handlePing(length);
			break;
		case Command::GET_HEADER:
			handleGetHeader(length);
			break;
		case Command::READ_ROM:
			handleReadROM(length);
			break;
		case Command::READ_SAVE:
			handleReadSave(length);
			break;
		case Command::WRITE_SAVE:
			handleWriteSave(length);
			break;
		case Command::SAFE_STATE:
			handleSafeState(length);
			break;
		default:
			sendResponse(WireStatus::UNKNOWN_COMMAND, nullptr, 0);
			break;
	}
}
