# Debug BennuGD64 with a DAP client

`bgdi-dap` is a standalone [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/overview)
server for desktop games. It reads framed JSON requests from stdin and writes
DAP responses and events to stdout. Start one adapter per session. It launches
the game itself, locally or over SSH, or attaches over TCP to a game that is
already waiting for a debugger. No Qt or IDE plugin is required.

## Build and test

From the repository root on a desktop host with the static build prerequisites:

```sh
cmake --preset static -B build-dap
cmake --build build-dap --target bgdi-dap
ctest --test-dir build-dap -R dap.integration --output-on-failure
cmake --install build-dap --prefix "$PWD/build-dap/stage"
```

Install the matching `bgdc`, `bgdi-debug` and `bgdi-dap` together; the adapter starts `bgdi-debug`. Static desktop
builds with the compiler and debugger enabled build the adapter by default.
Use `-DBENNUGD_BUILD_DAP=OFF` to omit it. The C++17 target uses SDL3 and
nlohmann/json 3.11 or newer. CMake downloads a pinned release if needed.
The integration test uses Python 3.9 or newer and real child processes.

## VS Code

Install the [BennuGD64 extension](https://github.com/humbertodias/BennuGD64-extensions/blob/main/vscode/README.md), open a saved
PRG in a trusted workspace and press F5. Use the native Run and Debug view
for breakpoints, watches, variables and process stacks.

## Example client

For [nvim-dap](https://github.com/mfussenegger/nvim-dap/blob/master/doc/dap.txt),
put the installed directory on PATH and configure a stdio adapter:

```lua
local dap = require("dap")
dap.adapters.bennugd = { type = "executable", command = "bgdi-dap" }
dap.configurations.bennugd = {
  {
    type = "bennugd",
    request = "launch",
    name = "Debug current BennuGD program",
    program = "${file}",
    cwd = "${fileDirname}",
    stopOnEntry = true,
  },
}
```

Set the PRG buffer's filetype to `bennugd` or change the configuration key
to match your filetype. Other editors may require an extension to register
the adapter. The executable alone does not register a VS Code debug type.

## Launch options

| Property | Meaning |
| --- | --- |
| `program` | Required path to the main PRG or a DCB built with `bgdc -g`. |
| `cwd` | Game and compiler working directory. Defaults to the program directory. Relative program paths resolve against an explicit cwd. |
| `stopOnEntry` | Pause on the first statement. Defaults to false. |
| `args` | Array of strings passed after the DCB. |
| `compiler`, `interpreter` | Optional executable paths. The defaults use matching sibling tools, build-tree binaries or PATH. |
| `remote` | Run the game on another machine through ssh. See [Remote launch over SSH](#remote-launch-over-ssh). |

Only launch trusted games and tools. For PRG input the adapter invokes
`bgdc -g` with the source directory and cwd as include paths. It writes a
temporary DCB and removes it at session end. Compiler diagnostics and game
output arrive as DAP output events.

## Remote launch over SSH

Add `remote` to a launch to run the game on another machine, such as a Linux
PC or a Raspberry Pi, while the editor and `bgdi-dap` stay on yours:

```json
{
  "request": "launch",
  "program": "main.prg",
  "cwd": "${workspaceFolder}",
  "remote": {
    "ssh": "pi@raspberrypi.local",
    "env": { "DISPLAY": ":0" }
  }
}
```

The adapter compiles the PRG here, packs the files of `cwd` and the DCB with
`tar`, extracts them in a directory on the remote machine through `ssh` and
then runs `bgdi-debug --debug` there through a second `ssh` connection. The
debugger protocol and the game output travel over that connection. Because
the DCB is built locally, its source paths are the editor's paths and
breakpoints need no mapping.

| Property | Meaning |
| --- | --- |
| `ssh` | Required destination: `host`, `user@host` or a `Host` from your ssh configuration. |
| `options` | Array of extra ssh arguments, such as `["-p", "2222", "-i", "/home/me/.ssh/game_key"]`. No shell expands them, so write full paths. |
| `directory` | Remote directory for the files, absolute or relative to the remote home (`~` is not expanded). It is created if needed and kept after the session. By default the adapter creates a temporary directory and removes it at the end. |
| `files` | Array of paths relative to `cwd` to upload. Defaults to `["."]`, the whole directory. |
| `interpreter` | Remote `bgdi-debug` command. Defaults to `bgdi-debug` on the remote PATH. |
| `env` | Object of environment variables for the game, such as `DISPLAY` for the remote desktop. |
| `command` | Local ssh executable. Defaults to `ssh`. |

Requirements and limits:

- The adapter runs ssh with `BatchMode=yes`, so it cannot ask for a password.
  Use key authentication or an ssh agent, and connect once from a terminal to
  accept the host key.
- The local machine needs `ssh` and `tar`. The remote machine needs a POSIX
  `sh`, `tar` and `mktemp`, and a `bgdi-debug` of the same version as the local
  `bgdc`, because they share the DCB format.
- A game started over ssh has no desktop session by default. On Linux, set
  `DISPLAY` (X11) or `WAYLAND_DISPLAY` and `XDG_RUNTIME_DIR` in `env` for the
  user logged in at the remote screen.
- Ending the session closes the connection, which ends the remote game.
- `embedded` (the shared Game Preview) needs a local game and is refused.
- Every launch uploads `files` again. Point `files` at what the game reads to
  keep uploads small. The upload finishes before the adapter waits for the
  first stop.

## Attach over TCP

Start the game with `bgdi-debug --debug --listen` and send `attach` instead of
`launch`. Use this when something else starts the game, such as a script, a
launcher or a terminal on another machine:

```sh
bgdc -g main.prg
bgdi-debug --debug --listen 4711 main.dcb
```

The interpreter prints `waiting for a debugger on 127.0.0.1:4711` and waits
before it opens the window, so breakpoints on the first statements are hit.
With `--listen-nowait` instead, the game starts at once and a debugger can
attach to it later; it pauses at the next statement to deliver a stop, then
resumes unless `stopOnEntry` is set. Then attach:

```json
{
  "request": "attach",
  "port": 4711,
  "cwd": "${workspaceFolder}",
  "stopOnEntry": true
}
```

| Property | Meaning |
| --- | --- |
| `port` | Required TCP port given to `--listen`. |
| `host` | Address of the game. Defaults to `127.0.0.1`. |
| `cwd` | Folder the DCB was compiled from. Relative source paths in the DCB resolve against it. Defaults to the adapter's working directory. |
| `stopOnEntry` | Pause on the first statement. Defaults to false. |

The session then behaves like a launch: breakpoints, stepping, watches,
data breakpoints and reverse execution all work, and game output appears as
output events.

- `disconnect` detaches: the game drops all breakpoints, runs on and listens
  again on the same port, so you can attach again later. `disconnect` with
  `terminateDebuggee: true`, or `terminate`, ends the game instead. The exit
  code is reported as 0, because it does not travel over the connection.
- While no debugger is attached, game output goes to the terminal that
  started the game. While one is attached it goes to the debug console.
- The game serves one debugger at a time and closes the port while one is
  attached.
- If nothing listens yet, the adapter retries for 5 seconds, so a script can
  start the game and attach at once.
- The DCB is compiled where the game runs, so its source paths are the ones
  `bgdc` saw. Compile with relative paths from the project folder and set
  `cwd` to the editor's copy of that folder. Absolute paths only match when
  both machines use the same folder.
- `--listen` is available on Linux and macOS. On Windows the interpreter
  refuses it; the adapter can still attach from Windows to a game on another
  machine.
- By default the game only accepts connections from the same machine. To
  debug a game on another device, listen on its network address, for example
  `--listen 0.0.0.0:4711`, and set `host` to that device. Only do this on a
  network you trust: the connection has no authentication, and anyone who
  connects controls the game. For an untrusted network, keep `127.0.0.1` and
  forward the port through ssh: `ssh -L 4711:127.0.0.1:4711 pi@raspberrypi.local`.
- The div-ide profile (`bennuStudio`) needs `launch`.

For nvim-dap, add a configuration for the stdio adapter defined above:

```lua
table.insert(dap.configurations.bennugd, {
  type = "bennugd",
  request = "attach",
  name = "Attach to bgdi-debug --listen",
  port = 4711,
  cwd = "${workspaceFolder}",
})
```

## Session behavior

After `initialize` and `launch` (or `attach`), wait for `initialized`, send
`setBreakpoints` for each source and finish with `configurationDone`.
Each list replaces all breakpoints for that source. Empty lists clear them.
Only executable lines in the loaded bytecode are verified. Changes made
while running use a brief internal pause to update the VM.

Use `continue`, `pause`, `next`, `stepIn`, `stepOut`, `terminate` and
`disconnect` for execution control. A stop suspends the whole VM. Each
BennuGD process appears as a logical thread. Inspect any stopped process
with `threads`, `stackTrace`, `scopes` and `variables`. Step the active
process. Frame and variable references expire on resume.

## Breakpoints and logpoints

Source breakpoints accept a `condition` such as `score >= 10 && lives > 0`.
Use `hitCondition` with `5` or `==5` for the fifth visit, `>=5` from the
fifth visit onward, or `%5` for every fifth visit. A `logMessage` such as
`Score {score}, next {score + 1}` prints to the debug console without
suspending execution. Use `{{` and `}}` for literal braces. A separate
breakpoint on the same line can still stop the program.

While stopped, pass a scope's `variablesReference` and variable name to
`dataBreakpointInfo`. Send the returned session-specific `dataId` in
`setDataBreakpoints` with access type `write`. Replace the entire list
while configuring or stopped. Send an empty list to clear it. The VM
tracks up to 32 values at statement boundaries. Writes that leave the
same value or revert before the next check are invisible.

## Watches and edits

Use `evaluate` with an optional `frameId` for watches and hovers.
Expressions are case-insensitive and read-only. They support scope
prefixes, fields, array indices, arithmetic, comparisons and short-circuit
logic. Try `global.scores[n + 1] >= 10`. Function calls are unavailable.

Array elements and struct fields appear as named entries. Use
`setVariable` with a scope reference, entry name and decimal number or
string. JSON quotes can delimit strings. The VM validates the type and
range. VM local fields are read-only.

## Runtime errors and reverse execution

The default `runtime` filter stops on fatal VM errors. Use `exceptionInfo`
and `stackTrace` before continuing to exit. Edits and rewind are disabled
at a fault. To skip the stop, send `setExceptionBreakpoints` with an empty
`filters` list. The program still exits with an error.

Use `stepBack` on the active thread to undo one statement.
`reverseContinue` searches backward for a matching source or data
breakpoint, stopping at the oldest available checkpoint if none matches.
Reverse traversal does not increment hit counters or replay log output.
The VM retains up to 64 checkpoints in the current process. Process
switches, native calls, frame boundaries and string writes can invalidate
history. With no earlier checkpoint the request fails and execution stays
paused. Refresh frames and scopes after each successful rewind.

The native adapter launches games locally or [over SSH](#remote-launch-over-ssh), or [attaches over TCP](#attach-over-tcp). To attach a stdio DAP client
to an existing browser VM use the [loopback bridge](https://github.com/humbertodias/BennuGD64-extensions/blob/main/vscode/README.md#attach-to-a-browser-game).
The browser retains ownership of the interpreter and Game Preview.

## Web IDE

The browser IDE in `ports/wasm/ide` debugs with the same protocol. A browser
cannot start `bgdi-dap`, so `dap-adapter.js` ports its standard path (all of
the above except the div-ide profile) and runs in the page; `dap-expression.js`
ports the expression, condition and logpoint rules. The adapter drives
`bgdi-debug.js --debug` in the game frame (`run.html?debug=1`): `@dbg` records
arrive by `postMessage`, and commands go back through `globalThis.debugCommands`
and `globalThis.debugPause`. `debug-ui.js` is the client, laid out like VS Code:

- **Debug** (F5) compiles with `-g` and starts; the floating toolbar has
  Continue/Pause (F5/F6), Step Over (F10), Step Into (F11), Step Out (⇧F11),
  Step Back, Reverse Continue, Restart (Ctrl/⌘⇧F5) and Stop (⇧F5).
- **Breakpoints** are set in the gutter (click, or F9 on the cursor's line).
  Right-click adds a conditional breakpoint, a hit count or a logpoint, and
  edits, disables or removes one. They follow edits to the file.
- **Run and Debug** beside the Explorer shows Variables (double-click edits,
  the menu adds a watch or a data breakpoint), Watch, Call Stack (one thread
  per process) and Breakpoints, with the runtime errors filter.
- **Debug Console** beside the Terminal shows the program's output, logpoints
  and stops, and evaluates expressions while paused. Hovering a name while
  paused shows its value.

The debug keys work while the editor has focus. The game frame takes the
keyboard when it is clicked, and after a restart; use the toolbar then.

## div-ide desktop profile

The optional capability `bennuStudio: 1` enables div-ide to request the
same profile in `launch`, with `stopOnEntry: true` and optional
`embedded: true` for the shared Game Preview. Other clients omit the
profile and continue using the standard pull-based inspection requests.

After `configurationDone`, this profile streams `bennu/telemetry` batches
for the visual debugger, profiler, recording and VM replay. Each `stopped`
event includes a consistent `body.bennu` view of the selected frame, threads,
stack, variables and data point metadata. The IDE applies its own breakpoint
rules and logs to the source locations sent through `setBreakpoints`.
Standard continue, pause, step and stepBack requests control execution.

The additional requests are `bennu/selectProcess`, `bennu/selectFrame`,
`bennu/editVariable`, `bennu/toggleDataBreakpoint`, `bennu/nextFrame`,
`bennu/saveSnapshot`, `bennu/restoreSnapshot`, `bennu/resourceChunk`
and `bennu/seek`. Replay uses a separate adapter until validation succeeds.
