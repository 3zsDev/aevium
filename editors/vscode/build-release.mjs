// Builds the release package of the extension: `node build-release.mjs`. The sources in this folder stay as they
// are. The package gets one bundled, minified extension.js (no comments, no source map), minified JSON
// (grammar notes removed), SVG icons without comments, and nothing else (no tests, no icon generators).
import { execSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const dist = path.resolve(here, "../../dist");
const stage = path.join(dist, "vscode-release");
const run = (cmd, cwd) => execSync(cmd, { cwd, stdio: "inherit" });

fs.rmSync(stage, { recursive: true, force: true });
fs.mkdirSync(path.join(stage, "syntaxes"), { recursive: true });
fs.mkdirSync(path.join(stage, "icons"), { recursive: true });

// The code: every module in one file, minified.
run(
    "npx --yes esbuild@0.24.0 extension.js --bundle --minify --platform=node --format=cjs --target=node18" +
        ` --external:vscode --legal-comments=none --log-level=warning "--outfile=${path.join(stage, "extension.js")}"`,
    here,
);

// The CSS names, from the compiler's tables as they are now.
run("node make-web-data.mjs", here);

// JSON: one line each.
const withoutNotes = (value) => {
    if (Array.isArray(value)) return value.map(withoutNotes);
    if (value && typeof value === "object") {
        const out = {};
        for (const [k, v] of Object.entries(value)) if (k !== "comment") out[k] = withoutNotes(v);
        return out;
    }
    return value;
};
const json = (file, change = (v) => v) => {
    const value = change(JSON.parse(fs.readFileSync(path.join(here, file), "utf8")));
    fs.writeFileSync(path.join(stage, file), JSON.stringify(value));
    return value;
};
const pkg = json("package.json", (p) => {
    delete p.scripts;
    delete p.devDependencies;
    return p;
});
json("language-configuration.json");
json("language-configuration-project.json");
json("snippets.json");
json("web-data.css.json");
json("icons/aevium-icon-theme.json");
json("syntaxes/aevium.tmLanguage.json", withoutNotes);
json("syntaxes/aevium-project.tmLanguage.json", withoutNotes);

// Icons: SVG without comments or the space between tags; the PNG as it is.
for (const name of fs.readdirSync(path.join(here, "icons"))) {
    const from = path.join(here, "icons", name);
    if (name.endsWith(".svg")) {
        const svg = fs.readFileSync(from, "utf8").replace(/<!--[\s\S]*?-->/g, "").replace(/>\s+</g, "><").replace(/\s*\r?\n\s*/g, " ").trim();
        fs.writeFileSync(path.join(stage, "icons", name), svg);
    } else if (name === "aevium.png") {
        fs.copyFileSync(from, path.join(stage, "icons", name));
    }
}

// The page the Extensions view shows.
fs.copyFileSync(path.join(here, "README.md"), path.join(stage, "README.md"));
fs.copyFileSync(path.join(here, "LICENSE"), path.join(stage, "LICENSE.txt"));

const vsix = path.join(dist, `aevium-${pkg.version}.vsix`);
run(`npx --yes @vscode/vsce@4.1.0 package -o "${vsix}"`, stage);
fs.rmSync(stage, { recursive: true, force: true });
console.log(`release package: ${vsix}`);
