# Debugging

`av debug` runs a program in the interpreter and lets you stop it where you want, go through it
line by line, and look at (and change) its variables. The same debugger works in a terminal and
in VS Code (or any editor that speaks the Debug Adapter Protocol).

- [Starting](#starting)
- [An example](#an-example)
- [Commands](#commands)
- [Breakpoints](#breakpoints)
- [Stepping](#stepping)
- [Frames and variables](#frames-and-variables)
- [Expressions and `set`](#expressions-and-set)
- [Errors](#errors)
- [Tasks](#tasks)
- [Compiled programs](#compiled-programs)
- [In VS Code](#in-vs-code)
- [Other editors](#other-editors)
- [Outside debuggers (gdb, lldb, Visual Studio)](#outside-debuggers-gdb-lldb-visual-studio)
- [What the debugger cannot do](#what-the-debugger-cannot-do)

## Starting

```console
av debug app.av                       debug a file
av debug app.av -- one two            the program gets the arguments `one` and `two`
av debug                              inside a project: its entry file (control/package.avm)
av debug app.av --commands steps.txt  the commands come from a file (one per line)
```

The debugger loads and checks the program as `av run` does (errors stop it before it starts),
shows a prompt, and waits: `run` starts the program, and it runs until a breakpoint, an error, or
its end. `--strict` and `--color` / `--no-color` work as for `av run`.

The program's output and input work as usual. In a terminal, the program and the prompt share
the keyboard: what the program asks for with `input()` is typed after its question, the
commands after `(av)`. With `--commands file`, the commands come from the file and the program
reads its input from the terminal (or from a pipe). Commands can also come from a pipe; each one
is then shown after the prompt, so the output reads like a session. Lines starting with `#` are
comments. At the end of the commands the debugger stops the program and leaves.

The debugger runs the program with the interpreter, or, with `-t x86` (32-bit code) or
`-t x86 --arch x86_64` (64-bit code), as the program the x86 target compiles (see [Compiled programs](#compiled-programs)); other targets
(`-t native`, `js`, `wasm`) are refused with a message. A program behaves the same under the
debugger as with `av run`: the same output, the same errors, the same order of tasks.

## An example

```aevium name=shop.av
class Item {
    declare {
        name: string
        price: number
    }
}

function total(items: Item[], discount: number): number {
    let sum = 0.0
    for (const item of items) {
        sum += item.price
    }
    return sum * (1 - discount)
}

function main() {
    const cart = [Item { name: "tea", price: 3.5 }, Item { name: "cake", price: 4.0 }]
    print(total(cart, 0.1))
}
```

```text
6.75
```

A session (`av debug shop.av`; what you type follows `(av)`):

```console
Debugging shop.av: `run` starts it, `help` lists the commands.
(av) break 9
Breakpoint 1 at shop.av:9
(av) run
Breakpoint 1, total at shop.av:9:9
   9 |         sum += item.price
(av) where
* #0  total            at shop.av:9:9
  #1  main             at shop.av:16:11
(av) locals
Locals:
  item: Item = Item { name: "tea", price: 3.5 }
  sum: number = 0.0
Parameters:
  items: Item[] = [Item { name: "tea", price: 3.5 }, Item { name: "cake", price: 4.0 }]
  discount: number = 0.1
(av) print sum + item.price
sum + item.price = 3.5
(av) inspect item
item: Item = Item { name: "tea", price: 3.5 }
  name: string = "tea"
  price: number = 3.5
(av) next
Breakpoint 1, total at shop.av:9:9
   9 |         sum += item.price
(av) print sum
sum = 3.5
(av) delete 1
Deleted breakpoint 1.
(av) break 11 if sum > 5
Breakpoint 2 at shop.av:11 if sum > 5
(av) continue
Breakpoint 2, total at shop.av:11:5
  11 |     return sum * (1 - discount)
(av) set discount = 0.5
discount = 0.5
(av) continue
3.75
The program ended with exit code 0.
```

Each time the program stops, the debugger says why and where (function, `file:line:column`) and
shows that line. The exit code of `av debug` is the program's.

## Commands

| Command | Short | Does |
|---|---|---|
| `run` | `r` | start the program |
| `continue` | `c` | go on to the next breakpoint (or error, or the end) |
| `step` | `s` | go to the next line; into a function that line calls |
| `next` | `n` | go to the next line of this function; calls run without stopping |
| `finish` | `fin` | go on until this function has returned, then stop in the caller |
| `until [file:]line` | `u` | go on to that line (stopping earlier at a breakpoint) |
| `break [file:]line [if condition]` | `b` | a breakpoint on a line |
| `break name [if condition]` | `b` | a breakpoint on a function: `add`, `Point.area`, or `area` (that method of every type) |
| `break` | `b` | list the breakpoints, and what happens at errors |
| `delete [number]` | `d` | remove a breakpoint; without a number all of them |
| `catch uncaught\|all\|none` | | stop at errors nothing catches (the default), at every error, or at none |
| `where` | `bt` | the call stack, innermost first; `*` marks the selected frame |
| `frame number` | `f` | select a frame (its variables, its expressions); `up` / `down` move by one |
| `locals` | | the variables of the selected frame |
| `globals` | | the top-level variables of the file the frame's code is in |
| `print expression` | `p` | work out an expression in the selected frame |
| `inspect expression` | `x` | the same, with the type and the parts of the value |
| `set target = expression` | | give a variable, a field or an element a new value |
| `tasks` | | the tasks and where each one is; `task number` selects one |
| `list [[file:]line]` | `l` | the source around the current line (`->` marks it), or around a line |
| `help` | `h` | the list of commands |
| `quit` | `q` | stop the program and leave |

`step` and `next` before `run` start the program and stop at its first statement. A file is named
as messages show it (`src/util.av`), by the end of its path (`util.av`), or by its full path;
library modules written in Aevium by their name in stack traces (`internal/csv.av`).

## Breakpoints

A breakpoint on a line stops the program before that line runs. A line without code (a comment,
an empty line, a closing `}`) moves the breakpoint to the next line that has code, and the
debugger says which line it is. It stops once each time the program comes to that line: in a
loop, once per round, and in each function that has a copy of the line (a method that classes
inherit). Breakpoints work in every file of the program, also in the library modules written in
Aevium (`break internal/csv.av:40`).

A condition is an Aevium expression of the frame where the breakpoint is (`break 11 if sum > 5`,
`break add if a == b`): the program stops there only when it is `true`. A condition that cannot
be worked out (an error in it) stops the program and says why.

A breakpoint on a function (`break total`) stops at the first line of the function each time it
is called; for a function written with `=>` that is its expression.

## Stepping

`step`, `next` and `finish` go by lines: a line with several statements, or a statement the
compiler writes as several (`const (a, b) = pair`), is one step. `step` goes into functions the
line calls, including functions of other files and of the library modules written in Aevium (but
not into the functions the compiler makes itself); `next` stays in the function (and goes to the
caller when the function returns); `finish` stops at the next line of the caller once the
function has returned. A `for` loop with a head (`for (let i = 0; i < n; i++)`) stops at the head
before each new round.

## Frames and variables

`where` lists the calls that led to the current line. `frame 1` selects the caller; `locals`,
`print` and `set` then work in that frame. The variables come in groups:

- **Locals**: the variables declared so far in the blocks around the current line, innermost
  first (a name that an inner block declares again shows its inner value);
- **Parameters**: the function's parameters, and `this` in a method;
- **Captured**: in a lambda, the variables of the scopes it was made in;
- **Globals** (`globals`): the top-level variables of the frame's file.

Values are shown as `print` shows them inside an array (strings in quotes), with their declared
type (`small: u8 = 200`, `nothing: string || null = null`). `inspect` (and the variables view of
an editor) shows the parts of a value: the fields of objects (also of value types), the elements
of arrays, maps (by key), sets and tuples, the values of an enum variant, and for a lambda the
variables it captured. A `ref` shows the value of the place it names, and its type says which
place: `alias: ref to total = 13`. Compiler-made names (they start with `__`) are not shown.

## Expressions and `set`

`print` (and conditions, and the watch and debug console of an editor) take any Aevium
expression. It is checked and run as if it were written in the program just before the current
line of the frame, so it sees exactly the names that code sees, with their types, and gets the
same error messages:

```console
(av) print xs.map(x => x * count)
xs.map(x => x * count) = [42, 84, 126]
(av) print missing + 1
error: cannot find `missing` in this scope (not found in this scope)
(av) print xs[10]
error: panic: index out of bounds: the length is 3 but the index is 10
```

An expression may call functions of the program, and those may change things; a panic or an
uncaught error inside it is reported and leaves the program where it was. The first expression
at a place takes a moment (the program is checked again); later ones are quick.

`set target = expression` assigns, with the rules of the language (an `integer` written where a
`number` is expected becomes a `number`). The target is a variable, a field (`set p.x = 9`), an
element (`set xs[0] = 5`), or a `ref` (which changes the place it names). Unlike the program, the
debugger may also change a `const` or a parameter.

## Errors

By default the program stops where an error starts that no `catch` will take: a panic (an index
out of bounds, a failed `assert`, `x!` on null, ...) or a `throw`. All the frames are still there,
so `where`, `locals` and `print` show the state that led to the error; `continue` then ends the
program with its usual report. `catch all` also stops at errors that a `catch` will take, `catch
none` never stops at errors.

## Tasks

A program with tasks (`spawn`, `parallel`) has one call stack per task. When the program stops,
the debugger says which task stopped (`[task 2] work at ...`); `tasks` lists every task with its
state (stopped, ready, waiting, not started) and where it is, and `task 0` selects the main task
(then `where`, `locals` and `print` work on its frames).

Breakpoints stop in any task. `step`, `next` and `finish` stay in the task that stopped: the other
tasks run on as usual, but the program stops again only in that task (or at a breakpoint). The
debugger does not change the order in which tasks take turns.

## Compiled programs

```console
av debug app.av -t x86                            the 32-bit program the x86 target makes
av debug app.av -t x86 --arch x86_64              the 64-bit program
av debug app.av -t x86 --commands steps.txt -- one two
```

`av debug -t x86` builds the program with Aevium's own x86 backend (32-bit code, as
`av build -t x86` does; `--arch x86_64` for 64-bit code), with debug information, into
`.aevium/debug-x86/` (64-bit: `.aevium/debug-x86_64/`) next to the file (a second session of the
same program at the same time builds into the next free folder, `debug-x86_64-2`, ...: a session
never overwrites a program another one runs), and runs it under the system's debugging interface (`ptrace`
on Linux, the debug API on Windows, where a 32-bit program is a WoW64 process; x86-64
computers). Both word sizes show the same sessions: the same commands, output and editor's view
(one engine, `compiler/debug_native.av`, reads the program's data by the word size). The commands
are the ones above:

- breakpoints on lines and functions (also with `if`), `catch`, `run`, `continue`, `step`,
  `next`, `finish`, `until`, `where`, `frame`, `up`, `down`, `list`, `tasks` (each task is a
  thread of the program);
- `locals`, `globals` and `inspect` show whole and sized numbers, numbers with a fraction,
  booleans, strings, arrays, `T || null`, objects of classes and `value class` values, objects
  of `raw` and `packed` types (read where their C layout puts each field, also `value class`
  values stored in place and fixed-size arrays of any element), enums
  (plain, with data, generic), tuples, maps, sets, `ref`s (`ref to total`), functions (`<fn>`,
  `<fn name>`; a lambda's parts are what it captured), channels and tasks, and what an `any`
  or a union holds (also an object of a generic class), as the interpreter shows them, however
  deep they nest; a value that holds itself shows `<cycle>` where it comes again;
- `print`, conditions and watches take names, fields (`p.x`, `pair._1`), elements (`xs[2]`),
  `.length`, `.size`, `m.get("key")` and `m.has(key)` of maps and sets, literals, `!`, `-`,
  arithmetic, comparisons, `&&`, `||` and brackets (a `ref` reads as what it names);
- `print` (and the editor's console and watches) calls the program's own top-level functions and
  the methods of its classes (`print area(3, 4)`, `print shape.area(2)`, through the class the
  object really is), in 32- and 64-bit programs on Linux and Windows: the arguments are numbers,
  booleans, strings (literals or what the debugger works out), `null`, and objects, arrays, maps
  and sets named by a variable, a field or an element (passed as themselves, so a change the
  function makes to them stays; a `value class` value is passed as a copy, made by the program's
  own copy routine as at its own calls); the result is any value. The function runs in the stopped
  thread alone (the program's other threads wait), with the collector held off meanwhile, and
  what it changes stays (as in the interpreter). A panic, an error nothing in the call catches, a
  crash or 2 seconds without a return end the call with one line, and the program is put back as
  it was before it. In a program with tasks the call runs in the thread that stopped, a
  task's or the main one, while the others stay stopped; it is made only when no thread holds a
  lock of the runtime at that moment (else one line says which, "step once and try again"), and
  a call that would use a channel, start, wait for or wake a task, or sleep is stopped at that
  point, before it takes a lock or waits ("the call would wait for another task: it was stopped
  ..."). On Windows a stopped task may also hold a lock of the system (the process heap's, the
  loader's) that the debugger cannot see, so there the call never enters the system: it is
  stopped at the door of every function of Windows the program imports but plain memory and clock
  calls, and of the task runtime's routines that take such a lock ("the call would enter the
  system (`WriteFile`) ...: it was stopped ..."; a called function that prints or makes a channel
  is stopped so). Not made: in a Windows program with tasks that loads C libraries, at a stop at an error, with a `value class` argument of a type the program
  never copies (its build has no copy routine), an array or object written in the call (`f([1, 2])`), generic functions, `ref` and `...`
  parameters, methods of `raw`, `value` and generic classes, and the library's functions; a
  condition, a hover and `set` never call (each refusal is one line);
- `set` changes a variable, a field or an element (`set p.x = 9`, `set xs[1] = 0`, `set alias = 3`)
  that holds a number, a boolean or a string (a new string is put in a 64 KiB room of the debug
  build, `avdbg_scratch`; the room is not given back);
- a panic, a `throw` and a crash of the program stop in the debugger with its stack (a panic in
  a task shows the task's own frames and place); the program's own error report (message and
  place) follows on the error output;
- tasks are threads: `tasks` lists them with the numbers they were first seen under (the order
  the debugger first saw their threads, kept when an earlier one ends); a task's state is what
  its record in the program says: `not started` until its code has taken its arguments,
  `waiting` while it waits (a channel, `wait`, `select`, a time limit), else `ready`; a task in
  `sleep` (which the record does not show) is `waiting` by where its thread is; the one that
  stopped is `stopped`.

What it does not do, or does differently: the calls named above, and `set` of
whole objects, arrays, maps or enums; a
value nested more than 10 000 levels deep, or one that shows more than 50 000 objects, arrays,
maps and functions (objects that hold each other in many ways), ends in `<...>` there, and
`print` of a path into that part says it is not read; a lambda lists only the
variables it uses (in the interpreter's order), the interpreter everything in the scopes
around it, because the compiled program keeps no others; tasks run really in parallel, so
the run order of tasks is the system's (a session that must match the interpreter needs a
program whose tasks wait for each other), and a state can differ from the interpreter's for a
moment: a task just woken is `ready` before the system runs it, a task waiting in `input()` or
in C code is `ready`, a thread that has not yet stored its record is `not started`, one that has
finished but not yet ended its thread is `ready`, and one whose sleep goes through deep system
code may read `ready`; stepping
into the library's code; other processors and macOS. The debug build is separate from
`av build`'s: it keeps loop variables in the stack frame and puts no small function in its
caller, so its code may differ a little.

`av debug app.av -t arm64` debugs a program of the arm64 backend on an arm64 Linux computer (the
build goes to `.aevium/debug-arm64/`) with the same engine and commands. Calls inside `print` are
made there as in 64-bit x86 programs (arguments in the registers x0-x7 as the arm64 backend passes
them, the collector held off by the debug build's `av_gc_in`), but not in a program with tasks
(its task runtime does not say which threads hold its locks) and not with a `value class`
argument (an arm64 program copies such a value in place, with no routine to call): one line each.

## In VS Code

The Aevium extension (0.13 and later) contributes the debugger `aevium`:

- **F5** on an `.av` file debugs it (no `launch.json` needed); so do the Debug button in the
  editor title, the **Debug** lens above `main`, and `Aevium: Debug File` (Ctrl+Alt+D).
- Breakpoints are set in the editor's margin; right-click one to add a condition. Function
  breakpoints (in the Breakpoints view) take the names `break` takes. **Uncaught Errors** and
  **All Errors** in the Breakpoints view are `catch uncaught` / `catch all`.
- The call stack shows one thread per task. Variables show the groups above; a value's parts
  open under it, and a value can be changed in place (Set Value). Watch expressions and the Debug
  Console take any expression; hovering a name shows its value (hovers only read names, fields and
  elements, they never run code). An assignment typed in the Debug Console (`total = 99`) is done
  like `set`.
- The program's output goes to the Debug Console. While the program runs (for example, waiting in
  `input()`), a line typed in the Debug Console is sent to the program as its input. With
  `"console": "integratedTerminal"` the program runs in VS Code's terminal instead.

A launch configuration (`.vscode/launch.json`) may say:

```json
{
    "type": "aevium",
    "request": "launch",
    "name": "Debug the app",
    "program": "${workspaceFolder}/src/main.av",
    "args": ["--verbose"],
    "cwd": "${workspaceFolder}",
    "stopOnEntry": false,
    "console": "internalConsole",
    "env": { "MODE": "test" }
}
```

Without `program`, the project's entry file is debugged. The extension starts the same `av` it
uses for everything else (`aevium.compilerPath`). `"target": "x86"` debugs the program the x86
target compiles, as `av debug -t x86` does: 32-bit code when `"arch"` is left out or `"x86"`,
64-bit code with `"arch": "x86_64"` (`av debug -t x86 --arch x86_64`).

## Other editors

`av debug --dap` speaks the [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/)
on standard input and output. It supports `launch` (with `program`, `args`, `cwd`, `env`,
`stopOnEntry`, `noDebug`, `console`, `strict`, `target`, `arch`), line, conditional, function and exception
breakpoints, `threads` (tasks), `stackTrace`, `scopes`, `variables`, `evaluate`, `setVariable`,
`continue`, `next`, `stepIn`, `stepOut`, `pause`, `source` (for library modules, which have no
file), `exceptionInfo`, `terminate` and `disconnect`. Lines and columns start at 1. The program
runs in a process of its own, whose output arrives as `output` events.

## Outside debuggers (gdb, lldb, Visual Studio)

A program built for the native target with `--debug` (`av build app.av -t native --debug`) can be debugged with the
C debuggers too, at the level of the `.av` source. For such a build, the C file gets `#line` marks that name your `.av` files and lines, and the C compiler
writes debug information (`-Og -g` for gcc and clang; `/Z7` and a `.pdb` next to the program for
Visual Studio's compiler). With no word, the build is the fast one as before (no `#line`, no
debug information); `--release` is the fastest. The three cases:

| Command | Result |
|---|---|
| `av build app.av -t native` | fast build, no debug information |
| `av build app.av -t native --debug` | for a debugger: `#line`, debug information, little optimization |
| `av build app.av -t native --release` | fastest, no debug information |

```console
av build app.av -t native --debug -o dist
gdb dist/app
(gdb) break util.av:3
(gdb) run
(gdb) bt
(gdb) next
```

- Breakpoints are set by `file.av:line`, and the backtrace shows `.av` files and lines for
  your code. The file paths in the debug information are the absolute paths of the files when
  the program was built. If the program is debugged on another computer, tell gdb where the
  sources are: `set substitute-path /old/folder /new/folder`.
- In Visual Studio, open the `.exe` (File, Open, Project/Solution) or use "Debug, Attach", and
  set breakpoints in the `.av` files.
- `next` and `step` move by `.av` line. Library files written in Aevium show with their own
  names. Code the compiler writes itself (helpers, the runtime in C) shows as lines of the
  generated `.c` file, which stays next to the program.

What you see is the generated C, not Aevium:

- Functions have their C names: `f_triple$1` for `triple` (the `$1` tells files apart),
  `m_Item_total` for the method `total` of `Item`. Variables are `v_` plus their name
  (`v_sum`). In gdb, quote names with `$`: `break 'f_triple$1'`; a breakpoint by file and line
  avoids it.
- A `number` is a C `double`, an `integer` a `int64_t`: `print v_a` shows `5`.
- A string is a pair: `{p = pointer to the bytes, len = number of bytes}`; `print v_s.p`
  shows the text (up to `len` bytes: the text is not ended with a zero byte).
- An array is a pointer to `{data, len, cap, esz}`: `print *v_xs` gives the length;
  `print *(long*)v_xs->data@3` shows the first three elements of an `integer[]` (use the C
  type of the elements: `double` for `number[]`).
- The first local in every function, `av__f`, is the bookkeeping for the stack trace of
  errors; ignore it.
- A variable can show `<optimized out>` after its last use: the C compiler does not keep it.
- Not for every target: only `-t native` for this computer, and the Linux programs of the x86
  target (below). Builds for another system (`--os`, `--arch`), firmware, and the other own
  backends (`arm64`, ...) have no debug information of this kind (use `av debug` for those, see
  [Compiled programs](#compiled-programs)).
- Windows programs of the x86 target give memory they no longer need back to the system (its pages
  are decommitted), and the collector may later test a word that points into such a page, or
  look through the rest of a block freed while it was marking: the program's own exception
  handler carries that read on. An outside debugger (WinDbg, Visual
  Studio) attached to such a program may show these as first-chance access violations (inside
  `av_is_block` or `av_mark_range`); continuing, with the exception passed to the program, is
  right. `av debug` passes them on by itself.

### Linux programs of the x86 target

```console
av build app.av -t x86 --arch x86_64 --os linux --debug -o dist
gdb dist/app
(gdb) break util.av:3
(gdb) run
(gdb) bt
(gdb) next
(gdb) info locals
```

A Linux program made by Aevium's own x86 backend (`-t x86`: 32-bit code, or 64-bit code with
`--arch x86_64`) carries DWARF debug information when `--debug` is written on the command line,
on any computer (on Windows with `--os linux`). Its code is the one `av debug -t x86` runs (no
small function is put in its caller, loop variables stay in the frame). In gdb:

- breakpoints by `file.av:line` (also inside `catch` and `finally` blocks) and by function name
  (`break triple`, `break Point.area`) stop at the line's (the function's first) statement; `next`, `step`, `finish` and `until` go by
  `.av` line; `bt` lists the program's functions as the language names them (`Point.area`,
  `<lambda>`) with `.av` files and lines, also through lambdas;
- parameters, locals, `this` and the top-level variables of the program's files: `info args`,
  `info locals`, `print n`, `set var n = 5`. A local is shown only in the statements where the
  program sees it (an inner `x` hides an outer one); gdb works out expressions as C does
  (`print n * 2`). Numbers and booleans are numbers; a string prints as text (`label =
  "hello"`, `ptype` calls it `char [5]`); an array as its elements (`xs = {10, 20, 30}`,
  `xs[2]`; an empty one shows the address of its elements, a null one `<not allocated>`); an
  object (of a class, a `value class` or a `raw` type) is the address of a structure with its
  fields by name: `print *p` gives `{x = 3, y = 4, name = "corner"}`, `print p.name` a field,
  `print head.next.value` goes along; a variable a lambda shares is shown where it is (its box).
  Inside an array, a string is `{data = 0x... "a...", length = 1}` (gdb reads the bytes up to a
  zero, so more may follow the length) and an array is the address of `{length, data}`: gdb
  cannot show an array whose elements each have a length of their own. A byte (`u8`, `i8` in a
  `raw` object or an array) shows as C shows a `char` (`200 '\310'`, `print/d` for the number);
- not described: maps, sets, enums, functions, `any` values and `ref`s (`av debug -t x86` shows
  all of them);
- the code the compiler writes itself (the runtime's `av_*` routines, the library modules
  written in Aevium) has no lines: gdb names it by its symbol (`av_arr_sort_after`). The
  runtime's routines written in assembly describe no frame, so a backtrace that passes through
  one (a stop inside it, or in a function it calls back, such as the comparison of `sort`) is
  right down to that routine and may show `??` below it (`finish` gets back to the program's
  code).
  Statements at the top level of a file (outside functions) have no lines either;
- the file paths are the absolute paths of the files when the program was built, with `/` also
  when it was built on Windows (`set substitute-path` as above);
- the information takes room in the file only (it is not loaded with the program): a small
  program of 22 KiB grows to 24 KiB, one of 70 KiB with many statements to 109 KiB (64-bit; the
  table of `av debug`'s marks is in the symbol table too);
- other kinds of program are as without `--debug`: Windows programs, kernels
  (`--freestanding`), shared libraries, UEFI and macOS programs carry no debug information.

## What the debugger cannot do

- It debugs the interpreter, and programs of the x86 target (32- and 64-bit) and, on arm64
  Linux, of the arm64 backend (with less: see [Compiled programs](#compiled-programs)); a program
  that imports JavaScript modules (`npm.x`) cannot be debugged.
- A program is not restarted from the prompt: `quit` and start `av debug` again.
- In a lambda written as one expression (`x => x * 2`), `print` reads names, fields and elements
  only (there is no line to check an expression at).
- An error that a typed `catch (e: SomeError)` does not take stops where that `catch` passes it
  on, not where it started; `test.assertThrows` counts as no `catch`.
