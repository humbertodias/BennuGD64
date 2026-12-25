"""Launch through the remote ssh option of bgdi-dap with a stand-in ssh.

The stand-in runs the remote command with the local sh, as sshd would with the
login shell, so the test covers the upload, quoting and cleanup without a server.
Usage: dap_ssh.py <bgdi-dap> <bgdc> <bgdi-debug>
"""
import json
import os
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import threading

ADAPTER, BGDI_DEBUG = Path(sys.argv[1]).resolve(), Path(sys.argv[3]).resolve()

FAKE_SSH = """#!/bin/sh
# Skip ssh options, record the destination and run the command locally.
while [ $# -gt 1 ]; do
  case $1 in
    -[BbcDEeFIiJLlmOoPpRSWw]) shift 2 ;;
    -*) shift ;;
    *) break ;;
  esac
done
printf '%s\\n' "$1" >> "$FAKE_SSH_LOG"
shift
exec sh -c "$*"
"""


class Client:
    def __init__(self, env):
        self.proc = subprocess.Popen([ADAPTER], stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=env)
        self.timer = threading.Timer(40, self.proc.kill)
        self.timer.start()
        self.seq = 0
        self.events = []
        self.output = ""

    def close(self):
        self.request("disconnect")
        assert self.proc.wait(timeout=10) == 0
        self.timer.cancel()

    def receive(self):
        header = self.proc.stdout.readline()
        assert header.startswith(b"Content-Length: "), (header, self.output[-1500:])
        length = int(header.split(b":")[1])
        assert self.proc.stdout.readline() == b"\r\n"
        packet = json.loads(self.proc.stdout.read(length))
        if packet["type"] == "event":
            if packet["event"] == "output":
                self.output += packet["body"]["output"]
            else:
                self.events.append(packet)
        return packet

    def request(self, command, ok=True, **args):
        self.seq += 1
        data = json.dumps(dict(seq=self.seq, type="request", command=command, arguments=args)).encode()
        self.proc.stdin.write(f"Content-Length: {len(data)}\r\n\r\n".encode() + data)
        self.proc.stdin.flush()
        while True:
            reply = self.receive()
            if reply["type"] == "response" and reply["request_seq"] == self.seq:
                assert reply["success"] == ok, (reply, self.output[-1500:])
                return reply if not ok else reply.get("body", {})

    def event(self, name):
        while not self.events:
            self.receive()
        msg = self.events.pop(0)
        assert msg["event"] == name, (msg, self.output[-1500:])
        return msg.get("body", {})


with tempfile.TemporaryDirectory(prefix="DAP ssh ") as folder:
    root = Path(folder)
    project = root / "game's project"
    project.mkdir()
    ssh = root / "fake ssh"
    ssh.write_text(FAKE_SSH)
    ssh.chmod(ssh.stat().st_mode | stat.S_IXUSR)
    log = root / "hosts.log"
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", FAKE_SSH_LOG=str(log))
    main = project / "main game.prg"
    (project / "data file.txt").write_text("asset")
    main.write_text("""import "mod_say";
import "mod_file";
process main()
private int score; string text;
begin
    score = 21;
    text = file("data file.txt");
    say("remote " + text + " " + score);
end
""")
    remote = {"ssh": "player@console", "command": str(ssh), "interpreter": str(BGDI_DEBUG),
              "options": ["-p", "2222"]}

    # Default: the whole cwd goes to a temporary directory, removed at the end.
    c = Client(env)
    c.request("initialize", adapterID="bennugd")
    c.request("launch", program=main.name, cwd=str(project), stopOnEntry=True, remote=remote)
    c.event("initialized")
    point = c.request("setBreakpoints", source={"path": str(main)}, breakpoints=[{"line": 8}])
    assert point["breakpoints"][0]["verified"], point
    c.request("configurationDone")
    start = c.event("stopped")
    assert start["reason"] == "entry", start
    c.request("continue", threadId=start["threadId"])
    c.event("continued")
    hit = c.event("stopped")
    assert hit["reason"] == "breakpoint", hit
    frame = c.request("stackTrace", threadId=hit["threadId"])["stackFrames"][0]
    # The DCB was built here, so the frame points at the local source.
    assert frame["line"] == 8 and Path(frame["source"]["path"]) == main.resolve(), frame
    scopes = c.request("scopes", frameId=frame["id"])["scopes"]
    ref = next(s["variablesReference"] for s in scopes if s["name"] == "private")
    values = {v["name"]: v["value"] for v in c.request("variables", variablesReference=ref)["variables"]}
    assert values["SCORE"] == "21" and values["TEXT"] == '"asset"', values
    c.request("setVariable", variablesReference=ref, name="SCORE", value="42")
    c.request("continue", threadId=hit["threadId"])
    c.event("continued")
    assert c.event("exited")["exitCode"] == 0
    c.event("terminated")
    assert "Uploading to player@console" in c.output, c.output
    assert "remote asset 42" in c.output, c.output
    c.close()
    assert log.read_text().split() == ["player@console"] * 3, log.read_text()
    leftovers = list(Path(tempfile.gettempdir()).glob("bgdi-dap.*"))
    assert not [p for p in leftovers if (p / ".bgdi-dap.dcb").exists()], leftovers

    # A fixed directory, chosen files, environment and arguments. The directory stays.
    target = root / "remote dir"
    wrapper = root / "interpreter"
    wrapper.write_text(f'#!/bin/sh\nprintf "%s|%s\\n" "$BENNU_MODE" "$*" > "{root}/run.txt"\nexec "{BGDI_DEBUG}" "$@"\n')
    wrapper.chmod(wrapper.stat().st_mode | stat.S_IXUSR)
    c = Client(env)
    c.request("initialize", adapterID="bennugd")
    c.request("launch", program=main.name, cwd=str(project), args=["one arg"],
              remote=dict(remote, directory=str(target), files=["data file.txt"],
                          interpreter=str(wrapper), env={"BENNU_MODE": "it's remote"}))
    c.event("initialized")
    c.request("configurationDone")
    assert c.event("exited")["exitCode"] == 0
    c.event("terminated")
    c.close()
    assert "remote asset 21" in c.output, c.output
    assert sorted(p.name for p in target.iterdir()) == [".bgdi-dap.dcb", "data file.txt"]
    run = (root / "run.txt").read_text()
    assert run == "it's remote|--debug .bgdi-dap.dcb one arg\n", run

    # A failing connection reports the upload error.
    c = Client(env)
    c.request("initialize", adapterID="bennugd")
    reply = c.request("launch", ok=False, program=main.name, cwd=str(project),
                      remote=dict(remote, command="false"))
    assert "Upload to player@console failed" in reply["message"], reply
    c.close()
    for bad in [{"ssh": "-oProxyCommand=x"}, dict(remote, files=["/etc"])]:
        c = Client(env)
        c.request("initialize", adapterID="bennugd")
        c.request("launch", ok=False, program=main.name, cwd=str(project), remote=bad)
        c.close()

print("Remote launch through ssh passed")
