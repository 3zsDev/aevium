// Writes web-data.css.json, what the editor adds to its CSS help, from the tables of the compiler: node make-web-data.mjs
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const read = (p) => fs.readFileSync(path.join(here, "../..", p), "utf8").replace(/\r\n/g, "\n");
const grammar = read("lib/web/cssGrammar.av");
const selectors = read("lib/web/cssSelectors.av");

const table = (name) =>
    new Map(
        new RegExp("export const " + name + " = `\n([\\s\\S]*?)`")
            .exec(grammar)[1]
            .split("\n")
            .filter(Boolean)
            .map((l) => [l.split("\t")[0], l.split("\t").at(-1)]),
    );
const properties = table("PROPERTIES");
const types = table("TYPES");
const strings = (source, name) => [...new RegExp(`const ${name} = \\[([^\\]]*)\\]`).exec(source)[1].matchAll(/"([^"]*)"/g)].map((m) => m[1]);

// The words a value may be written as, following the types and properties its syntax names.
function words(syntax, seen = new Set(), depth = 0, out = new Set()) {
    let rest = syntax.replace(/[a-z-]+\([^()]*(\([^()]*\))?[^()]*\)/g, " ");
    rest = rest.replace(/<'?([a-z-]+)(\(\))?'?(\s*\[[^\]]*\])?>/g, (all, name, call) => {
        const inner = !call && depth < 3 && !seen.has(name) ? (types.get(name) ?? properties.get(name)) : null;
        // The long lists of colour names are the editor's own to offer.
        if (inner && name !== "color" && name !== "named-color") words(inner, new Set([...seen, name]), depth + 1, out);
        return " ";
    });
    for (const w of rest.split(/[^a-zA-Z0-9-]+/)) if (/^[a-z][a-z0-9-]*$/.test(w)) out.add(w);
    return out;
}

const own = (n) => !/^(-|_)/.test(n);
const named = (names) => [...new Set(names)].filter(own).sort();
const data = {
    version: 1.1,
    properties: named(properties.keys()).map((name) => {
        const syntax = properties.get(name);
        return { name, description: `Syntax: ${syntax}`, values: [...words(syntax)].sort().map((w) => ({ name: w })) };
    }),
    atDirectives: named(["function"]).map((n) => ({ name: "@" + n })),
    pseudoClasses: named([...strings(selectors, "PSEUDO_CLASSES"), ...strings(selectors, "PSEUDO_FUNCTIONS")]).map((n) => ({ name: ":" + n })),
    pseudoElements: named([...strings(selectors, "PSEUDO_ELEMENTS"), ...strings(selectors, "PSEUDO_CALLS")]).map((n) => ({ name: "::" + n })),
};
const text = JSON.stringify(data) + "\n";
const file = path.join(here, "web-data.css.json");
if (process.argv.includes("--check")) {
    if (!fs.existsSync(file) || fs.readFileSync(file, "utf8").replace(/\r\n/g, "\n") !== text) {
        console.log("web-data.css.json is not what the compiler's tables give: run node make-web-data.mjs");
        process.exit(1);
    }
    console.log("web data: ok");
} else {
    fs.writeFileSync(file, text);
    console.log(`web-data.css.json: ${data.properties.length} properties, ${data.pseudoClasses.length} pseudo-classes, ${data.pseudoElements.length} pseudo-elements`);
}
