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
        for feature in ["ConfigurationDoneRequest","ConditionalBreakpoints","HitConditionalBreakpoints","LogPoints",
                        "DataBreakpoints","SetVariable","StepBack","ExceptionInfoRequest","EvaluateForHovers"]:
            assert capabilities["supports"+feature]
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
    # The opt-in IDE mode streams live samples between complete stops.
    with Client() as c:
        assert c.request("initialize", adapterID="bennugd")["bennuStudio"] == 1
        c.request("launch", program=str(main), cwd=str(root), stopOnEntry=True, bennuStudio=1)
        c.event("initialized")
        c.request("configurationDone")

        def studio_stop():
            tags = set()
            while True:
                if not c.events:
                    c.receive()
                    continue
                if c.events[0]["event"] == "stopped":
                    assert {"VM", "K"} <= tags, tags
                    return c.event("stopped")
                for row in c.event("bennu/telemetry")["records"]:
                    tags.add(row[0])

        start = studio_stop()
        assert start["reason"] == "entry"
        assert start["bennu"]["threads"]
        c.points(inc, 3)
        c.request("continue", threadId=start["threadId"])
        hit = studio_stop()
        assert hit["reason"] == "breakpoint"
        view = hit["bennu"]
        assert len(view["stackFrames"]) >= 3 and view["line"] == 3
        points = next(v for v in view["variables"] if v["name"] == "POINTS")
        assert points["value"] == "21"
        c.request("bennu/editVariable", scope=points["scope"], name="POINTS", value="17")
        assert any(v["name"] == "POINTS" and v["value"] == "17"
                   for v in studio_stop()["bennu"]["variables"])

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
        assert c.request("evaluate", expression="score * 2", frameId=stack[1]["id"])["result"] == "42"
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
    # A pause that arrives in the same read as the previous command must still stop the VM.
    interpreter = Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else ADAPTER.with_name("bgdi-debug" + ADAPTER.suffix)
    if not interpreter.exists():
        interpreter = ADAPTER.parent / "core/bgdi/src" / interpreter.name
    vm_dir = root / "vm"
    vm_dir.mkdir()
    (vm_dir / "busy.prg").write_text("program busy;\nglobal int n;\nbegin\n loop\n n++;\n end\nend\n")
    subprocess.run([compiler, "-g", "-o", "busy.dcb", "busy.prg"], cwd=vm_dir, check=True, stdout=subprocess.PIPE)
    vm = subprocess.Popen([interpreter, "--debug", "busy.dcb"], cwd=vm_dir, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
    timer = threading.Timer(25, vm.kill)
    timer.start()
    try:
        def vm_stop():
            for line in vm.stdout:
                if line.rstrip() == b"@dbg\tE":
                    return
            raise AssertionError("bgdi did not stop")
        vm_stop()
        vm.stdin.write(b"c\np\n")
        vm.stdin.flush()
        vm_stop()
    finally:
        timer.cancel()
        vm.kill()
        vm.wait()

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

    main.write_text("""program advanced;
import "mod_say";
global
    int n;
    int scores[2];
    string label;
begin
    n = 1;
    scores[1] = 7;
    label = "ready";
    while (n < 5)
        n++;
    end
    say(n);
end
""")
    def evaluate(c, expr, frame=None):
        args = {} if frame is None else {"frameId": frame["id"]}
        return c.request("evaluate", expression=expr, context="watch", **args)["result"]

    with Client() as c:
        c.launch(main)
        results = c.request("setBreakpoints", source={"path": str(main)}, breakpoints=[
            {"line": 12, "logMessage": "tick {n} {{ok}}"},
            {"line": 12, "condition": 'N >= 2 && label == "ready"', "hitCondition": "3"},
            {"line": 12, "condition": "n +"},
            {"line": 12, "logMessage": "bad {n"},
        ])["breakpoints"]
        assert [r["verified"] for r in results] == [True, True, False, False], results
        c.request("configurationDone")
        hit = c.event("stopped")
        assert hit["hitBreakpointIds"] == [results[1]["id"]], hit
        pid = hit["threadId"]
        frame = c.stack(pid)[0]
        assert frame["line"] == 12
        assert c.output.count("tick ") == 3 and "tick 3 {ok}" in c.output, c.output
        assert evaluate(c, "global.scores[n-2] + 3 * (n+1)", frame) == "19"
        assert evaluate(c, "n != 0 || 1 / 0") == "true"
        assert evaluate(c, 'label + "!"') == '"ready!"'
        for bad in ["n = 3", "n / 0", "absent", "n()", "scores[-1]"]:
            c.request("evaluate", ok=False, expression=bad)
        ref, values = c.scope(frame, "global")
        assert values["N"] == "3"
        c.request("setVariable", ok=False, variablesReference=ref, name="N", value="99999999999")
        assert evaluate(c, "n") == "3"
        assert c.request("setVariable", variablesReference=ref, name="n", value="8")["value"] == "8"
        assert c.scope(frame, "global")[1]["N"] == "8"
        c.request("setVariable", variablesReference=ref, name="LABEL", value='"changed"')
        assert evaluate(c, "label") == '"changed"'
        c.resume("continue", pid)
        assert c.event("exited")["exitCode"] == 0
        c.event("terminated")
        assert "9" in c.output.splitlines()

    with Client() as c:
        c.launch(main, True)
        c.request("configurationDone")
        pid = c.event("stopped")["threadId"]
        ref, _ = c.scope(c.stack(pid)[0], "global")
        info = c.request("dataBreakpointInfo", variablesReference=ref, name="n")
        assert info["dataId"] and info["accessTypes"] == ["write"]
        assert c.request("dataBreakpointInfo", variablesReference=ref, name="missing")["dataId"] is None
        point = {"dataId":info["dataId"], "accessType":"write", "condition":"n >= 2"}
        points = c.request("setDataBreakpoints", breakpoints=[point, {"dataId":"invalid"}])["breakpoints"]
        assert points[0]["verified"] and not points[1]["verified"]
        # The first write fails the condition but still completes stepIn.
        for _ in range(3):
            c.resume("stepIn", pid)
            assert c.event("stopped")["reason"] == "step"
            if evaluate(c, "n") == "1":
                break
        assert evaluate(c, "n") == "1"
        c.resume("continue", pid)
        hit = c.event("stopped")
        assert hit["reason"] == "data breakpoint" and hit["hitBreakpointIds"] == [points[0]["id"]], hit
        assert evaluate(c, "n") == "2"
        c.request("setDataBreakpoints", breakpoints=[])
        c.resume("continue", pid)
        c.event("exited")
        c.event("terminated")

    main.write_text("""program reverse_demo;
import "mod_say";
global int value;
begin
    value = 1;
    value += 2;
    value *= 4;
    value += 5;
    say(value);
end
""")
    with Client() as c:
        c.launch(main, True)
        c.request("configurationDone")
        pid = c.event("stopped")["threadId"]
        c.request("stepBack", ok=False, threadId=pid)
        c.points(main, 9)
        c.resume("continue", pid)
        c.event("stopped")
        assert evaluate(c, "value") == "17"
        old = c.stack(pid)[0]
        c.resume("stepBack", pid)
        assert c.event("stopped")["reason"] == "step"
        assert evaluate(c, "value") == "12" and c.stack(pid)[0]["line"] == 8
        c.request("scopes", ok=False, frameId=old["id"])
        previous = c.points(main, 6)[0]
        c.resume("reverseContinue", pid)
        assert c.event("stopped")["hitBreakpointIds"] == [previous["id"]]
        assert evaluate(c, "value") == "1"
        c.resume("continue", pid)
        c.event("exited")
        c.event("terminated")
        assert "17" in c.output.splitlines()

    main.write_text("""program fault;
global int divisor;
begin
    divisor = 0;
    divisor = 42 / divisor;
end
""")
    for enabled in [True, False]:
        with Client() as c:
            c.launch(main)
            c.request("setExceptionBreakpoints", filters=["runtime"] if enabled else [])
            c.request("configurationDone")
            if enabled:
                hit = c.event("stopped")
                assert hit["reason"] == "exception"
                pid = hit["threadId"]
                info = c.request("exceptionInfo", threadId=pid)
                assert "Division by zero" in info["description"] and ":5" in info["details"]["stackTrace"]
                assert evaluate(c, "divisor") == "0"
                c.request("stepBack", threadId=pid, ok=False)
                c.resume("continue", pid)
            assert c.event("exited")["exitCode"] == 1
            c.event("terminated")

    main.write_text("program invalid; begin ? end")
    with Client() as c:
        c.request("initialize", adapterID="bennugd")
        c.request("launch", ok=False, program=str(main))
        assert "error" in c.output.lower(), c.output
    assert not list(root.glob("*.dcb"))
    print("DAP integration passed")
