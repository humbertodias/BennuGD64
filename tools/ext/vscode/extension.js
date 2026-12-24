const vscode = require('vscode');
const fs = require('node:fs');
const path = require('node:path');
const { LanguageClient } = require('vscode-languageclient/node');

// bgdi-dap and bgdc-lsp: the configured path, PATH, or a build folder in the workspace.
function findTool(folder, name, setting, hint) {
    const configured = vscode.workspace.getConfiguration('bennugd').get(setting);
    const exe = process.platform === 'win32' ? name + '.exe' : name;
    // A build inside the open workspace comes before an installation on PATH.
    const dirs = [];
    if (folder) {
        for (const build of ['build-static', 'build-shared', 'build-dap', 'build-unified', 'build']) {
            for (const sub of ['stage', '', 'Release', 'Debug'])
                dirs.push(path.join(folder.uri.fsPath, build, sub));
        }
    }
    dirs.push(...(process.env.PATH || '').split(path.delimiter).filter(p => path.isAbsolute(p)));
    if (process.platform === 'darwin') dirs.push('/opt/homebrew/bin', '/usr/local/bin');
    const candidates = configured ? [configured] : dirs.map(dir => path.join(dir, exe));
    for (const file of candidates) {
        try {
            if (!path.isAbsolute(file) || !fs.statSync(file).isFile()) continue;
            fs.accessSync(file, fs.constants.X_OK);
            return file;
        } catch { /* Missing or inaccessible executable. */ }
    }
    throw new Error(configured ? 'Cannot execute bennugd.' + setting + ': ' + configured : hint);
}

function findAdapter(folder) {
    return findTool(folder, 'bgdi-dap', 'adapterPath',
        'Install bgdi-dap with bgdc and bgdi-debug on PATH or set bennugd.adapterPath in Settings.');
}

// Completion, go to definition, hover, outline and errors from bgdc-lsp.
let client;
async function startLanguageServer() {
    const folder = vscode.workspace.workspaceFolders?.[0];
    const settings = vscode.workspace.getConfiguration('bennugd');
    let server;
    try {
        server = findTool(folder, 'bgdc-lsp', 'serverPath',
            'Install bgdc-lsp with bgdc on PATH or set bennugd.serverPath in Settings.');
    } catch (e) {
        vscode.window.showWarningMessage('BennuGD64 language features are off. ' + e.message);
        return;
    }
    client = new LanguageClient('bennugd', 'BennuGD64', { command: server }, {
        documentSelector: [{ scheme: 'file', language: 'bennugd' }],
        initializationOptions: {
            compiler: settings.get('compilerPath') || undefined,
            mainFile: settings.get('mainFile') || undefined
        }
    });
    await client.start();
}

async function stopLanguageServer() {
    const running = client;
    client = undefined;
    if (running) await running.stop();
}

function activate(context) {
    startLanguageServer();
    context.subscriptions.push(
        { dispose: stopLanguageServer },
        vscode.workspace.onDidChangeConfiguration(async e => {
            if (['serverPath', 'compilerPath', 'mainFile'].some(key => e.affectsConfiguration('bennugd.' + key))) {
                await stopLanguageServer();
                await startLanguageServer();
            }
        })
    );
    const provider = {
        resolveDebugConfiguration(folder, config) {
            if (!config.type) {
                const doc = vscode.window.activeTextEditor?.document;
                if (doc?.languageId !== 'bennugd') return undefined;
                if (doc.uri.scheme !== 'file') {
                    vscode.window.showErrorMessage('Save the PRG to disk before debugging.');
                    return undefined;
                }
                Object.assign(config, { type: 'bennugd', request: 'launch',
                    name: 'Debug current PRG', program: doc.uri.fsPath });
            }
            return config;
        },
        resolveDebugConfigurationWithSubstitutedVariables(folder, config) {
            const root = folder?.uri.fsPath;
            if (config.request === 'attach') {
                config.webRoot = path.resolve(root || process.cwd(), config.webRoot || '.');
                return config;
            }
            if (root && config.cwd) config.cwd = path.resolve(root, config.cwd);
            if (config.program && !path.isAbsolute(config.program) && (config.cwd || root))
                config.program = path.resolve(config.cwd || root, config.program);
            return config;
        }
    };
    context.subscriptions.push(
        vscode.commands.registerCommand('bennugd.attachBrowser', async () => {
            const folders = vscode.workspace.workspaceFolders || [];
            const folder = folders.length > 1 ? await vscode.window.showWorkspaceFolderPick() : folders[0];
            if (!folder) {
                if (!folders.length) vscode.window.showErrorMessage('Open the local game folder first.');
                return;
            }
            return vscode.debug.startDebugging(folder, {
                name: 'Attach to div-ide', type: 'bennugd', request: 'attach',
                webRoot: folder.uri.fsPath
            });
        }),
        vscode.debug.onDidReceiveDebugSessionCustomEvent(async e => {
            if (e.session.type !== 'bennugd' || e.event !== 'bennu/pair') return;
            const action = await vscode.window.showInformationMessage(
                'In div-ide, start debugging with F5 and select Debug → External debugger. Pair within two minutes.',
                'Copy pairing code');
            if (action) await vscode.env.clipboard.writeText(e.body.code);
        }),
        vscode.debug.registerDebugConfigurationProvider('bennugd', provider),
        vscode.debug.registerDebugAdapterDescriptorFactory('bennugd', {
            createDebugAdapterDescriptor(session) {
                if (session.configuration.request === 'attach')
                    return new vscode.DebugAdapterExecutable(process.execPath,
                        [context.asAbsolutePath('web-attach.js'), '--vscode'],
                        {env: {ELECTRON_RUN_AS_NODE: '1'}});
                return new vscode.DebugAdapterExecutable(findAdapter(session.workspaceFolder));
            }
        })
    );
}
module.exports = { activate, deactivate: stopLanguageServer };
