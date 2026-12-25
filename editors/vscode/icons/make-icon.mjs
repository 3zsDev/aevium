// Generates the Aevium logo ("Orbit"): a dark tile, white geometric "AV", a soft lavender line under the
// letters and a thin lavender ring with a gap. Writes icons/aevium.svg and icons/aevium.png from the same
// shape definitions. Run: `node icons/make-icon.mjs [previewSize previewFile]`.
import fs from "node:fs";
import zlib from "node:zlib";
import path from "node:path";

const here = path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, "$1"));
const INK = "#1E1B2E", LAVENDER = "#C4B5FD", WHITE = "#FFFFFF";

function stroke(pts, w) {
  const h = w / 2;
  const norm = (a, b) => { const dx = b[0] - a[0], dy = b[1] - a[1], l = Math.hypot(dx, dy); return [-dy / l, dx / l]; };
  const side = (s) => pts.map((p, i) => {
    if (i === 0 || i === pts.length - 1) {
      const n = i === 0 ? norm(pts[0], pts[1]) : norm(pts[i - 1], p);
      return [p[0] + s * h * n[0], p[1] + s * h * n[1]];
    }
    const n1 = norm(pts[i - 1], p), n2 = norm(p, pts[i + 1]);
    const m = [n1[0] + n2[0], n1[1] + n2[1]], ml = Math.hypot(...m);
    const k = h / ((m[0] * n1[0] + m[1] * n1[1]) / ml);
    return [p[0] + (s * k * m[0]) / ml, p[1] + (s * k * m[1]) / ml];
  });
  return [...side(1), ...side(-1).reverse()];
}
// Clip to y0 <= y <= y1: flat letter tops and baselines.
function band(pts, y0, y1) {
  const clip = (ps, inside, cut) => {
    const out = [];
    for (let i = 0; i < ps.length; i++) {
      const p = ps[i], q = ps[(i + 1) % ps.length];
      if (inside(p)) out.push(p);
      if (inside(p) !== inside(q)) out.push(cut(p, q));
    }
    return out;
  };
  const at = (y) => (p, q) => [p[0] + ((q[0] - p[0]) * (y - p[1])) / (q[1] - p[1]), y];
  return clip(clip(pts, (p) => p[1] >= y0, at(y0)), (p) => p[1] <= y1, at(y1));
}
const poly = (pts, color) => ({ kind: "poly", pts, color });
const rect = (x, y, w, h, color) => poly([[x, y], [x + w, y], [x + w, y + h], [x, y + h]], color);
function letterA(x, top, base, w, sw, color) {
  const mid = x + w / 2, ext = (base - top) * 0.25, slope = w / 2 / (base - top);
  const legs = band(stroke([[x - ext * slope, base + ext], [mid, top - ext], [x + w + ext * slope, base + ext]], sw), top, base);
  const barY = top + (base - top) * 0.64, inset = (barY - top) * slope;
  return [poly(legs, color), rect(mid - inset, barY - sw * 0.42, inset * 2, sw * 0.84, color)];
}
function letterV(x, top, base, w, sw, color) {
  const mid = x + w / 2, ext = (base - top) * 0.25, slope = w / 2 / (base - top);
  return [poly(band(stroke([[x - ext * slope, top - ext], [mid, base + ext], [x + w + ext * slope, top - ext]], sw), top, base), color)];
}

const TOP = 10.6, BASE = 20.2;
const shapes = [
  rect(0, 0, 32, 32, INK),
  // Ring with a gap at the upper right (angles in degrees, clockwise from +x).
  { kind: "ring", cx: 16, cy: 16, r: 13, w: 1.3, color: LAVENDER, from: 305, to: 595 },
  ...letterA(6.4, TOP, BASE, 9.4, 2.3, WHITE),
  ...letterV(16.2, TOP, BASE, 9.4, 2.3, WHITE),
  // Shaded line under the letters, fading out at both ends.
  { kind: "fadebar", x0: 8.2, x1: 23.8, y: 22.9, h: 1.1, color: LAVENDER },
];

const f = (n) => +n.toFixed(2);
const pathD = (pts) => "M" + pts.map(([x, y]) => `${f(x)} ${f(y)}`).join(" L") + " Z";
function svgShape(s) {
  switch (s.kind) {
    case "poly":
      return `<path fill="${s.color}" d="${pathD(s.pts)}"/>`;
    case "ring": {
      const pt = (deg) => [s.cx + s.r * Math.cos((deg * Math.PI) / 180), s.cy + s.r * Math.sin((deg * Math.PI) / 180)];
      const [x0, y0] = pt(s.from), [x1, y1] = pt(s.to);
      const large = s.to - s.from > 180 ? 1 : 0;
      return `<path fill="none" stroke="${s.color}" stroke-width="${s.w}" d="M${f(x0)} ${f(y0)} A${s.r} ${s.r} 0 ${large} 1 ${f(x1)} ${f(y1)}"/>`;
    }
    case "fadebar":
      return `<rect x="${s.x0}" y="${s.y}" width="${f(s.x1 - s.x0)}" height="${s.h}" rx="${s.h / 2}" fill="url(#fade)"/>`;
  }
}
const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">
  <defs>
    <linearGradient id="fade" x1="0" x2="1" y1="0" y2="0">
      <stop offset="0" stop-color="${LAVENDER}" stop-opacity="0"/>
      <stop offset="0.5" stop-color="${LAVENDER}" stop-opacity="1"/>
      <stop offset="1" stop-color="${LAVENDER}" stop-opacity="0"/>
    </linearGradient>
  </defs>
  ${shapes.map(svgShape).join("\n  ")}
</svg>
`;
fs.writeFileSync(path.join(here, "aevium.svg"), svg);

const hex = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16));
function inPoly(x, y, pts) {
  let c = false;
  for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) {
    const [xi, yi] = pts[i], [xj, yj] = pts[j];
    if ((yi > y) !== (yj > y) && x < ((xj - xi) * (y - yi)) / (yj - yi) + xi) c = !c;
  }
  return c;
}
/** Coverage (0..1) of shape `s` at point (x, y). */
function alpha(s, x, y) {
  if (s.kind === "poly") return inPoly(x, y, s.pts) ? 1 : 0;
  if (s.kind === "ring") {
    if (Math.abs(Math.hypot(x - s.cx, y - s.cy) - s.r) > s.w / 2) return 0;
    const a = (Math.atan2(y - s.cy, x - s.cx) * 180) / Math.PI;
    return [a, a + 360, a + 720].some((t) => t >= s.from && t <= s.to) ? 1 : 0;
  }
  if (s.kind === "fadebar") {
    const r = s.h / 2, cy = s.y + r;
    const cx = Math.min(Math.max(x, s.x0 + r), s.x1 - r);
    if (Math.hypot(x - cx, y - cy) > r) return 0;
    const t = (x - s.x0) / (s.x1 - s.x0);
    return Math.max(0, 1 - Math.abs(t - 0.5) * 2);
  }
  return 0;
}
function render(size) {
  const S = 5, sc = size / 32, raw = Buffer.alloc(size * (size * 4 + 1));
  const cols = shapes.map((s) => hex(s.color));
  for (let py = 0; py < size; py++) {
    for (let px = 0; px < size; px++) {
      const acc = [0, 0, 0];
      for (let sy = 0; sy < S; sy++) for (let sx = 0; sx < S; sx++) {
        const x = (px + (sx + 0.5) / S) / sc, y = (py + (sy + 0.5) / S) / sc;
        let c = [0, 0, 0];
        shapes.forEach((s, i) => {
          const a = alpha(s, x, y);
          if (a > 0) c = c.map((v, k) => v + (cols[i][k] - v) * a);
        });
        for (let k = 0; k < 3; k++) acc[k] += c[k];
      }
      const o = py * (size * 4 + 1) + 1 + px * 4;
      for (let k = 0; k < 3; k++) raw[o + k] = Math.round(acc[k] / (S * S));
      raw[o + 3] = 255;
    }
  }
  const t = Array.from({ length: 256 }, (_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
  const crc = (b) => { let c = 0xffffffff; for (const x of b) c = t[(c ^ x) & 0xff] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const chunk = (ty, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(ty), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([l, td, c]); };
  const ih = Buffer.alloc(13); ih.writeUInt32BE(size, 0); ih.writeUInt32BE(size, 4); ih[8] = 8; ih[9] = 6;
  return Buffer.concat([Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), chunk("IHDR", ih), chunk("IDAT", zlib.deflateSync(raw)), chunk("IEND", Buffer.alloc(0))]);
}
fs.writeFileSync(path.join(here, "aevium.png"), render(128));
if (process.argv[2]) fs.writeFileSync(process.argv[3], render(+process.argv[2]));
console.log("icon written");
