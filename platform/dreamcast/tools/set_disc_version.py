"""TONGARA-EXTRAS: sets the version in a .cdi's disc header, which mkdcdisc always writes as V1.000.

    python3 tools/set_disc_version.py s3k-dc.cdi V1.001

The header's version is six characters: V, a digit, a point and three digits. The sector it is in has its error
detection and correction codes made again. Nothing is written unless the codes already there are found to be right.
"""
import mmap
import re
import sys

MAGIC = b'SEGA SEGAKATANA'
VERSION_AT = 0x4a          # in the header
SUBHEADER = 8              # before the data of a mode 2 form 1 sector
DATA = 2048
EDC_AT = SUBHEADER + DATA
SECTOR = 2336              # as the .cdi keeps it, without the sync and address
ADDRESS = 4                # which counts as zeros in the correction codes


def error_detection(data):
    code = 0
    for byte in data:
        code ^= byte
        for _ in range(8):
            code = code >> 1 ^ (0xd8018001 if code & 1 else 0)
    return code.to_bytes(4, 'little')


def double(value):
    return value << 1 ^ (0x11d if value & 0x80 else 0)


HALF = {value ^ double(value): value for value in range(256)}


def error_correction(data, major_count, minor_count, major_step, minor_step):
    size = major_count * minor_count
    first, second = bytearray(major_count), bytearray(major_count)
    for major in range(major_count):
        index = (major >> 1) * major_step + (major & 1)
        a = b = 0
        for _ in range(minor_count):
            value = data[index]
            index = (index + minor_step) % size
            a = double(a ^ value)
            b ^= value
        a = HALF[double(a) ^ b]
        first[major], second[major] = a, a ^ b
    return bytes(first + second)


def with_codes(sector):
    """The sector with its codes made from its data"""
    body = bytes(ADDRESS) + sector[:EDC_AT] + error_detection(sector[:EDC_AT])
    body += error_correction(body, 86, 24, 2, 86)
    body += error_correction(body, 52, 43, 86, 88)
    return body[ADDRESS:]


def main():
    path, version = sys.argv[1:]
    if not re.fullmatch(r'V\d\.\d{3}', version):
        sys.exit(f'{version}: the version must be like V1.001')
    with open(path, 'r+b') as file, mmap.mmap(file.fileno(), 0) as disc:
        start = disc.find(MAGIC) - SUBHEADER
        if start < 0:
            sys.exit(f'{path}: no disc header')
        sector = disc[start:start + SECTOR]
        if with_codes(sector) != sector:
            sys.exit(f'{path}: the header is not in a sector as expected; nothing changed')
        at = SUBHEADER + VERSION_AT
        disc[start:start + SECTOR] = with_codes(sector[:at] + version.encode() + sector[at + len(version):])
    print(f'{path}: version {version}')


if __name__ == '__main__':
    main()
