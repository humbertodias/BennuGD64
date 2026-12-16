#!/usr/bin/env python3
"""Write the default OpenOrbis package icon."""

import struct
import sys
import zlib
from pathlib import Path


def chunk(tag, data):
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)


width = height = 512
dark = bytes((20, 36, 96)) * 64
light = bytes((38, 54, 114)) * 64
rows = []
for y in range(height):
    stripes = light + dark if (y // 64) % 2 else dark + light
    rows.append(b"\0" + stripes * 4)

header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
png = b"\x89PNG\r\n\x1a\n"
png += chunk(b"IHDR", header)
png += chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
png += chunk(b"IEND", b"")
Path(sys.argv[1]).write_bytes(png)
