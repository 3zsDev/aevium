// Worker thread that owns the Python child process. The main thread posts a JSON request and blocks; we write
// the reply into the shared buffer and wake it.
import { workerData, parentPort } from "node:worker_threads";
import { spawn } from "node:child_process";

const { sab, python, script } = workerData;
const ctrl = new Int32Array(sab, 0, 2);
const enc = new TextEncoder();

function respond(line) {
  const bytes = enc.encode(line);
  const need = 8 + bytes.length;
  if (need > sab.byteLength) {
    if (need <= sab.maxByteLength) sab.grow(need);
    else return respond(JSON.stringify({ err: { type: "BridgeError", msg: "value from Python is too large to transfer" } }));
  }
  new Uint8Array(sab, 8, bytes.length).set(bytes);
  Atomics.store(ctrl, 1, bytes.length);
  Atomics.store(ctrl, 0, 1);
  Atomics.notify(ctrl, 0);
}

let alive = true;
const child = spawn(python, ["-u", script], { stdio: ["pipe", "pipe", "inherit"], windowsHide: true });
child.on("error", (e) => {
  alive = false;
  respond(JSON.stringify({ err: { type: "BridgeError", msg: `could not start Python (\`${python}\`): ${e.message}. Set AEVIUM_PYTHON to your Python executable.` } }));
});
child.on("exit", (code) => {
  if (!alive) return;
  alive = false;
  respond(JSON.stringify({ err: { type: "BridgeError", msg: `the Python process exited unexpectedly (code ${code})` } }));
});

let buf = "";
child.stdout.setEncoding("utf8");
child.stdout.on("data", (chunk) => {
  buf += chunk;
  let i;
  while ((i = buf.indexOf("\n")) >= 0) {
    const line = buf.slice(0, i);
    buf = buf.slice(i + 1);
    respond(line);
  }
});

parentPort.on("message", (req) => {
  if (!alive) {
    respond(JSON.stringify({ err: { type: "BridgeError", msg: "the Python process is not running" } }));
    return;
  }
  child.stdin.write(req + "\n");
});
