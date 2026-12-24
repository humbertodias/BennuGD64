"""Check the colors bgdi-debug --embedded publishes for 16 and 32-bit modes.

The player buffer (core/debugger/playerbuffer.h) holds XRGB8888 pixels, the
format every SDL conversion of the screen produces, so a red pixel must stay
red after rgb(), a 32-bit FPG and an 8-bit FPG are drawn.

Usage: screen_colors.py <bgdc> <bgdi-debug>
"""
import mmap
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

bgdc, bgdi = (Path(p).resolve() for p in sys.argv[1:3])
HEADER = 6 * 4 + 512  # ready, width, height, x, y, buttons, keys
TEAL = (40, 212, 180)  # multiples of 4, exact in the 8-bit palette


def fpg(magic, depth, pixel):
    data = magic + b"\x1a\r\n\x00" + b"\x00"
    if depth == 8:
        palette = bytearray(768)
        palette[3:6] = bytes(c // 4 for c in TEAL)  # color 1, 6 bits each
        data += bytes(palette) + bytes(576)
    body = pixel * (16 * 16)
    return data + struct.pack("<ii32s12siii", 1, 64 + len(body), b"teal", b"teal",
                              16, 16, 0) + body


def frame(depth, setup):
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "f32.fpg").write_bytes(fpg(b"f32", 32, struct.pack("<I", 0xFF000000 |
                                                                  TEAL[0] << 16 | TEAL[1] << 8 | TEAL[2])))
        (root / "f8.fpg").write_bytes(fpg(b"fpg", 8, b"\x01"))
        (root / "main.prg").write_text(f"""import "mod_video"
import "mod_map"
import "mod_draw"
import "mod_screen"
global lib;
process show(file, x, y, graph) begin loop frame; end end
begin
  set_mode(320, 240, {depth});
  {setup}
  loop frame; end
end
""")
        subprocess.run([bgdc, "-o", "main.dcb", "main.prg"], cwd=root, check=True,
                       stdout=subprocess.DEVNULL)
        path = root / "frame.bin"
        with path.open("w+b") as file:
            file.truncate(HEADER + 4096 * 2160 * 4)
            with mmap.mmap(file.fileno(), 0) as data:
                env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy",
                           FPG_PLAYER_FILE=str(path))
                player = subprocess.Popen([bgdi, "--embedded", "main.dcb"], cwd=root, env=env,
                                          stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
                try:
                    # A static scene stops publishing once it is drawn: keep
                    # the last frame of the first second.
                    value = None
                    for _ in range(50):
                        ready, width, height = struct.unpack_from("iii", data)
                        if ready == 1 and (width, height) == (320, 240):
                            offset = HEADER + (120 * width + 160) * 4
                            value = struct.unpack_from("<I", data, offset)[0]
                        if ready:
                            struct.pack_into("i", data, 0, 0)
                        assert player.poll() is None, "bgdi-debug exited"
                        time.sleep(.02)
                    assert value is not None, "no 320x240 frame"
                    return (value >> 16 & 0xFF, value >> 8 & 0xFF, value & 0xFF)
                finally:
                    player.kill()
                    player.wait()


def near(got, want, depth):
    # RGB565 keeps 5 or 6 bits per channel. Drawing a 32-bit map can lose one
    # unit per channel even when it is opaque.
    slack = 8 if depth == 16 else 1
    return all(abs(g - w) <= slack for g, w in zip(got, want))


failures = []
for depth in (32, 16):
    cases = [("rgb(255,0,0)", "drawing_map(0, 0); drawing_color(rgb(255, 0, 0)); draw_box(0, 0, 319, 239);",
              (255, 0, 0)),
             ("8-bit FPG", 'lib = load_fpg("f8.fpg"); show(lib, 160, 120, 1);', TEAL)]
    if depth == 32:
        cases.append(("32-bit FPG", 'lib = load_fpg("f32.fpg"); show(lib, 160, 120, 1);', TEAL))
    for name, setup, want in cases:
        got = frame(depth, setup)
        status = "ok" if near(got, want, depth) else "FAIL"
        print(f"{status} {depth} bits {name}: {got}, expected {want}")
        if status != "ok":
            failures.append(name)
assert not failures, failures
print("screen colors passed")
