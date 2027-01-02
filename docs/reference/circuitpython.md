# CircuitPython and Python (`-t circuitpython`, `-t python`)

> **In short.** `av build blink.av -t circuitpython` turns an Aevium program into `code.py` for a board that runs
> CircuitPython; copy it to the board's `CIRCUITPY` drive and the board runs it. Every CircuitPython library is
> usable through a `py.` import (`import * as board from py.board`). `-t python` writes `blink.py` for CPython
> instead, and `av run x.av -t python` runs it. The program is written in Aevium; Python only runs it.

- [A first program](#a-first-program)
- [Libraries on the board](#libraries-on-the-board)
- [Python values](#python-values)
- [How the program becomes Python](#how-the-program-becomes-python)
- [Aevium's library](#aeviums-library)
- [Differences from the other targets](#differences-from-the-other-targets)
- [What is refused](#what-is-refused)
- [Settings](#settings)

## A first program

```text
import * as board from py.board
import * as digitalio from py.digitalio

const led = digitalio.DigitalInOut(board.LED)
led.direction = digitalio.Direction.OUTPUT
while (true) {
    led.value = !led.value
    sleep(500)
}
```

```text
av build blink.av -t circuitpython      # writes dist/code.py
av build blink.av -t circuitpython -o E:/   # straight onto the CIRCUITPY drive
```

- A `py.` import is a Python `import`: `import * as x from py.adafruit_hid.keyboard` is
  `import adafruit_hid.keyboard as x`, `import { Keyboard } from py.adafruit_hid.keyboard` is
  `from adafruit_hid.keyboard import Keyboard as Keyboard`. The libraries come with the build
  ([below](#libraries-on-the-board)).
- Values from these modules have the type [`any`](types.md#any-a-value-of-any-type): their fields and methods are
  used as Python has them; named arguments stay named (`busio.I2C(board.SCL, board.SDA, frequency: 400000)` is
  `busio.I2C(board.SCL, board.SDA, frequency=400000)`).
- `sleep(ms)` waits that many milliseconds (`time.sleep(ms / 1000)`).
- `av run x.av -t circuitpython` is an error: a board cannot be started from here. `-t python` runs the same
  file with the Python of this computer (`python`, `python3`, or `AEVIUM_PYTHON`), which is how the tests run it.

## Libraries on the board

Most libraries (`adafruit_bme280`, `neopixel`, `adafruit_hid`, ...) are not built into CircuitPython. They must be
in the `lib` folder of the board, as `.mpy` files made for the board's version of CircuitPython. You do not install
them by hand: `av build x.av -t circuitpython` reads the `py.` imports of the program and writes `code.py` and a
`lib/` folder next to it. The libraries come from the Adafruit CircuitPython Library Bundle and the Community
Bundle, together with the libraries they depend on (`py.neopixel` also brings `adafruit_pixelbuf`). With
`-o E:/` (the CIRCUITPY drive) they go to `E:/lib`, and a file is written only when it is not already there with
the same bytes.

- `py.adafruit_hid.keyboard` needs the library `adafruit_hid`: the part of the name before the first `.`.
- A module that is built into CircuitPython (`board`, `digitalio`, `busio`, `time`, ...) needs nothing. `av` has the
  list of the modules of CircuitPython 10.3.2; a bundle library of the same name wins.
- An import that is in no bundle and not built in is the error `E0997`, which names it. A file of that name already on
  the drive (your own module) is not an error.
- **The version.** `boot_out.txt` on the `-o` drive ("Adafruit CircuitPython 9.2.1 on ..."), else
  `[build] circuitpython = "10"` in `control/config.avc`, else the newest version the bundle has. The build says which.
- **The bundle** is downloaded once per release into `~/.aevium/bundles`, and the release is pinned in
  `control/board.lock` (with the SHA-256 of the files taken from it, and the libraries and versions the last build used), so
  a project builds the same libraries every time; a release file that was changed later is refused, and the build says so. `av update` moves the pin to the newest release; the next build uses it. A program outside a project
  has no lock and takes the newest release.
- **No connection.** With no network and no copy in the cache, `code.py` is still written, and the build names the
  libraries it could not add. This is a warning, not an error.
- `AEVIUM_DOWNLOADS=<folder>` takes the release files from a folder instead of GitHub (computers with no
  connection, tests). `AEVIUM_BOARD_LIBS=off` leaves the libraries out altogether.
- `av install pylib:<name>` is for CPython (`-t python`), not for boards.

## Python values

What a library gives and takes meets Aevium's values at the `py.` boundary. This holds in every
program with a `py.` import, with `-t python` and `-t circuitpython`.

- **Tuples and bytes are arrays.** A `tuple`, `bytes`, `bytearray` or `memoryview` held in an `any` is read as an
  array: `.length`, `v[i]`, `for (const x of v)`, `slice`, `indexOf`, `includes`, `join`, `map`, `first` and the other
  methods that only read. It prints as an array (`[1.5, -2.0, 9.8]`). A method that changes the length stops the
  program (``cannot call `push` on a tuple``). An index write works on a `bytearray` (`buf[1] = 0x12` writes into
  the library's buffer).
- **A cast makes a list.** `const xs: u8[] = data` or `const a: number[] = sensor.acceleration` makes a new list with
  each element checked, as a cast from `any` checks a value. The new list can grow.
- **A `dict` is a Map.** `d.get(k)`, `d.has(k)`, `d.set(k, v)`, `d.keys()`, `d.size`, `d[k]` (null when the key is
  missing), `for (const (k, v) of d)`, and it prints as `Map { "name" => "bme280" }`.
- **`u8[]` arguments go as `bytearray`s.** When a `u8[]` is passed to a Python function or method (anything of type
  `any`), the function gets a `bytearray` of its bytes, and the bytes are copied back into the array after the call.
  So a buffer that a library fills works with a plain `u8[]`:

  ```text
  const buf: u8[] = [0, 0]
  i2c.readfrom_into(0x48, buf)        // buf now holds the two bytes read
  const cmd: u8[] = [0x01, 0x02]
  i2c.writeto(0x48, cmd)
  ```

  The array must have the type `u8[]`: a literal written in the call (`i2c.writeto(0x48, [1, 2])`) is an
  `integer[]` and goes as a Python list. Other arrays always go as lists. A library that keeps the buffer after the
  call (a display's frame buffer) needs a `bytearray` held in an `any`: `const fb: any = bytearray(1024)`, with
  `import { bytearray } from py.builtins`.
- **A Map goes as a `dict`.** On a board an Aevium `Map` passed to a Python function is copied into a `dict`. (On
  CPython a Map is a `dict` already.)
- **`using` on a context manager.** `using dev = lib.Device()` with a value of type `any` is Python's `with`: when the
  value has `__enter__`, `dev` is what `__enter__()` gives, and leaving the block calls `__exit__` (with the error
  when an error leaves the block). The error always goes on, whatever `__exit__` answers. A value without
  `__enter__` gets `close()`, as everywhere.
- **Python exceptions.** An exception of a library is caught as an `Error` whose `message` is its text and whose
  `cause` is the exception itself:

  ```text
  import { isinstance, OSError } from py.builtins
  try {
      i2c.writeto(0x48, cmd)
  } catch (e) {
      if (isinstance(e.cause, OSError) && e.cause.errno == 19) { print("no device") }
  }
  ```
- **Errors nobody catches.** A Python error that no `catch` takes (a library's exception, a field or method the
  object does not have) stops the program as an Aevium error does: `panic: ` and its text on stderr, exit status 101.
- **Module names that are Aevium words.** A `py.` path may use a word Aevium keeps for itself:
  `import * as pystruct from py.struct`. The name after `as` must still be an ordinary name.
- **Coroutines.** `await` does not run a Python coroutine (an `async def` of a library): the program stops with
  `cannot await a Python coroutine`. Run one with `run` of `py.asyncio` (`import { run } from py.asyncio`).
- An Aevium tuple stored in an `any` prints as an array too; one whose type says it is a tuple prints as `(1, "a")`.
- **Looping over an `any`.** `for (const x of v)` with `v: any` loops over an array or a string on every target. A
  Map or a Set held in an `any` stops the program (`cannot loop over a map`), as the interpreter does: give it its
  type first. With a `py.` import a `dict` gives `(key, value)` pairs and any other Python iterable (a tuple,
  `bytes`, a generator) is looped over as Python does.

## Classes on top of a library's class

A class may extend a class from a `py.` import. It is a Python class whose base is the library's:

```text
import * as displayio from py.displayio
import { Label } from py.adafruit_display_text.label

class Clock extends displayio.Group {
    declare {
        hours: integer = 0
        label: any = null
    }
    constructor(x: integer, y: integer) {
        super(scale: 2, x: x, y: y)         // Group.__init__(scale=2, x=x, y=y)
        self.label = Label("--:--")
        self.append(self.label)              // Group's own method
    }
    function toString(): string { return `Clock ${self.hours}` }
}
```

- `super(...)` in the constructor calls the parent's `__init__` with the arguments as written (named ones named);
  a class without a constructor calls it with no arguments. `super.name(...)` calls the parent's method.
- Methods keep their names, so they replace the parent's, and the library calls them back (an `Animation` subclass
  of adafruit_led_animation whose `draw()` the library calls). Such a class's names are the library's: no camelCase
  warning (W0018) for `on_cycle_complete` or `i2c_device`.
- What the class does not declare is the library's, of type `any`: `self.append(x)`, `clock.x = 12`.
- `static` fields are attributes of the Python class, so descriptors work: `static temperature: any =
  ROUnaryStruct(0x05, ">h")` (adafruit_register) is read as `sensor.temperature`. `Sensor.temperature` is the
  descriptor itself.
- It prints as the Python object (`<Group>`) unless it declares `toString`, which is then also its Python `str()`.
- A class may extend such a class in turn. A `value class` or `raw` class cannot extend a Python class, and a
  constructor that waits is refused (E0985).
- `extends` a Python class works only on the Python targets: elsewhere it is E0206.

## How the program becomes Python

- Functions are `def`s, classes are Python classes (a parent class stays the parent; a class's fields are the
  keyword arguments of its `__init__`, with their defaults), enums are classes whose values carry a variant number
  and the values, `switch` is a chain of `if`s, and `try` / `catch` / `finally` are Python's (`throw v` raises an
  exception that carries `v`; an exception of a Python library is caught as an error whose `message` is its text
  and whose `cause` is the exception: [Python values](#python-values)).
- Lambdas are Python `lambda`s when they are one expression, else a `def` written just before them. A closure that
  changes a variable of the function around it gets `nonlocal`. Each round of a loop has its own variables, as on
  every target: a lambda made in the loop keeps that round's values (they become parameters with defaults), and a
  variable of the round that the lambda changes is a one-element list, so each lambda changes its own.
- `print`, `string(x)` and `${x}` write what the other targets write (`true`, `null`, `[1, "a"]`, `Account { owner:
  "Ada" }`, `Shape.Circle(radius: 1.0)`, `0.1`, `1e21`, `nan`), through a small function at the top of the file.
  `print(xs, xs.pop())` shows `xs` as it is after the arguments are worked out, as the interpreter does.
- Things happen in Aevium's order where Python's differs: the object and index of an assignment before the value,
  the receiver of a method before its arguments, every argument left to right.
- Whole-number `/` and `%` drop the fraction toward zero and keep the left side's sign, as on every target; a zero
  divisor, an index out of range, `pop()` of an empty array and the like stop the program with the interpreter's
  message. Sized types (`u8`, `i32`, `u64`, ...) wrap around at their size; `f32` values are rounded to 32 bits after
  each operation and print with the digits the other targets print.
- `ref` variables and parameters are small objects whose `v` reads and writes the place (a `ref` to a part of an array's element stays
  with that element when the array changes while the function runs; the other targets go by the index); `catch (e: Type)` catches
  only that type and passes anything else on; a `value class` object is copied where the other targets copy it and
  compared by its fields; `raw` and `packed` classes are ordinary objects (a literal may leave numbers out: they
  start at 0). A `Set` keeps the order its values were added in.
- Values of type `any` behave as in the interpreter: a method, field or index that the value does not have stops
  the program with the interpreter's message ("cannot call `x` on an array"), a value used as a known type is
  checked ("expected an integer, found a string"), and an `any` that is not `true` counts as false in a condition.
- The file starts with the helpers the program uses (`_av_s`, `_av_div`, ...; only those); the program itself is
  the function `_av_program`, called at the end. An error nobody caught prints `panic: <message>` (or `error:` for
  a value thrown with `throw`) on stderr and stops with exit status 101, as the interpreter does.

## Aevium's library

The library works as on the other targets, with the same results and the same error messages: `Math`
(and `Math.PI`, `TAU`, `E`, `INFINITY`, `NAN`), `internal.text`, `bits`, `path`, `json` (also `json.parse` into a
type), `regex`, `random` (`random.seeded(n)` gives the same numbers as on every target), `time`, `test`, and the library modules
written in Aevium (`internal.bigint`, `strings`, `csv`, `date`, ...), which are compiled with the program and need
the language features they use. Each call is done by a small Python function that
is copied into the file only when the program uses it, so a program that calls none adds nothing.

On a board, some of the library has nothing to work on. These are refused when building with `-t circuitpython`
(error E0985) and work with `-t python`:

| Module | On a board |
| --- | --- |
| `internal.fs` | the files of the board's own drive: `readFile`, `readBytes`, `readLines`, `writeFile`, `appendFile`, `writeBytes`, `exists`, `isDir`, `isFile`, `readDir`, `walk`, `mkdir`, `remove`, `removeAll`, `rename`, `copy`, `size`, `modified`. Writing needs the drive made writable for the program (`storage.remount("/", False)` in `boot.py`), as for any CircuitPython code. Refused: `tempDir`, `makeTempDir`, `realPath`, `isLink`, `setMode`, `setModified`. |
| `internal.process` | `args()` is `[]`, `platform()` is `"circuitpython"`, `env(name)` reads the board's `settings.toml`; `exit`, `cwd`, `chdir`, `write`, `writeErr`, `printErr`, `flush` and `readLine` (the serial console) work. Refused: starting programs (`run`, `exec`), `lastOutput`, `lastError`, `setEnv`, `removeEnv`, `envList`, `pid`, `isTerminal`, `readAll`, `readBytes`, `exePath`, `arch`. |
| `internal.random` | `random.seeded(n)` on every board with long integers. Everything else takes its bytes from `os.urandom`, the board's hardware generator; on a board without one the program stops at the first draw. Python's own `random` module, whose numbers can be guessed, is never used. |

Refused on both: `internal.mem` (raw memory, error E0913), `internal.net` (sockets: on a board with Wi-Fi use its CircuitPython
libraries, `socketpool` and `wifi`, through `py.` imports), `internal.fiber`, and `process.spawn` with the functions
of the programs it starts, `process.allocCount`, `process.allocBytes`.

- **Bytes.** A `u8[]` is a Python list. The library's byte functions also take the `bytes` and `bytearray` values a
  CircuitPython library gives (`text.fromBytes(data)`). A `u8[]` passed to a CircuitPython function goes as a
  `bytearray` and gets the bytes back after the call ([Python values](#python-values)), so
  `i2c.readfrom_into(0x40, buf)` fills a `buf: u8[]`.
- **Boards without long integers** (the smallest, such as SAMD21 boards without external flash): `text.format`
  rounds there as the board's `%f` does. `random.seeded`, `random.bits`, `random.bigBelow`, `bits`, `time.now`, `time.iso` and other 64-bit work need long integers.
- **A board's `math`** may lack `sinh` ... `atanh`, `log2`, `log10` and `hypot`; they are then worked out from `exp`,
  `log` and `sqrt`. `cbrt` is always worked out (the C library's is not exact everywhere).
- **Size.** The helpers are copied in as written, so each module costs board memory: `regex` about 27 KB of
  source, `json.parse` about 7 KB (`json.stringify` 3 KB), `internal.fs` about 6 KB. The smallest boards (32 KB of
  RAM) cannot compile a file that uses `regex`.

## Tasks, generators and unions

- **Tasks and channels** (`spawn`, `Channel`, `parallel`, `select`, `wait`, `waitWithin`, `cancel`, `sleep` in a
  program with tasks) work as on the interpreter, in the same order of turns: one task runs until it waits or
  ends, then the one that has been ready the longest goes on. Each task is a Python generator: a function that
  waits (for a channel, a task, `sleep` or `parallel`) becomes a generator, and a call to it is `yield from f(...)`.
  A small scheduler written into the file runs them; it needs no library on the board (no `asyncio`) and no
  `async` / `await` syntax, which the smallest boards do not have. What goes to another task is copied, as on every
  target. When no task can go on, the program stops with the interpreter's `all tasks are waiting`.
- As on JS, a function that waits cannot be passed around as a value (to `map`, to a function that takes a
  callback, through an interface): error E0928. Wait in a `for` loop, in a task's block or in a function with a name.
- A program whose only task word is `sleep` has no scheduler: `sleep(ms)` is `time.sleep`, and nothing is added to
  the file. The scheduler and each part of it (channels, `select`, `cancel`, ...) are written into the file only
  when the program uses them. A program with one task and a channel gets about 10 KB (some 370 lines) of
  scheduler in `code.py`; the board compiles that too, so on the smallest boards (SAMD21, 32 KB of RAM) a program
  with tasks may not fit.
- `sleep` in a task lets the other tasks run meanwhile; the board does nothing else while every task sleeps.
  Tasks take turns on one core.
- `await x` is the value of `x`, as on the interpreter and native code. `await` of a Python coroutine (an
  `async def` of a CircuitPython library) stops the program: run one with `run` of `py.asyncio`.
- **Generators** (`function*`, `yield`) work: they become the same step functions they are on every target.
- **`union` classes** keep their bytes in a `bytearray` of the size native code gives them; each field reads and
  writes those bytes (little-endian, as on the native targets), so a write to one field shows in the others. A
  union with bitfields, big-endian or `inline` fields is refused (E0985).

## Differences from the other targets

These are the only ones; everything else prints what the interpreter prints, and the tests check
it on every program of the other targets' tests.

- **`integer` does not wrap around.** Python's whole numbers grow as large as needed (as on JS, where they are
  exact only up to 2^53, `integer` is a little different here): `fact(25)` is `15511210043330985984000000` instead of
  the 64-bit wrapped value. The shifts `<<` and `>>>` of an `integer` still work on 64 bits, and `integer(x)` of a
  `u64` past the top of `i64` is negative, as on every target.
- **Floats on a board.** Most CircuitPython boards have 32-bit floats (about 7 digits); CPython has 64-bit ones.
  `0.1 + 0.2` prints differently on a board.
- **Boards without long integers** (the smallest, such as SAMD21 boards without external flash) hold whole
  numbers up to 2^30. `u8`, `i8`, `u16` and `i16` work there completely (products and shifts are worked out in
  halves); `u32`, `i32`, `u64`, `i64` and `usize` work while their values stay below 2^30 and stop the program
  (`OverflowError`) past it. A board's file never holds a number literal above 2^30 unless the program writes one.
- **Order of a `Map` and a `Set` on a board.** CircuitPython keeps the order of insertion of a `dict`, which both
  use; check it on an old version.
- **Exit status on a board.** A board has no exit status: an error nobody caught prints the message and the board
  stops.
- **Text.** `s.length`, `s[i]` and `slice` count characters (code points), as Python does; for text outside ASCII
  this can differ from the other targets.
- **`Map` keys** `1`, `1.0` and `true` are the same key in Python.

## What is refused

What has no faithful Python form is an error, never wrong code:

- `E0928`: a function that waits passed around as a value ([above](#tasks-generators-and-unions)).
- `E0985`: the parts of Aevium's library listed [above](#aeviums-library), a `union` class with bitfields,
  big-endian or `inline` fields, npm imports, ranges outside `for`, and a `ref` to a place
  other than a variable, field or element.
- Raw memory, pointers, `asm`, `extern` functions and `inline` fields of `raw` objects are refused
  (E0913). `raw` classes with fixed-size arrays work.

`av explain E0928` and `av explain E0985` say more.

## Settings

`target = "circuitpython"` (or `"python"`) under `[build]` in `control/config.avc` makes it the project's target, so
`av build` writes `code.py` without `-t`.
`circuitpython = "10"` under `[build]` (in `control/config.avc`) names the major version of CircuitPython on the
board; it chooses the libraries ([above](#libraries-on-the-board)).
