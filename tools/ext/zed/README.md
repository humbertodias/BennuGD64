# BennuGD debugger for Zed

A minimal Zed debugger extension that launches `bgdi-dap` and registers the
`bennugd` Debug Adapter Protocol adapter.

## Requirements

- Zed with debugger-extension support.
- `bgdi-dap` installed and executable.
- `bgdi-dap` must speak Debug Adapter Protocol over stdin/stdout.

## Install as a development extension

1. Extract this ZIP.
2. Open Zed.
3. Open the Command Palette and run **zed: install dev extension**.
4. Select the extracted `zed-bennugd` directory.
5. Restart/reload the extension if Zed requests it.

## Configure a project

Create `.zed/debug.json` in your BennuGD project:

```json
[
  {
    "label": "Debug current PRG",
    "adapter": "bennugd",
    "request": "launch",
    "program": "$ZED_FILE",
    "cwd": "$ZED_WORKTREE_ROOT"
  },
  {
    "label": "Attach to div-ide",
    "adapter": "bennugd",
    "request": "attach",
    "webRoot": "$ZED_WORKTREE_ROOT"
  }
]
```

If Zed cannot find `bgdi-dap` through `PATH`, configure its full path in the
debug adapter settings or use the `adapterPath` field in `.zed/debug.json`:

```json
{
  "label": "Debug current PRG",
  "adapter": "bennugd",
  "request": "launch",
  "program": "$ZED_FILE",
  "cwd": "$ZED_WORKTREE_ROOT",
  "adapterPath": "/opt/homebrew/bin/bgdi-dap"
}
```

## Current scope and limitations

This package ports the core DAP launch/attach registration only. It does not
yet port the VS Code-specific `bennugd.attachBrowser` command, active-editor
auto-detection, clipboard pairing prompt, or the `web-attach.js` helper.

In particular, the `attach` configuration currently starts `bgdi-dap` just
like `launch`; the adapter itself must implement the attach request. The
VS Code implementation's separate `web-attach.js --vscode` path needs a
Zed-compatible helper or a change to `bgdi-dap` before the div-ide pairing
workflow can be considered equivalent.

## Build notes

Zed compiles extensions to its WASM extension target. Install Rust and the
target/tooling required by the current Zed extension development guide.
The API dependency is pinned to the 0.7 series; adjust it if your installed
Zed release requires a different `zed_extension_api` version.

This archive is a starter source project, not a precompiled Zed extension.
