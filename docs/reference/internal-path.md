# internal.path

> **In short.** Work with file paths as text, without touching the disk: `join` / `joinAll`
> parts, take a path apart (`dirname`, `basename`, `stem`, `extension`), tidy it (`normalize`),
> and relate paths (`isAbsolute`, `absolute`, `relative`). Results always use `/` as the
> separator, which every system (Windows included) accepts; `\` in a given path is understood too.

**On this page**: [`join`](#pathjoina-b) · [`joinAll`](#pathjoinallparts) ·
[`dirname`](#pathdirnamepath) · [`basename`](#pathbasenamepath) · [`stem`](#pathstempath) ·
[`extension`](#pathextensionpath) · [`normalize`](#pathnormalizepath) ·
[`isAbsolute`](#pathisabsolutepath) · [`absolute`](#pathabsolutepath) ·
[`relative`](#pathrelativefrom-to)

### `path.join(a, b)`

`join(a: string, b: string): string`: `a` and `b` with one `/` between them. If `b` is absolute
(`/abs`, `C:/x`), the result is `b` alone. An empty part adds nothing.

### `path.joinAll(parts)`

`joinAll(parts: string[]): string`: all parts joined, as with `join`. `joinAll([])` is `""`.

### `path.dirname(path)`

`dirname(path: string): string`: everything before the last part: `dirname("a/b/c.txt")` is
`"a/b"`. A path with one part gives `"."` (the current folder); `dirname("/c.txt")` is `"/"`.

### `path.basename(path)`

`basename(path: string): string`: the last part: `basename("a/b/c.txt")` is `"c.txt"`. A path
ending with `/` gives `""`.

### `path.stem(path)`

`stem(path: string): string`: the last part without its extension: `stem("a/b.tar.gz")` is
`"b.tar"`. A name that starts with a dot and has no other (`.hidden`) is its own stem.

### `path.extension(path)`

`extension(path: string): string`: the last part's extension with its dot (`".gz"` for
`"b.tar.gz"`), or `""` when there is none. `.hidden` has no extension.

```aevium
import * as path from internal.path

print(path.join("docs", "intro.md"), path.join("a/", "/abs"), path.joinAll(["a", "b", "c.txt"]))
print(path.dirname("a/b/c.txt"), path.dirname("c.txt"), path.dirname("/c.txt"))
print(path.basename("a/b/c.txt"), path.stem("a/b.tar.gz"), path.extension("a/b.tar.gz"))
print(`[${path.extension("a/.hidden")}] [${path.extension("a/b")}] [${path.basename("a/b/")}]`)
```

```text
docs/intro.md /abs a/b/c.txt
a/b . /
c.txt b.tar .gz
[] [] []
```

### `path.normalize(path)`

`normalize(path: string): string`: the same path written tidily: `/` as separator, no `.` parts,
no doubled `/`, no `/` at the end, and `name/..` pairs removed. Leading `..` parts that cannot be
removed stay. `normalize("")` is `"."`.

### `path.isAbsolute(path)`

`isAbsolute(path: string): boolean`: whether the path starts at a root (`/home`, `C:/Users`,
`C:\Users`) rather than at the current folder.

### `path.absolute(path)`

`absolute(path: string): string`: the normalized path, starting from the current working folder
if it is not absolute already. It does not check that the path exists.

### `path.relative(from, to)`

`relative(from: string, to: string): string`: the path that leads from the folder `from` to
`to`: `relative("a/b", "a/c/d.txt")` is `"../c/d.txt"`. The same folder gives `"."`.

```aevium
import * as path from internal.path

print(path.normalize("a//b/../c/"), path.normalize("../x/./y"), path.normalize(""), path.normalize("C:\\a\\..\\b"))
print(path.isAbsolute("/x"), path.isAbsolute("C:/x"), path.isAbsolute("x"))
print(path.relative("a/b", "a/c/d.txt"), path.relative("a", "a"), path.relative("a", "a/b"))
print(path.absolute("notes.txt").endsWith("/notes.txt"), path.isAbsolute(path.absolute("x")))
```

```text
a/c ../x/y . C:/b
true true false
../c/d.txt . b
true true
```

## What internal.path cannot do yet

Aevium has no ... yet: a function that resolves symbolic links; splitting a path into all its
parts (use `normalize(p).split("/")`); changing an extension in one call (`dirname` + `stem` +
the new extension).

See also: [internal.fs](internal-fs.md), [internal.process](internal-process.md) (`cwd`).
