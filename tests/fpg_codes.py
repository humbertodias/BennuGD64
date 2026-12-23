"""Load FPGs whose records use codes outside 1-999, such as editor comments
under code 1001. bgdi must skip them instead of crashing when a second FPG
carries the same code.

Usage: fpg_codes.py <bgdc> <bgdi>
"""
import gzip
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

bgdc, bgdi = (Path(p).resolve() for p in sys.argv[1:3])
env = dict(os.environ, SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")
env.pop("FPG_PLAYER_FILE", None)


def record(code, width, height, depth, points=()):
    row = (width + 7) // 8 if depth == 1 else width * depth // 8
    body = b"".join(struct.pack("<hh", *p) for p in points) + b"\x01" * (row * height)
    head = struct.pack("<ii32s12siii", code, 64 + len(body), b"name", b"file",
                       width, height, len(points))
    return head + body


def fpg(magic, depth):
    data = magic + b"\x1a\r\n\x00" + b"\x00"  # signature, then version
    if depth == 8:
        data += bytes(768) + bytes(576)
    # A graphic, a comment record and a record with an invalid code.
    data += record(7, 9, 2, depth, [(1, 1)])
    data += record(1001, 1, 1, depth)
    data += record(0, 2, 2, depth)
    return data


with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    names = []
    for magic, depth in [(b"f01", 1), (b"fpg", 8), (b"f16", 16), (b"f32", 32)]:
        name = magic.decode() + ".fpg"
        (root / name).write_bytes(fpg(magic, depth))
        names.append(name)
    (root / "gz.fpg").write_bytes(gzip.compress(fpg(b"f32", 32)))
    names.append("gz.fpg")
    # Every FPG twice: the second copy used to destroy the first one's 1001.
    loads = "\n".join(
        f'  lib = load_fpg("{name}");\n'
        f'  if (lib < 0 || !map_exists(lib, 7) || map_exists(lib, 1001)) say("FAIL {name}"); end'
        for name in names + names)
    (root / "main.prg").write_text(f"""import "mod_video"
import "mod_map"
import "mod_say"
global lib; graph_id;
begin
  set_mode(320, 240, 32);
{loads}
  if (map_exists(0, 1001)) say("FAIL system 1001"); end
  graph_id = new_map(4, 4, 32);
  if (graph_id < 1000) say("FAIL new_map " + graph_id); end
  say("fpg codes passed");
end
""")
    subprocess.run([bgdc, "-o", "main.dcb", "main.prg"], cwd=root, check=True,
                   stdout=subprocess.DEVNULL)
    result = subprocess.run([bgdi, "main.dcb"], cwd=root, env=env, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            errors="replace", timeout=30)
    assert result.returncode == 0, (result.returncode, result.stdout[-2000:])
    assert "FAIL" not in result.stdout, result.stdout[-2000:]
    assert "fpg codes passed" in result.stdout, result.stdout[-2000:]
    print("fpg codes passed")
