# What's new in Aevium 0.9

Language 0.9 has one theme: **an import says where its code comes from**. `internal.` now names
the libraries that come with Aevium and nothing else, and every library that you make or
install is imported from `library.`.

What changed in 0.8 is on [its own page](whats-new-0.8.md).

## 1. `library.`

| What is imported | 0.8 | 0.9 |
| --- | --- | --- |
| one of the language's own libraries | `from internal.json` | `from internal.json` |
| another project, listed under `[dependencies]` | `from pkg.shapes` | `from library.shapes` |
| a module of the library folders (`AEVIUM_LIB_DIR`) | `from internal.shapes` | `from library.shapes` |
| a file | `from "./shapes.av"` | `from "./shapes.av"` |
| a JavaScript or Python library | `from npm.lodash`, `from py.numpy` | the same |

```text file=app/control/package.avm
[package]
name = "app"
language = "0.9"

[dependencies]
shapes = "../shapes"
```

```text file=app/src/main.av
import { area } from library.shapes
import * as json from internal.json
print(json.stringify(area(2.0, 4.0)))
```

`library.<name>` is looked for among the modules of the library folders first, then among the
packages of the project ([modules and imports](../reference/modules-and-imports.md#libraries-you-make-or-install-library)).

## 2. What is an error now

- `from pkg.name` was removed: E0131, with the new spelling in the message.
- `from internal.name`, where `name` is a module of the library folders and not the language's:
  E0139. `internal.` can no longer be given a meaning by a folder of your own.

## 3. Updating a project

```sh
av fix --check      # lists what would change
av fix              # rewrites the imports and records language = "0.9"
```

For code outside a project: `av fix --step 0.9 <folder>`. Set `AEVIUM_LIB_DIR` as you do when
you build, so that `av fix` knows which `internal.` imports name your own modules. A project
recorded as 0.8 is still read with the old spellings until it is updated.

## 4. What stays

`npm.`, `node.` and `py.` are unchanged in 0.9.
