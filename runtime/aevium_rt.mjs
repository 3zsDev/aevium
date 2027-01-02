// Aevium runtime for the JavaScript target (Node.js and browsers). Generated programs import this module as
// `__av`.

const isNode = typeof process !== "undefined" && !!(process.versions && process.versions.node);
// Keep whole call chains for Aevium stack traces (repeated frames are collapsed when printed).
if (typeof Error.stackTraceLimit === "number") Error.stackTraceLimit = 100000;
const nodeFs = isNode ? await import("node:fs") : null;
const nodeUrl = isNode ? await import("node:url") : null;
const nodeUtil = isNode ? await import("node:util") : null;
const nodeCp = isNode ? await import("node:child_process") : null;
const nodePath = isNode ? await import("node:path") : null;

let outBuf = "";
function flush() {
  if (!outBuf) return;
  const s = outBuf;
  outBuf = "";
  if (isNode) {
    try { nodeFs.writeSync(1, s); } catch { process.stdout.write(s); }
  } else if (typeof document !== "undefined" && document.getElementById("out")) {
    document.getElementById("out").textContent += s;
  } else {
    for (const line of s.replace(/\n$/, "").split("\n")) console.log(line);
  }
}
let flushQueued = false;
export function write(s) {
  outBuf += s;
  if (outBuf.length > 8192) flush();
  // In a browser, output from event handlers and timers comes after `done()`: show it soon
  else if (!isNode && !flushQueued) {
    flushQueued = true;
    queueMicrotask(() => { flushQueued = false; flush(); });
  }
}
export function print(...parts) { write(parts.join(" ") + "\n"); }
export function done() { flush(); }

export function input(prompt) {
  if (prompt !== undefined) write(prompt);
  flush();
  if (!isNode) return globalThis.prompt ? (globalThis.prompt(prompt ?? "") ?? "") : "";
  const buf = Buffer.alloc(1);
  let line = [];
  for (;;) {
    let n = 0;
    try { n = nodeFs.readSync(0, buf, 0, 1, null); } catch (e) { if (e.code === "EAGAIN") continue; if (e.code === "EOF") break; throw e; }
    if (n === 0 || buf[0] === 10) break;
    line.push(buf[0]);
  }
  return Buffer.from(line).toString("utf8").replace(/\r$/, "");
}

export function fstr(x) {
  // A `T` that is a `number` may hold a whole float boxed, `fbox`
  if (x instanceof AvFloat) x = x.v;
  if (Object.is(x, -0)) return "-0.0";
  if (Number.isInteger(x) && Math.abs(x) < 1e21) return x.toFixed(1);
  if (Number.isNaN(x)) return "nan";
  if (x === Infinity) return "inf";
  if (x === -Infinity) return "-inf";
  return tieUp(x, String(x));
}
// Two shortest digit strings equally near `x` (`1e15 + 0.25`): JavaScript takes the even one, the interpreter
// the one farther from zero, which is taken here too.
function tieUp(x, s) {
  if (s.length < 15) return s;
  const mant = s.replace(/e.*$/, "");
  const m = mant.replace("-", "").replace(".", "").replace(/^0+/, "");
  // After a tie the even digit was kept: the other one is the next digit up, no carry
  if (m.length < 15 || "13579".includes(m[m.length - 1])) return s;
  const e = x.toExponential(m.length - 1);
  const d = e.replace(/e.*$/, "").replace("-", "").replace(".", "");
  if (d === m || Number(e) !== x || d.slice(0, -1) !== m.slice(0, -1)) return s;
  return mant.slice(0, -1) + d[d.length - 1] + s.slice(mant.length);
}
// A text as it is shown inside of a list: JSON's way, but `\b` and `\f` by their numbers, as on the other targets.
export function qstr(s) {
  const t = JSON.stringify(s);
  return /[\b\f]/.test(s) ? t.replace(/\\(.)/g, (m, c) => (c === "b" ? "\\u0008" : c === "f" ? "\\u000c" : m)) : t;
}
// An `f32` as text: the shortest digits that read back as the same 32-bit value.
export function f32str(x) {
  // Zero too: going through text would lose the sign of `-0.0`
  if (!Number.isFinite(x) || x === 0) return fstr(x);
  for (let p = 1; p <= 9; p++) {
    const t = x.toExponential(p - 1), s = Number(t);
    if (Math.fround(s) === x) return fstr(s);
    // At a power of two more room is above than below: the next digits up may do where the nearest do not
    const [m, e] = t.split("e"), up = Number(`${BigInt(m.replace(".", "")) + (x < 0 ? -1n : 1n)}e${Number(e) - p + 1}`);
    if (Math.fround(up) === x) return fstr(up);
  }
  return fstr(x);
}
// `u8(x)`, `i32(x)`, `f32(x)`, ...: any number cut down to a sized type.
const CONV = { i8: [8, true], i16: [16, true], i32: [32, true], u8: [8, false], u16: [16, false], u32: [32, false] };
export function udiv(a, b) {
  if (b === 0n) panic("attempt to divide by zero");
  return a / b;
}
export function urem(a, b) {
  if (b === 0n) panic("attempt to calculate the remainder with a divisor of zero");
  return a % b;
}
/** The nearest 32-bit value, rounded once: a BigInt's lost bits leave their mark in the last of 53. */
function single(v) {
  if (typeof v !== "bigint" || v < 9007199254740992n) return Math.fround(Number(v));
  return Math.fround(Number((v >> 11n) | (v & 2047n ? 1n : 0n)) * 2048);
}
export function conv(kind, v) {
  if (typeof v === "boolean") v = v ? 1 : 0;
  if (kind === "f32") return single(v);
  const [bits, signed] = CONV[kind] || [64, false];
  const out = (n) => (kind === "u64" ? BigInt.asUintN(64, n) : Number(signed ? BigInt.asIntN(bits, n) : BigInt.asUintN(bits, n)));
  if (typeof v === "bigint") return out(v);
  return out(Number.isFinite(v) ? BigInt(Math.trunc(v)) : 0n);
}
// A whole `number` (`1.0`) in an `any`.
class AvFloat {
  constructor(v) { this.v = v; }
  // JavaScript's own arithmetic and comparisons see the number
  valueOf() { return this.v; }
  toString() { return String(this.v); }
  toJSON() { return this.v; }
}
export function fbox(x) { return typeof x === "number" && Number.isInteger(x) ? new AvFloat(x) : x; }
const unbox = (v) => (v instanceof AvFloat ? v.v : v);
/** Is `v` (a value in an `any`) a float: boxed, or a number that cannot be an `integer`? */
const isFl = (v) => v instanceof AvFloat || (typeof v === "number" && !Number.isInteger(v));
/** A number in an `any` as a JS number (or BigInt); anything else is `undefined`. */
const numOf = (v) => (typeof v === "number" || typeof v === "bigint" ? v : v instanceof AvFloat ? v.v : undefined);
/** `==` of two values in `any`s that are numbers: by value (`1.0 == 1`, as in the interpreter). */
const numEq = (a, b) => { const x = numOf(a), y = numOf(b); return x !== undefined && y !== undefined && x == y; };
/**
 * A key of a Map or Set of `any` keys: a whole float is always the same box, so that `m.get(1.0)` finds what
 * `m.set(1.0, x)` put in (and `1.0` and `1` are two keys).
 */
const FLOAT_KEYS = new Map();
function keyBox(k) {
  if (!(k instanceof AvFloat)) return k;
  let b = FLOAT_KEYS.get(k.v);
  if (b === undefined) FLOAT_KEYS.set(k.v, (b = k));
  return b;
}
/** The Maps and Sets whose keys are `any`s (`new Map<any, V>()`, `new Set<any>()`: `anyKeys`). */
const ANY_KEYED = new WeakSet();
export function anyKeys(o, items) {
  ANY_KEYED.add(o);
  if (items !== undefined) for (const x of items) o.add(keyOf(x));
  return o;
}
/**
 * A key of a `Map<any, V>` / `Set<any>`, as the interpreter's `key_of`: a number, a string or a boolean;
 * anything else stops the program.
 */
export function keyOf(k) {
  if (typeof k === "number" || typeof k === "string" || typeof k === "boolean") return k;
  if (k instanceof AvFloat) return keyBox(k);
  if (typeof k === "bigint") return k <= 9007199254740991n ? Number(k) : k;
  panic(`${k == null ? "null" : Array.isArray(k) ? "an array" : k instanceof Map ? "a map" : "an object"} cannot be a key`);
}
/**
 * `xs.indexOf(v)` of an `any[]`, or of an array in an `any` (`floats`: a `number[]`): numbers by value, but a
 * float is not an `integer` there.
 */
// The rest compares as `==` on `any`s does inside arrays: by contents, `vsame`.
export function aindex(a, v, floats = false) {
  const n = numOf(v);
  if (typeof v === "function") return a.findIndex((x) => fnId(x) === fnId(v));
  if (n === undefined) {
    const e = elemDesc(a, undefined);
    for (let k = 0; k < a.length; k++) if (vsame(a[k], v, e, undefined)) return k;
    return -1;
  }
  const vf = isFl(v);
  for (let k = 0; k < a.length; k++) if (numOf(a[k]) === n && (floats || isFl(a[k])) === vf) return k;
  return -1;
}
export function arr(a, f) { return "[" + a.map(f).join(", ") + "]"; }
export function dstr(v) {
  if (typeof v === "string") return v;
  return ddbg(v);
}
export function ddbg(v) {
  if (v === undefined) return "undefined";
  if (v === null) return "null";
  if (v === NONE) return "";
  if (typeof v === "string") return qstr(v);
  // A number with a fraction, NaN or an infinity is a float; a whole float is boxed: `fbox`
  if (typeof v === "number") return Number.isInteger(v) ? String(v) : fstr(v);
  if (v instanceof AvFloat) return fstr(v.v);
  if (typeof v === "boolean" || typeof v === "bigint") return String(v);
  if (typeof v === "function" && v[PYREF] !== undefined) return pyCall({ op: "str", ref: v[PYREF] });
  // An array or Map that was put into an `any` remembers its type: a whole `number` is `1.0`, as in the
  // interpreter, see `hold`
  if (Array.isArray(v) || v instanceof Map) {
    const d = heldTypes.get(v);
    if (d !== undefined) return heldFmt(v, d);
  }
  if (Array.isArray(v)) return "[" + v.map(ddbg).join(", ") + "]";
  if (v instanceof Map) return mapfmt(v, ddbg, ddbg);
  if (v instanceof Set) return setfmt(v, ddbg);
  if (typeof v === "function") return `<js function ${v.name || "anonymous"}>`;
  if (v && typeof v.constructor?.__fmt === "function") return v.constructor.__fmt(v);
  if (v instanceof Error) return errFmt(v);
  if (nodeUtil) return nodeUtil.inspect(v, { depth: 4, breakLength: Infinity });
  try { return JSON.stringify(v); } catch { return String(v); }
}
// Generic code: JavaScript erases a type parameter `T`, so where the compiler knows what it is it hands over
// a formatter for it. A whole `number` in a `T` then still prints `1.0`; the values themselves are never
// changed.
export const TF = Symbol("formatters");
const NO_FS = [];
/** `o` (a new object of a generic class) keeping the formatters `fs` of its type arguments. */
export function tfo(o, fs) { o[TF] = fs; return o; }
/** `tfo` for a tuple going into an `any` (it may be null). */
export function tfh(o, fs) { if (o != null && typeof o === "object") o[TF] = fs; return o; }
/** The formatter of type parameter `i` of the class of `o` (a method's `this`). */
export function tf(o, i) { return o[TF]?.[i] ?? ddbg; }
// An object of a generic class whose methods put a value naming the class's `T` into an `any` keeps the
// descriptions of its type arguments by name, for a method called where the receiver's type does not say the
// instance.
const TD = Symbol("type arguments");
/** `o` (just made) keeping `d`, type parameter name -> description (`held_desc`). */
export function tdo(o, d) { o[TD] = d; return o; }
/** The description of the type argument `n` of the object `o` (a method's `this`), if kept. */
export function td(o, n) { return o?.[TD]?.[n]; }
/**
 * The formatters a generic class's `__fmt` was given, else those its object keeps (a bare `X.__fmt` given to
 * `a.map` gets an index there).
 */
export function tfs(v, fs) { return Array.isArray(fs) ? fs : v?.[TF] ?? NO_FS; }
/** A `T` shown by `print`, `string()`, a template: a string as it is, the rest by `f`. */
export function tstr(v, f) { return typeof v === "string" ? v : f(v); }
/** A `T` going into an `any`: a whole float boxed, as typed code does (`fbox`). */
export function tany(v, f) { return f === fstr || f === f32str ? fbox(v) : v; }
const TP_NUM = { k: "v", s: "number", t: (v) => isNum(v), w: "a number" };
const TP_F32 = { k: "v", s: "f32", t: () => true, w: "a f32" };
const TP_D = new Map();
/**
 * How `hold` sees a `T` (`s`, its name) whose formatter is `f`: as a `number` / `f32` when it is one, else as
 * a value of no known type.
 */
export function tpd(f, s) {
  if (f === fstr) return TP_NUM;
  if (f === f32str) return TP_F32;
  let d = TP_D.get(s);
  if (d === undefined) TP_D.set(s, (d = { k: "v", s, t: () => true, w: article(s) }));
  return d;
}

const errFmt = (v) => `Error { message: ${qstr(v.message)} }`;
export class AvPanic extends Error {
  constructor(msg) { super(msg); this.name = "panic"; }
  static __fmt(v) { return errFmt(v); }
}
/** Aevium's built-in `Error` class (`new Error("message")`). */
export class AvError extends Error {
  constructor(msg) { super(msg); this.name = "Error"; }
  static __fmt(v) { return errFmt(v); }
}
/** Wraps a thrown non-Error value so it keeps a stack trace. */
class AvThrown extends Error {
  constructor(v) { super("uncaught value"); this.value = v; }
}
export function thrown(v) { return v instanceof Error ? v : new AvThrown(v); }
/**
 * What `catch (e)` gets: the thrown value, or, for a panic or an exception from JS itself, an object of the
 * program's `Error` class (`E`) with its message.
 */
export function caught(e, E) {
  if (e instanceof AvThrown) return e.value;
  const make = (m) => (E ? E.__new(m, null) : new AvError(m));
  if (e instanceof PyError) return make(`${e.name}: ${e.message}`);
  if (e instanceof RangeError && /call stack/.test(e.message)) return make("stack overflow (too much recursion)");
  if (typeof WebAssembly !== "undefined" && e instanceof WebAssembly.RuntimeError) return make(WASM_TRAPS[e.message] ?? e.message);
  if (e instanceof AvPanic) return make(e.message);
  // A mistake the JS engine itself reports is a panic too; the original stays reachable as the cause.
  const engine = [TypeError, RangeError, ReferenceError, SyntaxError, EvalError, URIError];
  if (e instanceof Error && engine.includes(e.constructor) && e.code === undefined) return E ? E.__new(e.message, e) : e;
  return e;
}
/** No `catch (e: Type)` clause fits: the exception carries on outward as it was. */
export function rethrow(e) { throw e; }

// Type tests (`x is Type`).
// A whole float is an `integer` too, as in the interpreter: `const a: any = 1.0; a is integer`.
export const isInt = (v) => (typeof v === "number" && Number.isInteger(v) && Math.abs(v) <= Number.MAX_SAFE_INTEGER) || typeof v === "bigint" || (v instanceof AvFloat && Math.abs(v.v) <= Number.MAX_SAFE_INTEGER);
export const isNum = (v) => typeof v === "number" || typeof v === "bigint" || v instanceof AvFloat;
export const isBool = (v) => typeof v === "boolean";
export const isStr = (v) => typeof v === "string";
const article = (n) => (/^[aeiou]/i.test(n) ? "an " : "a ") + n;
/** "a string", "a Point", "null": what a value is, for "expected ..., found ...". */
function kindName(v) {
  // Nothing, from a call through an `any`, is named as null is: `call`
  if (v == null || v === NONE) return "null";
  if (typeof v === "boolean") return "a boolean";
  if (typeof v === "number" || typeof v === "bigint" || v instanceof AvFloat) return "a number";
  if (typeof v === "string") return "a string";
  if (Array.isArray(v)) return "an array";
  if (v instanceof Map) return "a map";
  const type = typeof v === "object" ? v.constructor?.__type : undefined;
  if (typeof type === "string") return /^Tuple\d+$/.test(type) ? "a tuple" : article(type);
  if (typeof v === "object" && v.constructor?.__tuple) return "a tuple";
  return "an object";
}
/** An `any` used as a known type: the value itself when `ok` says it fits, else a panic. */
export function cast(v, ok, want) {
  if (ok === isInt && ok(v)) return Number(unbox(v)) + 0;
  if (ok(v)) return typeof v === "bigint" ? Number(v) : v instanceof AvFloat ? v.v : v;
  panic(`expected ${want}, found ${kindName(v)}`);
}
export function castOrNull(v, ok, want) { return v == null ? null : cast(v, ok, want); }
/**
 * An `any` read as a function type (text `s`, null when it names type parameters): a function (or null), of
 * exactly that type when it says its own (`avFn`).
 */
export function fnCast(v, s, want) {
  if (v == null) return null;
  if (typeof v !== "function") panic(`expected ${want}, found ${kindName(v)}`);
  const d = AVFNS.get(TYPED.get(v) ?? v);
  if (s !== null && d !== undefined && d.tp !== 1 && d.s !== s) panic(`expected ${want}, found a function of another type`);
  return v;
}
/**
 * Is `v` (an `any`) a value of an interface: an object of one of the classes or enums `cs` that fit it (not a
 * tuple), as in the interpreter: null, numbers, strings, booleans, arrays and Maps are not.
 */
export function ifit(v, cs, gs) {
  if (v == null || v === NONE || (typeof v !== "object" && typeof v !== "function") || v instanceof AvFloat || Array.isArray(v) || v instanceof Map) return false;
  // A function of the program is no object of a class, as on native
  if (typeof v === "function") return isPy(v);
  const type = v.constructor?.__type;
  if (typeof type === "string" || v.constructor?.__tuple) {
    if (/^Tuple\d+$/.test(type ?? "Tuple") || !cs.some((c) => v instanceof c)) return false;
    // An object of a generic class that typed code put in as another instance than the one that serves the
    // interface, `gs` [class, its text]: no, as on native and x86
    const d = gs === undefined ? undefined : heldTypes.get(v);
    if (d !== undefined && d.g !== 1) for (const [c, s] of gs) if (v.constructor === c && d.s !== s) return false;
    return true;
  }
  return true;
}
// Arrays and Maps put into an `any` remember how they were typed, so that a read as another type makes a new
// one, as the typed targets must.
const heldTypes = new WeakMap();
const ANY_D = { k: "any", s: "any" };
const ANY_ARRAY = { k: "arr", s: "any[]", w: "an any[]", e: ANY_D };
const ANY_MAP = { k: "map", s: "Map<string, any>", w: "a Map<string, any>", key: { k: "v", s: "string", t: isStr, w: "a string" }, e: ANY_D };
const plainOf = (d) => (d && d.k === "opt" ? d.x : d);
const heldKind = (v) => (Array.isArray(v) ? "arr" : v instanceof Map ? "map" : v != null && typeof v === "object" && typeof v.constructor?.__type === "string" ? "obj" : undefined);
/** `v` shown as its remembered type `d` says (a `number` is shown as a float; the rest as `ddbg`). */
function heldFmt(v, d) {
  d = plainOf(d);
  if (d.k === "v" && typeof v === "number") return d.s === "number" ? fstr(v) : d.s === "f32" ? f32str(v) : ddbg(v);
  if (d.k === "arr" && Array.isArray(v)) return "[" + v.map((x) => heldFmt(x, d.e)).join(", ") + "]";
  if (d.k === "map" && v instanceof Map) return mapfmt(v, (k) => heldFmt(k, d.key), (x) => heldFmt(x, d.e));
  // A tuple of numbers: by the formatter of its type, `held_desc` `f`
  if (d.k === "obj" && d.f !== undefined && v?.constructor?.__tuple) return d.f(v);
  // The type says nothing of this value; not `ddbg` of an array or Map, which would ask again
  if (Array.isArray(v)) return "[" + v.map((x) => ddbg(x)).join(", ") + "]";
  if (v instanceof Map) return mapfmt(v, ddbg, ddbg);
  return ddbg(v);
}
/** `v` (an array or Map of type `d`) goes into an `any`. */
export function hold(v, d) {
  // A whole `number`: boxed, see `fbox`
  if (typeof v === "number") return plainOf(d).s === "number" ? fbox(v) : v;
  // A function: its parameters' types, for calls through the `any`, see `call`
  if (typeof v === "function") return plainOf(d).k === "fn" ? avFn(v, plainOf(d)) : v;
  if (heldKind(v) === undefined || heldKind(v) !== d.k) return v;
  heldTypes.set(v, d);
  const inner = d.k === "obj" ? undefined : plainOf(d.e);
  if (inner && (inner.k === "arr" || inner.k === "map" || inner.k === "obj" || inner.k === "fn")) for (const x of v.values()) hold(x, inner);
  return v;
}
/** An `any` read as the array or Map type `d` (`known`: what it is known to be). */
export function readHeld(v, d, known) {
  let want = d;
  if (d.k === "opt") {
    if (v == null) return null;
    want = d.x;
  }
  if (want.k === "obj") {
    // An object of a generic class or enum: the same object, or refused when it was put in as another
    // instance
    if (heldKind(v) !== "obj") panic(`expected ${want.w}, found ${kindName(v)}`);
    // A generic enum, `c`: a value of that enum
    if (want.c !== undefined) {
      const c = want.c();
      if (!(v instanceof c)) panic(`expected ${want.w}, found ${kindName(v)}`);
      if (c.__json[v.$tag]?.[1].length === 0) return v;
    }
    const from = heldKind(v) === "obj" ? known ?? heldTypes.get(v) : undefined;
    // An object of a class that extends a generic one is that one too, `ups`, and back:
    const ups = from !== undefined ? from.ups : heldKind(v) === "obj" ? v.constructor.__ups : undefined;
    // Put in by generic code, `Box<T>` (`g`): the instance whose type arguments its fields hold, `fs`, as the
    // targets that know `T` decide
    const base = (s) => s.split("<")[0];
    const fitsX = (x, t, i) => t(x) && (t === isInt ? tf(v, i) !== fstr : t === isNum ? tf(v, i) === fstr || isFl(x) : true);
    const fits = ([js, t, i]) => fitsX(v[js], t, i);
    // An enum value: the fields of its variant, `vs`; one without fields is every instance:
    const fitsV = () => v.$tag !== undefined && (want.vs[v.$tag] ?? []).every(([k, t, i]) => fitsX(v.$v?.[k], t, i));
    const same = (f) => f.s === want.s || (f.ups !== undefined && f.ups.includes(want.s)) || (want.ups !== undefined && want.ups.includes(f.s))
      || (f.g === 1 && want.fs !== undefined && base(f.s) === base(want.s) && want.fs.every(fits))
      || (f.g === 1 && want.vs !== undefined && base(f.s) === base(want.s) && fitsV());
    if (from !== undefined && !same(from)) panic(`expected ${want.w}, found ${kindName(v)}`);
    if (from === undefined && ups !== undefined && !ups.includes(want.s)) panic(`expected ${want.w}, found ${kindName(v)}`);
    return v;
  }
  if (heldKind(v) !== want.k) panic(`expected ${want.w}, found ${kindName(v)}`);
  const from = known ?? heldTypes.get(v);
  // One not remembered, `xs.map(f)` of an `any`, that holds boxed floats: made anew, unboxed
  if (from === undefined ? plainOf(want.e).k === "any" || !hasBox(v) : from.s === want.s) return v;
  // A `T[]` made by generic code, read as an array of its real type: the same array, as on the targets that
  // know `T`
  if (want.k === "arr" && from?.k === "arr" && tpSame(from.e, want.e, v)) return v;
  if (want.k === "arr") {
    const fe = from?.k === "arr" ? from.e : undefined;
    return v.map((x) => heldElem(x, want.e, fe));
  }
  const [fk, fv] = from?.k === "map" ? [from.key, from.e] : [undefined, undefined];
  const out = new Map();
  if (ANY_KEYED.has(v) || plainOf(want.key)?.k === "any") ANY_KEYED.add(out);
  for (const [k, x] of v) out.set(heldElem(k, want.key, fk), heldElem(x, want.e, fv));
  return out;
}
function hasBox(v) { for (const x of v.values()) if (x instanceof AvFloat) return true; return false; }
/**
 * Is `a`, held as the elements `fe` of generic code, an array of the elements `we`: a `number` one for a
 * `number[]`, every element passing the test of another type?
 */
function tpSame(fe, we, a) {
  we = plainOf(we);
  if (fe === TP_NUM || fe === TP_F32) return we.s === fe.s;
  if (fe?.k !== "v" || TP_D.get(fe.s) !== fe || we.k !== "v" || we.s === "number" || we.s === "f32") return false;
  return a.every((x) => we.t(x));
}
function heldElem(x, d, known) {
  const plain = plainOf(d);
  if (plain.k === "arr" || plain.k === "map" || plain.k === "obj") return readHeld(x, d, plainOf(known));
  if (plain.k === "any") {
    if (known) hold(x, plainOf(known));
    return x;
  }
  // A function: as it is; `call` converts what it is given
  if (plain.k === "fn") return x;
  // A sized number, `call`'s: a number, cut down as `u8(x)` does; a `u64` is a BigInt
  if (plain.k === "num") {
    if (d.k === "opt" && x == null) return null;
    const f = plain.n === "f32";
    if (!(f ? isNum(x) : isInt(x))) panic(`expected ${f ? "a number" : "an integer"}, found ${kindName(x)}`);
    return conv(plain.n, unbox(x));
  }
  return d.k === "opt" ? castOrNull(x, plain.t, plain.w) : cast(x, plain.t, plain.w);
}
/**
 * `x`, a field or method result of the object `o` read through an `any`, held as `d` says (its class's
 * `__held`).
 */
function heldOut(o, x, d) {
  if (d.k === "tp") return tany(x, tf(o, d.i));
  // A `T[]`: its elements as `o`'s formatter of `T` says
  if (d.k === "arr" && d.e.k === "tp") return hold(x, { ...d, e: tpd(tf(o, d.e.i), d.e.s) });
  return hold(x, d);
}
/**
 * `value.name` where `value` is an `any`: an object of one of the program's classes must have the field;
 * other values are read as JS reads them.
 */
export function field(v, name, js) {
  if (v != null && typeof v === "object" && typeof v.constructor?.__type === "string") {
    if (v.$tag !== undefined || !(js in v)) {
      // A property with a getter: the getter
      const get = v.$tag === undefined ? v[`__get_${name}`] : undefined;
      if (typeof get === "function") return get.call(v);
      panic(`\`${v.constructor.__type}\` has no field \`${name}\``);
    }
    const d = v.constructor.__held?.[name];
    return d ? heldOut(v, v[js], d) : v[js];
  }
  // Aevium's own values have no fields
  if (name === "length" && Array.isArray(v)) return v.length;
  if (name === "length" && typeof v === "string") return slen(v);
  if (name === "size" && (v instanceof Map || v instanceof Set)) return v.size;
  if (name !== "message" && aeviumPlain(v)) panic(`cannot read \`${name}\` of ${kindName(v)}`);
  // `f.name`, `f.length` of a function are JS's own: a function has no fields, as in the interpreter
  if (typeof v === "function" && name in Function.prototype && v[PYREF] === undefined) panic(`cannot read \`${name}\` of ${kindName(v)}`);
  return v[name];
}
/** `value?.name` where `value` is an `any`: null stays null. */
export function ofield(v, name, js) { return v == null ? null : field(v, name, js); }
/**
 * Null, a boolean, number, string, array, Map or Set: a value with no fields and only Aevium's built-in
 * methods.
 */
const aeviumPlain = (v) => v == null || (typeof v !== "object" && typeof v !== "function") || Array.isArray(v) || v instanceof Map || v instanceof Set || v instanceof AvFloat;
/**
 * `value.name = x` where `value` is an `any`: an object of one of the program's classes must have the field,
 * and `x` must fit its type.
 */
export function setField(v, name, js, x, types) {
  if (v != null && typeof v === "object" && typeof v.constructor?.__type === "string") {
    if (v.$tag !== undefined || !(js in v)) panic(`\`${v.constructor.__type}\` has no field \`${name}\``);
    const ft = types().get(v.constructor)?.[js];
    if (ft && !(ft[2] && x == null)) x = cast(x, ft[0], ft[1]);
    v[js] = x;
    return;
  }
  // An object of JavaScript gets a plain number
  if (v != null && (typeof v === "object" || typeof v === "function")) v[name] = unbox(x);
}
/**
 * A function given to a method called on an `any`: each argument is checked against its parameter's type
 * first.
 */
const TYPED = new WeakMap();
// `float`: the function gives a `number`, which goes into the `any` world boxed, see `fbox`.
export function typedFn(f, checks, float) {
  const call = (...args) => f(...args.map((a, i) => (checks[i] ? cast(a, checks[i][0], checks[i][1]) : a)));
  const g = float ? (...args) => fbox(call(...args)) : call;
  TYPED.set(g, f); // (an object of another language gets the function itself: see `mcall`)
  return g;
}
/**
 * The function a `typedFn` wrapper stands for (anything else as it is): `==`, `indexOf` and `includes` see
 * one function however often it went into the `any` world.
 */
const fnId = (v) => (typeof v === "function" ? TYPED.get(v) ?? v : v);
/** Structural equality for enum values. */
export function msg(v) { return v !== null && (typeof v === "object" || typeof v === "function") ? field(v, "message", "message") : dstr(v); }
// The program's `__any_op_eq(a, b)`: which class's operator compares `a` with `b`, by the class its parameter
// names.
let anyOpEq = null;
export function setAnyOpEq(f) { anyOpEq = f; }
// `==` on `any` values, enums and type parameters: as the interpreter's `value_eq`: two numbers by value, the
// rest by `vsame`.
export function veq(a, b) {
  if (a === b) return true;
  if (a == null || b == null) return a == b;
  // Numbers in `any`s, a whole float boxed: by value
  if (numOf(a) !== undefined && numOf(b) !== undefined) return numEq(a, b);
  return vsame(a, b, undefined, undefined);
}
// Is `v` a float: `d` is the type it is known to have, an element of a `number[]` is one even when it is
// whole.
const flOf = (v, d) => isFl(v) || (d !== undefined && d.k === "v" && (d.s === "number" || d.s === "f32"));
// The type of the elements (values) of the array or Map `a`, as remembered, else from `d`.
const elemDesc = (a, d) => plainOf(plainOf(heldTypes.get(a) ?? d)?.e);
/**
 * Two values the same as typed `==` has it, inside an array, a map, a tuple or an enum's payload: numbers by
 * value, but a float is not the integer of its value.
 */
export function vsame(a, b, da, db) {
  const x = numOf(a), y = numOf(b);
  if (x !== undefined || y !== undefined) return x !== undefined && y !== undefined && x == y && (typeof x === "bigint") === (typeof y === "bigint") && flOf(a, da) === flOf(b, db);
  if (a === b) return true;
  if (a == null || b == null) return a == b;
  // A function given to a method called on an `any` is kept wrapped, `typedFn`: its own one
  if (typeof a === "function" && typeof b === "function") return fnId(a) === fnId(b);
  if (typeof a !== "object" || typeof b !== "object") return false;
  if (Array.isArray(a)) {
    if (!Array.isArray(b) || a.length !== b.length) return false;
    const ea = elemDesc(a, da), eb = elemDesc(b, db);
    for (let i = 0; i < a.length; i++) if (!vsame(a[i], b[i], ea, eb)) return false;
    return true;
  }
  if (a instanceof Map) {
    if (!(b instanceof Map) || a.size !== b.size) return false;
    const ea = elemDesc(a, da), eb = elemDesc(b, db);
    for (const [k, v] of a) if (!b.has(k) || !vsame(v, b.get(k), ea, eb)) return false;
    return true;
  }
  if (a instanceof Set) {
    if (!(b instanceof Set) || a.size !== b.size) return false;
    for (const k of a) if (!b.has(k)) return false;
    return true;
  }
  const ca = a.constructor;
  if (ca === undefined || ca === null) return false;
  // A class with `operator ==`, its own or inherited: that operator, on an object it takes.
  if (typeof a.__op_eq === "function" && ca.__tuple !== true) {
    if (ca.__value !== true) return anyOpEq !== null && anyOpEq(a, b) === true;
    return b.constructor === ca && a.__op_eq(b) === true;
  }
  // A tuple, and a `value class` value, which has no identity: field by field
  if ((ca.__tuple === true && b.constructor?.__tuple === true) || (ca.__value === true && b.constructor === ca)) {
    const ka = Object.keys(a), kb = Object.keys(b);
    return ka.length === kb.length && ka.every((k) => vsame(a[k], b[k], undefined, undefined));
  }
  if (a.$tag === undefined || ca !== b.constructor || a.$tag !== b.$tag) return false;
  return a.$v.every((x, i) => vsame(x, b.$v[i], undefined, undefined));
}
export function ipow(a, b) {
  if (b < 0) panic(`cannot raise an integer to a negative power (${b})`);
  return fpow(a, b);
}
/** `a ** b` of numbers: `lm_pow` at the end of this file (a `u64` is a BigInt). */
export function fpow(a, b) { return typeof a === "bigint" ? a ** b : lm_pow(a, b); }
/** An `integer` for WebAssembly: 2^63, what the largest ones are rounded to, would come out below 0. */
export function big64(x) { return x >= 9223372036854775807 ? 9223372036854775807n : BigInt(x); }
export function panic(msg) { throw new AvPanic(msg); }
export function assert(c, msg) { if (!c) throw new AvPanic(msg === undefined ? "assertion failed" : "assertion failed: " + msg); }

// (`+ 0`: a whole number is never JavaScript's -0, which would be seen once it is a `number`)
export function idiv(a, b) {
  if (b === 0) panic("attempt to divide by zero");
  return Math.trunc(a / b) + 0;
}
// `a / b` on two whole numbers where division is exact (`division = "exact"`): a `number`.
export function exactDiv(a, b) {
  if (b == 0) panic("attempt to divide by zero");
  if (a == 0) return 0; // 0 / -5 is 0, not the float -0
  return Number(a) / Number(b);
}
export function irem(a, b) {
  if (b === 0) panic("attempt to calculate the remainder with a divisor of zero");
  return a % b + 0;
}
export function round(x) { return x < 0 ? -Math.round(-x) : Math.round(x); }
export function ftoi(x) {
  // The interpreter's check and message: -2^63 is the least one, 2^63 is too much.
  if (!(x >= -9223372036854775808 && x < 9223372036854775808)) panic("cannot convert this number to an integer (not finite or out of range)");
  return Math.trunc(x) + 0;
}
export function parseInt_(s) {
  const t = strim(s);
  if (!/^[+-]?\d+$/.test(t)) panic(`cannot parse ${qstr(s)} as an integer`);
  // A value outside the range of an `integer` cannot be read, as on the other targets
  const b = BigInt(t.startsWith("+") ? t.slice(1) : t);
  if (b > 9223372036854775807n || b < -9223372036854775808n) panic(`cannot parse ${qstr(s)} as an integer`);
  return Number(t) + 0;
}
// What every target reads as a number: digits with an optional `.`, fraction and exponent, or `inf`,
// `infinity`, `nan` (any capitals), with an optional sign.
const NUMBER_TEXT = /^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$/;
const NUMBER_WORD = /^([+-]?)(inf|infinity|nan)$/i;
export function parseFloat_(s) {
  const t = strim(s);
  const w = NUMBER_WORD.exec(t);
  if (w) return w[2].toLowerCase() === "nan" ? NaN : (w[1] === "-" ? -Infinity : Infinity);
  if (!NUMBER_TEXT.test(t)) panic(`cannot parse ${qstr(s)} as a number`);
  return Number(t);
}
export function toInt(v) {
  if (typeof v === "string") return parseInt_(v);
  if (typeof v === "boolean") return v ? 1 : 0;
  return ftoi(Number(v));
}
export function toFloat(v) {
  if (typeof v === "string") return parseFloat_(v);
  return Number(v);
}

export function idx(a, i) {
  if (i < 0 || i >= a.length || !Number.isInteger(i)) panic(`index out of bounds: the length is ${a.length} but the index is ${i}`);
  return a[i];
}
export function setidx(a, i, v) {
  if (i < 0 || i >= a.length || !Number.isInteger(i)) panic(`index out of bounds: the length is ${a.length} but the index is ${i}`);
  a[i] = v;
}

// A value of a value type is an object of a class marked `__value`.
export function copy(v) {
  if (v === null || typeof v !== "object" || v.constructor.__value !== true) return v;
  const c = Object.create(Object.getPrototypeOf(v));
  // A fixed-size array field, `__fixed`, is part of the value: its elements are copied too
  const fixed = v.constructor.__fixed;
  for (const k of Object.keys(v)) c[k] = fixed !== undefined && fixed.includes(k) ? v[k].slice() : copy(v[k]);
  if (v[TF] !== undefined) c[TF] = v[TF];
  return c;
}
/** The elements of `v` for a fixed-size array field of `n` elements (a copy). */
export function fixed(v, n) {
  if (v.length !== n) panic(`a fixed-size array holds ${n} elements, but ${v.length} were given`);
  return v.slice();
}
/**
 * The result of a built-in method that hands out elements (`xs.slice(1)`, `m.get(k)`): the values in it
 * become copies.
 */
export function copyDeep(v) {
  if (typeof v === "function") return (...a) => v(...a.map(copy));
  if (v === null || typeof v !== "object") return v;
  if (Array.isArray(v)) { for (let k = 0; k < v.length; k++) v[k] = copyDeep(v[k]); return v; }
  if (v.constructor.__tuple === true) { for (const k of Object.keys(v)) v[k] = copyDeep(v[k]); return v; }
  return copy(v);
}

// A `ref` is an object whose `v` reads and writes the place it names.
function refPath(get, set, path) {
  if (!path) return { get v() { return get(); }, set v(x) { set(x); } };
  const last = path[path.length - 1];
  const parent = () => { let o = get(); for (let k = 0; k < path.length - 1; k++) o = o[path[k]]; return o; };
  return { get v() { return parent()[last]; }, set v(x) { parent()[last] = x; } };
}
export function refVar(get, set, path) { return refPath(get, set, path); }
export function refField(o, k, path) { return refPath(() => o[k], (x) => { o[k] = x; }, path); }
export function refIdx(a, i, path) { idx(a, i); return refPath(() => idx(a, i), (x) => setidx(a, i, x), path); }
export function refIn(r, path) { return refPath(() => r.v, (x) => { r.v = x; }, path); }
// Indexes count code points.
const SX = [];
function cpw(s, u) { const c = s.charCodeAt(u); return c >= 0xD800 && c <= 0xDBFF && (s.charCodeAt(u + 1) & 0xFC00) === 0xDC00 ? 2 : 1; }
function sxOf(s) {
  for (let k = 0; k < SX.length; k++) if (SX[k].s === s) { const e = SX[k]; if (k) { SX.splice(k, 1); SX.unshift(e); } return e; }
  let e = { s, ascii: true, n: s.length, marks: null };
  if (!/^[\x00-\x7f]*$/.test(s)) {
    const marks = []; let n = 0;
    for (let u = 0; u < s.length; n++) { if ((n & 63) === 0) marks.push(u); u += cpw(s, u); }
    e = { s, ascii: false, n, marks: Uint32Array.from(marks) };
  }
  SX.unshift(e); if (SX.length > 4) SX.pop();
  return e;
}
// The code unit where code point i starts; s.length when i is the count.
function sxAt(e, i) {
  if (i >= e.n) return e.s.length;
  if (e.ascii) return i;
  let u = e.marks[i >> 6];
  for (let k = i & 63; k > 0; k--) u += cpw(e.s, u);
  return u;
}
// The code points in the first j code units of s.
function cpBefore(s, j) {
  if (s.length < 64) { let n = 0; for (let u = 0; u < j; n++) u += cpw(s, u); return n; }
  const e = sxOf(s);
  if (e.ascii) return j;
  let lo = 0, hi = e.marks.length - 1;
  while (lo < hi) { const m = (lo + hi + 1) >> 1; if (e.marks[m] <= j) lo = m; else hi = m - 1; }
  let u = e.marks[lo], n = lo * 64;
  for (; u < j; n++) u += cpw(s, u);
  return n;
}
export function slen(s) { if (s.length >= 64) return sxOf(s).n; let n = 0; for (const _ of s) n++; return n; }
export function sidx(s, i) {
  if (s.length >= 64) {
    const e = sxOf(s);
    if (i >= 0 && i < e.n) { const u = sxAt(e, i); return s.slice(u, u + cpw(s, u)); }
  } else if (i >= 0) { let k = 0; for (const ch of s) { if (k++ === i) return ch; } }
  panic(`string index out of bounds: the length is ${slen(s)} but the index is ${i}`);
}
export function sindex(s, t) {
  const j = s.indexOf(t);
  return j < 0 ? -1 : cpBefore(s, j);
}
/** Every `a` in `s` becomes `b`, whose `$` have no meaning; an empty `a` changes nothing. */
export function sreplace(s, a, b) {
  if (a === "") return s;
  return s.replaceAll(a, b.includes("$") ? () => b : b);
}
/** `s` cut at every `x`; at every character when `x` is empty. */
export function ssplit(s, x) { return x === "" ? Array.from(s) : s.split(x); }
// Unicode's White_Space (JavaScript's `trim` also takes U+FEFF, and not U+0085)
function isSpace(c) {
  return c === 32 || (c >= 9 && c <= 13) || (c >= 0x85 && (c === 0x85 || c === 0xa0 || c === 0x1680 || (c >= 0x2000 && c <= 0x200a)
    || c === 0x2028 || c === 0x2029 || c === 0x202f || c === 0x205f || c === 0x3000));
}
export function strimStart(s) { let i = 0; while (i < s.length && isSpace(s.charCodeAt(i))) i++; return i === 0 ? s : s.slice(i); }
export function strimEnd(s) { let n = s.length; while (n > 0 && isSpace(s.charCodeAt(n - 1))) n--; return n === s.length ? s : s.slice(0, n); }
export function strim(s) { return strimEnd(strimStart(s)); }
/** The order of two strings by their characters: below 0, 0 or above 0. JavaScript compares UTF-16 units, which puts emoji before U+E000. */
export function scmp(a, b) {
  const n = Math.min(a.length, b.length);
  for (let i = 0; i < n; i++) {
    const x = a.charCodeAt(i), y = b.charCodeAt(i);
    if (x !== y) {
      const high = (c) => c >= 0xd800 && c < 0xe000;
      return high(x) === high(y) ? x - y : high(x) ? 1 : -1;
    }
  }
  return a.length - b.length;
}
export function repeat(s, n) {
  if (n < 0) panic(`cannot repeat a string a negative number of times (${n})`);
  return s.repeat(n);
}
export function pop(a) {
  if (a.length === 0) panic("cannot pop from an empty array");
  return a.pop();
}
export function sum(a) {
  let s = 0, lost = 0;
  for (const x of a) {
    // What an addition rounds away is kept (compiler/modules.av `__fsum`)
    const v = Number(x), next = s + v, part = next - s;
    lost += (s - (next - part)) + (v - part);
    s = next;
  }
  return lost - lost !== 0 ? s : s + lost;
}
export function sort(a) { a.sort(typeof a[0] === "string" ? scmp : (x, y) => (x < y ? -1 : x > y ? 1 : 0)); }
export function map(a, f) { return a.map((x) => f(x)); }
export function filter(a, f) { return a.filter((x) => f(x)); }
export function each(a, f) { for (const x of a) f(x); }
// Stable merge sort, same order of comparator calls as the interpreter.
export function sortby(a, f) {
  const ms = (v) => {
    if (v.length <= 1) return v;
    const l = ms(v.slice(0, v.length >> 1)), r = ms(v.slice(v.length >> 1)), out = [];
    let i = 0, j = 0;
    while (i < l.length && j < r.length) out.push(f(l[i], r[j]) > 0 ? r[j++] : l[i++]);
    return out.concat(l.slice(i), r.slice(j));
  };
  const s = ms(a.slice());
  for (let k = 0; k < s.length; k++) a[k] = s[k];
}
export function first(a) { return a.length ? a[0] : null; }
export function last(a) { return a.length ? a[a.length - 1] : null; }
export function clear(a) { a.length = 0; }
/** `xs.reserve(n)`: JavaScript arrays grow by themselves; only the check of `n` is kept. */
export function reserve(a, n) { if (n < 0) panic(`the capacity of an array cannot be negative, not ${n}`); }
function minmax(a, which) {
  if (a.length === 0) panic(`cannot take the ${which} of an empty array`);
  let best = a[0];
  const less = typeof best === "string" ? (x, y) => scmp(x, y) < 0 : (x, y) => x < y;
  for (const x of a) if (which === "min" ? less(x, best) : less(best, x)) best = x;
  return best;
}
export function amin(a) { return minmax(a, "min"); }
export function amax(a) { return minmax(a, "max"); }
export function insert(a, i, v) {
  if (i < 0 || i > a.length) panic(`index out of bounds: the length is ${a.length} but the index is ${i}`);
  a.splice(i, 0, v);
}
export function removeat(a, i) {
  if (i < 0 || i >= a.length) panic(`index out of bounds: the length is ${a.length} but the index is ${i}`);
  return a.splice(i, 1)[0];
}
export function reduce(a, f, acc) { for (let k = 0; k < a.length; k++) acc = f(acc, a[k]); return acc; }
export function find(a, f) { for (let k = 0; k < a.length; k++) if (f(a[k]) === true) return a[k]; return null; }
export function findidx(a, f) { for (let k = 0; k < a.length; k++) if (f(a[k]) === true) return k; return -1; }
export function any(a, f) { for (let k = 0; k < a.length; k++) if (f(a[k]) === true) return true; return false; }
export function all(a, f) { for (let k = 0; k < a.length; k++) if (f(a[k]) !== true) return false; return true; }
export function count(a, f) { let n = 0; for (let k = 0; k < a.length; k++) if (f(a[k]) === true) n++; return n; }

export function mget(m, k) { return m.has(k) ? m.get(k) : null; }
export function mset(m, k, v) { m.set(k, v); }
export function sadd(s, v) { s.add(v); }
export function mapfmt(m, kf, vf) {
  if (m.size === 0) return "Map {}";
  return "Map { " + Array.from(m, ([k, v]) => kf(k) + " => " + vf(v)).join(", ") + " }";
}
export function setfmt(s, f) {
  if (s.size === 0) return "Set {}";
  return "Set { " + Array.from(s, f).join(", ") + " }";
}
// The places of Array's slice: counted from the end when negative, kept within 0 .. n.
function sxClamp(x, n) { x = Math.trunc(x) || 0; return x < 0 ? Math.max(n + x, 0) : Math.min(x, n); }
export function sslice(s, i, j) {
  if (s.length < 64) return /^[\x00-\x7f]*$/.test(s) ? s.slice(i, j) : Array.from(s).slice(i, j).join("");
  const e = sxOf(s);
  if (e.ascii) return s.slice(i, j);
  const a = sxClamp(i, e.n), b = j === undefined ? e.n : sxClamp(j, e.n);
  return b <= a ? "" : s.slice(sxAt(e, a), sxAt(e, b));
}
export function slastindex(s, t) {
  const j = s.lastIndexOf(t);
  return j < 0 ? -1 : cpBefore(s, j);
}
export function pad(s, n, fill, start) {
  const have = slen(s);
  if (n <= have || fill === "") return s;
  const f = Array.from(fill);
  let p = "";
  for (let k = 0; k < n - have; k++) p += f[k % f.length];
  return start ? p + s : s + p;
}
export function lines(s) {
  const p = s.split("\n").map((l) => (l.endsWith("\r") ? l.slice(0, -1) : l));
  if (p.length && p[p.length - 1] === "") p.pop();
  return p;
}

const PYREF = Symbol("aevium.pyref");
const KW = Symbol("aevium.kwargs");
const isPy = (v) => typeof v === "function" && v[PYREF] !== undefined;

// Float hints: wraps a float-typed argument so Python gets `float` even for 1.0. JS callees never see the
// wrapper (it is unwrapped by `unhint`).
const FL = Symbol("aevium.float");
export function fl(v, hint) { return { [FL]: hint, v }; }
function unhint(a) {
  if (a instanceof AvFloat) return a.v;
  if (a && typeof a === "object" && a[FL] !== undefined) return unbox(a.v);
  if (a && typeof a === "object" && a[KW]) for (const k of Object.keys(a)) a[k] = unhint(a[k]);
  return a;
}
/** `unhint` for Aevium's own callees: a whole float stays boxed (`fbox`). */
function unfl(a) {
  if (a && typeof a === "object" && a[FL] !== undefined) return a[FL] === "f" ? fbox(a.v) : a.v;
  if (a && typeof a === "object" && a[KW]) for (const k of Object.keys(a)) a[k] = unfl(a[k]);
  return a;
}
function hinted(v, h) {
  if (h === "f") return typeof v === "number" ? { $f: v } : v;
  if (h[0] === "[" && Array.isArray(v)) return v.map((x) => hinted(x, h.slice(1)));
  return v;
}
// Calls through a dyn value: Proxy traps (Python) see hints.
const AVFNS = new WeakMap();
/**
 * A function of the program going into an `any`; `d` says what each argument of a call through the `any`
 * becomes and what the result is.
 */
export function avFn(f, d) {
  if (typeof f === "function" && !AVFNS.has(f)) AVFNS.set(f, d);
  return f;
}
/**
 * The formatters of a generic function used as a value: a `number[]` there makes `T` print as a number
 * (`[3.0, 4.0]`), as it does in the interpreter; else the default.
 */
function tfsOf(tf, args) {
  return tf.map((w) => {
    if (w === null) return ddbg;
    const x = args[w[0]];
    const h = x?.[FL];
    if (h !== undefined) return h === "[".repeat(w[1]) + "f" ? fstr : ddbg;
    return Array.isArray(x) && heldFloatsAt(x, w[1]) ? fstr : ddbg;
  });
}
/** Is `a` held as an array of `depth` levels of `number`s (`number[][]` for 2)? */
function heldFloatsAt(a, depth) {
  let e = plainOf(heldTypes.get(a));
  for (let k = 0; k < depth && e !== undefined; k++) e = e.k === "arr" ? plainOf(e.e) : undefined;
  return e !== undefined && e.k === "v" && e.s === "number";
}
/**
 * What a call through an `any` gives when there is nothing: a function without a result, a value that is not
 * a function.
 */
export const NONE = Object.freeze({ __proto__: null });
/**
 * `f(a, b)` with `f` an `any`: a function of the program gets each argument converted to its parameter's
 * type.
 */
export function call(f, args, typed = false) {
  if (isPy(f)) return f(...args);
  // A function given to a method called on an `any` is kept wrapped, `typedFn`: its own one
  if (TYPED.has(f) && AVFNS.has(TYPED.get(f))) f = TYPED.get(f);
  const d = AVFNS.get(f);
  if (d === undefined) return typeof f === "function" ? f(...args.map(unhint)) : NONE;
  // typed: the arguments are of the parameters' types already
  if (typed) {
    const a = args.map((x, i) => (d.p[i]?.k === "any" ? unfl(x) : unhint(x)));
    if (d.tf === undefined) return f(...a);
    while (a.length < d.p.length) a.push(undefined);
    const fs = tfsOf(d.tf, args);
    for (const [i, j] of d.ts) if (fs[j] === fstr) a[i] = unbox(a[i]);
    const r = f(...a, ...fs);
    return d.rt !== undefined && fs[d.rt] === fstr ? fbox(r) : r;
  }
  const ps = d.p, a = new Array(ps.length);
  for (let i = 0; i < ps.length; i++) {
    const x = unfl(i < args.length ? args[i] : null);
    a[i] = ps[i].k === "any" ? x : heldElem(x, ps[i]);
  }
  const fs = d.tf === undefined ? undefined : tfsOf(d.tf, args);
  if (fs !== undefined) for (const [i, j] of d.ts) if (fs[j] === fstr) a[i] = unbox(a[i]);
  let r = fs === undefined ? f(...a) : f(...a, ...fs);
  if (fs !== undefined && d.rt !== undefined && fs[d.rt] === fstr) r = fbox(r);
  return d.r === 0 ? r : d.r === 2 ? NONE : hold(r, d.r);
}
export function mcall(o, name, args, types, hint = "") {
  // A WeakMap: asking a Python object for a property would ask Python
  const plain = (a) => (TYPED.has(a) ? TYPED.get(a) : a);
  if (isPy(o)) return o[name](...args.map(plain));
  const builtin = dynMethod(o, name);
  if (builtin) return dynBuiltin(o, name, builtin, args.map(unfl));
  // An object of one of the program's classes or enums must have the method
  const type = o != null && typeof o === "object" ? o.constructor?.__type : undefined;
  if (typeof type === "string" && !/^Tuple\d+$/.test(type)) {
    const js = typeof o[name] === "function" ? name : `${name}$`;
    const f = o[js];
    if (typeof f !== "function") panic(`\`${type}\` has no method \`${name}\`${hint}`);
    const a = args.map(plain).map(unfl);
    // Each argument checked against its parameter's type, as a conversion is: `types()` is class -> {method:
    // [[test, wanted, nullable] or null, ...]}
    const ps = types?.().get(o.constructor)?.[js];
    // Every argument must be given: the number is the parameters', or a function field's
    const want = ps ? ps.length : Object.hasOwn(o, js) ? f.length : a.length;
    if (want !== a.length) panic(`\`${type}.${name}\` takes ${want} argument${want === 1 ? "" : "s"}, not ${a.length}`);
    // A field that holds a function: its arguments converted as `call` does
    const fd = ps ? undefined : o.constructor.__held?.[name];
    if (fd?.k === "fn" && Object.hasOwn(o, js)) return call(avFn(f, fd), a);
    // A typed parameter gets a whole float unboxed; an `any` one keeps it boxed: `fbox`
    if (ps) a.forEach((x, i) => { const p = ps[i]; if (p && p[0] && !(p[2] && x == null) && !p[0](x)) panic(`expected ${p[1]}, found ${kindName(x)}`); if (p && p[0]) a[i] = unbox(x); });
    // A `ref` parameter gets a place of its own: what the method does to it is lost, as in the interpreter
    if (ps) ps.forEach((p, i) => { if (p && p[3]) { let v = a[i]; a[i] = { get v() { return v; }, set v(x) { v = x; } }; } });
    // A result that is an array, Map or generic object: remembered, see `hold`
    const d = o.constructor.__held?.[`${name}()`];
    return d ? heldOut(o, f.apply(o, a), d) : f.apply(o, a);
  }
  // A value without the method, a function of the program among them: the panic of every target
  if (aeviumPlain(o) || typeof type === "string" || typeof o[name] !== "function" || (typeof o === "function" && name in Function.prototype)) panic(`cannot call \`${name}\`${hint} on ${kindName(o)}`);
  return o[name](...args.map(plain).map(unhint));
}
// Aevium's own methods on dynamic values (e.g. parsed JSON), same as on typed ones.
function dynMethod(o, name) {
  const table = o instanceof Map ? MAPM : o instanceof Set ? SETM : Array.isArray(o) ? ARRM : typeof o === "string" ? STRM : null;
  return table && Object.hasOwn(table, name) ? table[name] : null;
}
const MAPM = {
  isEmpty: (m) => m.size === 0, get: (m, k) => mget(m, k), set: (m, k, v) => { m.set(k, v); },
  has: (m, k) => m.has(k), delete: (m, k) => m.delete(k), keys: (m) => Array.from(m.keys()),
  values: (m) => Array.from(m.values()), clear: (m) => { m.clear(); },
};
const SETM = {
  isEmpty: (s) => s.size === 0, add: (s, v) => { s.add(v); }, has: (s, v) => s.has(v),
  delete: (s, v) => s.delete(v), values: (s) => Array.from(s), clear: (s) => { s.clear(); },
};
/** Is `a` an array of floats that was put into an `any` as one (`number[]`)? */
function heldFloats(a) {
  const e = plainOf(heldTypes.get(a)?.e);
  return e !== undefined && e.k === "v" && e.s === "number";
}
/** `r`, an array made from the array `a` (a slice, a copy), is of the type `a` was put into an `any` as. */
function sameHeld(a, r) {
  const d = heldTypes.get(a);
  if (d !== undefined) heldTypes.set(r, d);
  return r;
}
// The methods that give an element of the array, or a value of the Map.
const ELEM_OUT = new Set(["first", "last", "at", "pop", "remove", "find", "min", "max", "get"]);
const typedDesc = (d) => d !== undefined && d.k !== "any";
// The methods of a Map / Set whose first argument is a key.
const KEY_METHODS = new Set(["get", "set", "add", "has", "delete"]);
// The methods of an array whose first argument is a function.
const CALLBACKS = new Set(["map", "filter", "forEach", "find", "findIndex", "some", "every", "count", "reduce", "sort"]);
/** Built-in method `f` (`name`) of an array or Map `o` held in an `any`. */
function dynBuiltin(o, name, f, args) {
  const d = heldTypes.get(o);
  const e = plainOf(d?.e);
  const floats = e !== undefined && e.k === "v" && e.s === "number";
  if (Array.isArray(o) && (name === "indexOf" || name === "includes")) {
    const at = aindex(o, args[0], floats);
    return name === "indexOf" ? at : at >= 0;
  }
  if (o instanceof Map) {
    if (args.length > 0 && KEY_METHODS.has(name)) args[0] = ANY_KEYED.has(o) ? keyOf(args[0]) : typedDesc(plainOf(d?.key)) ? unbox(args[0]) : keyBox(args[0]);
    if (typedDesc(e) && args.length > 1) args[1] = unbox(args[1]);
  } else if (o instanceof Set && args.length > 0 && KEY_METHODS.has(name)) {
    // A `Set<any>` keeps a whole float boxed, `keyOf`; a typed Set held in an `any` gets it plain
    args[0] = ANY_KEYED.has(o) ? keyOf(args[0]) : unbox(args[0]);
  } else if (typedDesc(e)) args = args.map(unbox);
  // A function of the program (`map(add3)`) is called as a call through an `any` is
  if (Array.isArray(o) && CALLBACKS.has(name) && args.length > 0) {
    const g = args[0];
    if (typeof g === "function" && (AVFNS.has(g) || (TYPED.has(g) && AVFNS.has(TYPED.get(g))))) args[0] = (...xs) => call(g, xs);
    // A value that is not a function gives nothing there, as in the interpreter: `sort` keeps the order
    else if (typeof g !== "function") args[0] = name === "sort" ? () => 0 : () => NONE;
  }
  // A function element handed to the function: described as it comes out, as `elemOut` does
  if (Array.isArray(o) && e !== undefined && e.k === "fn" && CALLBACKS.has(name) && typeof args[0] === "function") {
    const g = args[0];
    args[0] = name === "reduce" ? (acc, x) => g(acc, hold(x, e)) : name === "sort" ? (x, y) => g(hold(x, e), hold(y, e)) : (x) => g(hold(x, e));
  }
  if (floats) {
    // The function gets each element boxed; `reduce`'s first argument is what it gave before
    args = args.map((g) => (typeof g !== "function" ? g : name === "reduce" ? (acc, x) => g(acc, fbox(x)) : (...xs) => g(...xs.map(fbox))));
  }
  const r = f(o, ...args);
  if (o instanceof Map && (name === "values" || name === "keys") && d !== undefined) {
    const of = name === "values" ? d.e : d.key;
    return hold(r, { k: "arr", s: `${of.s}[]`, w: `a ${of.s}[]`, e: of });
  }
  if (floats && ELEM_OUT.has(name)) return fbox(r);
  // A function element: described, `elemOut`
  if (e !== undefined && e.k === "fn" && ELEM_OUT.has(name)) return hold(r, e);
  if (name === "sum") return (floats && o.length > 0) || (!floats && o.some(isFl)) ? fbox(r) : r;
  return r;
}
const ARRM = {
  isEmpty: (a) => a.length === 0, push: (a, v) => { a.push(v); }, pop: (a) => pop(a),
  includes: (a, v) => (typeof v === "function" ? a.some((x) => fnId(x) === fnId(v)) : a.includes(v)),
  indexOf: (a, v) => (typeof v === "function" ? a.findIndex((x) => fnId(x) === fnId(v)) : a.indexOf(v)), join: (a, s) => a.map(heldFloats(a) ? fstr : dstr).join(s),
  first: (a) => first(a), last: (a) => last(a), slice: (a, i, j) => sameHeld(a, a.slice(i, j)), copy: (a) => sameHeld(a, a.slice()),
  concat: (a, b) => sameHeld(a, a.concat(b)), map: (a, f) => map(a, f), filter: (a, f) => sameHeld(a, filter(a, f)),
  forEach: (a, f) => each(a, f),
  find: (a, f) => find(a, f), findIndex: (a, f) => findidx(a, f),
  some: (a, f) => any(a, f), every: (a, f) => all(a, f),
  count: (a, f) => count(a, f), reduce: (a, f, x) => reduce(a, f, x), sum: (a) => sum(a), min: (a) => amin(a),
  max: (a) => amax(a), reverse: (a) => { a.reverse(); }, sort: (a, f) => (f ? sortby(a, f) : sort(a)),
  clear: (a) => clear(a), insert: (a, i, v) => insert(a, i, v), remove: (a, i) => removeat(a, i),
  at: (a, i) => idx(a, i < 0 ? a.length + i : i), reserve: (a, n) => reserve(a, n),
};
const STRM = {
  isEmpty: (s) => s.length === 0,
  toUpperCase: (s) => s.toUpperCase(), toLowerCase: (s) => s.toLowerCase(),
  trim: strim, trimStart: strimStart, trimEnd: strimEnd,
  includes: (s, x) => s.includes(x), startsWith: (s, x) => s.startsWith(x), endsWith: (s, x) => s.endsWith(x),
  indexOf: (s, x) => sindex(s, x), lastIndexOf: (s, x) => slastindex(s, x), slice: (s, i, j) => sslice(s, i, j),
  codePointAt: (s, i) => sidx(s, i).codePointAt(0), at: (s, i) => sidx(s, i < 0 ? slen(s) + i : i),
  split: ssplit, lines: (s) => lines(s), chars: (s) => Array.from(s),
  replaceAll: sreplace,
  repeat: (s, n) => repeat(s, n), padStart: (s, n, f) => pad(s, n, f ?? " ", true), padEnd: (s, n, f) => pad(s, n, f ?? " ", false),
};
export function kw(obj) { Object.defineProperty(obj, KW, { value: true }); return obj; }
export function mod(m) {
  const d = m.default;
  if (d === undefined || d === null || (typeof d !== "object" && typeof d !== "function")) return m;
  return new Proxy(d, { get: (t, p) => (p in t ? t[p] : m[p]) });
}
export function pick(m, name) {
  if (name in m) return m[name];
  if (m.default && name in m.default) return m.default[name];
  throw new Error(`module does not export \`${name}\``);
}
function binop(op, jsop) {
  return (a, b) => (isPy(a) || isPy(b) ? pyDecode(pyCall({ op: "binop", name: op, a: pyEncode(a), b: pyEncode(b) })) : jsop(a, b));
}
// An operator on values it does not take, `"text " + n`, stops as in the interpreter: two strings may be
// added and compared, everything else wants numbers.
const isNumV = (v) => typeof v === "number" || typeof v === "bigint" || v instanceof AvFloat;
function numsOnly(a, b, strs) {
  if (strs && typeof a === "string" && typeof b === "string") return;
  if (!isNumV(a)) panic(`expected a number, found ${kindName(a)}`);
  if (!isNumV(b)) panic(`expected a number, found ${kindName(b)}`);
}
// A `u64` (a BigInt) beside another number counts as that number, as on native code.
const sameNums = (a, b) => (typeof a === "bigint") === (typeof b === "bigint") ? [a, b] : [Number(a), Number(b)];
function ordered(op, jsop) { return binop(op, (a, b) => { numsOnly(a, b, true); return jsop(...sameNums(unbox(a), unbox(b))); }); }
/** `!a` on an `any`: a boolean, else it stops (as in the interpreter). */
export function not(a) {
  if (typeof a !== "boolean") panic(`expected a boolean, found ${kindName(a)}`);
  return !a;
}
/** A bit operator (`std.bits` name) on `any`s: whole numbers only. */
export function dbits(name, a, b) {
  const whole = (x) => {
    const v = unbox(x);
    if (typeof v !== "bigint" && !(typeof v === "number" && Number.isInteger(v))) panic(`expected an integer, found ${kindName(x)}`);
    return v;
  };
  return std.bits[name](whole(a), whole(b));
}
// A float on either side, boxed or not, makes a float: a whole one is boxed again, see `fbox`.
function arith(op, jsop) {
  return binop(op, (a, b) => {
    numsOnly(a, b, op === "add");
    const fl = isFl(a) || isFl(b);
    const r = jsop(...sameNums(unbox(a), unbox(b)), fl);
    return fl ? fbox(r) : r === 0 ? 0 : r;
  });
}
export const add = arith("add", (a, b) => a + b);
export const sub = arith("sub", (a, b) => a - b);
export const mul = arith("mul", (a, b) => a * b);
// Two whole numbers in `any` values divide as integers, as on the other targets.
export const div = arith("truediv", (a, b, fl) => (!fl && Number.isInteger(a) && Number.isInteger(b) ? idiv(a, b) : a / b));
export const rem = arith("mod", (a, b) => a % b);
export const lt = ordered("lt", (a, b) => (typeof a === "string" ? scmp(a, b) < 0 : a < b));
export const le = ordered("le", (a, b) => (typeof a === "string" ? scmp(a, b) <= 0 : a <= b));
export const gt = ordered("gt", (a, b) => (typeof a === "string" ? scmp(a, b) > 0 : a > b));
export const ge = ordered("ge", (a, b) => (typeof a === "string" ? scmp(a, b) >= 0 : a >= b));
export const eq = binop("eq", (a, b) => a === b || veq(a, b));
export const ne = binop("ne", (a, b) => !(a === b || veq(a, b)));
export const pow = arith("pow", fpow);
export function neg(a) {
  if (isPy(a)) return pyDecode(pyCall({ op: "neg", a: pyEncode(a) }));
  if (!isNumV(a)) panic(`expected a number, found ${kindName(a)}`);
  return isFl(a) ? fbox(-unbox(a)) : a === 0 ? 0 : -a;
}
/**
 * `o[k]` through an `any`: an index or a key of typed keys is plain; a key of a Map of `any` keys is the one
 * box of its number (`keyOf`), as its methods use.
 */
const keyIn = (o, k) => (ANY_KEYED.has(o) ? keyOf(k) : o instanceof Map && !typedDesc(plainOf(heldTypes.get(o)?.key)) ? keyBox(k) : unbox(k));
export function get(o, k) {
  if (isPy(o)) return pyDecode(pyCall({ op: "getitem", ref: o[PYREF], key: pyEncode(k) }));
  k = keyIn(o, k);
  // An element of a `number[]`, a value of a Map of `number`s: boxed, see `fbox`
  if (o instanceof Map) return elemOut(o, mget(o, k));
  if (typeof o === "string") return sidx(o, k);
  if (!Array.isArray(o)) return o[k];
  if (k < 0 || k >= o.length) panic(`index out of bounds: the length is ${o.length} but the index is ${k}`);
  return elemOut(o, o[k]);
}
/**
 * `x`, an element of the array or Map `a` read through an `any`: a whole `number` boxed (`fbox`), a function
 * described as the type `a` was put in with says.
 */
function elemOut(a, x) {
  const e = plainOf(heldTypes.get(a)?.e);
  if (e === undefined) return x;
  if (e.k === "v") return e.s === "number" ? fbox(x) : x;
  return e.k === "fn" ? hold(x, e) : x;
}
export function set(o, k, v) {
  if (isPy(o)) pyCall({ op: "setitem", ref: o[PYREF], key: pyEncode(k), value: pyEncode(v) });
  else {
    k = keyIn(o, k);
    // Into an array or Map of typed elements: a whole float unboxed
    if (typedDesc(plainOf(heldTypes.get(o)?.e))) v = unbox(v);
    // A Map held in an `any`: `m[k] = v` is `m.set(k, v)`
    if (o instanceof Map) mset(o, k, v);
    else o[k] = Array.isArray(o) ? v : unbox(v);
  }
}
export function iter(v) {
  if (isPy(v)) return pyDecode(pyCall({ op: "iter", ref: v[PYREF] }));
  // The elements of a `number[]`: boxed, see `fbox`
  if (Array.isArray(v) && heldFloats(v)) return v.map(fbox);
  // functions: described, `elemOut`
  if (Array.isArray(v) && plainOf(heldTypes.get(v)?.e)?.k === "fn") return v.map((x) => elemOut(v, x));
  // Of the program's own values only an array or a string: a Map, a Set, an object of a class stop, as on the
  // other targets
  if (v instanceof Map || v instanceof Set || v instanceof AvFloat || typeof v?.constructor?.__type === "string" || v?.constructor?.__tuple) panic(`cannot loop over ${kindName(v)}`);
  if (v != null && typeof v[Symbol.iterator] === "function") return v;
  if (v && typeof v === "object") return Object.entries(v);
  panic(`cannot loop over ${kindName(v)}`);
}

// Python runs in a child process driven by a worker thread.
export class PyError extends Error {
  constructor(e) {
    super(e.msg);
    this.name = e.type;
    this.pyTraceback = e.tb || "";
  }
  static __fmt(v) { return errFmt(v); }
}
let pyState = null;
function pyStart() {
  if (!isNode) throw new Error("Python modules are only available when running on Node.js (`av run`)");
  const { Worker } = globalThis.__avWorkerThreads;
  const sab = new SharedArrayBuffer(8 + (1 << 20), { maxByteLength: 8 + (1 << 30) });
  const here = nodeUrl.fileURLToPath(new URL(".", import.meta.url));
  const python = process.env.AEVIUM_PYTHON || (process.platform === "win32" ? "python" : "python3");
  const worker = new Worker(new URL("./aevium_pyworker.mjs", import.meta.url), {
    workerData: { sab, python, script: here + "aevium_py.py" },
  });
  worker.unref();
  pyState = { sab, ctrl: new Int32Array(sab, 0, 2), worker };
}
const dec = new TextDecoder();
export function pyCall(req) {
  if (!pyState) pyStart();
  const { sab, ctrl, worker } = pyState;
  Atomics.store(ctrl, 0, 0);
  worker.postMessage(JSON.stringify(req));
  while (Atomics.load(ctrl, 0) === 0) Atomics.wait(ctrl, 0, 0, 50);
  const len = Atomics.load(ctrl, 1);
  const text = dec.decode(new Uint8Array(sab, 8, len).slice());
  const res = JSON.parse(text);
  if (res.out) write(res.out);
  if (res.err) throw new PyError(res.err);
  return res.ok;
}
function pyEncode(v) {
  if (v instanceof AvFloat) return { $f: v.v };
  if (v && typeof v === "object" && v[FL] !== undefined) return pyEncode(hinted(v.v, v[FL]));
  if (v && typeof v === "object" && v.$f !== undefined && Object.keys(v).length === 1) return v;
  if (isPy(v)) return { $ref: v[PYREF] };
  if (Array.isArray(v)) return v.map(pyEncode);
  if (v && typeof v === "object") {
    const o = {};
    for (const [k, x] of Object.entries(v)) o[k] = pyEncode(x);
    return { $dict: o };
  }
  if (typeof v === "function") throw new Error("cannot pass a function to Python");
  return v === undefined ? null : v;
}
function pyDecode(v) {
  if (Array.isArray(v)) return v.map(pyDecode);
  if (v && typeof v === "object" && v.$ref !== undefined) return pyProxy(v.$ref);
  return v;
}
function pyProxy(id) {
  const target = function () {};
  return new Proxy(target, {
    get(_, p) {
      if (p === PYREF) return id;
      if (p === "then") return undefined;
      if (p === Symbol.toPrimitive) return (hint) => (hint === "number" ? pyCall({ op: "float", ref: id }) : pyCall({ op: "str", ref: id }));
      if (p === Symbol.iterator) return function* () { yield* pyDecode(pyCall({ op: "iter", ref: id })); };
      if (nodeUtil && p === nodeUtil.inspect.custom) return () => pyCall({ op: "repr", ref: id });
      if (typeof p === "symbol") return undefined;
      if (p === "toString") return () => pyCall({ op: "str", ref: id });
      return pyDecode(pyCall({ op: "getattr", ref: id, name: p }));
    },
    set(_, p, v) {
      pyCall({ op: "setattr", ref: id, name: String(p), value: pyEncode(v) });
      return true;
    },
    apply(_, __, args) {
      let kwargs = null;
      if (args.length && args[args.length - 1] && args[args.length - 1][KW]) {
        const k = args.pop();
        kwargs = {};
        for (const [n, x] of Object.entries(k)) kwargs[n] = pyEncode(x);
      }
      return pyDecode(pyCall({ op: "call", ref: id, args: args.map(pyEncode), kwargs }));
    },
  });
}
export const py = {
  import(name) { return pyDecode(pyCall({ op: "import", name })); },
  from(name, attr) {
    const m = pyCall({ op: "import", name });
    return pyDecode(pyCall({ op: "getattr", ref: m.$ref, name: attr }));
  },
};

const C = (isNode && process.stderr.isTTY && !process.env.NO_COLOR)
  ? { red: (s) => `\x1b[1;31m${s}\x1b[0m`, blue: (s) => `\x1b[1;34m${s}\x1b[0m`, bold: (s) => `\x1b[1m${s}\x1b[0m`, dim: (s) => `\x1b[2m${s}\x1b[0m`, cyan: (s) => `\x1b[1;36m${s}\x1b[0m` }
  : { red: (s) => s, blue: (s) => s, bold: (s) => s, dim: (s) => s, cyan: (s) => s };

// Programs built with `--target wasm` keep their functions in a `.wasm` file.
let wasmMeta = null;
const toPath = (u) => { if (isNode && u.startsWith("file://")) { try { return nodeUrl.fileURLToPath(u); } catch {} } return u; };
export async function wasm(url, self, env, meta) {
  const bytes = isNode ? nodeFs.readFileSync(url) : await (await fetch(url)).arrayBuffer();
  const { instance } = await WebAssembly.instantiate(bytes, { env });
  meta.files = meta.files.map(toPath);
  meta.self = toPath(String(self));
  wasmMeta = meta;
  return instance.exports;
}
function wasmFrame(line) {
  const m = /wasm-function\[(\d+)\]:0x([0-9a-f]+)/.exec(line);
  if (!m || !wasmMeta) return null;
  const off = parseInt(m[2], 16);
  let best = null;
  for (const l of wasmMeta.locs) if (l[0] <= off && (!best || l[0] > best[0])) best = l;
  const fn = wasmMeta.fns[+m[1]] ?? "";
  return best ? { fn, file: wasmMeta.files[best[1]], line: best[2], col: best[3] } : null;
}

function parseStack(stack) {
  const frames = [];
  for (const line of String(stack || "").split("\n")) {
    if (line.includes("wasm-function[")) {
      const w = wasmFrame(line);
      if (w) frames.push(w);
      continue;
    }
    const m = /^\s*at (?:async )?(?:(.*?) \()?(.*?):(\d+):(\d+)\)?$/.exec(line);
    if (!m) continue;
    let file = m[2];
    if (file.startsWith("file://")) { try { file = nodeUrl.fileURLToPath(file); } catch {} }
    // Helper code in the generated module (calls into and out of WebAssembly) is not shown.
    if (wasmMeta && file === wasmMeta.self) continue;
    frames.push({ fn: m[1] || "", file, line: +m[3], col: +m[4] });
  }
  return frames;
}
function displayPath(p) {
  if (p.startsWith("aevium:")) return p.slice(7);
  if (!isNode) return p;
  // Windows paths differ in slash direction and drive-letter case (`c:\x` vs `C:/x`).
  const norm = (s) => s.replace(/\\/g, "/");
  const cwd = norm(process.cwd()) + "/", q = norm(p);
  const fold = (s) => (process.platform === "win32" ? s.toLowerCase() : s);
  return fold(q).startsWith(fold(cwd)) ? q.slice(cwd.length) : q;
}
function codeFrame(f) {
  let text;
  if (f.file.startsWith("aevium:")) return "";
  try { text = nodeFs.readFileSync(f.file, "utf8").split(/\r?\n/)[f.line - 1]; } catch { return ""; }
  if (text === undefined) return "";
  const w = Math.max(2, String(f.line).length);
  const pad = " ".repeat(w);
  let len = 1;
  const rest = text.slice(f.col - 1);
  const m = /^[A-Za-z_][A-Za-z0-9_]*/.exec(rest);
  if (m) len = m[0].length;
  return `${pad} ${C.blue("|")}\n${C.blue(String(f.line).padStart(w))} ${C.blue("|")} ${text}\n${pad} ${C.blue("|")} ${" ".repeat(f.col - 1)}${C.red("^".repeat(len))}\n`;
}
function fnName(f) {
  if (!f.fn || f.fn === "<anonymous>") return "<top level>";
  if (f.fn.startsWith("new ")) return f.fn.slice(4) + " {...}";
  return f.fn.replace(/\$\d*(?=\.|$)/g, "");
}
const WASM_TRAPS = {
  "divide by zero": "attempt to divide by zero",
  "remainder by zero": "attempt to calculate the remainder with a divisor of zero",
  "float unrepresentable in integer range": "cannot convert this number to an integer (not finite or out of range)",
  "unreachable": "entered unreachable code",
};
export function report(err) {
  flush();
  const e = err instanceof Error ? err : new Error(String(err));
  let title;
  if (e instanceof AvPanic) title = `${C.red("panic")}${C.bold(": " + e.message)}`;
  else if (e instanceof AvError) title = `${C.red("error")}${C.bold(": " + e.message)}`;
  else if (e instanceof AvThrown && e.value?.constructor?.__error === true) title = `${C.red("error")}${C.bold(": " + e.value.message)}`;
  else if (e instanceof AvThrown) title = `${C.red("error")}${C.bold(": uncaught value: " + ddbg(e.value))}`;
  else if (e instanceof PyError) title = `${C.red("python error")}${C.bold(`: ${e.name}: ${e.message}`)}`;
  else if (e instanceof RangeError && /call stack/.test(e.message)) title = `${C.red("panic")}${C.bold(": stack overflow (too much recursion)")}`;
  else if (typeof WebAssembly !== "undefined" && e instanceof WebAssembly.RuntimeError) title = `${C.red("panic")}${C.bold(": " + (WASM_TRAPS[e.message] ?? e.message))}`;
  else title = `${C.red("error")}${C.bold(`: ${e.name}: ${e.message}`)}`;
  const frames = parseStack(e.stack);
  // An error from a task: what called the task's code (the task scheduler) is not shown.
  if (e.__avTask === true) {
    const lastOwn = frames.findLastIndex((f) => /\.avw?$/.test(f.file));
    if (lastOwn >= 0) frames.length = lastOwn + 1;
  }
  // Drop the synthetic frame for the generated `main()` call at the end of the module.
  const lastAv = frames.findLastIndex((f) => /\.avw?$/.test(f.file));
  if (lastAv > 0 && (!frames[lastAv].fn || frames[lastAv].fn === "<anonymous>")) {
    const prev = frames.slice(0, lastAv).findLast((f) => /\.avw?$/.test(f.file));
    if (prev && prev.fn === "main") frames.splice(lastAv, 1);
  }
  const av = frames.filter((f) => /\.avw?$/.test(f.file));
  let out = title + "\n";
  if (av.length) {
    // An error inside a library module written in Aevium (`aevium:internal/...`) is shown where the program
    // called into the library.
    const at = av.find((f) => !f.file.startsWith("aevium:")) ?? av[0];
    out += ` ${C.blue("-->")} ${displayPath(at.file)}:${at.line}:${at.col}\n`;
    out += codeFrame(at);
  }
  if (e instanceof PyError && e.pyTraceback) {
    out += `\n${C.bold("python traceback:")}\n${C.dim(e.pyTraceback.trimEnd())}\n`;
  }
  if (frames.length) {
    out += `\n${C.bold("stack trace")} ${C.dim("(most recent call first)")}:\n`;
    let i = 0, hidden = 0, hiddenWhere = new Set();
    const flushHidden = () => {
      if (hidden) out += C.dim(`      ... ${hidden} frame${hidden > 1 ? "s" : ""} in ${[...hiddenWhere].join(", ")}\n`);
      hidden = 0; hiddenWhere = new Set();
    };
    const key = (f) => `${fnName(f)}|${f.file}|${f.line}|${f.col}`;
    for (let k = 0; k < frames.length; k++) {
      const f = frames[k];
      // An adapter the checker made for an interface call is not shown
      if (fnName(f).includes(".__if_")) continue;
      if (/\.avw?$/.test(f.file)) {
        flushHidden();
        out += `  ${C.dim(String(i++).padStart(3) + ":")} ${C.cyan(fnName(f).padEnd(16))} ${C.dim("at")} ${displayPath(f.file)}:${f.line}:${f.col}\n`;
        // Runs of identical frames (deep recursion) are shown once with a count.
        let same = 0;
        while (k + same + 1 < frames.length && key(frames[k + same + 1]) === key(f)) same++;
        if (same >= 2) {
          out += C.dim(`      ... the frame above repeats ${same} more times\n`);
          i += same;
          k += same;
        }
      } else if (!/aevium_rt\.mjs$/.test(f.file)) {
        hidden++;
        const nm = /node_modules[\\/]((?:@[^\\/]+[\\/])?[^\\/]+)/.exec(f.file);
        hiddenWhere.add(nm ? nm[1].replace(/\\/g, "/") : f.file.startsWith("node:") ? "node internals" : displayPath(f.file));
      }
    }
    flushHidden();
  }
  if (e instanceof PyError && e.name === "ModuleNotFoundError") {
    const m = /'([^']+)'/.exec(e.message);
    out += `\n ${C.blue("=")} ${C.cyan("help")}: install it with \`av install pylib:${m ? m[1].split(".")[0] : "<package>"}\`\n`;
  }
  if (isNode) process.stderr.write("\n" + out);
  else {
    const el = typeof document !== "undefined" ? document.getElementById("err") : null;
    if (el) el.textContent += out;
    console.error(out);
  }
}

if (!isNode && typeof addEventListener === "function") {
  // In a browser: show uncaught errors the same way (in `<pre id="err">` when the page has one).
  addEventListener("error", (ev) => { if (ev.error) { report(ev.error); ev.preventDefault(); } });
  addEventListener("unhandledrejection", (ev) => { report(ev.reason); ev.preventDefault(); });
}
if (isNode) {
  globalThis.__avWorkerThreads = await import("node:worker_threads");
  const handler = (e) => { report(e); process.exit(101); };
  process.on("uncaughtException", handler);
  process.on("unhandledRejection", handler);
  process.on("exit", flush);
}

// Mirrors the interpreter so both targets print the same.
function needNode(what) {
  if (!isNode) panic(`${what} is not available in the browser`);
}
function fsError(what, path, e) {
  if (e.code === "ENOENT") return `${what} \`${path}\`: no such file or folder`;
  if (e.code === "EACCES" || e.code === "EPERM") return `${what} \`${path}\`: permission denied`;
  if (e.code === "EEXIST") return `${what} \`${path}\`: it already exists`;
  return `${what} \`${path}\`: ${e.message}`;
}
/** Stops at U+0000 in a path, program, argument or environment entry (the same message on every target). */
function noNul(...texts) {
  for (const s of texts) {
    if (typeof s === "string" && s.includes("\0")) panic("a path, program, argument or environment entry contains the character U+0000, where the system would cut it off");
  }
}
function fsTry(what, path, f) {
  needNode("std.fs");
  noNul(path);
  try { return f(); } catch (e) { if (e instanceof AvPanic) throw e; panic(fsError(what, path, e)); }
}
const isDir = (p) => { try { return nodeFs.statSync(p).isDirectory(); } catch { return false; } };
// JSON: Maps become objects, Sets arrays, data types objects (fields in order).
/**
 * A Map as a JSON object: its entries in their order (a JavaScript object would put keys such as "2" first;
 * the interpreter keeps the Map's order).
 */
class JObj { constructor(e) { this.e = e; } }
/** JSON text of what `toJson` gives, as `JSON.stringify(v, null, ind.length)` writes it. */
function jsonWrite(v, ind, pre) {
  const open = (o, c, items) => (items.length === 0 ? o + c : ind === "" ? o + items.join(",") + c : `${o}\n${pre}${ind}${items.join(`,\n${pre}${ind}`)}\n${pre}${c}`);
  if (Array.isArray(v)) return open("[", "]", v.map((x) => jsonWrite(x, ind, pre + ind)));
  if (v instanceof JObj || (v !== null && typeof v === "object")) {
    const es = v instanceof JObj ? v.e : Object.entries(v);
    return open("{", "}", es.map(([k, x]) => JSON.stringify(k) + (ind === "" ? ":" : ": ") + jsonWrite(x, ind, pre + ind)));
  }
  if (typeof v === "bigint") return String(v);
  return typeof v === "number" ? jsonNumber(v) : JSON.stringify(v);
}
// A number as `print` writes it, without the `.0`: every target writes the same digits.
function jsonNumber(x) {
  if (Object.is(x, -0)) return "-0";
  return Number.isInteger(x) && Math.abs(x) < 1e21 ? x.toFixed(0) : fstr(x);
}
function toJson(v) {
  if (v === null || v === undefined || v === NONE) return null;
  if (typeof v === "number") return Number.isFinite(v) ? v : null;
  if (v instanceof AvFloat) return v.v;
  // (a `u64` is a BigInt: `jsonWrite` has its digits)
  if (typeof v !== "object") {
    if (typeof v === "function") panic("cannot convert a function to JSON");
    return v;
  }
  if (Array.isArray(v)) return v.map(toJson);
  if (v instanceof Set) return Array.from(v, toJson);
  if (v instanceof Map) return new JObj(Array.from(v, ([k, x]) => [String(k), toJson(x)]));
  // An enum value, language 0.6: a case without data is its name, one with data an object with `type`
  if (v.$tag !== undefined) {
    const [name, fs] = v.constructor.__json[v.$tag];
    if (fs.length === 0) return name;
    const o = { type: name };
    fs.forEach((f, k) => { o[f] = toJson(v.$v[k]); });
    return o;
  }
  const o = {};
  // `__op_*`: the hidden operator fields of a generic class, never written
  for (const k of Object.keys(v)) if (!k.startsWith("__op_")) o[k.endsWith("$") ? k.slice(0, -1) : k] = toJson(v[k]);
  return o;
}
// A parsed JSON object keeps the order of the text, as on every other target.
const JSON_ORDER = Symbol("order");
const REPARSE = Symbol("reparse");
const isIndexKey = (k) => { const c = k.charCodeAt(0); return c >= 48 && c <= 57 && /^(0|[1-9]\d*)$/.test(k) && Number(k) < 4294967295; };
/** The entries of a parsed JSON object in the order of the text. */
function jentries(v) {
  const o = v[JSON_ORDER];
  if (o !== undefined) return o.map((k) => [k, v[k]]);
  const es = Object.entries(v);
  if (es.length > 1 && isIndexKey(es[0][0])) throw REPARSE;
  return es;
}
/** `f` of the JSON text `s` parsed; again with the order of the text when `f` asks (`REPARSE`). */
function jsonOrdered(s, f) {
  const v = parseJsonText(s);
  try { return f(v); } catch (e) { if (e !== REPARSE) throw e; return f(orderedJson(s)); }
}
/**
 * JSON text `s` (known to be valid: `JSON.parse` took it) parsed with the order of every object's keys kept
 * where JavaScript would change it.
 */
function orderedJson(s) {
  let pos = 0;
  const ws = () => { for (;;) { const c = s.charCodeAt(pos); if (c === 32 || c === 10 || c === 13 || c === 9) pos++; else return; } };
  const str = () => {
    const start = pos;
    let i = pos + 1;
    for (;;) {
      const j = s.indexOf('"', i);
      let b = 0;
      for (let k = j - 1; s.charCodeAt(k) === 92; k--) b++;
      i = j + 1;
      if (b % 2 === 0) break;
    }
    pos = i;
    const raw = s.slice(start + 1, pos - 1);
    return raw.indexOf("\\") < 0 ? raw : JSON.parse(s.slice(start, pos));
  };
  const value = () => {
    ws();
    const c = s[pos];
    if (c === '"') return str();
    if (c === "[") {
      pos++; ws();
      const a = [];
      if (s[pos] === "]") { pos++; return a; }
      for (;;) { a.push(value()); ws(); if (s[pos++] === "]") return a; }
    }
    if (c === "{") {
      pos++; ws();
      const o = {}, keys = [];
      let index = false;
      if (s[pos] === "}") { pos++; return o; }
      for (;;) {
        ws();
        const k = str();
        ws(); pos++;
        const x = value();
        if (!Object.hasOwn(o, k)) { keys.push(k); index ||= isIndexKey(k); }
        Object.defineProperty(o, k, { value: x, writable: true, enumerable: true, configurable: true });
        ws();
        if (s[pos++] === "}") break;
      }
      if (index && keys.length > 1) o[JSON_ORDER] = keys;
      return o;
    }
    const start = pos;
    while (pos < s.length && !",]} \n\r\t".includes(s[pos])) pos++;
    const t = s.slice(start, pos);
    return t === "true" ? true : t === "false" ? false : t === "null" ? null : Number(t);
  };
  return value();
}
function fromJson(v) {
  if (Array.isArray(v)) {
    const a = v.map(fromJson);
    heldTypes.set(a, ANY_ARRAY);
    return a;
  }
  if (v && typeof v === "object") {
    const m = new Map(jentries(v).map(([k, x]) => [k, fromJson(x)]));
    heldTypes.set(m, ANY_MAP);
    return m;
  }
  // A whole number has no -0: that is a `number`
  return Object.is(v, -0) ? fbox(v) : v;
}
// Typed `json.parse`: checks parsed JSON against a type description and builds the value.
function jsonKind(v) { return v === null ? "null" : Array.isArray(v) ? "array" : typeof v === "object" ? "object" : typeof v; }
function jsonTyped(v, d, path, types) {
  const bad = (what) => panic(`JSON does not match: expected ${what} at ${path}, found ${jsonKind(v)}`);
  if (d === "a") return fromJson(v);
  if (d === "i") {
    if (typeof v !== "number") bad("integer");
    if (!Number.isInteger(v)) panic(`JSON does not match: expected integer at ${path}, found a number with a fraction`);
    return v + 0;
  }
  if (d === "f") return typeof v === "number" ? v : bad("number");
  if (d === "b") return typeof v === "boolean" ? v : bad("boolean");
  if (d === "s") return typeof v === "string" ? v : bad("string");
  if (d[0] === "null") return v === null ? null : jsonTyped(v, d[1], path, types);
  if (d[0] === "arr") return Array.isArray(v) ? v.map((x, i) => jsonTyped(x, d[1], `${path}[${i}]`, types)) : bad("array");
  const isObj = v !== null && typeof v === "object" && !Array.isArray(v);
  if (d[0] === "map") return isObj ? new Map(jentries(v).map(([k, x]) => [k, jsonTyped(x, d[1], `${path}.${k}`, types)])) : bad("object");
  if (d[0] === "enum") {
    // Language 0.6: `"Red"`, or `{"type": "Circle", "radius": 2}`
    const [Class, , cases] = types[d[1]];
    let name = v, o = null;
    if (isObj) {
      if (typeof v.type !== "string") panic(`JSON does not match: expected a \`${Class.__type}\` at ${path}: an object needs a "type" with the name of a case`);
      name = v.type; o = v;
    } else if (typeof v !== "string") bad(`a \`${Class.__type}\``);
    const tag = cases.findIndex((c) => c[0] === name);
    if (tag < 0) panic(`JSON does not match: \`${Class.__type}\` has no case "${name}" (at ${path})`);
    return new Class(tag, cases[tag][1].map(([f, fd]) => {
      if (o !== null && Object.hasOwn(o, f)) return jsonTyped(o[f], fd, `${path}.${f}`, types);
      if (fd[0] === "null") return null;
      panic(`JSON does not match: missing field ${path}.${f}`);
    }));
  }
  if (!isObj) bad("object");
  const [Class, fields] = types[d[1]];
  return new Class(...fields.map(([f, fd, dflt]) => {
    if (Object.hasOwn(v, f)) return jsonTyped(v[f], fd, `${path}.${f}`, types);
    if (fd[0] === "null") return null;
    if (dflt) return dflt();   // (a field with a default value)
    panic(`JSON does not match: missing field ${path}.${f}`);
  }));
}
// Where malformed JSON goes wrong (same scanner as the interpreter and the C runtime).
function jsonErrorPos(s) {
  let pos = 0;
  const ws = () => { while (pos < s.length && " \n\t\r".includes(s[pos])) pos++; };
  const hex4 = () => {
    if (pos + 4 > s.length) throw 0;
    let v = 0;
    for (let k = 0; k < 4; k++) { const d = parseInt(s[pos], 16); if (Number.isNaN(d) || !/[0-9a-fA-F]/.test(s[pos])) throw 0; pos++; v = v * 16 + d; }
    return v;
  };
  const string = () => {
    pos++;
    for (;;) {
      if (pos >= s.length) throw 0;
      const c = s[pos];
      if (c === '"') { pos++; return; }
      if (c.charCodeAt(0) < 0x20) throw 0;
      if (c !== "\\") { pos++; continue; }
      pos++;
      if (pos >= s.length) throw 0;
      const e = s[pos];
      if ('ntrbf"\\/'.includes(e)) { pos++; continue; }
      if (e !== "u") throw 0;
      pos++;
      const cp = hex4();
      if (cp >= 0xd800 && cp <= 0xdbff && s[pos] === "\\" && s[pos + 1] === "u") { pos += 2; hex4(); }
    }
  };
  const digits = () => { const start = pos; while (pos < s.length && s[pos] >= "0" && s[pos] <= "9") pos++; return pos - start; };
  const value = (depth) => {
    if (depth > 512) throw 0;
    ws();
    if (pos >= s.length) throw 0;
    const c = s[pos];
    if (c === '"') return string();
    if (c === "{" || c === "[") {
      const close = c === "{" ? "}" : "]";
      pos++; ws();
      if (s[pos] === close) { pos++; return; }
      for (;;) {
        if (c === "{") { ws(); if (s[pos] !== '"') throw 0; string(); ws(); if (s[pos] !== ":") throw 0; pos++; }
        value(depth + 1); ws();
        if (s[pos] === ",") { pos++; continue; }
        if (s[pos] === close) { pos++; return; }
        throw 0;
      }
    }
    for (const lit of ["true", "false", "null"]) if (s.startsWith(lit, pos)) { pos += lit.length; return; }
    if (c === "-") pos++;
    const first = pos, n = digits();
    if (n === 0) throw 0;
    if (n > 1 && s[first] === "0") { pos = first + 1; throw 0; }
    if (s[pos] === ".") { pos++; if (digits() === 0) throw 0; }
    if (s[pos] === "e" || s[pos] === "E") { pos++; if (s[pos] === "+" || s[pos] === "-") pos++; if (digits() === 0) throw 0; }
  };
  try { value(0); ws(); if (pos === s.length) return null; } catch (e) { if (e !== 0) throw e; }
  let line = 1, col = 1;
  for (const ch of s.slice(0, pos)) { if (ch === "\n") { line++; col = 1; } else col++; }
  return [line, col];
}
// Stops when a text in `v` has half a character (`"\ud800"`), which no Aevium string holds.
function wellFormed(v) {
  if (typeof v === "string") { if (/[\ud800-\udfff]/u.test(v)) panic("invalid JSON"); }
  else if (v !== null && typeof v === "object") for (const k in v) { wellFormed(k); wellFormed(v[k]); }
}
function parseJsonText(s) {
  try {
    const v = JSON.parse(s);
    if (/\\u[dD]/.test(s)) wellFormed(v);
    return v;
  } catch (e) {
    if (e instanceof AvPanic) throw e;
    const at = jsonErrorPos(s);
    panic(at ? `invalid JSON (line ${at[0]}, column ${at[1]})` : "invalid JSON");
  }
}
// Which program a name means: Node and the system are always given the program's
// full path.
/** The file `path`, or `path` with one of the endings Windows runs, or null. */
function winProgramAt(path) {
  const endings = [".com", ".exe", ".bat", ".cmd"];
  // Windows drops dots and spaces at the end of a name: `x.bat .` is `x.bat`
  const full = nodePath.resolve(path).replace(/[. ]+$/, "");
  for (const e of nodePath.basename(path).includes(".") ? ["", ...endings] : [...endings, ""]) {
    try { if (!nodeFs.statSync(full + e).isDirectory()) return full + e; } catch { /* the next one */ }
  }
  return null;
}
/**
 * The program `cmd` names: as given when it has a folder in it, else from the folders of PATH that say where
 * they start (not `.` or an empty one). Null when there is none.
 */
function programOf(cmd) {
  const win = process.platform === "win32";
  if (cmd === "") return null;
  if (win ? /[\\/:]/.test(cmd) : cmd.includes("/")) return win ? winProgramAt(cmd) : cmd;
  let refused = null;
  for (const part of (process.env.PATH ?? (win ? "" : "/bin:/usr/bin")).split(win ? ";" : ":")) {
    const dir = win ? part.replaceAll('"', "") : part;
    if (win ? !/^([^\\/]:[\\/]|[\\/]{2}.)/.test(dir) : dir[0] !== "/") continue;
    if (win) { const found = winProgramAt(dir + "\\" + cmd); if (found) return found; continue; }
    const at = dir + "/" + cmd;
    try {
      if (nodeFs.statSync(at).isDirectory()) continue;
      refused ??= at;
      nodeFs.accessSync(at, nodeFs.constants.X_OK);
      return at;
    } catch { /* the next one */ }
  }
  // One that is there but may not be run: the system says why
  return refused;
}
/**
 * The command line for cmd.exe that runs a batch file: each argument in quotes where cmd.exe could read
 * something in it, `"` doubled, `%` after a piece of a variable that is empty (CVE-2024-24576).
 */
function batchLine(cmd, program, args) {
  if (/["%^]/.test(program)) panic(`cannot run \`${cmd}\`: the path of a batch file cannot contain \`%\` or \`^\``);
  let line = `/e:ON /v:OFF /d /c ""${program}"`;
  for (const a of args) {
    if (/[\r\n]/.test(a)) panic(`cannot run \`${cmd}\`: an argument for a batch file cannot contain a line break`);
    const quote = a === "" || a.endsWith("\\") || /[^0-9A-Za-z#$*+\-./:?@\\_\u00a0-\uffff]/.test(a) ? '"' : "";
    let text = a.replace(/(\\*)"/g, '$1$1""').replaceAll("%", "%%cd:~,%");
    if (quote) text = text.replace(/\\+$/, "$&$&");
    line += ` ${quote}${text}${quote}`;
  }
  return line + '"';
}
/** What Node's spawn functions need to start `cmd`: [file, arguments, options]. Null: no such program. */
function startOf(cmd, args) {
  noNul(cmd, ...args);
  const file = programOf(cmd);
  if (file === null) return null;
  if (process.platform === "win32" && /\.(bat|cmd)$/i.test(file)) {
    return [(process.env.SystemRoot ?? "C:\\Windows") + "\\System32\\cmd.exe", [batchLine(cmd, file, args)], { argv0: "cmd.exe", windowsVerbatimArguments: true }];
  }
  return [file, args, { argv0: cmd }];
}
function runCmd(cmd, args) {
  needNode("running programs");
  const start = startOf(cmd, args);
  if (!start) throw { msg: `cannot run \`${cmd}\`: program not found` };
  flush();
  try { return nodeCp.execFileSync(start[0], start[1], { ...start[2], encoding: "utf8", stdio: ["inherit", "pipe", "pipe"], maxBuffer: 1 << 30 }); } catch (e) {
    if (e.code === "ENOENT") throw { msg: `cannot run \`${cmd}\`: program not found` };
    if (typeof e.status !== "number") throw { msg: `cannot run \`${cmd}\`: ${e.message}` };
    const err = String(e.stderr ?? "").trim();
    throw { msg: `\`${cmd}\` failed with exit code ${e.status}` + (err ? `: ${err}` : "") };
  }
}
// `__hostFetch`: Node's own `fetch`, made in a worker thread while this one waits (Atomics.wait), so the
// request looks like any other call.

// The children live in a worker thread (node's child processes report through events); each call posts a
// request and waits on the shared buffer, as `hostFetch` does.
const CHILD_WORKER = `
const { workerData, parentPort } = require("node:worker_threads");
const cp = require("node:child_process");
const { sab } = workerData;
const ctrl = new Int32Array(sab, 0, 2);
const enc = new TextEncoder();
function respond(v) {
  const bytes = enc.encode(JSON.stringify(v));
  if (8 + bytes.length > sab.byteLength) sab.grow(8 + bytes.length);
  new Uint8Array(sab, 8, bytes.length).set(bytes);
  Atomics.store(ctrl, 1, bytes.length);
  Atomics.store(ctrl, 0, 1);
  Atomics.notify(ctrl, 0);
}
const kids = new Map();
let next = 1;
function stream(k, s) {
  // (unread bytes and whether it ended; a waiting read is answered when more comes)
  const st = { buf: Buffer.alloc(0), ended: false };
  if (!s) { st.ended = true; return st; }
  s.on("data", (b) => { if (!k.dropped) st.buf = Buffer.concat([st.buf, b]); poke(k); });
  s.on("end", () => { st.ended = true; poke(k); });
  s.on("error", () => { st.ended = true; poke(k); });
  return st;
}
function poke(k) {
  const q = k.waiting;
  if (!q) return;
  if (q.op === "wait") {
    if (k.code !== undefined) { k.waiting = null; kids.delete(q.h); respond([k.code]); }
    return;
  }
  const st = k.out[q.s];
  if (q.op === "line") {
    const at = st.buf.indexOf(10);
    if (at >= 0) {
      let end = at;
      if (end > 0 && st.buf[end - 1] === 13) end--;
      const line = st.buf.subarray(0, end).toString("utf8");
      st.buf = st.buf.subarray(at + 1);
      k.waiting = null; respond([line]); return;
    }
    if (st.ended) {
      k.waiting = null;
      if (st.buf.length === 0) { respond([null]); return; }
      const line = st.buf.toString("utf8"); st.buf = Buffer.alloc(0);
      respond([line]); return;
    }
  } else if (st.buf.length > 0 || st.ended) {
    const n = Math.min(st.buf.length, q.max);
    const part = Array.from(st.buf.subarray(0, n));
    st.buf = st.buf.subarray(n);
    k.waiting = null; respond([part]);
  }
}
// A request with a time limit still waiting when it runs out gets null.
function later(k, q) {
  if (k.waiting !== q || !(q.ms >= 0)) return;
  setTimeout(() => { if (k.waiting === q) { k.waiting = null; respond([null]); } }, q.ms);
}
parentPort.on("message", (q) => {
  const k = kids.get(q.h);
  switch (q.op) {
    case "spawn": {
      const io = q.modes.map((m) => (m === "null" ? "ignore" : m));
      let c;
      try {
        c = cp.spawn(q.start[0], q.start[1], { ...q.start[2], stdio: io, cwd: q.folder || undefined, env: q.env, windowsHide: true });
      } catch (e) { respond([null, e.code === "ENOENT" ? "program not found" : e.message]); return; }
      const kid = { c, waiting: null, dropped: false, code: undefined };
      kid.out = [stream(kid, c.stdout), stream(kid, c.stderr)];
      if (c.stdin) c.stdin.on("error", () => {});
      c.on("exit", (code, signal) => { kid.code = typeof code === "number" ? code : -1; poke(kid); });
      let told = false;
      c.on("error", (e) => { if (!told) { told = true; respond([null, e.code === "ENOENT" ? "program not found" : e.message]); } });
      c.on("spawn", () => { if (!told) { told = true; const h = next++; kids.set(h, kid); respond([h]); } });
      return;
    }
    case "write":
      k.c.stdin.write(q.text, (e) => respond([e ? "process.writeTo: the program has ended" : null]));
      return;
    case "close":
      if (k.c.stdin) k.c.stdin.end();
      respond([null]);
      return;
    case "line": case "bytes":
      k.waiting = q; poke(k);
      later(k, q);
      return;
    case "wait":
      // (with a time limit nothing happens until it has ended)
      if (q.ms < 0 || k.code !== undefined) {
        if (k.c.stdin) k.c.stdin.end();
        k.dropped = true; k.out.forEach((st) => { st.buf = Buffer.alloc(0); });
      }
      k.waiting = q; poke(k);
      later(k, q);
      return;
    case "kill":
      try { k.c.kill("SIGKILL"); } catch {}
      respond([null]);
      return;
  }
});
`;
let childState = null;
// Handle -> { input: open pipe, piped: [output, errors] }.
const children = new Map();
function childAsk(q) {
  if (!childState) {
    const { Worker } = globalThis.__avWorkerThreads;
    const sab = new SharedArrayBuffer(8 + (1 << 16), { maxByteLength: 8 + (1 << 30) });
    const worker = new Worker(CHILD_WORKER, { eval: true, workerData: { sab } });
    worker.unref();
    childState = { sab, ctrl: new Int32Array(sab, 0, 2), worker };
  }
  const { sab, ctrl, worker } = childState;
  Atomics.store(ctrl, 0, 0);
  worker.postMessage(q);
  while (Atomics.load(ctrl, 0) === 0) Atomics.wait(ctrl, 0, 0, 50);
  const len = Atomics.load(ctrl, 1);
  return JSON.parse(dec.decode(new Uint8Array(sab, 8, len).slice()));
}
function childOf(op, h) {
  const k = children.get(h);
  if (!k) panic(`process.${op}: \`${h}\` is not a running child of this program`);
  return k;
}
function childStream(op, k, n) {
  if (n !== 1 && n !== 2) panic(`process.${op}: the stream must be 1 (output) or 2 (errors), not \`${n}\``);
  if (!k.piped[n - 1]) panic(`process.${op}: stream ${n} of this child is not a pipe`);
  return n - 1;
}
// The environment of a program started by `exec` / `spawn`: this program's, without the `-NAME` entries of
// `env`, with its `NAME=value` entries.
function childEnv(cmd, env) {
  const out = { ...process.env };
  for (const e of env ?? []) {
    noNul(e);
    const at = e.indexOf("=");
    if (e[0] === "-" ? e.length < 2 || at >= 0 : at <= 0) panic(`cannot run \`${cmd}\`: the variable \`${e}\` is not written as \`NAME=value\``);
    if (e[0] === "-") delete out[e.slice(1)];
  }
  for (const e of env ?? []) {
    if (e[0] !== "-") out[e.slice(0, e.indexOf("="))] = e.slice(e.indexOf("=") + 1);
  }
  return out;
}
const childProcs = {
  spawn: (cmd, args, input = "pipe", output = "pipe", error = "inherit", folder = "", env = []) => {
    needNode("running programs");
    const modes = [input, output, error];
    for (const m of modes) if (m !== "pipe" && m !== "inherit" && m !== "null") panic(`process.spawn: \`${m}\` is not a stream mode: use "pipe", "inherit" or "null"`);
    noNul(cmd, ...args, folder);
    const childEnvironment = childEnv(cmd, env);
    if (folder && !isDir(folder)) panic(`cannot run \`${cmd}\`: the folder \`${folder}\` does not exist`);
    const start = startOf(cmd, args);
    if (!start) panic(`cannot run \`${cmd}\`: program not found`);
    flush();
    const r = childAsk({ op: "spawn", start, modes, folder, env: childEnvironment });
    if (r[0] === null) panic(`cannot run \`${cmd}\`: ${r[1]}`);
    children.set(r[0], { input: input === "pipe", piped: [output === "pipe", error === "pipe"] });
    return r[0];
  },
  writeTo: (h, text) => {
    const k = childOf("writeTo", h);
    if (!k.input) panic("process.writeTo: the input of this child is not an open pipe");
    flush();
    const r = childAsk({ op: "write", h, text });
    if (r[0] !== null) panic(r[0]);
  },
  closeInput: (h) => {
    const k = childOf("closeInput", h);
    if (k.input) { k.input = false; childAsk({ op: "close", h }); }
  },
  // `ms` 0 or more: a time limit; `null` when it runs out
  readLineFrom: (h, stream = 1, ms = -1) => {
    const k = childOf("readLineFrom", h);
    const s = childStream("readLineFrom", k, stream);
    flush();
    return childAsk({ op: "line", h, s, ms: Number(ms) })[0];
  },
  readBytesFrom: (h, max, stream = 1, ms = -1) => {
    const k = childOf("readBytesFrom", h);
    if (max < 1) panic(`process.readBytesFrom: \`max\` must be at least 1, not \`${max}\``);
    const s = childStream("readBytesFrom", k, stream);
    flush();
    return childAsk({ op: "bytes", h, s, max: Number(max), ms: Number(ms) })[0];
  },
  wait: (h, ms = -1) => {
    childOf("wait", h);
    flush();
    const code = childAsk({ op: "wait", h, ms: Number(ms) })[0];
    if (code !== null) children.delete(h);
    return code;
  },
  kill: (h) => { childOf("kill", h); childAsk({ op: "kill", h }); },
  exePath: () => (isNode ? process.execPath : ""),
  // There is no allocator of this program's own to count
  allocCount: () => 0,
  allocBytes: () => 0,
};
let fetchState = null;
const FETCH_WORKER = `
const { workerData, parentPort } = require("node:worker_threads");
const { sab } = workerData;
const ctrl = new Int32Array(sab, 0, 2);
const enc = new TextEncoder();
function respond(list) {
  const bytes = enc.encode(JSON.stringify(list));
  const need = 8 + bytes.length;
  if (need > sab.byteLength) {
    if (need <= sab.maxByteLength) sab.grow(need);
    else return respond(["the answer is too large", "0", "", ""]);
  }
  new Uint8Array(sab, 8, bytes.length).set(bytes);
  Atomics.store(ctrl, 1, bytes.length);
  Atomics.store(ctrl, 0, 1);
  Atomics.notify(ctrl, 0);
}
parentPort.on("message", async (q) => {
  try {
    const headers = [];
    for (let i = 0; i + 1 < q.headers.length; i += 2) headers.push([q.headers[i], q.headers[i + 1]]);
    const init = { method: q.method, headers, redirect: q.follow ? "follow" : "manual" };
    if (q.body !== "") init.body = q.body;
    if (q.ms > 0) init.signal = AbortSignal.timeout(q.ms);
    const r = await fetch(q.url, init);
    const body = q.method === "HEAD" ? "" : await r.text();
    const out = ["", String(r.status), r.statusText, body];
    for (const [k, v] of r.headers) out.push(k, v);
    respond(out);
  } catch (e) {
    const why = e && e.name === "TimeoutError" ? \`no answer within \${q.ms} ms\` : e && e.cause && e.cause.message ? e.cause.message : String(e && e.message || e);
    respond([why, "0", "", ""]);
  }
});
`;
export function hostFetch(method, url, headers, body, follow, ms) {
  if (!isNode) return ["a program in a browser cannot wait for an answer: use `fetch` in a web script", "0", "", ""];
  flush();
  if (!fetchState) {
    const { Worker } = globalThis.__avWorkerThreads;
    const sab = new SharedArrayBuffer(8 + (1 << 16), { maxByteLength: 8 + (1 << 30) });
    const worker = new Worker(FETCH_WORKER, { eval: true, workerData: { sab } });
    worker.unref();
    fetchState = { sab, ctrl: new Int32Array(sab, 0, 2), worker };
  }
  const { sab, ctrl, worker } = fetchState;
  Atomics.store(ctrl, 0, 0);
  worker.postMessage({ method, url, headers: [...headers], body, follow, ms: Number(ms) });
  while (Atomics.load(ctrl, 0) === 0) Atomics.wait(ctrl, 0, 0, 50);
  const len = Atomics.load(ctrl, 1);
  return JSON.parse(dec.decode(new Uint8Array(sab, 8, len).slice()));
}

// It works on the text's UTF-8 bytes, as the other targets do.
const reEnc = new TextEncoder(), reDec = new TextDecoder("utf-8", { ignoreBOM: true });
const RE_CHAR = 0, RE_ANY = 1, RE_CLASS = 2, RE_BOL = 3, RE_EOL = 4, RE_WORDB = 5, RE_NWORDB = 6, RE_GROUP = 7, RE_ALT = 8, RE_CAT = 9, RE_REP = 10;
let reW = 1; // (the bytes of the character `reCp` read)
function reCp(p, len, pos) {
  const c = p[pos];
  let k = c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
  if (pos + k > len) k = 1;
  reW = k;
  if (k === 1) return c;
  if (k === 2) return ((c & 0x1f) << 6) | (p[pos + 1] & 0x3f);
  if (k === 3) return ((c & 0x0f) << 12) | ((p[pos + 1] & 0x3f) << 6) | (p[pos + 2] & 0x3f);
  return ((c & 0x07) << 18) | ((p[pos + 1] & 0x3f) << 12) | ((p[pos + 2] & 0x3f) << 6) | (p[pos + 3] & 0x3f);
}
const reWidth = (b) => (b < 0x80 ? 1 : b < 0xe0 ? 2 : b < 0xf0 ? 3 : 4);
const reNode = (type) => ({ type, cp: 0, neg: false, group: -1, min: 0, max: 0, lazy: false, ranges: [], a: null, kids: [] });
const reDigit = (b) => b >= 0x30 && b <= 0x39;
function reShorthand(n, e) {
  const r = (lo, hi) => n.ranges.push(lo, hi);
  switch (e) {
    case 0x64: case 0x44: r(0x30, 0x39); break; // d D
    case 0x77: case 0x57: r(0x30, 0x39); r(0x41, 0x5a); r(0x61, 0x7a); r(0x5f, 0x5f); break; // w W
    case 0x73: case 0x53: // s S
      r(9, 13); r(0x20, 0x20); r(0x85, 0x85); r(0xa0, 0xa0); r(0x1680, 0x1680); r(0x2000, 0x200a); r(0x2028, 0x2029);
      r(0x202f, 0x202f); r(0x205f, 0x205f); r(0x3000, 0x3000); break;
    default: return false;
  }
  return true;
}
function reEscapeChar(e) {
  switch (e) { case 0x6e: return 10; case 0x74: return 9; case 0x72: return 13; case 0x66: return 12; case 0x76: return 11; case 0x30: return 0; }
  if ((e >= 0x61 && e <= 0x7a) || (e >= 0x41 && e <= 0x5a) || (e >= 0x31 && e <= 0x39)) return -1; // unknown escapes and back-references
  return e;
}
// An escape whose letter `e` was just read: also `\xHH`, `\uHHHH` and `\u{H...}`; -1 if not valid.
function reEscape(rp, e) {
  if (e !== 0x78 && e !== 0x75) return reEscapeChar(e);
  const braces = e === 0x75 && rp.pos < rp.len && rp.p[rp.pos] === 0x7b;
  const want = e === 0x78 ? 2 : 4;
  let v = 0, k = 0;
  if (braces) rp.pos++;
  while (rp.pos < rp.len && (braces ? rp.p[rp.pos] !== 0x7d : k < want)) {
    const c = rp.p[rp.pos];
    const d = c >= 0x30 && c <= 0x39 ? c - 0x30 : c >= 0x61 && c <= 0x66 ? c - 0x61 + 10 : c >= 0x41 && c <= 0x46 ? c - 0x41 + 10 : -1;
    if (d < 0 || k >= 6) return -1;
    v = v * 16 + d; k++; rp.pos++;
  }
  if (braces) { if (rp.pos >= rp.len || k === 0) return -1; rp.pos++; }
  else if (k < want) return -1;
  return v > 0x10ffff ? -1 : v;
}
function reAtom(rp, depth) {
  const c = reCp(rp.p, rp.len, rp.pos), n = reW;
  const at = (i) => (i < rp.len ? rp.p[i] : -1);
  if (c === 0x28) { // (
    rp.pos++;
    const g = reNode(RE_GROUP);
    if (at(rp.pos) === 0x3f) {
      if (at(rp.pos + 1) === 0x3a) rp.pos += 2;
      else if (at(rp.pos + 1) === 0x3c || at(rp.pos + 1) === 0x50) {
        // A named group: `(?<name>...)` / `(?P<name>...)`
        rp.pos += at(rp.pos + 1) === 0x50 ? 2 : 1;
        if (at(rp.pos) !== 0x3c || at(rp.pos + 1) === 0x3d || at(rp.pos + 1) === 0x21) { rp.bad = true; return g; }
        while (rp.pos < rp.len && rp.p[rp.pos] !== 0x3e) rp.pos++;
        if (rp.pos >= rp.len) { rp.bad = true; return g; }
        rp.pos++;
        g.group = ++rp.ngroups;
      } else { rp.bad = true; return g; } // look-around, inline flags in the middle
    } else g.group = ++rp.ngroups;
    g.a = reAlt(rp, depth + 1);
    if (at(rp.pos) !== 0x29) { rp.bad = true; return g; }
    rp.pos++;
    return g;
  }
  if (c === 0x5b) { // [
    const cl = reNode(RE_CLASS);
    rp.pos++;
    if (at(rp.pos) === 0x5e) { cl.neg = true; rp.pos++; }
    let first = true;
    for (;;) {
      if (rp.pos >= rp.len) { rp.bad = true; return cl; }
      let lo = reCp(rp.p, rp.len, rp.pos);
      if (lo === 0x5d && !first) { rp.pos++; break; }
      first = false;
      rp.pos += reW;
      if (lo === 0x5c) {
        if (rp.pos >= rp.len) { rp.bad = true; return cl; }
        const e = reCp(rp.p, rp.len, rp.pos);
        rp.pos += reW;
        if (e === 0x64 || e === 0x77 || e === 0x73) { reShorthand(cl, e); continue; }
        if (e === 0x44 || e === 0x57 || e === 0x53) { rp.bad = true; return cl; }
        lo = reEscape(rp, e);
        if (lo < 0) { rp.bad = true; return cl; }
      }
      let hi = lo;
      if (rp.pos + 1 < rp.len && rp.p[rp.pos] === 0x2d && rp.p[rp.pos + 1] !== 0x5d) {
        rp.pos++;
        hi = reCp(rp.p, rp.len, rp.pos);
        rp.pos += reW;
        if (hi === 0x5c) {
          if (rp.pos >= rp.len) { rp.bad = true; return cl; }
          const e2 = reCp(rp.p, rp.len, rp.pos);
          rp.pos += reW;
          hi = reEscape(rp, e2);
          if (hi < 0) { rp.bad = true; return cl; }
        }
        if (hi < lo) { rp.bad = true; return cl; }
      }
      cl.ranges.push(lo, hi);
    }
    return cl;
  }
  rp.pos += n;
  if (c === 0x2e) return reNode(RE_ANY);
  if (c === 0x5e) return reNode(RE_BOL);
  if (c === 0x24) return reNode(RE_EOL);
  if (c === 0x5c) {
    if (rp.pos >= rp.len) { rp.bad = true; return reNode(RE_CHAR); }
    const e = reCp(rp.p, rp.len, rp.pos);
    rp.pos += reW;
    if (e === 0x62) return reNode(RE_WORDB);
    if (e === 0x42) return reNode(RE_NWORDB);
    const cl = reNode(RE_CLASS);
    if (reShorthand(cl, e)) { cl.neg = e === 0x44 || e === 0x57 || e === 0x53; return cl; }
    const ch = reNode(RE_CHAR);
    ch.cp = reEscape(rp, e);
    if (ch.cp < 0) rp.bad = true;
    return ch;
  }
  if (c === 0x2a || c === 0x2b || c === 0x3f || c === 0x7b || c === 0x7d || c === 0x5d) rp.bad = true;
  const ch = reNode(RE_CHAR);
  ch.cp = c;
  return ch;
}
function reRep(rp, depth) {
  let a = reAtom(rp, depth), stacked = 0;
  while (!rp.bad && rp.pos < rp.len) {
    const c = rp.p[rp.pos];
    let min, max;
    if (c === 0x2a) { min = 0; max = -1; rp.pos++; }
    else if (c === 0x2b) { min = 1; max = -1; rp.pos++; }
    else if (c === 0x3f) { min = 0; max = 1; rp.pos++; }
    else if (c === 0x7b) {
      let q = rp.pos + 1, have = false;
      min = 0;
      while (q < rp.len && reDigit(rp.p[q])) { min = min * 10 + (rp.p[q] - 0x30); q++; have = true; if (min > 1000) { rp.bad = true; return a; } }
      if (!have) { rp.bad = true; return a; }
      max = min;
      if (q < rp.len && rp.p[q] === 0x2c) {
        q++; max = -1;
        if (q < rp.len && reDigit(rp.p[q])) {
          max = 0;
          while (q < rp.len && reDigit(rp.p[q])) { max = max * 10 + (rp.p[q] - 0x30); q++; if (max > 1000) { rp.bad = true; return a; } }
          if (max < min) { rp.bad = true; return a; }
        }
      }
      if (q >= rp.len || rp.p[q] !== 0x7d) { rp.bad = true; return a; }
      rp.pos = q + 1;
    } else break;
    // Each operator of `a****` is one more level of the recursion below
    if (++stacked > 100) { rp.bad = true; return a; }
    const r = reNode(RE_REP);
    r.a = a; r.min = min; r.max = max;
    if (rp.pos < rp.len && rp.p[rp.pos] === 0x3f) { r.lazy = true; rp.pos++; }
    a = r;
  }
  return a;
}
function reCat(rp, depth) {
  const cat = reNode(RE_CAT);
  while (!rp.bad && rp.pos < rp.len && rp.p[rp.pos] !== 0x7c && rp.p[rp.pos] !== 0x29) cat.kids.push(reRep(rp, depth));
  return cat;
}
function reAlt(rp, depth) {
  if (depth > 200) { rp.bad = true; return reNode(RE_CAT); }
  const first = reCat(rp, depth);
  if (rp.bad || rp.pos >= rp.len || rp.p[rp.pos] !== 0x7c) return first;
  const alt = reNode(RE_ALT);
  alt.kids.push(first);
  while (!rp.bad && rp.pos < rp.len && rp.p[rp.pos] === 0x7c) { rp.pos++; alt.kids.push(reCat(rp, depth)); }
  return alt;
}
// Ignoring case: the case classes of Unicode's simple case folding, as the interpreter's engine has them.
const RE_FOLDS = "65:32 1:32*9 1:32,8415 1:32*7 1:32,300 1:32*7 91:743,775 11:32 1:32*4 1:32,8294 1:32*17 2:32 1:32*6 1:7615 32:121 1:1 2:1*23 4:1 2:1*2 3:1 2:1*7 3:1 2:1*22 3:1 2:1*2 3:195 1:210 1:1 2:1 2:206 1:1 2:205 1:205 1:1 3:79 1:202 1:203 1:1 2:205 1:207 1:97 1:211 1:209 1:1 2:163 1:42561 1:211 1:213 1:130 1:214 1:1 2:1*2 2:218 1:1 2:218 3:1 2:218 1:1 2:217 1:217 1:1 2:1 2:219 1:1 4:1 3:56 5:1,2 3:1,2*2 3:1 2:1*7 3:1 2:1*8 3:1,2 3:1 4:1 2:1*19 4:1 2:1*8 8:10795 1:1 3:10792 1:10815*2 1:1 3:69 1:71 1:1 2:1*4 2:10783 1:10780 1:10782 10:42319 5:42315 3:42343 1:42280 1:42308 4:42308 1:10743 1:42305 5:10749 12:10727 5:42307 5:42282 22:42261 1:42258 167:84,116,7289 43:1 2:1 4:1 5:130 1:130*2 2:116 7:38 2:37 1:37*2 2:64 2:63 1:63 1:7235 1:32 1:32,62 1:32*2 1:32,96 1:32*2 1:32,57,92 2:32,86 1:32 2:32 1:32*2 1:32,54 1:32,80 2:31,32 1:32*2 1:32,47 1:32*2 1:32,7549 1:32*2 5:7219 31:8 9:1 2:1*11 4:7 5:1 3:1 6:80 1:80*15 1:32*2 1:32,6254 1:32 1:32,6253 1:32*9 1:32,6244 1:32*2 1:32,6242 1:32,6242,6243 1:32*7 1:32,6236 1:32*5 49:1 2:1,6181 2:1*15 10:1 2:1*26 2:15 1:1 2:1*6 3:1 2:1*47 3:48 1:48*37 2890:7264 1:7264*37 2:7264 6:7264 3:3008 1:3008*42 3:3008 1:3008*2 673:38864 1:38864*79 1:8*6 2195:35266,35267 1:1 240:35332 4:3814 17:35384 114:1 2:1*47 2:1,59 2:1*26 12:1 2:1*47 2:8 1:8*7 9:8 1:8*5 11:8 1:8*7 9:8 1:8*7 9:8 1:8*5 12:8 2:8*3 9:8 1:8*7 9:74 1:74 1:86*4 1:100*2 1:128*2 1:112*2 1:126*2 3:8 1:8*7 9:8 1:8*7 9:8 1:8*7 9:8 1:8 2:9 16:9 13:8 1:8 15:8 1:8 4:7 14:9 319:28 46:16 1:16*15 20:1 819:26 1:26*25 1841:48 1:48*47 49:1 7:1 2:1*2 7:1 3:1 11:1 2:1*49 9:1 2:1 5:1 31054:1 2:1*4 4:1 2:1*16 20:1 2:1*13 136:1 2:1*6 4:1 2:1*30 11:1 2:1 3:1 2:1*4 5:1*2 2:1 2:48 2:1*10 11:928 1:1 2:1*7 5:1 2:1 3:1 4:1 6:1 2:1*2 27:1 21264:1 1052:32 1:32*25 1222:40 1:40*39 137:40 1:40*35 157:39 1:39*10 2:39 1:39*14 2:39 1:39*6 2:39 1:39 1771:64 1:64*50 158:32 1:32*21 2875:32 1:32*31 21889:32 1:32*31 31393:34 1:34*33";
let reFolds = null; // { keys, orbit, at, cps } (see aevium_regex.h `AvReFolds`)
function reFoldInit() {
  if (reFolds) return;
  const pairs = [], at = [], cps = [];
  let first = 0;
  for (const tok of RE_FOLDS.split(" ")) {
    const [body, rep] = tok.split("*");
    const times = rep === undefined ? 1 : +rep;
    const [d, offs] = body.split(":");
    const os = offs.split(",").map(Number);
    for (let r = 0; r < times; r++) {
      first += +d;
      const o = at.length;
      at.push(cps.length);
      cps.push(first);
      pairs.push(first * 4096 + o);
      for (const off of os) { cps.push(first + off); pairs.push((first + off) * 4096 + o); }
    }
  }
  at.push(cps.length);
  pairs.sort((x, y) => x - y);
  reFolds = { keys: pairs.map((x) => Math.floor(x / 4096)), orbit: pairs.map((x) => x % 4096), at, cps };
}
function reFoldFrom(c) {
  const keys = reFolds.keys;
  let lo = 0, hi = keys.length;
  while (lo < hi) { const mid = (lo + hi) >> 1; if (keys[mid] < c) lo = mid + 1; else hi = mid; }
  return lo;
}
// One character for all the cases of `c` (the lowest of them).
function reCanon(c) {
  if (c < 128) return c >= 0x61 && c <= 0x7a ? c - 32 : c;
  const k = reFoldFrom(c);
  return k < reFolds.keys.length && reFolds.keys[k] === c ? reFolds.cps[reFolds.at[reFolds.orbit[k]]] : c;
}
// The program: 4 numbers per instruction (see aevium_regex.h for the operands).
const REO_CHAR = 1, REO_CHARI = 2, REO_ANY = 3, REO_CLASS = 4, REO_BOL = 5, REO_EOL = 6, REO_WORDB = 7, REO_NWORDB = 8,
  REO_SAVE = 9, REO_SPLIT = 10, REO_JMP = 12, REO_STAR = 13, REO_MATCH = 14;
class ReProg {
  constructor() { this.code = []; this.cls = []; this.reps = []; this.ngroups = 0; this.nmemo = 0; this.steps = 0; this.icase = false; this.dotall = false; this.multiline = false; this.big = false; }
  here() { return this.code.length / 4; }
  emit(op, x, y, z) { const at = this.here(); this.code.push(op, x, y, z); if (at > 1000000) this.big = true; return at; }
  patch(at, slot, v) { this.code[at * 4 + slot] = v; }
  fork(at, a, b, lazy) { this.patch(at, 1, lazy ? b : a); this.patch(at, 2, lazy ? a : b); }
  memo(n) { const at = this.nmemo; this.nmemo += n; return at; }
}
function reCanBeEmpty(n) {
  switch (n.type) {
    case RE_CHAR: case RE_ANY: case RE_CLASS: return false;
    case RE_GROUP: return reCanBeEmpty(n.a);
    case RE_CAT: return n.kids.every(reCanBeEmpty);
    case RE_ALT: return n.kids.some(reCanBeEmpty);
    case RE_REP: return n.min === 0 || reCanBeEmpty(n.a);
    default: return true;
  }
}
function reClassGen(re, n) {
  const items = [];
  for (let i = 0; i < n.ranges.length; i += 2) {
    const lo = n.ranges[i], hi = n.ranges[i + 1];
    items.push(lo * 2097152 + hi);
    if (re.icase) {
      reFoldInit();
      for (let k = reFoldFrom(lo); k < reFolds.keys.length && reFolds.keys[k] <= hi; k++) {
        const o = reFolds.orbit[k];
        for (let j = reFolds.at[o]; j < reFolds.at[o + 1]; j++) { const c = reFolds.cps[j]; items.push(c * 2097152 + c); }
      }
    }
  }
  items.sort((x, y) => x - y);
  const off = re.cls.length;
  re.cls.push(n.neg ? 1 : 0, 0);
  let count = 0;
  for (const it of items) {
    const lo = Math.floor(it / 2097152), hi = it % 2097152, last = re.cls.length - 1;
    if (count > 0 && lo <= re.cls[last] + 1) { if (hi > re.cls[last]) re.cls[last] = hi; }
    else { re.cls.push(lo, hi); count++; }
  }
  re.cls[off + 1] = count;
  re.emit(REO_CLASS, off, 0, 0);
}
function reGen(re, n) {
  // The steps: parts that emit nothing take time too
  if (++re.steps > 10000000) re.big = true;
  if (re.big) return;
  switch (n.type) {
    case RE_CHAR:
      if (re.icase) { reFoldInit(); re.emit(REO_CHARI, reCanon(n.cp), 0, 0); } else re.emit(REO_CHAR, n.cp, 0, 0);
      break;
    case RE_ANY: re.emit(REO_ANY, 0, 0, 0); break;
    case RE_CLASS: reClassGen(re, n); break;
    case RE_BOL: re.emit(REO_BOL, 0, 0, 0); break;
    case RE_EOL: re.emit(REO_EOL, 0, 0, 0); break;
    case RE_WORDB: re.emit(REO_WORDB, 0, 0, 0); break;
    case RE_NWORDB: re.emit(REO_NWORDB, 0, 0, 0); break;
    case RE_GROUP:
      if (n.group < 0) { reGen(re, n.a); break; }
      // Groups only inside `{0}` are never made: the highest group made is how many `groups` reports
      if (n.group > re.ngroups) re.ngroups = n.group;
      re.emit(REO_SAVE, n.group * 2, 0, 0);
      reGen(re, n.a);
      re.emit(REO_SAVE, n.group * 2 + 1, 0, 0);
      break;
    case RE_CAT: for (const k of n.kids) reGen(re, k); break;
    case RE_ALT: {
      const jumps = [], last = n.kids.length - 1;
      for (let i = 0; i < last; i++) {
        const split = re.emit(REO_SPLIT, 0, 0, re.memo(1));
        reGen(re, n.kids[i]);
        jumps.push(re.emit(REO_JMP, 0, 0, 0));
        re.fork(split, split + 1, re.here(), false);
      }
      reGen(re, n.kids[last]);
      for (const j of jumps) re.patch(j, 1, re.here());
      break;
    }
    default: reRepGen(re, n);
  }
}
function reRepGen(re, n) {
  const body = n.a, { min, max, lazy } = n;
  if (body.type === RE_CHAR || body.type === RE_ANY || body.type === RE_CLASS) {
    // One character at a time: one instruction
    const id = re.reps.length / 3;
    re.reps.push(min, max, lazy ? 1 : 0);
    re.emit(REO_STAR, id, 0, re.memo(max >= 0 ? max - min : 1));
    reGen(re, body);
    return;
  }
  if (max < 0) {
    if (min === 0 && !reCanBeEmpty(body)) {
      // X*: a choice that comes back to itself
      const s = re.emit(REO_SPLIT, 0, 0, re.memo(1));
      reGen(re, body);
      re.emit(REO_JMP, s, 0, 0);
      re.fork(s, s + 1, re.here(), lazy);
    } else if (min === 0) {
      // X* where x can match nothing: (x+)?
      const q = re.emit(REO_SPLIT, 0, 0, re.memo(1)), b = re.here();
      reGen(re, body);
      const s = re.emit(REO_SPLIT, 0, 0, re.memo(1));
      re.fork(q, b, re.here(), lazy);
      re.fork(s, b, re.here(), lazy);
    } else {
      // x{n,}: n - 1 times x, then x+
      for (let i = 1; i < min && !re.big; i++) { const h = re.here(); reGen(re, body); if (re.here() === h) break; }
      const b = re.here();
      reGen(re, body);
      const s = re.emit(REO_SPLIT, 0, 0, re.memo(1));
      re.fork(s, b, re.here(), lazy);
    }
    return;
  }
  // x{n,m}: n times x, then m - n nested optional ones
  let i = 0;
  // A part that emits nothing, such as `(?:)`, once: `(?:){1000}{1000}{1000}` took seconds
  for (; i < min && !re.big; i++) { const h = re.here(); reGen(re, body); if (re.here() === h) i = min - 1; }
  const splits = [];
  for (; i < max && !re.big; i++) { splits.push(re.emit(REO_SPLIT, 0, 0, re.memo(1))); reGen(re, body); }
  const end = re.here();
  for (const s of splits) re.fork(s, s + 1, end, lazy);
}
const regexCache = new Map();
function reCompile(pat) {
  let re = regexCache.get(pat);
  if (re) return re;
  const p = reEnc.encode(pat);
  re = new ReProg();
  const rp = { p, len: p.length, pos: 0, ngroups: 0, bad: false };
  // Leading flags: (?i), (?s), (?m), or combinations like (?im)
  if (p.length >= 4 && p[0] === 0x28 && p[1] === 0x3f) {
    let q = 2;
    while (q < p.length && (p[q] === 0x69 || p[q] === 0x73 || p[q] === 0x6d)) q++;
    if (q > 2 && q < p.length && p[q] === 0x29) {
      for (let k = 2; k < q; k++) { if (p[k] === 0x69) re.icase = true; else if (p[k] === 0x73) re.dotall = true; else re.multiline = true; }
      rp.pos = q + 1;
    }
  }
  const root = reAlt(rp, 0);
  if (!rp.bad && rp.pos === rp.len) { reGen(re, root); re.emit(REO_MATCH, 0, 0, 0); }
  // The interpreter's engine refuses a pattern whose program is too big
  if (rp.bad || rp.pos !== rp.len || re.big) panic(`invalid regular expression \`${pat}\``);
  if (regexCache.size >= 64) regexCache.delete(regexCache.keys().next().value);
  regexCache.set(pat, re);
  return re;
}
// The machine for one text (UTF-8 bytes): caps = 2 per group (0: the whole match), -1 = not set.
class ReMachine {
  constructor(re, s) {
    this.re = re; this.p = reEnc.encode(s); this.len = this.p.length; this.end = 0;
    this.caps = new Array((re.ngroups + 1) * 2).fill(-1);
    this.bt = []; this.sp = 0;
    this.wpp = ((re.nmemo + 31) >> 5) + 1;
    this.shift = 6;
    while (this.shift > 0 && (1 << this.shift) * this.wpp > 8192) this.shift--;
    this.pages = []; this.pageOf = re.nmemo > 0 ? new Array((this.len >> this.shift) + 1).fill(-1) : null; this.free = []; this.low = 0; this.gen = 0;
  }
  push(t, a, b, c) { const bt = this.bt, sp = this.sp; bt[sp] = t; bt[sp + 1] = a; bt[sp + 2] = b; bt[sp + 3] = c; this.sp = sp + 4; }
  // Whether place `id` of the program was already reached at `pos` in this search (and notes it).
  seen(id, pos) {
    const pi = pos >> this.shift;
    let slot = this.pageOf[pi];
    if (slot < 0) {
      if (this.free.length > 0) slot = this.free.pop();
      else { slot = this.pages.length; this.pages.push(new Uint32Array(this.wpp << this.shift)); }
      this.pageOf[pi] = slot;
    }
    const page = this.pages[slot], base = (pos & ((1 << this.shift) - 1)) * this.wpp;
    if (page[base] !== this.gen) { page[base] = this.gen; page.fill(0, base + 1, base + this.wpp); }
    const at = base + 1 + (id >> 5), bit = (1 << (id & 31)) >>> 0;
    if ((page[at] & bit) !== 0) return true;
    page[at] |= bit;
    return false;
  }
  // How many bytes the one-character instruction `op x` matches at `pos` (0: no match).
  one(op, x, pos) {
    if (pos >= this.len) return 0;
    let c = this.p[pos], w = 1;
    if (c >= 0x80) { c = reCp(this.p, this.len, pos); w = reW; }
    if (op === REO_CHAR) return c === x ? w : 0;
    if (op === REO_CHARI) return reCanon(c) === x ? w : 0;
    if (op === REO_ANY) return c === 10 && !this.re.dotall ? 0 : w;
    const cls = this.re.cls, n = cls[x + 1];
    let hit = false;
    for (let i = 0; i < n; i++) {
      const at = x + 2 + i * 2;
      if (c < cls[at]) break;
      if (c <= cls[at + 1]) { hit = true; break; }
    }
    return (cls[x] === 1 ? !hit : hit) ? w : 0;
  }
  word(pos) {
    if (pos < 0 || pos >= this.len) return false;
    const c = this.p[pos];
    return (c >= 0x30 && c <= 0x39) || (c >= 0x41 && c <= 0x5a) || (c >= 0x61 && c <= 0x7a) || c === 0x5f;
  }
  // Whether a one-character repetition at `pc` that took `count` characters may go on at `q`.
  starAt(pc, count, q) {
    const code = this.re.code, r = code[pc * 4 + 1] * 3, min = this.re.reps[r], max = this.re.reps[r + 1];
    if (max < 0) return !this.seen(code[pc * 4 + 3], q);
    if (count >= max) return true;
    return !this.seen(code[pc * 4 + 3] + count - min, q);
  }
  // Runs the program at `start`; on success `end` is where the match ends.
  run(start) {
    const code = this.re.code, reps = this.re.reps, caps = this.caps, p = this.p;
    let pc = 0, pos = start;
    this.sp = 0;
    for (;;) {
      const at = pc * 4, op = code[at];
      let ok = true;
      if (op <= REO_CLASS) {
        const w = this.one(op, code[at + 1], pos);
        if (w === 0) ok = false; else { pos += w; pc++; }
      } else if (op === REO_SAVE) {
        const s = code[at + 1];
        this.push(1, s, caps[s], 0);
        caps[s] = pos;
        pc++;
      } else if (op === REO_SPLIT) {
        if (this.seen(code[at + 3], pos)) ok = false;
        else { this.push(0, code[at + 2], pos, 0); pc = code[at + 1]; }
      } else if (op === REO_JMP) {
        pc = code[at + 1];
      } else if (op === REO_STAR) {
        const id = code[at + 1], min = reps[id * 3], max = reps[id * 3 + 1], mop = code[at + 4], mx = code[at + 5];
        let count = 0, q = pos, w = 1;
        while (count < min && w > 0) { w = this.one(mop, mx, q); if (w > 0) { q += w; count++; } }
        if (count < min || !this.starAt(pc, count, q)) ok = false;
        else if (reps[id * 3 + 2] === 0) {
          // greedy: as many as it can, then give back one at a time (tag 4)
          const low = q;
          while (max < 0 || count < max) {
            w = this.one(mop, mx, q);
            if (w === 0 || !this.starAt(pc, count + 1, q + w)) break;
            q += w; count++;
          }
          if (q > low) this.push(4, pc, low, q);
          pos = q; pc += 2;
        } else {
          // lazy: as few as it can, then take one more at a time (tag 5)
          if (max < 0 || count < max) this.push(5, pc, q, count);
          pos = q; pc += 2;
        }
      } else if (op === REO_BOL) {
        if (pos === 0 || (this.re.multiline && p[pos - 1] === 10)) pc++; else ok = false;
      } else if (op === REO_EOL) {
        if (pos === this.len || (this.re.multiline && p[pos] === 10)) pc++; else ok = false;
      } else if (op === REO_WORDB) {
        if (this.word(pos - 1) !== this.word(pos)) pc++; else ok = false;
      } else if (op === REO_NWORDB) {
        if (this.word(pos - 1) === this.word(pos)) pc++; else ok = false;
      } else { // REO_MATCH
        this.end = pos;
        return true;
      }
      while (!ok) {
        // Back to the last choice, undoing what was recorded after it
        if (this.sp === 0) return false;
        this.sp -= 4;
        const bt = this.bt, sp = this.sp, t = bt[sp], a = bt[sp + 1], b = bt[sp + 2], c = bt[sp + 3];
        if (t === 0) { pc = a; pos = b; ok = true; }
        else if (t === 1) caps[a] = b;
        else if (t === 4) {
          // a greedy one-character repetition at `a` that took the text from `b` to `c` gives back a character
          let q = c - 1;
          while (q > b && (p[q] & 0xc0) === 0x80) q--;
          if (q > b) { bt[sp + 3] = q; this.sp += 4; }
          pc = a + 2; pos = q; ok = true;
        } else if (t === 5) {
          // A lazy one-character repetition at `a` that took `c` characters up to `b` takes one more
          const w = this.one(code[a * 4 + 4], code[a * 4 + 5], b);
          if (w > 0 && this.starAt(a, c + 1, b + w)) {
            const max = reps[code[a * 4 + 1] * 3 + 1];
            if (max < 0 || c + 1 < max) { bt[sp + 2] = b + w; bt[sp + 3] = c + 1; this.sp += 4; }
            pc = a + 2; pos = b + w; ok = true;
          }
        }
      }
    }
  }
  // The leftmost match starting at or after `from`: `caps` holds it and its groups.
  search(from) {
    this.caps.fill(-1);
    this.gen = (this.gen + 1) >>> 0;
    // Pages of text positions this search does not reach can be used again
    if (this.pageOf) {
      while (this.low < from >> this.shift) {
        if (this.pageOf[this.low] >= 0) { this.free.push(this.pageOf[this.low]); this.pageOf[this.low] = -1; }
        this.low++;
      }
    }
    const re = this.re, code = re.code, p = this.p, len = this.len;
    const anchored = code[0] === REO_BOL && !re.multiline;
    // The character every match starts with (after groups opening), checked before running the program
    let lead = 0;
    while (code[lead * 4] === REO_SAVE) lead++;
    let lop = code[lead * 4], lx = code[lead * 4 + 1];
    if (lop === REO_STAR && re.reps[lx * 3] > 0) { lop = code[lead * 4 + 4]; lx = code[lead * 4 + 5]; }
    const first = lop === REO_CHAR && lx < 0x80 ? lx : -1, leadOne = lop <= REO_CLASS;
    for (let start = from; start <= len;) {
      if (anchored && start > 0) return false;
      if (first >= 0) {
        while (start < len && p[start] !== first) start++;
        if (start >= len) return false;
      } else if (leadOne) {
        while (start < len && this.one(lop, lx, start) === 0) start += reWidth(p[start]);
        if (start >= len) return false;
      }
      if (this.run(start)) { this.caps[0] = start; this.caps[1] = this.end; return true; }
      if (start >= len) return false;
      start += reWidth(p[start]);
    }
    return false;
  }
  part(a, b) { return reDec.decode(this.p.subarray(a, b)); }
  // The groups of the match found: strings, `undefined` for one that did not match.
  groups() {
    const out = [];
    for (let g = 0; g <= this.re.ngroups; g++) out.push(this.caps[g * 2] < 0 ? undefined : this.part(this.caps[g * 2], this.caps[g * 2 + 1]));
    return out;
  }
}
// All matches, like the interpreter: an empty match right where the previous match ended is skipped.
function* reMatches(p, s) {
  const m = new ReMachine(reCompile(p), s);
  let from = 0, last = -1;
  while (from <= m.len) {
    if (!m.search(from)) return;
    const a = m.caps[0], b = m.caps[1];
    if (a === b) {
      from = b < m.len ? b + reWidth(m.p[b]) : m.len + 1;
      if (a === last) continue;
    } else from = b;
    last = b;
    yield m;
  }
}
// `$1`..`$99` are groups (empty if the group didn't match), `$$` is a dollar sign.
function reExpand(r, m) {
  let out = "";
  for (let i = 0; i < r.length; i++) {
    const c = r[i], d = r[i + 1];
    if (c === "$" && d === "$") { out += "$"; i++; continue; }
    if (c === "$" && d >= "0" && d <= "9") {
      let g = +d; i++;
      if (r[i + 1] >= "0" && r[i + 1] <= "9") { g = g * 10 + +r[i + 1]; i++; }
      out += g < m.length && m[g] !== undefined ? m[g] : "";
      continue;
    }
    out += c;
  }
  return out;
}
const isSep = (c) => c === "/" || c === "\\";
const lastSep = (p) => Math.max(p.lastIndexOf("/"), p.lastIndexOf("\\"));
const baseName = (p) => p.slice(lastSep(p) + 1);
const b64 = (x) => Number(BigInt.asIntN(64, x));
// Standard input, read in pieces so that lines, byte counts and "the rest" can be mixed.
let stdinBuf = isNode ? Buffer.alloc(0) : null, stdinEof = false;
function stdinFill() {
  if (stdinEof) return false;
  const chunk = Buffer.alloc(65536);
  let n = 0;
  for (let tries = 0; tries < 1000; tries++) {
    try { n = nodeFs.readSync(0, chunk, 0, chunk.length, null); break; } catch (e) { if (e.code !== "EAGAIN") { n = 0; break; } }
  }
  if (!n) { stdinEof = true; return false; }
  stdinBuf = Buffer.concat([stdinBuf, chunk.subarray(0, n)]);
  return true;
}

const nodeCrypto = isNode && !globalThis.crypto ? await import("node:crypto") : null;
const u64 = (x) => BigInt.asUintN(64, BigInt(x));
function gcdBig(a, b) {
  let x = BigInt(a), y = BigInt(b);
  if (x < 0n) x = -x;
  if (y < 0n) y = -y;
  while (y) [x, y] = [y, x % y];
  return x;
}
function baseCheck(what, base) {
  if (!(base >= 2 && base <= 36)) panic(`${what} needs a base from 2 to 36 (got ${base})`);
}
function fromBase(text, base) {
  baseCheck("fromBase", base);
  const bad = () => panic(`\`${text}\` is not a base-${base} number`);
  const negative = text[0] === "-";
  const digits = negative || text[0] === "+" ? text.slice(1) : text;
  if (digits === "") bad();
  const limit = negative ? 1n << 63n : (1n << 63n) - 1n;
  let v = 0n;
  for (let i = 0; i < digits.length; i++) {
    const c = digits.charCodeAt(i);
    const d = c >= 48 && c <= 57 ? c - 48 : c >= 97 && c <= 122 ? c - 87 : c >= 65 && c <= 90 ? c - 55 : 99;
    if (d >= base) bad();
    v = v * BigInt(base) + BigInt(d);
    if (v > limit) panic(`\`${text}\` is too large for an integer`);
  }
  return Number(negative ? -v : v);
}
const hexDigit = (c) => (c >= 48 && c <= 57 ? c - 48 : c >= 97 && c <= 102 ? c - 87 : c >= 65 && c <= 70 ? c - 55 : -1);
function fromHex(text) {
  if (text.length % 2 !== 0) panic("invalid hexadecimal text: it needs two characters per byte");
  const out = [];
  for (let i = 0; i < text.length; i += 2) {
    const hi = hexDigit(text.charCodeAt(i)), lo = hexDigit(text.charCodeAt(i + 1));
    if (hi < 0 || lo < 0) panic("invalid hexadecimal text: only 0-9 and a-f are allowed");
    out.push((hi << 4) | lo);
  }
  return out;
}
const BASE64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
function toBase64(data) {
  let out = "";
  for (let i = 0; i < data.length; i += 3) {
    const n = Math.min(3, data.length - i);
    const v = (data[i] << 16) | ((n > 1 ? data[i + 1] : 0) << 8) | (n > 2 ? data[i + 2] : 0);
    out += BASE64[v >> 18] + BASE64[(v >> 12) & 63] + (n > 1 ? BASE64[(v >> 6) & 63] : "=") + (n > 2 ? BASE64[v & 63] : "=");
  }
  return out;
}
function fromBase64(text) {
  let end = text.length;
  for (let k = 0; k < 2 && end > 0 && text[end - 1] === "="; k++) end--;
  const out = [];
  let acc = 0, bits = 0;
  for (let i = 0; i < end; i++) {
    const d = BASE64.indexOf(text[i]);
    if (d < 0) panic("invalid Base64 text");
    acc = ((acc << 6) | d) & 0xffffff;
    bits += 6;
    if (bits >= 8) { bits -= 8; out.push((acc >> bits) & 255); }
  }
  if (end % 4 === 1) panic("invalid Base64 text");
  return out;
}
function fromUtf16(units) {
  let out = "";
  for (let i = 0; i < units.length; i++) {
    const u = units[i], next = units[i + 1];
    if (u >= 0xd800 && u <= 0xdbff && next >= 0xdc00 && next <= 0xdfff) { out += String.fromCharCode(u, next); i++; }
    else out += u >= 0xd800 && u <= 0xdfff ? "\ufffd" : String.fromCharCode(u);
  }
  return out;
}
// Upper- or lower-case partner of a character: ASCII, accented Latin, Greek, Cyrillic.
function caseCp(c, up) {
  if (c < 0x80) return up ? (c >= 97 && c <= 122 ? c - 32 : c) : (c >= 65 && c <= 90 ? c + 32 : c);
  if (up) {
    if (c >= 0xe0 && c <= 0xfe && c !== 0xf7) return c - 32;
    if (c === 0xff) return 0x178;
    if (c >= 0x3b1 && c <= 0x3c9 && c !== 0x3c2) return c - 32;
    if (c === 0x3ac) return 0x386;
    if (c >= 0x3ad && c <= 0x3af) return c - 37;
    if (c === 0x3cc) return 0x38c;
    if (c === 0x3cd || c === 0x3ce) return c - 63;
    if (c >= 0x430 && c <= 0x44f) return c - 32;
    if (c >= 0x450 && c <= 0x45f) return c - 80;
  } else {
    if (c >= 0xc0 && c <= 0xde && c !== 0xd7) return c + 32;
    if (c === 0x178) return 0xff;
    if (c >= 0x391 && c <= 0x3a9 && c !== 0x3a2) return c + 32;
    if (c === 0x386) return 0x3ac;
    if (c >= 0x388 && c <= 0x38a) return c + 37;
    if (c === 0x38c) return 0x3cc;
    if (c === 0x38e || c === 0x38f) return c + 63;
    if (c >= 0x410 && c <= 0x42f) return c + 32;
    if (c >= 0x400 && c <= 0x40f) return c + 80;
  }
  if (c >= 0x100 && c <= 0x17f && ![0x130, 0x131, 0x138, 0x149, 0x178, 0x17f].includes(c)) {
    const oddUpper = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e);
    const isUpper = oddUpper ? (c & 1) === 1 : (c & 1) === 0;
    if (up && !isUpper) return c - 1;
    if (!up && isUpper) return c + 1;
  }
  return c;
}
const CHAR_CLASS = {
  digit: (c) => c >= 0x30 && c <= 0x39,
  upper: (c) => caseCp(c, false) !== c || c === 0x130,
  lower: (c) => caseCp(c, true) !== c || [0xdf, 0x131, 0x138, 0x149, 0x17f, 0x390, 0x3b0, 0x3c2].includes(c),
  letter: (c) => CHAR_CLASS.upper(c) || CHAR_CLASS.lower(c),
  alphanumeric: (c) => CHAR_CLASS.digit(c) || CHAR_CLASS.letter(c),
  space: (c) => c === 0x20 || (c >= 0x09 && c <= 0x0d),
};
const everyChar = (which) => (s) => {
  if (s === "") return false;
  for (const ch of s) if (!CHAR_CLASS[which](ch.codePointAt(0))) return false;
  return true;
};
// The random source of JS and wasm: crypto.getRandomValues, at most 64 KiB a call. lib/crypto/random.av checks what
// it gives; without it the program stops.
function secureBytes(n) {
  const out = new Uint8Array(Math.max(0, n));
  const source = globalThis.crypto ?? (nodeCrypto && nodeCrypto.webcrypto);
  if (!source || typeof source.getRandomValues !== "function") panic("random: crypto.getRandomValues is missing (JavaScript), so there are no random bytes; the program stops");
  for (let i = 0; i < out.length; i += 65536) source.getRandomValues(out.subarray(i, i + 65536));
  return out;
}
// `Math.random()`: 53 random bits / 2^53, as lib/crypto/randomDraw.av `random`.
function secureFloat() {
  const b = secureBytes(7);
  let v = b[0] % 32;
  for (let i = 1; i < 7; i++) v = v * 256 + b[i];
  return v / 9007199254740992;
}
const hasDrive = (p) => p.length >= 2 && p[1] === ":" && /[A-Za-z]/.test(p[0]);
const pathIsAbsolute = (p) => isSep(p[0]) || hasDrive(p);
// `fs.walk`: the path as given, then `/`, as runtime/x86/fs.av `os_join`.
const walkJoin = (a, b) => (a === "" || isSep(b[0]) || b[1] === ":" ? b : a.replace(/[\\/]+$/, "") + "/" + b);
// Results of `internal.path` always use `/` (P2).
const slashes = (p) => p.replaceAll("\\", "/");
const pathJoin = (a, b) => (b === "" ? slashes(a) : a === "" || pathIsAbsolute(b) ? slashes(b) : slashes(a.replace(/[\\/]+$/, "") + "/" + b));
function pathDirname(p) {
  const q = slashes(p), d = hasDrive(q) ? 2 : 0, i = q.lastIndexOf("/");
  if (i < 0) return ".";
  let j = i;
  while (j > d && q[j - 1] === "/") j--;
  if (j > d) return q.slice(0, j);
  return q.slice(0, d) + (d === 0 && i === 1 && i + 1 < q.length ? "//" : "/");
}
function pathNormalize(p) {
  const drive = hasDrive(p) ? p.slice(0, 2) : "";
  const rest = p.slice(drive.length);
  const lead = /^[\\/]*/.exec(rest)[0].length;
  // Two separators at the very start are a network path: `//server/share`
  const root = lead === 0 ? "" : lead === 2 && drive === "" ? "//" : "/";
  const parts = [];
  for (const part of rest.split(/[\\/]/)) {
    if (part === "" || part === ".") continue;
    if (part !== "..") parts.push(part);
    else if (parts.length && parts[parts.length - 1] !== "..") parts.pop();
    else if (root === "") parts.push("..");
  }
  return drive + root + parts.join("/") || ".";
}
const cwdText = () => (isNode ? process.cwd() : "/");
const pathAbsolute = (p) => (pathIsAbsolute(p) ? pathNormalize(p) : pathNormalize(cwdText() + "/" + p));
function pathRootParts(n) {
  let root = hasDrive(n) ? 2 : 0;
  while (n[root] === "/") root++;
  const rest = n.slice(root);
  return [n.slice(0, root), rest === "" || rest === "." ? [] : rest.split("/")];
}
function pathRelative(from, to) {
  let a = pathNormalize(from), b = pathNormalize(to);
  if (pathIsAbsolute(a) !== pathIsAbsolute(b) || a === ".." || a.startsWith("../")) { a = pathAbsolute(from); b = pathAbsolute(to); }
  const [ra, pa] = pathRootParts(a), [rb, pb] = pathRootParts(b);
  if (ra !== rb) return b;
  let same = 0;
  while (same < pa.length && same < pb.length && pa[same] === pb[same]) same++;
  return [...pa.slice(same).map(() => ".."), ...pb.slice(same)].join("/") || ".";
}
function tempDir() {
  needNode("std.fs");
  const win = process.platform === "win32";
  let dir = (win ? ["TMP", "TEMP", "USERPROFILE"] : ["TMPDIR"]).map((n) => process.env[n]).find((v) => v) ?? (win ? "C:\\Windows\\Temp" : "/tmp");
  while (dir.length > 1 && isSep(dir[dir.length - 1]) && !(dir.length === 3 && hasDrive(dir))) dir = dir.slice(0, -1);
  return dir;
}
function makeTempDir(name = "av") {
  if (/[\/\\:\0]/.test(name)) panic(`cannot make a temporary folder named \`${name}\`: the name must not contain \`/\`, \`\\\` or \`:\``);
  const p = `${tempDir()}/${name}-${Array.from(secureBytes(16), (b) => b.toString(16).padStart(2, "0")).join("")}`;
  fsTry("cannot create folder", p, () => nodeFs.mkdirSync(p, { mode: 0o700 }));
  return p;
}
const lowerAscii = (s) => s.replace(/[A-Z]/g, (c) => c.toLowerCase());
function removeRefused(path) {
  const t = lowerAscii(pathAbsolute(path)), full = (p) => lowerAscii(pathAbsolute(p));
  const holds = (h) => h === t || h.startsWith(t + "/");
  const home = process.env[process.platform === "win32" ? "USERPROFILE" : "HOME"];
  return path === "" || t.endsWith("/") || (t.length === 2 && hasDrive(t)) || holds(lowerAscii(pathNormalize(cwdText())))
    || (home ? holds(full(home)) : false) || t === full(tempDir());
}
function removeAll(p, force = false) {
  needNode("std.fs");
  if (p === "") panic("refusing to remove ``: the path is empty");
  if (!force && removeRefused(p)) panic(`refusing to remove \`${p}\`: it is a root folder, the home folder, the folder for temporary files, the folder the program is running in, or a folder above one of these (\`fs.removeAll(path, true)\` removes it anyway)`);
  fsTry("cannot remove", p, () => {
    // A link to a folder is removed itself; what it points to is left alone
    if (nodeFs.lstatSync(p).isDirectory()) nodeFs.rmSync(p, { recursive: true });
    else { try { nodeFs.unlinkSync(p); } catch (e) { try { nodeFs.rmdirSync(p); } catch { throw e; } } }
  });
}
function walk(root) {
  needNode("std.fs");
  noNul(root);
  if (!isDir(root)) panic(`cannot read folder \`${root}\`: ${nodeFs.existsSync(root) ? "it is not a folder" : "no such file or folder"}`);
  const out = [];
  const visit = (dir) => {
    for (const e of fsTry("cannot read folder", dir, () => nodeFs.readdirSync(dir, { withFileTypes: true }))) {
      const path = walkJoin(dir, e.name);
      if (e.isDirectory()) visit(path); else out.push(path);
    }
  };
  visit(root);
  // Sorted by UTF-8 bytes, like the other targets
  return out.map((s) => [Buffer.from(s, "utf8"), s]).sort((x, y) => Buffer.compare(x[0], y[0])).map((x) => x[1]);
}
let execLast = ["", ""];
function exec(cmd, args, input, folder, env) {
  needNode("running programs");
  flush();
  noNul(cmd, ...args, folder);
  const childEnvironment = childEnv(cmd, env);
  if (folder && !isDir(folder)) panic(`cannot run \`${cmd}\`: the folder \`${folder}\` does not exist`);
  const start = startOf(cmd, args);
  if (!start) panic(`cannot run \`${cmd}\`: program not found`);
  const r = nodeCp.spawnSync(start[0], start[1], {
    ...start[2], input: input ?? "", cwd: folder || undefined, env: childEnvironment, encoding: "utf8", maxBuffer: 1 << 30, windowsHide: true,
  });
  if (r.error) panic(r.error.code === "ENOENT" ? `cannot run \`${cmd}\`: program not found` : `cannot run \`${cmd}\`: ${r.error.message}`);
  execLast = [r.stdout ?? "", r.stderr ?? ""];
  return typeof r.status === "number" ? r.status : -1;
}
function writeBytes(a) {
  const b = Uint8Array.from(a, Number);
  if (!isNode) { write(new TextDecoder("utf-8", { ignoreBOM: true }).decode(b)); return; }
  flush();
  let at = 0;
  while (at < b.length) {
    try { at += nodeFs.writeSync(1, b, at); } catch (e) { if (e.code !== "EAGAIN") throw e; }
  }
}
function writeErr(s) {
  flush();
  if (isNode) { try { nodeFs.writeSync(2, s); } catch { process.stderr.write(s); } }
  else console.error(s.replace(/\n$/, ""));
}
// The error message of a function that is expected to fail.
function messageOfFailure(name, f) {
  if (typeof f !== "function") panic(`${name} needs a function to call, written as \`() => { ... }\``);
  let failed = false, message = "";
  try { f(); } catch (e) { failed = true; message = String(msg(caught(e))); }
  if (!failed) panic(`${name} failed: the function finished without an error`);
  return message;
}
const daysInMonth = (y, m) => (m === 2 ? ((y % 4 === 0 && y % 100 !== 0) || y % 400 === 0 ? 29 : 28) : [4, 6, 9, 11].includes(m) ? 30 : 31);

// Raw memory and external functions exist only in native programs.
export function nativeOnly() { panic("this needs the native target (raw memory and external functions do not exist here): use `-t native`"); }

export const std = {
  mem: new Proxy({}, { get: () => nativeOnly }),
  bits: {
    band: (a, b) => b64(BigInt(a) & BigInt(b)), bor: (a, b) => b64(BigInt(a) | BigInt(b)), bxor: (a, b) => b64(BigInt(a) ^ BigInt(b)),
    ushr: (a, n) => b64(BigInt.asUintN(64, BigInt(a)) >> BigInt(n & 63)),
    floatBytes: (x) => Array.from(new Uint8Array(new Float64Array([x]).buffer)),
    floatFromBytes: (b) => {
      if (b.length !== 8) panic(`floatFromBytes needs 8 bytes, but got ${b.length}`);
      return new Float64Array(Uint8Array.from(b).buffer)[0];
    },
    bnot: (a) => b64(~BigInt(a)), shl: (a, n) => b64(BigInt(a) << BigInt(n & 63)), shr: (a, n) => b64(BigInt(a) >> BigInt(n & 63)),
    popcount: (a) => { let n = 0; for (let v = u64(a); v; v >>= 1n) n += Number(v & 1n); return n; },
    leadingZeros: (a) => { const v = u64(a); return v ? 64 - v.toString(2).length : 64; },
    trailingZeros: (a) => { let v = u64(a), n = 0; if (!v) return 64; while (!(v & 1n)) { v >>= 1n; n++; } return n; },
    rotateLeft: (a, n) => { const v = u64(a), k = BigInt(n & 63); return b64((v << k) | (v >> (64n - k))); },
    rotateRight: (a, n) => { const v = u64(a), k = BigInt(n & 63); return b64((v >> k) | (v << (64n - k))); },
  },
  text: {
    toBase: (n, base, digits) => {
      baseCheck("toBase", base);
      const v = BigInt(n);
      return (v < 0n ? "-" : "") + (v < 0n ? -v : v).toString(base).padStart(Math.min(digits ?? 0, 1024), "0");
    },
    fromBase: fromBase,
    toHex: (b) => b.map((x) => (x < 16 ? "0" : "") + x.toString(16)).join(""),
    fromHex: fromHex,
    toBase64: toBase64,
    fromBase64: fromBase64,
    toUtf16: (s) => Array.from({ length: s.length }, (_, i) => s.charCodeAt(i)),
    fromUtf16: fromUtf16,
    isDigit: everyChar("digit"), isLetter: everyChar("letter"), isAlphanumeric: everyChar("alphanumeric"),
    isSpace: everyChar("space"), isUpper: everyChar("upper"), isLower: everyChar("lower"),
    toBytes: (s) => Array.from(new TextEncoder().encode(s)),
    // (U+FEFF at the start is a character of the text)
    fromBytes: (b) => new TextDecoder("utf-8", { ignoreBOM: true }).decode(Uint8Array.from(b)),
    fromCode: (c) => {
      if (!Number.isInteger(c) || c < 0 || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff)) panic(`invalid character code ${c}`);
      return String.fromCodePoint(c);
    },
    // (`toFixed` of 1e21 and more gives exponent text: the exact whole digits are written instead, as every other target)
    format: (x, d) => {
      if (Number.isNaN(x)) return "nan";
      if (x === Infinity) return "inf";
      if (x === -Infinity) return "-inf";
      const n = Math.min(Math.max(d, 0), 20);
      if (Math.abs(x) >= 1e21) return BigInt(x).toString() + (n > 0 ? "." + "0".repeat(n) : "");
      return (x === 0 ? 0 : x).toFixed(n);
    },
  },
  path: {
    join: pathJoin,
    stem: (p) => { const b = baseName(p), i = b.lastIndexOf("."); return i > 0 ? b.slice(0, i) : b; },
    joinAll: (parts) => parts.reduce(pathJoin, ""),
    isAbsolute: pathIsAbsolute,
    normalize: pathNormalize,
    absolute: pathAbsolute,
    relative: pathRelative,
    dirname: pathDirname,
    basename: baseName,
    extension: (p) => { const b = baseName(p), i = b.lastIndexOf("."); return i > 0 ? b.slice(i) : ""; },
  },
  regex: {
    test: (p, s) => new ReMachine(reCompile(p), s).search(0),
    find: (p, s) => { const m = new ReMachine(reCompile(p), s); return m.search(0) ? m.part(m.caps[0], m.caps[1]) : null; },
    findAll: (p, s) => Array.from(reMatches(p, s), (m) => m.part(m.caps[0], m.caps[1])),
    groups: (p, s) => { const m = new ReMachine(reCompile(p), s); return m.search(0) ? m.groups().map((x) => x ?? "") : null; },
    replace: (p, s, r) => {
      let out = "", last = 0, m = null;
      for (m of reMatches(p, s)) { out += m.part(last, m.caps[0]) + reExpand(r, m.groups()); last = m.caps[1]; }
      return m ? out + m.part(last, m.len) : s;
    },
    split: (p, s) => {
      const out = []; let last = 0, m = null;
      for (m of reMatches(p, s)) { out.push(m.part(last, m.caps[0])); last = m.caps[1]; }
      out.push(m ? m.part(last, m.len) : s);
      return out;
    },
  },
  math: {
    PI: Math.PI, TAU: 2 * Math.PI, E: Math.E, INFINITY: Infinity, NAN: NaN,
    // `lm_...`, at the end of this file: an engine's own differ from the other targets' in the last digits
    sin: lm_sin, cos: lm_cos, tan: lm_tan, asin: lm_asin, acos: lm_acos, atan: lm_atan,
    atan2: lm_atan2, exp: lm_exp, log: lm_log, log2: lm_log2, log10: lm_log10,
    sqrt: Math.sqrt, cbrt: lm_cbrt, hypot: lm_hypot, floor: Math.floor, ceil: Math.ceil,
    round: (x) => (x < 0 ? -Math.round(-x) : Math.round(x)), trunc: Math.trunc, sign: Math.sign,
    clamp: (x, lo, hi) => Math.min(Math.max(x, lo), hi),
    isNan: (x) => Number.isNaN(x), isFinite: (x) => Number.isFinite(x),
    abs: Math.abs, pow: lm_pow, min: (a, b) => Math.min(a, b), max: (a, b) => Math.max(a, b), random: () => secureFloat(),
    sinh: lm_sinh, cosh: lm_cosh, tanh: lm_tanh, asinh: lm_asinh, acosh: lm_acosh, atanh: lm_atanh,
    gcd: (a, b) => b64(gcdBig(a, b)),
    lcm: (a, b) => { const g = gcdBig(a, b); return g ? b64((gcdBig(a, 0) / g) * gcdBig(b, 0)) : 0; },
    powMod: (base, exponent, modulus) => {
      if (exponent < 0 || modulus <= 0) panic(`powMod needs an exponent of 0 or more and a modulus above 0 (got ${exponent} and ${modulus})`);
      const m = BigInt(modulus);
      let b = ((BigInt(base) % m) + m) % m, e = BigInt(exponent), r = 1n % m;
      while (e > 0n) { if (e & 1n) r = (r * b) % m; b = (b * b) % m; e >>= 1n; }
      return Number(r);
    },
  },
  // The per-target part of `internal.random`: everything else is Aevium code, lib/crypto/randomDraw.av
  random: {
    bytes: (n) => Array.from(secureBytes(n)),
    setSource: () => panic("random.setSource is for programs without an operating system (a kernel's random source): here random bytes come from the operating system"),
  },
  time: {
    now: () => Date.now(),
    clock: () => performance.now(),
    iso: (ms) => new Date(ms).toISOString(),
    parseIso: (s) => {
      const m = /^(\d{4})-(\d\d)-(\d\d)(?:T(\d\d):(\d\d):(\d\d)(?:\.(\d{1,3}))?(?:Z|([+-])(\d\d):(\d\d))?)?$/.exec(s);
      const n = (i) => (m && m[i] ? +m[i] : 0);
      // A day the month doesn't have, like 30 February, is an error rather than "2 March"
      if (!m || n(2) < 1 || n(2) > 12 || n(3) < 1 || n(3) > daysInMonth(n(1), n(2)) || n(4) > 23 || n(5) > 59 || n(6) > 59 || n(9) > 23 || n(10) > 59) {
        panic(`invalid date \`${s}\` (expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ)`);
      }
      // `+02:00` means the clock there is two hours ahead of UTC.
      const offset = (n(9) * 3600000 + n(10) * 60000) * (m[8] === "-" ? -1 : 1);
      return new Date(0).setUTCFullYear(n(1), n(2) - 1, n(3)) + n(4) * 3600000 + n(5) * 60000 + n(6) * 1000 + (m[7] ? +m[7].padEnd(3, "0") : 0) - offset;
    },
    sleep: (ms) => {
      flush();
      ms = Math.max(0, ms);
      try { Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms); }
      catch { const end = Date.now() + ms; while (Date.now() < end) { /* busy wait (browser main thread) */ } }
    },
  },
  fs: {
    readFile: (p) => fsTry("cannot read", p, () => {
      if (isDir(p)) panic(`cannot read \`${p}\`: it is a folder`);
      try { return new TextDecoder("utf-8", { fatal: true, ignoreBOM: true }).decode(nodeFs.readFileSync(p)); }
      catch (e) { if (e instanceof TypeError) panic(`cannot read \`${p}\`: stream did not contain valid UTF-8`); throw e; }
    }),
    writeFile: (p, s) => fsTry("cannot write", p, () => nodeFs.writeFileSync(p, s)),
    readBytes: (p, at = 0, max = -1) => fsTry("cannot read", p, () => {
      at = Number(at); max = Number(max);
      if (at < 0) panic(`cannot read \`${p}\`: the position is negative`);
      if (isDir(p)) panic(`cannot read \`${p}\`: it is a folder`);
      if (at > 0 || max >= 0) {
        const fd = nodeFs.openSync(p, "r");
        try {
          const left = Math.max(0, nodeFs.fstatSync(fd).size - at);
          const buf = new Uint8Array(max < 0 ? left : Math.min(max, left));
          let n = 0;
          while (n < buf.length) {
            const got = nodeFs.readSync(fd, buf, n, buf.length - n, at + n);
            if (got <= 0) break;
            n += got;
          }
          return Array.from(buf.subarray(0, n));
        } finally { nodeFs.closeSync(fd); }
      }
      return Array.from(nodeFs.readFileSync(p));
    }),
    writeBytes: (p, b) => fsTry("cannot write", p, () => nodeFs.writeFileSync(p, Uint8Array.from(b))),
    appendFile: (p, s) => fsTry("cannot write", p, () => nodeFs.appendFileSync(p, s)),
    exists: (p) => { needNode("std.fs"); return nodeFs.existsSync(p); },
    isDir: (p) => { needNode("std.fs"); return isDir(p); },
    readDir: (p) => fsTry("cannot read folder", p, () => nodeFs.readdirSync(p).sort((a, b) => (a < b ? -1 : a > b ? 1 : 0))),
    // `wx`: O_CREAT | O_EXCL, which never follows a link.
    createFile: (p, mode = 0o600) => {
      const m = Number(mode);
      if (!(m >= 0 && m <= 0o777)) panic(`cannot create \`${p}\`: ${mode} is not a mode for a new file (0 to 0o777)`);
      fsTry("cannot create", p, () => { nodeFs.closeSync(nodeFs.openSync(p, "wx", process.platform === "win32" ? 0o600 : m)); });
    },
    // `exclusive`: the parents as needed, then the folder itself, which must be new
    mkdir: (p, exclusive = false) => fsTry("cannot create folder", p, () => {
      if (!exclusive) { nodeFs.mkdirSync(p, { recursive: true }); return; }
      const up = /^(.*[^\\/])[\\/]+[^\\/]+[\\/]*$/.exec(p);
      if (up) nodeFs.mkdirSync(up[1], { recursive: true });
      nodeFs.mkdirSync(p);
    }),
    // A link to a folder is a file on Linux and macOS, unlinked
    remove: (p) => fsTry("cannot remove", p, () => {
      if (nodeFs.lstatSync(p).isDirectory()) { nodeFs.rmdirSync(p); return; }
      try { nodeFs.unlinkSync(p); } catch (e) { try { nodeFs.rmdirSync(p); } catch { throw e; } }
    }),
    removeAll: removeAll,
    rename: (from, to) => fsTry("cannot rename", from, () => { noNul(to); nodeFs.renameSync(from, to); }),
    copy: (from, to) => fsTry("cannot copy", from, () => {
      noNul(to);
      if (isDir(from)) panic(`cannot copy \`${from}\`: it is a folder`);
      nodeFs.copyFileSync(from, to);
    }),
    isFile: (p) => { needNode("std.fs"); try { return nodeFs.statSync(p).isFile(); } catch { return false; } },
    size: (p) => fsTry("cannot read", p, () => {
      if (isDir(p)) panic(`cannot read \`${p}\`: it is a folder`);
      return nodeFs.statSync(p).size;
    }),
    modified: (p) => fsTry("cannot read", p, () => Math.floor(nodeFs.statSync(p).mtimeMs)),
    setModified: (p, ms) => fsTry("cannot set the time of", p, () => { nodeFs.utimesSync(p, nodeFs.statSync(p).atime, new Date(Number(ms))); }),
    // realpath(3) / GetFinalPathNameByHandleW through libuv
    realPath: (p) => fsTry("cannot resolve", p, () => {
      if (p === "") { const e = new Error("no such file or folder"); e.code = "ENOENT"; throw e; }
      return nodeFs.realpathSync.native(p);
    }),
    isLink: (p) => { needNode("std.fs"); try { return nodeFs.lstatSync(p).isSymbolicLink(); } catch { return false; } },
    setMode: (p, mode) => {
      const m = Number(mode);
      if (!(m >= 0 && m <= 0o7777)) panic(`cannot set the mode of \`${p}\`: ${mode} is not a mode (0 to 0o7777)`);
      return fsTry("cannot set the mode of", p, () => {
        if (process.platform === "win32") { nodeFs.statSync(p); return; }
        nodeFs.chmodSync(p, m);
      });
    },
    readLines: (p) => lines(std.fs.readFile(p)),
    walk,
    tempDir: tempDir,
    makeTempDir: makeTempDir,
  },
  json: {
    stringify: (v, indent) => jsonWrite(toJson(v), " ".repeat(Math.min(Math.max(Math.trunc(indent ?? 0), 0), 10)), ""),
    parse: (s) => jsonOrdered(s, fromJson),
    decode: (s, desc, types) => jsonOrdered(s, (v) => jsonTyped(v, desc, "$", types())),
  },
  process: {
    args: () => (isNode ? process.argv.slice(2) : []),
    readAll: () => { flush(); if (!isNode) return ""; while (stdinFill()); const s = stdinBuf.toString("utf8"); stdinBuf = stdinBuf.subarray(stdinBuf.length); return s; },
    readLine: () => {
      flush();
      if (!isNode) return null;
      for (;;) {
        const at = stdinBuf.indexOf(10);
        if (at >= 0 || !stdinFill()) {
          if (at < 0 && stdinBuf.length === 0) return null;
          const end = at < 0 ? stdinBuf.length : at;
          const line = stdinBuf.subarray(0, end).toString("utf8").replace(/\r$/, "");
          stdinBuf = stdinBuf.subarray(Math.min(stdinBuf.length, end + 1));
          return line;
        }
      }
    },
    readBytes: (n, ms = -1) => {
      flush();
      // Node has no read of standard input that waits only so long, without blocking a thread
      if (ms >= 0) panic("process.readBytes: a time limit on standard input is not available on the JS target");
      if (!isNode) return [];
      while (stdinBuf.length < n && stdinFill());
      const out = Array.from(stdinBuf.subarray(0, Math.max(0, n)));
      stdinBuf = stdinBuf.subarray(out.length);
      return out;
    },
    run: (cmd, args) => { try { return runCmd(cmd, args); } catch (e) { if (e instanceof AvPanic) throw e; panic(e.msg); } },
    env: (name) => (isNode ? process.env[name] ?? null : null),
    exit: (code) => { flush(); if (isNode) process.exit(code); throw new Error(`exit ${code}`); },
    cwd: () => (isNode ? process.cwd() : "/"),
    platform: () => (!isNode ? "browser" : process.platform === "win32" ? "windows" : process.platform === "darwin" ? "macos" : "linux"),
    arch: () => (!isNode || wasmMeta ? "wasm32" : ({ x64: "x86_64", ia32: "x86", arm64: "aarch64", arm: "arm", riscv64: "riscv64", ppc64: "powerpc64", loong64: "loongarch64", s390x: "s390x" })[process.arch] ?? process.arch),
    write: (s) => { write(s); },
    writeBytes: (a) => { writeBytes(a); },
    writeErr: (s) => { writeErr(s); },
    printErr: (s) => { writeErr(s + "\n"); },
    flush: () => { flush(); },
    exec,
    ...childProcs,
    lastOutput: () => execLast[0],
    lastError: () => execLast[1],
    setEnv: (name, value) => {
      needNode("environment variables");
      noNul(name, value);
      if (name === "" || name.includes("=")) {
        panic(`cannot set the environment variable \`${name}\`: the name must not be empty or contain \`=\``);
      }
      process.env[name] = value;
    },
    removeEnv: (name) => {
      needNode("environment variables");
      noNul(name);
      if (name === "" || name.includes("=")) {
        panic(`cannot remove the environment variable \`${name}\`: the name must not be empty or contain \`=\``);
      }
      delete process.env[name];
    },
    envList: () => (isNode ? Object.entries(process.env).filter(([k]) => k !== "" && k[0] !== "=").map(([k, v]) => `${k}=${v}`).sort((x, y) => Buffer.compare(Buffer.from(x), Buffer.from(y))) : []),
    pid: () => (isNode ? process.pid : 0),
    uid: () => (isNode && typeof process.getuid === "function" ? process.getuid() : -1),
    isTerminal: (stream = 1) => isNode && !!(stream === 0 ? process.stdin.isTTY : stream === 2 ? process.stderr.isTTY : process.stdout.isTTY),
    chdir: (p) => fsTry("cannot change to folder", p, () => { process.chdir(p); }),
  },
  test: {
    assertEq: (a, b, f = ddbg) => {
      const x = f(a), y = f(b);
      if (x !== y) panic(`assertEq failed: expected ${y}, got ${x}`);
    },
    assertNe: (a, b, f = ddbg) => {
      const x = f(a);
      if (x === f(b)) panic(`assertNe failed: both are ${x}`);
    },
    assertNear: (a, b, tolerance = 1e-9) => {
      if (!(a === b || Math.abs(a - b) <= tolerance)) panic(`assertNear failed: expected ${fstr(b)} (give or take ${fstr(tolerance)}), got ${fstr(a)}`);
    },
    assertThrows: (f) => { messageOfFailure("assertThrows", f); },
    assertThrowsWith: (f, text) => {
      const message = messageOfFailure("assertThrowsWith", f);
      if (!message.includes(text)) panic(`assertThrowsWith failed: the error message \`${message}\` does not contain \`${text}\``);
    },
  },
};

// `spawn`, `Channel`, `parallel`, `sleep` (docs/reference/concurrency.md).
const mainTask = { id: 0, path: [], children: 0, state: "running", resume: null, done: false, cancelReq: false, cancelRaised: false, cancellable: false };
let curTask = mainTask;
const readyTasks = [];
let liveTasks = 0;        // tasks other than main that have not ended
let pendingWakes = 0;     // timers and outside promises that will make a task ready
let idleTasks = false;    // nothing is ready, but something is pending
let mainWaitsForEnd = false;
const failedTasks = [];
let tasksOver = false;

/** `__main_task()` of the library modules. */
export function inMainTask() { return curTask === mainTask; }
function makeReady(t) {
  if (t.state !== "waiting") return;
  t.state = "ready";
  readyTasks.push(t);
  if (idleTasks) { idleTasks = false; dispatch(); }
}
function runTask(t) {
  (async () => {
    try {
      const fn = t.fn;
      t.result = await fn(...t.args);
    } catch (e) {
      t.failed = true; t.error = e;
      // Ended by the `Cancelled` error of its own `cancel()`: not reported at the end
      if (t.cancelReq && e !== null && typeof e === "object" && e.__avCancel === true) t.observed = true;
      // For `report`: the frames below the task's own code are this scheduler's
      try { Object.defineProperty(e, "__avTask", { value: true, configurable: true }); } catch {}
      failedTasks.push(t);
    }
    t.fn = t.args = null;
    t.done = true;
    const waiters = t.waiters;
    t.waiters = [];
    for (const w of waiters) makeReady(w);
    liveTasks--;
    if (liveTasks === 0 && mainWaitsForEnd) makeReady(mainTask);
    dispatch();
  })();
}
function firstUnobserved() {
  let best = null;
  const before = (a, b) => {
    for (let i = 0; i < a.length && i < b.length; i++) if (a[i] !== b[i]) return a[i] < b[i];
    return a.length < b.length;
  };
  for (const t of failedTasks) if (!t.observed && (best === null || before(t.path, best.path))) best = t;
  return best;
}
function stopWith(err) {
  tasksOver = true;
  if (err) report(err);
  else {
    flush();
    const out = `\n${C.red("error")}${C.bold(": all tasks are waiting")}\n ${C.blue("=")} ${C.cyan("note")}: every task waits for a channel or for another task, so none of them can go on\n`;
    if (isNode) process.stderr.write(out); else console.error(out);
  }
  if (isNode) process.exit(101);
}
/** Gives the turn to the task that has been ready the longest. */
function dispatch() {
  if (tasksOver) return;
  const next = readyTasks.shift();
  if (next === undefined) {
    if (pendingWakes > 0) { idleTasks = true; return; }
    // No task can go on: the usual reason is a task that failed without anybody noticing.
    const bad = firstUnobserved();
    stopWith(bad ? bad.error : null);
    return;
  }
  curTask = next;
  next.state = "running";
  if (next.resume) { const r = next.resume; next.resume = null; r(); }
  else queueMicrotask(() => runTask(next));
}
/** The running task waits until `makeReady` and its turn. */
function park() {
  const t = curTask;
  if (t.state === "running") t.state = "waiting";
  return new Promise((r) => { t.resume = r; dispatch(); });
}
function wakeLater(t, ms) {
  pendingWakes++;
  const timer = { fired: false, id: null };
  timer.id = setTimeout(() => { timer.fired = true; pendingWakes--; makeReady(t); }, ms);
  return timer;
}
function cancelWake(timer) {
  if (timer.fired) return;
  timer.fired = true;
  clearTimeout(timer.id);
  pendingWakes--;
}
/** Parks in a wait that `task.cancel()` ends early; the caller cleans up, then `cancelPoint()`. */
async function parkCancellable() {
  const t = curTask;
  t.cancellable = true;
  await park();
  t.cancellable = false;
}
let cancelError = null;
/** Set by the generated module: makes the `Cancelled` error. */
export function setCancelError(f) { cancelError = f; }
/** At every wait: the `Cancelled` error, once, when `task.cancel()` asked this task to stop. */
function cancelPoint() {
  const t = curTask;
  if (!t.cancelReq || t.cancelRaised) return;
  t.cancelRaised = true;
  let e;
  try { if (cancelError === null) panic("the task was cancelled"); e = cancelError(); } catch (x) { e = x; }
  try { Object.defineProperty(e, "__avCancel", { value: true, configurable: true }); } catch {}
  throw e;
}
export function cancel(t) {
  if (t.done) return;
  t.cancelReq = true;
  if (t.cancellable) makeReady(t);
}
export function cancelled() { return curTask.cancelReq === true; }
function unlist(list, t) {
  const at = list.indexOf(t);
  if (at >= 0) list.splice(at, 1);
}

/** A function value that cannot be sent to another task, marked with why. */
export function nosend(f, why) { f.__nosend = why; return f; }
/**
 * A lambda that uses `const`s or parameters of the code around it (`vals`): made by `make` from them, so that
 * a copy for another task is made again from copies of them.
 */
export function caps(make, vals) { const f = make(...vals); f.__make = make; f.__caps = vals; return f; }
/**
 * A lambda of `caps` that calls itself through the variable it is stored in: `f` is written in place (it sees
 * that variable), `make` makes a copy from copies of what `now()` gives.
 */
export function capsSelf(f, make, now) { f.__make = make; f.__now = now; return f; }

/** A copy of `v` for another task: nothing in it is shared with the original, except channels. */
function taskCopy(v, memo) {
  if (typeof v === "function") {
    if (v.__nosend !== undefined) panic(v.__nosend);
    if (v.__make === undefined) return v;
    const seen = memo.get(v);
    if (seen !== undefined) return seen;
    if (v.__now !== undefined) {
      // `capsSelf`: while what it uses is copied, the table holds a stand-in that calls the copy, which is
      // where the copy's own variable leads
      let c = null;
      const p = (...a) => c(...a);
      memo.set(v, p);
      const vals = v.__now().map((x) => taskCopy(x, memo));
      c = capsSelf(v.__make(...vals), v.__make, () => vals);
      p.__make = c.__make;
      p.__now = c.__now;
      memo.set(v, c);
      return c;
    }
    const c = caps(v.__make, v.__caps.map((x) => taskCopy(x, memo)));
    memo.set(v, c);
    return c;
  }
  if (v === null || typeof v !== "object") return v;
  if (v instanceof AvChannel) return v;
  if (v instanceof AvTask) panic("a `Task` cannot be sent to another task");
  const seen = memo.get(v);
  if (seen !== undefined) return seen;
  let c;
  if (Array.isArray(v)) {
    c = new Array(v.length);
    memo.set(v, c);
    for (let k = 0; k < v.length; k++) c[k] = taskCopy(v[k], memo);
  } else if (v instanceof Map) {
    c = new Map();
    memo.set(v, c);
    if (ANY_KEYED.has(v)) ANY_KEYED.add(c);
    for (const [k, x] of v) c.set(taskCopy(k, memo), taskCopy(x, memo));
  } else if (v instanceof Set) {
    c = new Set();
    memo.set(v, c);
    if (ANY_KEYED.has(v)) ANY_KEYED.add(c);
    for (const x of v) c.add(taskCopy(x, memo));
  } else {
    c = Object.create(Object.getPrototypeOf(v));
    memo.set(v, c);
    for (const k of Object.keys(v)) c[k] = taskCopy(v[k], memo);
    if (v[TF] !== undefined) c[TF] = v[TF];
    // An error object keeps its message and where it happened
    if (v instanceof Error) {
      for (const k of ["message", "stack"]) {
        if (!Object.prototype.hasOwnProperty.call(c, k) && Object.prototype.hasOwnProperty.call(v, k)) Object.defineProperty(c, k, { value: v[k], writable: true, configurable: true });
      }
    }
  }
  return c;
}
class AvTask {
  constructor(fn, args, parent) {
    this.fn = fn; this.args = args;
    this.path = [...parent.path, parent.children++];
    this.children = 0;
    this.state = "ready"; this.resume = null;
    this.done = false; this.failed = false; this.observed = false;
    this.result = undefined; this.error = undefined;
    this.waiters = [];
    this.cancelReq = false; this.cancelRaised = false; this.cancellable = false;
  }
  static __fmt() { return "<task>"; }
}
class AvChannel {
  // `selectors`: tasks in a `select` that waits for this channel; a value or `close` wakes all
  constructor(cap) { this.q = []; this.cap = cap; this.closed = false; this.receivers = []; this.senders = []; this.selectors = []; }
  static __fmt() { return "<channel>"; }
}
function startTask(fn, args) {
  // A task's code is shown as `<lambda>` in stack traces, as on the other targets
  if (fn.name === "") { try { Object.defineProperty(fn, "name", { value: "<lambda>" }); } catch {} }
  const t = new AvTask(fn, args, curTask);
  readyTasks.push(t);
  liveTasks++;
  return t;
}
/** `spawn { ... }`: `fn` uses nothing but its parameters; `captured` is what it takes along. */
export function spawn(fn, captured) {
  const memo = new Map();
  return startTask(fn, captured.map((v) => taskCopy(v, memo)));
}
async function taskEnd(t) {
  while (!t.done) { t.waiters.push(curTask); await park(); }
}
export async function wait(t) {
  cancelPoint();
  const me = curTask;
  while (!t.done) {
    t.waiters.push(me);
    await parkCancellable();
    unlist(t.waiters, me);
    cancelPoint();
  }
  t.observed = true;
  if (t.failed) throw t.error;
  return taskCopy(t.result, new Map());
}
/** `task.wait_within(ms)`: the result, or null (`isVoid`: true / false) when the time ran out. */
export async function waitWithin(t, ms, isVoid) {
  cancelPoint();
  const deadline = Date.now() + Math.max(0, ms);
  const me = curTask;
  while (!t.done) {
    const left = deadline - Date.now();
    if (left <= 0) return isVoid ? false : null;
    const timer = wakeLater(me, left);
    t.waiters.push(me);
    await parkCancellable();
    cancelWake(timer);
    unlist(t.waiters, me);
    cancelPoint();
  }
  t.observed = true;
  if (t.failed) throw t.error;
  return isVoid ? true : taskCopy(t.result, new Map());
}
export async function parallel(xs, fn, captured, wantResult = true) {
  const tasks = xs.map((x) => { const memo = new Map(); return startTask(fn, [x, ...captured].map((v) => taskCopy(v, memo))); });
  // Every call runs to its end; the error of the first item that failed is passed on.
  const out = [];
  let first = null;
  for (const t of tasks) {
    await taskEnd(t);
    t.observed = true;
    if (t.failed) { if (first === null) first = t; }
    else out.push(taskCopy(t.result, new Map()));
  }
  if (first !== null) throw first.error;
  return wantResult ? out : undefined;
}
export function chan(cap) {
  if (cap !== undefined && cap < 1) panic(`a channel's capacity must be at least 1, not ${cap}`);
  return new AvChannel(cap);
}
export async function send(ch, value) {
  cancelPoint();
  const v = taskCopy(value, new Map());
  for (;;) {
    if (ch.closed) panic("send on a closed channel");
    if (ch.cap === undefined || ch.q.length < ch.cap) {
      ch.q.push(v);
      const w = ch.receivers.shift();
      if (w !== undefined) makeReady(w);
      for (const s of ch.selectors.splice(0)) makeReady(s);
      return;
    }
    const me = curTask;
    ch.senders.push(me);
    await parkCancellable();
    unlist(ch.senders, me);
    cancelPoint();
  }
}
/**
 * `select { ... }`: 2 + the position of the channel a value was taken from (kept for `selected()`), 0 when
 * the time ran out, 1 when every channel is closed and empty.
 */
let selectedValue = null;
export async function select(ms, which, chans) {
  cancelPoint();
  const deadline = (which & 1) !== 0 ? Date.now() + Math.max(0, ms) : -1;
  const me = curTask;
  for (;;) {
    let open = false;
    for (let i = 0; i < chans.length; i++) {
      const ch = chans[i];
      if (ch.q.length > 0) {
        selectedValue = ch.q.shift();
        const w = ch.senders.shift();
        if (w !== undefined) makeReady(w);
        return 2 + i;
      }
      if (!ch.closed) open = true;
    }
    if (!open) {
      if (which === 0) panic("select on closed channels");
      return 1;
    }
    let timer = null;
    if (deadline >= 0) {
      const left = deadline - Date.now();
      if (left <= 0) return 0;
      timer = wakeLater(me, left);
    }
    for (const ch of chans) ch.selectors.push(me);
    await parkCancellable();
    if (timer !== null) cancelWake(timer);
    for (const ch of chans) unlist(ch.selectors, me);
    cancelPoint();
  }
}
export function selected() { const v = selectedValue; selectedValue = null; return v; }
/** `how`: 0 `receive()`, 1 `try_receive()`, 2 `receive_within(ms)`. */
async function take(ch, how, ms) {
  cancelPoint();
  const deadline = how === 2 ? Date.now() + Math.max(0, ms) : 0;
  for (;;) {
    if (ch.q.length > 0) {
      const v = ch.q.shift();
      const w = ch.senders.shift();
      if (w !== undefined) makeReady(w);
      return v;
    }
    if (ch.closed) {
      if (how === 0) panic("receive on a closed channel");
      return null;
    }
    const me = curTask;
    let timer = null;
    if (how === 2) {
      const left = deadline - Date.now();
      if (left <= 0) return null;
      timer = wakeLater(me, left);
    }
    ch.receivers.push(me);
    await parkCancellable();
    if (timer !== null) cancelWake(timer);
    unlist(ch.receivers, me);
    cancelPoint();
  }
}
export function receive(ch) { return take(ch, 0, 0); }
export function tryReceive(ch) { return take(ch, 1, 0); }
export function receiveWithin(ch, ms) { return take(ch, 2, ms); }
export function close(ch) {
  ch.closed = true;
  const waiting = [...ch.receivers, ...ch.selectors, ...ch.senders];
  ch.receivers = []; ch.senders = []; ch.selectors = [];
  for (const w of waiting) makeReady(w);
}
export async function sleep(ms) {
  cancelPoint();
  flush();
  const t = curTask;
  if (ms <= 0) { t.state = "ready"; readyTasks.push(t); await park(); cancelPoint(); return; }
  const timer = wakeLater(t, ms);
  await parkCancellable();
  cancelWake(timer);
  cancelPoint();
}
/** `await promise` written in a program that uses tasks: the other tasks go on meanwhile. */
export async function outside(p) {
  if (p === null || (typeof p !== "object" && typeof p !== "function") || typeof p.then !== "function") return p;
  const t = curTask;
  let value, error, failed = false;
  pendingWakes++;
  Promise.resolve(p).then((v) => { value = v; }, (e) => { error = e; failed = true; }).then(() => { pendingWakes--; makeReady(t); });
  await park();
  if (failed) throw error;
  return value;
}
/** The end of the program: waits for the tasks that still run, then reports an error that nobody waited for. */
export async function tasksEnd() {
  while (liveTasks > 0) { mainWaitsForEnd = true; await park(); }
  mainWaitsForEnd = false;
  const bad = firstUnobserved();
  if (bad) { flush(); stopWith(bad.error); if (!isNode) throw bad.error; }
  tasksOver = true;
}
// Math: begin
// Written by tools/maths/generate.av from runtime/math/functions.av: change that one.
// The functions of `Math`, the same bits as on every other target.
const lmNumber = new Float64Array(1), lmWords = new Int32Array(lmNumber.buffer);
function lm_hi(x) { lmNumber[0] = x; return lmWords[1]; }
function lm_lo(x) { lmNumber[0] = x; return lmWords[0]; }
function lm_make(hi, lo) { lmWords[1] = hi; lmWords[0] = lo; return lmNumber[0]; }
function lm_top(x) { const c = 134217729 * x; return c - (c - x); }
function lm_int(x) { return x | 0; }
// 2^(i/128), and the rest of it as a part of it
const lm_exp_t_ = new Float64Array([
  1, 0, 1.0054299011128027, 9.447885451727066e-17, 1.0108892860517005, -1.5070669769260386e-17,
  1.016378314910953, -5.679155082825012e-17, 1.0218971486541166, 4.9997448722726326e-17, 1.0274459491187637, -4.823683599994895e-17,
  1.0330248790212284, 7.357846871247418e-18, 1.0386341019613787, 5.773230223741951e-17, 1.0442737824274138, 8.189317638195515e-17,
  1.0499440858006872, 5.326891139980877e-17, 1.0556451783605572, 1.6665881442326749e-18, 1.061377227289262, -1.128113245461828e-17,
  1.0671404006768237, -7.402825309426177e-17, 1.0729348675259756, -3.578659767309562e-18, 1.0787607977571199, -6.170654745608694e-17,
  1.0846183622133092, 2.919139999949279e-17, 1.0905077326652577, -2.7939114859515733e-17, 1.0964290818163769, -5.399285355184285e-17,
  1.102382583307841, 4.776959425256223e-17, 1.1083684117236787, -7.927701432338473e-17, 1.1143867425958924, 9.341710609905046e-17,
  1.1204377524096067, -5.5345206757074726e-17, 1.1265216186082418, 4.585670326662351e-17, 1.1326385195987192, 2.8582430411116143e-17,
  1.1387886347566916, 7.826573258636076e-17, 1.1449721444318042, 4.053626906769216e-17, 1.1511892299529827, 2.823784425951061e-17,
  1.1574400736337511, -7.882802262487991e-17, 1.1637248587775775, 3.2904726646008416e-17, 1.1700437696832502, -1.5792094703347884e-18,
  1.1763969916502812, 4.721368121170128e-17, 1.182784710984341, 1.3045277096919657e-17, 1.189207115002721, 3.3484623336251524e-17,
  1.1956643920398273, 3.8611199774925664e-17, 1.202156731452703, 5.52755004850525e-17, 1.2086843236265816, -3.927184172445234e-17,
  1.215247359980469, -6.346552106729484e-17, 1.2218460329727576, -8.684417614865944e-17, 1.22848053610687, -1.5456342819397733e-17,
  1.2351510639369334, -8.70763476495455e-17, 1.241857812073484, 3.750854201303127e-17, 1.2486009771892048, -6.616854503526488e-17,
  1.255380757024691, -5.346099009198751e-18, 1.2621973503942507, -2.4437263210150184e-17, 1.2690509571917332, 2.1023049675215718e-18,
  1.275941778396392, 7.771067937501065e-17, 1.2828700160787783, 1.335751008883454e-17, 1.2898358734066657, 6.938291696959204e-17,
  1.2968395546510096, 1.9572585293112036e-17, 1.3038812651919358, 6.632256961675804e-17, 1.3109612115247644, -5.478069123926778e-17,
  1.318079601266064, -4.140839310392624e-17, 1.3252366431597413, -2.1571477251208756e-17, 1.3324325470831615, -3.8287766552120535e-17,
  1.339667524053303, 6.663804589232195e-17, 1.3469417862329458, 2.3936187400285285e-17, 1.3542555469368927, 5.68648095791174e-17,
  1.3616090206382248, 1.1264523354521684e-18, 1.3690024229745905, 7.007875046906996e-17, 1.3764359707545302, -5.0119214278381254e-17,
  1.383909881963832, -4.8923067513522756e-17, 1.3914243757719262, -3.5260089953269434e-17, 1.3989796725383112, -6.872303720902018e-17,
  1.4065759938190154, 5.001446664133532e-18, 1.4142135623730951, -6.835808657661923e-17, 1.4218926021691656, -1.1307344092910212e-17,
  1.42961333839197, -8.416011634717156e-18, 1.4373759974489824, -2.9247977035436566e-17, 1.4451808069770467, -2.0923043818433526e-17,
  1.4530279958490526, -3.9778645875427124e-17, 1.460917794180647, -3.833464968654295e-17, 1.4688504333369818, 5.763611164480894e-17,
  1.4768261459394993, -2.3591094770850053e-17, 1.4848451658727524, 7.260074661098576e-17, 1.4929077282912648, 9.50689710108796e-18,
  1.5010140696264256, -4.272956133839906e-17, 1.5091644275934228, -6.735219232374683e-17, 1.5173590411982147, -2.8396044410430936e-17,
  1.5255981507445384, -7.226635472101257e-17, 1.533881997840956, 5.786121003395918e-17, 1.5422108254079407, 5.154830117078679e-17,
  1.550584877685, -9.416257568878152e-18, 1.559004400237837, 2.4253985766689806e-17, 1.567469639965553, -6.604314051707707e-17,
  1.5759808451078865, -6.432131775424189e-18, 1.5845382652524937, -1.2204007601863921e-17, 1.593142151342267, -6.336161863401293e-17,
  1.6017927556826934, -3.7800879246373815e-17, 1.6104903319492543, 1.5341410053603723e-17, 1.6192351351948637, 1.2932855580427452e-17,
  1.6280274218573478, -4.123367330661149e-17, 1.6368674497669644, 4.703083974463456e-17, 1.645755478153965, -6.152602891550265e-17,
  1.6546917676561943, 5.827849326195279e-17, 1.6636765803267364, 3.540948262646183e-17, 1.6727101796415966, -3.2741571320938764e-17,
  1.681792830507429, 4.875160526227061e-17, 1.6909247992693053, -5.718569790077838e-17, 1.7001063537185235, -4.719539664590972e-18,
  1.709337763100463, -5.773451958805706e-17, 1.718619298122478, -1.0772487078934056e-17, 1.7279512309618377, -6.221808618533911e-17,
  1.7373338352737062, 1.821405440362259e-17, 1.746767386199169, -6.155536546227639e-17, 1.7562521603732995, 1.685487290628973e-17,
  1.7657884359332727, 5.358124917769481e-17, 1.7753764925265212, 3.621615935336894e-17, 1.785016611318935, 8.588379527574144e-18,
  1.7947090750031072, 1.0156219011641499e-17, 1.804454167806624, -2.869134889187244e-17, 1.8142521755003989, -5.495118966122004e-17,
  1.8241033854070534, -5.56965572431627e-17, 1.8340080864093424, 1.7901269076045134e-17, 1.843966568958626, -3.221176634620016e-17,
  1.8539791250833855, 5.265370768556274e-17, 1.864046048397789, 3.5089866402403033e-17, 1.8741676341103, -3.2669241009013184e-17,
  1.8843441790323345, -4.365759300807937e-17, 1.8945759815869656, 1.7963932659833022e-17, 1.9048633418176741, 3.4300925275214166e-17,
  1.9152065613971474, -5.545065618639427e-17, 1.925605943636125, -5.149009745457733e-17, 1.9360617934922943, 5.336805878514151e-17,
  1.9465744175792332, 3.498978661192973e-17, 1.9571441241754002, 4.5784915277060095e-17, 1.9677712232331759, -5.241934575393899e-17,
  1.978456026387951, 2.0414278897578303e-17, 1.9891988469672663, 4.124842848606488e-18,
]);
function lm_exp_t(i) { return lm_exp_t_[i]; }
// c near 1/z for 128 ranges of z, and -ln c in two parts
const lm_log_t_ = new Float64Array([
  1.4140625, -0.3464667673462145, 5.929407345889625e-15, 1.40625, -0.34092658697056777, -2.544157440035963e-14,
  1.3984375, -0.3353555419211034, -3.443525940775045e-14, 1.390625, -0.3297532863724655, -2.500123826022799e-15,
  1.3828125, -0.32411946865420305, -8.929337133850617e-15, 1.375, -0.31845373111855224, 1.7625431312172662e-14,
  1.3671875, -0.31275571000389846, 1.5688303180062087e-15, 1.359375, -0.3070250352949415, 2.9655274673691784e-14,
  1.3515625, -0.3012613305781997, 3.7923164802093147e-14, 1.34375, -0.2954642128938758, 3.993416384387844e-14,
  1.3359375, -0.28963329258306203, 1.9352855826489123e-14, 1.3359375, -0.28963329258306203, 1.9352855826489123e-14,
  1.328125, -0.28376817313062475, -1.9852665484979036e-14, 1.3203125, -0.27786845100342816, -2.814323765595281e-14,
  1.3125, -0.2719337154836694, 2.7643769993528702e-14, 1.3046875, -0.2659635484970977, -4.025092402293806e-14,
  1.296875, -0.25995752443691345, -1.2621729398885316e-14, 1.2890625, -0.25391520998095984, -3.600176732637335e-15,
  1.2890625, -0.25391520998095984, -3.600176732637335e-15, 1.28125, -0.2478361639045943, 1.3029797173308663e-14,
  1.2734375, -0.2417199368871934, 4.8230289429940886e-14, 1.265625, -0.23556607131274632, -2.0592242769647135e-14,
  1.2578125, -0.22937410106487732, 3.149265065191484e-14, 1.25, -0.22314355131425145, 4.169796584527195e-14,
  1.25, -0.22314355131425145, 4.169796584527195e-14, 1.2421875, -0.21687393830063684, 2.2477465222466186e-14,
  1.234375, -0.21056476910735, 3.6507188831790577e-16, 1.2265625, -0.2042155414286526, -3.827767260205414e-14,
  1.2265625, -0.2042155414286526, -3.827767260205414e-14, 1.21875, -0.19782574332987224, -4.7641388950792196e-14,
  1.2109375, -0.19139485299967873, 4.9278276214647115e-14, 1.203125, -0.18492233849406148, 4.9485167661250996e-14,
  1.203125, -0.18492233849406148, 4.9485167661250996e-14, 1.1953125, -0.1784076574728033, -1.5003333854266542e-14,
  1.1875, -0.17185025692663203, -2.7194441649495324e-14, 1.1875, -0.17185025692663203, -2.7194441649495324e-14,
  1.1796875, -0.1652495728952772, -2.99659267292569e-14, 1.171875, -0.15860503017665906, 2.0472357800461955e-14,
  1.171875, -0.15860503017665906, 2.0472357800461955e-14, 1.1640625, -0.15191604202584585, 3.879296723063646e-15,
  1.15625, -0.1451820098444614, -3.6506824353335045e-14, 1.1484375, -0.13840232285906495, -5.4183331379008994e-14,
  1.1484375, -0.13840232285906495, -5.4183331379008994e-14, 1.140625, -0.131576357788731, 1.1729485484531301e-14,
  1.140625, -0.131576357788731, 1.1729485484531301e-14, 1.1328125, -0.12470347850091912, -3.811763084710266e-14,
  1.125, -0.11778303565643, 4.654729747598445e-14, 1.125, -0.11778303565643, 4.654729747598445e-14,
  1.1171875, -0.11081436634026431, -2.5799991283069902e-14, 1.109375, -0.10379679368168127, 3.7700471749674615e-14,
  1.109375, -0.10379679368168127, 3.7700471749674615e-14, 1.1015625, -0.09672962645856842, 1.7306161136093256e-14,
  1.1015625, -0.09672962645856842, 1.7306161136093256e-14, 1.09375, -0.089612158689647, -4.012913552726574e-14,
  1.0859375, -0.08244366921110213, 2.7541708360737882e-14, 1.0859375, -0.08244366921110213, 2.7541708360737882e-14,
  1.078125, -0.07522342123763792, 5.0396178134370583e-14, 1.078125, -0.07522342123763792, 5.0396178134370583e-14,
  1.0703125, -0.06795066190852594, 1.8195060030168815e-14, 1.0625, -0.06062462181648698, 5.213620639136504e-14,
  1.0625, -0.06062462181648698, 5.213620639136504e-14, 1.0546875, -0.053244514518837605, 2.532168943117445e-14,
  1.0546875, -0.053244514518837605, 2.532168943117445e-14, 1.046875, -0.045809536031242715, -5.148849572685811e-14,
  1.046875, -0.045809536031242715, -5.148849572685811e-14, 1.0390625, -0.038318864302141264, 4.6652946995830086e-15,
  1.0390625, -0.038318864302141264, 4.6652946995830086e-15, 1.03125, -0.03077165866670839, -4.529814257790929e-14,
  1.03125, -0.03077165866670839, -4.529814257790929e-14, 1.0234375, -0.023167059281490765, -4.361324067851568e-14,
  1.015625, -0.015504186535963527, -1.7274567499706107e-15, 1.015625, -0.015504186535963527, -1.7274567499706107e-15,
  1.0078125, -0.0077821404420319595, -2.298941004620351e-14, 1.0078125, -0.0077821404420319595, -2.298941004620351e-14,
  1, 0, 0, 1, 0, 0,
  0.9921875, 0.007843177461040796, -1.4902732911301337e-14, 0.984375, 0.01574835696817445, -3.527980389655325e-14,
  0.9765625, 0.023716526617363343, -4.730054772033249e-14, 0.96875, 0.03174869831457272, 7.580310369375161e-15,
  0.9609375, 0.039845908547249564, -4.9893776716773285e-14, 0.953125, 0.048009219186383234, -2.262629393030674e-14,
  0.9453125, 0.056239718322899535, -2.345674491018699e-14, 0.94140625, 0.06038051098892083, -1.3352588834854848e-14,
  0.93359375, 0.06871389254808946, -3.765296820388875e-14, 0.92578125, 0.07711730334438016, 5.1128335719851986e-14,
  0.91796875, 0.08559193033545398, -5.046674438470119e-14, 0.9140625, 0.08985632912185793, 3.1218748807418837e-15,
  0.90625, 0.09844007281321865, 3.3871241029241416e-14, 0.8984375, 0.10709813555638448, -1.7376727386423858e-14,
  0.89453125, 0.11145544092528326, 3.957125899799804e-14, 0.88671875, 0.12022742699821265, -5.2849453521890294e-14,
  0.8828125, 0.12464244520731427, -3.767012502308738e-14, 0.875, 0.13353139262449076, 3.1859736349078334e-14,
  0.87109375, 0.13800567301939282, 5.0900642926060466e-14, 0.86328125, 0.14701474296180095, 8.710783796122478e-15,
  0.859375, 0.15154989812720032, 6.157896229122976e-16, 0.8515625, 0.16068238169043525, 3.821577743916796e-14,
  0.84765625, 0.16528009093906348, 3.9440046718453496e-14, 0.83984375, 0.17453941635187675, 2.2924522154618074e-14,
  0.8359375, 0.17920142945774842, -3.742530094732263e-14, 0.83203125, 0.18388527877016259, -2.5223102140407338e-14,
  0.82421875, 0.1933193110035063, -1.0320443688698849e-14, 0.8203125, 0.19806991376208316, 1.0634128304268335e-14,
  0.8125, 0.20763936477828793, -4.3425422595242564e-14, 0.80859375, 0.21245865121420593, -1.2527395755711364e-14,
  0.8046875, 0.21730127569003344, -5.204008743405884e-14, 0.80078125, 0.22216746534115828, -3.979844515951702e-15,
  0.79296875, 0.2319714654378231, -4.7955860343296286e-14, 0.7890625, 0.2369097470783572, 5.015686013791602e-16,
  0.78515625, 0.24187253642048745, -7.252318953240293e-16, 0.78125, 0.2468600779315011, 2.4688324156011588e-14,
  0.7734375, 0.2569104137850218, 5.465121253624792e-15, 0.76953125, 0.26197371574153294, 4.102651071698446e-14,
  0.765625, 0.2670627852490952, -4.996736502345936e-14, 0.76171875, 0.27217788591576664, 4.903580708156347e-14,
  0.7578125, 0.27731928541618345, 5.089628039500759e-14, 0.75390625, 0.28248725557466514, 1.1782016386565151e-14,
  0.74609375, 0.29290401643288533, 4.727452940514406e-14, 0.7421875, 0.29815337231912054, -4.4204083338755686e-14,
  0.73828125, 0.3034304294199046, 1.548345993498083e-14, 0.734375, 0.30873548164959175, 2.1522127491642888e-14,
  0.73046875, 0.3140688276249648, 1.1054030169005386e-14, 0.7265625, 0.31943077076641657, -5.534326352070679e-14,
  0.72265625, 0.3248216194012912, -5.351646604259541e-14, 0.71875, 0.33024168687052224, 5.4612144489920215e-14,
  0.71484375, 0.3356912916381134, 2.8136969901227338e-14, 0.7109375, 0.3411707574027787, -1.156568624616423e-14,
]);
function lm_log_t(i) { return lm_log_t_[i]; }
// sin(i/32) and cos(i/32), each as 26 bits and the rest
const lm_trig_t_ = new Float64Array([
  0, 0, 1, 0, 0.031244914047420025, -6.209394613224505e-11,
  0.9995117634534836, -4.968347212301739e-9, 0.06245931796729565, -1.2491544808279897e-10, 0.9980475157499313, -5.0498321858183515e-9,
  0.09361273050308228, 7.324306176199947e-10, 0.9956086874008179, -9.42816125348686e-10, 0.1246747337281704, -3.4294270494001825e-10,
  0.9921976625919342, 4.637394849047534e-9, 0.15561499446630478, -1.6927487378428138e-9, 0.9878177791833878, 4.633084187752847e-9,
  0.1864032968878746, -1.2560471871910438e-10, 0.9824733138084412, -7.071859046220473e-10, 0.21700958162546158, -5.304514216085625e-10,
  0.9761694669723511, 6.896284202505239e-9, 0.24740396067500114, -1.420478214812331e-9, 0.9689124226570129, -9.463681553085295e-10,
  0.27755675464868546, -3.002349129400242e-9, 0.9607092440128326, -9.97270738534903e-10, 0.30743851512670517, -5.463243190072314e-10,
  0.9515679478645325, 1.8363973144236322e-10, 0.33702006936073303, -3.3847995596528075e-10, 0.9414974600076675, 3.120213527140605e-9,
  0.36627253144979477, -2.3637472079142e-9, 0.9305076152086258, 6.703688497692446e-9, 0.3951673284173012, 1.823633058266317e-9,
  0.918609157204628, -1.4097097228848313e-9, 0.4236762598156929, -2.611754891249644e-9, 0.905813679099083, 4.326853473967173e-9,
  0.45177146792411804, 3.5675657345895013e-9, 0.8921336978673935, 1.4996009110715564e-9, 0.4794255420565605, -3.452357516084134e-9,
  0.8775825649499893, -3.0596166027313748e-9, 0.5066114515066147, 3.3076426825837023e-9, 0.8621744811534882, -1.218607654812525e-9,
  0.5333026796579361, -6.121915922862275e-9, 0.8459244966506958, 2.580372153678473e-9, 0.5594731271266937, 4.120673151798906e-9,
  0.8288484811782837, 6.431042043403922e-9, 0.5850972682237625, 4.716699642598368e-9, 0.8109631240367889, -4.531571038240153e-9,
  0.610150083899498, -6.823706614566102e-9, 0.7922858595848083, 9.237019353212632e-11, 0.6346070766448975, 3.3703718359128098e-9,
  0.7728349417448044, 4.407667162486633e-9, 0.6584444046020508, -4.691483239660416e-9, 0.7526293694972992, 2.9207672817186037e-9,
  0.6816387623548508, -2.331516602309727e-9, 0.7316888719797134, -3.1058925536295675e-9, 0.704167515039444, -3.584910296946503e-9,
  0.7100338786840439, 4.8820357906967775e-9,
]);
function lm_trig_t(i) { return lm_trig_t_[i]; }
// arctan(i/16) in two parts
const lm_atan_t_ = new Float64Array([
  0, 0, 0.06241880999595735, -1.5490756308295046e-18, 0.12435499454676144, -3.1253241424539383e-18,
  0.18534794999569476, 4.180692268843079e-18, 0.24497866312686414, 1.0698755618734451e-17, 0.3028848683749714, -1.1010827903001369e-17,
  0.35877067027057225, -2.4623815582638635e-17, 0.4124104415973873, -1.587652227770689e-17, 0.4636476090008061, 2.2698777452961687e-17,
  0.5123894603107377, -2.5462781472855804e-17, 0.5585993153435624, -5.4556305485916264e-18, 0.6022873461349642, 2.950430737228402e-17,
  0.6435011087932844, 1.5834785051444286e-17, 0.6823165548747481, 6.943223671560008e-18, 0.7188299996216245, -2.1478388444456983e-17,
  0.7531512809621944, -2.4256934659182068e-17, 0.7853981633974483, 3.061616997868383e-17,
]);
function lm_atan_t(i) { return lm_atan_t_[i]; }
// 2/pi, 24 bits at a time
const lm_pi_t_ = new Float64Array([
  10680707, 7228996, 1387004, 2578385, 16069853, 12639074,
  9804092, 4427841, 16666979, 11263675, 12935607, 2387514,
  4345298, 14681673, 3074569, 13734428, 16653803, 1880361,
  10960616, 8533493, 3062596, 8710556, 7349940, 6258241,
  3772886, 3769171, 3798172, 8675211, 12450088, 3874808,
  9961438, 366607, 15675153, 9132554, 7151469, 3571407,
  2607881, 12013382, 4155038, 6285869, 7677882, 13102053,
  15825725, 473591, 9065106, 15363067, 6271263, 9264392,
  5636912, 4652155, 7056368,
]);
function lm_pi_t(i) { return lm_pi_t_[i]; }
// 2^n for n from -1022 to 1023.
function lm_two(n) {
  return lm_make((n + 1023) << 20, 0);
}
function lm_sign_of(minus) {
  if (minus) {
    return -1.0;
  }
  return 1.0;
}
// e^(x + tail), negated with `minus`. `tail` is small next to `x`.
function lm_expt(x, tail, minus) {
  const sign = lm_sign_of(minus);
  if ((lm_hi(x) & 0x7FFFFFFF) < 0x3C900000) {
    return sign * (1.0 + x);
  }
  if (x > 710.0) {
    return sign * lm_make(0x7FF00000, 0);
  }
  if (x < -746.0) {
    return sign * 0.0;
  }
  // x + tail = k ln2/128 + r
  const shifted = (x + tail) * 184.6649652337873 + 6755399441055744.0;
  const k = lm_lo(shifted);
  const kd = shifted - 6755399441055744.0;
  const r = ((x + kd * -0.005415212348111709) + kd * -1.2864023111638346e-14) + tail;
  const i = k & 127;
  const e = (k - i) >> 7;
  const s = lm_exp_t(2 * i);
  const r2 = r * r;
  const t = ((lm_exp_t(2 * i + 1) + r) + r2 * (0.49999999999996786 + r * 0.16666666666665886)) + (r2 * r2) * (0.0416666808410674 + r * 0.008333335853059549);
  if (e > 1000) {
    // 2^e itself may be too large where the result is not
    const big = s * lm_two(e - 1);
    return (sign * (big + big * t)) * 2.0;
  }
  if (e > -960) {
    const scale = s * lm_two(e);
    return sign * (scale + scale * t);
  }
  // Worked out 2^1022 times as large; below the normal numbers the sum is rounded once, at its last place
  const low = s * lm_two(e + 1022);
  let y = low + low * t;
  if (y < 1.0) {
    const rest = (low - y) + low * t;
    const h = 1.0 + y;
    y = (h + (((1.0 - h) + y) + rest)) - 1.0;
  }
  return (sign * y) * 2.2250738585072014e-308;
}
// ln(x * 2^more) + tail, times m + ml; with `power` e to that power, negated with `minus`. x is positive and normal.
function lm_lnmul(x, more, tail, m, ml, power, minus) {
  const hx = lm_hi(x);
  const lx = lm_lo(x);
  const above = hx - 0x3FE69555;
  const i = (above >> 13) & 127;
  const k = above >> 20;
  const kd = (k + more);
  // z = x / 2^k, and c near 1/z with few digits: r = z c - 1 is exact in two parts
  const hz = hx - (k << 20);
  const z = lm_make(hz, lx);
  const zh = lm_make(hz + ((lx >> 31) & 1), 0);
  const c = lm_log_t(3 * i);
  const rh = zh * c - 1.0;
  const rl = (z - zh) * c;
  const r = rh + rl;
  const t1 = kd * 0.6931471805598903 + lm_log_t(3 * i + 1);
  const t2 = t1 + r;
  const a = -0.5 * r;
  const a2 = r * a;
  const a3 = r * a2;
  const ah = -0.5 * rh;
  const ah2 = rh * ah;
  const h = t2 + ah2;
  const p = a3 * ((-0.6666666666666679 + r * 0.5000000000000007) + a2 * ((0.7999999995323976 + r * -0.6666666663487739) + a2 * (-1.142909628459501 + r * 1.0000415263675542)));
  const l = ((((kd * 5.497923018708371e-14 + lm_log_t(3 * i + 2)) + ((t1 - t2) + r)) + rl * (a + ah)) + ((t2 - h) + ah2)) + (p + tail);
  if (!power && m == 1.0) {
    return h + l;
  }
  const mh = lm_top(m);
  const ht = lm_top(h);
  const eh = mh * ht;
  const el = ((m - mh) * ht + m * ((h - ht) + l)) + ml * h;
  if (power) {
    return lm_expt(eh, el, minus);
  }
  return eh + el;
}
function lm_exp(x) {
  if (x != x) {
    return x;
  }
  return lm_expt(x, 0.0, false);
}
// The logarithm of x times m + ml.
function lm_logs(x, m, ml) {
  if (x != x) {
    return x;
  }
  if (x <= 0.0) {
    if (x == 0.0) {
      return -lm_make(0x7FF00000, 0);
    }
    return lm_make(0x7FF80000, 0);
  }
  if (lm_hi(x) >= 0x7FF00000) {
    return x;
  }
  if (lm_hi(x) < 0x00100000) {
    return lm_lnmul(x * 18014398509481984.0, -54, 0.0, m, ml, false, false);
  }
  return lm_lnmul(x, 0, 0.0, m, ml, false, false);
}
function lm_log(x) {
  return lm_logs(x, 1.0, 0.0);
}
function lm_log2(x) {
  return lm_logs(x, 1.4426950408889634, 2.0355273740931033e-17);
}
function lm_log10(x) {
  return lm_logs(x, 0.4342944819032518, 1.098319650216765e-17);
}
// a ** n for a > 0 and n >= 1 as often squared as it takes, with twice the digits (1 over it with `under`); NaN or 0 where
// that leaves the range of the numbers.
function lm_whole_pow(a, n0, under) {
  let n = n0;
  let b = a;
  let bl = 0.0;
  let r = 0.0;
  let rl = 0.0;
  while (n > 0) {
    const bt = lm_top(b);
    const bu = b - bt;
    if ((n & 1) != 0) {
      if (r == 0.0) {
        r = b;
        rl = bl;
      } else {
        const rt = lm_top(r);
        const ru = r - rt;
        const p = r * b;
        const e = ((((rt * bt - p) + rt * bu) + ru * bt) + ru * bu) + (r * bl + rl * b);
        r = p + e;
        rl = (p - r) + e;
      }
    }
    n = n >> 1;
    if (n > 0) {
      const s = b * b;
      const f = (((bt * bt - s) + (2.0 * bt) * bu) + bu * bu) + (2.0 * b) * bl;
      b = s + f;
      bl = (s - b) + f;
    }
  }
  if (!(r > 1e-280 && r < 1.7976931348623157e+308)) {
    return 0.0;
  }
  if (under && r > 1e+200) {
    // So that the small parts of the quotient are numbers still
    return lm_quotient(1.0, 0.0, r * lm_two(-200), rl * lm_two(-200)) * lm_two(-200);
  }
  if (under) {
    return lm_quotient(1.0, 0.0, r, rl);
  }
  return r;
}
// x ** y, with the special cases of IEEE 754's pow.
function lm_pow(x, y) {
  if (y == 0.0 || x == 1.0) {
    return 1.0;
  }
  if (x != x || y != y) {
    return x + y;
  }
  if (y == 1.0) {
    return x;
  }
  if (y == 2.0) {
    return x * x;
  }
  const ax = Math.abs(x);
  const ay = Math.abs(y);
  // From 2^53 on every number is even
  const whole = ay >= 9007199254740992.0 || Math.floor(ay) == ay;
  const odd = whole && ay < 9007199254740992.0 && Math.floor(ay * 0.5) * 2.0 != ay;
  const minus = odd && lm_hi(x) < 0;
  if (ax == 0.0 || lm_hi(ax) >= 0x7FF00000) {
    if ((ax == 0.0) == (y < 0.0)) {
      return lm_sign_of(minus) * lm_make(0x7FF00000, 0);
    }
    return lm_sign_of(minus) * 0.0;
  }
  if (ax == 1.0 && whole) {
    return lm_sign_of(minus);
  }
  if (x < 0.0 && !whole) {
    return lm_make(0x7FF80000, 0);
  }
  if (whole && ay <= 1024.0) {
    const w = lm_whole_pow(ax, lm_int(ay), y < 0.0);
    if (w > 0.0) {
      return lm_sign_of(minus) * w;
    }
  }
  if (ay >= 18446744073709551616.0) {
    if ((ax > 1.0) == (y > 0.0)) {
      return lm_make(0x7FF00000, 0);
    }
    return 0.0;
  }
  if (ay < 2.7105054312137611e-20) {
    return 1.0;
  }
  if (lm_hi(ax) < 0x00100000) {
    return lm_lnmul(ax * 18014398509481984.0, -54, 0.0, y, 0.0, true, minus);
  }
  return lm_lnmul(ax, 0, 0.0, y, 0.0, true, minus);
}
// (ah + al) / (bh + bl), rounded once.
function lm_quotient(ah, al, bh, bl) {
  const q = ah / bh;
  const qh = lm_top(q);
  const ql = q - qh;
  const th = lm_top(bh);
  const tl = bh - th;
  const rest = (((ah - qh * th) - qh * tl) - ql * th) - ql * tl;
  return q + (rest + (al - q * bl)) / (bh + bl);
}
// sinh (way 0), cosh (1) and tanh (2).
function lm_hyper(x, way) {
  const a = Math.abs(x);
  if (x != x) {
    return x;
  }
  if (a < 1e-9) {
    if (way == 1) {
      return 1.0;
    }
    return x;
  }
  const z = a * a;
  if (way == 0 && a < 0.35) {
    return x + (x * z) * (0.16666666666666666 + z * (0.008333333333333333 + z * (0.0001984126984126984 + z * (2.7557319223985893e-06 + z * (2.505210838544172e-08 + z * (1.6059043836821613e-10 + z * 7.647163731819816e-13))))));
  }
  if (way == 2 && a < 0.125) {
    return x + (x * z) * (-0.3333333333333333 + z * (0.13333333333333333 + z * (-0.05396825396825397 + z * (0.021869488536155203 + z * (-0.008863235529902197 + z * (0.003592128036572481 + z * (-0.0014558343870513183 + z * 0.000590027440945586)))))));
  }
  const sign = lm_sign_of(way != 1 && x < 0.0);
  if (way == 2 && a > 22.0) {
    return sign;
  }
  if (a > 711.0) {
    return sign * lm_make(0x7FF00000, 0);
  }
  // e^a = s1 (1 + t1) and e^-a = s2 (1 + t2), halved
  const shifted = a * 184.6649652337873 + 6755399441055744.0;
  const k = lm_lo(shifted);
  const kd = shifted - 6755399441055744.0;
  const r = (a + kd * -0.005415212348111709) + kd * -1.2864023111638346e-14;
  const i = k & 127;
  const r2 = r * r;
  const even = r2 * (0.49999999999996786 + r2 * 0.0416666808410674);
  const odd = (r * r2) * (0.16666666666665886 + r2 * 0.008333335853059549);
  const t1 = (lm_exp_t(2 * i + 1) + r) + (even + odd);
  if (a > 22.0) {
    const most = lm_exp_t(2 * i) * lm_two(((k - i) >> 7) - 2);
    return (sign * (most + most * t1)) * 2.0;
  }
  const s1 = lm_exp_t(2 * i) * lm_two(((k - i) >> 7) - 1);
  const j = (0 - k) & 127;
  const s2 = lm_exp_t(2 * j) * lm_two(((0 - k - j) >> 7) - 1);
  const t2 = (lm_exp_t(2 * j + 1) - r) + (even - odd);
  const p1 = s1 * t1;
  const p2 = s2 * t2;
  const ch = s1 + s2;
  const cl = ((s1 - ch) + s2) + (p1 + p2);
  if (way == 1) {
    return ch + cl;
  }
  const sh = s1 - s2;
  const sl = ((s1 - sh) - s2) + (p1 - p2);
  if (way == 0) {
    return sign * (sh + sl);
  }
  return sign * lm_quotient(sh, sl, ch, cl);
}
function lm_sinh(x) {
  return lm_hyper(x, 0);
}
function lm_cosh(x) {
  return lm_hyper(x, 1);
}
function lm_tanh(x) {
  return lm_hyper(x, 2);
}
// arcsin x for z = x^2 and arsinh x for z = -x^2, |x| up to 1/16.
function lm_arc_small(x, z) {
  if (Math.abs(z) < 1e-18) {
    return x;
  }
  return x + (x * z) * (0.16666666666666666 + z * (0.075 + z * (0.044642857142857144 + z * (0.030381944444444444 + z * (0.022372159090909092 + z * (0.017352764423076924 + z * 0.01396484375))))));
}
// What to add to root = sqrt(s) for the root of s + sl.
function lm_root_rest(s, sl, root) {
  const h = lm_top(root);
  const l = root - h;
  return ((((s - h * h) - (2.0 * h) * l) - l * l) + sl) / (2.0 * root);
}
// ln(x + sqrt(x^2 + one)) for one = 1 and -1.
function lm_arc_grown(x, one) {
  if (x >= 268435456.0) {
    return lm_lnmul(x, 1, (one * 0.25 / x) / x, 1.0, 0.0, false, false);
  }
  const xh = lm_top(x);
  const xl = x - xh;
  const p = x * x;
  const pl = ((xh * xh - p) + (2.0 * xh) * xl) + xl * xl;
  const s = p + one;
  let sl = ((p - s) + one) + pl;
  if (p < 1.0) {
    sl = ((one - s) + p) + pl;
  }
  const root = Math.sqrt(s);
  const rl = lm_root_rest(s, sl, root);
  const h = x + root;
  let l = ((x - h) + root) + rl;
  if (root > x) {
    l = ((root - h) + x) + rl;
  }
  return lm_lnmul(h, 0, l / h, 1.0, 0.0, false, false);
}
function lm_asinh(x) {
  const a = Math.abs(x);
  if (x != x || lm_hi(a) >= 0x7FF00000) {
    return x;
  }
  if (a < 0.0625) {
    return lm_arc_small(x, -(x * x));
  }
  return lm_sign_of(x < 0.0) * lm_arc_grown(a, 1.0);
}
function lm_acosh(x) {
  if (x != x) {
    return x;
  }
  if (x < 1.0) {
    return lm_make(0x7FF80000, 0);
  }
  if (x == 1.0) {
    return 0.0;
  }
  if (lm_hi(x) >= 0x7FF00000) {
    return x;
  }
  return lm_arc_grown(x, -1.0);
}
function lm_atanh(x) {
  const a = Math.abs(x);
  if (x != x || a < 1e-9) {
    return x;
  }
  if (a < 0.0625) {
    const z = a * a;
    return x + (x * z) * (0.3333333333333333 + z * (0.2 + z * (0.14285714285714285 + z * (0.1111111111111111 + z * (0.09090909090909091 + z * (0.07692307692307693 + z * (0.06666666666666667 + z * 0.058823529411764705)))))));
  }
  if (a >= 1.0) {
    if (a == 1.0) {
      return lm_sign_of(x < 0.0) * lm_make(0x7FF00000, 0);
    }
    return lm_make(0x7FF80000, 0);
  }
  // ln((1 + a) / (1 - a)) / 2
  const u = 1.0 + a;
  const ul = (1.0 - u) + a;
  const d = 1.0 - a;
  const dl = (1.0 - d) - a;
  const q = u / d;
  const qh = lm_top(q);
  const ql = q - qh;
  const dh = lm_top(d);
  const dm = d - dh;
  const rest = ((((u - qh * dh) - qh * dm) - ql * dh) - ql * dm) + (ul - q * dl);
  return lm_sign_of(x < 0.0) * lm_lnmul(q, 0, rest / u, 0.5, 0.0, false, false);
}
// n quarter turns and `sign` times the angle s + sl.
function lm_turned(s, sl, n, sign) {
  if (n == 0.0) {
    return s + sl;
  }
  const turn = n * 1.5707963267948966;
  const h = turn + sign * s;
  return h + (((turn - h) + sign * s) + (n * 6.123233995736766e-17 + sign * sl));
}
// n quarter turns and `sign` times the angle of the point (x0, y0), both 0 or more.
function lm_angle(y0, x0, n0, sign0) {
  let y = y0;
  let x = x0;
  let n = n0;
  let sign = sign0;
  if (y > x) {
    y = x0;
    x = y0;
    n = n + sign;
    sign = -sign;
  }
  // c = i/16 near y/x: arctan(y/x) = arctan c + arctan z, z = (y - c x) / (x + c y)
  let q = y;
  if (x != 1.0) {
    q = y / x;
  }
  const i = lm_int(q * 16.0 + 0.5);
  const c = (i) * 0.0625;
  const xa = lm_top(x);
  const ya = lm_top(y);
  const u = (y - c * xa) - c * (x - xa);
  const cy = c * y;
  const d = x + cy;
  const dl = ((x - d) + cy) + ((c * ya - cy) + c * (y - ya));
  const one = 1.0 / d;
  const z = u * one;
  const zh = lm_top(z);
  const zl = z - zh;
  const dh = lm_top(d);
  const dm = d - dh;
  const rest = ((((u - zh * dh) - zh * dm) - zl * dh) - zl * dm) - z * dl;
  const z2 = z * z;
  const t = rest * one + (z * z2) * (-0.3333333333333333 + z2 * (0.2 + z2 * (-0.14285714285714285 + z2 * (0.1111111111111111 + z2 * (-0.09090909090909091 + z2 * 0.07692307692307693)))));
  const a = lm_atan_t(2 * i);
  const s = a + z;
  return lm_turned(s, ((a - s) + z) + (lm_atan_t(2 * i + 1) + t), n, sign);
}
function lm_atan(x) {
  const a = Math.abs(x);
  if (x != x || a < 1e-9) {
    return x;
  }
  if (a < 0.03125) {
    const z = x * x;
    return x + (x * z) * (-0.3333333333333333 + z * (0.2 + z * (-0.14285714285714285 + z * (0.1111111111111111 + z * (-0.09090909090909091 + z * 0.07692307692307693)))));
  }
  if (a > 1e17) {
    return lm_sign_of(x < 0.0) * 1.5707963267948966;
  }
  return lm_sign_of(x < 0.0) * lm_angle(a, 1.0, 0.0, 1.0);
}
// The angle of the point (x, y), from -pi to pi.
function lm_atan2(y, x) {
  if (x != x || y != y) {
    return x + y;
  }
  const sign = lm_sign_of(lm_hi(y) < 0);
  const left = lm_hi(x) < 0;
  let ax = Math.abs(x);
  let ay = Math.abs(y);
  const far = lm_hi(ax) >= 0x7FF00000;
  if (lm_hi(ay) >= 0x7FF00000) {
    if (far && left) {
      return sign * 2.356194490192345;
    }
    if (far) {
      return sign * 0.7853981633974483;
    }
    return sign * 1.5707963267948966;
  }
  const gap = (lm_hi(ay) >> 20) - (lm_hi(ax) >> 20);
  if (ay == 0.0 || far || gap < -64) {
    if (left) {
      return sign * 3.141592653589793;
    }
    if (ay == 0.0 || far) {
      return sign * 0.0;
    }
    return sign * (ay / ax);
  }
  if (ax == 0.0 || gap > 64) {
    return sign * 1.5707963267948966;
  }
  // Away from the ends of the range, where the small parts would be lost
  if (lm_hi(ay) >= 0x5F300000) {
    ax = ax * lm_two(-700);
    ay = ay * lm_two(-700);
  }
  if (lm_hi(ay) < 0x20000000) {
    ax = ax * lm_two(500);
    ay = ay * lm_two(500);
  }
  if (left) {
    return sign * lm_angle(ay, ax, 2.0, -1.0);
  }
  return sign * lm_angle(ay, ax, 0.0, 1.0);
}
// arcsin and arccos of a from 0 to 1 (of -a with `minus`), by the smaller of a and sqrt(1 - a^2).
function lm_arc(a, cosine, minus) {
  if (a > 1.0) {
    return lm_make(0x7FF80000, 0);
  }
  const ah = lm_top(a);
  const al = a - ah;
  const p = a * a;
  const pl = ((ah * ah - p) + (2.0 * ah) * al) + al * al;
  const s = 1.0 - p;
  const sl = ((1.0 - s) - p) - pl;
  let root = 0.0;
  let rl = 0.0;
  if (a < 1.0) {
    root = Math.sqrt(s);
    rl = lm_root_rest(s, sl, root);
  }
  // u = sin v and w = cos v, v up to pi/4
  const near = a > root;
  let u = a;
  let ul = 0.0;
  let w = root;
  let wl = rl;
  if (near) {
    u = root;
    ul = rl;
    w = a;
    wl = 0.0;
  }
  // b = i/32 near v: sin(v - b) = sin v cos b - cos v sin b
  const u2 = u * u;
  const g = (u + (u * u2) * (0.1667 + u2 * 0.105)) + 211106232532992.0;
  const i = lm_lo(g);
  const b = g - 211106232532992.0;
  const sh = lm_trig_t(4 * i);
  const sr = lm_trig_t(4 * i + 1);
  const ch = lm_trig_t(4 * i + 2);
  const cr = lm_trig_t(4 * i + 3);
  const uh = lm_top(u);
  const wh = lm_top(w);
  const d = uh * ch - wh * sh;
  const e = ((u - uh) * ch - (w - wh) * sh) + ((u * cr - w * sr) + (ul * ch - wl * sh));
  const t = d + e;
  const t2 = t * t;
  const tl = ((d - t) + e) + (t * t2) * (0.16666666666666666 + t2 * (0.075 + t2 * (0.044642857142857144 + t2 * 0.030381944444444444)));
  const v = b + t;
  const vl = ((b - v) + t) + tl;
  if (cosine == near) {
    if (minus) {
      return lm_turned(v, vl, 2.0, -1.0);
    }
    return v + vl;
  }
  if (minus) {
    return lm_turned(v, vl, 1.0, 1.0);
  }
  return lm_turned(v, vl, 1.0, -1.0);
}
function lm_asin(x) {
  const a = Math.abs(x);
  if (x != x) {
    return x;
  }
  if (a < 0.0625) {
    return lm_arc_small(x, x * x);
  }
  return lm_sign_of(x < 0.0) * lm_arc(a, false, false);
}
function lm_acos(x) {
  if (x != x) {
    return x;
  }
  return lm_arc(Math.abs(x), true, x < 0.0);
}
// 24 bits of x times 24 bits of 2/pi, the pieces `at` places from the point, added up: below 2^50.
function lm_pio2_piece(x0, x1, x2, at) {
  let q = x0 * lm_pi_t(at);
  if (at >= 1) {
    q = q + x1 * lm_pi_t(at - 1);
  }
  if (at >= 2) {
    q = q + x2 * lm_pi_t(at - 2);
  }
  return q;
}
// sin (way 0), cos (1) or tan (2) of n quarter turns and x + xl, |x| up to pi/4.
function lm_trig_near(x, xl, way, n) {
  const z = x * x;
  const q = (way + n) & 3;
  if (z < 0.000244140625) {
    if (way == 2 && (n & 1) == 0) {
      return x + (xl + (x * z) * (0.3333333333333333 + z * (0.13333333333333333 + z * (0.05396825396825397 + z * 0.021869488536155203))));
    }
    if (way != 2) {
      let y = 0.0;
      if ((q & 1) == 0) {
        y = x + (xl * (1.0 - 0.5 * z) + (x * z) * (-0.16666666666666666 + z * (0.008333333333333333 + z * -0.0001984126984126984)));
      } else {
        const half = 0.5 * z;
        const w = 1.0 - half;
        y = w + (((1.0 - w) - half) + ((z * z) * (0.041666666666666664 + z * (-0.001388888888888889 + z * 2.48015873015873e-05)) - x * xl));
      }
      if (q >= 2) {
        return -y;
      }
      return y;
    }
  }
  const minus = lm_hi(x) < 0;
  let a = x;
  let b = xl;
  if (minus) {
    a = -x;
    b = -xl;
  }
  // a = i/32 + t, by a number so large that its last place is 1/32; t = th + tl, th a multiple of 2^-33. The table
  // has sin and cos of i/32, each as 26 bits and the rest
  const g = a + 211106232532992.0;
  const i = lm_lo(g);
  const t = a - (g - 211106232532992.0);
  const th = (t + 786432.0) - 786432.0;
  const tl = t - th;
  const t2 = t * t;
  const st = (t * t2) * (-0.16666666666666666 + t2 * (0.008333333333333333 + t2 * -0.0001984126984126984));
  const ct = t2 * (-0.5 + t2 * (0.041666666666666664 + t2 * -0.001388888888888889));
  const sh = lm_trig_t(4 * i);
  const sl = lm_trig_t(4 * i + 1);
  const ch = lm_trig_t(4 * i + 2);
  const cl = lm_trig_t(4 * i + 3);
  const sin = sh + sl;
  const cos = ch + cl;
  let s = 0.0;
  let sr = 0.0;
  if (way == 2 || (q & 1) == 0) {
    const p = ch * th;
    s = sh + p;
    sr = ((sh - s) + p) + (sl + ((ch * tl + cl * t) + ((cos * st + sin * ct) + b * (cos - sin * t))));
    if (way != 2) {
      return lm_sign_of(minus != (q >= 2)) * (s + sr);
    }
  }
  const m = sh * th;
  const c = ch - m;
  const cr = ((ch - c) - m) + (cl - ((sh * tl + sl * t) + ((sin * st - cos * ct) + b * (sin + cos * t))));
  if (way != 2) {
    return lm_sign_of(q >= 2) * (c + cr);
  }
  if ((n & 1) == 0) {
    return lm_sign_of(minus) * lm_quotient(s, sr, c, cr);
  }
  // (next to 0 all of the sine may be in the second part)
  const s2 = s + sr;
  return lm_sign_of(!minus) * lm_quotient(c, cr, s2, (s - s2) + sr);
}
// sin, cos or tan of x from 2^21 on, less the nearest multiple of pi/2 by M. Payne and R. Hanek's way: only the bits of
// 2/pi that matter are used.
function lm_trig_far(x, way) {
  const a = Math.abs(x);
  const ha = lm_hi(a);
  // a = (x0 + x1 / 2^24 + x2 / 2^48) 2^e
  const e = (ha >> 20) - 1046;
  const z0 = lm_make(ha - (e << 20), lm_lo(a));
  const x0 = Math.floor(z0);
  const z1 = (z0 - x0) * 16777216.0;
  const x1 = Math.floor(z1);
  const x2 = (z1 - x1) * 16777216.0;
  // The pieces before `at` are whole multiples of 8 quarter turns
  let at = 0;
  while (e - 24 * (at + 1) >= 3) {
    at = at + 1;
  }
  const unit = lm_two(e - 24 * (at + 1));
  // Eight pieces as digits of 24 bits
  const small = 5.9604644775390625e-08;
  const q7 = lm_pio2_piece(x0, x1, x2, at + 7);
  const c7 = Math.floor(q7 * small);
  const q6 = lm_pio2_piece(x0, x1, x2, at + 6) + c7;
  const c6 = Math.floor(q6 * small);
  const q5 = lm_pio2_piece(x0, x1, x2, at + 5) + c6;
  const c5 = Math.floor(q5 * small);
  const q4 = lm_pio2_piece(x0, x1, x2, at + 4) + c5;
  const c4 = Math.floor(q4 * small);
  const q3 = lm_pio2_piece(x0, x1, x2, at + 3) + c4;
  const c3 = Math.floor(q3 * small);
  const q2 = lm_pio2_piece(x0, x1, x2, at + 2) + c3;
  const c2 = Math.floor(q2 * small);
  const q1 = lm_pio2_piece(x0, x1, x2, at + 1) + c2;
  const c1 = Math.floor(q1 * small);
  const q0 = lm_pio2_piece(x0, x1, x2, at) + c1;
  const w = q0 * unit;
  const t = (w - 8.0 * Math.floor(w * 0.125)) + ((q1 - c1 * 16777216.0) * unit) * small;
  const n = Math.floor(t + 0.5);
  const turns = lm_int(n) & 3;
  // What is left, from -1/2 to 1/2 quarter turns: f1 + p2 + p3 + p4, each exact
  const f1 = t - n;
  const s48 = (unit * small) * small;
  const p2 = ((q2 - c2 * 16777216.0) * 16777216.0 + (q3 - c3 * 16777216.0)) * (s48 * small);
  const s96 = (s48 * small) * small;
  const p3 = ((q4 - c4 * 16777216.0) * 16777216.0 + (q5 - c5 * 16777216.0)) * (s96 * small);
  const s144 = (s96 * small) * small;
  const p4 = ((q6 - c6 * 16777216.0) * 16777216.0 + (q7 - c7 * 16777216.0)) * (s144 * small);
  const g1 = p3 + p4;
  const g1l = (p3 - g1) + p4;
  const g2 = f1 + p2;
  const v2 = g2 - f1;
  const g2l = (f1 - (g2 - v2)) + (p2 - v2);
  const g3 = g2 + g1;
  const v3 = g3 - g2;
  const g3l = (g2 - (g3 - v3)) + (g1 - v3);
  const l0 = g3l + (g2l + g1l);
  const fh = g3 + l0;
  const fl = (g3 - fh) + l0;
  // Times pi/2
  const fa = lm_top(fh);
  const fb = fh - fa;
  const p = fh * 1.5707963267948966;
  const pl = (((fa * 1.5707963109016418 - p) + fa * 1.5893254712295857e-08) + fb * 1.5707963109016418) + fb * 1.5893254712295857e-08;
  const l = pl + (fh * 6.123233995736766e-17 + fl * 1.5707963267948966);
  const y = p + l;
  const yl = (p - y) + l;
  if (x < 0.0) {
    return lm_trig_near(-y, -yl, way, (4 - turns) & 3);
  }
  return lm_trig_near(y, yl, way, turns);
}
function lm_trig(x, way) {
  const size = lm_hi(x) & 0x7FFFFFFF;
  if (size >= 0x7FF00000) {
    return lm_make(0x7FF80000, 0);
  }
  if (size < 0x3E000000) {
    if (way == 1) {
      return 1.0;
    }
    return x;
  }
  if (size <= 0x3FE921FB) {
    return lm_trig_near(x, 0.0, way, 0);
  }
  if (size >= 0x41400000) {
    return lm_trig_far(x, way);
  }
  // x less n pi/2, in pieces whose products with n are exact: a, then b + bl, then c + cl
  const near = x * 0.6366197723675814 + 6755399441055744.0;
  const n = near - 6755399441055744.0;
  const a = x - n * 1.5707963267341256;
  const w = n * 6.077100506303966e-11;
  const b = a - w;
  const bv = a - b;
  const bl = (bv - w) + (a - (b + bv));
  const v = n * 2.0222662487111665e-21;
  const c = b - v;
  const cv = b - c;
  const cl = (cv - v) + (b - (c + cv));
  const l = (bl + cl) - n * 8.4784276603689e-32;
  if (Math.abs(c) < 1e-6) {
    // So much went that l is not small next to what is left
    const y = c + l;
    return lm_trig_near(y, (c - y) + l, way, lm_lo(near) & 3);
  }
  return lm_trig_near(c, l, way, lm_lo(near) & 3);
}
function lm_sin(x) {
  return lm_trig(x, 0);
}
function lm_cos(x) {
  return lm_trig(x, 1);
}
function lm_tan(x) {
  return lm_trig(x, 2);
}
function lm_cbrt(x) {
  if (x != x || x == 0.0 || lm_hi(Math.abs(x)) >= 0x7FF00000) {
    return x;
  }
  let a = Math.abs(x);
  let scale = lm_sign_of(x < 0.0);
  // Away from the ends of the range, where parts of a would be lost
  if (lm_hi(a) < 0x07B00000) {
    a = a * lm_two(300);
    scale = scale * lm_two(-100);
  }
  if (lm_hi(a) >= 0x7E000000) {
    a = a * lm_two(-300);
    scale = scale * lm_two(100);
  }
  // A third of the exponent, then a polynomial: 20 bits (its numbers are those of FreeBSD's s_cbrt.c)
  const g = lm_make(lm_int((lm_hi(a)) * 0.3333333333333333) + 715094163, 0);
  const r = (g * g) * (g / a);
  const g2 = g * ((1.87595182427177 + r * (-1.8849797954337717 + r * 1.6214297201053545)) + ((r * r) * r) * (-0.758397934778766 + r * 0.14599619288661245));
  const t = lm_make(lm_hi(g2) + ((lm_lo(g2) >> 31) & 1), 0);
  // Halley's step, with a / t^2 in two parts
  const s = t * t;
  const q = a / s;
  const qh = lm_top(q);
  const ql = q - qh;
  const sh = lm_top(s);
  const sl = s - sh;
  const rest = (((a - qh * sh) - qh * sl) - ql * sh) - ql * sl;
  return scale * (t + t * (((q - t) + rest / s) / ((t + t) + q)));
}
function lm_hypot(x, y) {
  let a = Math.abs(x);
  let b = Math.abs(y);
  if (lm_hi(a) >= 0x7FF00000 || lm_hi(b) >= 0x7FF00000) {
    if (a == lm_make(0x7FF00000, 0) || b == lm_make(0x7FF00000, 0)) {
      return lm_make(0x7FF00000, 0);
    }
    return a + b;
  }
  if (a < b) {
    const other = a;
    a = b;
    b = other;
  }
  if (b == 0.0 || (lm_hi(a) >> 20) - (lm_hi(b) >> 20) > 60) {
    return a + b;
  }
  let scale = 1.0;
  if (lm_hi(a) >= 0x5F300000) {
    a = a * lm_two(-600);
    b = b * lm_two(-600);
    scale = lm_two(600);
  }
  if (lm_hi(b) < 0x23D00000) {
    a = a * lm_two(600);
    b = b * lm_two(600);
    scale = lm_two(-600);
  }
  const ah = lm_top(a);
  const al = a - ah;
  const bh = lm_top(b);
  const bl = b - bh;
  const p = a * a;
  const pl = ((ah * ah - p) + (2.0 * ah) * al) + al * al;
  const q = b * b;
  const ql = ((bh * bh - q) + (2.0 * bh) * bl) + bl * bl;
  const s = p + q;
  const root = Math.sqrt(s);
  return scale * (root + lm_root_rest(s, ((p - s) + q) + (pl + ql), root));
}
// Math: end
