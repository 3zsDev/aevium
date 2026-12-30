# internal.fs

> **In short.** Files and folders: read and write text (`readFile`, `writeFile`,
> `appendFile`, `readLines`) and bytes (`readBytes`, `writeBytes`); ask about paths
> (`exists`, `isFile`, `isDir`, `size`, `modified`); list folders (`readDir`, `walk`); and
> change them (`mkdir`, `copy`, `rename`, `remove`, `removeAll`, `setModified`, `setMode`); follow links
> (`realPath`, `isLink`). Paths are text; a relative
> path starts from the current folder. Anything that fails (a missing file, no permission) stops
> the program with a message that names the path; catch it with `try`.

**On this page**

- [Reading](#reading): [`readFile`](#fsreadfilepath), [`readLines`](#fsreadlinespath), [`readBytes`](#fsreadbytespath-at-max)
- [Writing](#writing): [`writeFile`](#fswritefilepath-text), [`appendFile`](#fsappendfilepath-text), [`writeBytes`](#fswritebytespath-data), [`createFile`](#fscreatefilepath-mode)
- [Asking about a path](#asking-about-a-path): [`exists`](#fsexistspath), [`isFile`](#fsisfilepath-and-fsisdirpath), [`isDir`](#fsisfilepath-and-fsisdirpath), [`size`](#fssizepath), [`modified`](#fsmodifiedpath), [`setModified`](#fssetmodifiedpath-time)
- [Folders](#folders): [`readDir`](#fsreaddirpath), [`walk`](#fswalkpath), [`mkdir`](#fsmkdirpath-exclusive), [`tempDir`](#fstempdir)
- [Moving and deleting](#moving-and-deleting): [`copy`](#fscopyfrom-to), [`rename`](#fsrenamefrom-to), [`remove`](#fsremovepath), [`removeAll`](#fsremoveallpath-force)
- [Links and permissions](#links-and-permissions): [`realPath`](#fsrealpathpath), [`isLink`](#fsislinkpath), [`setMode`](#fssetmodepath-mode)
- [Errors](#errors)
- [Where it works](#where-it-works)

Text files are read and written as UTF-8. Paths can use `/` on every system (Windows accepts it);
see [internal.path](internal-path.md) for joining and splitting paths.

## Reading

### `fs.readFile(path)`

`readFile(path: string): string`: the whole contents of a text file.

### `fs.readLines(path)`

`readLines(path: string): string[]`: the lines of a text file, without line breaks (`\n` and
`\r\n` both work; a final line break does not add an empty line). The same as
`readFile(path).lines()`.

### `fs.readBytes(path, at?, max?)`

`readBytes(path: string, at: integer = 0, max?: integer): u8[]`: the raw bytes of any file. With
`at` (a position in bytes from the start) and `max` it reads only that part, so a large file need
not fit in memory: at most `max` bytes (fewer at the end of the file, `[]` at or past the end),
and without `max` everything from `at` on.

## Writing

### `fs.writeFile(path, text)`

`writeFile(path: string, text: string)`: creates the file, or **replaces** its contents if it
exists. The folder must exist (use `mkdir` first).

### `fs.appendFile(path, text)`

`appendFile(path: string, text: string)`: adds `text` at the end of the file, creating it if
needed. No line break is added: include `"\n"` yourself.

### `fs.writeBytes(path, data)`

`writeBytes(path: string, data: u8[])`: creates or replaces a file with exactly these bytes.

```aevium
import * as fs from internal.fs

fs.writeFile("notes.txt", "one\ntwo\n")
fs.appendFile("notes.txt", "three")
print(fs.readFile("notes.txt").length, fs.readLines("notes.txt"))
fs.writeBytes("data.bin", [0, 255, 65])
print(fs.readBytes("data.bin"), fs.size("data.bin"))
```

```text
13 ["one", "two", "three"]
[0, 255, 65] 3
```

### `fs.createFile(path, mode?)`

`createFile(path: string, mode?: integer)`: makes a **new** empty file; an error when anything is at the path already, a link
too. Only its owner can read and write it, unless `mode` says otherwise (the numbers of [`setMode`](#fssetmodepath-mode)).

Use it before writing something secret, and for every file in a folder that others can write in: `writeFile` would write into
a file or a link that somebody else put there first. A temporary file gets a name nobody can guess:

```aevium
import * as fs from internal.fs
import * as random from internal.random

const file = `${fs.tempDir()}/report-${random.uuid()}.txt`
fs.createFile(file)
fs.writeFile(file, "for my eyes only")
print(fs.readFile(file))
fs.remove(file)
```

```text
for my eyes only
```

On the JS and Python targets on Windows the file gets the permissions of its folder; WASI has none.

## Asking about a path

### `fs.exists(path)`

`exists(path: string): boolean`: whether a file or folder is there. Never fails.

### `fs.isFile(path)` and `fs.isDir(path)`

`isFile(path: string): boolean` and `isDir(path: string): boolean`: whether the path is a file /
a folder. Both are `false` when nothing is there.

### `fs.size(path)`

`size(path: string): integer`: the size of a file in bytes.

### `fs.modified(path)`

`modified(path: string): integer`: when the file or folder was last changed, in milliseconds since
1970 (compare with `time.now()`, or write it with `time.iso`; see [internal.time](internal-time.md)).

### `fs.setModified(path, time)`

`setModified(path: string, time: integer)`: sets that time (milliseconds since 1970) for a file or
folder, as a build tool does to mark what it made.

```aevium
import * as fs from internal.fs

fs.writeFile("stamp.txt", "made")
fs.setModified("stamp.txt", 1700000000000)
print(fs.modified("stamp.txt"))
fs.mkdir("work", true)
try {
    fs.mkdir("work", true)
} catch (e) {
    print(e.message)
}
```

```text
1700000000000
cannot create folder `work`: it already exists
```

## Folders

### `fs.readDir(path)`

`readDir(path: string): string[]`: the names (not full paths) of the files and folders directly
inside a folder, sorted by their bytes (so `C.txt` comes before `a.txt`, and `é.txt` after `z.txt`).
Hidden files (names starting with `.`) are included, and there are no `.` or `..` entries. Use
`path.join(folder, name)` to get each one's path.

### `fs.walk(path)`

`walk(path: string): string[]`: every **file** under a folder, at any depth, as sorted paths that
start with `path` and use `/` (folders themselves are not listed).

### `fs.mkdir(path, exclusive?)`

`mkdir(path: string, exclusive?: boolean)`: creates a folder, and any missing folders above it. A
folder that already exists is fine; a *file* with that name is an error. With `exclusive` true the
folder itself must be new: ``cannot create folder `p`: it already exists`` otherwise, so the folder
is one that only this call made (a private work folder that nobody prepared beforehand).

### `fs.tempDir()`

`tempDir(): string`: the folder for temporary files (from `TMP` / `TEMP` on Windows, `TMPDIR` or
`/tmp` elsewhere). Every program on the computer uses this folder: put your files in one that
`makeTempDir` gives, and remove that one.

### `fs.makeTempDir(name?)`

`makeTempDir(name?: string): string`: makes a new, empty folder in `tempDir()` and returns its path.
The folder's name is `name` (`av` when left out), a `-` and 32 random characters, so nobody can
prepare it beforehand, and only its owner can use it. The program removes it when it is done; nothing
does that by itself. Not for WASI programs and boards.

```aevium
import * as fs from internal.fs

const dir = fs.makeTempDir("report")
fs.writeFile(`${dir}/part.txt`, "hello")
print(fs.readDir(dir))
fs.removeAll(dir)
print(fs.exists(dir))
```

```text
["part.txt"]
false
```

```aevium
import * as fs from internal.fs

fs.mkdir("data/sub")
fs.mkdir("data/sub")                    // already there: fine
fs.writeFile("data/b.txt", "b")
fs.writeFile("data/a.txt", "a")
fs.writeFile("data/sub/c.txt", "c")
print(fs.readDir("data"))
print(fs.walk("data"))
print(fs.exists("data"), fs.isDir("data"), fs.isFile("data"), fs.isFile("data/a.txt"), fs.exists("nope"))
print(fs.tempDir().length > 0)
```

```text
["a.txt", "b.txt", "sub"]
["data/a.txt", "data/b.txt", "data/sub/c.txt"]
true true false true false
true
```

## Moving and deleting

### `fs.copy(from, to)`

`copy(from: string, to: string)`: copies a file, replacing `to` if it exists. Folders cannot be
copied with it (copy each file from `walk`).

### `fs.rename(from, to)`

`rename(from: string, to: string)`: renames or moves a file or folder; a file already at `to` is
replaced.

### `fs.remove(path)`

`remove(path: string)`: deletes a file or an **empty** folder. A folder with something in it is an
error (use `removeAll`). A link (a symbolic link, or a junction on Windows) is removed itself, never
what it leads to; the same holds for `removeAll`.

### `fs.removeAll(path, force?)`

`removeAll(path: string, force?: boolean)`: deletes a file, or a folder **with everything inside it**. There is no
undo and no recycle bin. Double-check the path (a mistake like `removeAll("")` or a path built
from user input can delete far more than intended). It refuses the folders that are never meant: a
root folder, the home folder and the folders it is in, `tempDir()` itself (remove what `makeTempDir`
gave), and the working folder and the folders it is in. With `force` true these are deleted too, as far
as the system lets the program do it: `fs.removeAll(path, true)`. An empty path is always an error.
Editors show warning W0019 at such a call ([how to hide it](tools.md#hiding-errors-and-warnings-in-the-editor)).

```aevium
import * as fs from internal.fs

fs.mkdir("box")
fs.writeFile("box/a.txt", "hello")
fs.copy("box/a.txt", "box/b.txt")
fs.rename("box/b.txt", "box/c.txt")
print(fs.readDir("box"), fs.readFile("box/c.txt"))
fs.remove("box/a.txt")
fs.removeAll("box")
print(fs.exists("box"))
```

```text
["a.txt", "c.txt"] hello
false
```

## Links and permissions

### `fs.realPath(path)`

`realPath(path: string): string`: the absolute path of what `path` names, with every link
followed (a symbolic link; on Windows also a junction) and no `.` or `..` parts, as the system
finds it (POSIX `realpath`). A `..` after a link goes up from where the link leads. The path must
exist: a missing one is an error (``cannot resolve `p`: no such file or folder``). On Windows the
answer uses `\` and starts with the drive (`C:\Users\...`, or `\\server\share\...`), never `\\?\`.
Use it to check where a path really leads before trusting it, for example that a file a package
names stays inside the package's folder.

### `fs.isLink(path)`

`isLink(path: string): boolean`: whether `path` itself is a link (a symbolic link, or a junction on
Windows), without following it. `false` when nothing is there. `isDir` and `isFile` follow links,
so a link to a folder is also `isDir`.

### `fs.setMode(path, mode)`

`setMode(path: string, mode: integer)`: sets the permission bits of a file or folder, as `chmod`
does: `0o600` (only its owner can read and write it), `0o700` for a private folder, `0o755` for a
program anyone can run. `mode` is 0 to `0o7777`. Windows has no such bits: nothing changes there,
but the path must still exist. To keep a secret private, make the empty file, set its mode, and only
then write the secret.

```aevium
import * as fs from internal.fs

fs.mkdir("real/inner")
fs.writeFile("real/inner/a.txt", "a")
const p = fs.realPath("real/inner/../inner/./a.txt")
print(p == fs.realPath("real/inner/a.txt"), p.endsWith("a.txt"), fs.isLink("real"), fs.isLink("nope"))
fs.writeFile("key.txt", "")
fs.setMode("key.txt", 0o600)
fs.writeFile("key.txt", "secret")
try {
    fs.realPath("missing.txt")
} catch (e) {
    print(e.message)
}
```

```text
true true false false
cannot resolve `missing.txt`: no such file or folder
```

## Errors

Every function except `exists`, `isFile`, `isDir`, `isLink` and `tempDir` stops the program when the
operating system refuses (the file is missing, a folder is not empty, no permission). The message
names the operation and the path:

```aevium
import * as fs from internal.fs

fs.writeFile("list.txt", "one\ntwo\nthree")
for (const name of ["missing.txt", "list.txt"]) {
    try {
        print(fs.readFile(name))
    } catch (e) {
        print(e.message)
    }
}
```

```text
cannot read `missing.txt`: no such file or folder
one
two
three
```

The part after the colon comes from the operating system for some errors, and then differs
between systems and targets (for a non-empty folder: `The directory is not empty. (os error 145)`
on the interpreter under Windows, `ENOTEMPTY: directory not empty, ...` with the full path on JS).
Do not compare messages in your program; check with `exists` first, or catch.

Further differences between targets:

- `readFile` of bytes that are not valid UTF-8 stops the interpreter (`stream did not contain
  valid UTF-8`); the other targets replace the bad bytes with `�`. Use `readBytes` for such
  files.
- In native code, `mkdir` on the name of an existing *file* does not report an error.

## Where it works

The interpreter, JS (Node), wasm (in Node) and native targets. Not in a browser, not in programs
without an operating system (`--freestanding`), and in stand-alone WebAssembly (`--os wasi`) only
inside the folders the runtime shares ([targets](targets.md)); there `realPath` is refused when the
program is built (the program sees the shared folders under the runtime's names, not real paths)
and `setMode` changes nothing.

## What internal.fs cannot do yet

Aevium has no ... yet: open files you write piece by piece (file handles; `readBytes` with `at` and `max`
reads a part); reading a large file line by line without loading it all; reading permissions, and owners; making links;
watching for changes; copying folders in one call.

See also: [internal.path](internal-path.md), [internal.process](internal-process.md),
[internal.json](internal-json.md), [internal.text](internal-text.md) (bytes and text).
