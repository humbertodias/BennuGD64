"""Drive bgdc-lsp over LSP stdio with the real compiler:
tests/lsp.py <bgdc-lsp> <bgdc> [functions.json]

With functions.json (cmake/FunctionDocs.cmake), also check that every documented
overload matches a function that the compiler exports."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading

SERVER = Path(sys.argv[1]).resolve()
COMPILER = Path(sys.argv[2]).resolve()
DOCS = Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else None

UTIL = """// helpers
function int add(int a, int b)
begin
    return a + b;
end
"""

GAME = """import "mod_say";
import "mod_math";

#define TITLE "demo"

const
    MAX_ENEMIES = 10;
end

type point
    int x;
    int y;
end

global
    int Score;
    point origin;
end

include "util.inc";

process enemy(int speed, string label)
private
    int hp = 3;
begin
    loop
        hp = add(hp, -1);
        frame;
    end
end

begin
    Score = add(1, 2);
    Score = fget_dist(0, 0, 3, 4);
    origin.x = 1;
    say(TITLE);
    enemy(5, "a");
end
"""


def uri(path):
    """The URI a client sends: the path as opened, without resolving symlinks."""
    return Path(os.path.abspath(path)).as_uri()


def where(text, needle, offset=0):
    """Line and column of needle in text, plus offset characters."""
    index = text.index(needle) + offset
    line = text.count("\n", 0, index)
    return {"line": line, "character": index - (text.rfind("\n", 0, index) + 1)}


class Client:
    def __enter__(self):
        self.proc = subprocess.Popen([SERVER, "--compiler", COMPILER],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.timer = threading.Timer(40, self.proc.kill)
        self.timer.start()
        self.id = 0
        self.diagnostics = {}
        return self

    def __exit__(self, *exc):
        try:
            if exc[0] is None:
                assert self.request("shutdown") is None
                self.notify("exit")
                assert self.proc.wait(timeout=5) == 0
        finally:
            self.timer.cancel()
            self.proc.kill()
            self.proc.wait()

    def send(self, message):
        data = json.dumps(dict(jsonrpc="2.0", **message), ensure_ascii=False).encode()
        self.proc.stdin.write(f"Content-Length: {len(data)}\r\n\r\n".encode() + data)
        self.proc.stdin.flush()

    def receive(self):
        header = self.proc.stdout.readline()
        assert header.startswith(b"Content-Length: "), header
        length = int(header.split(b":")[1])
        assert self.proc.stdout.readline() == b"\r\n"
        message = json.loads(self.proc.stdout.read(length))
        if message.get("method") == "textDocument/publishDiagnostics":
            self.diagnostics[message["params"]["uri"]] = message["params"]["diagnostics"]
        return message

    def request(self, method, **params):
        self.id += 1
        self.send(dict(id=self.id, method=method, params=params))
        while True:
            message = self.receive()
            if message.get("id") == self.id:
                assert "error" not in message, message
                return message["result"]

    def notify(self, method, **params):
        self.send(dict(method=method, params=params))

    def published(self, path):
        """Diagnostics published for path after the last notification."""
        self.diagnostics.pop(uri(path), None)
        while uri(path) not in self.diagnostics:
            self.receive()
        return self.diagnostics[uri(path)]

    def at(self, method, path, text, needle, offset=0, **extra):
        return self.request(method, textDocument={"uri": uri(path)},
                            position=where(text, needle, offset), **extra)


def names(symbols):
    return {s["name"]: s for s in symbols}


def main():
    with tempfile.TemporaryDirectory() as tmp, Client() as lsp:
        real = Path(tmp).resolve() / "jogo é"
        real.mkdir()
        # Open the workspace through a symlink, as with a home folder linked to another disk.
        root = Path(tmp).resolve() / "link"
        try:
            root.symlink_to(real, target_is_directory=True)
        except OSError:
            root = real
        game, util = root / "game.prg", root / "util.inc"
        game.write_text(GAME)
        util.write_text(UTIL)

        caps = lsp.request("initialize", processId=None, rootUri=uri(root), capabilities={})["capabilities"]
        for feature in ["hoverProvider", "definitionProvider", "documentSymbolProvider", "codeActionProvider"]:
            assert caps[feature], caps
        lsp.notify("initialized")

        lsp.notify("textDocument/didOpen",
                   textDocument=dict(uri=uri(game), languageId="bennugd", version=1, text=GAME))
        assert lsp.published(game) == []

        outline = names(lsp.request("textDocument/documentSymbol", textDocument={"uri": uri(game)}))
        assert {"TITLE", "MAX_ENEMIES", "point", "Score", "origin", "enemy"} <= outline.keys(), outline.keys()
        assert {c["name"] for c in outline["enemy"]["children"]} == {"speed", "label", "hp"}
        assert {c["name"] for c in outline["point"]["children"]} == {"x", "y"}
        assert outline["enemy"]["range"]["end"]["line"] == where(GAME, "end\n\nbegin")["line"]

        # Definition in the included file, from the main source.
        found = lsp.at("textDocument/definition", game, GAME, "add(1", 1)
        assert found[0]["uri"] == uri(util), found
        assert found[0]["range"]["start"] == where(UTIL, "add(int"), found

        # Private variables resolve inside their process.
        found = lsp.at("textDocument/definition", game, GAME, "hp = add", 0)
        assert found[0]["range"]["start"] == where(GAME, "hp = 3"), found

        hover = lsp.at("textDocument/hover", game, GAME, "Score = add")["contents"]["value"]
        assert "global int Score" in hover, hover
        hover = lsp.at("textDocument/hover", game, GAME, "say(TITLE")["contents"]["value"]
        assert "say(string text)" in hover and "mod_say" in hover, hover
        # Parameter names and descriptions from the Doxygen comment in modules/mod_say/mod_say.c.
        assert "Writes text" in hover and "- `text` — Text to write" in hover, hover
        hover = lsp.at("textDocument/hover", game, GAME, "point origin")["contents"]["value"]
        assert "int x;" in hover and "int y;" in hover, hover

        inside = {i["label"] for i in lsp.at("textDocument/completion", game, GAME, "frame;")}
        assert {"hp", "speed", "Score", "say", "add", "MAX_ENEMIES", "loop"} <= inside, inside
        outside = {i["label"] for i in lsp.at("textDocument/completion", game, GAME, "say(TITLE")}
        assert "hp" not in outside and "Score" in outside
        members = {i["label"] for i in lsp.at("textDocument/completion", game, GAME, "origin.x", 7)}
        assert members == {"x", "y"}, members

        help = lsp.at("textDocument/signatureHelp", game, GAME, "add(1, 2)", 7)
        assert help["signatures"][help["activeSignature"]]["label"] == "function int add(int a, int b)", help
        assert help["activeParameter"] == 1, help

        # A documented module function: names, and descriptions of it and its parameters.
        help = lsp.at("textDocument/signatureHelp", game, GAME, "fget_dist(0, 0, 3", 17)
        signature = help["signatures"][help["activeSignature"]]
        assert signature["label"] == "int fget_dist(int x1, int y1, int x2, int y2)", help
        assert help["activeParameter"] == 2, help
        assert signature["parameters"][2] == {"label": "int x2", "documentation": "Horizontal position of the second point"}, help
        assert "distance between two points" in signature["documentation"]["value"], help
        items = {i["label"]: i for i in lsp.at("textDocument/completion", game, GAME, "frame;")}
        assert items["fget_dist"]["detail"] == "int fget_dist(int x1, int y1, int x2, int y2)", items["fget_dist"]
        assert "`y2`" in items["fget_dist"]["documentation"]["value"], items["fget_dist"]
        # Not imported: documented too.
        assert items["rand"]["detail"] == "int rand(int min, int max) (import mod_rand)", items["rand"]
        assert "both included" in items["rand"]["documentation"]["value"], items["rand"]

        # Unsaved text with an error, then the fix.
        broken = GAME.replace("frame;", "frame +;")
        lsp.notify("textDocument/didChange", textDocument=dict(uri=uri(game), version=2),
                   contentChanges=[{"text": broken}])
        errors = lsp.published(game)
        assert errors and errors[0]["severity"] == 1, errors
        assert errors[0]["range"]["start"]["line"] == where(broken, "frame +;")["line"], errors
        # Symbols before the error stay available.
        assert "hp" in {i["label"] for i in lsp.at("textDocument/completion", game, broken, "frame +;")}
        lsp.notify("textDocument/didChange", textDocument=dict(uri=uri(game), version=3),
                   contentChanges=[{"text": GAME}])
        assert lsp.published(game) == []

        # An include is analysed through the program that includes it.
        lsp.notify("textDocument/didOpen",
                   textDocument=dict(uri=uri(util), languageId="bennugd", version=1, text=UTIL))
        assert lsp.published(util) == []
        bad = UTIL.replace("a + b", "a + missing")
        lsp.notify("textDocument/didChange", textDocument=dict(uri=uri(util), version=2),
                   contentChanges=[{"text": bad}])
        errors = lsp.published(util)
        assert errors and errors[0]["range"]["start"] == where(bad, "missing"), errors
        # The same file opened and closed under its other name leaves this one open.
        if root != real:
            other = real / "util.inc"
            lsp.notify("textDocument/didOpen",
                       textDocument=dict(uri=uri(other), languageId="bennugd", version=1, text=UTIL))
            lsp.notify("textDocument/didClose", textDocument=dict(uri=uri(other)))
            assert "hp" in {i["label"] for i in lsp.at("textDocument/completion", game, GAME, "frame;")}
            assert lsp.at("textDocument/hover", util, bad, "add(int")
        # Auto-import: exports of modules not imported yet complete after the
        # rest and add the import line after the last one, with its ";".
        items = {i["label"]: i for i in lsp.at("textDocument/completion", game, GAME, "frame;")}
        assert "additionalTextEdits" not in items["say"], items["say"]
        edit = items["rand"]["additionalTextEdits"][0]
        last = where(GAME, 'import "mod_math";', len('import "mod_math";'))
        assert edit == {"range": {"start": last, "end": last}, "newText": '\nimport "mod_rand";'}, edit
        assert items["rand"]["sortText"] > items["hp"].get("sortText", "hp"), items["rand"]

        # Quick fix for a module function called without its import; this file
        # writes imports without ";".
        loose = root / "loose.prg"
        LOOSE = 'import "mod_say"\n\nbegin\n    say(rand(1, 6));\nend\n'
        loose.write_text(LOOSE)
        lsp.notify("textDocument/didOpen",
                   textDocument=dict(uri=uri(loose), languageId="bennugd", version=1, text=LOOSE))
        errors = lsp.published(loose)
        assert errors and errors[0]["range"]["start"] == where(LOOSE, "rand("), errors
        actions = lsp.request("textDocument/codeAction", textDocument={"uri": uri(loose)},
                              range=errors[0]["range"], context={"diagnostics": errors})
        assert [a["title"] for a in actions] == ["Import mod_rand"], actions
        end = where(LOOSE, 'import "mod_say"', len('import "mod_say"'))
        assert actions[0]["edit"]["changes"][uri(loose)] == [
            {"range": {"start": end, "end": end}, "newText": '\nimport "mod_rand"'}], actions
        fixed = LOOSE.replace('import "mod_say"', 'import "mod_say"\nimport "mod_rand"')
        lsp.notify("textDocument/didChange", textDocument=dict(uri=uri(loose), version=2),
                   contentChanges=[{"text": fixed}])
        assert lsp.published(loose) == []
        assert not list(Path(tmp).rglob("*.dcb")), "an analysis wrote a DCB"
    print("LSP integration passed")


def check_docs(path):
    """Each documented overload matches a function the compiler exports."""
    docs = json.loads(path.read_text(encoding="utf-8"))
    with tempfile.TemporaryDirectory() as tmp:
        source, report = Path(tmp) / "empty.prg", Path(tmp) / "report.json"
        source.write_text("begin\nend\n")
        subprocess.run([COMPILER, "--symbols", report, source], cwd=tmp, check=True, capture_output=True)
        data = json.loads(report.read_text(encoding="utf-8"))
    exported = set()
    for s in data.get("symbols", []) + data.get("available", []):
        if s.get("kind") == "sysproc":
            signature = s["signature"]
            exported.add((s["name"], signature[signature.index("(") + 1:-1]))
    problems = []
    for name, overloads in docs.items():
        for overload in overloads:
            params = overload.get("params", [])
            if any(not p.get("name") for p in params):
                problems.append(f"{name}: a parameter has no name")
            types = ", ".join(p.get("type", "") for p in params)
            if (name, types) not in exported:
                problems.append(f"{name}({types}) is not exported")
    assert not problems, "\n".join(problems)
    print(f"Function documentation matches the exports ({len(docs)} functions)")


main()
if DOCS:
    check_docs(DOCS)
