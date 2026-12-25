// The Aevium debugger in VS Code: the debug type `aevium` runs `av debug --dap`, with the same compiler the
// rest of the extension uses.
const vscode = require("vscode");
const path = require("path");
const { trusted } = require("./trust");

function activate(context, { compiler }) {
  // F5 without a launch.json: debug the file in the editor.
  const provider = {
    provideDebugConfigurations(folder) {
      return [
        { type: "aevium", request: "launch", name: "Debug this file", program: "${file}", cwd: folder ? folder.uri.fsPath : "${fileDirname}" },
      ];
    },
    resolveDebugConfiguration(folder, config) {
      // Debugging runs the folder's program: only in a trusted workspace; trust.js
      if (!trusted(vscode)) {
        vscode.window.showInformationMessage("Aevium: debugging needs a trusted workspace (this folder's code would run).");
        return undefined;
      }
      if (!config.type && !config.request && !config.name) {
        const ed = vscode.window.activeTextEditor;
        if (!ed || ed.document.languageId !== "aevium") {
          vscode.window.showInformationMessage("Aevium: open an .av file to debug it, or add a launch configuration.");
          return undefined;
        }
        config.type = "aevium";
        config.name = "Debug this file";
        config.request = "launch";
        config.program = ed.document.fileName;
      }
      if (!config.program) {
        const ed = vscode.window.activeTextEditor;
        // Inside a project, `av debug` finds the entry from control/package.avm by itself
        if (ed && ed.document.languageId === "aevium") config.program = ed.document.fileName;
      }
      if (!config.cwd) {
        config.cwd = folder ? folder.uri.fsPath : config.program ? path.dirname(config.program) : undefined;
      }
      return config;
    },
  };
  const factory = {
    createDebugAdapterDescriptor() {
      const exe = compiler();
      if (!trusted(vscode) || !exe) return undefined;
      return new vscode.DebugAdapterExecutable(exe, ["debug", "--dap"]);
    },
  };
  context.subscriptions.push(
    vscode.debug.registerDebugConfigurationProvider("aevium", provider),
    vscode.debug.registerDebugAdapterDescriptorFactory("aevium", factory),
    vscode.commands.registerCommand("aevium.debug", async (uri) => {
      const ed = vscode.window.activeTextEditor;
      const file = uri && uri.fsPath ? uri.fsPath : ed && ed.document.languageId === "aevium" ? ed.document.fileName : null;
      if (!file) return;
      if (!trusted(vscode)) {
        vscode.window.showInformationMessage("Aevium: debugging needs a trusted workspace (this folder's code would run).");
        return;
      }
      const doc = vscode.workspace.textDocuments.find((d) => d.fileName === file);
      if (doc && doc.isDirty) await doc.save();
      const folder = vscode.workspace.getWorkspaceFolder(vscode.Uri.file(file));
      await vscode.debug.startDebugging(folder, {
        type: "aevium",
        request: "launch",
        name: `Debug ${path.basename(file)}`,
        program: file,
        cwd: folder ? folder.uri.fsPath : path.dirname(file),
      });
    })
  );
}

module.exports = { activate };
