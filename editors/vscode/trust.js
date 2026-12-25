// Which `av` the extension starts, and what a workspace may decide about it (VS Code's workspace trust).
const path = require("path");
const fs = require("fs");

function isFile(p) {
  try {
    return fs.statSync(p).isFile();
  } catch {
    return false;
  }
}

// An old VS Code without workspace trust counts as trusted, as it did before.
function trusted(vscode) {
  return vscode.workspace.isTrusted !== false;
}

function folders(vscode) {
  return (vscode.workspace.workspaceFolders || []).map((f) => f.uri.fsPath);
}

// Whether `p` is `dir` or inside it (case-insensitive on Windows).
function within(p, dir, P, win) {
  const norm = (s) => {
    const r = P.resolve(s);
    return win ? r.toLowerCase() : r;
  };
  const rel = P.relative(norm(dir), norm(p));
  return rel === "" || (!rel.startsWith("..") && !P.isAbsolute(rel));
}

// `av` on the PATH, as an absolute path.
function onPath(env, platform, inWorkspace) {
  const win = platform === "win32";
  const P = win ? path.win32 : path.posix;
  const list = (env.PATH || env.Path || "").split(win ? ";" : ":");
  const names = win ? ["av.com", "av.exe"] : ["av"];
  for (let dir of list) {
    dir = dir.trim().replace(/^"(.*)"$/, "$1");
    if (!dir || !P.isAbsolute(dir) || inWorkspace(dir)) continue;
    for (const n of names) {
      const p = P.join(dir, n);
      if (isFile(p)) return p;
    }
  }
  return null;
}

// The compiler to start, or null when there is none that may be started.
function chooseCompiler(vscode, platform = process.platform, env = process.env) {
  const win = platform === "win32";
  const P = win ? path.win32 : path.posix;
  const open = folders(vscode);
  const inWorkspace = (p) => open.some((f) => within(p, f, P, win));
  const cfg = vscode.workspace.getConfiguration("aevium");
  if (trusted(vscode)) {
    const configured = cfg.get("compilerPath");
    if (configured && configured !== "av") return configured;
    const exe = win ? "av.exe" : "av";
    for (const folder of open) {
      const candidate = P.join(folder, "bin", exe);
      if (isFile(candidate)) return candidate;
    }
    return onPath(env, platform, () => false) || "av";
  }
  const seen = cfg.inspect ? cfg.inspect("compilerPath") : null;
  const mine = seen && seen.globalValue;
  if (mine && mine !== "av" && P.isAbsolute(mine) && !inWorkspace(mine)) return mine;
  return onPath(env, platform, inWorkspace);
}

// What `aevium.explain` accepts: an error or warning code (a hover link from a source file's own
// documentation must not hand the compiler other arguments).
function isCode(code) {
  return typeof code === "string" && /^[A-Z][0-9]{3,5}$/.test(code);
}

module.exports = { chooseCompiler, trusted, isCode, onPath, within };
