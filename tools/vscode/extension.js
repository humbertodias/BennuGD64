const vscode = require('vscode');
const fs = require('node:fs');
const path = require('node:path');

function findAdapter(folder) {
    const configured = vscode.workspace.getConfiguration('bennugd').get('adapterPath');
    const exe = process.platform === 'win32' ? 'bgdi-dap.exe' : 'bgdi-dap';
    const dirs = (process.env.PATH || '').split(path.delimiter).filter(p => path.isAbsolute(p));
    if (process.platform === 'darwin') dirs.push('/opt/homebrew/bin', '/usr/local/bin');
    if (folder) {
        for (const build of ['build-dap', 'build-unified', 'build']) {
            for (const sub of ['stage', '', 'Release', 'Debug'])
                dirs.push(path.join(folder.uri.fsPath, build, sub));
        }
    }
    const candidates = configured ? [configured] : dirs.map(dir => path.join(dir, exe));
    for (const file of candidates) {
        try {
            if (!path.isAbsolute(file) || !fs.statSync(file).isFile()) continue;
            fs.accessSync(file, fs.constants.X_OK);
            return file;
        } catch { /* Missing or inaccessible executable. */ }
    }
    throw new Error(configured ? 'Cannot execute bennugd.adapterPath: ' + configured :
        'Install bgdi-dap with bgdc and bgdi on PATH or set bennugd.adapterPath in Settings.');
}

function activate(context) {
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
            if (root && config.cwd) config.cwd = path.resolve(root, config.cwd);
            if (config.program && !path.isAbsolute(config.program) && (config.cwd || root))
                config.program = path.resolve(config.cwd || root, config.program);
            return config;
        }
    };
    context.subscriptions.push(
        vscode.debug.registerDebugConfigurationProvider('bennugd', provider),
        vscode.debug.registerDebugAdapterDescriptorFactory('bennugd', {
            createDebugAdapterDescriptor(session) {
                return new vscode.DebugAdapterExecutable(findAdapter(session.workspaceFolder));
            }
        })
    );
}
module.exports = { activate };
