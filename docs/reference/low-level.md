# Working at a low level

> **In short.** Aevium can control memory exactly when you need it: sized numbers (`u8`,
> `i32`, ...), byte arrays (`u8[]`), object layouts like C structs, `raw` / `packed` / `union`
> types with fixed-size array fields, bitfields, big-endian fields, objects inside objects and
> chosen alignment, objects placed at a given address (`Type.at(address)`), typed pointers
> (`ptr<T>`), raw memory (`internal.mem`), routines written in assembly or C (`extern function`), inline
> assembly (`asm(...)`), and programs with no operating system underneath (`--freestanding`).
> The features that can damage memory need `"use manual memory"`, and most need native code.

**On this page**

- [Safe and manual memory](#safe-and-manual-memory)
- [Bytes and sized numbers](#bytes-and-sized-numbers)
- [How objects are laid out](#how-objects-are-laid-out)
- [`raw`, `packed` and `union` types](#raw-packed-and-union-types)
- [Fixed-size arrays](#fixed-size-arrays)
- [Bitfields](#bitfields)
- [Big-endian fields](#big-endian-fields)
- [An object inside another: `inline`](#an-object-inside-another-inline)
- [Alignment: `align(N)`](#alignment-alignn)
- [Sizes and addresses: `sizeOf`, `at`, `address`](#sizes-and-addresses-sizeof-at-address)
- [`volatile`](#volatile)
- [`atomic<T>`](#atomict)
- [Raw memory: `internal.mem`](#raw-memory-internalmem)
- [Typed pointers: `ptr<T>`](#typed-pointers-ptrt)
- [Code written in assembly or C: `extern function`](#code-written-in-assembly-or-c-extern-function)
- [Function pointers: `fnptr`](#function-pointers-fnptr)
- [Inline assembly: `asm`](#inline-assembly-asm)
- [Programs without an operating system: `--freestanding`](#programs-without-an-operating-system---freestanding)
- [The x86 target](#the-x86-target)
- [The Aevium assembler and linker: `av asm`, `av link`](#the-aevium-assembler-and-linker-av-asm-av-link)
- [What is missing](#what-is-missing)

## Safe and manual memory

By default (`memory = "safe"`), a program cannot damage memory by mistake: every array access is
checked, objects are freed only when nothing uses them, and there is no way to name an arbitrary
address. These features break that promise, because a single wrong number can corrupt memory
silently:

- `internal.mem` (reading and writing at addresses),
- `Type.at(address)` (an object placed at an address),
- `ptr<T>(address)` and `p[i]` (a typed pointer),
- reading an `inline` field as an object (`packet.header`: a reference into `packet`),
- `asm(...)` (machine instructions),
- `extern function` (code from outside Aevium).

A file that uses them must say so with the first line `"use manual memory"` (or the whole project
with `memory = "manual"` in `control/config.avc`). Otherwise each use is error E0393, which
explains this. Everything else on this page (sized numbers, byte arrays, layouts, `raw` types
with their bitfields and big-endian fields, declaring, making, printing and comparing types with
`inline` fields, `sizeOf`, `address()`) is allowed in safe files.

```aevium fails
raw class Entry { declare { kind: u8 } }
const e = Entry.at(0x9000)
```

```text
error[E0393]: `Type.at(address)` (an object placed at an address) needs manual memory
  --> main.av:2:11
   |
 2 | const e = Entry.at(0x9000)
   |           ^^^^^^^^^^^^^^^^ not allowed with safe memory
   |
   = note: with safe memory (the default) a program cannot damage memory by mistake; raw memory, placed objects, assembly and outside code are the features that can
   = help: put the line `"use manual memory"` at the top of this file, or set `memory = "manual"` under `[language]` in control/config.avc
```

## Bytes and sized numbers

The sized number types (`u8` ... `u64`, `i8` ... `i32`, `f32`) are described in
[numbers](numbers.md#sized-number-types). A `u8[]` is a buffer of bytes (one byte per element in
native code and on the x86 target). [internal.text](internal-text.md) converts text to and from bytes,
[internal.bits](internal-bits.md) gives the bytes of a `number`, and
[internal.fs](internal-fs.md) reads and writes binary files.

```aevium
import * as bits from internal.bits
import * as text from internal.text

const header: u8[] = [0, 97, 115, 109]            // the first bytes of a .wasm file
header.push(u8(1))
const packed = integer(header[1]) << 8 | integer(header[2])
print(header, packed, text.toBytes("hé"), bits.floatBytes(1.0))
```

```text
[0, 97, 115, 109, 1] 24947 [104, 195, 169] [0, 0, 0, 0, 0, 0, 240, 63]
```

## How objects are laid out

In native code, an object of a `class` type is laid out like a C struct: an 8-byte
header that identifies its type, then the fields in the order written, each at the next offset
that suits its size. Choosing field types chooses the layout:

```aevium
class Pixel {
    declare {
        r: u8
        g: u8
        b: u8
        alpha: f32
    }
}
const p = Pixel { r: 255, g: 128, b: 0, alpha: 0.5 }
p.r += 1               // wraps around to 0
print(p)
```

```text
Pixel { r: 0, g: 128, b: 0, alpha: 0.5 }
```

Here `r`, `g`, `b` are at offsets 8, 9, 10 and `alpha` at 12; one `Pixel` is 16 bytes. Editors
show these numbers when you hover a type; the native backend checks them against the C compiler on
every build.

## `raw`, `packed` and `union` types

A word before `class` changes the layout:

| Layout | Meaning |
|---|---|
| `raw class T { ... }` | no header: exactly the fields, laid out as the system's C would (with gaps for alignment; on 32-bit Linux an 8-byte number is aligned to 4, as its C does: write `align(8)` for the same layout everywhere) |
| `packed class T { ... }` | no header and no gaps: each field right after the previous one |
| `union class T { ... }` | every field starts at offset 0: all fields share the same bytes |

Such types cannot be inherited from or extend another (E0374), or be used through an interface,
because an object no longer records what type it is. They work on every target as ordinary objects;
their sizes and addresses matter only in native code. A literal of a `raw` or `packed` type may
leave out any number or boolean field: it starts as 0 (`Regs { ctrl: 1 }`). Fields of other
types (strings, references, `ptr<T>`, `fnptr`) must be given.

**Device registers in a `packed` type.** In a `--freestanding` program, a whole-number field of
2, 4 or 8 bytes of a `packed` type is read and written in one access of its size when its
address is a multiple of that size (a register), and byte by byte otherwise (a header inside a
buffer). The C compiler alone would split every such access into bytes on processors that need
aligned accesses (RISC-V, Cortex-M0). A `raw` type needs nothing: its fields are aligned. On the
x86 target every field is one access (a `u64` is two 32-bit ones, the low word first).

**`raw` or `value`?** A [`value class`](value-types.md) type has no header either, but it is for
ordinary data that should be copied and packed tightly (points, colors, records in big arrays):
a value is copied on assignment, a `Point[]` holds the points themselves side by side, and it
works the same on every target. `raw`, `packed` and `union` types are for memory whose layout is
dictated from outside (hardware registers, file headers, kernel structures): their objects are
still references, are not copied on assignment, and can sit at a given address
(`Type.at(address)`, native code only).

**Unions** look at the same bytes in two ways. A union literal gives exactly one field (the other
bytes are zero); fields can only be numbers, booleans and fixed-size arrays of them (a string,
array or object field is error E0377). Nothing records which field was written last.

```aevium target=native
union class Word {
    declare {
        value: u32 // offset 0, 4 bytes
        bytes: u8[4] // offset 0, the same 4 bytes
    }
}

const w = Word { value: 0x11223344 }
print(w.bytes)          // the lowest byte comes first
w.bytes[0] = 0
print(w.value, sizeOf(Word))
```

```text
[68, 51, 34, 17]
287453952 4
```

## Fixed-size arrays

A field of a `raw`, `packed` or `union` type can be a fixed-size array, `name: u8[16]`, whose
elements are stored inside the object itself (an ordinary `u8[]` field holds a reference to an
array stored elsewhere). A field of a `value class` type can be one too, and so can the whole type
of a variable, a parameter or a result (`let v: u8[4] = [1, 2, 3, 4]`); those work without any
`raw` type.

- It always has exactly that many elements: a literal leaves it out (all zeros) or gives all of
  them (another count is error E0376).
- `x.name[i]` reads and writes one element in place; `x.name = [...]` copies a whole array of the
  same length in; using `x.name` as a value gives a copy.
- Methods that would change the length (`push`, `pop`, ...) are error E0376.
- The size is a number or the name of a compile-time constant: `u8[SIZE]` with `const SIZE = 16`
  (see [compile time](compile-time.md#constants-as-array-sizes)).

```aevium target=native
raw class Name {
    declare {
        text: u8[4]
        n: u8
    }
}

const a = Name { n: 3 }
a.text[0] = 72
print(a)
a.text = [1, 2, 3, 4]
const copy = a.text
copy[0] = 9
print(a.text, copy, sizeOf(Name))
```

```text
Name { text: [72, 0, 0, 0], n: 3 }
[1, 2, 3, 4] [9, 2, 3, 4] 5
```

## Bitfields

A field of a `raw` or `packed` type can be some bits of a whole number: `name: u32 : 3` is three
bits of a `u32`. Bitfields of the same size that follow each other share one number of that
size, the first in its lowest bits (as C compilers lay them out on x86, ARM and RISC-V).

```aevium
raw class Control {
    declare {
        enable: u32 : 1 // bit 0
        mode: u32 : 3 // bits 1 to 3
        level: i32 : 4 // bits 4 to 7, signed: -8 ... 7
        reserved: u32 : 24 // the rest of the 32 bits
        ready: boolean : 1 // the next byte: one bit as a boolean
        kind: u8 : 7
    }
}

const c = Control { enable: 1, mode: 5, level: -3 }
c.mode += 1
c.mode = 9                  // does not fit in 3 bits: the upper bit is lost
c.ready = true
print(c)
print(c.mode, c.level)
```

```text
Control { enable: 1, mode: 1, level: -3, reserved: 0, ready: true, kind: 0 }
1 -3
```

- The type is `u8`, `u16`, `u32`, `u64`, `i8`, `i16`, `i32`, `integer`, or `boolean` (one bit).
  A bitfield is read as that type; a signed one keeps its sign. Writing a value that does not
  fit keeps the lowest bits, as sized numbers do.
- A literal may leave a bitfield out: it starts as 0.
- **A group may leave bits over** (`enable: u32 : 1` and `mode: u32 : 3` alone): its number
  still takes the whole size of its type, the next field comes after it, and writing a bitfield
  of the group sets the bits no bitfield names to 0 (naming them, `reserved: u32 : 28`, keeps
  what is in them instead). A group must start right where the field before it ends (E0387
  otherwise): C compilers disagree about bitfields after a gap; with this rule GCC, clang and
  Microsoft's compiler all lay the type out the same way (as C's own bitfields with an unnamed
  `uint32_t : 28` filling the group), and so does Aevium on every target. A bitfield cannot be a field of a `union` itself:
  put the bitfields in a `raw` type and store it [`inline`](#an-object-inside-another-inline).
- Reading a bitfield reads its whole number once; writing one reads the number, changes the
  bits and writes it back once. For a device register this is one read and one write of the
  register's size (in `--freestanding` programs the access is `volatile`). Two bitfields of one
  register written one after the other are two such steps.
- Bitfields work on every target (the interpreter, JS and WebAssembly too) and need no manual
  memory. They are stored in a hidden field per group, which has no name in the program.
  (On JS and WebAssembly an `integer` is exact up to 2^53, as everywhere on those targets: a
  signed bitfield of an `integer`, or an `i64be` field, is exact up to that size there. `u64`
  ones are exact.)
- A top-level `const` whose value is a whole number written out can be stored in a bitfield
  (or any sized field) as the number itself: `c.mode = MODE_FAST` with `const MODE_FAST = 2`.

**Bitfields of an enum.** `mode: Mode : 2` stores a plain enum (variants without carried values,
values that are whole numbers or none) in some bits. It is written as a `Mode` and read as a
`Mode || null`: `null` when the bits hold a value no variant has (a register may).

```aevium
enum Mode { Off, Slow, Fast }
enum Speed { Low = 1, High = 3 }

raw class Ctrl {
    declare {
        enable: u32 : 1
        mode: Mode : 2
        speed: Speed : 2
        rest: u32 : 27
    }
}

const c = Ctrl { enable: 1, mode: Mode.Fast }
c.speed = Speed.High
print(c, c.mode == Mode.Fast)
```

```text
Ctrl { enable: 1, mode: Mode.Fast, speed: Speed.High, rest: 0 } true
```

An enum bitfield shares the number of the bitfields beside it; a group of enum bitfields only
is as large as its bits (8, 16, 32 or 64). A type that is not such an enum, or a value that does
not fit in the bits, is E0387.

**Read-only and write-only fields.** For device registers, a field, bitfield or big-endian field
can be marked `readonly` (the program only reads it) or `writeonly` (it only writes it):

```aevium fails
raw class Uart {
    declare {
        readonly status: u32 : 8
        reserved: u32 : 24
        writeonly data: u32
    }
}

const u = Uart {}
u.data = 65
u.status = 1            // E0382: it is `readonly`
print(u.data)           // E0400: it is `writeonly`
```

A `readonly` bitfield or big-endian field cannot be given in a literal either (it starts as 0);
a plain `readonly` field can, as in other types. A `writeonly` member is left out of `print`.
Writing a bitfield still reads its group first: write a write-only register whole (a union's
`value` field) when reading it does harm.

## Big-endian fields

Network packets, and SCSI and USB structures, store numbers with the highest byte first. A
field of a `raw`, `packed` or `union` type declared `u16be`, `u32be`, `u64be`, `i16be`, `i32be`
or `i64be` is stored that way and read and written as an ordinary `u16`, `u32`, ...: the bytes
are turned around at each read and write.

```aevium target=native
"use manual memory"
import * as mem from internal.mem

packed class UdpHeader {
    declare {
        source: u16be
        destination: u16be
        length: u16be
        checksum: u16be
    }
}

const h = UdpHeader { source: 53, destination: 1024, length: 8, checksum: 0 }
h.length += 12
print(h.destination, h.length, h)
print(mem.bytesAt(h.address(), 8))
```

```text
1024 20 UdpHeader { source: 53, destination: 1024, length: 20, checksum: 0 }
[0, 53, 4, 0, 0, 20, 0, 0]
```

These types exist only as field types (E0389 elsewhere: a variable or parameter is a plain
`u16`). A literal may leave such a field out (0). They work on every target; a fixed-size array
of them (`u16be[4]`) is not possible yet.

## An object inside another: `inline`

A field whose type is another `raw` type holds a reference to an object stored elsewhere.
Written `inline`, the other object is stored inside this one, as a nested struct is in C:
`header: inline Header`. `inline Header[4]` stores four of them one after the other; the count
may be a constant of the same file written as a plain whole number (`const PARTS = 4`,
`inline Header[PARTS]`; other constants are E0398).

```aevium target=native
"use manual memory"
import * as mem from internal.mem

packed class Header {
    declare {
        kind: u8
        length: u16be
    }
}
raw class Packet {
    declare {
        id: u32
        header: inline Header // the Header itself: offset 4, 3 bytes
        parts: inline Header[2] // two more, one after the other
        crc: u32
    }
}

const p = Packet { id: 7, header: Header { kind: 1, length: 20 }, crc: 0 }
p.header.length += 1                // changes the bytes inside `p`
p.parts[1].kind = 9
const h = Header { kind: 3, length: 4 }
p.parts[0] = h                      // copies the object in
h.kind = 0
print(p)
print(sizeOf(Packet), mem.bytesAt(p.address() + 4, 9))
```

```text
Packet { id: 7, header: Header { kind: 1, length: 21 }, parts: [Header { kind: 3, length: 4 }, Header { kind: 9, length: 0 }], crc: 0 }
20 [1, 0, 21, 3, 0, 4, 9, 0, 0]
```

- `p.header` is the object inside `p`, not a copy: `p.header.kind = 1` and
  `const h = p.header; h.kind = 1` both change `p`. Keep `p` itself in a variable while such a
  reference is used: native code keeps `p` alive through it, the x86 and thumb targets do not
  (their collectors know an object by its first address only). That is why reading an `inline`
  field needs manual memory (E0393). Making, assigning (`p.header = other`), printing and
  comparing objects with `inline` fields do not.
- `p.header = other` copies the bytes of `other` in. A literal gives an `inline` field as an
  object (which is copied in) or leaves it out (zeros).
- `p.parts` is a [`ptr<Header>`](#typed-pointers-ptrt) to the first of the row:
  `p.parts[i]` is the i-th object and `p.parts[i] = other` copies one in. The index is not
  checked against the count, and using it needs manual memory. The count is written
  in the type.
- The inner type may be `raw`, `packed` or `union`, and a `union` may hold `inline` fields:
  that is how a number and its bits are two views of the same bytes
  (`union class Reg { value: u32, bits: inline RegBits }`). A type cannot hold itself (E0398).
- `inline` fields need native code or the x86, thumb or riscv target, like `address()` (E0913
  on the interpreter, JS and wasm). A program that prints such an object on the interpreter is
  refused the same way.

## Alignment: `align(N)`

`align(N)` after a type's name makes its objects start at a multiple of N bytes (and their size
a multiple of N); after a field's type, it makes that field start at a multiple of N. N is a
power of two.

```aevium target=native
raw class FxState align(16) {
    declare {
        control: u16
        status: u16
        area: u8[28]
    }
}
raw class Counters {
    declare {
        hits: u64
        misses: u64 align(64) // on a cache line of its own
    }
}

const s = FxState { control: 0x37F, status: 0 }
print(sizeOf(FxState), s.address() % 16, sizeOf(Counters))
```

```text
32 0 128
```

- An alignment can only be raised: less than the fields need is E0398 (use `packed` for a
  layout without gaps). In a `packed` type, `align(N)` on a field still moves that field.
- Objects the program makes with a literal are placed at such an address too (`align(4096)`
  gives a page-aligned object), also inside another object (`inline`) and in firmware.
  In programs built for the x86 target, an object with more than 8 bytes of alignment that
  was made with a literal is placed inside a larger block: with only numbers it is never given
  back to the collector; one that holds strings, objects or arrays is a block of its own (the
  collector keeps what it holds and gives it back), at the cost of up to N bytes lost per object.
- `Type.at(address)` does not check the address.

## Sizes and addresses: `sizeOf`, `at`, `address`

- `sizeOf(T)`: the size in bytes of a `raw`, `packed` or `union` type, of a number type
  (`sizeOf(u32)` is 4, `sizeOf(usize)` 4 or 8), of `boolean` (1) or of a pointer (`sizeOf(ptr<T>)`, `sizeOf(fnptr<...>)`: the address size, 4 or 8). `offsetOf(T, field)`: where a
  field of a `raw` / `packed` / `union` type starts, in bytes (a big-endian, `inline` or
  `writeonly` field too; a bitfield has none). A field inside an `inline` field: `offsetOf(Outer, header.length)` (the two offsets added; a path through a field that is not `inline` is E0341). Both are numbers the compiler works out for the
  target being compiled for, so they are constants anywhere one may stand: the size of a
  fixed-size array (`u8[sizeOf(Header)]`), `staticAssert(sizeOf(Header) == 7)`, `comptime`, and
  on every target (the interpreter, JS and wasm use the layout of the 64-bit targets). An ordinary
  class has no fixed layout: `sizeOf` refuses it (E0341). Before language 0.7 the size was
  written `Type.sizeOf()` (`av fix` rewrites it).
- `object.address()`: where such an object is in memory, as an `integer`. An object never moves,
  so its address stays the same while the object is in use; keep the object itself in a
  variable while the address is used (the number alone does not keep it alive).
- `Type.at(address)`: the object of that type that lives at `address`, not a copy: changing its
  fields writes to that memory. This is how a table handed over by hardware or a boot loader is
  read. Needs manual memory.

`address()` and `at` need native code (error E0913 on the interpreter, JS and wasm). If the type has its own
method named `address`, that one is called; a *field* may be named `address` (`e.address` is the
field, `e.address()` the location).

```aevium target=native
"use manual memory"
import * as mem from internal.mem

packed class Header {
    declare {
        magic: u8 // offset 0
        size: u32 // offset 1: no gap
        tag: u16 // offset 5
    }
}
raw class Entry {
    declare {
        kind: u8 // offset 0
        length: u16 // offset 2: after a gap of 1 byte
    }
}

print(sizeOf(Header), sizeOf(Entry))
const h = Header { magic: 0x7F, size: 100, tag: 2 }
print(mem.bytesAt(h.address(), 7))

const e = Entry { kind: 1, length: 20 }
const where = e.address()
const same = Entry.at(where)       // the same object, not a copy
same.length = 21
print(e.length, mem.readU16(where + 2))
```

```text
7 4
[127, 100, 0, 0, 0, 2, 0]
21 21
```

Fields of an object from `Type.at` are ordinary memory accesses, which the compiler may combine
or reorder: fine for tables in memory, not for device registers (use `internal.mem` for those).
In `--freestanding` programs (kernels, firmware) the fields of `raw`, `packed` and `union`
types are `volatile` instead, so device registers can be read through them
([firmware](firmware.md#device-registers)).

## `volatile`

`volatile` before a type says that something else than the program reads or writes that memory
(a device, another processor): every read and every write is one access of the type's width, in
the order written; none is left out, merged with another or moved past another volatile access.
It is written in two places:

- a field of a `raw`, `packed` or `union` class: `status: volatile u32`. That field is volatile in
  every build (without `volatile`, fields are volatile in `--freestanding` builds only, as above);
- a pointer type: `ptr<volatile u32>(0x4000_C000)`. Reads and writes through a `ptr<T>`, and the
  `internal.mem` reads and writes, are already single accesses in order on every target, so
  `ptr<volatile T>` means what `ptr<T>` does and says so to the reader.

Anywhere else (a variable, a parameter, a field of an ordinary class) it is error E0342: the
compiler keeps those where it chooses and nothing else can reach them. A value shared with an
interrupt handler or another core is an `atomic<T>`.

```aevium target=native
"use manual memory"

raw class Uart {
    declare {
        data: volatile u32
        status: volatile u32
    }
}
const regs = Uart { data: 0, status: 1 }
const p = ptr<volatile u32>(usize(regs.address()))
p[0] = 65
print(regs.data, p[1], sizeOf(Uart), offsetOf(Uart, status))
```

```text
65 1 8 4
```

## `atomic<T>`

`atomic<u32>`, `atomic<i32>`, `atomic<u64>`, `atomic<integer>` and `atomic<usize>` hold a number
that is read and changed in one indivisible step, as other processors, threads of C code and
interrupt handlers see it. Every operation is sequentially consistent (no reordering around it):

| Method | Does | Gives |
|---|---|---|
| `load()` | reads | the value |
| `store(v)` | writes | |
| `add(v)`, `sub(v)` | adds, subtracts (wrapping) | the value before |
| `exchange(v)` | writes | the value before |
| `cas(expected, v)` | writes `v` only if the value is `expected` | `true` when it wrote |
| `bitAnd(v)`, `bitOr(v)`, `bitXor(v)` | `&`, `\|`, `^` with `v` | the value before |

`atomic<u32>(0)` makes one (a small object of its own); in a field of a `raw`, `packed` or
`union` class, `count: atomic<u32>` is stored in place, with the layout of a `u32` (reading such a
field gives a reference into the object, as an `inline` field does, so it needs manual memory).
Other sizes (`u8`, `u16`, `boolean`) are E0343: not every processor has those operations; keep a
flag in an `atomic<u32>`.

```aevium
const ticks = atomic<u32>(0)
function onTick() {
    ticks.add(1)
}
for (const i of 0..5) {
    onTick()
}
let seen = ticks.load()
while (!ticks.cas(seen, seen * 10)) {
    seen = ticks.load()
}
print(ticks.load(), ticks.exchange(1), ticks.bitOr(6), ticks)
```

```text
50 50 1 7
```

Tasks share nothing (an atomic, like every low-level object, cannot be sent to a task: E0482), so
`atomic<T>` is for memory shared outside the task model: interrupt handlers, the cores of a
kernel, threads that C code starts, memory shared with a device. Where the operations come from:
the `internal.mem` atomic functions (x86 `lock` instructions, arm64 `ldaxr`/`stlxr`, C `__atomic`
builtins). On firmware (`-t thumb`, `-t riscv`) each operation runs with interrupts masked for its
few instructions, which makes it one step for interrupt handlers on that core (Cortex-M0 has no
`ldrex`; every supported board runs one core). The interpreter, JS and wasm have neither threads
that share memory nor addresses: there the methods are plain reads and writes, and atomic fields
of `raw` classes are not available (E0913, as `inline` fields).

## Raw memory: `internal.mem`

Reading and writing numbers at addresses, blocks outside the garbage collector, copying and
filling bytes, and atomic operations for memory several threads or processors share
(`mem.atomicLoadU32` ... `mem.atomicCompareExchangeUsize`, `mem.atomicFence`; native C,
x86, arm64, wasi, thumb and riscv code, also freestanding; [`atomic<T>`](#atomict) is the typed
form): see [internal.mem](internal-mem.md#atomic-operations).

A second call stack in an ordinary program (no manual memory, every hosted target), for a
scheduler or an interpreter: [internal.fiber](internal-fiber.md). `mem.stackSwitch` stays the
way for kernels and firmware.

## Typed pointers: `ptr<T>`

A `ptr<T>` is an address together with the type of what is stored there. `T` is a number, a
`boolean`, a `raw` / `packed` / `union` type, or another pointer. It takes the room of an
address (8 bytes, 4 on 32-bit targets) and fits in a `raw` field, a variable, a parameter or an
array.

```aevium target=native
"use manual memory"
import * as mem from internal.mem

raw class Entry {
    declare {
        key: u32
        value: u32
    }
}

const block = mem.alloc(64)
mem.fill(block, 0, 64)

const numbers = ptr<u32>(block)     // the address, read as u32 values
numbers[0] = 10
numbers[1] = 20
numbers[1] += 1
let p = numbers + 1                 // one u32 further: 4 bytes
print(p[0], numbers[0] + numbers[1], usize(p) - usize(numbers), p == numbers + 1)

const entries = ptr<Entry>(block)   // the same memory, as Entry objects
entries[1].value = 7
const second = entries[1]           // the object at that address, not a copy
second.key = 5
print(entries[1], numbers[2], numbers[3], sizeOf(Entry))
entries[2] = Entry { key: 1, value: 2 }
print(numbers[4], numbers[5])

const nothing = ptr<Entry>(0)
print(nothing.isNull(), entries.isNull(), integer(entries) == block)
mem.free(block)
```

```text
21 31 4 true
Entry { key: 5, value: 7 } 5 7 8
1 2
true false true
```

| | |
|---|---|
| `ptr<T>(address)` | a pointer from an address (`usize`, `integer`) or from another pointer |
| `p[i]` | the i-th `T` after the address: a number is read; a `raw` object is the object there |
| `p[i] = v`, `p[i] += v` | writes a number; copies a whole `raw` object in |
| `p + n`, `p - n`, `p += n` | the pointer `n` values further or back (`n` times the size of `T`) |
| `p == q`, `p < q`, ... | compares the addresses of two pointers of the same type |
| `p.isNull()` | is the address 0 |
| `usize(p)`, `integer(p)` | the address as a number |

- Nothing is checked: `p[i]` reads whatever is at that address, also when the address is 0.
  Making a pointer and using `p[i]` need manual memory (E0393), and native code or the x86,
  thumb or riscv target (E0913 on the interpreter, JS and wasm).
- Reads and writes of numbers through a pointer happen exactly as written, as with
  [`internal.mem`](internal-mem.md#reading-and-writing-values): right for device memory
  (`ptr<u16>(0xB8000)[0] = 0x0F41`).
- The distance between two pointers is `usize(a) - usize(b)` bytes. A pointer may point at
  `fnptr`s (a table of functions, one address each: `ptr<fnptr<(integer) => integer>>(block)[1](5)`);
  a pointer to a string, an array or an ordinary object is not possible (E0399).
- Printed, a pointer shows as its address. An `extern` function and a `fnptr` can take and give
  pointers; C sees a plain pointer.

## Code written in assembly or C: `extern function`

`extern function name(parameters): result` declares a routine that is linked in from another
object file (assembly or C). Its parameters and result should be numbers or booleans. Needs manual
memory. In a freestanding build, functions that take and return numbers also get plain C names, so
assembly can call Aevium.

```text
"use manual memory"
extern function outb(port: u16, value: u8)
extern function inb(port: u16): u8

outb(0x3F8, 65)                     // send "A" to the first serial port
```

To call a function of a library that comes with the system (or any DLL / shared library), name
the library: see the next section.

**Symbols from outside: `extern const`.** `extern const name: usize` is the address of a symbol
defined outside Aevium: one the linker layout makes (`__image_end`, `__start_stack`, the
`[symbols]` of `link.avc`), a label of the boot code, or a C variable linked in. `= "c_name"`
gives the symbol's own name when the Aevium one differs. The type is `usize` (or `integer`); what
is at the address is read with `internal.mem`. Native code and the x86 target, with manual memory.

```text
extern const __image_end: usize                   // the first byte after the kernel image
extern const bootTable: integer = "host_table"
const heapStart = (integer(__image_end) + 4095) & -4096
```

## C libraries: `extern "library" function`

`extern "library" function name(parameters): result` declares a function of a C library: a
Windows DLL (`"kernel32"`, `"user32"`, `"ws2_32"`, or a file name such as `"SDL2.dll"`) or a
Linux / macOS shared library (`"m"` for `libm`, `"X11"` for `libX11`, or `"libSDL2-2.0.so.0"`).
`"c"` is the system's C library. The library is loaded, and the function looked up by its name,
the first time the program calls it; if either is missing, that call is an error the program can
catch. Nothing is linked when the program is built, so it builds without the library's
development files. Needs manual memory and the native target, or the x86 target for Windows
(see "Where it works" below).

```text
"use manual memory"
import * as mem from internal.mem

raw class Counter { value: integer }

extern "kernel32" function GetTickCount(): u32
extern "kernel32" function QueryPerformanceFrequency(out: Counter): i32
extern "user32" function CharUpperW(text: integer): integer
extern "user32" stdcall function EnumWindows(callback: integer, data: integer): i32

print(GetTickCount())                       // milliseconds since Windows started
const f = Counter { value: 0 }
QueryPerformanceFrequency(f)                // C writes into the struct
print(f.value)

const w = mem.wideString("hello")          // UTF-16 with a 0 after it
print(mem.readWideString(CharUpperW(w)))  // HELLO
mem.free(w)

let count = 0
function eachWindow(hwnd: integer, data: integer): i32 {
    count += 1
    i32(1)                                  // go on
}
EnumWindows(mem.stdcallCallback(eachWindow), 0)
print(count, "windows")
```

On Linux:

```text
"use manual memory"
import * as mem from internal.mem

raw class TimeSpec { seconds: integer, nanos: integer }

extern "c" function strlen(text: string): integer
extern "c" function clockGettime(clock: i32, out: TimeSpec): i32
extern "c" function qsort(base: integer, count: integer, size: integer, compare: integer)
extern "m" function hypot(x: number, y: number): number

print(strlen("héllo"), hypot(3.0, 4.0))     // 6 5.0
const now = TimeSpec { seconds: 0, nanos: 0 }
clockGettime(i32(1), now)                  // CLOCK_MONOTONIC

function compare(a: integer, b: integer): i32 => i32(mem.readI32(a) - mem.readI32(b))
const xs = mem.alloc(3 * 4)
// ... write three i32 values ...
qsort(xs, 3, 4, mem.callback(compare))
mem.free(xs)
```

**Another name in Aevium.** `= "CName"` after the declaration gives the function's name in C,
when the Aevium name should be another one (native code and the x86 target). For a library function it is the name the library is asked for; for an `extern function`
that is linked in, the C symbol (letters, digits and `_`, E0977):

```text
extern "user32" function message_box(window: integer, text: integer, title: integer, kind: u32): i32 = "MessageBoxW"
extern "c" function text_length(text: string): usize = "strlen"
```

What crosses into C, and how:

| Aevium | C |
| --- | --- |
| `integer`, `u64` | `int64_t`, `uint64_t`, `size_t`, and every pointer on a 64-bit system |
| `usize` | `uintptr_t`, `size_t`, `SIZE_T`, `ULONG_PTR`: the size of a pointer, 64 bits on 64-bit systems and 32 on 32-bit ones |
| `i32`, `u32`, `i16`, `u16`, `i8`, `u8` | `int` / `BOOL`, `unsigned` / `DWORD`, `short`, `char`, ... |
| `number`, `f32` | `double`, `float` |
| `boolean` | `bool` (one byte; Windows' `BOOL` is an `i32`) |
| `string` (parameter only) | `const char*`: a UTF-8 copy with a 0 byte after it, valid during the call |
| a `raw` / `packed` / `union` type (parameter only) | a pointer to the struct: C reads and writes the object itself |
| an address (`integer`) | any pointer: `mem.alloc`, `mem.data(array)`, `mem.cString`, `mem.wideString`, `object.address()` |
| `ptr<T>` | a pointer (`T*`), at the machine's size like `usize` |
| `mem.callback(f)` / `mem.stdcallCallback(f)` | a function pointer to the top-level function `f` |

- **Pointer-sized values: `usize`.** For a C `size_t` or a pointer that must be right on 32-bit
  systems too, declare `usize` (a parameter, a result, a `raw` field, a callback's parameter or
  result): `extern "c" function strlen(text: string): usize`. It converts explicitly like the
  other sized types (`usize(address)`, `integer(n)`), and `mem.readUsize` / `mem.writeUsize`
  read and write one. In the generated C it is `uintptr_t`, so it has the machine's size; on the
  interpreter, JS and wasm (which call no C) it is held like a `u64`. On the 32-bit x86 target it is 32
  bits (held and computed like a `u32`; a `usize` field of a `raw` type takes 4 bytes); with `--arch x86_64`, 64.
- **Declare C's sizes.** A C function that gives back `int`, `BOOL` or `DWORD` gives 32 bits:
  declare `i32` or `u32`, not `integer`, or the upper half of the result is garbage. The same for
  callbacks: `qsort`'s comparison and `EnumWindows`' function give back an `int`, so they are
  written `: i32`.
- **Text.** A `string` parameter is copied for the call. For text that C keeps, or for UTF-16
  (Windows' `...W` functions), make a copy with `mem.cString(s)` / `mem.wideString(s)` and
  free it when C is done. Text from C is read with `mem.readCString(address)` /
  `mem.readWideString(address)`. A C function cannot be declared to give back a `string`
  (E0940): give back an `integer` and read it.
- **Structs** go by address: declare the parameter with the `raw` (or `packed`) type, which has
  C's layout. A struct passed or given back *by value* is not supported yet; such functions
  need a small C wrapper.
- **Callbacks.** `mem.callback(f)` makes a C function pointer for a top-level function whose
  parameters and result are numbers, booleans or `raw` types (E0941 otherwise: lambdas, methods,
  generic functions). An error thrown inside it travels back through the C code to the nearest
  `catch`, and C gets no chance to clean up, so catch errors inside a callback. C must call it on
  the thread that runs the Aevium code, except on the own x86 target and arm64 Linux, where a
  library may also call back from a thread of its own (some audio libraries): see
  `internal.mem` `callback`.
- **Any number of arguments.** A C function declared with `...` (`printf`, `XCreateIC`) takes a
  rest parameter `...args: any[]` last: `extern "c" function snprintf(buffer: usize, size: usize,
  format: string, ...args: any[]): i32`. Each extra argument goes to C with its own type, as C
  promotes it: whole numbers smaller than 32 bits and booleans as `int`, `u32` as `unsigned`,
  `f32` and `number` as `double`, `integer`, `u64`, `usize` and `fnptr` at their size, a
  `string` as a copy with a 0 byte after it, a `raw` object as its address, `null` as a null
  pointer (another type, or `...array`, is error E0940: C needs each type where it is called).
  Native code and the own backends (x86, arm64, thumb, riscv). On Windows the `printf` family is in `"msvcrt"`
  (the newer `"c"`, ucrtbase, has it only inside its headers).
- **Calling convention.** On 64-bit systems there is one. On 32-bit Windows the Windows API uses
  `stdcall`: write `extern "user32" stdcall function ...` and `mem.stdcallCallback(f)`
  (elsewhere `stdcall` changes nothing). On a 32-bit system a pointer is 32 bits: declare pointer
  parameters as `u32` there.
- **Where it works:** native programs for Windows, Linux and macOS built for the computer they
  run on. A `--freestanding` program, or one built with `-t native --os linux` (linked
  statically), cannot load libraries (E0942). The interpreter, JS and wasm cannot call C (E0913). The direct x86
  target (`-t x86`, 32-bit, no C compiler) calls C libraries in Windows programs: the function is
  found with `LoadLibraryA` / `GetProcAddress` at its first call (the same errors as native), a
  `string` argument is a temporary copy with a 0 byte after it, a `raw` object goes by address,
  and the stack is put back after each call, so a `stdcall` function is called right even
  without `stdcall` in its declaration (`stdcall` matters for `mem.stdcallCallback`). There
  `integer` is still C's `int64_t`: declare pointers and `size_t` as `usize`. A callback must be
  called on the thread that called out to C. A Linux program that calls C libraries is a dynamic one
  (`av link --needed`; libraries by `extern "c"` = libc.so.6, `"m"` = libm.so.6, a short name = the
  newest `lib<name>.so.N` of the build machine, or a file name with `.so`); a missing library stops it
  at its start, a missing function is the usual catchable error. Not with tasks in 32-bit code (both use
  `%gs`; E0914), and `fflush` before the end of a program with tasks. Freestanding programs refuse them (E0914);
  `internal.sqlite`, `internal.certstore` and the Windows window of an app run on x86 too (their pointers are `usize`).
- A C function that blocks (waits for input, a socket, ...) blocks only the task that called it.

## Function pointers: `fnptr`

`fnptr<(u32, usize) => i32>` is the type of the address of a top-level function with that
signature, called as C calls it: it fits in a `raw` / `packed` field (one pointer: 8 bytes, 4 on
32-bit systems), a fixed-size array (a table of handlers), a parameter, a variable or an array,
and it is called like a function (`entry.run(x)`, `table.handlers[i](v)`). A function's name
where the type is expected becomes its address; `fnptr(f)` gives it where nothing says the type
(`const p = fnptr(square)`), and only there (E0131 where the type is known).
Its parameters can be numbers, booleans, `raw` types (by address) and other `fnptr`s, its
result a number, a boolean or `void` (E0941 otherwise, also for a lambda or a variable).

```aevium
function double(x: u32): u32 => x * 2
function square(x: u32): u32 => x * x

raw class Entry {
    declare {
        vector: u32
        run: fnptr<(u32) => u32>
    }
}

const e = Entry { vector: 32, run: double }
const all: fnptr<(u32) => u32>[] = [double, square]
const p = fnptr(square)
print(e.run(21), all[1](7), p(3))
```

```text
42 49 9
```

- In native code and on the x86 target the value is a C function pointer, the same one
  `mem.callback(f)` gives: C functions take and give it (`extern "c" function qsort(base: usize,
  count: usize, size: usize, compare: fnptr<(usize, usize) => i32>)`), and a pointer C put in a
  struct is called the same way. Calling a pointer that is 0 stops the program with an error.
- `fnptr<(A) => R>(address)` makes one from an address (a `usize` or `integer`): a function C
  handed over, or one found while the program runs (`GetProcAddress`, `dlsym`, a GL loader).
  Native code and the x86 target only (E0913 elsewhere).
- A parameter of a `fnptr` type may be a `string`, passed as a NUL-terminated copy as to an
  `extern` function (`fnptr<(string) => i32>(GetProcAddress(kernel, "lstrlenA"))`), in native
  code and on the x86 target (where the stack is put back after the call, so a `stdcall` function
  of the Windows API is called right too). `fnptr(f)` still refuses a function of the program that takes a
  `string`.
- The interpreter, JavaScript and WebAssembly hold the function itself, so a program that uses
  `fnptr` only for its own functions runs the same everywhere.
- Two `fnptr`s of the same type can be compared with `==`. It cannot be turned into a number
  yet. Printed it shows as `<fn>` (JavaScript names the function; the x86 target cannot print a
  `fnptr` on its own yet, only an object that holds one, E0914).

## Inline assembly: `asm`

`asm("instructions", a: x, d: y)` runs x86 instructions (AT&T syntax, as GNU `as` writes them)
in the middle of Aevium code. The named values go into registers first (`a`, `b`, `c`, `d`, `si`,
`di`: the accumulator, base, count, data, source and destination registers at the machine's word
size), and the result is what register `a` holds afterwards. The compiler assumes the
instructions may read and write any memory. Needs manual memory.

```text
"use manual memory"
function outb(port: u16, value: u8) {
    asm("outb %al, %dx", a: value, d: port)
}
function swapBytes(x: u32): integer => asm("bswap %eax", a: x)
asm("cli")                          // no result needed
```

On 32-bit ARM (firmware, `--arch arm`) the instructions are ARM's and `a` `b` `c` `d` stand for
r0 to r3: see [firmware](firmware.md#inline-assembly-on-arm).

Registers have different names at each word size (`%eax` is the 32-bit accumulator, `%rax` the
64-bit one), so write the names of the processor you build for (or both, chosen with
[`if (comptime target.pointerBits == 32)`](compile-time.md#what-the-program-is-compiled-for-target)).

Two more named arguments:

- **`changes: "b, c, d"`**: the registers the instructions change besides `a` (the names of the
  values: `b` `c` `d` `si` `di` `bp`, and `r8` ... `r15`, `xmm0` ... `xmm15` in 64-bit code).
  The compiler keeps its own values out of them (the x86 target saves and restores the ones it
  uses), so the code need not save them by hand. A register that gets a value may already change.
- **`result: "d:a"`**: the result is 64 bits, the high half from `d` and the low half from `a`
  (what `rdtsc`, `rdmsr` and `cpuid`-style instructions leave in `%edx:%eax`).

```text
function ticks(): integer => asm("rdtsc", result: "d:a")
function cpuidB(leaf: integer): integer => asm("cpuid; mov %ebx, %eax", a: leaf, c: 0, changes: "b, d")
```

- On the **native** target, inline assembly needs clang or gcc as the C compiler (set
  `AEVIUM_CC`, or build with `--freestanding`); with Microsoft's compiler it is error E0910
  ("inline assembly with the Microsoft C compiler").
- On the **x86** target it always works, in 32-bit and 64-bit code.
- On the **arm64** target the instructions are A64 ones: `a` `b` `c` `d` `si` `di` are x0 to x5, and the result is
  x0. The instructions may change x0 to x18 and the flags without saying so; x19 to x28 and x30 are kept when they
  name them. `changes:` and `result:` belong to x86 code.
- The interpreter, JS and wasm cannot run it (E0913).

## Programs without an operating system: `--freestanding`

`av build app.av -t native --freestanding` builds an object file that needs no C library and no
operating system: a kernel, firmware or a boot program.

```text
av build kernel.av -t native --freestanding --arch x86 --boot boot.S -o build
av build kernel.av -t native --freestanding --arch arm64 --boot boot.S -o build
av build kernel.av -t x86 --freestanding --boot boot.S        (no outside tools at all)
```

- `--arch` picks the processor: `x86`, `x86_64`, `arm64` (64-bit ARM), `arm` (32-bit ARM), or
  a Cortex-M microcontroller (`cortex-m3`, ...), which makes [firmware](firmware.md) with its
  own vector table and start-up code.
- `--boot boot.S` assembles your boot code and links everything into `app.elf`. For `x86` and
  `x86_64`, Aevium's own `av asm` and `av link` do it; for ARM, the C compiler does (it reads where
  the parts go from `linker.ld` next to the boot file). `--layout link.avc` hands `av link` a
  layout (sections, addresses, symbols: see [tools](tools.md#av-link)), with `-t native` and
  `-t x86` alike.
- `av debug --qemu 127.0.0.1:1234 --elf app.elf` debugs the kernel running in QEMU (started with
  `-S -gdb tcp:127.0.0.1:1234`): breakpoints by name, stepping, registers, memory, the calls
  that led here; commands after `--`, from `--commands file`,
  or typed.
- Execution starts in the function `kernel_main` (`--entry name` picks another), after the
  top-level statements.
- With `-t x86 --arch x86_64` the top-level statements lie in a section of their own, `.text.start`.
  Nothing in it runs again once the entry function has been called, so a layout that gives it a part
  of its own (`take = [".text.start"]`, before the part that takes `.text.*`) lets the kernel use that
  memory for something else.
- Everything `print` writes goes, byte by byte, to `function aevium_putc(c: u8)`, which you
  write (a screen or serial-port driver). `function aevium_halt()` is called when the program ends
  or stops on an uncaught error.
- Memory comes from a fixed block inside the program, 1 MiB unless `--heap <size>` says
  otherwise (`--heap 64M`, at least 64K; native code and `-t x86`), or a first line
  `"use heap 64M"` in the program (`--heap` wins); the garbage collector works there too. Running out stops the program with a message that names `--heap`. Firmware sets
  it with `heap` under `[firmware]` instead.
- A 64-bit kernel (`-t x86 --arch x86_64` or `-t arm64`) can give the memory itself, so that its heap grows with the need:
  with `function aevium_more(end: integer, bytes: integer): integer` the fixed block is not used. It is first
  called with 0 and answers where the heap begins, later with the heap's end: it makes at least `bytes` more
  bytes usable there, filled with zeros, and answers the new end, or 0 when there is no more. It runs in the
  middle of making an object, so it makes none itself, and the program's variables may not have their values yet.
  The heap grows only when a collection has not freed enough. An odd `bytes` is only a wish, made after a
  collection that left little room so that the next one comes later: the kernel may give that much, less, or
  nothing (0), and decides so how much memory its objects take against how often it collects.
- `mem.cString`, `mem.readCString` and the wide-string forms work here too.
- The whole language works (classes, arrays, maps, closures, `try`), but no tasks (E0927). Of the library, the
  modules written in Aevium alone work (`internal.bigint`, `csv`, `hash`, `collections`, ...), and `internal.mem`,
  `bits` and `text`. `internal.json`, `regex` and `path` work with `-t x86` and in firmware of the own backends.
  A simple kernel made with `-t arm64` has fewer ([targets](targets.md#aeviums-own-arm64-backend--t-arm64)).
  Modules that need an operating system (`fs`, `net`, `process`, `time`) have nothing to call there.
- Turning the generated C into machine code needs clang or gcc (`AEVIUM_CC`, `clang` / `gcc` on
  the PATH, or a Zig toolchain under `~/.aevium/zig`); for ARM a compiler that can build for ARM
  (`zig cc` can).

### Interrupt handlers: `mem.interruptEntry`

With the x86 target, `mem.interruptEntry(handler)` gives the address of entry code to put in
the processor's interrupt table (IDT): it saves every register, calls the top-level function
`handler`, puts the registers back and returns with `iret`. A handler written
`function handler(code: u32)` is for the exceptions after which the processor pushes an error code
(8, 10 to 14, 17, 21): it gets the code, and the entry code removes it before `iret`. Anything
else (a lambda, a handler that gives back a value, other parameters) is error E0935.

```text
let ticks = 0
function timer() { ticks += 1 }
function pageFault(code: u32) { print("page fault", code) }

const timerEntry = mem.interruptEntry(timer)            // -> gate 32 of the IDT
const faultEntry = mem.interruptEntry(pageFault)       // -> gate 14
```

The handler runs on the stack of the code it interrupted. The SSE registers are not saved, so a
handler should not compute with `number` or `f32`, and it should not make strings, arrays or
objects (it may have interrupted the garbage collector). Only freestanding programs have it (Windows,
Linux and macOS programs: not supported).

In native code (`-t native --freestanding`, x86 and x86-64, built with clang or gcc) the entry
code is assembly inside the generated C. It saves the registers C may change and, with
`fxsave`, the floating-point and SSE registers, aligns the stack to 16 bytes and calls the
handler as C calls; the same two forms of handler work, and a third: give the vector,
`mem.interruptEntry(handler, 14)`, and the handler may take `(vector, code, frame)` (up to
three whole numbers). The vector then says whether the processor pushed an error code (8,
10 to 14, 17, 21, 29, 30), and `frame` is the address of the saved registers:

| Code | What is at `frame` and after it |
| --- | --- |
| 64-bit, 8 bytes each | rbp, rbx, r11, r10, r9, r8, rdi, rsi, rdx, rcx, rax (at 80), the vector (88), the error code (96), then what the processor pushed: rip (104), cs, rflags, rsp, ss |
| 32-bit, 4 bytes each | edi, esi, ebp, (unused), ebx (at 16), edx, ecx, eax (at 28), the vector (32), the error code (36), eip (40), cs, eflags |

A system call reads its arguments there and writes its answer into the saved rax.

```text
function syscall(vector: integer, code: integer, frame: integer) {
    mem.writeI64(frame + 80, handle(mem.readI64(frame + 80)))      // the saved rax
}
const entry = mem.interruptEntry(syscall, 0x80)                    // -> gate 0x80 of the IDT, which user code may call
```

## The x86 target

`-t x86` turns Aevium straight into 32-bit x86 machine code (with `--arch x86_64`, 64-bit code: [targets](targets.md#64-bit-code---arch-x86_64)) with Aevium's own tools: the compiler
writes assembly, `av asm` and `av link` (both written in Aevium) make the program. Nothing from
outside is used.

```text
av run app.av -t x86                     a Windows or Linux program, built and started
av build app.av -t x86 --os linux        built for the other system
av build kernel.av -t x86 --freestanding --boot boot.S
```

It compiles the whole language and the built-in library ([targets](targets.md#x86) lists what is refused, E0914).
In low-level code:

- `raw`, `packed` and `union` types, `asm`, `extern function` (in a freestanding program), C libraries (in Windows
  and Linux programs), `usize` (32 bits here), the atomic functions, and interrupt handlers (in a freestanding
  program).
- A `value class` value or a fixed-size array of them can be stored in place in a `raw` object: elements are
  `o.vs[i]`, the whole array is read as a copy and written back. `ref o.v.name` names a part of a value;
  `ref o.v` as an argument passes a copy that is written back after the call; a `ref` to a whole array of values
  is error E0431.
- A panic prints its message and the place and ends with code 101. Strings, arrays and objects are given back by a
  garbage collector; memory from `mem.alloc` stays until `mem.free`.
- A freestanding program that uses `number` or `f32` must turn SSE on in its boot code (the instructions that
  work on them are SSE2).

## The thumb target: firmware without a C compiler

`-t thumb` turns Aevium straight into ARM Thumb code for Cortex-M microcontrollers, with
Aevium's own assembler and linker. It takes the firmware options of the C route (`--board`,
`--arch cortex-m3`, `[firmware]` in control/config.avc: see [firmware](firmware.md)) and makes
the same files: `name.elf`, `name.bin` and `name.hex` (`examples/thumb/hello.av`).

```text
av build hello.av -t thumb --board lm3s6965evb
av build app.av -t thumb --board lm3s6965evb --boot routines.S    (assembly linked in)
qemu-system-arm -M lm3s6965evb -nographic -no-reboot -kernel dist/hello.elf
```

It compiles the whole language. In firmware:

- Numbers with a fraction are worked out in software, or by the FPU for `f32` where there is one. Reading a number
  from text is exact.
- `raw` types and `Type.at(address)`: every field read and write is a real memory access, as device registers need.
- `asm`: the values `a:` to `d:` go into r0 to r3, `si:` and `di:` into r4 and r5; the result is r0.
- `extern function` (AAPCS), `fnptr`, and interrupt handlers by name, as on the C route
  (`function systick_handler() { ... }`).
- C libraries are linked in (`--link lib.a`, `extern "lib" function`, `mem.callback`:
  [firmware](firmware.md#c-libraries-on-the-own-backends)), functions with any number of arguments too.
- The heap (`heap` under `[firmware]`) has a garbage collector; a program that never allocates has none.
- On a Cortex-M0 (`--board microbit`) the code is made of 16-bit Thumb instructions only (larger and slower than on
  a Cortex-M3).
- Tasks are refused as on the C route (E0927).

Everything `print` writes goes to `function aevium_putc(c: u8)`; after the top-level
statements and `main()`, `aevium_halt()` is called. A panic prints `panic: message` and the
place, then halts.

## The Aevium assembler and linker: `av asm`, `av link`

Two tools written in Aevium are part of `av` ([tools](tools.md#av-asm)):

- `av asm boot.S -o boot.o` assembles x86 assembly in AT&T syntax into an ELF object file (`--thumb`, `--arm64`,
  `--riscv` and `--rv64`: the other processors, [tools](tools.md#av-asm)). The
  source chooses the kind of code with `.code16` (real mode, as in a boot sector), `.code32`
  (protected mode, the default) or `.code64` (long mode), and may switch between them. A file with
  `.code64`, or assembled with `--64`, becomes a 64-bit object file. `--listing` prints the bytes
  each line became.
  `.rept 256` ... `.endr`, each on a line of its own, stand for the lines between them written that many
  times (an interrupt table's entries); one may hold another.
- `av link -o image.elf a.o b.o` joins x86 object files into an image at a fixed address
  (`--base`, default 1 MiB), with the entry point `--entry` (default `_start`) and the sections
  named by `--first` (default `.multiboot`) at the start. `--format` picks the output: `elf`
  (default), `elf32`, `elf64`, `binary` (only the bytes: a boot sector or ROM image), `efi` (a
  64-bit UEFI program), or `pe` (a Windows program; Windows functions are called as
  `call *__imp_Name`, from kernel32.dll unless `--import user32.dll:MessageBoxA,...` names
  another).

Before a release, their output is compared with clang's and lld's, byte for byte.

## What is missing

Aevium has no ... yet: bitfields that follow a gap (C compilers disagree there); fixed-size arrays of
big-endian numbers; a check of the index of an `inline` row; native interrupt entry code for ARM;
AVX instructions and Intel syntax in `av asm`; structs passed to C by value; freestanding
RISC-V programs.

See also: [internal.mem](internal-mem.md), [numbers](numbers.md#sized-number-types),
[targets](targets.md), [tools](tools.md), [projects and settings](projects-and-settings.md).
