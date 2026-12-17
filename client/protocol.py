#
# protocol.py
# Part of gbc_dock. A system that reads and writes from Game Boy cartridges
#
# This file talks to the board over the serial link
#
# Implemented by Kehinde Adeoso
#

import binascii
import time

import serial

BAUD_RATE = 115200
TIMEOUT_S = 1.0  # How long to wait for a response
MAX_ATTEMPTS = 3  # A command is sent at most this many times
RESET_WAIT_S = 2.0  # The Uno resets when the port is opened; wait for it to start

COMMAND_START = 0xA5  # Client -> board
RESPONSE_START = 0x5A  # Board -> client

MAX_RESPONSE_PAYLOAD = 256
MAX_READ_LENGTH = 256  # READ_ROM / READ_SAVE chunk size

# Command codes
PING = 0x01
GET_HEADER = 0x02
READ_ROM = 0x03
READ_SAVE = 0x04
WRITE_SAVE = 0x05
SAFE_STATE = 0x06

# Status codes
OK = 0x00
BAD_FRAME = 0x01
NOT_SUPPORTED = 0x08

STATUS_NAMES = {
    0x00: "OK",
    0x01: "BAD_FRAME",
    0x02: "UNKNOWN_COMMAND",
    0x03: "BAD_ARGUMENTS",
    0x04: "NO_CARTRIDGE",
    0x05: "NO_SAVE_RAM",
    0x06: "OUT_OF_RANGE",
    0x07: "VERIFY_FAILED",
    0x08: "NOT_SUPPORTED",
    0x09: "CHECKSUM_FAILED",
    0x0A: "HEADER_READ_FAILED",
}


class BoardError(Exception):
    """Raised when the board doesn't answer, or answers with an error status."""

    def __init__(self, message, status=None):
        super().__init__(message)
        self.status = status


def crc16(data):
    """CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF). Same as Protocol::crc16 in the firmware."""
    return binascii.crc_hqx(bytes(data), 0xFFFF)


def build_frame(command, payload=b""):
    """Build a command frame: start, type, length (2), payload, CRC (2). Numbers are little-endian."""
    body = bytes([command]) + len(payload).to_bytes(2, "little") + bytes(payload)
    return bytes([COMMAND_START]) + body + crc16(body).to_bytes(2, "little")


class Board:
    """The cartridge reader on the other end of the serial link."""

    def __init__(self, link):
        # link is anything with read(n), write(data) and reset_input_buffer(), e.g. serial.Serial
        self.link = link

    @classmethod
    def open(cls, port):
        """Open the serial port and wait for the board to start up."""
        link = serial.Serial(port, BAUD_RATE, timeout=TIMEOUT_S)
        time.sleep(RESET_WAIT_S)
        link.reset_input_buffer()  # Drop anything printed during startup
        return cls(link)

    def close(self):
        self.link.close()

    def read_response(self):
        """
        Read one response frame.

        Returns (status, payload), or None if the frame timed out or was damaged.
        """
        # Skip anything before the start byte (at most a few hundred bytes)
        for _ in range(512):
            byte = self.link.read(1)
            if len(byte) == 0:
                return None  # Timed out
            if byte[0] == RESPONSE_START:
                break
        else:
            return None

        header = self.link.read(3)  # status, length (2)
        if len(header) < 3:
            return None

        status = header[0]
        length = int.from_bytes(header[1:3], "little")
        if length > MAX_RESPONSE_PAYLOAD:
            return None

        rest = self.link.read(length + 2)  # payload + CRC
        if len(rest) < length + 2:
            return None

        payload = rest[:length]
        received_crc = int.from_bytes(rest[length:], "little")
        if crc16(header + payload) != received_crc:
            return None

        return status, payload

    def send_command(self, command, payload=b""):
        """
        Send a command and wait for its response. Resends on BAD_FRAME or timeout
        (every command is safe to repeat).

        Returns the response payload. Raises BoardError on an error status, or if
        the board never answers.
        """
        frame = build_frame(command, payload)

        for _ in range(MAX_ATTEMPTS):
            self.link.reset_input_buffer()
            self.link.write(frame)

            response = self.read_response()
            if response is None:
                continue  # Timed out or damaged: try again

            status, data = response
            if status == BAD_FRAME:
                continue  # The board got a damaged frame: try again
            if status != OK:
                name = STATUS_NAMES.get(status, f"0x{status:02X}")
                raise BoardError(f"The board answered {name}", status)

            return data

        raise BoardError("The board did not answer")

    # Commands

    def ping(self):
        """Returns (protocol_version, fw_major, fw_minor)."""
        data = self.send_command(PING)
        return data[0], data[1], data[2]

    def get_header(self):
        """Returns (80 header bytes for 0x0100-0x014F, header_checksum_valid)."""
        data = self.send_command(GET_HEADER)
        return data[:80], data[80] == 1

    def read_rom(self, bank, offset, length):
        """Read up to 256 bytes from a ROM bank."""
        payload = bank.to_bytes(2, "little") + offset.to_bytes(2, "little") + length.to_bytes(2, "little")
        data = self.send_command(READ_ROM, payload)
        if len(data) != length:
            raise BoardError(f"Expected {length} bytes, got {len(data)}")
        return data

    def safe_state(self):
        """Turn save RAM off and leave the cartridge safe to unplug."""
        self.send_command(SAFE_STATE)
