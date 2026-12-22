"""Run the four desktop interpreter modes against an installed static build."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading


tools = Path(sys.argv[1]).resolve()
suffix = ".exe" if os.name == "nt" else ""
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    env = dict(os.environ, SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")
    env.pop("FPG_PLAYER_FILE", None)

    def run(program, *args, success=True):
        with subprocess.Popen([tools / (program + suffix), *args], cwd=root,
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
                assert (proc.wait() == 0) == success, (args, output[-1000:])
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
    assert "bgdc -g" in run("bgdi", "--debug", "game.dcb", success=False)
    run("bgdc", "-g", "-o", "game.dcb", "test.prg")
    assert "FPG_PLAYER_FILE" in run("bgdi", "--embedded", "game.dcb", success=False)
    mailbox = root / "preview.bin"
    env["FPG_PLAYER_FILE"] = str(mailbox)
    mailbox.write_bytes(b"invalid")
    run("bgdi", "--embedded", "game.dcb", success=False)
    for flags in [[], ["--debug"], ["--embedded"], ["--debug", "--embedded"],
                  ["--embedded", "--debug"]]:
        with mailbox.open("wb") as f:
            f.truncate(536 + 4096 * 2160 * 4)
        output = run("bgdi", *flags, "game.dcb")
        assert "runtime-ok" in output, output[-1000:]
        assert ("@dbg\tE" in output) == ("--debug" in flags)
        with mailbox.open("rb") as f:
            assert int.from_bytes(f.read(4), sys.byteorder) == int("--embedded" in flags)
    output = run("bgdi", "game.dcb", "--debug", "--embedded")
    assert "@dbg" not in output and "runtime-ok" in output
    print("Standalone, embedded, debug and embedded debug modes passed")
