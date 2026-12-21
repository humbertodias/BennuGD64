# Debug BennuGD64 with a DAP client

`bgdi-dap` is a standalone [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/overview)
server for desktop games. It reads framed JSON requests from stdin and writes
DAP responses and events to stdout. Start one adapter per launch. No Qt, IDE
plugin or network listener is required by the adapter.

## Build and test

From the repository root on a desktop host with the static build prerequisites:

```sh
cmake --preset static -B build-dap
cmake --build build-dap --target bgdi-dap
ctest --test-dir build-dap -R dap.integration --output-on-failure
cmake --install build-dap --prefix "$PWD/build-dap/stage"
```

Install the matching `bgdc`, `bgdi` and `bgdi-dap` together. Static desktop
builds with the compiler and debugger enabled build the adapter by default.
Use `-DBENNUGD_BUILD_DAP=OFF` to omit it. The C++17 target uses SDL3 and
nlohmann/json 3.11 or newer. CMake downloads a pinned release if needed.
The integration test uses Python 3.9 or newer and real child processes.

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

Only launch trusted games and tools. For PRG input the adapter invokes
`bgdc -g` with the source directory and cwd as include paths. It writes a
temporary DCB and removes it at session end. Compiler diagnostics and game
output arrive as DAP output events.

## Session behavior

After `initialize` and `launch`, wait for `initialized`, send
`setBreakpoints` for each source and finish with `configurationDone`.
Each list replaces all breakpoints for that source. Empty lists clear them.
Only executable lines in the loaded bytecode are verified. Changes made
while running use a brief internal pause to update the VM.

Use `continue`, `pause`, `next`, `stepIn`, `stepOut`, `terminate` and
`disconnect` for execution control. A stop suspends the whole VM. Each
BennuGD process appears as a logical thread. Inspect any stopped process
with `threads`, `stackTrace`, `scopes` and `variables`. Step the active
process. Frame and variable references expire on resume.

This version supports local launch and unconditional source breakpoints.
Variables are read-only. Array elements and struct fields appear as named
entries. Attach, conditional breakpoints, expression evaluation, reverse
execution and the visual debugger are outside this first DAP implementation.
