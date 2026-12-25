// Writes the file icons for the other Aevium file types, a dark-theme and a light-theme one each.
import fs from "node:fs";
import path from "node:path";

const here = path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, "$1"));

// name: [color on dark themes, color on light themes, drawing].
const icons = {
  // Page: angle brackets.
  page: ["#FB923C", "#C2410C", `
    <g fill="none" stroke="C" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">
      <path d="M11 8 L3.5 16 L11 24"/>
      <path d="M21 8 L28.5 16 L21 24"/>
      <path d="M18 6.5 L14 25.5"/>
    </g>`],
  // Style: a hash sign.
  style: ["#60A5FA", "#1D4ED8", `
    <g fill="none" stroke="C" stroke-width="2.6" stroke-linecap="round">
      <path d="M12 5 L9.5 27"/>
      <path d="M22.5 5 L20 27"/>
      <path d="M5.5 12 H27"/>
      <path d="M5 20.5 H26.5"/>
    </g>`],
  // Plain file (fallback): a page with a folded corner.
  plain: ["#9CA3AF", "#6B7280", `
    <g fill="none" stroke="C" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round">
      <path d="M8 4.5 H18.5 L25 11 V27.5 H8 Z"/>
      <path d="M18.5 4.5 V11 H25"/>
    </g>`],
  // Folder (fallback), closed and open.
  folder: ["#9CA3AF", "#6B7280", `
    <g fill="none" stroke="C" stroke-width="2.4" stroke-linejoin="round">
      <path d="M4 8 H12.5 L15 11 H28 V25 H4 Z"/>
    </g>`],
  "folder-open": ["#9CA3AF", "#6B7280", `
    <g fill="none" stroke="C" stroke-width="2.4" stroke-linejoin="round">
      <path d="M4 25 V8 H12.5 L15 11 H26 V14"/>
      <path d="M4 25 L7.5 14 H29 L25.5 25 Z"/>
    </g>`],
  // Web script: a globe.
  web: ["#34D399", "#047857", `
    <g fill="none" stroke="C" stroke-width="2.4" stroke-linecap="round">
      <circle cx="16" cy="16" r="10.6"/>
      <ellipse cx="16" cy="16" rx="4.6" ry="10.6"/>
      <path d="M5.4 16 H26.6"/>
    </g>`],
  // Config: three sliders.
  config: ["#A5B4CC", "#475569", `
    <g fill="none" stroke="C" stroke-width="2.6" stroke-linecap="round">
      <path d="M5 9 H27"/>
      <path d="M5 16 H27"/>
      <path d="M5 23 H27"/>
    </g>
    <g fill="C">
      <circle cx="20.5" cy="9" r="3.4"/>
      <circle cx="10.5" cy="16" r="3.4"/>
      <circle cx="18" cy="23" r="3.4"/>
    </g>`],
  // Package: a box.
  package: ["#FBBF24", "#B45309", `
    <g fill="none" stroke="C" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round">
      <path d="M16 4.6 L26.2 10.3 L26.2 21.7 L16 27.4 L5.8 21.7 L5.8 10.3 Z"/>
      <path d="M5.8 10.3 L16 16 L26.2 10.3"/>
      <path d="M16 16 V27.4"/>
    </g>`],
};

for (const [name, [dark, light, drawing]] of Object.entries(icons)) {
  for (const [suffix, color] of [["", dark], ["-light", light]]) {
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">\n  <g transform="translate(4 4) scale(0.75)">${drawing.replaceAll("C\"", color + "\"")}\n  </g>\n</svg>\n`;
    fs.writeFileSync(path.join(here, `aevium-${name}${suffix}.svg`), svg);
  }
}
console.log("wrote", Object.keys(icons).length * 2, "icons");
