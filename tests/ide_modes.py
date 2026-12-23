"""Run the four desktop interpreter modes against bgdi-debug and check that bgdi has none.

Usage: ide_modes.py <tools dir>   or   ide_modes.py <bgdc> <bgdi> <bgdi-debug>
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading


suffix = ".exe" if os.name == "nt" else ""
if len(sys.argv) == 4:
    programs = dict(zip(["bgdc", "bgdi", "bgdi-debug"], (Path(p).resolve() for p in sys.argv[1:])))
else:
    tools = Path(sys.argv[1]).resolve()
    programs = {name: tools / (name + suffix) for name in ["bgdc", "bgdi", "bgdi-debug"]}
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    env = dict(os.environ, SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")
    env.pop("FPG_PLAYER_FILE", None)

    def run(program, *args, success=True):
        with subprocess.Popen([programs[program], *args], cwd=root,
                              env=env, stdin=subprocess.PIPE, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as proc:
            timeout = threading.Timer(20, proc.kill)
            timeout.start()
            try:
                lines = []
                for line in proc.stdout:
                    lines.append(line)
                    if line.strip() == "@dbg\tE":
                        proc.stdin.write("c\n")
                        proc.stdin.flush()
                output = "".join(lines)
                code = proc.wait()
                assert success is None or (code == 0) == success, (args, output[-1000:])
                return output
            finally:
                timeout.cancel()

    (root / "test.prg").write_text('''program modes;
import "mod_video";
import "mod_say";
begin
    set_mode(320,240,16);
    say("runtime-ok");
    frame;
    frame;
end
''')
    run("bgdc", "-o", "game.dcb", "test.prg")
    assert "bgdc -g" in run("bgdi-debug", "--debug", "game.dcb", success=False)
    run("bgdc", "-g", "-o", "game.dcb", "test.prg")
    # The game interpreter has no IDE integrations and points to bgdi-debug.
    for flag in ["--debug", "--embedded"]:
        assert "bgdi-debug" in run("bgdi", flag, "game.dcb", success=False)
        assert flag not in run("bgdi", success=None)
    assert "runtime-ok" in run("bgdi", "game.dcb")
    assert "FPG_PLAYER_FILE" in run("bgdi-debug", "--embedded", "game.dcb", success=False)
    mailbox = root / "preview.bin"
    env["FPG_PLAYER_FILE"] = str(mailbox)
    mailbox.write_bytes(b"invalid")
    run("bgdi-debug", "--embedded", "game.dcb", success=False)
    for flags in [[], ["--debug"], ["--embedded"], ["--debug", "--embedded"],
                  ["--embedded", "--debug"]]:
        with mailbox.open("wb") as f:
            f.truncate(536 + 4096 * 2160 * 4)
        output = run("bgdi-debug", *flags, "game.dcb")
        assert "runtime-ok" in output, output[-1000:]
        assert ("@dbg\tE" in output) == ("--debug" in flags)
        with mailbox.open("rb") as f:
            assert int.from_bytes(f.read(4), sys.byteorder) == int("--embedded" in flags)
    for program in ["bgdi", "bgdi-debug"]:
        output = run(program, "game.dcb", "--debug", "--embedded")
        assert "@dbg" not in output and "runtime-ok" in output
    print("Standalone, embedded, debug and embedded debug modes passed")
