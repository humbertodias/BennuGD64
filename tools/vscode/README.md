# BennuGD64 for VS Code

Open a saved `.prg`, set a breakpoint on an executable line and press
**F5**. Choose **BennuGD64** if prompted. The extension supplies syntax
highlighting, comment toggling, bracket pairs and a launch configuration
for the active file. Debugging requires a trusted desktop workspace.

Install matching `bgdi-dap`, `bgdc` and `bgdi` binaries together using the
[build instructions](../../doc/dap.md). The VSIX contains no runtime.
Discovery checks PATH, common macOS installation directories and the open
workspace's build-dap, build-unified and build directories (including
stage, Debug and Release). For other locations, set **BennuGD: Adapter Path**
(`bennugd.adapterPath`) to the absolute executable path in User Settings.
Restart VS Code after changing PATH.

Use **Run and Debug** to inspect Variables, Watch and Call Stack. Each
game process appears as a thread. Right-click a breakpoint for conditions,
hit counts or log messages. Inspect output in the Debug Console. Reverse
stepping requires available VM history.

For a fixed entry point while editing other files, add this to
`.vscode/launch.json` and adjust the paths to your project.

```json
{
  "version": "0.2.0",
  "configurations": [{
    "name": "Debug game",
    "type": "bennugd",
    "request": "launch",
    "program": "${workspaceFolder}/code/main.prg",
    "cwd": "${workspaceFolder}",
    "stopOnEntry": true
  }]
}
```

## Package and test

From this directory, with Node.js and the VS Code CLI installed, run

```sh
npx @vscode/vsce package --no-dependencies
code --install-extension bennugd64-0.1.0.vsix
```

To run the extension host test, put the three tools on PATH and use a
fresh test profile. Trust only the included demo folder when prompted.

```sh
tmp=$(mktemp -d)
mkdir "$tmp/game"
cp demo.prg "$tmp/game/"
code --new-window --disable-extensions --user-data-dir "$tmp/profile" \
  --extensionDevelopmentPath="$PWD" --extensionTestsPath="$PWD/test.js" "$tmp/game"
```

The test invokes the F5 command without launch.json, stops at line 6,
checks the stack, scopes and a watch expression, then resumes to exit.
