# internal.random

> **In short.** Random numbers that nobody can guess: `int(min, max)`, `random()` (a fraction
> from 0 to 1), `choice(items)`, `shuffle(items)`, `sample(items, count)`, `normal()`,
> `bytes(count)`, `bits(count)`, `bigBelow(bound)`, `string(length, alphabet)`, `tokenHex`,
> `tokenUrl`, `uuid`. Each one asks the operating system's cryptographic generator, so all of them are
> safe for keys, passwords and games of chance. For numbers that repeat (tests, simulations)
> make a generator with `seeded(n)`.

```aevium
import * as random from internal.random

const die = random.int(1, 7)
const password = random.string(20, "abcdefghijkmnpqrstuvwxyz23456789")
print(die >= 1 && die <= 6, password.length)

const rng = random.seeded(42)     // the same numbers on every run
print(rng.int(1, 7), rng.choice(["heads", "tails"]))
```

```text
true 20
4 heads
```

**On this page**: [security](#security) · [`int`](#randomintmin-max) · [`random`](#randomrandom) ·
[`choice`](#randomchoiceitems) · [`shuffle`](#randomshuffleitems) · [`sample`](#randomsampleitems-count) ·
[`normal`](#randomnormalmean-deviation) · [`bytes`](#randombytescount) · [`bits`](#randombitscount) ·
[`bigBelow`](#randombigbelowbound) · [`string`](#randomstringlength-alphabet) ·
[`tokenHex`](#randomtokenhexcount) · [`tokenUrl`](#randomtokenurlcount) · [`uuid`](#randomuuid) ·
[`seeded`](#randomseededn) · [`setSource`](#randomsetsourceread) ·
[without an operating system](#without-an-operating-system) ·
[differences between targets](#differences-between-targets)

## Security

Every value comes from the operating system's cryptographic random generator, which the system
seeds and keeps reseeding from physical noise. The values are unpredictable and safe for keys,
tokens and passwords. They are not raw physical randomness, and no statistical test can show that
they are.

| Target | What is asked |
|---|---|
| Windows | `RtlGenRandom` |
| Linux, Android | the `getrandom` system call, which waits until the system's generator is seeded |
| macOS, FreeBSD, OpenBSD, NetBSD, illumos | `getentropy` |
| other Unix systems (C route), and a Linux older than 3.17 there | `/dev/urandom` |
| JS, wasm | `crypto.getRandomValues` |
| WASI | `random_get` |
| Python, CircuitPython | `os.urandom` |

What the library does, and what it does not:

- **No generator, pool or buffer of its own.** Every call asks the system again. There is nothing in
  the program's memory to read out, to copy into a second process or task, or to seed.
- **No seed.** No function can make these numbers predictable, not even from inside a library that
  the program uses. Repeatable numbers need a generator of their own, [`seeded(n)`](#randomseededn).
- **No bias.** A draw that would make some results likelier than others is thrown away and drawn again.
- **No weaker source.** When the system gives no bytes, or too few, the program stops; it never goes on
  with a clock, a counter or a seed. It also stops when 16 bytes or more in one request are all equal, or
  when 128 draws in a row are out of range: a working source does that less than once in 2^119 requests.

What nobody can promise:

- The values are as good as the operating system's generator. They are not raw physical randomness.
- Passing statistical tests does not prove randomness or security.
- A processor's random number instruction is its maker's claim. Tests of it catch breakage, not
  backdoors.
- Aevium is garbage-collected: a returned array or string may be copied by the runtime, and the
  library cannot wipe every copy of a secret. Use `bytes` and overwrite the array when done if that
  matters.
- A virtual machine that is saved and resumed twice may repeat values if its operating system does not
  notice.

One call costs one request to the system, some 100 nanoseconds to 2 microseconds (more in JavaScript and
Python). A loop that needs millions of numbers for a simulation or for graphics, not for secrets, is faster with
`random.seeded(random.int(0, 4294967296))`.

## Numbers

### `random.int(min, max)`

`int(min: integer, max: integer): integer`: a whole number from `min` (included) to `max`
(**excluded**), each equally likely: `int(1, 7)` is a dice roll, 1 to 6. `min` must be less than
`max`, otherwise the program stops: `random.int needs min < max (got 5 and 5)`. The range may be up to
2^53 wide, on every target; for wider ones use [`bigBelow`](#randombigbelowbound).

### `random.random()`

`random(): number`: a fraction from `0.0` (included) to `1.0` (excluded): one of the 2^53 multiples of
2^-53, each equally likely. `Math.random()` is the same.

### `random.normal(mean?, deviation?)`

`normal(mean?: number, deviation?: number): number`: a number from the normal ("bell curve")
distribution: most results are near `mean` (default `0.0`), about two thirds within `deviation`
(default `1.0`) of it.

### `random.bits(count)`

`bits(count: integer): Big`: a whole number of `count` random bits, from 0 to 2^count - 1, as a
[big number](internal-bigint.md). A `count` of 0 or less gives 0.

### `random.bigBelow(bound)`

`bigBelow(bound: Big): Big`: a [big number](internal-bigint.md) from 0 to `bound` - 1, each equally likely.
`bound` must be above 0, otherwise the program stops: `random.bigBelow needs a bound above 0`.

```aevium
import * as random from internal.random
import * as bigint from internal.bigint

const x = random.random()
print(x >= 0.0 && x < 1.0, random.int(-1, 0))
const ticket = random.bigBelow(bigint.big(10).pow(30))     // up to 30 digits
print(ticket < bigint.big(10).pow(30), random.bits(256).bitLength() <= 256)
```

```text
true -1
true true
```

## Arrays

### `random.choice(items)`

`choice<T>(items: T[]): T`: one item of the array, each equally likely. An empty array stops the
program: `cannot choose from an empty array`.

### `random.shuffle(items)`

`shuffle<T>(items: T[])`: puts the items of the array in a random order, every order equally likely,
**changing the array**. Gives back nothing (shuffle a `copy()` to keep the original).

### `random.sample(items, count)`

`sample<T>(items: T[], count: integer): T[]`: a new array of `count` different items of the array
(different positions; equal values may repeat if the array has repeats), in random order. `count`
larger than the array stops the program: `cannot take 2 different elements from an array of 1`.
`count` 0 gives `[]`.

```aevium
import * as random from internal.random

const names = ["Ada", "Bo", "Cy", "Di"]
const winners = random.sample(names, 2)
print(winners.length, winners[0] != winners[1], names.includes(random.choice(names)))
random.shuffle(names)
print(names.length)
```

```text
2 true true
4
```

## Bytes, passwords and tokens

### `random.bytes(count)`

`bytes(count: integer): u8[]`: `count` random bytes, for keys, nonces and salts. A count of 0 gives `[]`; a
negative one stops the program. In a kernel see [without an operating system](#without-an-operating-system).

### `random.string(length, alphabet)`

`string(length: integer, alphabet: string): string`: `length` characters, each an equally likely
character of `alphabet`: a password or a code to type. `alphabet` needs at least one character; a
character that is in it twice is twice as likely.

### `random.tokenHex(count)`

`tokenHex(count: integer): string`: `count` random bytes as hexadecimal text, so 2 * `count` characters.

### `random.tokenUrl(count)`

`tokenUrl(count: integer): string`: `count` random bytes as Base64url text (`A-Z a-z 0-9 - _`, no `=`), which
can stand in an address or a file name as it is: a session or password reset token. 32 bytes, 43
characters, are more than anyone can guess.

### `random.uuid()`

`uuid(): string`: a random identifier in the standard form (UUID version 4), such as
`3f2b8c1e-9d4a-4f6b-8a1c-0e5d7b9a2c4f`: 36 characters, the 15th always `4`.

```aevium
import * as random from internal.random

const key = random.bytes(16)
const id = random.uuid()
print(key.length, id.length, id[14], id[8])
print(random.string(6, "0123456789").length, random.tokenHex(16).length, random.tokenUrl(32).length)
```

```text
16 36 4 -
6 32 43
```

## Repeatable numbers

### `random.seeded(n)`

`seeded(n: integer): Seeded`: a generator that starts from `n`. The same `n` gives the same numbers on every
run and every target, which makes tests and simulations repeatable and lets a game replay a level. It has
`int`, `random`, `choice`, `shuffle`, `sample` and `normal`, used like the functions above. Each generator goes
its own way: using one changes neither another one nor the functions of the module.
Its numbers have 32 random bits: in a range wider than 2^32, `int` leaves most values out.

It is **not** for secrets: it has 32 bits of state, so anyone who sees a few numbers can work out all the others.
That is why it has no `bytes` and no `uuid`.

```aevium
import * as random from internal.random

const rng = random.seeded(42)
print(rng.random(), rng.int(1, 7), rng.int(1, 7))
const xs = [1, 2, 3, 4, 5]
rng.shuffle(xs)
print(xs, rng.choice(["a", "b", "c"]), rng.sample([10, 20, 30, 40], 2))
print(rng.normal(), rng.normal(100.0, 15.0))
print(random.seeded(42).random())
```

```text
0.6011037519201636 3 6
[3, 5, 2, 1, 4] b [40, 30]
-0.444000971801451 100.0951699484252
0.6011037519201636
```

### `Seeded`

The type of `seeded(n)`'s generator, for a function that takes one: `function deal(rng: random.Seeded)`. Its
methods are `random()`, `int(min, max)`, `choice(items)`, `shuffle(items)`, `sample(items, count)` and
`normal(mean?, deviation?)`.

`random.seed(n)`, which made every function of the module repeatable, was removed: it let any
library of a program make all of its random numbers predictable. The compiler says so
([E0137](error-codes.md)) and names `seeded`, which gives the same numbers for the same `n`.

## Kernels

### `random.setSource(read)`

`setSource(read: (count: integer) => u8[])`: for a program without an operating system (a
kernel, `--freestanding`): from now on every function of this module takes its bytes from `read`. `read(n)`
gives 1 to `n` random bytes (fewer is fine: it is asked again for the rest); an empty answer
stops the program. A program with an operating system stops here instead: its random bytes come
from the system, and nothing replaces that.

## Without an operating system

A kernel has no operating system to ask, so every function but `seeded` (and the libraries on them:
keys in `internal.crypto` and `internal.pubkey`, primes in `internal.bigint`) takes its bytes, in this order, from

1. the source the kernel gave to `setSource`, if it gave one: a random number device. Its
   bytes are used as they come, so test the device (NIST SP 800-90B, section 4.4) before giving it;
2. otherwise the processor's instruction: x86 `rdseed`, else `rdrand` (the 64-bit forms in
   64-bit code; 32-bit code has only the 32-bit ones); arm64 `rndrrs`, else `rndr` (FEAT_RNG; in
   kernels built through C, `-t native --arch arm64`: the arm64 target's own kernels have no
   library calls yet). Every word runs through the health tests of NIST SP 800-90B section 4.4
   first, the first 1024 words
   of an instruction only through them. An instruction that gives 0, gives nothing in 1000 tries
   (`rdseed`, `rndrrs`; 10 for the others) or fails a test is not used again, and the next one takes over;
3. otherwise nothing: the program stops, with `no random source: this processor has no random number
   instruction (...) and the kernel set none with random.setSource`, or `no random source left:` and
   why each instruction was stopped. Bytes for keys never come from a clock or a fixed seed.

The processor's instructions are trusted as far as their maker is: the checks catch a broken one, not
a predictable one. A kernel with another source can give it to `setSource`.

```text
import * as random from internal.random

function kernel_main() {
    // (`device` reads the machine's random number device, tested as it goes)
    random.setSource((n: integer): u8[] => device.read(n))
    const key = random.bytes(32)
}
```

The secret that a kernel's `Map` and `Set` hashes start from (so that chosen keys do not all land in
one slot) comes from the processor's instruction too (a tested word in kernels built through C, one word that
is not 0 on the x86 target); on a processor without one it is the cycle
counter mixed with addresses, which an attacker may guess. It is never used for `bytes`. A kernel built
through C draws it at the start, so there a processor whose instructions all fail stops the kernel before
it can call `setSource`.

Firmware for microcontrollers (`--board`) has no random source of its own: every function but
`seeded` is refused when it is built with its own backend; built through C (`-t native`), they need
a `setSource`. Its hash secret is a constant mixed with a timer, the same on many boots: no protection
against chosen keys. `seeded(n)` works everywhere.

## Differences between targets

- `seeded(n)` gives the same numbers on every target. The other functions mean the same everywhere and ask
  the source named under [security](#security).
- Kernels and firmware: see [without an operating system](#without-an-operating-system).
- A CircuitPython board without a hardware random number generator has no `os.urandom`: the program
  stops at the first draw. Boards without long integers (SAMD21) have no `seeded`, `bits` or `bigBelow`, and
  `int` only for ranges below 2^30.
- Code that runs while the program is compiled (`comptime`) cannot use random numbers: its result has to be
  the same on every build.

See also: [Math](internal-math.md) (`Math.random`), [internal.crypto](internal-crypto.md),
[internal.test](internal-test.md).
