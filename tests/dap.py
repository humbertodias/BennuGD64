"""Drive the installed or build-tree adapter over DAP stdio with real Bennu tools."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading

ADAPTER = Path(sys.argv[1]).resolve()


class Client:
    def __enter__(self):
        self.proc = subprocess.Popen([ADAPTER], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
        self.timer = threading.Timer(25, self.proc.kill)
        self.timer.start()
        self.seq = self.last = 0
        self.events = []
        self.output = ""
        return self

    def __exit__(self, *exc):
        try:
            if exc[0] is None:
                self.request("disconnect")
                assert self.proc.wait(timeout=5) == 0
        finally:
            self.timer.cancel()
            self.proc.kill()
            self.proc.wait()

    def receive(self):
        header = self.proc.stdout.readline()
        assert header.startswith(b"Content-Length: "), (header, self.output[-1000:])
        length = int(header.split(b":")[1])
        assert self.proc.stdout.readline() == b"\r\n"
        packet = json.loads(self.proc.stdout.read(length))
        assert packet["seq"] > self.last
        self.last = packet["seq"]
        if packet["type"] == "event":
            if packet["event"] == "output":
                self.output += packet["body"]["output"]
            else:
                self.events.append(packet)
        return packet

    def request(self, command, ok=True, **args):
        self.seq += 1
        data = json.dumps(dict(seq=self.seq, type="request", command=command, arguments=args),
                          ensure_ascii=False).encode()
        self.proc.stdin.write(f"Content-Length: {len(data)}\r\n\r\n".encode() + data)
        self.proc.stdin.flush()
        while True:
            reply = self.receive()
            if reply["type"] == "response":
                assert reply["request_seq"] == self.seq and reply["command"] == command
                assert reply["success"] == ok, (reply, self.output[-1200:])
                return reply.get("body", {})

    def event(self, name):
        while not self.events:
            self.receive()
        msg = self.events.pop(0)
        assert msg["event"] == name, msg
        return msg.get("body", {})

    def launch(self, source, entry=False):
        capabilities = self.request("initialize", adapterID="bennugd", clientName="Edição")
        assert capabilities["supportsConfigurationDoneRequest"]
        self.request("launch", program=source.name, cwd=str(source.parent), stopOnEntry=entry)
        self.event("initialized")

    def points(self, source, *lines):
        return self.request("setBreakpoints", source={"path": str(source)},
                            breakpoints=[{"line": line} for line in lines])["breakpoints"]

    def resume(self, cmd, pid):
        self.request(cmd, threadId=pid)
        self.event("continued")

    def stack(self, pid):
        return self.request("stackTrace", threadId=pid)["stackFrames"]

    def scope(self, frame, name):
        scopes = self.request("scopes", frameId=frame["id"])["scopes"]
        ref = next(v["variablesReference"] for v in scopes if v["name"] == name)
        values = self.request("variables", variablesReference=ref)["variables"]
        return ref, {v["name"]: v["value"] for v in values}


with tempfile.TemporaryDirectory(prefix="DAP project ") as folder:
    root = Path(folder)
    main = root / "main game.prg"
    inc = root / "math.inc"
    inc.write_text("""function int twice(int points)
begin
    return points * 2;
end
""")
    main.write_text("""program demo;
import "mod_say";
include "math.inc";
process show_score(int score)
private int result;
begin
    result = twice(score);
    say(result);
end
begin
    show_score(21);
end
""")
    with Client() as c:
        c.launch(main, True)
        valid, invalid = c.points(inc, 3, 1000)
        assert valid["verified"] and not invalid["verified"], (valid, invalid)
        c.request("configurationDone")
        start = c.event("stopped")
        assert start["reason"] == "entry", start
        c.resume("continue", start["threadId"])
        hit = c.event("stopped")
        assert hit["reason"] == "breakpoint" and hit["hitBreakpointIds"] == [valid["id"]]
        pid = hit["threadId"]
        threads = c.request("threads")["threads"]
        assert len(threads) >= 3, threads
        stack = c.stack(pid)
        assert len(stack) >= 3 and stack[0]["line"] == 3, stack
        assert Path(stack[0]["source"]["path"]).samefile(inc)
        assert c.scope(stack[0], "private")[1]["POINTS"] == "21"
        ref, values = c.scope(stack[1], "private")
        assert values["SCORE"] == "21"
        other = next(t["id"] for t in threads if "SHOW_SCORE" in t["name"])
        assert c.stack(other)[0]["name"] == "SHOW_SCORE"
        assert c.points(inc) == []
        c.resume("stepOut", pid)
        step = c.event("stopped")
        assert step["reason"] == "step", step
        c.request("variables", ok=False, variablesReference=ref)
        assert c.scope(c.stack(step["threadId"])[0], "private")[1]["RESULT"] == "42"
        c.resume("continue", step["threadId"])
        assert c.event("exited")["exitCode"] == 0
        c.event("terminated")
        assert "42" in c.output.splitlines() and "@dbg" not in c.output

    with Client() as c:
        c.launch(main)
        assert c.points(main, 7)[0]["verified"]
        c.request("configurationDone")
        hit = c.event("stopped")
        assert hit["reason"] == "breakpoint"
        c.resume("stepIn", hit["threadId"])
        step = c.event("stopped")
        assert c.stack(step["threadId"])[0]["name"] == "TWICE"
        c.request("terminate")
        c.event("exited")
        c.event("terminated")

    with Client() as c:
        c.launch(main)
        assert c.points(main, 7)[0]["verified"]
        c.request("configurationDone")
        pid = c.event("stopped")["threadId"]
        c.resume("next", pid)
        assert c.event("stopped")["threadId"] == pid
        assert c.stack(pid)[0]["line"] == 8
        assert c.scope(c.stack(pid)[0], "private")[1]["RESULT"] == "42"

    main.write_text("program busy;\nglobal int n;\nbegin\n loop\n n++;\n end\nend\n")
    with Client() as c:
        c.launch(main, True)
        c.request("configurationDone")
        pid = c.event("stopped")["threadId"]
        c.resume("next", pid)
        assert c.event("stopped")["reason"] == "step"
        c.resume("continue", pid)
        c.request("pause", threadId=pid)
        assert c.event("stopped")["reason"] == "pause"
        assert "N" in c.scope(c.stack(pid)[0], "global")[1]
        c.resume("continue", pid)
        point = c.points(main, 5)[0]
        assert point["verified"]
        hit = c.event("stopped")
        assert hit["reason"] == "breakpoint" and hit["hitBreakpointIds"] == [point["id"]]
        c.points(main)
        c.resume("continue", pid)
        # Disconnect while the VM is running.

    compiler = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else ADAPTER.with_name("bgdc" + ADAPTER.suffix)
    if not compiler.exists():
        compiler = ADAPTER.parent / "core/bgdc/src" / compiler.name
    main.write_text('program direct;\nimport "mod_say";\nbegin\n say(123);\nend\n')
    subprocess.run([compiler, "-g", "-o", "test.dcb", main.name], cwd=root,
                   check=True, stdout=subprocess.PIPE)
    with Client() as c:
        c.request("initialize", adapterID="bennugd", linesStartAt1=False, columnsStartAt1=False)
        c.request("launch", program=str(root / "test.dcb"), compiler="missing-compiler")
        c.event("initialized")
        assert c.points(main, 3)[0]["verified"]
        c.request("configurationDone")
        pid = c.event("stopped")["threadId"]
        trace = c.stack(pid)
        assert trace[0]["line"] == 3 and trace[0]["column"] == 0
        c.resume("continue", pid)
        c.event("exited")
        c.event("terminated")
        assert "123" in c.output.splitlines()
    with Client() as c:
        c.launch(root / "test.dcb")
        c.request("configurationDone")
        assert c.event("exited")["exitCode"] == 0
        c.event("terminated")
    (root / "test.dcb").unlink()

    main.write_text("program invalid; begin ? end")
    with Client() as c:
        c.request("initialize", adapterID="bennugd")
        c.request("launch", ok=False, program=str(main))
        assert "error" in c.output.lower(), c.output
    assert not list(root.glob("*.dcb"))
    print("DAP integration passed")
