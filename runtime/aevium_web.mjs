// Aevium runtime for web scripts (`.avw` files): the browser side of `runtime/web.av`. The Aevium module
// wraps every DOM object in a class of its own (`Element`, `Event`, ...) and calls the small functions below
// with the wrapped handle. Kept free of Aevium-specific knowledge on purpose: each function does one browser
// operation.

import * as __av from "./aevium_rt.mjs";

const g = globalThis;

// A web script's top-level statements run when the page has loaded.
if (g.document && g.document.readyState === "loading") {
  await new Promise((resolve) => g.document.addEventListener("DOMContentLoaded", resolve, { once: true }));
}

// One Aevium object per DOM object, so `a == b` compares elements as the browser does.
const wrappers = new WeakMap();
export function cached(node) { return wrappers.get(node) ?? null; }
export function remember(node, wrapper) { wrappers.set(node, wrapper); }
export function isElement(v) { return v != null && typeof v === "object" && v.nodeType === 1; }
const list = (xs) => Array.from(xs ?? []);

export function document() { return g.document; }
export function find(root, selector) { return root.querySelector(selector) ?? null; }
export function findAll(root, selector) { return list(root.querySelectorAll(selector)); }
export function byId(id) { return g.document.getElementById(id) ?? null; }
export function createElement(tag) { return g.document.createElement(tag); }
export function getTitle() { return g.document.title; }
export function setTitle(t) { g.document.title = t; }
export function documentElement() { return g.document.documentElement; }
export function body() { return g.document.body; }
export function activeElement() { return g.document.activeElement ?? g.document.body; }

export function getProp(node, name) { return node[name]; }
export function getTextProp(node, name) { const v = node[name]; return v == null ? "" : String(v); }
export function getBoolProp(node, name) { return !!node[name]; }
export function getNumberProp(node, name) { const v = node[name]; return typeof v === "number" ? v : 0; }
export function setProp(node, name, value) { node[name] = value; }
export function tag(node) { return String(node.tagName ?? node.nodeName ?? "").toLowerCase(); }
export function attribute(node, name) { return node.getAttribute(name) ?? null; }
export function setAttribute(node, name, value) { node.setAttribute(name, value); }
export function removeAttribute(node, name) { node.removeAttribute(name); }
export function hasAttribute(node, name) { return node.hasAttribute(name); }
export function classAdd(node, name) { node.classList.add(name); }
export function classRemove(node, name) { node.classList.remove(name); }
export function classToggle(node, name) { return node.classList.toggle(name); }
export function classHas(node, name) { return node.classList.contains(name); }
export function computedStyle(node, pseudo) { return g.getComputedStyle(node, pseudo || null); }
export function computedGet(style, name) { return style.getPropertyValue(name) ?? ""; }
export function computedNames(style) { return Array.from(style); }
export function styleGet(node, name) { return node.style.getPropertyValue(name) ?? ""; }
export function styleSet(node, name, value, priority) { node.style.setProperty(name, value, priority); }
export function stylePriority(node, name) { return node.style.getPropertyPriority(name); }
export function styleNames(node) { return Array.from(node.style); }
export function styleRemove(node, name) { node.style.removeProperty(name); }
export function append(node, child) { node.append(child); }
export function prepend(node, child) { node.prepend(child); }
export function placeBefore(node, other) { if (!node.contains(other)) node.before(other); }
export function placeAfter(node, other) { if (!node.contains(other)) node.after(other); }
export function insertHtml(node, where, html) { node.insertAdjacentHTML(where, html); }
export function appendText(node, text) { node.append(text); }
export function remove(node) { node.remove(); }
export function closest(node, selector) { return node.closest(selector) ?? null; }
export function parent(node) { const p = node.parentElement; return p ?? null; }
export function children(node) { return list(node.children); }
export function focus(node) { node.focus(); }
export function scrollIntoView(node, block, inline, behavior) { node.scrollIntoView({ block, inline, behavior }); }
export function blur(node) { node.blur(); }
// Aevium counts characters, the browser UTF-16 units: an emoji is one of the first and two of the second.
export function fieldEnd(node, which) {
  const at = node[which];
  return typeof at === "number" ? [...node.value.slice(0, at)].length : -1;
}
function unitsAt(node, n) { return [...node.value].slice(0, Math.max(0, n)).join("").length; }
export function selectIn(node, start, end, direction) {
  if (typeof node.selectionStart !== "number") return;
  node.setSelectionRange(unitsAt(node, Math.min(start, end)), unitsAt(node, end), direction);
}
export function replaceIn(node, text, start, end, mode) {
  if (typeof node.selectionStart !== "number") return;
  if (start < 0) { node.setRangeText(text, node.selectionStart, node.selectionEnd, mode); return; }
  node.setRangeText(text, unitsAt(node, start), unitsAt(node, Math.max(start, end)), mode);
}
export function valueAsNumber(node) { const v = node.valueAsNumber; return typeof v === "number" ? v : NaN; }
export function stepBy(node, count) { if (count < 0) node.stepDown(-count); else node.stepUp(count); }
export function selectField(node) { if (node.select) { node.focus(); node.select(); } }
export function click(node) { node.click(); }
// What a browser may refuse, now or later
export function tryCall(node, name) { try { node[name]?.()?.catch?.(() => {}); } catch { /* (refused) */ } }
let awake = null;
export function keepAwake(on) {
  awake?.then((lock) => lock?.release());
  awake = on ? (g.navigator?.wakeLock?.request("screen").catch(() => null) ?? null) : null;
}
export function call(node, name) { return node[name]?.() ?? null; }
export function callWith(node, name, ...args) { return node[name](...args) ?? null; }
export function clone(node) { return node.cloneNode(true); }
export function templateFirst(id) { return g.document.getElementById(id)?.content?.firstElementChild ?? null; }

export function options(node) { return list(node.options); }
export function selectedOptions(node) { return list(node.selectedOptions ?? []); }
export function formOf(node) { return node.form ?? null; }
export function elements(node) { return list(node.elements); }
// The (name, value) pairs a form sends: `which` 0 the names, 1 the values (text only).
export function formEntries(node, which, by) {
  if (!(node instanceof g.HTMLFormElement)) return [];
  const out = [];
  for (const [k, v] of new g.FormData(node, by)) { if (typeof v === "string") out.push(which === 0 ? k : v); }
  return out;
}

export function requestSubmit(node, by) { if (node instanceof g.HTMLFormElement) node.requestSubmit(by); }
// Elements that are no fields are right
export function check(node, name) { return node[name]?.() ?? true; }
export function valid(state) { return state?.valid ?? true; }
export function fault(state, name) { return state?.[name] ?? false; }
export function setComplaint(node, message) { node.setCustomValidity?.(message); }
export function requestClose(node, value) {
  if (!(node instanceof g.HTMLDialogElement)) return;
  if (value == null) node.requestClose(); else node.requestClose(value);
}

export function eventElement(ev, name) { const e = ev[name]; return e instanceof g.Element ? e : null; }
// The browser calls `listener(event)`; Aevium code gets the event wrapped (`wrap`).
const listeners = new WeakMap();
export function on(target, name, handler, wrap, once = false, capture = false) {
  const listener = (ev) => {
    if (once) off(target, name, handler);
    if (name !== "message" || ownMessage(ev)) handler(wrap(ev));
  };
  let byName = listeners.get(target);
  if (!byName) listeners.set(target, (byName = new Map()));
  if (!byName.has(name)) byName.set(name, new Map());
  off(target, name, handler, capture);
  byName.get(name).set(handler, [...(byName.get(name).get(handler) ?? []), [listener, capture]]);
  target.addEventListener(name, listener, capture);
  // Files can be dropped where a page listens for `drop`
  if (name === "drop" && !dropReady.has(target)) {
    dropReady.add(target);
    const files = (ev) => { if (ev.dataTransfer?.types?.includes("Files")) ev.preventDefault(); };
    target.addEventListener("dragover", files);
    target.addEventListener("drop", files);
  }
}
const dropReady = new WeakSet();
export function eventName(ev) { return String(ev.animationName ?? ev.propertyName ?? ""); }
export function eventElapsed(ev) { return Number(ev.elapsedTime ?? 0); }
export function eventPointer(ev) { return String(ev.pointerType ?? "") || "mouse"; }
export function eventRelated(ev) { return isElement(ev.relatedTarget) ? ev.relatedTarget : null; }
// During `dragover` a browser does not show the data: what this page's own `dragstart` set is known here.
let dragText = "";
export function eventData(ev) {
  if (ev.type === "popstate") return typeof ev.state === "string" ? ev.state : "";
  if (g.CustomEvent && ev instanceof g.CustomEvent) return String(ev.detail ?? "");
  // Input and composition events carry their text; a drag inside the page what `setData` gave it
  if ("data" in ev) return typeof ev.data === "string" ? ev.data : "";
  if (ev.clipboardData) return ev.clipboardData.getData("text/plain");
  return ev.dataTransfer?.getData("text/plain") || dragText;
}
export function eventHtml(ev) { return ev.clipboardData?.getData("text/html") ?? ev.dataTransfer?.getData("text/html") ?? ""; }
// What a drag carries is then only this text, as in an app.
export function setEventData(ev, text) { dragText = text; ev.dataTransfer?.clearData(); ev.dataTransfer?.setData("text/plain", text); }
// `source`: the element it belongs to, or null.
export function popover(el, what, source) {
  // A browser refuses to show what is shown, and to hide what is not
  const open = popoverOpen(el);
  if (what === "hide" ? !open : what === "show" && open) return;
  if (source && what !== "hide") el[what + "Popover"]({ source }); else el[what + "Popover"]();
}
export function popoverOpen(el) { return el.hasAttribute("popover") && el.matches(":popover-open"); }
/** Opens the picker of a date, time or color field, or the list of a select. */
export function showPicker(el) {
  try { el.showPicker() } catch { /* (a browser opens it only for a click or a key) */ }
}

export function popoverAt(el, x, y) {
  popover(el, "show");
  const st = el.style;
  st.position = "fixed"; st.right = "auto"; st.bottom = "auto"; st.margin = "0"; st.left = `${x}px`; st.top = `${y}px`;
  const box = el.getBoundingClientRect(), w = g.innerWidth, h = g.innerHeight;
  if (x + box.width > w) st.left = `${Math.max(0, w - box.width)}px`;
  // No room below: above the point, as menus do
  if (y + box.height > h) st.top = `${Math.max(0, y >= box.height ? y - box.height : h - box.height)}px`;
}
export function capturePointer(el, on) {
  if (on) { if (mouseState.pointer >= 0) el.setPointerCapture(mouseState.pointer); }
  else if (el.hasPointerCapture(mouseState.pointer)) el.releasePointerCapture(mouseState.pointer);
}
export function eventFiles(ev) { return Array.from((ev.dataTransfer ?? ev.clipboardData)?.files ?? []); }
export function off(target, name, handler, only = null) {
  const byHandler = listeners.get(target)?.get(name);
  const had = byHandler?.get(handler);
  if (!had) return;
  const kept = [];
  for (const [listener, capture] of had) {
    if (only === null || capture === only) target.removeEventListener(name, listener, capture);
    else kept.push([listener, capture]);
  }
  if (kept.length) byHandler.set(handler, kept); else byHandler.delete(handler);
}
// A text node (the target of dragstart and dragend when text is dragged) gives its element, as in the app
// engine.
export function eventTarget(ev) { const t = ev.target?.nodeType === 3 ? ev.target.parentElement : ev.target; return isElement(t) ? t : null; }
export function eventText(ev, name) { const v = ev[name]; return v == null ? "" : String(v); }
export function eventNumber(ev, name) { const v = ev[name]; return typeof v === "number" ? v : 0; }
export function eventBool(ev, name) { return !!ev[name]; }
export function preventDefault(ev) { ev.preventDefault(); }
export function stop(ev) { ev.stopPropagation(); }

export function window() { return g; }
export function winNumber(name) { const v = g[name]; return typeof v === "number" ? v : 0; }
export function scrollTo(target, x, y, behavior) { target.scrollTo({ left: x, top: y, behavior }); }
// Several windows: a page of the app opens another; they talk with `postMessage`.
const opened = new Set();
// An address as the browser will read it, which drops spaces and tabs a pattern would trip over; null: not
// one.
function addressOf(url) { try { return new URL(String(url), g.location.href); } catch { return null; } }
export function winOpen(url) {
  // As in an app: only a page of the app; `javascript:` and other sites never
  const to = addressOf(url), here = g.location;
  if (!to || to.protocol !== here.protocol || to.host !== here.host || !to.pathname.endsWith(".avp")) throw new Error(`window.open: \`${url}\` is not a page of this app (an .avp file)`);
  to.pathname = to.pathname.replace(/\.avp$/, ".html");
  const w = g.open?.(to.href) ?? null;
  if (w) opened.add(w);
  return w;
}
// A message only from the app's own windows: the opener or one this page opened, showing a page of the same
// site; pages from files have no site to compare.
function ownMessage(ev) {
  const origin = g.location?.origin;
  return ev.source != null && (ev.source === g.opener || opened.has(ev.source)) && (!origin || origin === "null" || ev.origin === origin);
}
export function winOpener() { return g.opener ?? null; }
export function winClosed(w) { return !!w.closed; }
export function winPost(w, text) {
  const origin = g.location?.origin;
  try { w.postMessage(String(text), origin && origin !== "null" ? origin : "*"); } catch { /* (closed) */ }
}
export function winClose(w) { w.close?.(); }
export function alert(text) { g.alert?.(text); }
export function confirm(text) { return g.confirm ? !!g.confirm(text) : false; }
export function prompt(text, fallback) { return g.prompt ? (g.prompt(text, fallback) ?? null) : null; }
export function audioNew(src) { return g.Audio ? new g.Audio(src) : { src, play() {}, pause() {} }; }
// A browser may refuse to play before the user touched the page: that is not an error here.
export function audioPlay(a) { try { a.play()?.catch?.(() => {}); } catch {} }
// Not with the "noopener" feature: `open` then gives null whether or not it opened the tab; the new tab is
// cut from this page by hand instead.
export function openUrl(url) {
  // Such an address is code that would run as this page
  if (addressOf(url)?.protocol === "javascript:") return false;
  const w = g.open?.(url, "_blank");
  if (!w) return false;
  try { w.opener = null; } catch {}
  return true;
}
// A notification when the site may show them (the browser asks the user once).
export function notify(title, body) {
  const N = g.Notification;
  if (!N) return;
  if (N.permission === "granted") { new N(title, { body }); return; }
  if (N.permission !== "denied") N.requestPermission().then((p) => { if (p === "granted") new N(title, { body }); });
}
export function locationGet(name) { const v = g.location?.[name]; return v == null ? "" : String(v); }
export function locationSet(name, value) { g.location[name] = value; }
export function locationReload() { g.location.reload(); }

// `headers` comes as an array of (name, value) tuples: Aevium's `Tuple2` objects.
export async function fetch_(url, method, headers, body) {
  const init = { method };
  if (headers.length) init.headers = headers.map((h) => [h._0, h._1]);
  if (body != null) init.body = body;
  return await g.fetch(url, init);
}
export function responseNumber(r, name) { return r[name]; }
export function responseTextProp(r, name) { return String(r[name] ?? ""); }
export function responseOk(r) { return !!r.ok; }
export function responseHeader(r, name) { return r.headers?.get(name) ?? null; }
export async function responseText(r) { return await r.text(); }
export async function responseBytes(r) { return Array.from(r.bytes ? await r.bytes() : new Uint8Array(await r.arrayBuffer())); }

// The files of a file field (`input.files`), or none.
export function files(node) { return list(node.files); }
export async function fileText(f) { return await f.text(); }
export async function fileBytes(f) { return Array.from(new Uint8Array(await f.arrayBuffer())); }

function store() {
  try { return g.localStorage ?? null; } catch { return null; }
}
export function storageGet(key) { return store()?.getItem(key) ?? null; }
export function storageSet(key, value) { store()?.setItem(key, value); }
export function storageRemove(key) { store()?.removeItem(key); }
export function storageClear() { store()?.clear(); }

export function after(ms, f) { return g.setTimeout(() => f(), ms); }
export function every(ms, f) { return g.setInterval(() => f(), ms); }
export function stopTimer(id, repeating) { if (repeating) g.clearInterval(id); else g.clearTimeout(id); }

export function getContext(node, kind, options) { return node.getContext(kind || "2d", options ?? undefined); }
export function contextOptions(alpha, willReadFrequently, desynchronized, colorSpace) { return { alpha, willReadFrequently, desynchronized, colorSpace }; }
// WebGL 2 for `get_context("webgl2")` and `"webgl"`.
export function getGl(node) { return node.getContext("webgl2", { preserveDrawingBuffer: true, premultipliedAlpha: false }) ?? null; }
export function ctxCall(ctx, name, args) { return ctx[name](...args); }
export function ctxArc(ctx, x, y, r, from, to, counter) { ctx.arc(x, y, r, from, to, !!counter); }
export function ctxEllipse(ctx, x, y, rx, ry, turn, from, to, counter) { ctx.ellipse(x, y, rx, ry, turn, from, to, !!counter); }
export function ctxStop(grad, offset, color) { grad.addColorStop(offset, color); }
// Whether a picture has pixels to draw: an `<img>` has them once it is loaded.
function drawable(image) { return !!image && (image.complete === undefined || (image.complete && image.naturalWidth !== 0)); }
export function ctxPattern(ctx, image, repetition) { return drawable(image) ? ctx.createPattern(image, repetition) ?? null : null; }
export function patternMatrix(pattern, m) { pattern.setTransform(m.length ? new DOMMatrix(Array.from(m)) : undefined); }
export function ctxText(ctx, name, text, x, y, most) { if (most < 1e30) ctx[name](text, x, y, most); else ctx[name](text, x, y); }
export function ctxMeasure(ctx, text) {
  const m = ctx.measureText(text);
  return [m.width, m.actualBoundingBoxLeft, m.actualBoundingBoxRight, m.actualBoundingBoxAscent, m.actualBoundingBoxDescent, m.fontBoundingBoxAscent, m.fontBoundingBoxDescent, m.hangingBaseline, m.alphabeticBaseline, m.ideographicBaseline];
}
export function ctxImage(ctx, image, args) {
  if (!drawable(image)) return;
  // A width alone: the height that keeps the picture's proportions
  if (args.length === 3) args = [args[0], args[1], args[2], args[2] * (image.naturalHeight ?? image.height) / (image.naturalWidth ?? image.width)];
  ctx.drawImage(image, ...args);
}
// `fill` and `clip` with a path and a rule, `isPointInPath` and `isPointInStroke` with a path.
export function ctxShape(ctx, name, path, rule) { return path == null ? ctx[name](rule) : ctx[name](path, rule); }
export function ctxStroke(ctx, path) { if (path == null) ctx.stroke(); else ctx.stroke(path); }
export function ctxPointIn(ctx, path, x, y, rule) { return path == null ? ctx.isPointInPath(x, y, rule) : ctx.isPointInPath(path, x, y, rule); }
export function ctxPointOn(ctx, path, x, y) { return path == null ? ctx.isPointInStroke(x, y) : ctx.isPointInStroke(path, x, y); }
export function ctxFocus(ctx, path, node) { if (path == null) ctx.drawFocusIfNeeded(node); else ctx.drawFocusIfNeeded(path, node); }
export function ctxRound(ctx, x, y, w, h, radii) { ctx.roundRect(x, y, w, h, typeof radii === "number" ? radii : Array.from(radii)); }
export function newPath(from) { return from == null ? new Path2D() : new Path2D(from); }
export function pathAdd(path, other, m) { path.addPath(other, m.length ? new DOMMatrix(Array.from(m)) : undefined); }
export function ctxPut(ctx, data, x, y, dx, dy, dw, dh) { ctx.putImageData(data, x, y, dx, dy, dw, dh); }
export function canvasUrl(node, type, quality) { return node.toDataURL(type || undefined, quality < 0 ? undefined : quality); }

// The Aevium side (`WebGLDriver` in runtime/web.av) names WebGL's objects by numbers, as OpenGL does:
// `gl_objects[n]` (0 is none).
const glObjects = [null];
const glFree = [];
function glPut(o) {
  if (o == null) return 0;
  const n = glFree.length ? glFree.pop() : glObjects.length;
  glObjects[n] = o;
  return n;
}
const glObj = (n) => (n > 0 ? glObjects[n] ?? null : null);
const GL_DELETE = [null, "deleteBuffer", "deleteVertexArray", "deleteTexture", "deleteFramebuffer", "deleteRenderbuffer", "deleteProgram", "deleteShader"];
const GL_CREATE = [null, "createBuffer", "createVertexArray", "createTexture", "createFramebuffer", "createRenderbuffer", "createProgram"];
// Kinds of array: "f" f32, "b" u8, "s" u16, "i" u32, "n" i32.
function glTyped(data, kind) {
  switch (kind) {
    case "b": return new Uint8Array(data);
    case "s": return new Uint16Array(data);
    case "i": return new Uint32Array(data);
    case "n": return new Int32Array(data);
    default: return new Float32Array(data);
  }
}
export function glCall(gl, name, args) { gl[name](...args); }
export function glString(gl, name) { const v = gl.getParameter(name); return v == null ? "" : String(v); }
export function glInteger(gl, name) {
  const v = gl.getParameter(name);
  if (typeof v === "number") return Math.trunc(v);
  if (typeof v === "boolean") return v ? 1 : 0;
  if (v && typeof v.length === "number" && typeof v[0] === "number") return Math.trunc(v[0]);
  return 0;
}
export function glError(gl) { return gl.getError(); }
export function glSize(gl, which) { return which === 0 ? gl.drawingBufferWidth : gl.drawingBufferHeight; }
export function glResize(gl, w, h) { gl.canvas.width = w; gl.canvas.height = h; }
export function glCreate(gl, kind, detail) { return glPut(kind === 7 ? gl.createShader(detail) : gl[GL_CREATE[kind]]()); }
export function glDelete(gl, kind, n) {
  const o = glObj(n);
  if (o == null) return;
  gl[GL_DELETE[kind]](o);
  glObjects[n] = null;
  glFree.push(n);
}
// Calls whose arguments at the places `at` are objects.
export function glCallObj(gl, name, args, at) {
  const a = args.slice();
  for (const i of at) a[i] = glObj(a[i]);
  return gl[name](...a);
}
export function glBufferData(gl, target, data, kind, usage) { gl.bufferData(target, glTyped(data, kind), usage); }
export function glBufferSub(gl, target, offset, data, kind) { gl.bufferSubData(target, offset, glTyped(data, kind)); }
export function glShaderSource(gl, n, source) { gl.shaderSource(glObj(n), source); }
export function glShaderParameter(gl, n, name) { const v = gl.getShaderParameter(glObj(n), name); return typeof v === "number" ? v : (v ? 1 : 0); }
export function glShaderLog(gl, n) { return gl.getShaderInfoLog(glObj(n)) ?? ""; }
export function glProgramParameter(gl, n, name) { const v = gl.getProgramParameter(glObj(n), name); return typeof v === "number" ? v : (v ? 1 : 0); }
export function glProgramLog(gl, n) { return gl.getProgramInfoLog(glObj(n)) ?? ""; }
export function glAttrib(gl, n, name, index) {
  if (index >= 0) { gl.bindAttribLocation(glObj(n), index, name); return index; }
  return gl.getAttribLocation(glObj(n), name);
}
export function glUniformLocation(gl, n, name) {
  const p = glObj(n);
  if (p == null) return -1;
  const known = (p.__av_uniforms ??= new Map());
  if (!known.has(name)) { const u = gl.getUniformLocation(p, name); known.set(name, u == null ? -1 : glPut(u)); }
  return known.get(name);
}
export function glBlockIndex(gl, n, name) { return gl.getUniformBlockIndex(glObj(n), name); }
export function glUniform(gl, name, at, values) { gl[name](glObj(at), ...values); }
export function glUniformV(gl, name, at, data, kind) { gl[name](glObj(at), glTyped(data, kind)); }
export function glUniformMatrix(gl, name, at, data) { gl[name](glObj(at), false, new Float32Array(data)); }
export function glTexImage(gl, target, level, internal, w, h, depth, format, type, data, kind) {
  const pixels = data.length ? glTyped(data, kind) : null;
  if (depth < 0) gl.texImage2D(target, level, internal, w, h, 0, format, type, pixels);
  else gl.texImage3D(target, level, internal, w, h, depth, 0, format, type, pixels);
}
export function glTexSubImage(gl, target, level, x, y, w, h, format, type, data) { gl.texSubImage2D(target, level, x, y, w, h, format, type, new Uint8Array(data)); }
export function glReadPixels(gl, x, y, w, h) {
  const out = new Uint8Array(Math.max(0, w * h * 4));
  gl.readPixels(x, y, w, h, gl.RGBA, gl.UNSIGNED_BYTE, out);
  return Array.from(out);
}

// The browser's WebGPU behind `webgpu.Backend` (runtime/web.av): objects are numbers (places in `gpuObjs`);
// descriptors are the Aevium objects themselves.
const gpuObjs = [null];
let gpuAdapter = null;
let gpuDevice = null;
let gpuErrors = [];
function gpuPut(o) { gpuObjs.push(o); return gpuObjs.length - 1; }
function gpuGet(id) {
  const o = gpuObjs[id];
  if (o == null) throw new Error(`gpu: no WebGPU object ${id}`);
  return o;
}
export function webgpuAvailable() { return typeof navigator !== "undefined" && !!navigator.gpu; }
export async function webgpuAdapter(power) {
  gpuAdapter = await navigator.gpu.requestAdapter({ powerPreference: power });
  if (!gpuAdapter) throw new Error("gpu: this browser has WebGPU but gives no adapter");
}
export function webgpuInfo() {
  const i = gpuAdapter?.info ?? {};
  return [String(i.vendor ?? ""), String(i.architecture ?? ""), String(i.device ?? ""), String(i.description ?? "")];
}
export async function webgpuDevice() {
  gpuDevice = await gpuAdapter.requestDevice();
  gpuDevice.addEventListener?.("uncapturederror", (e) => { gpuErrors.push(e.error.message); console.error("gpu:", e.error.message); });
}
export function webgpuErrors() { const e = gpuErrors.join("\n"); gpuErrors = []; return e; }
export function webgpuPreferredFormat() { return navigator.gpu.getPreferredCanvasFormat(); }
export function webgpuBuffer(size, usage, mapped) {
  return gpuPut(gpuDevice.createBuffer({ size: Math.ceil(size / 4) * 4, usage, mappedAtCreation: !!mapped }));
}
const gpuArrays = { f: Float32Array, b: Uint8Array, u: Uint32Array, i: Int32Array };
export function webgpuWrite(id, offset, data, kind) {
  let bytes = gpuArrays[kind].from(data);
  if (bytes.byteLength % 4 !== 0) { const padded = new Uint8Array(Math.ceil(bytes.byteLength / 4) * 4); padded.set(new Uint8Array(bytes.buffer)); bytes = padded; }
  gpuDevice.queue.writeBuffer(gpuGet(id), offset, bytes);
}
export async function webgpuMap(id, mode, offset, size) { await gpuGet(id).mapAsync(mode, offset, size); }
export function webgpuMapped(id, offset, size, kind) {
  const r = gpuGet(id).getMappedRange(offset, size);
  return Array.from(new gpuArrays[kind](r.slice(0)));
}
export function webgpuUnmap(id) { gpuGet(id).unmap(); }
export function webgpuDestroy(id) { const o = gpuObjs[id]; if (o && o.destroy) o.destroy(); gpuObjs[id] = null; }
export function webgpuTexture(d) {
  return gpuPut(gpuDevice.createTexture({ size: [d.width, d.height], format: d.format, usage: d.usage, mipLevelCount: d.mipLevelCount, label: d.label }));
}
export function webgpuWriteTexture(id, level, x, y, w, h, data, offset, bpr) {
  gpuDevice.queue.writeTexture({ texture: gpuGet(id), mipLevel: level, origin: [x, y] }, Uint8Array.from(data), { offset, bytesPerRow: bpr }, [w, h]);
}
// The texture of a canvas changes each frame: it and its view keep their numbers.
const gpuCanvasViews = new Map();
export function webgpuView(id) {
  const view = gpuGet(id).createView();
  const known = gpuCanvasViews.get(id);
  if (known !== undefined) { gpuObjs[known] = view; return known; }
  return gpuPut(view);
}
export function webgpuSampler(d) {
  return gpuPut(gpuDevice.createSampler({
    addressModeU: d.addressModeU, addressModeV: d.addressModeV, addressModeW: d.addressModeW,
    magFilter: d.magFilter, minFilter: d.minFilter, mipmapFilter: d.mipmapFilter, lodMinClamp: d.lodMinClamp, lodMaxClamp: d.lodMaxClamp,
  }));
}
export function webgpuModule(d) { return gpuPut(gpuDevice.createShaderModule({ code: d.code, label: d.label })); }
export async function webgpuMessages(id) {
  const info = await gpuGet(id).getCompilationInfo();
  return info.messages.map((m) => `${m.type} ${m.lineNum}:${m.linePos}: ${m.message}`).join("\n");
}
function gpuBlend(c) { return { operation: c.operation, srcFactor: c.srcFactor, dstFactor: c.dstFactor }; }
export function webgpuRenderPipeline(d) {
  const f = d.fragment;
  const ds = d.depthStencil;
  return gpuPut(gpuDevice.createRenderPipeline({
    layout: "auto",
    label: d.label,
    vertex: {
      module: gpuGet(d.vertex.module.id), entryPoint: d.vertex.entryPoint,
      buffers: d.vertex.buffers.map((b) => ({ arrayStride: b.arrayStride, stepMode: b.stepMode, attributes: b.attributes.map((a) => ({ format: a.format, offset: a.offset, shaderLocation: a.shaderLocation })) })),
    },
    fragment: f == null ? undefined : {
      module: gpuGet(f.module.id), entryPoint: f.entryPoint,
      targets: f.targets.map((t) => ({ format: t.format, writeMask: t.writeMask, blend: t.blend == null ? undefined : { color: gpuBlend(t.blend.color), alpha: gpuBlend(t.blend.alpha) } })),
    },
    primitive: { topology: d.primitive.topology, frontFace: d.primitive.frontFace, cullMode: d.primitive.cullMode, stripIndexFormat: d.primitive.stripIndexFormat || undefined },
    depthStencil: ds == null ? undefined : { format: ds.format, depthWriteEnabled: ds.depthWriteEnabled, depthCompare: ds.depthCompare },
  }));
}
export function webgpuComputePipeline(d) {
  return gpuPut(gpuDevice.createComputePipeline({ layout: "auto", label: d.label, compute: { module: gpuGet(d.compute.module.id), entryPoint: d.compute.entryPoint } }));
}
export function webgpuLayout(pipeline, index) { return gpuPut(gpuGet(pipeline).getBindGroupLayout(index)); }
// kinds: 1 a buffer, 2 a sampler, 3 a texture view; size -1: to the end.
export function webgpuBindGroup(layout, bindings, kinds, ids, offsets, sizes) {
  const entries = bindings.map((b, i) => ({
    binding: b,
    resource: kinds[i] === 1 ? { buffer: gpuGet(ids[i]), offset: offsets[i], size: sizes[i] < 0 ? undefined : sizes[i] } : gpuGet(ids[i]),
  }));
  return gpuPut(gpuDevice.createBindGroup({ layout: gpuGet(layout), entries }));
}
// The commands of `webgpu.Command` (their numbers are those of internal.webgpu's CMD_...).
export function webgpuSubmit(commands) {
  const enc = gpuDevice.createCommandEncoder();
  let pass = null;
  for (const c of commands) {
    const a = c.a;
    switch (c.op) {
      case 1: {
        const p = c.pass;
        const d = p.depthStencilAttachment;
        pass = enc.beginRenderPass({
          colorAttachments: p.colorAttachments.map((ca) => ({ view: gpuGet(ca.view.id), clearValue: { r: ca.clearValue.r, g: ca.clearValue.g, b: ca.clearValue.b, a: ca.clearValue.a }, loadOp: ca.loadOp, storeOp: ca.storeOp })),
          depthStencilAttachment: d == null ? undefined : { view: gpuGet(d.view.id), depthClearValue: d.depthClearValue, depthLoadOp: d.depthLoadOp, depthStoreOp: d.depthStoreOp },
        });
        break;
      }
      case 2: pass = enc.beginComputePass(); break;
      case 3: pass.end(); pass = null; break;
      case 4: pass.setPipeline(gpuGet(a[0])); break;
      case 5: pass.setBindGroup(a[0], gpuGet(a[1])); break;
      case 6: pass.setVertexBuffer(a[0], gpuGet(a[1]), a[2]); break;
      case 7: pass.setIndexBuffer(gpuGet(a[0]), c.text, a[1]); break;
      case 8: pass.draw(a[0], a[1], a[2], a[3]); break;
      case 9: pass.drawIndexed(a[0], a[1], a[2], a[3], a[4]); break;
      case 10: pass.setViewport(...c.nums); break;
      case 11: pass.setScissorRect(a[0], a[1], a[2], a[3]); break;
      case 12: pass.dispatchWorkgroups(a[0], a[1], a[2]); break;
      case 13: enc.copyBufferToBuffer(gpuGet(a[0]), a[1], gpuGet(a[2]), a[3], a[4]); break;
      case 14: enc.copyBufferToTexture({ buffer: gpuGet(a[0]), offset: a[1], bytesPerRow: a[2] }, { texture: gpuGet(a[3]), mipLevel: a[4], origin: [a[5], a[6]] }, [a[7], a[8]]); break;
      case 15: enc.copyTextureToBuffer({ texture: gpuGet(a[0]), mipLevel: a[1], origin: [a[2], a[3]] }, { buffer: gpuGet(a[4]), offset: a[5], bytesPerRow: a[6] }, [a[7], a[8]]); break;
    }
  }
  gpuDevice.queue.submit([enc.finish()]);
}
export async function webgpuDone() { await gpuDevice.queue.onSubmittedWorkDone(); }
// A canvas's WebGPU context: `configure` with the device; its texture of this frame keeps one number (and so
// does its view).
export function getWebgpu(node) { return node.getContext("webgpu") ?? null; }
export function webgpuConfigure(ctx, format, alpha) {
  ctx.configure({ device: gpuDevice, format, alphaMode: alpha, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC });
  if (ctx.__avTexture === undefined) { ctx.__avTexture = gpuPut(null); gpuCanvasViews.set(ctx.__avTexture, gpuPut(null)); }
  return ctx.__avTexture;
}
export function webgpuCurrentTexture(ctx) {
  const t = ctx.getCurrentTexture();
  gpuObjs[ctx.__avTexture] = t;
  return [ctx.__avTexture, t.width, t.height];
}

export function requestFrame(f) { return g.requestAnimationFrame((t) => f(t)); }
export function cancelFrame(id) { g.cancelAnimationFrame(id); }
// The keys held now, as `keys.down` asks: a single character in small letters, other names as they are; all
// let go when the window loses the keyboard.
const held = new Set();
const keyId = (k) => ([...k].length === 1 ? k.toLowerCase() : k);
const mouseState = { x: 0, y: 0, buttons: 0, pointer: -1 };
if (g.addEventListener) {
  g.addEventListener("keydown", (e) => held.add(keyId(e.key)));
  g.addEventListener("keyup", (e) => held.delete(keyId(e.key)));
  g.addEventListener("blur", () => held.clear());
  g.addEventListener("dragend", () => { dragText = ""; });
  g.addEventListener("pointerdown", (e) => { mouseState.pointer = e.pointerId; }, true);
  for (const name of ["mousemove", "mousedown", "mouseup"]) {
    g.addEventListener(name, (e) => { mouseState.x = e.clientX; mouseState.y = e.clientY; mouseState.buttons = e.buttons; });
  }
}
export function keyDown(k) { return held.has(keyId(k)); }
export function mouseNumber(name) { return mouseState[name] ?? 0; }

// The standard layout of the Gamepad API: buttons 0 to 15, axes 0 to 3.
const padOf = (i) => { const all = g.navigator && g.navigator.getGamepads ? g.navigator.getGamepads() : []; const p = all[i]; return p && p.connected ? p : null; };
// The number of slots in use: one more than the last connected pad.
export function padCount() {
  const all = g.navigator && g.navigator.getGamepads ? g.navigator.getGamepads() : [];
  let n = 0;
  for (let i = 0; i < all.length; i++) { if (all[i] && all[i].connected) n = i + 1; }
  return n;
}
export function padConnected(i) { return padOf(i) !== null; }
export function padButton(i, b) { const p = padOf(i); return p !== null && !!p.buttons[b] && p.buttons[b].pressed; }
// Axis 0 to 3: the sticks, 4 and 5: the triggers (buttons 6 and 7); a small dead zone.
export function padAxis(i, a) {
  const p = padOf(i);
  if (p === null) return 0;
  if (a >= 4) return p.buttons[a + 2] ? p.buttons[a + 2].value : 0;
  const v = Math.max(-1, Math.min(1, p.axes[a] ?? 0));
  return Math.abs(v) < 0.15 ? 0 : v;
}
export function padVibrate(i, low, high) {
  const p = padOf(i);
  const a = p && (p.vibrationActuator || (p.hapticActuators && p.hapticActuators[0]));
  if (a && a.playEffect) a.playEffect("dual-rumble", { duration: 200, strongMagnitude: low, weakMagnitude: high }).catch(() => {});
}

// Aevium values show the way `print` shows them; elements show as the browser shows them.
function shown(v) {
  if (v != null && typeof v === "object" && v.constructor && typeof v.constructor.__type === "string") {
    return "handle" in v && v.handle != null && typeof v.handle === "object" ? v.handle : __av.dstr(v);
  }
  return v;
}
export function log(level, values) { (console[level] ?? console.log)(...values.map(shown)); }

// The selection of the page's text (`window.getSelection()`).
export function selText() { return String(g.getSelection?.()?.toString?.() ?? ""); }
export function selClear() { g.getSelection?.()?.removeAllRanges?.(); }
export function selAll(node) { g.getSelection?.()?.selectAllChildren?.(node); }
export function selBool(name) { return !!g.getSelection?.()?.[name]; }
export function selNumber(name) { const v = g.getSelection?.()?.[name]; return typeof v === "number" ? v : 0; }
// A place of the selection as an app sees it, as in the engine: an element and a character of its
// textContent.
function selCharsBefore(el, node, offset) { const r = g.document.createRange(); r.setStart(el, 0); r.setEnd(node, offset); return [...r.toString()].length; }
export function selOffset(which) {
  const s = g.getSelection?.(); const n = s?.[which + "Node"];
  if (n == null) return 0;
  const el = n.nodeType === 1 ? n : n.parentElement;
  return el == null ? 0 : selCharsBefore(el, n, s[which + "Offset"]);
}
function selPlace(el, at) {
  const w = g.document.createTreeWalker(el, 4);
  for (let n = w.nextNode(); n != null; n = w.nextNode()) {
    const cs = [...n.data];
    if (at <= cs.length) return [n, cs.slice(0, at).join("").length];
    at -= cs.length;
  }
  return [el, el.childNodes.length];
}
export function selSet(a, ao, f, fo) { const p = selPlace(a, ao); const q = selPlace(f, fo); g.getSelection?.()?.setBaseAndExtent?.(p[0], p[1], q[0], q[1]); }
export function execCommand(command, showUi, value) { return !!g.document.execCommand?.(command, showUi, value); }
export function queryCommandState(command) { return !!g.document.queryCommandState?.(command); }
export function queryCommandValue(command) { return String(g.document.queryCommandValue?.(command) ?? ""); }
export function queryCommandEnabled(command) { return !!g.document.queryCommandEnabled?.(command); }
export function queryCommandSupported(command) { return !!g.document.queryCommandSupported?.(command); }
export function selNode(name) { const n = g.getSelection?.()?.[name]; if (n == null) return null; return n.nodeType === 1 ? n : (n.parentElement ?? null); }
export function textRange(a, ao, f, fo) { const p = selPlace(a, ao); const q = selPlace(f, fo); return new g.StaticRange({ startContainer: p[0], startOffset: p[1], endContainer: q[0], endOffset: q[1] }); }
export function newHighlight() { return new g.Highlight(); }
export function pageHighlights() { return g.CSS.highlights; }

export function rects(node) { return Array.from(node.getClientRects(), (r) => [r.left, r.top, r.width, r.height]); }
export function matches(node, selector) { return node.matches(selector); }
export function contains(node, other) { return node.contains(other); }
export function replaceWith(node, other) { if (node !== other && !other.contains(node)) node.replaceWith(other); }
export function fromPoint(x, y) { return g.document.elementFromPoint(x, y) ?? null; }
export function allFromPoint(x, y) { return list(g.document.elementsFromPoint(x, y)); }
export function dispatch(target, kind, data) { return target.dispatchEvent(new g.CustomEvent(String(kind), { detail: String(data), bubbles: true, cancelable: true })); }
export function microtask(action) { g.queueMicrotask(() => action()); }
export function scrollBy(target, x, y, behavior) { target.scrollBy({ left: x, top: y, behavior }); }
export function matchMedia(query) { return g.matchMedia(query); }

export function newUrl(url, base) { return base === "" ? new g.URL(url) : new g.URL(url, base); }
export function newParams(query) { return new g.URLSearchParams(query); }
export function paramsGet(p, name) { return p.get(name); }
export function paramsAll(p, name) { return p.getAll(name); }
export function paramsHas(p, name) { return p.has(name); }
export function paramsList(p, which) { return Array.from(p, (e) => e[which]); }
export function paramsAppend(p, name, value) { p.append(name, value); }
export function paramsSet(p, name, value) { p.set(name, value); }
export function paramsDelete(p, name) { p.delete(name); }
export function paramsText(p) { return p.toString(); }
export function historyLength() { return g.history.length; }
export function historyState() { return typeof g.history.state === "string" ? g.history.state : ""; }
export function historyPush(state, url) { g.history.pushState(state, "", url === "" ? g.location.href : url); }
export function historyReplace(state, url) { g.history.replaceState(state, "", url === "" ? g.location.href : url); }
export function historyGo(delta) { if (delta !== 0) g.history.go(delta); }
export function navigatorText(name) { return String(g.navigator?.[name] ?? ""); }
export function navigatorLanguages() { return Array.from(g.navigator?.languages ?? []); }
export function navigatorOnline() { return g.navigator?.onLine !== false; }
export async function clipboardRead() { try { return await g.navigator.clipboard.readText(); } catch { return ""; } }
export async function clipboardPicture() {
  try {
    for (const item of await g.navigator.clipboard.read()) {
      if (item.types.includes("image/png")) return await fileBytes(await item.getType("image/png"));
    }
  } catch { /* the browser said no */ }
  return [];
}
export function clipboardWritePicture(png) {
  const blob = new Blob([Uint8Array.from(png)], { type: "image/png" });
  g.navigator?.clipboard?.write?.([new ClipboardItem({ "image/png": blob })])?.catch(() => {});
}
export function clipboardWrite(text) { g.navigator?.clipboard?.writeText(text)?.catch(() => {}); }

export function observe(observer, node) { observer.observe(node); }
export function unobserve(observer, node) { observer.unobserve(node); }
export function resizeObserver(callback) {
  return new g.ResizeObserver((entries) => callback(entries.map((e) => {
    const box = e.borderBoxSize?.[0];
    return { target: e.target, width: e.contentRect.width, height: e.contentRect.height, borderWidth: box ? box.inlineSize : e.target.offsetWidth, borderHeight: box ? box.blockSize : e.target.offsetHeight };
  })));
}
export function intersectionObserver(callback, threshold, margin, root) {
  return new g.IntersectionObserver((entries) => callback(entries.map((e) => {
    const r = e.boundingClientRect;
    return { target: e.target, isIntersecting: e.isIntersecting, intersectionRatio: e.intersectionRatio, rect: [r.left, r.top, r.width, r.height] };
  })), { root, rootMargin: `${margin}px`, threshold: threshold.length ? Array.from(threshold) : [0] });
}
const changes = (records) => records.map((r) => ({ kind: r.type, target: r.target, attributeName: r.attributeName ?? "", oldValue: r.oldValue ?? null, addedNodes: list(r.addedNodes).filter(isElement), removedNodes: list(r.removedNodes).filter(isElement) }));
export function mutationObserver(callback) { return new g.MutationObserver((records) => callback(changes(records))); }
export function takeRecords(observer) { return changes(observer.takeRecords()); }
export function observeMutations(observer, node, childList, attributes, subtree, filter) {
  const options = { childList, attributes: attributes || filter.length > 0, subtree };
  if (filter.length > 0) options.attributeFilter = Array.from(filter);
  if (attributes || filter.length > 0) options.attributeOldValue = true;
  observer.observe(node, options);
}

const animated = new WeakSet();
// A keyframe from its declarations: the browser's own CSS parser reads them, nothing is run
function keyframe(text) {
  const style = g.document.createElement("div").style;
  style.cssText = String(text);
  const frame = {};
  for (const name of Array.from(style)) {
    const key = name.startsWith("--") ? name : name === "float" ? "cssFloat" : name === "offset" ? "cssOffset" : name.replace(/^-/, "").replace(/-([a-z])/g, (_, c) => c.toUpperCase());
    frame[key] = style.getPropertyValue(name);
  }
  const at = /(?:^|;)\s*offset\s*:\s*([a-z-]+\s+)?([0-9.]+)/.exec(String(text));
  if (at) frame.offset = at[1] ? { rangeName: at[1].trim(), offset: g.CSS.percent(Number(at[2])) } : Math.max(0, Math.min(1, Number(at[2])));
  return frame;
}
export function animate(node, frames, ms, delay, easing, iterations, direction, fill, timeline, rangeStart, rangeEnd, pseudoElement) {
  if (frames.length === 0 || frames.length > 1000) throw new Error("`animate`: give it 1 to 1000 keyframes");
  const options = { duration: timeline && ms < 0 ? "auto" : Math.max(0, ms), delay, easing, iterations: Math.max(0, iterations), direction, fill };
  if (timeline) Object.assign(options, { timeline, rangeStart, rangeEnd });
  if (pseudoElement) options.pseudoElement = pseudoElement;
  const a = node.animate(Array.from(frames, keyframe), options);
  animated.add(a);
  return a;
}
export function animations(node) { return (node ?? g.document).getAnimations().filter((a) => animated.has(a)); }
export function animationTarget(a) { return a.effect.target; }
export function animationTimeline(a) { return a.timeline ?? null; }
export function nodeBox(node) {
  const r = node.getBoundingClientRect ? node.getBoundingClientRect() : { left: 0, top: 0, width: 0, height: 0 };
  return [r.left + (g.scrollX ?? 0), r.top + (g.scrollY ?? 0), r.width, r.height];
}
const numbers = new WeakMap();
let numbered = 0;
export function nodeNumber(node) { if (!numbers.has(node)) numbers.set(node, ++numbered); return numbers.get(node); }
export function childNodes(node) { return Array.from(node.childNodes ?? []).filter((n) => n.nodeType === 1 || n.nodeType === 3); }

export function items(node, name) { return list(node[name] ?? []); }
export function focusOn(node, preventScroll) { node.focus?.({ preventScroll }); }
export function dateMs(node) { const d = node.valueAsDate; return d == null ? NaN : d.getTime(); }
export function setDateMs(node, ms) { node.valueAsDate = Number.isNaN(ms) ? null : new Date(ms); }
export function svgBox(node) { const b = node.getBBox(); return [b.x, b.y, b.width, b.height]; }
export function svgPoint(node, at) { const p = node.getPointAtLength(at); return [p.x, p.y]; }
export function canvasBytes(node, type, quality) { return Array.from(atob(canvasUrl(node, type, quality).split(",")[1] ?? ""), (c) => c.charCodeAt(0)); }
export function imageData(w, h) { return new ImageData(w, h); }
export function pixelsOf(d) { return Array.from(d.data); }
export function pixelsInto(d, data) { d.data.set(data); return d; }
export function newRange() { return g.document.createRange(); }
export function rangeAtPoint(x, y) {
  const p = g.document.caretPositionFromPoint?.(x, y);
  if (!p) return g.document.caretRangeFromPoint?.(x, y) ?? null;
  const r = g.document.createRange();
  r.setStart(p.offsetNode, p.offset);
  return r;
}
export function rangeSet(r, end, el, at) { const p = selPlace(el, at); if (end) r.setEnd(p[0], p[1]); else r.setStart(p[0], p[1]); }
export function rangeElement(n) { return n.nodeType === 1 ? n : (n.parentElement ?? g.document.documentElement); }
export function rangeOffset(r, end) { const n = end ? r.endContainer : r.startContainer; return selCharsBefore(rangeElement(n), n, end ? r.endOffset : r.startOffset); }
export function selRange(i) { return g.getSelection().getRangeAt(i); }
export function selAdd(r) { g.getSelection().addRange(r); }
export function selRemove(r) { g.getSelection().removeRange(r); }
export function selToEnd(start) { const s = g.getSelection(); if (start) s.collapseToStart(); else s.collapseToEnd(); }
export function selExtend(el, at) { const p = selPlace(el, at); g.getSelection().extend(p[0], p[1]); }
export function selContains(el, partly) { return g.getSelection().containsNode(el, partly); }
export function rangeHtml(r) { const d = g.document.createElement("div"); d.append(r.cloneContents()); return d.innerHTML; }
export function rangeAround(r, el) { el.replaceChildren(r.extractContents()); r.insertNode(el); r.selectNode(el); }
export function rangeRects(r) { return Array.from(r.getClientRects(), (b) => [b.left, b.top, b.width, b.height]); }
export function rangeRect(r) { const b = r.getBoundingClientRect(); return [b.left, b.top, b.width, b.height]; }
export function scrollTimeline(source, axis) { return new g.ScrollTimeline({ source: source ?? g.document.scrollingElement, axis }); }
export function viewTimeline(subject, axis, inset) { return new g.ViewTimeline({ subject, axis, inset }); }
export function timelineSource(t) { return t.source === g.document.scrollingElement ? null : t.source; }
// A time or a length as a number, in its own unit; null when there is none
export function unitNumber(o, name) { const v = o[name]; return v === null || v === undefined ? null : typeof v === "object" ? v.value : v; }
export function startViewTransition(change, types) {
  const t = g.document.startViewTransition(types.length > 0 ? { update: change, types: Array.from(types) } : change);
  // (one that is skipped never gets ready: no error of the page)
  t.ready.catch(() => {});
  return t;
}
export function activeViewTransition() { return g.document.activeViewTransition ?? null; }
export function transitionTypes(t) { return Array.from(t.types ?? []); }
export function onTransition(t, event, action) { t[event].then(action, () => {}); }
export function madeEvent(kind) { return new g.Event(kind); }
export function setAnimationTime(a, value) { a.currentTime = a.timeline instanceof g.ScrollTimeline ? g.CSS.percent(value) : value; }
