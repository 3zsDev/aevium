# Error codes

> **In short.** Every message from the compiler has a code: `E....` for errors (the program
> does not run) and `W....` for warnings (it runs, but something looks wrong). The message points
> at the exact place, says what was expected and what was found, and usually ends with a `help`
> line saying how to fix it. `av explain E0301` explains any code at length. This page shows how
> to read a message and lists every code.

**On this page**

- [Reading a message](#reading-a-message)
- [Errors and warnings](#errors-and-warnings)
- [Errors while the program runs](#errors-while-the-program-runs)
- [`av explain`](#av-explain)
- [All codes](#all-codes)
- [More codes](#more-codes)

## Reading a message

```aevium fails name=speed.av
const distance = 100
const hours = "1.5"
print(distance / hours)
```

```text
error[E0304]: cannot apply `/` to `integer` and `string`
  --> speed.av:3:7
   |
 3 | print(distance / hours)
   |       ^^^^^^^^^^^^^^^^ invalid operands
   |       -------- this is an `integer`
   |                  ----- this is a `string`
   |
   = help: to compute with a number written as text, convert the text: `integer(...)` around it
```

Line by line:

1. `error[E0304]`: the kind (error or warning) and the code, then the problem in one sentence.
2. `-->` the file, the line (3) and the column (7, counting characters from 1) where it is.
3. The line of code itself, with `^^^^` under the part that is wrong and a short label.
4. `----` lines mark other places that explain the problem (here: the types of each side). They
   may be on other lines, even in other files.
5. `= note:` adds background; `= help:` says what to do, often with the code to write.

When `av run` or `av check` finds errors, it ends with two more lines, which this reference
leaves out:

```text
error: could not compile `speed.av` due to 1 error
for more information about an error, try `av explain E0304`
```

Several errors can be reported at once; fix the first one first, because later ones are
sometimes caused by it. Editors with the Aevium extension show the same messages as you type.

## Errors and warnings

- An **error** (`E....`) means the program cannot run as written. Nothing is run or built.
- A **warning** (`W....`) points at something that is probably a mistake (a `case` of a `switch`
  that can never run, `${...}` in a quoted string, a setting that cannot be followed). The program
  still runs. Warnings are printed before the program's output.

## Errors while the program runs

Problems that can only be seen while the program runs (an index past the end, dividing by zero,
an `integer("abc")`, your own `throw`) have no code. They print `panic:` or `error:` with the
message, the place and a stack trace; see [errors](errors.md#what-an-uncaught-error-prints).

## `av explain`

`av explain CODE` prints what the error means, why Aevium treats it as an error, how to fix it,
and a short example:

```text
$ av explain E0364
E0364: Value might be null

What happened:
  A `T | null` value is used as if it were definitely a `T`.

Why it's an error:
  If the value is `null` at runtime, the operation would crash (the classic "cannot read property of null" error).

How to fix it:
  Check for null first (inside `if (x != null)` it becomes a plain `T`), use `?.` to get `null` instead of a crash, or `??` to supply a default.

Example:
    if (user.nickname != null) {
        print(user.nickname.toUpperCase());
    }
    print(user.nickname ?? "(none)");
```

## All codes

The codes are grouped by the part of the compiler that finds them: E00.. reading characters,
E01.. reading the structure, E02.. names, E03.. types, E04.. modules (E043. references,
E044. value types), E09.. building for a target, W.... warnings.

| Code | Meaning |
|---|---|
| `E0001` | Unterminated string |
| `E0002` | Unexpected character |
| `E0003` | Unterminated block comment |
| `E0004` | Invalid escape sequence |
| `E0005` | Number too large, or `_` in the wrong place |
| `E0006` | Bad interpolation in a template string |
| `E0007` | A character that turns the direction of the text (U+202A to U+202E, U+2066 to U+2069) stands in the source, also in a comment or a string: write `\u{...}` |
| `E0100` | Unexpected token |
| `E0101` | Two statements on one line |
| `E0102` | Missing closing bracket |
| `E0103` | Keyword used as a name |
| `E0104` | Unmatched closing brace |
| `E0105` | Misplaced `self` |
| `E0106` | Unknown library source |
| `E0107` | Variable without a value |
| `E0108` | Tuple-style field access |
| `E0109` | Extra tokens in a template string |
| `E0110` | Missing parentheses or braces |
| `E0111` | Unknown keyword (`elif`) |
| `E0112` | `var` is not used in Aevium |
| `E0113` | Return type written with `->` |
| `E0114` | Old keyword |
| `E0115` | Old array or function type syntax |
| `E0116` | A constructor inside `define` (language 0.6 and before) |
| `E0117` | `export` on something that can't be exported |
| `E0118` | Unsupported union type |
| `E0119` | `try` without `catch` or `finally` |
| `E0120` | A `catch` that can never run |
| `E0121` | A type pattern combined with `\|` |
| `E0122` | Modifiers in the wrong order or place (`private`, `static`, `readonly`, `get`, ...) |
| `E0123` | `...` written where it cannot be (a rest parameter that is not last, `...rest` in an object pattern, ...) |
| `E0124` | Unknown or repeated loop label (`break outer`) |
| `E0125` | Type alias inside a function |
| `E0126` | A function inside a function that cannot be one (calls itself without written types or with defaults, type parameters, rest parameter) |
| `E0127` | A pattern that cannot be written there |
| `E0128` | `return`, `break` or `continue` in a `try` that gives a value |
| `E0129` | `defer` used wrongly (not a call), or `defer` / `using` outside a function or block |
| `E0130` | An `operator` method written wrongly |
| `E0131` | A removed spelling (language 0.7, and `from pkg.x` in 0.9) |
| `E0132` | A `declare` block in the wrong place |
| `E0133` | A `switch` written wrongly: used as a value, `\|` in a `case`, a second `default:`, a `case` without `:` |
| `E0134` | A case of a `switch` runs on into a case that names values |
| `E0135` | An optional parameter or field written wrongly |
| `E0136` | A form of TypeScript that Aevium does not have, with the Aevium form to write: `constructor(public x: T)`, a class field `x = 1`, `instanceof`, `Promise<T>` / `new Promise`, `namespace`, `type A = { ... }`, an overload signature without a body, `export default`, `declare const`, a tuple type `[A, B]` |
| `E0137` | `random.seed` was removed: `internal.random` takes every number from the operating system; for repeatable numbers make a generator, `const rng = random.seeded(42)`, and call `rng.int(1, 7)`, `rng.random()`, ... (the numbers `random.seed(42)` gave). |
| `E0138` | A library name written the old way: `fs.read_file` is `fs.readFile` since language 0.7; `xs.len()` is `xs.length` (`m.size` for a `Map` or a `Set`), `upper` / `lower` are `toUpperCase` / `toLowerCase`, `contains` is `includes`, `replace` is `replaceAll`, `codeAt` is `codePointAt`, `each` / `any` / `all` are `forEach` / `some` / `every` since language 0.8 |
| `E0139` | `internal.` and `library.` mixed up: a module of the library folders imported as `internal.<name>` (write `library.<name>`), or one of the language's own as `library.<name>` (language 0.9) |
| `E0145` | A type parameter limited to more than one interface (no longer given: `T extends A & B` is built) |
| `E0146` | A generic interface written with a type parameter as the type of a value (no longer given: `c: Container<T>` is built) |
| `E0147` | Names given by `x is Enum.Variant(a, b)` outside the `&&` chain of an `if` / `while` condition (under `!`, in `\|\|`, in a value), or something other than names in its `( )` |
| `E0201` | Unknown name |
| `E0202` | Unknown type |
| `E0203` | Defined twice |
| `E0204` | Duplicate field or variant |
| `E0205` | Redefining a built-in |
| `E0206` | Unknown type in `new` or a literal |
| `E0207` | Type used as a value |
| `E0208` | Built-in used as a value |
| `E0209` | A name given by `x is Enum.Variant(a)` is already a variable or parameter there |
| `E0301` | Mismatched types |
| `E0302` | Using a value that doesn't exist |
| `E0303` | Empty array without a type |
| `E0304` | Operator used on the wrong types |
| `E0305` | Function may not return a value |
| `E0306` | Wrong kind of `return` |
| `E0307` | Branches have different types |
| `E0308` | Can't infer a lambda parameter type |
| `E0309` | Parameter without a type |
| `E0310` | Unknown field or method, or a constructor of a class with a parent that never calls `super(...)` |
| `E0311` | Problem in a value literal |
| `E0312` | Indexing something that isn't a list |
| `E0313` | Range used as a value (no longer an error) |
| `E0314` | Problem with named arguments |
| `E0315` | Wrong number of arguments |
| `E0316` | Calling something that isn't a function |
| `E0317` | Static vs instance mix-up, or a property called as a method (`xs.length()`) |
| `E0318` | Unsupported array operation |
| `E0319` | Bad pattern |
| `E0320` | Changing a constant |
| `E0321` | Invalid assignment target (also a read-only property: `xs.length = 0`) |
| `E0322` | A `switch` without `default` does not name every case of an enum (or of `T \|\| Error`) |
| `E0323` | A name declared twice in one block |
| `E0324` | The middle of a chained comparison is worked out twice |
| `E0327` | `?` or `else` used wrongly |
| `E0328` | A `T \|\| Error` result used without handling the error |
| `E0330` | `break` / `continue` outside a loop |
| `E0331` | `return` outside a function |
| `E0332` | Looping over something that isn't a collection |
| `E0333` | A variable declared without a value (`let s: string`) is read before it is set on every path, or a function inside a function is used before its own statement |
| `E0340` | Invalid `main` |
| `E0341` | `sizeOf` / `offsetOf` of something without a fixed layout |
| `E0342` | `volatile` where nothing else can reach the memory |
| `E0343` | An `atomic<T>` of a type that has none |
| `E0350` | Strict mode: `this` not allowed (no longer reported) |
| `E0355` | Generic code that calls itself with a bigger type (`f<T>` calling `f<T[]>`) |
| `E0360` | `new` on a type without a constructor |
| `E0361` | Constructor leaves a field unset |
| `E0362` | Invalid constructor |
| `E0363` | `null` without a type |
| `E0364` | Value might be null |
| `E0365` | Unknown or misused enum variant |
| `E0366` | Wrong number of names in a variant pattern |
| `E0367` | Type does not fit an interface |
| `E0368` | Cannot work out a type |
| `E0369` | Type argument problem |
| `E0370` | Unsupported Map key or Set element type |
| `E0371` | Cannot infer the contents of a new Map or Set |
| `E0372` | JSON cannot be read into this type |
| `E0373` | Number does not fit in its type |
| `E0374` | Not possible with a `raw`, `packed` or `union` type |
| `E0377` | Not possible with a `union` |
| `E0378` | A type test that is always false |
| `E0379` | A type that `is` cannot test (an array type, a generic interface with its type arguments, a `raw` class, a union with such a member or a literal, ...) |
| `E0381` | A private member used outside its type |
| `E0382` | Assigning to a readonly field |
| `E0383` | An object of an abstract class |
| `E0384` | An abstract method missing, misplaced or with a body |
| `E0385` | `override` that replaces nothing |
| `E0386` | A getter or setter used or written wrongly |
| `E0387` | A bitfield used wrongly |
| `E0388` | A wrong value for an enum variant |
| `E0389` | A big-endian type outside a `raw` type |
| `E0390` | Static typing: a variable without a written type ([`av fix --static`](tools.md#av-fix---static) writes them) |
| `E0391` | `/=` on a whole number, in a file with exact division |
| `E0392` | Static typing: a `=>` function parameter without a written type (`av fix --static` writes them too) |
| `E0393` | A low-level feature in a file with safe memory |
| `E0395` | A type alias that stands for itself |
| `E0396` | `...` with no rest parameter to receive it |
| `E0397` | An interface that extends itself |
| `E0398` | `inline` or `align(...)` used wrongly |
| `E0399` | A typed pointer used wrongly |
| `E0400` | A `writeonly` field is read |
| `E0401` | npm package not installed |
| `E0402` | Import path problem |
| `E0403` | Circular import (no longer an error: files may import each other, [modules](modules-and-imports.md#files-that-import-each-other)) |
| `E0404` | Name from another file not imported |
| `E0405` | Name not exported |
| `E0406` | Same top-level name twice |
| `E0407` | `main` in an imported file |
| `E0408` | Unknown built-in library module |
| `E0409` | Name both imported and declared |
| `E0410` | JavaScript module in the REPL |
| `E0411` | Unknown package |
| `E0412` | A top-level statement reads a variable of a file of its import cycle whose top-level code runs later ([modules](modules-and-imports.md#files-that-import-each-other)) |
| `E0420` | Project written for a newer language |
| `E0421` | Not a language version |
| `E0422` | The code must be updated to the current language |
| `E0430` | `ref` written where it cannot be ([references](references.md#a-ref-is-not-a-value)) |
| `E0431` | Cannot take a `ref` to this (a constant, a temporary, a map entry, ...) |
| `E0432` | `ref` missing or extra at a call |
| `E0433` | A `ref` needs exactly the same type |
| `E0434` | A `ref` cannot be kept (lambdas, function values, constructors, interfaces, defaults) |
| `E0440` | Not possible with a `value class` type ([value types](value-types.md)) |
| `E0441` | Cannot change a field of a constant or temporary value (also through a method that changes it) |
| `E0442` | A value type cannot be used as `any` |
| `E0470` | This cannot run at compile time ([compile time](compile-time.md#which-functions-can-run-at-compile-time)) |
| `E0471` | Compile-time evaluation failed (a panic, an uncaught error, too many steps) |
| `E0472` | This value cannot be written into the program (a function, an object of a class, ...) |
| `E0473` | Static assertion failed (`staticAssert`) |
| `E0474` | Not known at compile time (a variable of the running program) |
| `E0475` | Wrong number of elements for a fixed-size array |
| `E0476` | A file for `embed` cannot be read |
| `E0477` | `comptime let` |
| `E0478` | A type operator or `fieldsOf` cannot work on this type ([types](types.md#types-made-from-other-types)) |
| `E0479` | A `comptime for` loops over the fields of a type ([compile time](compile-time.md#code-from-a-types-fields-fieldsof-and-comptime-for)) |
| `E0480` | A task cannot use a variable that can change ([concurrency](concurrency.md#what-a-task-may-use)) |
| `E0481` | A task cannot use `this` or a `ref` |
| `E0482` | This value cannot be sent to another task (an `any`, a `Task`, a low-level object, ...) |
| `E0483` | A task cannot use a top-level variable (in a function it calls) |
| `E0484` | `parallel` takes an array and a function written here |
| `E0485` | A function copied for each type is used another way ([compile time](compile-time.md#one-function-for-every-class)) |
| `E0490` | `yield` outside a generator, in a lambda, or without a value ([generators](functions.md#generators-function-and-yield)) |
| `E0491` | A generator written wrongly: no `Iterator<T>` result, nullable values, `return value`, inside a function |
| `E0492` | A `yield` where generators cannot have one (`catch`, `finally`, `switch`, an expression) |
| `E0493` | A `next` method that `for of` cannot use ([iterators](control-flow.md#iterators-next)) |
| `E0900` | Could not write output |
| `E0910` | Not supported in compiled programs yet: a generic function as a plain value, a library function that needs an operating system in a freestanding program |
| `E0911` | Not supported by the wasm target yet |
| `E0380` | A method that replaces the parent's with another signature |
| `E0461` | A rule (`requires`, `ensures`, `invariant`) that says nothing ([contracts](contracts.md)): `result` of a function that gives nothing back, a name that means two things, `old` of an array or object |
| `E0462` | A rule of a contract that may change something |
| `E0463` | A call that breaks a `requires` rule whatever the program does |
| `E0464` | A function with `allocates nothing` that can ask for memory ([contracts](contracts.md#a-function-that-needs-no-memory-allocates-nothing)) |
| `E0465` | A pattern picks an enum's value by a name it does not have, twice, or mixes names and places ([patterns](pattern-matching.md#values-by-name)) |
| `E0466` | With `contracts = "prove"`: values were found that break a rule ([proofs](contracts.md#rules-that-are-proved-prove)) |
| `E0467` | With `contracts = "prove"` and `unproved = "error"`: a rule that is not proved |
| `E0394` | A `"use ..."` line after other code |
| `E0913` | Only native code can do this |
| `E0920` | No C compiler found |
| `E0921` | Internal compiler error |
| `E0923` | No C compiler that can build for another system |
| `E0924` | The program could not be built for the other system |
| `E0925` | The boot code could not be assembled and linked |
| `E0926` | Not available in a stand-alone WebAssembly program |
| `E0927` | This program cannot run tasks (WASI, freestanding) ([concurrency](concurrency.md#targets)) |
| `E0928` | For JS, WebAssembly and Python: a function that waits is passed around as a value |
| `E0935` | `mem.interruptEntry` is given something that cannot be an interrupt handler ([low-level](low-level.md#interrupt-handlers-meminterruptentry)) |
| `E0940` | A C function is declared with a type C cannot take or give ([low-level](low-level.md#c-libraries-extern-library-function)) |
| `E0941` | Something other than a top-level function is passed to C as a function |
| `E0942` | A program that cannot load C libraries uses one (freestanding, `--os linux`) |
| `E0943` | Sockets (`internal.net`, `http.serve`) on the JS or wasm target ([internal.net](internal-net.md)) |
| `E0944` | An `export` that a shared library or a kernel module cannot offer to C: a `string` or class parameter, a generic function, a `ref`, a `let` ([targets](targets.md#shared-libraries-kernel-modules-uefi-applications---shared---module---uefi)) |
| `E0945` | Fibers (`internal.fiber`) on the JS or wasm target ([internal.fiber](internal-fiber.md)) |
| `E0946` | Nothing given to the build defines a function declared with `extern` ([low-level](low-level.md#code-written-in-assembly-or-c-extern-function)) |
| `E0976` | `=` after an `extern` function without the C name as text (`= "MessageBoxW"`) |
| `E0977` | The C name of an `extern` function is not one C accepts |
| `E0980` | An interrupt handler of firmware that does not fit its slot of the vector table ([firmware](firmware.md#interrupt-handlers)) |
| `E0985` | Something the Python target cannot write (`-t circuitpython`, `-t python`) ([circuitpython](circuitpython.md#what-is-refused)) |
| `E0986` | Tasks and channels with the Python target (no longer given: tasks are built there, [circuitpython](circuitpython.md#tasks-generators-and-unions)) |
| `E0960` | An object literal without a type name where no type is known ([objects](objects-and-define.md#without-the-type-name)) |
| `E0961` | A constant range that counts down without `step` ([ranges](ranges.md#common-mistakes)) |
| `E0962` | A `protected` member used outside its type and the types that extend it ([classes](classes.md#protected)) |
| `E0963` | `...rest` in an object pattern on a value that is not an object ([variables](variables-and-constants.md#taking-values-apart-destructuring)) |
| `E0964` | an operator of a type parameter used where no value passes it along (a static method of a generic class) ([generics](generics.md#what-a-generic-function-can-do-with-t)) |
| `E0965` | a type's operator gives another type than the interface's `operator` line says ([interfaces](interfaces.md#operators-in-interfaces)) |
| `E0966` | An arm of `select` receives from something that is not a channel ([concurrency](concurrency.md#select-whichever-channel-has-something-first)) |
| `E0967` | A `select` with two `after` or two `closed` arms, or without a `from` arm ([concurrency](concurrency.md#select-whichever-channel-has-something-first)) |
| `E0968` | An `operator` written in an `enum` (enums compare by contents) ([enums](enums.md#comparing-and-printing)) |
| `E0990` | Something a GPU cannot do, in a shader function ([shaders](shaders.md#what-a-shader-can-use)) |
| `E0991` | A type a GPU cannot hold, in a shader function ([shaders](shaders.md#what-a-shader-can-use)) |
| `E0992` | A shader function that calls itself ([shaders](shaders.md#what-a-shader-can-use)) |
| `E0993` | A shader stage whose inputs or result do not fit ([shaders](shaders.md#stages-inputs-and-uniforms)) |
| `E0994` | `shaderSource` / `shaderBinary` used wrongly ([shaders](shaders.md#getting-the-code-for-the-gpu)) |
| `E0995` | `uniform` outside a shader stage ([shaders](shaders.md#stages-inputs-and-uniforms)) |
| `E0997` | A `py.` import built with `-t circuitpython` that is no board library: in neither CircuitPython bundle nor built into CircuitPython ([circuitpython](circuitpython.md#libraries-on-the-board)) |
| `E0610` | A page, style or web script named by a page or style does not exist ([web](web.md#mistakes-and-their-codes)) |
| `E0640` | A library module that cannot work in a web page |
| `E0641` | An npm package or Python module in a web script |
| `E0650` | A page or style names a page, style or web script outside the site's folder |
| `E0651` | Page code (`<script>` with code, `onclick=...`) written inside a page: it goes in the `.avw` ([web](web.md#mistakes-and-their-codes)) |
| `E0652` | A page or style names a built file (`app.js`, `shop.css`) where the source file (`app.avw`, `shop.avs`) is there |
| `E0660` | A page built as an app has a script that is JavaScript ([apps](apps.md#mistakes)) |
| `W0001` | Unreachable case |
| `W0002` | `${...}` in a quoted string |
| `W0003` | `??` or `?.` on a value that is never null |
| `W0004` | A method named `destructor` |
| `W0005` | A line that starts with `-` and does nothing |
| `W0006` | A `case` that is a plain name of a variable, parameter or local constant (`case limit:`): it takes the value, it does not compare (write `case x if x == limit:`) |
| `W0011` | Project written for an older language |
| `W0012` | `in` in a `for` loop (write `of`) |
| `W0014` | `///` directly above a declaration (write `/** */` for a doc comment) |
| `W0015` | A case of a `switch` runs on into the next one (no `break` at its end) |
| `W0016` | `setAttribute("id" / "class" / "style" / "hidden", ...)`: the element has a property for it |
| `W0019` | `fs.removeAll` with `force` (`true`): it deletes the folders it otherwise refuses. Only editors show it ([how to hide it](tools.md#hiding-errors-and-warnings-in-the-editor)) |
| `W0020` | A name has a letter that shows nothing (such as U+3164) |
| `W0021` | A name mixes letters of different scripts (Latin and Cyrillic); Chinese, Japanese and Korean letters may stand with Latin ones |
| `W0022` | With `contracts = "prove"`: the rules that are not proved, and so checked while the program runs ([proofs](contracts.md#rules-that-are-proved-prove)) |
| `W0018` | A snake_case name in a declaration: write it in camelCase (language 0.7) |
| `W0013` | `full_ranges` is on: `..=` loops are slower ([settings](projects-and-settings.md)) |

## More codes

These codes belong to the groups above; `av explain` explains each of them too:

| Code | Meaning |
|---|---|
| `E0375` | a problem with the values of `asm(...)` (the instructions must be a plain string; each value names its register) ([low-level](low-level.md#inline-assembly-asm)) |
| `E0376` | a fixed-size array used wrongly: as a part of another type (it is the whole type of a variable, a parameter, a result or a field; in a `value class`, of numbers or booleans), the wrong number of elements, or a method that changes the length ([low-level](low-level.md#fixed-size-arrays)) |
| `E0914` | Not supported by the x86 target yet: C libraries in freestanding programs, `extern function` and `mem.interruptEntry` outside them, fibers together with tasks, some uses of `raw` types, npm and Python imports ([targets](targets.md#x86)) |
| `E0915` | the x86 target could not build the program (an unknown `--os`, or a problem in Aevium's own tools) |
| `E0950` | not supported by the thumb target yet (firmware without a C compiler; the message names the feature, for example functions of C libraries, npm or Python imports) ([low-level](low-level.md#the-thumb-target-firmware-without-a-c-compiler)) |
| `E0951` | the thumb target could not assemble or link the firmware (a problem in Aevium's own tools) |
| `E0952` | not supported by the riscv target yet (RISC-V firmware without a C compiler: what the thumb target compiles, RV32 and RV64; the message names the feature, for example functions of C libraries) |
| `E0953` | the riscv target could not assemble or link the firmware (a problem in Aevium's own tools) |
| `E0954` | not supported by the arm64 target yet (64-bit ARM programs without a C compiler; the message names the feature, such as C libraries in a kernel) |
| `E0955` | the arm64 target could not assemble or link the program (a problem in Aevium's own tools) |
| `E0956` | an arm64 kernel (`-t arm64 --freestanding`) has no entry function: `kernel_main` or the one `--entry` names is missing or takes parameters |
| `E0957` | not supported by the wasi target yet (`--os wasi`: stand-alone WebAssembly without a C compiler; the message names the feature, such as `asm` or sockets) |
| `E0958` | the wasi target could not make the module (a problem in Aevium's own runtime or backend) |
| `E0959` | several cores (`av_smp_begin`) in an arm64 or x86 program for an operating system: only a kernel (`--freestanding`) can start cores |
| `E0969` | `-t arm64 --freestanding --boot file.S`: the boot file defines `_start`, which the arm64 target's kernel has itself (a boot file only adds routines, unless the kernel has `aevium_more`; a C-route boot file goes with `-t native`) |
| `E0922` | the program cannot be built freestanding |
| `E0970` | `av build --sign` / `av cert`: the key file cannot sign (unreadable, no key or certificate, they do not belong together, not for code signing, expired) ([tools](tools.md#signing-windows-programs---sign-av-cert)) |
| `W0010` | a project setting cannot be followed ([projects and settings](projects-and-settings.md#settings-the-compiler-cannot-follow)) |
| `W0661` | (`av check --app`) a property or value of a style that an app does not draw ([apps](apps.md#the-css-an-app-understands)) |
| `W0662` | (`av check`) a property CSS does not have, or a value the property does not take |
| `W0663` | (`av check`) an element or attribute HTML does not have, or, with `--app`, an element an app does not show (`<iframe>`, `<video>`) |

See also: [errors](errors.md), [tools](tools.md#av-explain).
