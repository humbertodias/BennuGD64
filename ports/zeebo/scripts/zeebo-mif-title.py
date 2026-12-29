#!/usr/bin/env python3
"""Writes a copy of a BREW .mif with another applet name.

Usage: zeebo-mif-title.py <in.mif> <out.mif> <title>

The .mif format is not public. The layout used here is the one zeebx's
parser (zeebx-core, formats/miffile.rs) worked out from real files, and what
ports/zeebo/assets/bgdi.mif shows:

  0x06  u16 number of index entries
  0x08  u32 index offset, 8 bytes an entry: u16 kind, u16 id, u16, u16 section
  0x10  u32 section table offset
  0x14  u32 number of sections; the table holds that many offsets plus one,
        the file size, and each section runs to the next offset
  0x1c  u32 total size of the sections

A string is an entry of kind 1 whose section holds 0xFFFE and UTF-16LE text;
its id is the one in bgdi.brx, and IDS_MIF_NAME is 20. The sections of
bgdi.mif all have a multiple of 4 bytes: the new name is padded with U+0000
to keep the ones after it at the same alignment.
"""
import struct
import sys

IDS_MIF_NAME = 20
STRING_KIND = 1


def fail(message):
    sys.exit("zeebo-mif-title.py: " + message)


def main():
    if len(sys.argv) != 4:
        fail("usage: zeebo-mif-title.py <in.mif> <out.mif> <title>")
    source, target, title = sys.argv[1:]
    if not title:
        fail("empty title")
    data = bytearray(open(source, "rb").read())

    if struct.unpack_from("<H", data, 0)[0] != 0x0011:
        fail(source + " is not a .mif")
    entries = struct.unpack_from("<H", data, 6)[0]
    index = struct.unpack_from("<I", data, 8)[0]
    table, count = struct.unpack_from("<II", data, 0x10)
    bounds = list(struct.unpack_from("<%dI" % (count + 1), data, table))
    if bounds[-1] != len(data) or bounds != sorted(bounds):
        fail(source + ": unexpected section table")

    section = None
    for n in range(entries):
        kind, ident, _, number = struct.unpack_from("<HHHH", data, index + 8 * n)
        if kind == STRING_KIND and ident == IDS_MIF_NAME:
            section = number
    if section is None or section >= count:
        fail(source + ": no applet name")
    start, end = bounds[section], bounds[section + 1]
    if data[start:start + 2] != b"\xff\xfe":
        fail(source + ": the applet name is not a UTF-16 string")

    name = b"\xff\xfe" + title.encode("utf-16-le")
    while len(name) % 4:
        name += b"\x00\x00"
    delta = len(name) - (end - start)

    data[start:end] = name
    for n in range(section + 1, count + 1):
        bounds[n] += delta
    struct.pack_into("<%dI" % (count + 1), data, table, *bounds)
    total = struct.unpack_from("<I", data, 0x1c)[0]
    struct.pack_into("<I", data, 0x1c, total + delta)
    open(target, "wb").write(data)


if __name__ == "__main__":
    main()
