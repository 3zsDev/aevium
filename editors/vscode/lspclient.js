// A minimal Language Server Protocol client for `av lsp` (no npm dependencies).
const { spawn } = require("child_process");

class LspError extends Error {
  constructor(message, code) {
    super(message);
    this.code = code;
  }
}

// A server that ended by itself this many times within this time is not started again until the first of
// those is longer ago.
const MAX_ENDS = 3;
const ENDS_WITHIN = 10 * 60 * 1000;

// `vscode` is passed in so this file can also be loaded by plain node (for tests). `onMessage(text)`:
// something the user should see (the server's `window/showMessage`, or that it is not started again).
function createClient({ compiler, workspaceRoot, onMissing, uriOf, onMessage = () => {}, now = () => Date.now() }) {
  let child = null;
  let starting = null; // Promise<boolean> while the server is starting or running
  let started = null; // path of the compiler the running server was started from
  let nextId = 1;
  let buffer = Buffer.alloc(0);
  const pending = new Map(); // id -> { resolve, reject, done }
  const synced = new Map(); // uri -> { version, opened }
  let ends = []; // when the server ended without being asked to
  let toldEnds = false;
  let errors = ""; // the end of what the running server wrote to stderr
  let told = false; // it sent a message of its own
  let extras = {}; // what the running server offers besides the protocol (`capabilities.experimental`)

  // Has the server ended by itself too often lately?
  function tooManyEnds() {
    ends = ends.filter((t) => now() - t < ENDS_WITHIN);
    if (ends.length < MAX_ENDS) {
      toldEnds = false;
      return false;
    }
    if (!toldEnds) {
      toldEnds = true;
      onMessage(`the Aevium language server ended ${ends.length} times in the last ${Math.round(ENDS_WITHIN / 60000)} minutes and is not started again for now (outline, references, rename and formatting wait; errors and hovers still work)`);
    }
    return true;
  }

  function failAll(why) {
    for (const [, p] of pending) {
      p.done();
      p.reject(new LspError(why, -1));
    }
    pending.clear();
  }

  function write(msg) {
    if (!child || !child.stdin.writable) return;
    const body = Buffer.from(JSON.stringify(msg), "utf8");
    child.stdin.write(Buffer.concat([Buffer.from(`Content-Length: ${body.length}\r\n\r\n`, "ascii"), body]));
  }

  function onData(chunk) {
    buffer = Buffer.concat([buffer, chunk]);
    for (;;) {
      const end = buffer.indexOf("\r\n\r\n");
      if (end < 0) return;
      const m = /content-length:\s*(\d+)/i.exec(buffer.slice(0, end).toString("ascii"));
      if (!m) {
        buffer = buffer.slice(end + 4);
        continue;
      }
      const len = Number(m[1]);
      if (buffer.length < end + 4 + len) return;
      const body = buffer.slice(end + 4, end + 4 + len).toString("utf8");
      buffer = buffer.slice(end + 4 + len);
      let msg;
      try {
        msg = JSON.parse(body);
      } catch {
        continue;
      }
      if (msg.id !== undefined && pending.has(msg.id)) {
        const p = pending.get(msg.id);
        pending.delete(msg.id);
        p.done();
        if (msg.error) p.reject(new LspError(msg.error.message, msg.error.code));
        else p.resolve(msg.result);
      }
      // The server says why it ends when its memory is full
      if (msg.method === "window/showMessage" && msg.params && msg.params.type === 1) {
        told = true;
        onMessage(String(msg.params.message));
      }
      // Other notifications (diagnostics) are ignored: the extension gets those from `av analyze`.
    }
  }

  function stop() {
    const c = child;
    child = null;
    starting = null;
    started = null;
    synced.clear();
    if (c) {
      try {
        c.kill();
      } catch {}
    }
    failAll("the Aevium language server stopped");
  }

  function start() {
    if (tooManyEnds()) return Promise.resolve(false);
    const exe = compiler();
    started = exe;
    starting = new Promise((resolve) => {
      let c;
      if (!exe) {
        // No compiler that may be started: an untrusted workspace without a user's `av`
        onMissing();
        starting = null;
        return resolve(false);
      }
      try {
        c = spawn(exe, ["lsp"], { windowsHide: true });
      } catch {
        onMissing();
        starting = null;
        return resolve(false);
      }
      child = c;
      buffer = Buffer.alloc(0);
      errors = "";
      told = false;
      c.on("error", (e) => {
        if (e.code === "ENOENT") onMissing();
        if (child === c) stop();
        resolve(false);
      });
      c.on("close", () => {
        if (child === c) {
          // With a heap that is full to the last byte the server cannot always send its own message
          if (!told && errors.includes("panic: out of memory")) onMessage("the Aevium language server stopped: its memory was full (the variable AEVIUM_LSP_MEMORY sets the limit, in MB)");
          ends.push(now());
          stop();
        }
        resolve(false);
      });
      c.stdin.on("error", () => {});
      c.stderr.on("data", (d) => (errors = (errors + d).slice(-4000)));
      c.stdout.on("data", onData);
      const root = workspaceRoot();
      raw("initialize", { processId: process.pid, rootUri: root ? uriOf(root) : null, workspaceFolders: root ? [{ uri: uriOf(root), name: "workspace" }] : null, capabilities: {} }, 20000)
        .then((r) => {
          extras = (r && r.capabilities && r.capabilities.experimental) || {};
          write({ jsonrpc: "2.0", method: "initialized", params: {} });
          resolve(true);
        })
        .catch(() => resolve(false));
    });
    return starting;
  }

  // `token` (a vscode.CancellationToken): the editor does not want the answer any more.
  function raw(method, params, timeout = 30000, token = null) {
    return new Promise((resolve, reject) => {
      const id = nextId++;
      let sub = null;
      const giveUp = (error) => {
        const p = pending.get(id);
        if (!p) return;
        pending.delete(id);
        p.done();
        write({ jsonrpc: "2.0", method: "$/cancelRequest", params: { id } });
        reject(error);
      };
      const timer = setTimeout(() => giveUp(new LspError(`the Aevium language server did not answer ${method} in time`, -2)), timeout);
      const done = () => {
        clearTimeout(timer);
        if (sub) sub.dispose();
        sub = null;
      };
      pending.set(id, { resolve, reject, done });
      write({ jsonrpc: "2.0", id, method, params });
      if (token && token.onCancellationRequested) {
        if (token.isCancellationRequested) giveUp(new LspError("cancelled", -32800));
        else sub = token.onCancellationRequested(() => giveUp(new LspError("cancelled", -32800)));
      }
    });
  }

  // Resolves to true when a server is ready.
  async function ready() {
    if (child && started !== compiler()) stop();
    const p = starting || start();
    const ok = await p;
    if (!ok && starting === p) starting = null; // try again on the next request
    return ok;
  }

  // Sends the current text of `doc` (a vscode.TextDocument) when the server has an older one.
  function sync(doc) {
    const key = doc.uri.toString();
    const s = synced.get(key);
    if (s && s.version === doc.version) return;
    const textDocument = { uri: key, version: doc.version };
    if (!s) write({ jsonrpc: "2.0", method: "textDocument/didOpen", params: { textDocument: { ...textDocument, languageId: "aevium", text: doc.getText() } } });
    else write({ jsonrpc: "2.0", method: "textDocument/didChange", params: { textDocument, contentChanges: [{ text: doc.getText() }] } });
    synced.set(key, { version: doc.version });
  }

  function close(doc) {
    const key = doc.uri.toString();
    if (!synced.delete(key)) return;
    write({ jsonrpc: "2.0", method: "textDocument/didClose", params: { textDocument: { uri: key } } });
  }

  // Sends a request about `doc` and resolves to the result, or null when no server is available.
  async function request(doc, method, params, timeout, token) {
    if (!(await ready())) return null;
    if (token && token.isCancellationRequested) return null;
    sync(doc);
    return raw(method, { textDocument: { uri: doc.uri.toString() }, ...params }, timeout, token);
  }

  // Is there a server, and does it offer `name`?
  const offers = async (name) => (await ready()) && !!extras[name];

  return { request, offers, close, stop, ready, available: () => !!child, raw: (m, p, t, k) => raw(m, p, t, k), sync, LspError };
}

module.exports = { createClient, LspError };
