# internal.process

> **In short.** The running program and its surroundings: command-line arguments (`args`),
> environment variables (`env`, `setEnv`, `removeEnv`, `envList`), ending with an exit code (`exit`),
> the current folder (`cwd`, `chdir`), the system (`platform`, `arch`, `pid`, `exePath`), reading input
> (`readLine`, `readAll`, `readBytes`, also with a time limit), writing output without a line break or to the error
> output (`write`, `writeBytes`, `writeErr`, `printErr`, `flush`, `isTerminal`), and starting other
> programs (`run`, `exec`, `lastOutput`, `lastError`), or keeping one running and talking to it
> (`spawn`, `writeTo`, `closeInput`, `readLineFrom`, `readBytesFrom`, `wait`, `kill`; the waiting
> ones with a time limit), and counting the program's allocations (`allocCount`, `allocBytes`).

**On this page**

- [The program](#the-program): [`args`](#processargs), [`exit`](#processexitcode), [`platform`](#processplatform), [`arch`](#processarch), [`pid`](#processpid), [`uid`](#processuid), [`exePath`](#processexepath), [`cwd`](#processcwd-and-processchdirpath), [`chdir`](#processcwd-and-processchdirpath)
- [Environment variables](#environment-variables): [`env`](#processenvname), [`setEnv`](#processsetenvname-value), [`removeEnv`](#processremoveenvname), [`envList`](#processenvlist)
- [Input](#input): [`readLine`](#processreadline), [`readAll`](#processreadall), [`readBytes`](#processreadbytescount-ms)
- [Output](#output): [`write`](#processwritetext), [`writeBytes`](#processwritebytesdata), [`writeErr`](#processwriteerrtext-and-processprinterrtext), [`printErr`](#processwriteerrtext-and-processprinterrtext), [`flush`](#processflush), [`isTerminal`](#processisterminalstream)
- [Other programs](#other-programs): [`run`](#processruncommand-args), [`exec`](#processexeccommand-args-input-folder-env), [`lastOutput`](#processlastoutput-and-processlasterror), [`lastError`](#processlastoutput-and-processlasterror)
- [A program that keeps running](#a-program-that-keeps-running): [`spawn`](#processspawncommand-args-input-output-error-folder-env), [`writeTo`](#processwritetochild-text-and-processcloseinputchild), [`closeInput`](#processwritetochild-text-and-processcloseinputchild), [`readLineFrom`](#processreadlinefromchild-stream-ms-and-processreadbytesfromchild-max-stream-ms), [`readBytesFrom`](#processreadlinefromchild-stream-ms-and-processreadbytesfromchild-max-stream-ms), [`wait`](#processwaitchild-ms-and-processkillchild), [`kill`](#processwaitchild-ms-and-processkillchild), [time limits](#time-limits)
- [Counting allocations](#counting-allocations): [`allocCount`](#processalloccount-and-processallocbytes), [`allocBytes`](#processalloccount-and-processallocbytes)
- [Where it works](#where-it-works)

## The program

### `process.args()`

`args(): string[]`: the command-line arguments after the program's name, each exactly as given
(quotes removed by the shell). With `av`, they come after `--`: `av run app.av -- one "two words"`
gives `["one", "two words"]`; a built program gets them directly (`app.exe one two`). For
options like `--verbose`, see `internal.args` (`av internal args`).

```aevium args=one,two\swords
import * as process from internal.process

const args = process.args()
print(args, args.length)
```

```text
["one", "two words"] 2
```

### `process.exit(code)`

`exit(code: integer): never`: ends the program at once with this exit code (0 means success,
anything else a failure, by convention 1). `finally` blocks do not run. Its type is "never
returns".

```aevium fails
import * as process from internal.process

print("before")
process.exit(3)
print("after")
```

```text
before
```

(The exit code is 3. Without `exit`, a program ends with 0, or 101 after an uncaught error.)

### `process.platform()`

`platform(): string`: `"windows"`, `"macos"`, `"linux"` or `"browser"`.

### `process.arch()`

`arch(): string`: the processor the program runs on, named as Rust names it: `"x86_64"`, `"x86"`,
`"aarch64"`, `"arm"`, `"riscv64"`, `"riscv32"` or `"wasm32"`. A built program tells what it was built
for (`-t x86` makes `"x86_64"`, or `"x86"` with `--arch x86`; `-t arm64` makes `"aarch64"`; a program
built with `-t wasm` or `-t wasi`, and a web page, says `"wasm32"`); the interpreter and the C route
tell the processor of the computer. A program that picks code by system tests both:
`process.platform() == "linux" && process.arch() == "aarch64"`.

### `process.pid()`

`pid(): integer`: the operating system's number for the running program.

### `process.uid()`

`uid(): integer`: the number of the user the program runs as (`getuid`), as D-Bus wants it when a
program signs in ([internal.dbus](internal-dbus.md)); -1 on Windows, on WASI and in the browser, which
have none.

### `process.exePath()`

`exePath(): string`: the full path of the running program's file: a built program's own `.exe` (or
file), `av` itself when the interpreter runs the program, `node` on the JS target. A program can start
copies of itself with it (`process.spawn(process.exePath(), ["worker"])`).

### `process.cwd()` and `process.chdir(path)`

`cwd(): string` is the current working folder, where relative paths start. `chdir(path: string)`
changes it (an error if the folder does not exist).

## Environment variables

Environment variables are named text settings that a program receives from whatever started it
(`PATH`, `HOME`, ...).

### `process.env(name)`

`env(name: string): string || null`: the variable's value, or `null` if it is not set.

### `process.setEnv(name, value)`

`setEnv(name: string, value: string)`: sets a variable for this program and the programs it
starts afterwards.

### `process.removeEnv(name)`

`removeEnv(name: string)`: removes a variable from this program and from the programs it starts
afterwards; nothing happens when it is not set. To remove one only for a single program, leave it
out of that program's environment with `-NAME` in the `env` of [`exec`](#processexeccommand-args-input-folder-env)
or [`spawn`](#processspawncommand-args-input-output-error-folder-env).

### `process.envList()`

`envList(): string[]`: every variable as `"NAME=value"`, sorted.

```aevium
import * as process from internal.process

print(process.env("SURELY_NOT_SET_42"), process.env("PATH") != null)
process.setEnv("MY_SETTING", "on")
print(process.env("MY_SETTING") ?? "?", process.envList().includes("MY_SETTING=on"))
print(process.pid() > 0, process.cwd().length > 0)
```

```text
null true
on true
true true
```

## Input

These read the program's standard input: what is typed, or what another program or file sends
in (`type data.txt | app` on Windows, `app < data.txt` on Linux).

### `process.readLine()`

`readLine(): string || null`: the next line without its line break (`\n` or `\r\n`), or `null` at
the end of the input. Unlike the built-in `input()`, it tells an empty line (`""`) from the end.
Bytes that are not UTF-8 become U+FFFD (`�`), so such a line is a line, not the end.

### `process.readAll()`

`readAll(): string`: everything that is left of the input, as text (bytes that are not UTF-8
become U+FFFD).

### `process.readBytes(count, ms?)`

`readBytes(count: integer, ms?: integer): u8[] || null`: up to `count` bytes (fewer only at the end
of the input; `[]` there). With a time limit `ms` (milliseconds) it waits at most that long for the
first byte: then it gives what has come in by then (up to `count`, at least one byte), `[]` at the
end, or `null` when nothing came in time. `ms` 0 only looks; no `ms` (or one below 0) waits as long
as it takes, and the result is never `null` (`readBytes(4)!`). A later `readLine` or `readAll` goes
on where it stopped: nothing read ahead is lost.

```aevium stdin=first\r\nsecond\n\nlast
import * as process from internal.process

let count = 0
while (true) {
    const line = process.readLine()
    if (line == null) {
        break
    }
    count += 1
    print(`${count}: [${line}]`)
}
```

```text
1: [first]
2: [second]
3: []
4: [last]
```

## Output

### `process.write(text)`

`write(text: string)`: writes text to standard output **without** adding a line break (unlike
`print`), for prompts and progress on one line.

### `process.writeBytes(data)`

`writeBytes(data: u8[])`: writes bytes to standard output as they are, for programs whose output is no text: a picture, packed data, sound.
What `print` and `write` held back comes before them, and nothing is added or changed, on Windows neither.

```aevium
import * as process from internal.process
import * as compress from internal.compress
import * as text from internal.text

// av run pack.av > hello.gz
process.writeBytes(compress.gzip(text.toBytes("hello\n")))
```

### `process.writeErr(text)` and `process.printErr(text)`

`writeErr(text: string)` writes to the *error output* (standard error) without a line break;
`printErr(text: string)` adds one. The error output is the channel for messages that are not
results: it still shows on the screen when the normal output goes to a file.

### `process.flush()`

`flush()`: makes sure everything written so far is really sent out now. This happens anyway before
input is read and when the program ends; call it when another program is watching the output.

### `process.isTerminal(stream?)`

`isTerminal(stream?: integer): boolean`: whether a stream goes to a terminal window rather than
a file or another program: `1` standard output (the default), `2` standard error, `0` standard
input. Use it to decide whether to print colors or progress bars.

```aevium
import * as process from internal.process

process.write("loading")
process.write("...")
process.write(" done\n")
process.printErr("this goes to the error output")
print(process.isTerminal())
```

```text
loading... done
false
```

(Run from a console window, the last line would be `true`; here the output goes to a file.)

## Other programs

Both functions start the program directly, not through a shell: each argument reaches it exactly
as written, with no quoting or `*` expansion. To use shell features (`&&`, `|`, `>`), run the
shell itself: `cmd /c ...` on Windows, `sh -c ...` elsewhere. Never put text from outside (a name, a file, a request) into a
shell's command line: pass it as an argument of the program.

A command without a folder is looked up in the folders of `PATH`, never in the current folder; `./tool` starts the one that is
there. An empty command, or the character U+0000 in a command or an argument, is an error.

On Windows a batch file (`.bat`, `.cmd`) is run by `cmd.exe`, which reads the arguments once more by its own rules. They are
quoted for it, so `&`, `|`, `%` and quotes in them stay text; an argument with a line break is refused, as is a batch file whose path
has `%` or `^` in it.

### `process.run(command, args)`

`run(command: string, args: string[]): string`: runs the program, waits for it, and gives back
what it wrote to standard output. Stops your program with an error if it cannot be started
(``cannot run `x`: program not found``) or if it ends with a failure code
(`` `cmd` failed with exit code 2``).

### `process.exec(command, args, input?, folder?, env?)`

`exec(command: string, args: string[], input?: string, folder?: string, env?: string[]): integer`:
runs the program and gives back its **exit code**, without treating a failure code as an error.
`input` is sent to its standard input; `folder` is its working folder; `env` changes its variables: `"NAME=value"` adds one
(or replaces the inherited one) and `"-NAME"` removes an inherited one (`["-NO_COLOR", "HOME=/tmp"]`;
the removals come first, so a name both removed and set is set). Errors only when it cannot be started.

The optional arguments must be given in order (`exec(cmd, args, "text")`); naming one, as in
`exec(cmd, args, input: "text")`, is not accepted yet (error E0315 asks for the others).

### `process.lastOutput()` and `process.lastError()`

`lastOutput(): string` and `lastError(): string`: what the program started by the latest `exec`
wrote to its standard output and its error output. Ask in the task that called `exec`: each task has its own latest command, so two
that run commands at the same time do not get each other's text.

```aevium
import * as process from internal.process

const shell = process.platform() == "windows" ? ["cmd", "/c"] : ["sh", "-c"]
print(process.run(shell[0], [shell[1], "echo hi"]).trim())

const code = process.exec(shell[0], [shell[1], "echo out && echo err 1>&2 && exit 3"])
print(code, process.lastOutput().trim(), process.lastError().trim())

for (const cmd of ["exit 2"]) {
    try {
        print(process.run(shell[0], [shell[1], cmd]))
    } catch (e) {
        print(e.message.includes("exit code 2"))
    }
}
try {
    print(process.run("no_such_program_xyz", []))
} catch (e) {
    print(e.message)
}
```

```text
hi
3 out err
true
cannot run `no_such_program_xyz`: program not found
```

## A program that keeps running

`run` and `exec` wait for the program to end. `spawn` starts it and goes on: this program writes
to it and reads from it while it runs, line by line or byte by byte, and waits for it later (or
never: a program left running).

### `process.spawn(command, args, input?, output?, error?, folder?, env?)`

`spawn(command: string, args: string[], input?: string, output?: string, error?: string, folder?:
string, env?: string[]): integer`: starts the program and gives a **handle** (an integer) for the
calls below. `input`, `output` and `error` say where each of its three streams goes:

- `"pipe"`: this program writes its input (`writeTo`) or reads its output (`readLineFrom`, `readBytesFrom`);
- `"inherit"`: this program's own, usually the terminal (its output shows up between this program's lines);
- `"null"`: nothing comes in, what it writes is dropped.

By default input and output are pipes and errors go to the terminal (a pipe that nobody reads fills
up and then stops the program, and its messages are usually meant for the person). `folder` and
`env` are `exec`'s (`"NAME=value"` adds, `"-NAME"` removes an inherited variable). Errors as `exec`: ``cannot run `x`: program not found``, and
``process.spawn: `pipes` is not a stream mode: use "pipe", "inherit" or "null"``.

Every task may use the handle, also several at the same time: one may write to the program while another reads its output and a third
waits for it. Each stream serves one call at a time. The program gets none of this program's sockets and files.

A program none of whose streams is `"inherit"` holds nothing of this program: it keeps running
after this program ends, and whoever reads this program's output does not wait for it. On Windows it
also gets no console window. Never calling `wait` leaves it running ("in the background").

### `process.writeTo(child, text)` and `process.closeInput(child)`

`writeTo(child: integer, text: string)`: sends text (UTF-8) to its input; an error when its input is
not an open pipe or when the program has ended (``process.writeTo: the program has ended``). It waits
until the program has taken all of it; what the program writes meanwhile is kept for `readLineFrom` and
`readBytesFrom`, so a long text to a program that answers while it reads does not stop them both.
`closeInput(child: integer)` ends its input: a program that reads to the end then goes on or finishes.

### `process.readLineFrom(child, stream?, ms?)` and `process.readBytesFrom(child, max, stream?, ms?)`

`readLineFrom(child: integer, stream?: integer, ms?: integer): string || null`: waits for the next
line it writes, without the line break (`\n` or `\r\n`); `null` at the end. `stream` 1 (the default)
is its output, 2 its errors (which must be `"pipe"`). `readBytesFrom(child: integer, max: integer,
stream?: integer, ms?: integer): u8[] || null`: waits for data and gives up to `max` bytes of it; an
empty array at the end. For `ms`, see [time limits](#time-limits); without it `readBytesFrom` is never
`null` (`process.readBytesFrom(c, 100)!`).

### `process.wait(child, ms?)` and `process.kill(child)`

`wait(child: integer, ms?: integer): integer || null`: closes its input, waits for it to end and gives
its exit code (-1 if it was stopped by a signal). What it wrote that was not read is dropped (so it
never stops on a full pipe), and the handle is released: using it again is an error. With a time limit
`ms` it gives `null` when the program has not ended by then, and then does nothing else: its input
stays open, nothing is dropped, and the handle can still be used. Without `ms` it is never `null`
(`process.wait(c)!`). `kill(child: integer)` stops it at once; `wait` then gives a code other than 0.

```aevium
import * as process from internal.process

// `sort` reads every line, then writes them in order
const sort = process.spawn("sort", [])
for (const fruit of ["pear", "apple", "fig"]) {
    process.writeTo(sort, fruit + "\n")
}
process.closeInput(sort)
while (true) {
    const line = process.readLineFrom(sort)
    if (line == null) {
        break
    }
    print(line)
}
print("sort ended with", process.wait(sort))
```

```text
apple
fig
pear
sort ended with 0
```

### Time limits

`readLineFrom`, `readBytesFrom`, `wait` and `readBytes` (the program's own input) take a last,
optional `ms`: how many milliseconds to wait at most. When nothing came (or the program has not
ended) in that time they give `null`, and the program can do something else and ask again; `0` only
looks. `readLineFrom` gives `null` also when only part of a line has come: the part is kept for the
next call. Without `ms`, or with one below 0, they wait as long as it takes. So one loop can serve
several programs and its own input, a little at a time:

```aevium
import * as process from internal.process

// `sort` writes nothing before its input ends
const sort = process.spawn("sort", [])
process.writeTo(sort, "pear\napple\n")
print("before the end:", process.readLineFrom(sort, 1, 100))
process.closeInput(sort)
print("then:", process.readLineFrom(sort, 1, 5000))
print("ended:", process.wait(sort, 5000))
```

```text
before the end: null
then: apple
ended: 0
```

## Counting allocations

### `process.allocCount()` and `process.allocBytes()`

`allocCount(): integer`: how many blocks of memory the program has taken from its runtime so far;
`allocBytes(): integer`: how many bytes they asked for. Both only grow (freeing changes nothing), so
the difference of two readings is what the code between them allocated. Counting costs about one
addition per allocation; `av profile` uses them for its `allocs` and `bytes` columns. On the
interpreter they count the interpreter's own allocations; on JS both are always 0.

```aevium
import * as process from internal.process

const before = process.allocCount()
const words: string[] = []
for (const i of 0..100) {
    words.push(`word ${i}`)
}
print("allocated:", process.allocCount() > before, process.allocBytes() > 0)
```

```text
allocated: true true
```

## Where it works

All of it on the interpreter, JS (Node) and native targets, with the same results. In a browser,
`platform()` is `"browser"` and there are no arguments, environment or other programs. In
stand-alone WebAssembly (`--os wasi`), `run`, `exec` and `chdir` end with an error, and `spawn` and
the calls on its handles and `exePath` are refused when the program is built (as on `-t arm64` for
now). Programs without an operating system cannot use this module. A read from a child waits: on the
interpreter other tasks run meanwhile; in native code and the own x86 targets the task waits alone.
The time limits work everywhere `spawn` does, but JS (Node) refuses a time limit on the program's own
input (`readBytes(count, ms)`) when it runs. `allocCount` and `allocBytes` are refused when the program
is built for `-t arm64` and stand-alone WebAssembly, and are 0 on JS.

See also: [built-in functions](builtins.md) (`print`, `input`), [internal.fs](internal-fs.md),
[errors](errors.md#exit-codes), [tools](tools.md) (`av run -- args`).
