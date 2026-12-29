# internal.mem

> **In short.** Raw memory, for native programs that talk to hardware, C code or binary data:
> addresses are plain `integer`s; `alloc` / `free` manage blocks outside the garbage collector;
> `readU8` ... `readF64` and `writeU8` ... `writeF64` read and store values at an address;
> `copy`, `fill`, `data`, `textData`, `bytesAt` and `stringAt` move bytes. Only on the native and x86
> targets, and only in files with manual memory (`"use manual memory"`).

**On this page**

- [Before you start](#before-you-start)
- [Blocks: `alloc`, `free`](#memallocsize-and-memfreeaddress)
- [Reading and writing values](#reading-and-writing-values): `readU8` `readU16` `readU32` `readU64` `readI8` `readI16` `readI32` `readI64` `readF32` `readF64` `readUsize`, and the `write_` forms
- [Bytes: `copy`, `fill`, `bytesAt`, `stringAt`, `data`, `textData`, `textSize`](#bytes-copy-fill-bytesat-stringat-data-textdata-textsize)
- [Atomic operations](#atomic-operations): `atomic_load` `atomic_store` `atomic_add` `atomic_exchange` `atomic_compare_exchange` (each `_u32`, `_u64`, `_usize`), `atomicFence`
- [Mistakes and their cost](#mistakes-and-their-cost)

## Before you start

Everything else in Aevium checks that a program only touches memory it owns. These functions do
not: they read and write wherever an address points. A wrong address can crash the program, or
worse, quietly damage other data. That is why:

- a file must ask for them with the first line `"use manual memory"` (or the project setting
  `memory = "manual"`; see [projects and settings](projects-and-settings.md)); otherwise
  importing `internal.mem` is error E0393;
- they work only in native code (`-t native`, `-t x86`); the interpreter, JS and wasm refuse
  them with error E0913, while `av check` and editors accept the file.

```aevium fails
import * as mem from internal.mem
```

```text
error[E0393]: `internal.mem` (raw memory) needs manual memory
  --> main.av:1:1
   |
 1 | import * as mem from internal.mem
   | ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ not allowed with safe memory
   |
   = note: with safe memory (the default) a program cannot damage memory by mistake; raw memory, placed objects, assembly and outside code are the features that can
   = help: put the line `"use manual memory"` at the top of this file, or set `memory = "manual"` under `[language]` in control/config.avc
```

Numbers are stored with the lowest byte first ("little-endian"), as on x86 and ARM processors
(for the other order, see [big-endian fields](low-level.md#big-endian-fields)). An address that
should carry the type of what is stored there is a [`ptr<T>`](low-level.md#typed-pointers-ptrt):
`ptr<u32>(address)[i]` reads the same memory as `mem.readU32(address + 4 * i)`.

### `mem.alloc(size)` and `mem.free(address)`

`alloc(size: integer): integer`: reserves a block of `size` bytes outside the garbage collector and
gives back its address. The block's contents are not cleared. It stays until `free(address)` gives
it back; freeing twice, or using it after freeing, is a serious mistake that nothing catches.

## Reading and writing values

| Read | Write | Size | Value type |
|---|---|---|---|
| `readU8(address)` | `writeU8(address, value)` | 1 byte | `u8` |
| `readI8(address)` | `writeI8(address, value)` | 1 byte | `i8` |
| `readU16(address)` | `writeU16(address, value)` | 2 bytes | `u16` |
| `readI16(address)` | `writeI16(address, value)` | 2 bytes | `i16` |
| `readU32(address)` | `writeU32(address, value)` | 4 bytes | `u32` |
| `readI32(address)` | `writeI32(address, value)` | 4 bytes | `i32` |
| `readU64(address)` | `writeU64(address, value)` | 8 bytes | `u64` |
| `readUsize(address)` | `writeUsize(address, value)` | a pointer's size (8 or 4 bytes) | `usize` |
| `readI64(address)` | `writeI64(address, value)` | 8 bytes | `integer` |
| `readF32(address)` | `writeF32(address, value)` | 4 bytes | `f32` |
| `readF64(address)` | `writeF64(address, value)` | 8 bytes | `number` |

### `mem.readU8(address)`, `mem.readU16(address)`, `mem.readU32(address)`, `mem.readU64(address)`

The unsigned value stored at the address.

### `mem.readI8(address)`, `mem.readI16(address)`, `mem.readI32(address)`, `mem.readI64(address)`

The signed value stored at the address.

### `mem.readF32(address)` and `mem.readF64(address)`

The floating-point number stored at the address.

### `mem.writeU8(address, value)`, `mem.writeU16(address, value)`, `mem.writeU32(address, value)`, `mem.writeU64(address, value)`

Store an unsigned value. A number written in the program adapts to the type.

### `mem.writeI8(address, value)`, `mem.writeI16(address, value)`, `mem.writeI32(address, value)`, `mem.writeI64(address, value)`

Store a signed value.

### `mem.writeF32(address, value)` and `mem.writeF64(address, value)`

Store a floating-point number.

### `mem.readUsize(address)` and `mem.writeUsize(address, value)`

Read and store a pointer-sized value (`usize`, C's `uintptr_t`): 8 bytes on 64-bit systems, 4
on 32-bit ones. For pointers and `size_t` values that C keeps in memory
([low-level](low-level.md)).

Reads and writes through these functions happen exactly as written, in order (the compiler does
not remove or combine them), so they are right for device registers.

```aevium target=native
"use manual memory"
import * as mem from internal.mem

const p = mem.alloc(16)
mem.writeU32(p, 0xDEADBEEF)
print(mem.readU8(p), mem.readU16(p), mem.readU32(p))
mem.writeI8(p + 4, -2)
mem.writeI16(p + 6, -300)
print(mem.readI8(p + 4), mem.readU8(p + 4), mem.readI16(p + 6))
mem.writeF64(p + 8, 2.5)
print(mem.readF64(p + 8))
mem.writeI64(p + 8, -1)
print(mem.readI64(p + 8), mem.readU64(p + 8))
mem.free(p)
```

```text
239 48879 3735928559
-2 254 -300
2.5
-1 18446744073709551615
```

<a id="bytes"></a>

## Bytes: `copy`, `fill`, `bytesAt`, `stringAt`, `data`, `textData`, `textSize`

### `mem.copy(to, from, count)`

`copy(to: integer, from: integer, count: integer)`: copies `count` bytes from one address to
another. The two ranges may overlap. Note the order: destination first.

### `mem.fill(address, value, count)`

`fill(address: integer, value: u8, count: integer)`: sets `count` bytes to `value`.

### `mem.bytesAt(address, count)`

`bytesAt(address: integer, count: integer): u8[]`: a new array with a copy of `count` bytes.

### `mem.stringAt(address, length)`

`stringAt(address: integer, length: integer): string`: a copy of `length` bytes as text (UTF-8).

### `mem.data(items)`

`data<T>(items: T[]): integer`: the address of an array's first element. Elements follow each
other at their size (`u8[]`: 1 byte each). The address stays valid until the array grows or
shrinks (which may move its elements) and while the array is still used by the program. This
holds for native code and for the x86 target (`-t x86`) alike. An address written only into
memory from `alloc`, or into the elements of an array of bytes or other numbers smaller than a
pointer (`u8[]`, `i32[]`, ...), does not keep the array alive: native code never looks inside
those for pointers. The same goes for an address kept only as an `integer` in a field or an
element of another object: keep the array itself (a real reference) for as long as its address
is in use.

### `mem.textData(text)` and `mem.textSize(text)`

`textData(text: string): integer`: the address of the first byte of a text (UTF-8).
`textSize(text: string): integer`: how many bytes the text has, which is more than `text.length`
when it has characters beyond ASCII. Together they let a program copy or send a text without
making anything new, for example in an interrupt handler. Only read there: texts are shared and
never change. The address is valid while the text itself is still in use.

```aevium target=native
"use manual memory"
import * as mem from internal.mem

const p = mem.alloc(16)
mem.writeU64(p, 0x0102030405060708)
mem.fill(p + 8, 65, 3)
print(mem.stringAt(p + 8, 3), mem.bytesAt(p, 8))
mem.copy(p + 1, p, 4)
print(mem.bytesAt(p, 8))
mem.free(p)

const xs: u8[] = [72, 105]
const d = mem.data(xs)
print(mem.stringAt(d, 2), mem.readU8(d + 1))
mem.writeU8(d, 74)
print(xs)
```

```text
AAA [8, 7, 6, 5, 4, 3, 2, 1]
[8, 8, 7, 6, 5, 3, 2, 1]
Hi 105
[74, 105]
```

## Text and functions for C: `cString`, `wideString`, `callback`

These go with [`extern "library" function`](low-level.md#c-libraries-extern-library-function).

### `mem.cString(s)`

`cString(s: string): integer`: a copy of the string as UTF-8 with a 0 byte after it (C's
`char*`), in a block outside the garbage collector. Give it back with `mem.free`. (A `string`
passed straight to a C function is copied like this for the call, and freed for you.)

### `mem.wideString(s)`

`wideString(s: string): integer`: a copy of the string as UTF-16 with a 0 after it (the
`wchar_t*` of Windows' `...W` functions), outside the garbage collector. Give it back with
`mem.free`.

### `mem.readCString(address)`

`readCString(address: integer): string`: the UTF-8 text at `address` up to its first 0 byte.
Error if the address is 0.

### `mem.readWideString(address)`

`readWideString(address: integer): string`: the UTF-16 text at `address` up to its first 0.
Error if the address is 0.

### `mem.callback(function)`

`callback(function): integer`: the address of a C function that calls the top-level Aevium
`function`, for C code that takes a function pointer (`qsort`, `EnumWindows`, a window
procedure). The function's parameters and result must be numbers or booleans (C's `int` is
`i32`; a pointer is an `integer`, or a `usize` to be right on 32-bit systems and the x86
target too) or a `raw` / `packed` type (C passes its address). A lambda, a
variable, a method or a generic function is error E0941. C may call it on the thread that is
running the Aevium code that called C, and, in native code (`-t native`, Linux, Windows and macOS),
on the own x86 target (Linux, Windows and macOS) and on arm64 (Linux, macOS and Windows), also on a thread
the C library made (as some audio libraries do; the program then runs with the runtime that tasks
use). The rules for such a thread:

- The call gets a heap of its own that ends with it. It may use tasks: `spawn`, `wait`,
  channels (a top-level `const` channel too, to hand results to the main task) and
  `parallel`; the thread is a task of its own for the call. In such a program, waiting is
  never reported as "all tasks are waiting", since a thread of C may still send.
- A callback that uses a top-level variable (however far down its calls reach: the rule of
  E0483 for tasks) belongs to the main task. On Linux and Windows (32- and 64-bit x86 code),
  on arm64 Linux and on macOS (x86-64 and arm64) it runs as the main task: it waits until the main task is inside a C function (as in `pthread_join`,
  `WaitForSingleObject` or a library's event loop), then runs with the main task's heap, so
  what it stores in top-level variables stays after its thread ended; the main task goes on
  after its C call only when the callback is done. It waits while the main task runs Aevium
  code or waits for a task or a channel: a main task that waits in `receive()` for a callback
  that uses top-level variables never gets it. While it runs it stays the main task through
  its own C calls, so it must not wait in C for such a callback on another thread; one that
  C calls on its own thread meanwhile (through a shared library, say) runs inside it, still
  as the main task. An error in it is not
  caught by a `try` of the main task: it ends the program, as on any thread C made. Native code
  does the same on every system it builds for. On arm64 Windows and in a shared library such a
  callback is stopped with a panic that says so: give it its values as parameters, or send what it
  makes through a top-level `const` channel.
- In native code, a program without tasks runs every callback that C calls on a thread of its
  own as the main task, as above (also one that uses no top-level variable).
- On the program's own threads every callback works as always.

What this costs in native code, only in a program that passes a function to C: every call of an
`extern` function by the main thread lets go of the main task and takes it back (a few stores
and reads, about 5 nanoseconds a call on Linux and Windows; on macOS two atomic operations more),
and a callback that C calls on the main thread takes it and lets go again (5 to 10 nanoseconds). A C function with `...` keeps the main task during its call.

A task thread of a shared library (DLL or `.so` written in Aevium) that calls the host, which
calls the library again, is recognised as the library's own thread; the host's callback runs
with a block of the host (the library's is put back while it calls C and at its end).

### `mem.stdcallCallback(function)`

`stdcallCallback(function): integer`: like `callback`, with the calling convention of Windows
(`CALLBACK`, `WINAPI`). On 32-bit Windows a window procedure and most other callbacks of the
Windows API need it; everywhere else it is the same as `callback`.

```text
"use manual memory"
import * as mem from internal.mem

extern "user32" function CharUpperW(text: integer): integer

const w = mem.wideString("grüße")
print(mem.readWideString(CharUpperW(w)))      // GRÜßE (changed in place by Windows)
mem.free(w)
```

### `mem.interruptEntry(handler)`

`interruptEntry(handler): integer` (the x86 target, `--freestanding` programs): the address of
entry code for the processor's interrupt table: it saves every register, calls the top-level
function `handler` (no parameters, or `code: u32` for an exception that pushes an error code) and
returns with `iret`. E0935 for anything else. See
[interrupt handlers](low-level.md#interrupt-handlers-meminterruptentry).

## Threads of your own: `stackSwitch`, `stackForget`

A scheduler that runs its own threads on stacks it gives them switches
stacks with inline assembly. Native code needs to know: the collector looks for objects on every
stack, and each stack has its own `try` blocks, stack trace and recursion count. With these two
calls such threads may make strings, arrays and objects, collect and throw like any code.

### `mem.stackSwitch(base, limit)`

`stackSwitch(base: integer, limit: integer)` (native code and the x86 target): call it right before the switch to
the stack whose highest address is `base` and lowest `limit` (the first time: a new stack, which
starts with no `try` blocks and no calls). `mem.stackSwitch(0, 0)` goes back to the program's own
stack, where `main` started. Between this call and the switch nothing may allocate or throw; the
switch may save up to 2 KiB of registers below where it is called (they are scanned there).

### `mem.stackForget(base)`

`stackForget(base: integer)`: the thread on the stack at `base` has ended (or the stack is given
to a new one): the collector no longer looks at it, and its counts go with it. `0` means the
running stack, which goes when it is left. A scheduler calls it once a thread is done, so any
number of threads can come and go.

```text
"use manual memory"
// in the scheduler, before its assembly switch:
mem.stackSwitch(nextStack + SIZE, nextStack)
switchStacks(saveAt, nextSp)
// once a thread has ended (on another stack):
mem.stackForget(endedStack + SIZE)
```

The x86 target (`-t x86`, 32- and 64-bit) has both too: its collector scans every stack it was
told about, and each stack keeps its own `try` blocks and its own stack limit (a new stack's
check stops at a quarter of its size from the bottom, in programs for Windows and Linux). At
most 64 stacks at once there (a panic beyond that). A program with tasks cannot use them (E0914).
There the stack limit changes at `stackSwitch`, so between it and the switch call only
functions that call nothing (as the assembly switch). Its allocator has no lock: with
preemption only one thread may allocate, or code that allocates turns interrupts off.

## Atomic operations

For memory that several threads use at once (tasks in native code, interrupt handlers, other
processors in a kernel). Each operation is one indivisible step on a `u32`, `u64` or `usize` at
an address (aligned to its size), and all of them happen in one order that every thread sees
(C's "sequentially consistent"). In native code they are the C compiler's atomic builtins, also
in freestanding programs. The interpreter, JS and wasm have no `internal.mem` (E0913): they run
one thread, so they need none of this. The x86 target (`-t x86`) compiles them to `lock`-prefixed
instructions (`lock xadd`, `lock cmpxchg`, `xchg`; the `u64` ones with `lock cmpxchg8b`, a loop
for `add` and `exchange`) and `atomicFence` to `mfence`; there a `usize` is 4 bytes. arm64 uses
`ldaxr`/`stlxr` loops; wasi (one thread) plain reads and writes; the firmware targets (`-t thumb`,
`-t riscv`) do each one with interrupts masked for its few instructions, which is one step for
the interrupt handlers of their single core (Cortex-M0 too). The typed form of all of these is
[`atomic<T>`](low-level.md#atomict).

```aevium target=native
"use manual memory"
import * as mem from internal.mem

const counter = mem.alloc(8)
mem.atomicStoreU64(counter, 0)
const tasks = [1, 2, 3, 4].map(i => spawn {
    for (const k of 0..1000) {
        mem.atomicAddU64(counter, 1)
    }
})
for (const t of tasks) {
    t.wait()
}
print(mem.atomicLoadU64(counter))       // 4000: no addition is lost
mem.free(counter)
```

### `mem.atomicLoadU32(address)`, `mem.atomicLoadU64(address)`, `mem.atomicLoadUsize(address)`

The value at the address.

### `mem.atomicStoreU32(address, value)`, `mem.atomicStoreU64(address, value)`, `mem.atomicStoreUsize(address, value)`

Stores the value.

### `mem.atomicAddU32(address, value)`, `mem.atomicAddU64(address, value)`, `mem.atomicAddUsize(address, value)`

Adds `value` (wrapping around at the type's size) and gives the value from before.

### `mem.atomicExchangeU32(address, value)`, `mem.atomicExchangeU64(address, value)`, `mem.atomicExchangeUsize(address, value)`

Stores `value` and gives the value it replaced.

### `mem.atomicCompareExchangeU32(address, expected, value)`, `mem.atomicCompareExchangeU64(address, expected, value)`, `mem.atomicCompareExchangeUsize(address, expected, value)`

Stores `value` only if the value at the address is `expected`; `true` when it did, `false`
(and nothing changed) when another value was there.

### `mem.atomicFence()`

A full memory barrier: no read or write of this thread moves across it, neither by the
compiler nor by the processor.

## Mistakes and their cost

Nothing checks addresses: reading or writing past the end of a block, using a freed block, or an
address made up by mistake is not reported. In a normal program it may crash ("access violation" /
"segmentation fault") or corrupt data silently; in a kernel it can damage the whole machine's
state. Keep raw memory in small, well-tested functions, and prefer [`raw` types and
`Type.at`](low-level.md) for structured data.

See also: [low-level](low-level.md), [internal.bits](internal-bits.md), [targets](targets.md).
