const vscode = require('vscode');
const assert = require('node:assert/strict');

exports.run = async function () {
    const uri = vscode.Uri.joinPath(vscode.workspace.workspaceFolders[0].uri, 'demo.prg');
    const doc = await vscode.workspace.openTextDocument(uri);
    await vscode.window.showTextDocument(doc);
    assert.equal(doc.languageId, 'bennugd');
    const bp = new vscode.SourceBreakpoint(new vscode.Location(uri, new vscode.Position(5, 0)));
    vscode.debug.addBreakpoints([bp]);
    let timer;
    const timeout = new Promise((_, reject) => {
        timer = setTimeout(() => reject(new Error('Debug session timed out')), 18000);
    });
    const stopped = new Promise(resolve => {
        vscode.debug.registerDebugAdapterTrackerFactory('bennugd', {
            createDebugAdapterTracker(session) {
                return { onDidSendMessage(message) {
                    if (message.event === 'stopped') resolve([session, message.body]);
                }};
            }
        });
    });
    try {
        await Promise.race([vscode.commands.executeCommand('workbench.action.debug.start'), timeout]);
        const [session, event] = await Promise.race([stopped, timeout]);
        assert.equal(event.reason, 'breakpoint');
        const {stackFrames} = await session.customRequest('stackTrace', {threadId: event.threadId});
        assert.equal(stackFrames[0].line, 6);
        const frameId = stackFrames[0].id;
        const {scopes} = await session.customRequest('scopes', {frameId});
        assert.ok(scopes.length);
        const watch = await session.customRequest('evaluate', {frameId, expression: 'score + 1', context: 'watch'});
        assert.equal(watch.result, '42');
        const done = new Promise(resolve => vscode.debug.onDidTerminateDebugSession(resolve));
        await session.customRequest('continue', {threadId: event.threadId});
        await Promise.race([done, timeout]);
        console.log('BennuGD64 VS Code integration passed');
    } finally {
        clearTimeout(timer);
        vscode.debug.removeBreakpoints([bp]);
        await vscode.debug.stopDebugging();
    }
};
