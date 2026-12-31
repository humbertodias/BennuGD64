"""bgdp: what a file is (from dcbver's tests, on generated files) and its
bytecode (-c, --dump), on a program compiled here and on generated DCBs.

    python3 tests/bgdp.py BGDP BGDC BGDI
"""

import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest


HERE = Path(__file__).resolve().parent
PROGRAM, BGDC, BGDI = (Path(arg) for arg in sys.argv[1:4]) if len(sys.argv) >= 4 else (None,) * 3

BENNU_BANNER = b"Bennu Game Development Interpreter\n"
PIXTUDIO_BANNER = b"Pixtudio comes with ABSOLUTELY NO WARRANTY;"
DIV_DX_BANNER = b"DIV2015 Run time library - version 2.02a\n"
ELF = b"\x7fELF"


def run_cli(*args):
    return subprocess.run([PROGRAM, *args], capture_output=True, text=True, timeout=20)


def dcb(version, signature=b"dcb", width=4):
    return signature + b"\r\n\x1f\0\0" + version.to_bytes(width, "little")


def bytecode_output(version, engine, file_format="DCB", embedded=False):
    header = f"EXE\nbytecode: {file_format}" if embedded else file_format
    return f"{header}\nversion: {version >> 8}.{version & 0xff:02d}  (0x{version:04X})\nengine: {engine}\n"


def dos_game(version):
    if version == 1:
        data = bytearray(8820)
        data[:6] = b"MZ\x73\0\x12\0"
        data[28:32] = b"DIV\0"
    else:
        data = bytearray(643)
        data[:6] = b"MZ\x6a\0\x02\0"
        data[543:556] = b"DIV32RUN.DLL\0"
    return bytes(data)


HEADER_FIELDS = [
    "Version", "NProcs", "NFiles", "NID", "NStrings", "NLocStrings", "NLocVars", "NGloVars",
    "NVarSpaces", "SGlobal", "SLocal", "SText", "NImports", "NSourceFiles", "NSysProcsCodes",
    "Reserved1", "Reserved1b", "OProcsTab", "OID", "OStrings", "OText", "OGlobal", "OGloVars",
    "OLocal", "OLocVars", "OLocStrings", "OVarSpaces", "OFilesTab", "OImports", "OSourceFiles",
    "OSysProcsCodes", "Reserved2", "Reserved2b",
]
HEADER_SIZE = 8 + 4 * len(HEADER_FIELDS)


def bennu_dcb(source=None):
    """A BennuGD 0x0710 DCB with one process, laid out as bgdc writes it."""
    ids = {1: "MAIN", 2: "SET_MODE", 3: "SCORE"}
    code = [0x84, 320, 0x84, 240, 0x84, 16, 0x8C, 6,  # PUSH x3, SYSPROC SET_MODE
            0x384, 0,                                 # PUSH.STRING "Hi"
            0x99, 0,                                  # GET_GLOBAL SCORE
            0x02, 0x9B, 0, 0x00]                      # FRAME, JUMP 0, END
    if source:
        code = [0xFF, (0 << 20) | 2] + code           # SENTENCE file 0, line 2
    header = dict.fromkeys(HEADER_FIELDS, 0)
    body = bytearray()

    def put(field, data):
        header[field] = HEADER_SIZE + len(body)
        body.extend(data)

    put("OID", b"".join(name.encode().ljust(60, b"\0") + struct.pack("<I", n) for n, name in ids.items()))
    put("OStrings", struct.pack("<I", 0))
    put("OText", b"Hi\0")
    put("OGloVars", bytes(44) + struct.pack("<III", 3, 0, 0))
    put("OSysProcsCodes", struct.pack("<IIII", 2, 0, 3, 6) + b"III")
    if source:
        name = source.encode() + b"\0"
        put("OSourceFiles", struct.pack("<I", len(name)) + name)
    code_offset = HEADER_SIZE + len(body)
    body.extend(struct.pack(f"<{len(code)}I", *code))
    proc = [0] * 21
    proc[0], proc[2], proc[10], proc[17] = 1, 0xFFFFFFFF, len(code) * 4, code_offset  # ID, NParams, SCode, OCode
    put("OProcsTab", struct.pack("<21I", *proc))
    header.update(Version=0x0710, NProcs=1, NID=len(ids), NStrings=1, SText=3, NGloVars=1,
                  NSysProcsCodes=1, NSourceFiles=1 if source else 0)
    return b"dcb\r\n\x1f\0\0" + struct.pack("<33I", *(header[f] for f in HEADER_FIELDS)) + bytes(body)


class DetectorTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.directory = Path(temp.name)

    def write(self, name, content):
        path = self.directory / name
        path.write_bytes(content)
        return path

    def check(self, path, expected):
        result = run_cli(path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, expected)
        self.assertEqual(result.stderr, "")

    def check_unrecognized(self, path):
        result = run_cli(path)
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertIn("file format not recognized", result.stderr)

    def test_standalone_bytecode(self):
        cases = [
            (b"dcb", version, 4, "Fenix") for version in range(0, 0x0700, 0x0100)
        ] + [
            (b"dcb", 0x0700, 4, "BennuGD"),
            (b"dcl", 0x0710, 4, "BennuGD or PixTudio"),
            (b"dcb", 0x0800, 4, "PixTudio"),
            (b"dcb", 0x0800, 8, "PixTudio or BennuGD2"),
            (b"dcb", 0x0801, 8, "BennuGD2"),
            (b"dcl", 0x0801, 8, "BennuGD2"),
            (b"dc3", 0x0801, 8, "BennuGD3"),
            (b"dl3", 0x0801, 8, "BennuGD3"),
            (b"dcb", 0x0801, 4, "Unknown"),
            (b"dc3", 0x0802, 8, "Unknown"),
        ]
        for signature, version, width, engine in cases:
            with self.subTest(signature=signature, version=hex(version), width=width):
                path = self.write("game", dcb(version, signature, width))
                self.check(path, bytecode_output(version, engine, signature.decode().upper()))

    def test_embedded_bytecode(self):
        ambiguous = "BennuGD or PixTudio"
        cases = [
            (b"dcb", 0x0710, 4, BENNU_BANNER, PIXTUDIO_BANNER, "BennuGD"),
            (b"dcb", 0x0710, 4, PIXTUDIO_BANNER, BENNU_BANNER, "PixTudio"),
            (b"dcb", 0x0710, 4, BENNU_BANNER + PIXTUDIO_BANNER, b"", ambiguous),
            (b"dcb", 0x0710, 4, b"", BENNU_BANNER + PIXTUDIO_BANNER, ambiguous),
            (b"dcb", 0x0800, 8, b"", b"", "BennuGD2"),
            (b"dc3", 0x0801, 8, b"", b"", "BennuGD3"),
        ]
        for signature, version, width, banner, payload, engine in cases:
            with self.subTest(signature=signature, version=hex(version), engine=engine):
                runtime = ELF + banner
                trailer = signature.upper() + b" Stub\x1a\r\n\0"
                exe = runtime + dcb(version, signature, width) + payload
                exe += trailer + len(runtime).to_bytes(width, "little")
                path = self.write("game.exe", exe)
                self.check(path, bytecode_output(version, engine, signature.decode().upper(), embedded=True))

        bad_offset = ELF + dcb(0x0710) + b"DCB Stub\x1a\r\n\0" + b"\xff" * 4
        self.check_unrecognized(self.write("bad.exe", bad_offset))

    def test_div_executables(self):
        div1, div2 = dos_game(1), dos_game(2)
        self.check(self.write("div1.exe", div1), "EXE\nengine: DIV 1\n")
        self.check(self.write("div2.exe", div2), "EXE\nengine: DIV 2\n")

        packed = ELF + div2 + struct.pack("<II2s", len(div2), 0, b"DX")
        self.check(self.write("packed.exe", packed), "EXE\nengine: DIV DX\n")
        self.check_unrecognized(self.write("broken.exe", packed[:-3] + b"DX"))

        runtime = self.write("game.EXE", ELF + DIV_DX_BANNER)
        self.check_unrecognized(runtime)
        self.write("game.DAT", div1)
        self.check_unrecognized(runtime)
        self.write("game.DAT", div2)
        self.check(runtime, "EXE\nengine: DIV DX\n")
        self.check_unrecognized(self.write("game.EXE", ELF + b"not a DIV runtime"))

    def test_gemix(self):
        gbc = b"hello\0" + struct.pack("<II", 1, 5) + b"hello"
        gbc += struct.pack("<II", 1, 15) + b"GMX_mod_stdmain\0"
        self.check(self.write("game.gbc", gbc), "GBC\nengine: Gemix\n")
        self.check_unrecognized(self.write("bad.gbc", gbc[:-1]))

        runtime = bytearray(768)
        runtime[:2] = b"MZ"
        struct.pack_into("<I", runtime, 0x3C, 64)
        runtime[64:68] = b"PE\0\0"
        struct.pack_into("<H", runtime, 70, 1)
        struct.pack_into("<H", runtime, 84, 224)
        struct.pack_into("<II", runtime, 64 + 24 + 224 + 16, 256, 512)
        markers = b"GemixApp\0Erroneous bytecode format\0"
        runtime[512:512 + len(markers)] = markers
        exe = runtime + gbc + struct.pack("<I", len(runtime))
        self.check(self.write("gemix.exe", exe), "EXE\nengine: Gemix\n")
        self.check_unrecognized(self.write("bad.exe", exe[:-4] + b"\xff" * 4))

    def test_div_go(self):
        script = b"this.process = {}; DivGO.functions.process(DivGO_padre);"
        self.check(self.write("game.js", script), "JS\nengine: DIV Go\n")
        html = b'<script src="divGO-min.js"></script><script>' + script
        self.check(self.write("game.html", html + b"DivGO.app.start();</script>"),
                   "HTML\nengine: DIV Go\n")
        self.check_unrecognized(self.write("bad.html", html + b"</script>"))

    def test_cli_headers(self):
        headers = run_cli("--headers")
        self.assertEqual(headers.returncode, 0, headers.stderr)
        self.assertIn("DCB version", headers.stdout)
        self.assertIn("DIV DX", headers.stdout)
        sample = self.write("game.dcb", dcb(0x0100))
        expected = headers.stdout + "\n" + bytecode_output(0x0100, "Fenix")
        for args in (("--headers", sample), (sample, "--headers")):
            with self.subTest(args=args):
                result = run_cli(*args)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout, expected)
        self.assertIn("--headers FILE", run_cli("--help").stdout)

    def check_listing(self, path, expected):
        result = run_cli("-c", path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, expected)
        self.assertEqual(result.stderr, "")

    def test_disassemble(self):
        path = self.write("game.dcb", bennu_dcb())
        result = run_cli("-c", path)
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertIn(f"bgdp --dump {path}", result.stderr)

        # The source path in the DCB does not exist: the file next to the DCB is used
        self.write("game.prg", b"PROCESS Main()\n  BEGIN set_mode(320, 240, 16);\nEND\n")
        self.check_listing(self.write("debug.dcb", bennu_dcb("/elsewhere/game.prg")), """\
Compiled from "/elsewhere/game.prg"
DCB version 0x0710, 1 process

PROCESS MAIN()
  Code:
      0: // /elsewhere/game.prg:2: BEGIN set_mode(320, 240, 16);
      2: PUSH                 320
      4: PUSH                 240
      6: PUSH                 16
      8: SYSPROC              6  // SET_MODE(III)
     10: PUSH.STRING          0  // "Hi"
     12: GET_GLOBAL           0  // SCORE
     14: FRAME
     15: JUMP                 0
     17: END

""")

        runtime = ELF + bytes(64)
        exe = runtime + bennu_dcb("game.prg") + b"DCB Stub\x1a\r\n\0" + len(runtime).to_bytes(4, "little")
        result = run_cli("-c", self.write("game.exe", exe))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("SET_MODE(III)", result.stdout)

        for content, message in ((dcb(0x0801, b"dcb", 8), "(this one: 0x0801)"),
                                 (b"not bytecode", "no BennuGD DCB or DCL bytecode found"),
                                 (bennu_dcb("game.prg")[:200], "truncated or damaged")):
            with self.subTest(message=message):
                result = run_cli("-c", self.write("bad.dcb", content))
                self.assertEqual(result.returncode, 1)
                self.assertEqual(result.stdout, "")
                self.assertIn(message, result.stderr)
        self.assertEqual(run_cli("-c").returncode, 1)
        self.assertIn("-c FILE", run_cli("--help").stdout)

    def test_dump(self):
        path = self.write("game.dcb", bennu_dcb())
        result = run_cli("--dump", path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual(result.stdout, f'Dump of "{path}" (compiled without bgdc -g: no source lines)\n'
                         """DCB version 0x0710, 1 process

PROCESS MAIN (0)
[   0] 00000084 00000140          PUSH                320
[   2] 00000084 000000F0          PUSH                240
[   4] 00000084 00000010          PUSH                16
[   6] 0000008C 00000006          SYSPROC             SET_MODE (6)
[   8] 00000384 00000000 STRING   PUSH                0
[  10] 00000099 00000000          GET_GLOBAL          0
[  12] 00000002                   FRAME               
[  13] 0000009B 00000000          JUMP                0
[  15] 00000000                   END                 

""")
        self.assertEqual(run_cli("-d", path).stdout, result.stdout)
        self.assertIn("--dump FILE", run_cli("--help").stdout)

    def test_version(self):
        for flag in ("-v", "--version"):
            with self.subTest(flag=flag):
                result = run_cli(flag)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertRegex(result.stdout, r"^BGDP \S+ \(.+\)\n$")
        self.assertIn("--version", run_cli("--help").stdout)


class CompiledTests(unittest.TestCase):
    """tests/bgdp/trace.prg, compiled by bgdc with and without -g."""

    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.directory = Path(cls.temp.name)
        cls.plain = cls.directory / "plain.dcb"
        cls.debug = cls.directory / "debug.dcb"
        for out, flags in ((cls.plain, []), (cls.debug, ["-g"])):
            subprocess.run([BGDC, *flags, "-o", out, HERE / "bgdp" / "trace.prg"],
                           check=True, capture_output=True, timeout=60)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def test_version(self):
        result = run_cli(self.plain)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, bytecode_output(0x0710, "BennuGD or PixTudio"))

    def test_code_needs_debug(self):
        result = run_cli("-c", self.plain)
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertIn("compiled without bgdc -g", result.stderr)
        self.assertIn(f"bgdp --dump {self.plain}", result.stderr)

    def test_code(self):
        result = run_cli("-c", self.debug)
        self.assertEqual(result.returncode, 0, result.stderr)
        out = result.stdout
        self.assertTrue(out.startswith('Compiled from "'), out)
        for text in ("DCB version 0x0710, 3 processes", "FUNCTION TWICE(1 param)",
                     "PROCESS WORKER(1 param)", "trace.prg:24: worker(twice(score));",
                     "CALL                 1  // TWICE", "  // SCORE", "  // SPEED",
                     "PUSH.STRING", '// "fast"', "SYSPROC", "// SAY(S)"):
            self.assertIn(text, out)

    def test_nothing_after_end(self):
        """Constant initializers leave no code behind (bgdc c_data.c)."""
        dcb = self.directory / "initializers.dcb"
        subprocess.run([BGDC, "-o", dcb, HERE / "bgdp" / "initializers.prg"],
                       check=True, capture_output=True, timeout=60)
        for path in (dcb, self.plain):
            with self.subTest(dcb=path.name):
                dump = run_cli("--dump", path)
                self.assertEqual(dump.returncode, 0, dump.stderr)
                procs = [block.splitlines() for block in dump.stdout.split("\n\n")[1:] if block.strip()]
                self.assertGreater(len(procs), 1, dump.stdout)
                for lines in procs:
                    self.assertTrue(lines[-1].rstrip().endswith(" END"), "\n".join(lines))
        run = subprocess.run([BGDI, dcb], capture_output=True, text=True, timeout=60)
        self.assertEqual(run.returncode, 0, run.stderr)
        self.assertEqual(run.stdout, "w 25 2.5\n")

    def test_dump_is_bgdi_trace(self):
        """Every line bgdi -dd prints while it runs is a line of --dump."""
        dump = run_cli("--dump", self.debug)
        self.assertEqual(dump.returncode, 0, dump.stderr)
        trace = subprocess.run([BGDI, "-dd", self.debug], capture_output=True, text=True, timeout=60)
        self.assertEqual(trace.returncode, 0, trace.stderr)
        traced = {line for line in trace.stdout.splitlines() if line.startswith("[")}
        dumped = set(dump.stdout.splitlines())
        self.assertGreater(len(traced), 20, trace.stdout)
        self.assertEqual(traced - dumped, set())
        # The same code without -g: only the source lines go.
        plain = run_cli("--dump", self.plain)
        self.assertEqual(plain.returncode, 0, plain.stderr)
        self.assertIn("compiled without bgdc -g", plain.stdout)
        self.assertIn("SYSPROC             SAY", plain.stdout)


if __name__ == "__main__":
    if PROGRAM is None:
        sys.exit("usage: bgdp.py BGDP BGDC BGDI")
    unittest.main(argv=sys.argv[:1], verbosity=2)
