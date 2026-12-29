#!/usr/bin/env python3
"""Make the port packages' icons from one PNG (doc/native.md).

    python3 scripts/package-icons.py icon.png <output folder>

Writes, each fitted inside its size with the picture's proportions kept
(transparent or black around it):

    psp.png      144x80   PSP ICON0.PNG
    ps3.png      320x176  PS3 ICON0.PNG
    ps4.png      512x512  PS4 sce_sys/icon0.png
    vita.png     128x128  Vita sce_sys/icon0.png, 8-bit indexed
    switch.jpg   256x256  Switch NRO icon, JPEG
    wii.png      128x48   Wii icon.png
    pandora.png  64x64    Pandora icon.png
    android-<density>.png  48 to 192  Android launcher icons

Only the Python standard library: the build machines have no imaging library.
It reads non-interlaced PNGs of 8 or 16 bits per channel.
"""

import math
import struct
import sys
import zlib
from pathlib import Path


# ---------------------------------------------------------------- PNG reading

def read_png(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path}: not a PNG")
    pos = 8
    idat = b""
    palette = None
    trns = None
    while pos < len(data):
        length, tag = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif tag == b"PLTE":
            palette = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif tag == b"tRNS":
            trns = body
        elif tag == b"IDAT":
            idat += body
        elif tag == b"IEND":
            break
    if interlace:
        raise SystemExit(f"{path}: interlaced PNGs are not read; save it without interlacing")
    if depth not in (8, 16) and not (ctype == 3 and depth in (1, 2, 4)):
        raise SystemExit(f"{path}: {depth}-bit PNGs are not read; save it with 8 bits per channel")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    bits = depth * channels
    stride = (width * bits + 7) // 8
    bpp = max(1, bits // 8)
    raw = zlib.decompress(idat)
    rows = []
    prev = bytearray(stride)
    pos = 0
    for _ in range(height):
        kind = raw[pos]
        line = bytearray(raw[pos + 1:pos + 1 + stride])
        pos += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if kind == 1:
                line[i] = (line[i] + a) & 255
            elif kind == 2:
                line[i] = (line[i] + b) & 255
            elif kind == 3:
                line[i] = (line[i] + ((a + b) >> 1)) & 255
            elif kind == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line)
        prev = line

    pixels = []   # RGBA, 0-255
    for line in rows:
        if depth == 16:
            samples = [line[i] for i in range(0, len(line), 2)]
        elif depth == 8:
            samples = list(line)
        else:
            per = 8 // depth
            mask = (1 << depth) - 1
            samples = []
            for byte in line:
                for k in range(per):
                    samples.append((byte >> (8 - depth * (k + 1))) & mask)
            samples = samples[:width]
        for x in range(width):
            if ctype == 0:
                g = samples[x]
                alpha = 0 if trns and depth == 8 and g == struct.unpack(">H", trns[:2])[0] else 255
                pixels.append((g, g, g, alpha))
            elif ctype == 2:
                r, g, b = samples[x * 3:x * 3 + 3]
                pixels.append((r, g, b, 255))
            elif ctype == 3:
                index = samples[x]
                r, g, b = palette[index]
                alpha = trns[index] if trns and index < len(trns) else 255
                pixels.append((r, g, b, alpha))
            elif ctype == 4:
                g, alpha = samples[x * 2:x * 2 + 2]
                pixels.append((g, g, g, alpha))
            else:
                pixels.append(tuple(samples[x * 4:x * 4 + 4]))
    return width, height, pixels


# ------------------------------------------------------------------ resizing

def fit(width, height, pixels, out_w, out_h):
    """The picture scaled to fit out_w x out_h, centred, transparent around it."""
    scale = min(out_w / width, out_h / height)
    w = max(1, round(width * scale))
    h = max(1, round(height * scale))
    left = (out_w - w) // 2
    top = (out_h - h) // 2
    taps = 4   # samples per output pixel and axis
    xs = [[min(width - 1, int((x + (k + 0.5) / taps) * width / w)) for k in range(taps)] for x in range(w)]
    ys = [[min(height - 1, int((y + (k + 0.5) / taps) * height / h)) for k in range(taps)] for y in range(h)]
    out = [(0, 0, 0, 0)] * (out_w * out_h)
    count = taps * taps
    for y in range(h):
        rows = [sy * width for sy in ys[y]]
        for x in range(w):
            r = g = b = a = 0
            for row in rows:
                for sx in xs[x]:
                    pr, pg, pb, pa = pixels[row + sx]
                    r += pr * pa
                    g += pg * pa
                    b += pb * pa
                    a += pa
            if a:
                out[(top + y) * out_w + left + x] = (r // a, g // a, b // a, a // count)
    return out


def flatten(pixels):
    """RGBA over black."""
    return [(r * a // 255, g * a // 255, b * a // 255) for r, g, b, a in pixels]


# ------------------------------------------------------------------- writing

def chunk(tag, body):
    return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)


def write_png(path, width, height, pixels, alpha=True):
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for p in pixels[y * width:(y + 1) * width]:
            rows.extend(p if alpha else p[:3])
    header = struct.pack(">IIBBBBB", width, height, 8, 6 if alpha else 2, 0, 0, 0)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                           + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def write_indexed_png(path, width, height, rgb):
    """8-bit palette PNG: the 256 most common colours at 4 bits a channel, averaged."""
    buckets = {}
    for r, g, b in rgb:
        key = (r >> 4, g >> 4, b >> 4)
        entry = buckets.setdefault(key, [0, 0, 0, 0])
        entry[0] += r
        entry[1] += g
        entry[2] += b
        entry[3] += 1
    common = sorted(buckets.values(), key=lambda e: -e[3])[:256]
    palette = [(e[0] // e[3], e[1] // e[3], e[2] // e[3]) for e in common]
    cache = {}
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for p in rgb[y * width:(y + 1) * width]:
            index = cache.get(p)
            if index is None:
                index = min(range(len(palette)), key=lambda i: (palette[i][0] - p[0]) ** 2
                            + (palette[i][1] - p[1]) ** 2 + (palette[i][2] - p[2]) ** 2)
                cache[p] = index
            rows.append(index)
    header = struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)
    plte = b"".join(bytes(c) for c in palette)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"PLTE", plte)
                           + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


# Baseline JPEG, 4:4:4, the standard tables (ITU T.81 annex K) at quality 90.
# The quantization tables are in natural order; the DQT segment wants zigzag order.
ZIGZAG = [0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27,
          20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
          58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63]
LUMA_Q = [16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56,
          14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113,
          92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99]
CHROMA_Q = [17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99,
            47, 66, 99, 99, 99, 99, 99, 99] + [99] * 32
DC_LUMA = ([0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0], list(range(12)))
DC_CHROMA = ([0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0], list(range(12)))
AC_LUMA = ([0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d], bytes.fromhex(
    "01020300041105122131410613516107227114328191a1082342b1c11552d1f02433627282090a161718191a25262728"
    "292a3435363738393a434445464748494a535455565758595a636465666768696a737475767778797a83848586878889"
    "8a92939495969798999aa2a3a4a5a6a7a8a9aab2b3b4b5b6b7b8b9bac2c3c4c5c6c7c8c9cad2d3d4d5d6d7d8d9dae1e2"
    "e3e4e5e6e7e8e9eaf1f2f3f4f5f6f7f8f9fa"))
AC_CHROMA = ([0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77], bytes.fromhex(
    "000102031104052131061241510761711322328108144291a1b1c109233352f0156272d10a162434e125f11718191a26"
    "2728292a35363738393a434445464748494a535455565758595a636465666768696a737475767778797a828384858687"
    "88898a92939495969798999aa2a3a4a5a6a7a8a9aab2b3b4b5b6b7b8b9bac2c3c4c5c6c7c8c9cad2d3d4d5d6d7d8d9da"
    "e2e3e4e5e6e7e8e9eaf2f3f4f5f6f7f8f9fa"))


def huffman_codes(table):
    counts, symbols = table
    codes = {}
    code = 0
    k = 0
    for length in range(1, 17):
        for _ in range(counts[length - 1]):
            codes[symbols[k]] = (code, length)
            code += 1
            k += 1
        code <<= 1
    return codes


def scaled(table, quality=90):
    factor = 5000 / quality if quality < 50 else 200 - quality * 2
    return [min(255, max(1, (q * factor + 50) // 100)) for q in table]


class BitWriter:
    def __init__(self):
        self.out = bytearray()
        self.acc = 0
        self.bits = 0

    def write(self, value, length):
        self.acc = (self.acc << length) | (value & ((1 << length) - 1))
        self.bits += length
        while self.bits >= 8:
            self.bits -= 8
            byte = (self.acc >> self.bits) & 255
            self.out.append(byte)
            if byte == 255:
                self.out.append(0)

    def flush(self):
        if self.bits:
            self.write((1 << (8 - self.bits)) - 1, 8 - self.bits)


def write_jpeg(path, width, height, rgb):
    cos = [[math.cos((2 * x + 1) * u * math.pi / 16) * (math.sqrt(0.5) if u == 0 else 1)
            for x in range(8)] for u in range(8)]
    luma_q, chroma_q = scaled(LUMA_Q), scaled(CHROMA_Q)
    tables = [(luma_q, huffman_codes(DC_LUMA), huffman_codes(AC_LUMA)),
              (chroma_q, huffman_codes(DC_CHROMA), huffman_codes(AC_CHROMA))]
    planes = [[], [], []]
    for r, g, b in rgb:
        planes[0].append(0.299 * r + 0.587 * g + 0.114 * b - 128)
        planes[1].append(-0.168736 * r - 0.331264 * g + 0.5 * b)
        planes[2].append(0.5 * r - 0.418688 * g - 0.081312 * b)

    def category(value):
        value = abs(value)
        n = 0
        while value:
            n += 1
            value >>= 1
        return n

    def encode(bits, value, codes):
        n = category(value)
        code, length = codes[n]
        bits.write(code, length)
        if n:
            bits.write(value if value > 0 else value + (1 << n) - 1, n)

    bits = BitWriter()
    previous = [0, 0, 0]
    for by in range(0, height, 8):
        for bx in range(0, width, 8):
            for c in range(3):
                quant, dc_codes, ac_codes = tables[0 if c == 0 else 1]
                block = [[planes[c][min(height - 1, by + y) * width + min(width - 1, bx + x)]
                          for x in range(8)] for y in range(8)]
                rows = [[sum(block[y][x] * cos[u][x] for x in range(8)) for u in range(8)] for y in range(8)]
                coeffs = [0] * 64
                for v in range(8):
                    for u in range(8):
                        value = sum(rows[y][u] * cos[v][y] for y in range(8)) / 4
                        coeffs[v * 8 + u] = int(round(value / quant[v * 8 + u]))
                zz = [coeffs[ZIGZAG[i]] for i in range(64)]
                encode(bits, zz[0] - previous[c], dc_codes)
                previous[c] = zz[0]
                run = 0
                for value in zz[1:]:
                    if value == 0:
                        run += 1
                        continue
                    while run > 15:
                        bits.write(*ac_codes[0xF0])
                        run -= 16
                    n = category(value)
                    code, length = ac_codes[(run << 4) | n]
                    bits.write(code, length)
                    bits.write(value if value > 0 else value + (1 << n) - 1, n)
                    run = 0
                if run:
                    bits.write(*ac_codes[0x00])
    bits.flush()

    def segment(marker, body):
        return struct.pack(">BBH", 0xFF, marker, len(body) + 2) + body

    out = b"\xff\xd8"
    out += segment(0xE0, b"JFIF\0\x01\x01\0\0\x01\0\x01\0\0")
    out += segment(0xDB, b"\0" + bytes(luma_q[i] for i in ZIGZAG) + b"\x01" + bytes(chroma_q[i] for i in ZIGZAG))
    out += segment(0xC0, struct.pack(">BHHB", 8, height, width, 3) + b"\x01\x11\0\x02\x11\x01\x03\x11\x01")
    for cls_id, table in ((0x00, DC_LUMA), (0x10, AC_LUMA), (0x01, DC_CHROMA), (0x11, AC_CHROMA)):
        out += segment(0xC4, bytes([cls_id]) + bytes(table[0]) + bytes(table[1]))
    out += segment(0xDA, b"\x03\x01\x00\x02\x11\x03\x11\x00\x3f\x00")
    out += bytes(bits.out) + b"\xff\xd9"
    Path(path).write_bytes(out)


# ---------------------------------------------------------------------- main

def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    width, height, pixels = read_png(sys.argv[1])
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    for name, w, h in (("psp", 144, 80), ("ps3", 320, 176), ("wii", 128, 48), ("pandora", 64, 64)):
        write_png(out / f"{name}.png", w, h, fit(width, height, pixels, w, h))
    write_png(out / "ps4.png", 512, 512, flatten(fit(width, height, pixels, 512, 512)), alpha=False)
    write_indexed_png(out / "vita.png", 128, 128, flatten(fit(width, height, pixels, 128, 128)))
    write_jpeg(out / "switch.jpg", 256, 256, flatten(fit(width, height, pixels, 256, 256)))
    for density, size in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
        write_png(out / f"android-{density}.png", size, size, fit(width, height, pixels, size, size))


if __name__ == "__main__":
    main()
