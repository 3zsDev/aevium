# Tools: the `av` command

> **In short.** `av` is the one program for everything: `av app.av` runs a file, `av run` /
> `av build` / `av check` run, build or only check it (`-t` chooses the [target](targets.md)),
> `av serve` shows a web page while you work on it, `av test` and `av bench` run tests and
> benchmarks, `av profile` shows where a program's time goes, `av size` what takes the room in a
> firmware image, `av fmt` formats code, `av new` makes a
> project, `av fix` updates it to a new language version, `av internal` and `av doc` show
> documentation, `av explain` explains an error code, `av asm` / `av link` build low-level code,
> and `av lsp` serves editors. Without arguments, `av` starts the REPL.

**On this page**

- [All commands](#all-commands)
- [`av run`](#av-run), [`av build`](#av-build), [`av check`](#av-check), [`av serve`](#av-serve)
- [`av test`](#av-test), [`av bench`](#av-bench), [`av profile`](#av-profile)
- [The build cache](#the-build-cache)
- [`av fmt`](#av-fmt), [`av new`](#av-new), [`av init`](#av-init), [`av fix`](#av-fix)
- [`av internal`](#av-internal), [`av doc`](#av-doc), [`av explain`](#av-explain)
- [`av repl`](#av-repl), [`av lsp`](#av-lsp), [`av install`](#av-install), [`av version`](#av-version)
- [`av asm`](#av-asm), [`av link`](#av-link), [signing](#signing-windows-programs---sign-av-cert), [`av size`](#av-size), [`av regs`](#av-regs)
- [Options](#options)
- [Environment variables](#environment-variables)
- [Exit codes](#exit-codes)

## All commands

| Command | Does | Example |
|---|---|---|
| `av` / `av repl` | the interactive REPL | `av repl` |
| `av app.av [-- args]` | run a file with the interpreter (same as `av run app.av`) | `av app.av -- one two` |
| `av run [file] [-t target] [-- args]` | run a file, or the project's entry file | `av run app.av -t x86` |
| `av build [file] [-t target] [-o dir]` | build into a folder (default `dist/`; default target: Aevium's own backend for this computer) | `av build app.av -o out` |
| `av run --app <page.avp> [-- options]` / `av build --app <page.avp>` | run or build a page as a program with its own window, without a browser ([apps](apps.md)) | `av build --app index.avp` |
| `av check [file]` | report errors and warnings without running | `av check app.av` |
| `av serve [folder\|page.avp]` | build a web page and serve it on this computer | `av serve --port 8081` |
| `av debug [file] [--commands f] [-- args]` | run a file in the debugger: breakpoints, stepping, variables ([debugging](debugging.md)); `-t x86` (32-bit) or `-t x86 --arch x86_64` for the compiled program; `--dap` for editors | `av debug app.av` |
| `av test [file\|folder] [text]` | run the `testX` functions that something changed for (`--all`: every one) | `av test tests average` |
| `av bench [file\|folder] [text]` | time `benchX` functions (`--save` / `--compare` a run) | `av bench tests --time 50` |
| `av profile [file] [-- args]` | run a file and show where its time went: per function and per line, and the hot call paths (`--folded`, `--trace`; `-t native` / `-t x86` sample a compiled program) | `av profile app.av --top 10` |
| `av fmt [files...] [--check]` | format code | `av fmt --check` |
| `av new <name>` | make a new project folder | `av new site --web` |
| `av init [folder]` | make an existing folder (default: this one) a project | `av init` |
| `av fix [--check]` | update a project to this `av`'s language version | `av fix --check` |
| `av fix --static [path...]` | write down every type and switch to static typing ([below](#av-fix---static)) | `av fix --static` |
| `av internal [module]` | list the built-in library, or one module | `av internal fs` |
| `av doc [file\|folder] [--out dir]` | documentation from `/** */` comments, as Markdown pages and an index | `av doc src --out docs/api` |
| `av explain <CODE>` | explain an error code | `av explain E0301` |
| `av install <address>[@version]` | add a package from a git host, fetch it, write the lock ([packages](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store)) | `av install https://example.org/someone/colors@1.2` |
| `av install <name>[@version]` | look a name up in your package index, then `av install <address>` | `av install colors` |
| `av index [<address>\|clear]` | show, set or remove your package index (a git repository of `names/<name>` files) | `av index https://example.org/team/index` |
| `av search <word>` | list the names in your package index that contain the word, with their descriptions | `av search color` |
| `av fetch` | get exactly the packages of `control/package.lock`, `control/pylib.lock` and `package-lock.json` | `av fetch` |
| `av update [name]` | move packages to the newest versions `package.avm` allows | `av update colors` |
| `av remove <package>...` | take packages out (`npm:` / `pylib:` too; `--global`) | `av remove colors` |
| `av install npm:<package>[@version]...` | install npm packages (`package.json` of the project) | `av install npm:lodash@4` |
| `av install pylib:<package>[@version]...` | install Python packages into the project's venv (`.aevium/env/python`; [environments](projects-and-settings.md#environments-npm-and-python-packages)) | `av install pylib:requests` |
| `av install --global <package>...` | install into the shared environment `~/.aevium/env` (`av i` is short for `av install`) | `av i --global npm:lodash` |
| `av asm <file.S> -o <file.o>` | assemble x86, ARM or RISC-V assembly | `av asm boot.S -o boot.o` |
| `av link -o <image> <file.o>...` | link object files into an image | `av link -o kernel.elf boot.o main.o` |
| `av size <image.elf> [--top N]` | what takes the room in a linked image | `av size dist/hello.elf` |
| `av regs <file.svd\|file.regs\|headers.h> [-o file.av]` | turn register descriptions into `raw` types ([register generator](registers.md)) | `av regs device.svd -o device.av` |
| `av lsp` | the language server for editors | `av lsp` |
| `av cert <name> -o <key.pem>` | a key and a self-signed code-signing certificate, to test `av build --sign` ([signing](#signing-windows-programs---sign-av-cert)) | `av cert "Test Signer" -o key.pem` |
| `av version` | the version of `av` and of the language (also `av --version`, `av -V`) | `av version` |
| `av help [command]` | the help text, for all of `av` or one command (also `-h` / `--help` after the command) | `av help serve` |

## `av run`

`av run app.av` runs a file with the interpreter; `-t js`, `-t wasm`, `-t native`, `-t x86` build
it for that target first and run the result ([targets](targets.md)). Without a file, inside a
project, it runs the project's entry file (`entry` in `control/package.avm`, default
`src/main.av`). Arguments for the program come after `--`: `av run app.av -- one two` (they are
`process.args()`). `av app.av` is short for `av run app.av`.

When the program cannot be compiled, the errors are printed and nothing runs (exit code 1). An
uncaught error while running ends with exit code 101.

## `av build`

`av build app.av -t native` compiles and writes the result into `dist/` (or `-o folder`) without
running it. Without `-t`, `av build` uses Aevium's own backend for this computer (`-t js` writes
JavaScript). Options for other systems: `--os`, `--arch`,
`--freestanding`, `--boot`, `--entry` ([targets](targets.md#building-for-another-system---os---arch),
[low-level](low-level.md#programs-without-an-operating-system---freestanding)).

## `av check`

`av check app.av` reports errors and warnings, and exits with 1 if there is an error, without
running or building anything. It accepts native-only code (raw memory, `asm`) on any machine, so
editors can check low-level files. `--format json` writes the diagnostics as JSON for tools.

## `av serve`

`av serve` builds a web page ([the web side](web.md)) and serves it at `http://localhost:8080`
until you press Ctrl+C. Only your own computer can reach it. Name a page or a folder, or run it
inside a web project:

```text
av new site --web
cd site
av serve
av serve src/index.avp --port 8081
```

When a file changes, the page is built again and open browser tabs reload. `--port n` picks
another port.

## `av test`

Runs every function whose name starts with `test` followed by a capital letter (`testAverage`; the old `test_average` still runs, with warning W0018; no parameters) in the given file, or in the
`.av` files of the given folder, by default the project's `tests/` folder. Each test runs
separately: a failing check stops only that test.

```text
$ av test tests
tests/a_test.av (2 tests)
  ok   testOne 0.1 ms
  FAIL testTwo 0.0 ms
      panic: assertEq failed: expected 2, got 1
       --> tests/a_test.av:3:23
         |
       3 | function testTwo() { assertEq(1, 2) }
         |                       ^^^^^^^^^

      stack trace (most recent call first):
          0: testTwo         at tests/a_test.av:3:23

failures:
    tests/a_test.av: testTwo

test result: FAILED. 1 passed; 1 failed (0.03s)
```

- A text after the folder (or `--filter text`) runs only tests with that text in their name.
- Tests that nothing has changed for are not run again: see [below](#only-what-changed).
- `beforeEach()` and `afterEach()` in a test file run before and after each of its tests.
- `-t js` / `-t native` run the tests on that target.
- The exit code is 1 when a test fails. Checks are in [internal.test](internal-test.md).
- Outside a project, name the folder (`av test tests/`).
- `--coverage` (interpreter only) also says which lines of the project's files ran during the
  tests: per file, the lines run out of the lines that hold code (a line where a statement
  starts), and the total. The test files of the tested folder and the standard library are left
  out. `--coverage-out dir` also writes an annotated copy of each file, `dir/<path>.cov`: before
  every line, how often it ran, `#####` for code that never ran, `-` for a line without code.

```
coverage (lines run / lines with code):
    57.1%      4 / 7      src/mathx.av
    57.1%      4 / 7      total
```

### Only what changed

A test that passed is not run again while nothing it depends on has changed (since `av` 0.11.0):

```text
$ av test
tests/num_test.av (5 tests)
  same 4 tests, nothing they depend on has changed
  ok   testHalf 0.1 ms

test result: ok. 1 passed; 0 failed; 4 the same as before (`--all` runs them too) (0.02s)
```

- A test depends on its own function and everything that can be reached from it: functions, classes, enums, constants,
  the statements outside functions, `beforeEach` and `afterEach`; on the contents of the files it read; on
  `control/config.avc`; and on the version of `av`.
- These always run: a test that failed last time, and one that uses something that changes by itself, such as the clock,
  random numbers, the network, other programs, environment variables, `spawn` or `input`.
- When a test fails and others of its file were left out, the whole file runs: a test may need what an earlier one
  left behind.
- `av test --all` runs every test. Do that before you give a program to others. `--coverage` and `-t <target>` always
  run every test.
- What is remembered is in `.aevium/tests.json` of the project, with a seal made by a key in your home folder (`.aevium/made/tests-key`).
  Without that file every test runs, and so they do when the file came from another computer.

## `av bench`

Times every `benchX` function (a function without parameters, found as `av test` finds
`testX` functions). For each, it first doubles the number of runs until one batch takes about
an eighth of `--time` milliseconds (default 500), then times 7 batches of that size and prints
the median time per run, how far the samples spread around it (`±`), and the batch size.
`--filter` and `-t js|native` work as for `av test`.

```text
$ av bench tests --time 50
tests/a_test.av (1 benchmark)
  benchLoop          13,069 ns/iter  ±3%  (7 x 512 runs)

bench result: ok. 1 measured; 0 failed
```

`--save file` writes the results to a text file (one line per benchmark: file, name,
nanoseconds per run); `--compare file` shows each result against the one saved there: the
change in percent, `faster`, `slower` or `about the same` (a change smaller than the spread of
the samples, or under 2%), and the time before; `(new)` for a benchmark the file does not have.
Compare runs on the same machine and target.

```text
$ av bench tests --save before.txt
$ av bench tests --compare before.txt
tests/a_test.av (1 benchmark)
  benchLoop           9,870 ns/iter  ±2%  (7 x 512 runs)  -24.5% faster (was 13,069)
```

## `av profile`

`av profile app.av` runs the program with the interpreter and, when it ends, shows where the
time went (on stderr; what the program prints stays on stdout):

```text
$ av profile fib.av
610
3

profile of fib.av (1.2 ms measured, 3,949 statements run; exit code 0)

  function                calls    self ms    self   total ms   total      allocs      bytes  defined at
  fib                     1,973        0.8   70.7%        0.8   70.7%          37     5086 B  fib.av:1
  main                        1        0.2   13.4%        1.0   84.6%          16      828 B  fib.av:6
  <lambda fib.av:8:46>        3        0.0    0.4%        0.0    0.4%          11      832 B  fib.av:8

  hottest lines
    49.1%        0.6 ms        1,973 runs  fib.av:2  if (n < 2) { return n }
    13.5%        0.2 ms          986 runs  fib.av:3  return fib(n - 1) + fib(n - 2)
    10.0%        0.1 ms            1 runs  fib.av:9  print(xs.length)
```

- **calls**: how often the function (or lambda) was called. **self**: the time of its own
  statements; **total**: with everything it called (a recursive function counts once).
- **allocs** and **bytes**: the heap allocations made while its own statements ran: the values
  it makes (objects, arrays, strings) and what the interpreter needs to run it (call scopes).
- **hottest lines**: the time of each line's statements, and how often the line ran.
- `--top n` shows `n` functions (default 20) and half as many lines.
- `--folded stacks.txt` also writes every call path with the microseconds of its own code
  (`<top level>;main;work 1234`), the input of flame-graph tools (`flamegraph.pl`, `inferno`,
  speedscope). `--trace trace.json` writes a Chrome trace: every call as a bar on a time line
  (`chrome://tracing`, ui.perfetto.dev); a trace stops after 4 million events.
- The program runs about 1.5 to 2 times slower while it is profiled, and the times are those of
  the interpreter, not of a compiled program: compare functions with each other. `av run` pays
  nothing for the profiler (it uses the debugger's hooks, which are off).
- A program that ends with `process.exit` is reported too. Arguments for the program come
  after `--`.

The interpreter's report ends with the **hot call paths**: the call tree from the top, as far as
each call took at least 5% of the time (the time with everything it called, and `self` where the
function's own code took 5% or more).

### Compiled programs: `-t native` and `-t x86`

`av profile -t native app.av` builds the program through C (into `.aevium/profile/` next to the
file), `av profile -t x86 [--arch x86_64] app.av` with Aevium's own x86 backend, runs it, and
stops it about once a millisecond (all its threads) to note where it is and who called it:

```text
$ av profile -t x86 --arch x86_64 chain.av
profile of chain.av (x86 backend, 64-bit, 1045 ms; 919 samples of 1 thread, one round every 1.1 ms; built in 624 ms; exit code 0)

  function      samples    self ms    self   total ms   total
  inner             919     1045.8  100.0%     1045.8  100.0%

  hot call paths (time with the callees, calls over 5%)
   100.0%     1045.8 ms  (program start) __image_start
   100.0%     1045.8 ms    (runtime) av_top
   100.0%     1045.8 ms      main
   100.0%     1045.8 ms        outer
   100.0%     1045.8 ms          inner  (self 100.0%)
```

The tables are those of the interpreter (self and total time, the same hot paths, `--folded`
for flame graphs), with **samples** in place of the calls; there are no allocation counts and no
line times, and `--trace` is for the interpreter. A function the C compiler put inside its
caller counts for the caller (the profile build keeps C functions apart unless the C says
`inline`). Time in the system's libraries is one `(system libraries)` entry.

| Route | Windows x86-64 | Linux x86-64 |
|---|---|---|
| `-t native` | Microsoft C compiler; names from the linker's map file; stacks from the `.pdata` unwind data | `cc` (or `AEVIUM_CC`) with `-fno-omit-frame-pointer`, `-no-pie`; names from the symbol table; stacks from the frame pointers |
| `-t x86 --arch x86_64` | names from the object file, stacks from the frame pointers (the system's DLLs by their `.pdata`) | names from the program's symbol table, frame pointers |
| `-t x86` (32-bit) | the same (the program runs under WoW64) | the same |

How it samples: Windows stops each thread (`SuspendThread`) and reads its registers and memory
from `av`; Linux uses `ptrace` (the profiler is the program's parent; `PTRACE_O_TRACECLONE`
brings the threads along) and reads `/proc/<pid>/mem`. Neither needs anything in the program.
On Windows a thread whose samples never reach the program's own code is left out of the report:
those are the loader's and the thread pool's threads, which Windows starts when the program
loads a library, and they wait for the whole run.
On Linux the shared libraries the program loaded (the C library: `qsort`, `memcpy`, ...) keep no
frame pointers: the walk reads their unwind data (`.eh_frame` of each library file named in
`/proc/<pid>/maps`) to go from a sample inside one, or from a function of the program it calls
back (`qsort`'s comparison), out to the program's caller, so the whole chain from `main` stays
(`main;outer;inner;qsort;(system libraries);compare`); arm64 Linux (`-t arm64`, run on an arm64
computer) reads the same tables with arm64's registers. A 64-bit Windows program walks out of
the system's DLLs (`ucrtbase`'s `qsort`, `ntdll`, `kernelbase`, ...) by their `.pdata` unwind data
the way Windows itself does (epilogues and half-done prologues too); 32-bit Windows DLLs have no
such tables but keep `ebp` frames, which the walk follows. Where the call chain cannot be read
(a library or runtime routine without a frame) the walk looks in the stack for the address of
the call into the program; a chain that cannot be followed ends there and the rest of the
callers is missing for that sample. Not covered yet: other processors (`av profile` refuses
them), macOS, a sample inside a signal handler on arm64, and a Windows C-route program built
with `AEVIUM_CC` (the map file is Microsoft's).

## The build cache

`av build` and `av run` of a program or app for x86, arm64 or native code note every file they read
and look for. When all of them are as they were, and the command, the `AEVIUM_*` settings and `av`
itself are the same, the program is taken from the cache before anything is read or checked, and the
warnings of that build are shown again. A build that uses Python or JavaScript modules, C libraries,
`--link`, `--boot`, `--layout`, `--sign`, `--shared`, `--freestanding` or another system is always
made again. `--no-cache` turns this off. `av run --app` of a page without scripts takes the program another such page already
built, kept in `~/.aevium/cache/shared`.

A native program (`-t native`, also under `av run` and `av test`) whose generated C is the same
as at its last build, with the same C compiler (`AEVIUM_CC`), `AEVIUM_CFLAGS`, options
(`--release`, a window program) and version of `av`, is not compiled again: the program made
then is copied. The C compiler is most of a native build:

| Program (Windows, MSVC; a busy machine) | `av check` | `-t native`, compiled | `-t native`, cached |
|---|---|---|---|
| a tour of the whole language | 0.12-0.18 s | 4.0 s | 0.2 s |
| the test vectors of the symmetric cryptography | 0.38 s | 35-49 s | 0.49 s |
| the shop app (`av build --app`) | 1.9 s | 39 s | 2.1 s |

(On a quiet machine the compiled builds took 1.6 s, 9.7 s and 30 s, and `av check` of the shop
app 0.05 s.) A cached build costs about what `av check` costs plus writing the C file.

The cache is the folder `.aevium/cache/<project>-<hash>/native/` in your home folder (one
folder per project, or per program folder outside a project; next to `.aevium/tools` and
`.aevium/packages`), with one entry per program. It is never kept inside the project: a folder
that came from elsewhere could otherwise bring a "cached program" of its own that a build would
hand out without compiling. `--no-cache` (for one command) or `AEVIUM_CACHE=off` turns it off;
without a home folder (`HOME` / `USERPROFILE`) it is off. Programs for another system (`--os`, `--arch`) and
freestanding ones are not cached yet. A changed program is compiled whole: the C of a program
is one file today.

The own backends (`-t x86`, `--arch x86_64`, `-t arm64`) keep two more things in the folders
`<target>-obj/` and `<target>-image/` of the same project folder of the cache (for example `x86-win64-image`):
the object file the assembler made and the program the linker made. The key is a hash of the
generated assembly text, the tool and its arguments (the contents of files it reads, such as
boot code, count; the place of the output does not), the version, size and time of this `av`
file, and the text of the built-in tools. A hit copies the kept program and runs neither the
assembler nor the linker (it was 72 s for a program that calls `http.get` on `-t x86`, 19 s on
`--arch x86_64`: generating the assembly is about 0.6 s of it). The program is still
generated every time (that is how the key is made), and a freestanding image with boot code
keeps only its object. Same switches as above: `--no-cache`, `AEVIUM_CACHE=off`. To clear it,
delete the `.aevium/cache` folder of your home folder.

`AEVIUM_TIMING=1` makes `av build` and `av run` print one line per step to stderr
(`read+parse modules`, `check`, `generate (with prune)`, `write .S`, `assemble`, `link`,
`C compile`, `total`, each in milliseconds; `(cached)` marks a step the cache did). The own
backends read and check the program twice (the second time with the target's library code).

## `av fmt`

Formats `.av` files: indentation (four spaces, or `[format] indent` of the file's project: a
number of spaces, or `"tab"`), spacing around operators and after commas, and a `;` at the end of
each simple statement (declarations, expressions, `return`, `throw`, `break`, `continue`,
imports, `type`), as Prettier writes them for TypeScript. Semicolons stay optional in source;
the formatter writes them. Not given a `;`: a statement that ends with a block (`if`, `for`,
`while`, `try`, `function`, `class`, `enum`), and the last expression of a block,
which is the block's value (`x + 1` at the end of a function), because a `;` would make it
nothing. A `;` already written stays; a file with a syntax error gets no new ones. The result
is checked to read as the same program, and formatting twice changes nothing. Without files, the
whole project. `--check` only reports which files would change (exit code 1 if any). It does not
yet rearrange lines (a `}` at the end of a line stays there), and it never splits a line: with
`[format] line_width`, it lists the lines that are longer, to be broken by hand.

## `av new`

`av new demo` makes a project folder `demo/` with `control/package.avm`, `control/config.avc`,
`src/main.av`, an example module and test, `.gitignore` and `README.md`
([projects and settings](projects-and-settings.md)).

## `av init`

`av init` makes the folder you are in a project. It writes only the basics:

```text
control/package.avm     what the project is (named after the folder)
control/config.avc      how its code is read, every setting with its default
src/main.av             a main() that prints one line
```

- A file that is already there is left as it is, so it is safe in a folder that has code. When
  `control/package.avm` exists, no `src/main.av` is added (the project may start elsewhere).
- `av init folder` does the same in that folder, and creates it if needed.
- Compared with `av new name`: `new` needs a new or empty folder and also adds an example
  module, a test, `.gitignore` and `README.md`.
- In a folder with the older `aevium.toml`, use `av fix` instead.

## `av fix`

Updates a project's code and control files to the language version this `av` reads, and sets
`language = "..."` in `package.avm` ([language versions](projects-and-settings.md#language-versions-and-av-fix)).
`--check` (or `--dry-run`) lists the changes and writes nothing (exit code 1 if something would
change). Outside a project: `av fix <file|folder> --from <version>`.

### `av fix --static`

Writes down every type the compiler has worked out, at each place where
[static typing](types.md#static-and-dynamic-typing) asks for one, and switches the code to static
typing. (Since `av` 0.10.0.)

```aevium
const names = ["Ada", "Bob"]
for (const name of names) {
    print(name)
}
print(names.map(n => n.length))
```

becomes

```aevium
"use static"

const names: string[] = ["Ada", "Bob"]
for (const name: string of names) {
    print(name)
}
print(names.map((n: string) => n.length))
```

```text
Ada
Bob
[3, 3]
```

| Command | What it does |
|---|---|
| `av fix --static` | the project of this folder |
| `av fix --static src/main.av` | one file, which is checked as a program of its own |
| `av fix --static src/main.av src lib` | the program `src/main.av`, and every file of the folders `src` and `lib` that it reaches |
| `av fix --static src` | every file of the folder; the files that no other one imports are the programs |
| `--dry-run` | writes nothing and lists every type with its place |

- A program is checked as `av check` does it, and the options that say what it is built for count:
  `-t`, `--arch`, `--os`, `--board`, `--freestanding`, `--strict`, and the folders of
  `AEVIUM_LIB_DIR`. Files that a program imports but that are not among the files and folders named
  stay as they are.
- Both sides of an `if (comptime ...)` get their types in one run. A file behind `{arch}` or `{os}`
  in an import is only seen in a run for that target: run it once for each. A later run adds what
  the ones before could not see, and changes nothing where nothing is missing.
- A type is written with the names the file has: the name itself, `m.Name` where the file has
  `import * as m`, or else a name added to the file's imports.
- Nothing else in the file changes: spaces, comments and line ends stay.
- The program is checked again with the types in it, as static typing, and compared with what it
  was, statement by statement. A type with which it would not compile, or would mean something
  else, is taken back; if that does not help, the file is put back as it was.
- When every file of a project is done, `typing = "static"` is set in `control/config.avc`.
  Otherwise each file that is done gets the line `"use static"`, after the
  [settings it starts with](projects-and-settings.md#first-line-settings-for-one-file-use-).

At the end it lists the places it left, with the reason, and the files they keep from static typing.
The exit code is 0 when nothing was left, else 1. It leaves a place when

- the type is private to another file: `export` it there, and run the command again;
- the type cannot be imported in that file (a file of a library cannot import one of a program);
- the code is used with different types: a function that uses `fieldsOf<T>()` or a type operator is
  compiled once for each type, and a default method of an interface once for each class;
- no program of the run compiles the code, such as a generic function with `fieldsOf<T>()` that
  nobody calls;
- the type would change what the code does. In `const x = 7 / 2 * 1.5` the division is one of whole
  numbers and `x` is 4.5; with `: number` written, 7 and 2 are `number`s too and it would be 5.25
  (write `div(7, 2) * 1.5`). In `const print = (s: string) => { print(s) }` the inner `print` is the
  built-in one, and with a written type the variable itself;
- the value never comes (`const x = panic("...")`), so there is no type.

## `av internal`

`av internal` lists the modules of the built-in library (`av std` and `av module` are older spellings that still work); `av internal fs` lists one module's functions with
their types and a line of documentation each:

```text
$ av internal time
internal.time  The clock: `now()`, `clock()` and `sleep(ms)`.

  time.now(): integer
      Milliseconds since 1970-01-01 UTC (wall-clock time).
  ...
```

## `av doc`

Writes Markdown documentation from the `/** ... */` comments of a file, a folder or the project
(its `src/` folder when no file is named): one page per file, and with `--out dir` (or `-o dir`)
also an `index.md` that lists the pages and every name. Without `--out` the pages are printed.

```text
$ av doc --out docs/api
wrote 2 pages and index.md to docs/api
```

A page has:

- the file's description: the `//!` lines at its top;
- every exported constant, type alias, type (`class`, `value class`, `enum`,
  `interface`) and function, with its signature (as the editor shows it on hover) and the `/** */`
  comment above it (JSDoc style: ` * ` before each line; `///` is an ordinary comment). In a file that exports nothing, everything at the top level is shown, except
  `main`;
- for a type, its public fields and methods (`private` ones are left out), and under it each
  member that has a `/** */` comment of its own;
- after each entry, links to the other documented types its signature names, on the same page
  or on another file's page (`See also: [Unit](units.md#unit)`).

For a file `units.av` that starts with `//! Units of length.`, `av doc units.av` prints this
(shortened: on the page each signature is a whole `aevium` code block):

```text
# units

Units of length.

## Types

### Unit

    enum Unit { Meter, Foot }

A unit of length.

## Functions

### describeUnit

    function describeUnit(u: Unit): string

The unit's name.

See also: [Unit](#unit)
```

A page is named after the file's path inside the folder being documented, with `.` for `/`:
`src/geometry/shapes.av` is `geometry.shapes.md`. `av doc internal.csv` prints the page of a
library module written in Aevium. A file that does not compile is reported and left out (the
exit code is then 1).

## `av explain`

`av explain E0364` prints what an error means, why it is an error, how to fix it, and an example.
See [error codes](error-codes.md).

## `av repl`

`av` alone (or `av repl`) starts an interactive session: type a line of Aevium and see its value.
`:help` lists the commands, `:quit` leaves. (`av --no-color` alone prints the help instead of
starting the REPL.)

```text
$ av
Aevium 0.11.2 - type :help for help, :quit to leave
>>> 1 + 2
3
>>> const x = 5
>>> x * 2
10
```

## `av lsp`

The language server for editors (the Language Server Protocol over standard input and output):
errors as you type, hover information (types, sizes and layouts), completion, signature help,
go to definition, references, renaming, and formatting. The VS Code extension in `editors/` starts
it. Ready-to-copy setups for other editors are in `editors/neovim/`, `editors/helix/`,
`editors/sublime/` and `editors/emacs/`, each with a README of where the files go (not tested
on real installs yet).

Pages and styles get the errors of their links, and warnings for styles, elements and attributes no
browser knows. In a project with `[build] kind = "app"` they also get what `av check --app` warns about
(what an app does not draw or show), and web scripts may import the modules a
program has, such as `internal.fs`.

On a large project a change inside a function body is fast: only the bodies of the files that
changed are checked again, against the declarations of all the files, and what the server said
about the other files is kept from the last whole check (also with tasks, typed `json.parse`,
generic interfaces and `<const N>`). A whole check runs instead when a declaration changes, a file
is added or removed, an import fails to load, or a change asks for other `<const N>` copies or
other copies of generic interfaces than before; and on every change of a program with
compile-time code that calls a function or sizes a declaration (a `comptime function`, `T[N]` in a
parameter or a field; `if (comptime target.os == "linux")` and `embed("file.txt")` are fine), with
templates (a generic function that reflects on its type parameter, type operators such as `keyof`
or `Partial<P>`), with a copy of a generic interface that is written only inside a function body
of another file, or with generic code that needs a copy of a generic interface that no source
writes.

When several changes of one file arrive while an earlier one is checked, only the newest text is
checked. A request the editor cancels (`$/cancelRequest`) is left out, or stops a search through the
project. The server gives memory back when nothing has come for a second and a half, and it never takes
more than 4 GB: if a program needs more, the server drops what it kept and tries once more, then ends
with a message that says so, and the editor starts it again. The variable `AEVIUM_LSP_MEMORY` sets another limit in
MB (0: none), `AEVIUM_LSP_TIMING=1` prints the time and memory of each step on standard error.

## `av install`

`av install https://example.org/someone/colors` adds a package from a git host to the project:
`colors = { git = "...", version = "<newest>" }` under `[dependencies]`, fetched with what it
uses, and written into `control/package.lock`; `av install <address>@1.2` asks for `version = "1.2"`
(the newest `1.x.y` from 1.2.0). `av fetch` gets exactly what the lock says, `av update [name]`
moves to the newest versions the manifest allows, `av remove <name>` takes one out
([packages from git](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store)).

`av install colors` (a bare name) looks the name up in your package
index (`av index <address>` sets it; there is no default), prints the address it stood for and
adds that address as above ([the index](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store)).
`av install npm:lodash` installs npm packages (with npm, in the project's folder: its `package.json` and
`node_modules`) for `import ... from npm.lodash`; `av install pylib:requests` installs a Python package into
the project's venv (`.aevium/env/python`, made on first use) for `import ... from py.requests`. A bare word is
never npm or Python. Words of every kind can be mixed in one command. `--global` installs into the shared
environment in the home folder instead (`--project` the opposite; `[packages] install` decides when neither is
given); outside a project `av install` needs `--global` or that setting. npm and Python packages run no code of their own
when they are installed; `--scripts` allows it for the ones named. `av i` is short for `av install`;
`av add`, the older name, only says to use `av install`. Where the packages go, the setting and the Python and
Node `av` downloads when there is none: [environments](projects-and-settings.md#environments-npm-and-python-packages).

## `av version`

Prints the version of `av` and of the language it reads: `aevium 0.11.2 (language 0.9)`.

## `av asm`

`av asm boot.S -o boot.o` assembles x86 assembly (AT&T syntax; 16-, 32- and 64-bit code with
`.code16` / `.code32` / `.code64`) into an ELF object file. `--64` makes a 64-bit object file;
`--listing` prints the bytes each line became. 64-bit code has every form a code generator
needs, with the same bytes and relocations as GNU as and clang (where those two differ, mostly
as clang; `call name@PLT` is taken;
`@GOTPCREL` is refused: images are linked statically). Written in Aevium. See
[low-level](low-level.md#the-aevium-assembler-and-linker-av-asm-av-link). A file with a
`.thumb` or `.syntax unified` line (or `av asm --thumb file.S`) is ARM Thumb code for Cortex-M
instead (GNU unified syntax, the same bytes as clang's), assembled by `tools/asm_arm.av`.
`--arm64` (or an `.arch armv8` line) assembles 64-bit ARM code, and `--riscv` or `--rv64` (or an
`.option` line, or `-march=rv...`) RISC-V code.

```text
av asm boot.S -o boot.o --64 --listing
av asm start.S -o start.o --riscv
```

## `av link`

`av link -o image.elf a.o b.o` links x86 object files into an image at a fixed address.
Options: `--base address` (default 1 MiB), `--entry name` (default `_start`), `--first section`
(default `.multiboot`), `--format elf|elf32|elf64|binary|pe|pe64|efi|dll|so|macho`,
`--import dll:Name,...` (for `pe`). Written in Aevium.

More options of `av link`:

| Option | Meaning | Example |
|---|---|---|
| `--export name,...` | (`--format dll` or `so`) the functions the shared library offers; a DLL also needs `--entry` (its `DllMain`) | `av link -o lib.dll lib.o --format dll --export add --entry DllMain` |
| `--layout link.avc` | take sections, addresses and symbols from a layout file | `av link -o app.elf boot.o app.o --layout link.avc` |
| `--float-abi soft\|single\|double` | (ARM) refuse object files built for another way of passing floating-point values | `av link -o app.elf app.o --float-abi soft` |
| `--tls-slot name` | (32-bit `.so`) the word that receives the offset of the thread-local word | `av link -o lib.so lib.o --format so --export run --tls-slot slot` |
| `-s` | leave the symbol table out | `av link -o app.elf app.o -s` |
| `--noexecstack` | an ELF program that says it runs nothing on its stack (PT_GNU_STACK; `av build` gives it for Linux programs) | `av link -o app app.o --noexecstack` |
| `-q` | print nothing on success (also `av asm`) | `av link -o app.elf app.o -q` |

`--format pe` makes a Windows program, 32-bit or 64-bit as the object files are (`pe64` asks
for 64-bit). Windows functions are called through `__imp_Name` (`call *__imp_WriteFile(%rip)`
in 64-bit code); each comes from kernel32.dll unless `--import` names another DLL. Other options:
`--subsystem console|windows` (a window program has no console of its own), `--stack bytes`
(16 MiB by default). A 64-bit program is loaded at 0x400000 and keeps its memory below 2 GiB,
so code may hold addresses in 32 bits; `--aslr` lets Windows load it anywhere instead (it then
holds only 64-bit and `%rip`-relative addresses). 64-bit ELF objects may read addresses
through the GOT (`name@GOTPCREL(%rip)`): the linker makes one in the read-only data.

Every Windows program and DLL carries what an ordinary Windows linker writes, with true values:
the DOS stub, a time stamp made from the file's bytes (the same input gives the same file; a REPRO
debug entry says so), the checksum, a version block (`--product name`, `--product-version 1.2.3`;
`av build` passes the project's `[package] name` and `version`) and, in a program, an `asInvoker`
manifest. A 64-bit one also has an exception table, so that Windows can walk the stack through
its routines (debuggers, crash dumps, `RtlCaptureStackBackTrace`): the `.pdata` sections of the
objects, whose fields `.long name` the linker fills in as addresses relative to the image, sorted;
`av build` writes them, with their `.xdata`, for each routine that makes a frame (`push %rbp;
mov %rsp, %rbp`, also after pushing registers) and each one that starts by pushing registers and
then leaves `%rsp` alone. An
x86-64 one also has a load configuration: its size, every other field 0 (no security cookie, no
control-flow guard). Imports by name have hint 0 (Windows then looks the name up): a hint is the
name's place in one build of the DLL, and the system's DLLs change it with every Windows release.

## Signing Windows programs: `--sign`, `av cert`

```text
av cert "Test Signer" -o key.pem                                   a key and a self-signed certificate, for tests
av build app.av -t x86 --arch x86_64 --os windows --sign key.pem   a signed 64-bit program
av build lib.av -t x86 --os windows --shared --sign key.pem        a signed 32-bit DLL
```

`--sign key.pem` gives a UEFI application (`--uefi`), or a Windows program or DLL (32- or 64-bit) of
the x86 target, an Authenticode signature, the kind `signtool` writes: the SHA-256 hash of the file
in a PKCS #7 signature, at the end of the file, with the checksum computed again. The PEM file holds
the private key (an unencrypted `PRIVATE KEY`, `RSA PRIVATE KEY` or `EC PRIVATE KEY`: RSA of 2048
to 4096 bits, or EC on P-256 or P-384), the certificate that belongs to it, and any chain
certificates after it. The certificate must be for code signing (extended key usage codeSigning)
and inside its dates; otherwise the build stops with E0970 before anything is written. The key is
read from its file on each build and goes nowhere else (not into the build cache, a log or a
message); the cache keeps only unsigned files and signing runs on every build that asks for it.
The same program, key and certificate give the same signed bytes (no signing time is written). In
a signed 32-bit file the linker version reads 0.10 instead of 0.01 (the same release): Windows
looks for no signature in a 32-bit file whose linker version is below 2.50.

Without a time stamp a signature stops being valid when its certificate expires. `--timestamp
<url>` (with `--sign`) asks the RFC 3161 time-stamp server at that `http://` or `https://`
address for one: only the SHA-256 hash of the signature value leaves your computer (never the key
or the program), but it goes to that server on every build, which is why nothing is sent without
the option. The request (`application/timestamp-query`, with a random nonce, asking for the
server's certificate) waits at most 30 seconds for the answer; the token must say "granted", be
for that hash and nonce, be a signed TSTInfo, and be signed by the certificate it carries, which
must be for time stamping (whether that certificate's root is trusted is left to Windows or
`osslsigncode`). It is stored where `signtool /tr` puts it (the unauthenticated attribute
1.3.6.1.4.1.311.3.3.1). An `https://` server's certificate is checked as `internal.tls` checks
any server's (TLS 1.3 or 1.2): it must chain to a trusted root (the system's, or those of the PEM
file named by the environment variable `SSL_CERT_FILE`, e.g. a company's own CA) and be for the
address's host. A server that cannot be reached, is not trusted, refuses, or answers for another
request stops the build with E0970 and no file is written. Such a build is not reproducible (the time stamp
differs each time); the unsigned file inside is the same.

`av cert <name> -o <file>` writes a new RSA key (3072 bits, from the system's secure random
source) and a self-signed code-signing certificate for it (CN=`<name>`, valid for three years) into
one PEM file; it does not overwrite a file, and on Linux and macOS only you can read the file. Such a
certificate is for tests: no one else trusts it, so Windows reports the signature as made by a root
it does not trust (`Get-AuthenticodeSignature`: `UnknownError`). A certificate from a certificate
authority is used the same way, with its key and chain in one PEM file.

The signing is done by a tool written in Aevium that is part of `av`, like `av link`.

Not done:

- a default time-stamp server (`--timestamp` always names one);
- a second signature in the same file, page hashes, and `.msi` / `.cab` files;
- programs of other targets (`-t native`, `-t arm64 --os windows`) and macOS programs (their ad-hoc
  signature is a different thing).

`--needed lib.so.6:name,name` (once for each library; ELF) makes a dynamic Linux program: it adds
PT_INTERP (`/lib/ld-linux.so.2`, in 64-bit code `/lib64/ld-linux-x86-64.so.2`), DT_NEEDED for
each library, a symbol table, an empty hash table and a GOT slot for each name, which the system's
dynamic linker fills in at the start (relocations GLOB_DAT, `DT_BIND_NOW`). Code reads a slot as
`__imp_name` (`call *__imp_cos`), as in a Windows program. A name no library has stays 0 (weak
reference); a missing library stops the program at its start.

It links ARM (Thumb) objects too, into an ARM ELF image; in a
`--layout` file, `load = "after"` keeps a section's bytes after what is stored before it while
it runs at its `at` address (firmware's `.data`: in flash, copied to RAM; `__load_data` is where).

Both tools are Aevium programs that are part of `av`. A build step runs each as a process of its
own, so its memory is freed when the step ends; an error of the input (bad assembly, an undefined
symbol: `asm error: ...`) is shown once and `av` ends with the tool's exit code.

## `av size`

`av size image.elf` shows what takes the room in a linked image, such as
[firmware](firmware.md#sizes-av-size) or a kernel: its sections, what is kept in flash and in RAM,
and the largest functions and data. `--top n` picks how many of those it lists (default 15).

```text
av build hello.av --board lm3s6965evb
av size dist/hello.elf --top 30
```

## `av regs`

`av regs device.svd -o device.av` turns a description of a device's registers (a CMSIS-SVD
file, the own `.regs` format for tables from specifications, or AMD-style `*_offset.h` /
`*_sh_mask.h` headers) into an Aevium module of `raw` types: a type per register with its
fields as bitfields, a type per register block, and constants. `--peripheral NAME` keeps one
SVD peripheral. Written in Aevium (`tools/regs.av`), run like `av asm`. See
[the register generator](registers.md). `--name NAME` names the device in the generated module.

```text
av regs device.svd --peripheral UART0 -o uart.av
```

## Options

| Option | Meaning | Example |
|---|---|---|
| `-t`, `--target interp\|js\|wasm\|native\|x86\|thumb\|riscv\|arm64\|wasi\|circuitpython\|python` | how to run or build (default: `[build] target` in control/config.avc, else the interpreter for `run` and the own backend for this computer for `build`: x86 64-bit or arm64; `-t native` is the C route) ([targets](targets.md)) | `av run app.av -t wasm` |
| `-o`, `--out dir` | the output folder of `build` (default: `[build] output`, else `dist`) | `av build app.av -o out` |
| `--release` / `--debug` | (native) `--release` optimizes harder; `--debug` builds for gdb / Visual Studio (`#line`, debug information; a Linux program of `-t x86`: DWARF, see [debugging](debugging.md#linux-programs-of-the-x86-target)); with neither the build is the fast one as before (a project's `mode = "debug"` is that fast build too); every check stays on ([projects and settings](projects-and-settings.md#configavc-the-language-settings)) | `av build app.av -t native --release` |
| `--os linux\|windows\|macos\|wasi` | build for another system (`-t x86`: `windows`, `linux`, or `macos` with `--arch x86_64`) | `av build app.av --os linux` |
| `--arch x86_64\|arm64\|arm\|x86\|riscv64` | the processor to build for; for firmware a Cortex-M or RISC-V name ([targets](targets.md#building-for-another-system---os---arch)) | `av build app.av -t x86 --arch x86_64` |
| `--freestanding` | no operating system underneath ([low-level](low-level.md#programs-without-an-operating-system---freestanding)) | `av build kernel.av -t x86 --freestanding` |
| `--entry name` | (freestanding) the function to start (default `kernel_main`) | `av build kernel.av -t x86 --freestanding --entry start` |
| `--boot boot.S` | (freestanding) assemble the boot code and link everything into `app.elf` | `av build kernel.av -t x86 --freestanding --boot boot.S` |
| `--boot bios` | (`-t x86 --arch x86_16 --freestanding`) also write a disk image with a BIOS boot sector | `av build loader.av -t x86 --arch x86_16 --freestanding --boot bios` |
| `--kernel file` | (with `--boot bios`) put this file on the disk image after the program | `av build loader.av -t x86 --arch x86_16 --freestanding --boot bios --kernel kernel.elf` |
| `--layout link.avc` | (freestanding) the layout file handed to `av link` | `av build kernel.av -t x86 --freestanding --boot boot.S --layout link.avc` |
| `--heap size` | (freestanding, not firmware) the heap, at least `64K` (default 1M) | `av build kernel.av -t x86 --freestanding --heap 64M` |
| `--stack size` | (run, build: a program on an operating system) the main task's stack, `1M` to `16G` | `av run deep.av --stack 1G` |
| `--shared` | (x86) a DLL or `.so` of the file's `export function`s | `av build lib.av -t x86 --os windows --shared` |
| `--module` | (x86, with `--freestanding`) a kernel module, `name.o` ([targets](targets.md#shared-libraries-kernel-modules-uefi-applications---shared---module---uefi)) | `av build mod.av -t x86 --freestanding --module` |
| `--uefi` | (with `--freestanding`; x86 with `--arch x86_64`, or arm64) a UEFI application, `name.efi` | `av build app.av -t x86 --arch x86_64 --freestanding --uefi` |
| `--board name` | (firmware) the board, which sets the processor and the memory ([firmware](firmware.md)) | `av build hello.av --board lm3s6965evb` |
| `--link file` | (firmware) link a C library or object file into the image; may be repeated | `av build app.av --board lm3s6965evb --link libhal.a` |
| `--app` | (run, build, check) treat the page as an app ([apps](apps.md)) | `av check --app index.avp` |
| `--web` | (new, init) a web page project; (run, build, check) the web site, also when the project says `kind = "app"` | `av new site --web` |
| `--console` | (run, build of an app) keep a console window that shows what `print` writes | `av build --app index.avp --console` |
| `--render file.png`, `--click selector`, ... | options of a built app, given after `--`: draw the page into a file, click an element, and more ([the command line of an app](apps.md#the-command-line-of-an-app)) | `av run --app index.avp -- --click "#more" --render page.png` |
| `--port n` | (serve) the port, default 8080 | `av serve --port 8081` |
| `--strict` | strict mode for this run ([projects and settings](projects-and-settings.md)) | `av check app.av --strict` |
| `--format json` | machine-readable diagnostics | `av check app.av --format json` |
| `--color` / `--no-color` | force colored output on or off (by default, on in a terminal) | `av check app.av --no-color` |
| `-h`, `--help` | the help of a command | `av build --help` |
| `--filter text` | (test, bench) only the functions with this text in their name | `av test --filter average` |
| `--time ms` | (bench) how long to measure each benchmark | `av bench --time 50` |
| `--save file` / `--compare file` | (bench) keep the results, or show the change against kept ones | `av bench --compare before.txt` |
| `--coverage`, `--coverage-out dir` | (test) which lines ran, see [`av test`](#av-test) | `av test --coverage-out cov` |
| `--check` | (fmt, fix) only report | `av fmt --check` |
| `--dry-run` | (fix) the same as `--check` | `av fix --dry-run` |
| `--from version` | (fix, outside a project) the language version the code is written for | `av fix old.av --from 0.6` |
| `--step version` | (fix) only that version's changes; records nothing | `av fix --step 0.7` |
| `--static` | (fix) write down every type and switch to [static typing](#av-fix---static) | `av fix --static` |
| `--names` | (fix, with the changes of 0.7) also rename your own `snake_case` names to `camelCase` | `av fix --step 0.7 --names` |
| `--scripts` | (install, fetch) let the npm and Python packages named, or listed by the project, run code of their own when they are installed ([what an installation runs](projects-and-settings.md#environments-npm-and-python-packages)) | `av install --scripts npm:esbuild` |
| `--global` / `--project` | (install, remove) the shared environment, or the project's | `av install --global npm:lodash` |
| `--out dir` | (doc) write the pages and an index into a folder | `av doc --out docs/api` |
| `--no-cache` | (run, build, test) compile even when the [build cache](#the-build-cache) has the program | `av build app.av --no-cache` |
| `--sign key.pem` | (build, x86 target: Windows programs and DLLs, UEFI applications) an Authenticode signature ([signing](#signing-windows-programs---sign-av-cert)) | `av build app.av -t x86 --os windows --sign key.pem` |
| `--timestamp <url>` | (build, with `--sign`) an RFC 3161 time stamp of the signature from that server; sends the signature's hash to it ([signing](#signing-windows-programs---sign-av-cert)) | `av build app.av -t x86 --os windows --sign key.pem --timestamp http://example.org/tsa` |
| `--commands file` | (debug) read the debugger commands from a file | `av debug app.av --commands steps.txt` |
| `--dap` | (debug) the Debug Adapter Protocol, for editors | `av debug --dap` |
| `--qemu host:port`, `--elf file` | (debug) a kernel that runs in QEMU ([debugging](debugging.md)) | `av debug --qemu 127.0.0.1:1234 --elf kernel.elf` |
| `--folded file`, `--trace file`, `--top n` | (profile) see [`av profile`](#av-profile); `--top` also for `av size` | `av profile app.av --folded stacks.txt` |

The options of `av asm`, `av link` and `av regs` are with those commands:
[`av asm`](#av-asm), [`av link`](#av-link), [`av regs`](#av-regs).

## Environment variables

| Variable | Used for |
|---|---|
| `NO_COLOR` | set to anything: no colors in the messages (as `--no-color`) |
| `AEVIUM_CC` | the C compiler for the native target (`clang`, `gcc`, a path, or `zig` for `zig cc`) |
| `AEVIUM_CFLAGS` | extra options for that C compiler (for example `-DAEVIUM_HEAP_SIZE=...` in freestanding builds) |
| `AEVIUM_CACHE` | `off` turns the [build cache](#the-build-cache) off |
| `AEVIUM_CACHE_DIR` | the folder of the build cache (default `.aevium/cache` in your home folder) |
| `AEVIUM_TIMING` | `1` prints the time of each build step to stderr (see [the build cache](#the-build-cache)) |
| `AEVIUM_PACKAGES` | the folder packages from git hosts are kept in ([packages](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store)) |
| `AEVIUM_MAX_PACKAGES`, `AEVIUM_MAX_PACKAGES_MB` | how many packages a project may bring in, and how large they may be together |
| `AEVIUM_PYTHON` | the Python for `py.` imports, `av install pylib:...` and `-t python` |
| `AEVIUM_DOWNLOADS` | a folder that already has the files `av` would download ([environments](projects-and-settings.md#environments-npm-and-python-packages)) |
| `AEVIUM_BOARD_LIBS` | `off`: no [board libraries](circuitpython.md#libraries-on-the-board) next to a CircuitPython program |
| `AEVIUM_LSP_MEMORY`, `AEVIUM_LSP_TIMING` | the memory limit in MB and the timing of the [language server](#av-lsp) |
| `AEVIUM_GC_STRESS` | `1` makes native programs collect garbage constantly (for testing the collector) |

Programs made with Aevium read these when they run:

| Variable | Used for |
|---|---|
| `AEVIUM_HOSTS`, `AEVIUM_RESOLV_CONF`, `AEVIUM_DNS_PORT` | the files and the port host names are looked up with ([internal.net](internal-net.md)) |
| `AEVIUM_GPU` | which graphics system [internal.webgpu](internal-webgpu.md) uses: `vulkan`, `d3d12` or `warp` |
| `AEVIUM_D3D12_DEBUG`, `AEVIUM_D3D12_HLSL` | `1`: Direct3D's own checks; the HLSL of each shader ([internal.gpuD3d](internal-gpuD3d.md)) |
| `AEVIUM_ALSA_DEVICE` | the sound device on Linux ([internal.playback](internal-playback.md)) |
| `AEVIUM_BROWSER_PROFILE` | where [internal.browser](internal-browser.md) keeps cookies and storage |
| `AEVIUM_BROWSER_DARK`, `AEVIUM_BROWSER_REDUCED_MOTION` | `1`: its pages see a dark color scheme, or a wish for less motion |
| `AEVIUM_AV` | the `av` that [internal.appTest](internal-appTest.md) starts |
| `AEVIUM_APP_TRACE`, `AEVIUM_REDRAW` | what an [app](apps.md) prints or shows about its drawing |

## Exit codes

| Code | Meaning |
|---|---|
| 0 | success |
| 1 | `av` could not do it: compile errors, failed tests, files to format (`--check`) |
| 2 | the command line is wrong: an unknown command, or an unknown or incomplete option |
| 101 | the program stopped on an uncaught error or panic |
| other | the program's own `process.exit(code)` |

See also: [targets](targets.md), [projects and settings](projects-and-settings.md),
[error codes](error-codes.md).

## Hiding errors and warnings in the editor

Some code is wrong on purpose: a test that must not compile, an example of a mistake. An editor can leave its
errors and warnings out, by their code (since `av` 0.10.0):

| Where | How |
|---|---|
| on one line | `// av-ignore E0301` at the end of the line, or in a comment line above it |
| in one file | `// av-ignore-file E0301` in a line of its own, anywhere in the file |
| in a project | VS Code: `aevium.hideProblems` in the folder's settings, such as `["E0301", "W0011"]` |
| everywhere | VS Code: `aevium.hideProblems` in your user settings |

- Several codes: `// av-ignore E0301, W0019`.
- The comments work in `.av` and `.avw` files. For pages and styles (`.avp`, `.avs`) use the setting.
- VS Code offers all four at the light bulb of an error, and its status bar shows how many are hidden in the file.
- A folder's settings count once you trust the folder. They cannot hide W0019, a forced `fs.removeAll`: a comment
  or your user settings can.
- Other editors send the codes when they start `av lsp`: `initializationOptions: { "hideProblems": ["E0301"] }`.
- Only the editor hides them. `av run`, `av build` and `av check` report every error, and a program with an error
  is not built. For warnings there, see `warnings` in [the settings](projects-and-settings.md).
