# Known limits

What does not work in Aevium yet, or costs more than you would expect. The differences between
the targets (numbers, text, messages) have a table of their own in
[Targets](targets.md#known-differences-between-targets).

## Debugging and profiling

| Limit | What you see |
|---|---|
| Programs made by plain `av build` print no stack trace | when they stop: the message and the place. Run the program with `av app.av`, build it with `-t native`, or use `av debug` for the calls that led there |
| No PDB files on Windows and no debug information on macOS from the own backends (`-t x86`, `-t arm64`) | WinDbg, Visual Studio and lldb show no names or lines. [`av debug`](debugging.md) works on Windows |
| A lambda shows only the variables it uses | in the debugger of compiled programs, the other variables of the function that made it cannot be shown |
| A call inside the debugger's `print` can be refused | when another task holds the runtime's lock at that moment: take one `step` and try again |
| `av profile` covers no firmware (`-t thumb`, `-t riscv`) and no compiled macOS programs | it refuses with one line |
| Profiles can miss some callers | on 32-bit Windows for a sample inside a DLL function without a frame, on arm64 for one inside a signal handler |

## Memory

| Limit | What you see |
|---|---|
| Free memory in pieces under 16 KiB between living objects is not given back to the system | a program that needed much memory once, with survivors spread over it, stays larger than what it holds |
| The collector works in small steps, to keep pauses short | in programs that drop most of their memory again and again, the peak can be about twice that of a collector that stops the program (`AEVIUM_X86_GC_INC=0` or `AEVIUM_ARM64_GC_INC=0` at build time selects that one) |
| Firmware uses the simpler collector that stops the program | heaps there are a few KiB to a few MiB |
| Windows: the last pieces of a finished task's memory stay reserved | some memory stays committed in programs that start many tasks |

## Speed

| Limit | What you see |
|---|---|
| The editor checks the whole project again after a change when it uses templates or compile-time code | several seconds per change in projects of 100 thousand lines; without them well under one second |
| A change to a web script (`.avw`) compiles an app's whole engine again | `av run --app` takes about 40 seconds then. A changed page or style compiles nothing |
| `net.waitAny` looks at every socket on every call | servers with thousands of open connections pay for each of them, most of all on Windows (use HTTP/2 or a proxy in front) |
| `join` of a very long array that does not hold strings is slow on arm64 | make strings first: `xs.map(x => string(x)).join(",")` |
| Numbers of millions of decimal digits | reading and printing them with `internal.bigint` takes minutes |

## The language

| Limit | What you see |
|---|---|
| Generic types behind `any` | on the interpreter, JS and wasm, a value made by `new`, a copy or JSON can pass as another instance of its generic type when it is read through an `any` or an interface; compiled programs stop with a message |
| `==` of two enum values of different generic types, both held in `any` | can be `true` on the interpreter, JS and wasm; `false` in compiled programs |
| A generic function as a plain value (`const f = id`) | works on the interpreter, JS and wasm; compiled programs refuse it (E0910): write a lambda that names the types |
| `xs.sort()` of numbers with a NaN (not a number) among them | the order differs between the targets, and on JS, wasm and Python the other numbers can end up out of order: take the NaN out first, `xs.filter(x => !Math.isNan(x))` |
| `toUpperCase` and `toLowerCase` on firmware | a small table: Georgian, Cherokee, ligatures and some others keep their case |

## Networking

| Limit | What you see |
|---|---|
| The web server answers with at most 256 worker tasks | when all of them wait (for a database, say), further requests queue |
| `net.writeWithin` makes the socket non-blocking while it runs | another task that reads the same connection at that moment can see "would block" |
| Map and Set keys on firmware | the secret that protects their order from chosen keys does not come from a random source there; do not put many keys from outside into one Map |

## Packages and platforms

- There is no public package index. Packages come from git hosts (`av install https://...`), npm and
  PyPI.
- Windows: files and folders whose full path is longer than about 250 characters are not opened ("The filename or
  extension is too long"). This holds for `av` and for the programs it makes.
- Linux programs of the own backends (`-t x86`, `-t arm64`) and 32-bit Windows programs always load at the same address. The
  system still picks the places of their stacks, heap and C libraries anew at every start, and no memory of the program can
  be both written and run. Code that calls C with memory that came from outside is harder to attack when built with
  `-t native`: there the C compiler of the system decides, and most make programs that load anywhere.
- Not run on real devices yet: programs for Windows on ARM, and app windows on macOS. macOS programs are tested on
  Apple Silicon only (Intel programs through Rosetta 2).

See also: [targets](targets.md), [error codes](error-codes.md), [low level](low-level.md).
