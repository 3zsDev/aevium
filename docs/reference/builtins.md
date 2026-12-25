# Built-in functions

> **In short.** These functions need no import: `print`, `warn`, `error` and `input` for output and
> input; `string`, `integer`, `number` and the sized-number names for conversions; `div` for
> whole-number division; `assert` and `panic` for stopping on a problem; `asm` for inline
> assembly. `Math` (`Math.sqrt(x)`, `Math.abs(x)`, `Math.PI`, ...) is a global as in JavaScript.
> Built-in functions must be called directly; they cannot be stored or passed as values.

**On this page**

- [Output and input](#output-and-input): [`print`](#printvalues), [`warn`, `error`](#warnvalues-and-errorvalues), [`input`](#inputprompt)
- [Conversions](#conversions): [`string`](#stringvalue), [`integer`](#integervalue),
  [`number`](#numbervalue), [sized: `u8` ... `f32`](#u8value-i8value--f32value)
- [Numbers](#numbers): [`div`](#diva-b)
- [Stopping](#stopping): [`assert`](#assertcondition-message), [`panic`](#panicmessage)
- [Low level: `asm`](#low-level-asm)
- [`Math`](#math)
- [Built-ins described on other pages](#built-ins-described-on-other-pages)
- [Using a built-in as a value](#using-a-built-in-as-a-value)

## Output and input

### `print(values...)`

`print(a, b, ...)` writes its arguments on one line, separated by single spaces, and ends the
line. It takes any number of arguments of any types (except `void`); `print()` writes an empty
line. Numbers, strings and booleans are written as they are; arrays, maps, objects and so on as
described on their pages (strings inside them in quotes). It gives back nothing.

```aevium
print("total:", 42, 1.5, true, null)
print()
print([1, 2], ["a"], (1, "b"))
```

```text
total: 42 1.5 true null

[1, 2] ["a"] (1, "b")
```

To write without ending the line, use `process.write` ([internal.process](internal-process.md)).
In a program with no operating system, `print` passes each byte to your `aevium_putc` function
([low-level](low-level.md)).

### `warn(values...)` and `error(values...)`

`warn(a, b, ...)` and `error(a, b, ...)` write their arguments like `print`, but to the error
output (standard error) instead of standard output. In a web script they write to the browser's
console as a warning and as an error. They are plain functions: there is no `console` object
(`console.log` is `print`). A function or variable of your own named `warn` or `error` takes
their place. On firmware (a `--board` build, a microcontroller) there is no error output: there
`warn` and `error` write exactly what `print` writes, so one spelling works everywhere.

```aevium
warn("low disk space:", 12, "MB")
error("could not open", "data.txt")
print("done")
```

```text
done
```

### `input(prompt?)`

`input(): string` reads one line from the program's input (the keyboard, or what is piped in) and
gives it back without its line break (`\n` or `\r\n`). `input("Name? ")` first writes the prompt
(without a line break). At the end of the input it gives `""`, the same as for an empty line: use
`process.readLine()`, which gives `null` there, to tell the two apart.

```aevium stdin=Ada\nBob
const name = input("Name? ")
print(`Hello, ${name}!`)
const second = input()
const third = input()
print(second, third == "")
```

```text
Name? Hello, Ada!
Bob true
```

To read numbers, convert: `integer(input())` (which stops the program if the line is not a
number; see [numbers](numbers.md#text-to-number)).

## Conversions

### `string(value)`

`string(value): string`: the text `print` would write for the value. Works for every type.
`string("x")` is `"x"` (no quotes); `string(null)` is `"null"`.

```aevium
print(string(42) + "!", string(1.0), string([1.5]), string(null), string(true).length)
```

```text
42! 1.0 [1.5] null 4
```

### `integer(value)`

`integer(x): integer` converts a `number` (dropping the fraction toward
zero), a sized whole number, or a `string` (reading the number written in it) to an `integer`. Text
that is not a whole number, and numbers too large for 64 bits, stop the program. See
[conversions](numbers.md#conversions) and [text to number](numbers.md#text-to-number).

### `number(value)`

`number(x): number` converts a whole number or a `string` to a `number`.

```aevium
print(integer(3.99), integer(-3.99), integer("12") + 1, number(3), number("2.5"))
```

```text
3 -3 13 3.0 2.5
```

### `u8(value)`, `i8(value)`, ... `f32(value)`

`u8(x)`, `u16(x)`, `u32(x)`, `u64(x)`, `i8(x)`, `i16(x)`, `i32(x)` keep the low bits of a whole
number (dropping the fraction of a `number` first): `u8(300)` is `44`, `u8(-1)` is `255`. `f32(x)`
rounds to the nearest 32-bit float. See [sized number types](numbers.md#sized-number-types).

`single` is a second name for the type `f32`; there is no `single(x)` conversion (use `f32(x)`).

`usize(x)` converts to `usize`, the unsigned number of pointer size
([sized number types](numbers.md#sized-number-types)). `bigint(x)` makes a whole number of any
size ([internal.bigint](internal-bigint.md#literals-and-the-bigint-type)).

## Numbers

`abs`, `min`, `max`, `pow`, `sqrt`, `round`, `floor` and `ceil` are functions of the global
[`Math`](#math) (`Math.abs(x)`, ...). The one built-in function for numbers is `div`.

### `div(a, b)`

`div(a, b)`: whole-number division, dropping the fraction toward zero (`div(7, 2)` is `3`,
`div(-7, 2)` is `-3`), whatever the file's [division setting](numbers.md#number-settings-exact-division-single-floats).
Both arguments must be whole numbers of the same type (any sized type too); a zero `b` stops the
program.

```aevium
print(div(7, 2), div(-7, 2), div(100, 7))
```

```text
3 -3 14
```

## Stopping

### `assert(condition, message?)`

`assert(condition: boolean)` does nothing when the condition is `true`, and stops the program with
`panic: assertion failed` when it is `false`. `assert(condition, message: string)` adds the message:
`panic: assertion failed: message`. Used in tests ([internal.test](internal-test.md)) and to check
what must hold. See [errors](errors.md#panic-and-assert).

### `panic(message)`

`panic(message: string)` stops the program with `panic: message`, a stack trace, and exit code
101. It never returns, so it can stand where a value of any type is expected:
`if (ok) { value } else { panic("impossible") }`. It can be caught like other errors.

```aevium
function checkAge(age: integer): integer => if (age >= 0) { age } else { panic("negative age") }
print(checkAge(30))
try {
    assert(1 + 1 == 2)
    assert(2 + 2 == 5, "the total is wrong")
} catch (e) {
    print(e.message)
}
```

```text
30
assertion failed: the total is wrong
```

<a id="asm"></a>

## Low level: `asm`

`asm("instructions", a: x, d: y)` runs x86 machine instructions inside Aevium code, on the
native target (with clang or gcc) and the x86 target, in files with manual memory. See
[low-level](low-level.md#inline-assembly-asm).

## `Math`

`Math` is a global, as in JavaScript: there is no module to import. `Math.PI`, `Math.sin(x)`,
`Math.max(a, b)`, `Math.sqrt(x)`; the whole list is in [Math](internal-math.md). The operator
`**` is the power for expressions.

`Math.abs`, `Math.min`, `Math.max` and `Math.pow` keep whole numbers whole: given whole numbers
they give a whole number, given `number`s a `number`. The rest give `number`s, also for whole
arguments (wrap them in `integer(...)` for a whole number).

| Function | Gives |
|---|---|
| `Math.abs(x)` | `x` without its sign, of the same type: `Math.abs(-5)` is `5`, `Math.abs(-2.5)` is `2.5`. The smallest `integer` has no positive counterpart (`Math.abs(-9223372036854775808)` stays negative; on JS and wasm it gives `9223372036854776000`) |
| `Math.min(a, b)`, `Math.max(a, b)` | the smaller / larger of two numbers of the same type: `Math.max(3, 9)` is `9`. With `number`s it is as in JavaScript on every target: a NaN argument gives NaN, and `Math.min(-0.0, 0.0)` is `-0.0`. For the smallest item of an array, use `xs.min()` ([arrays](arrays.md#xsmin-and-xsmax)) |
| `Math.pow(a, b)` | `a` to the power `b`: whole numbers give a whole number (`Math.pow(2, 8)` is `256`, like `2 ** 8`, and a negative exponent stops the program), otherwise a `number` (`Math.pow(2, -1.0)` is `0.5`) |
| `Math.round(x)`, `Math.floor(x)`, `Math.ceil(x)` | the nearest whole number (halves away from zero), the one at or below, the one at or above, as a `number`: `Math.round(2.5)` is `3.0`, `Math.round(-2.5)` is `-3.0`, `Math.floor(-1.5)` is `-2.0` |
| `Math.sqrt(x)` | the square root, as a `number`; `Math.sqrt(-4.0)` is `nan` |

```aevium
print(Math.abs(-5), Math.abs(-2.5), Math.min(3, 9), Math.max(-1.5, -2.5))
print(Math.round(2.5), Math.round(-2.5), Math.floor(-1.5), Math.ceil(-1.5), integer(Math.round(9.5)))
print(Math.sqrt(16.0), Math.sqrt(2), Math.pow(2, 8), Math.pow(2, -1.0), Math.PI)
```

```text
5 2.5 3 -1.5
3.0 -3.0 -2.0 -1.0 10
4.0 1.4142135623730951 256 0.5 3.141592653589793
```

## Built-ins described on other pages

These need no import either:

- `Channel`, `parallel`, `sleep`, `cancelled`: [tasks and channels](concurrency.md).
- `staticAssert`, `embed`, `embedBytes`, `fieldsOf`, `kindOf`: [compile time](compile-time.md).
- `sizeOf`, `offsetOf`: [low-level](low-level.md#sizes-and-addresses-sizeof-at-address).

## Using a built-in as a value

Built-in functions must be called on the spot: `const p = print` and `xs.map(string)` are error
E0208. Wrap them in a lambda: `xs.map(x => string(x))`.

```aevium fails
const show = print
```

```text
error[E0208]: built-in `print` must be called directly
  --> main.av:1:14
   |
 1 | const show = print
   |              ^^^^^ used as a value
   |
   = help: wrap it in a lambda: `x => print(x)`
```

A function of your own cannot be named `print`, `input`, `assert`, `panic`, `asm`, `usize` or a
sized number type such as `u8` (error E0205). `div`, `warn` and `error` you may define
yourself.

See also: [numbers](numbers.md), [errors](errors.md), [Math](internal-math.md),
[internal.process](internal-process.md).
