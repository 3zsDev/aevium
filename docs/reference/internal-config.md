# internal.config

> **In short.** Read and write settings files in the format of a project's `control/config.avc`
> and `control/package.avm`: `[section]` lines, `key = value` lines, and comments. `parse(text)`
> gives a `Section`; read values by a dotted path with `getString("language.typing",
> "dynamic")` and the other getters; change them with `set`; write them back with `stringify`.
> Written in Aevium; works on every target.

**On this page**: [the format](#the-format) · [`parse`](#configparsetext) ·
[`Section` and its getters](#section-and-its-getters) · [`stringify`](#configstringifydata) ·
[`ConfigError`](#configerror)

## The format

```text
// a comment (also `#`)
name = "demo"           // a string, in double quotes
count = 3               // a whole number
base = 0x4000_C000      // a whole number in hexadecimal (read here; `stringify` writes decimal)
ratio = 0.5             // a number
on = true               // a boolean
tags = [1, "two",
        true]           // an array, which may span lines

[language]              // a section: the keys below belong to it
typing = "static"

[a.b]                   // section `b` inside section `a`
x = 1
```

Keys before the first `[section]` line belong to the top level.

### `config.parse(text)`

`parse(text: string): Section`: reads settings text. A mistake throws a
[`ConfigError`](#configerror) with the line: `line 1: expected a value`.

<a id="section"></a>

## `Section` and its getters

A `Section` holds the values of one level in `entries` (a `Map<string, any>`); sections inside it
are `Section`s there too. Every getter takes a **dotted path**: `"language.typing"` is the key
`typing` in the section `language`.

| Method | Gives |
|---|---|
| `get(path): any` | the value, or `null` when there is none |
| `has(path): boolean` | whether there is a value |
| `getString(path, fallback = "")` | a string value, or the fallback when missing |
| `getInteger(path, fallback = 0)`, `getNumber(path, fallback = 0.0)`, `getBoolean(path, fallback = false)` | the same for the other types |
| `getStrings(path): string[]` | an array of strings (`[]` when missing) |
| `getSection(path): Section \|\| null` | a section, or `null` |
| `set(path, value: any)` | sets a value, creating sections on the way |

A value of the wrong type throws a `ConfigError`: ``` `name` should be a whole number, but it is
the text "demo" ```. A missing value gives the fallback, never an error.

```aevium
import * as config from internal.config

const text = "name = \"demo\" // the name\ncount = 3\n[language]\ntyping = \"static\"\nratio = 0.5\ntags = [1, \"two\",\n  true]\n[a.b]\nx = 1\n"
const cfg = config.parse(text)
print(cfg.getString("name"), cfg.getInteger("count"), cfg.getString("language.typing", "dynamic"), cfg.getNumber("language.ratio"))
print(cfg.get("language.tags"), cfg.has("a.b.x"), cfg.getInteger("a.b.x"), cfg.getString("missing", "fallback"), cfg.get("missing"))
print(cfg.getSection("language") != null, cfg.getSection("nothing") == null)
try {
    print(cfg.getInteger("name"))
} catch (e) {
    print(e.message)
}
```

```text
demo 3 static 0.5
[1, "two", true] true 1 fallback null
true true
`name` should be a whole number, but it is the text "demo"
```

### `config.stringify(data)`

`stringify(data: Section): string`: settings text that `parse` reads back: the plain values first,
then a `[section]` block for each section inside (`[a.b]` for deeper ones). Comments are not kept.
A name with anything but letters, digits, `_` and `-` is a `ConfigError`, as `parse` could not read it back.

```aevium
import * as config from internal.config

const cfg = config.parse("[language]\ntyping = \"static\"\n")
cfg.set("language.float", "single")
cfg.set("name", "demo")
print(config.stringify(cfg))
```

```text
name = "demo"

[language]
typing = "static"
float = "single"

```

<a id="configerror"></a>

## `ConfigError`

The error this module throws: `message`, `cause`, and `line` (the line of the mistake, counting
from 1; 0 for a wrong type found by a getter). Catch it with `catch (e: ConfigError)` after
`import { ConfigError } from internal.config`.

```aevium
import * as config from internal.config
import { ConfigError } from internal.config

for (const text of ["x = \n", "[open\n"]) {
    try {
        config.parse(text)
    } catch (e: ConfigError) {
        print(e.line, e.message)
    }
}
```

```text
1 line 1: expected a value
1 line 1: expected `]` at the end of the section name
```

See also: [projects and settings](projects-and-settings.md), [internal.json](internal-json.md),
[internal.fs](internal-fs.md).
