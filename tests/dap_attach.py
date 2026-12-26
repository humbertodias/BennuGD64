"""Attach bgdi-dap over TCP to games started with bgdi-debug --debug --listen.

Usage: dap_attach.py <bgdi-dap> <bgdc> <bgdi-debug>
"""
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import sys
import tempfile
import threading

ADAPTER, BGDC, BGDI_DEBUG = (Path(arg).resolve() for arg in sys.argv[1:4])
ENV = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")


class Game:
    """bgdi-debug waiting on a free port. It reports the port on stderr."""

    def __init__(self, dcb, *args):
        self.proc = subprocess.Popen([BGDI_DEBUG, "--debug", "--listen", "127.0.0.1:0", dcb.name, *args],
                                     cwd=dcb.parent, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                     stderr=subprocess.PIPE, env=ENV, text=True)
        self.timer = threading.Timer(40, self.proc.kill)
        self.timer.start()
        for line in self.proc.stderr:
            found = re.search(r"waiting for a debugger on 127\.0\.0\.1:(\d+)", line)
            if found:
                self.port = int(found.group(1))
                break
        else:
            raise AssertionError("bgdi-debug did not listen")

    def wait(self):
        try:
            return self.proc.wait(timeout=10)
        finally:
            self.timer.cancel()
            self.proc.kill()


class Client:
    def __init__(self):
        self.proc = subprocess.Popen([ADAPTER], stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=ENV)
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

    def attach(self, game, project, **args):
        self.request("initialize", adapterID="bennugd")
        self.request("attach", port=game.port, cwd=str(project), **args)
        self.event("initialized")


def compile_game(project, name, source):
    path = project / name
    path.write_text(source)
    subprocess.run([BGDC, "-g", path.name], cwd=project, check=True, stdout=subprocess.DEVNULL, env=ENV)
    return path, path.with_suffix(".dcb")


with tempfile.TemporaryDirectory(prefix="DAP attach ") as folder:
    project = Path(folder) / "game's project"
    project.mkdir()
    main, dcb = compile_game(project, "main game.prg", """import "mod_say";
process main()
private int score;
begin
    score = 21;
    say("attached " + score);
    say("argument " + argv[1]);
end
""")

    # Breakpoints, variables, edits and game output travel over the connection.
    game = Game(dcb, "one arg")
    c = Client()
    c.attach(game, project, stopOnEntry=True)
    point = c.request("setBreakpoints", source={"path": str(main)}, breakpoints=[{"line": 6}])
    assert point["breakpoints"][0]["verified"], point
    c.request("configurationDone")
    start = c.event("stopped")
    assert start["reason"] == "entry", start
    c.request("continue", threadId=start["threadId"])
    c.event("continued")
    hit = c.event("stopped")
    assert hit["reason"] == "breakpoint", hit
    frame = c.request("stackTrace", threadId=hit["threadId"])["stackFrames"][0]
    # The DCB holds paths relative to the folder it was compiled in, the attach cwd.
    assert frame["line"] == 6 and Path(frame["source"]["path"]) == main.resolve(), frame
    scopes = c.request("scopes", frameId=frame["id"])["scopes"]
    ref = next(s["variablesReference"] for s in scopes if s["name"] == "private")
    values = {v["name"]: v["value"] for v in c.request("variables", variablesReference=ref)["variables"]}
    assert values["SCORE"] == "21", values
    c.request("setVariable", variablesReference=ref, name="SCORE", value="42")
    assert c.request("evaluate", expression="score + 1", frameId=frame["id"])["result"] == "43"
    c.request("continue", threadId=hit["threadId"])
    c.event("continued")
    assert c.event("exited")["exitCode"] == 0
    c.event("terminated")
    assert "Attaching to 127.0.0.1:" in c.output, c.output
    assert "attached 42" in c.output and "argument one arg" in c.output, c.output
    c.close()
    assert game.wait() == 0

    # Without stopOnEntry the game runs; disconnecting ends it while it runs.
    _, loop_dcb = compile_game(project, "loop.prg", """process main()
private int ticks;
begin
    loop
        ticks++;
        frame;
    end
end
""")
    game = Game(loop_dcb)
    c = Client()
    c.attach(game, project)
    c.request("configurationDone")
    c.request("threads")
    c.close()
    assert game.wait() == 0

    # Disconnecting at a stop ends the game too.
    game = Game(loop_dcb)
    c = Client()
    c.attach(game, project, stopOnEntry=True)
    c.request("configurationDone")
    assert c.event("stopped")["reason"] == "entry"
    c.close()
    assert game.wait() == 0

    # The game accepts one debugger: the port closes after the first attach.
    game = Game(loop_dcb)
    c = Client()
    c.attach(game, project, stopOnEntry=True)
    with socket.socket() as other:
        assert other.connect_ex(("127.0.0.1", game.port)) != 0
    c.close()
    game.wait()

    # Errors: no game on the port, bad arguments and the div-ide profile.
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        closed = probe.getsockname()[1]
    c = Client()
    c.request("initialize", adapterID="bennugd")
    reply = c.request("attach", ok=False, port=closed, cwd=str(project))
    assert "Cannot connect to 127.0.0.1:" in reply["message"], reply
    for bad in [dict(port=0), dict(port=70000), dict(port=closed, bennuStudio=1), dict(port=closed, cwd=str(main))]:
        reply = c.request("attach", ok=False, **bad)
        assert "message" in reply, reply
    c.close()

print("Attach over TCP passed")
