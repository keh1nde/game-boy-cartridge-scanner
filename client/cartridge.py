#
# cartridge.py
# Part of gbc_dock. A system that reads and writes from Game Boy cartridges
#
# This file reads the cartridge header and checks the ROM checksums
# (header layout: Pan Docs, "The Cartridge Header")
#
# Implemented by Kehinde Adeoso
#

HEADER_START = 0x0100  # The 80 header bytes cover 0x0100-0x014F

# The logo every cartridge carries at 0x0104-0x0133. The boot ROM refuses a cartridge without it.
NINTENDO_LOGO = bytes([
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
    0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
    0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E,
])

CARTRIDGE_TYPES = {
    0x00: "ROM ONLY",
    0x01: "MBC1",
    0x02: "MBC1+RAM",
    0x03: "MBC1+RAM+BATTERY",
    0x05: "MBC2",
    0x06: "MBC2+BATTERY",
    0x08: "ROM+RAM",
    0x09: "ROM+RAM+BATTERY",
    0x0B: "MMM01",
    0x0C: "MMM01+RAM",
    0x0D: "MMM01+RAM+BATTERY",
    0x0F: "MBC3+TIMER+BATTERY",
    0x10: "MBC3+TIMER+RAM+BATTERY",
    0x11: "MBC3",
    0x12: "MBC3+RAM",
    0x13: "MBC3+RAM+BATTERY",
    0x19: "MBC5",
    0x1A: "MBC5+RAM",
    0x1B: "MBC5+RAM+BATTERY",
    0x1C: "MBC5+RUMBLE",
    0x1D: "MBC5+RUMBLE+RAM",
    0x1E: "MBC5+RUMBLE+RAM+BATTERY",
    0x20: "MBC6",
    0x22: "MBC7+SENSOR+RUMBLE+RAM+BATTERY",
    0xFC: "POCKET CAMERA",
    0xFD: "BANDAI TAMA5",
    0xFE: "HuC3",
    0xFF: "HuC1+RAM+BATTERY",
}

# Save RAM size (0x0149) in bytes
RAM_SIZES = {0x00: 0, 0x01: 2 * 1024, 0x02: 8 * 1024, 0x03: 32 * 1024, 0x04: 128 * 1024, 0x05: 64 * 1024}


def byte_at(header, address):
    """Read one header byte by its cartridge address (0x0100-0x014F)."""
    return header[address - HEADER_START]


class CartridgeInfo:
    """The details parsed from an 80-byte cartridge header."""

    def __init__(self, header):
        self.header = bytes(header)

        self.cgb_flag = byte_at(header, 0x0143)
        self.is_color = self.cgb_flag in (0x80, 0xC0)  # 0x80 = also works on GB, 0xC0 = GBC only

        # The title is 0x0134-0x0143. On GBC cartridges 0x0143 is the CGB flag instead.
        title_end = 0x0143 if self.is_color else 0x0144
        raw_title = header[0x0134 - HEADER_START:title_end - HEADER_START]
        self.title = "".join(chr(b) for b in raw_title if 0x20 <= b < 0x7F).strip()

        # Licensee: 0x33 at 0x014B means the new two-character code at 0x0144-0x0145 is used
        old_licensee = byte_at(header, 0x014B)
        if old_licensee == 0x33:
            new_code = header[0x0144 - HEADER_START:0x0146 - HEADER_START]
            self.licensee = "".join(chr(b) for b in new_code if 0x20 <= b < 0x7F) + " (new licensee code)"
        else:
            self.licensee = f"0x{old_licensee:02X} (old licensee code)"

        self.type_code = byte_at(header, 0x0147)
        self.type_name = CARTRIDGE_TYPES.get(self.type_code, "Unknown")

        self.rom_size = (32 * 1024) << byte_at(header, 0x0148)
        self.ram_size = RAM_SIZES.get(byte_at(header, 0x0149), 0)
        self.version = byte_at(header, 0x014C)
        self.header_checksum = byte_at(header, 0x014D)
        self.global_checksum = (byte_at(header, 0x014E) << 8) | byte_at(header, 0x014F)  # Big-endian

    def logo_valid(self):
        return self.header[0x0104 - HEADER_START:0x0134 - HEADER_START] == NINTENDO_LOGO

    def header_checksum_valid(self):
        """Same check as the boot ROM (and the firmware's verifyHeader)."""
        checksum = 0
        for address in range(0x0134, 0x014D):
            checksum = (checksum - byte_at(self.header, address) - 1) & 0xFF
        return checksum == self.header_checksum

    def file_extension(self):
        return ".gbc" if self.is_color else ".gb"


def global_checksum(rom):
    """Sum of every ROM byte except the two checksum bytes (0x014E-0x014F), kept to 16 bits."""
    return (sum(rom) - rom[0x014E] - rom[0x014F]) & 0xFFFF
