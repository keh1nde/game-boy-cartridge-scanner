#
# gbc_dock_client.py
# Part of gbc_dock. A system that reads and writes from Game Boy cartridges
#
# Interface between user and cartridge
#
# Usage: python3 gbc_dock_client.py [--port PORT]
#
# Implemented by Kehinde Adeoso
#

import argparse
import os
import time

import serial
from serial.tools import list_ports

import protocol
from cartridge import CartridgeInfo, global_checksum
from diagnostics import print_header_report

PROGRAM_NAME = "gbc-dock client"
VERSION = "0.1"

BANK_SIZE = 0x4000  # 16 KB per ROM bank
BYTES_PER_SECOND = 11000  # Rough dump speed at 115200 baud, for the time estimate


def ask_choice(options):
    """Print a numbered menu and return the index (0-based) of the chosen option."""
    for number, option in enumerate(options, start=1):
        print(f"  {number}) {option}")

    while True:
        answer = input("> ").strip()
        if answer.isdigit() and 1 <= int(answer) <= len(options):
            return int(answer) - 1
        print(f"Please enter a number from 1 to {len(options)}.")


def choose_port(port_argument):
    """Find the reader's serial port. Returns None if there is none."""
    if port_argument:
        return port_argument

    ports = list(list_ports.comports())
    if len(ports) == 0:
        print("No serial ports found. Is the reader plugged in?")
        return None
    if len(ports) == 1:
        return ports[0].device

    print("Which port is the reader on?")
    index = ask_choice([f"{port.device} ({port.description})" for port in ports])
    return ports[index].device


def print_details(info):
    print()
    print(f"  Title:            {info.title or '(none)'}")
    print(f"  Licensee:         {info.licensee}")
    print(f"  Cartridge type:   {info.type_name} (0x{info.type_code:02X})")
    print(f"  Game Boy Color:   {'Yes' if info.is_color else 'No'}")
    print(f"  ROM size:         {info.rom_size // 1024} KB")
    print(f"  Save RAM size:    {info.ram_size // 1024} KB" if info.ram_size else "  Save RAM size:    None")
    print(f"  Version:          {info.version}")
    print()


def make_filename(info):
    """Name the dump after the title, e.g. 'DR.MARIO.gb'. Never overwrites an existing file."""
    name = "".join(c for c in info.title if c.isalnum() or c in " ._-").strip() or "cartridge"
    extension = info.file_extension()

    filename = name + extension
    number = 1
    while os.path.exists(filename):
        filename = f"{name}_{number}{extension}"
        number += 1
    return filename


def dump_cartridge(board, info):
    estimate = info.rom_size / BYTES_PER_SECOND
    if estimate >= 60:
        print(f"This dump will take about {estimate / 60:.0f} minutes.")

    rom = bytearray()
    start_time = time.time()

    # Read the ROM in 256-byte chunks; the client drives the dump (one READ_ROM per chunk).
    # The firmware selects the bank on the cartridge's MBC.
    for address in range(0, info.rom_size, protocol.MAX_READ_LENGTH):
        bank = address // BANK_SIZE
        offset = address % BANK_SIZE

        try:
            rom += board.read_rom(bank, offset, protocol.MAX_READ_LENGTH)
        except protocol.BoardError as error:
            if error.status == protocol.NOT_SUPPORTED:
                print()
                print(f"The firmware can't dump {info.type_name} cartridges yet.")
                return
            raise

        percent = len(rom) * 100 // info.rom_size
        print(f"\rDumping: {len(rom) // 1024} / {info.rom_size // 1024} KB ({percent}%)", end="", flush=True)
    print()

    # Checks. A mismatch is a warning, not an error: the file is still saved.
    if rom[0x0100:0x0150] != info.header:
        print("Warning: the header in the dump doesn't match the header read earlier.")

    calculated = global_checksum(rom)
    if calculated == info.global_checksum:
        print("Global checksum OK.")
    else:
        print(f"Warning: global checksum mismatch (header says 0x{info.global_checksum:04X}, "
              f"dump gives 0x{calculated:04X}). The dump may be damaged; try dumping again.")

    filename = make_filename(info)
    with open(filename, "wb") as file:
        file.write(rom)

    print(f"Saved {len(rom)} bytes to {os.path.abspath(filename)} in {time.time() - start_time:.1f} s.")


def finish(board):
    """Leave the cartridge safe and close the port."""
    try:
        board.safe_state()
        print("The reader is safe to unplug.")
    except (protocol.BoardError, serial.SerialException):
        print("Could not reach the reader to make it safe. Unplug it only when it is not busy.")
    board.close()


def cartridge_session(port_argument, debug=False):
    """
    Connect to the reader, show the cartridge and run the menu.

    Returns True to start again with another cartridge, False to quit.
    """
    print("Unplug the reader from USB, insert the cartridge, then plug the reader back in.")
    if ask_choice(["I inserted the cartridge", "Quit"]) == 1:
        return False

    port = choose_port(port_argument)
    if port is None:
        return True

    print(f"Connecting on {port}...")
    try:
        board = protocol.Board.open(port)
    except serial.SerialException as error:
        print(f"Could not open {port}: {error}")
        return True

    try:
        protocol_version, fw_major, fw_minor = board.ping()
        print(f"Connected. Firmware {fw_major}.{fw_minor}, protocol version {protocol_version}.")

        header, checksum_valid = board.get_header()
        info = CartridgeInfo(header)

        # Verify: the firmware's header checksum and the logo
        if not checksum_valid or not info.logo_valid():
            print("The cartridge could not be verified (bad logo or header checksum).")
            print("It may not be seated properly, or no cartridge is inserted.")
            print_header_report(header, checksum_valid)
            finish(board)
            return True

        print("Cartridge verified.")
        if debug:
            print_header_report(header, checksum_valid)
        print_details(info)

        while True:
            print("What would you like to do?")
            choice = ask_choice(["Dump the cartridge", "Write a save (not available yet)",
                                 "Use a different cartridge", "Quit"])

            if choice == 0:
                dump_cartridge(board, info)
            elif choice == 1:
                print("Writing saves isn't supported by the firmware yet.")
            else:
                finish(board)
                return choice == 2
            print()

    except (protocol.BoardError, serial.SerialException) as error:
        print(f"Error: {error}")
        finish(board)
        return True
    except KeyboardInterrupt:
        print()
        finish(board)
        raise


def main():
    parser = argparse.ArgumentParser(description="Dump Game Boy cartridges with the gbc-dock reader.")
    parser.add_argument("--port", help="serial port of the reader, e.g. /dev/cu.usbmodem1101 or COM3")
    parser.add_argument("--debug", action="store_true", help="print the header diagnostics even when it verifies")
    arguments = parser.parse_args()

    print(f"Hello! This is {PROGRAM_NAME} {VERSION}.")
    print()

    try:
        while cartridge_session(arguments.port, arguments.debug):
            print()
    except (KeyboardInterrupt, EOFError):
        print()

    print("Goodbye!")


if __name__ == "__main__":
    main()
