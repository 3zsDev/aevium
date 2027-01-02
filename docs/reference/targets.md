# Targets

> **In short.** The same Aevium program can run in several ways. The **interpreter** (`av app.av`)
> starts at once and needs nothing. **`av build`** makes a program for this computer, or for another
> system, with Aevium's own backends: no C compiler, nothing to install. **JS** (`-t js`) and **wasm**
> (`-t wasm`) are for Node and the browser, **native** (`-t native`) goes through a C compiler and
> makes the fastest programs. All print the same output, apart from the differences listed
> [below](#known-differences-between-targets).

**On this page**

- [Choosing a target](#choosing-a-target)
- [The targets compared](#the-targets-compared)
- [Interpreter](#interpreter)
- [JS](#js)
- [Wasm](#wasm)
- [Aevium's own backends](#aeviums-own-backends)
- [Native](#native)
- [Building for another system: `--os`, `--arch`](#building-for-another-system---os---arch)
- [Stand-alone WebAssembly: `--os wasi`](#stand-alone-webassembly---os-wasi)
- [x86](#x86)
- [Shared libraries, kernel modules, UEFI applications](#shared-libraries-kernel-modules-uefi-applications---shared---module---uefi)
- [64-bit code: `--arch x86_64`](#64-bit-code---arch-x86_64)
- [Real mode and the BIOS](#16-bit-real-mode-and-the-bios---arch-x86_16)
- [Known differences between targets](#known-differences-between-targets)

## Choosing a target

```text
av app.av                      the interpreter (same as `av run app.av`)
av build app.av                a program for this computer (own backend); it goes to dist/ (or `-o folder`)
av build app.av --os linux --arch arm64      the same for another system
av run app.av -t js            compile to JavaScript and run it with Node
av run app.av -t wasm          compile to WebAssembly and run it with Node
av run app.av -t native        compile to an executable through C and run it
av run app.av -t x86           compile with the own x86 backend and run it (32-bit; `--arch x86_64` for 64-bit)
```

- `av build` without `-t` picks the own backend that fits: `-t x86 --arch x86_64` on Windows and Linux
  PCs and Intel Macs, `-t arm64` on ARM computers and Apple's processors. `--os` and `--arch` pick the
  one for another system the same way, `--os wasi` makes stand-alone WebAssembly, and `--board` makes
  [firmware](firmware.md).
- `av run` without `-t` is the interpreter. A program that imports npm, Node or Python modules runs and
  builds on the JS target.
- `-t python` and `-t circuitpython` write the program as Python: [CircuitPython](circuitpython.md).

See [tools](tools.md#av-run) for all options.

```aevium target=js
print("the same output", 1 + 2, [1.5])
```

```text
the same output 3 [1.5]
```

## The targets compared

| | Interpreter | JS | Wasm | Own backends (`av build`) | Native (through C) |
|---|---|---|---|---|---|
| Needs | nothing | Node (or a browser) | Node (or a browser) | nothing | a C compiler (MSVC, clang or gcc) |
| Speed | slowest | fast | fast | fast | fastest |
| npm / Node / Python modules | through JS | yes | yes | no | no |
| `await` | yes (no promises) | yes | yes | yes (no promises) | yes (no promises) |
| C libraries (`extern "lib" function`) | no | no | no | yes (not firmware, WASI, freestanding) | yes |
| Memory | freed automatically | freed automatically | freed automatically | garbage collector (`mem.alloc`: until `mem.free`) | garbage collector |
| `integer` exact to 64 bits | yes | up to 2^53 | up to 2^53 | yes | yes |
| `internal.mem`, `Type.at`, `asm`, `extern` | no | no | no | yes | yes |
| Sockets ([internal.net](internal-net.md)) | yes | no (E0943) | no (E0943) | yes (not WASI) | yes |
| Tasks ([concurrency](concurrency.md#targets)) | take turns | take turns | take turns | threads, on several cores (not firmware, WASI, freestanding) | threads, on several cores (not WASI, freestanding) |
| Fibers ([internal.fiber](internal-fiber.md)) | yes | no (E0945) | no (E0945) | yes (not Windows on ARM, firmware, WASI, freestanding, or together with tasks) | yes (not WASI) |
| Stack trace of an error | yes | yes | yes | no: the message and the place | yes |
| Output of `av build` | — | `app.mjs` + runtime | `app.wasm` + `app.mjs` + `app.html` | `app.exe` (or `app`) + `app.S` | `app.exe` (or `app`) + `app.c` |

## Interpreter

Runs the program directly, without building anything: the quickest way to try code, and what
`av app.av`, `av test` and the REPL (`av` alone) use. It is the slowest target (building long
strings with `+=` in a loop copies them each time). Raw memory, `Type.at`, `asm` and `extern`
are refused (E0913).

## JS

Compiles to a JavaScript module (`app.mjs`, with `aevium_rt.mjs`, the runtime) and runs it with
Node; the module can also be loaded by a web page. This is the target for npm, Node and Python
libraries ([modules](modules-and-imports.md#npm-node-and-python)). JavaScript has one kind of
number, so an `integer` is exact only up to 2^53 (9007199254740992); larger values are rounded and
do not wrap around. `u64` is kept exact (as a BigInt).

## Wasm

Writes a `.wasm` file itself (arithmetic, control flow and calls run as WebAssembly) together with
a JS module that loads it and owns strings, arrays and objects, and an `app.html` page that runs
it in a browser. Same number rules as JS. For WebAssembly that needs no JavaScript, see
[`--os wasi`](#stand-alone-webassembly---os-wasi).

## Aevium's own backends

These write machine code directly: the compiler makes assembly, and Aevium's own assembler and linker
(`av asm`, `av link`) make the program. Nothing else is needed, for any of the systems.

| Option | Makes |
|---|---|
| `-t x86` | programs for Windows, Linux and Intel Macs, apps with a window, shared libraries, kernels: [x86](#x86) |
| `-t arm64` | programs for 64-bit ARM: Linux, macOS, Windows, kernels: [ARM64](#aeviums-own-arm64-backend--t-arm64) |
| `-t thumb`, `-t riscv` | firmware for Cortex-M and RISC-V boards: [firmware](firmware.md) |
| `-t wasi` | stand-alone WebAssembly: [WASI](#stand-alone-webassembly---os-wasi) |

They compile the whole language and the built-in library. What they refuse, with an error that names
it, never left out silently (E0914, E0954, E0957, E0950, E0952):

- a generic function as a plain value (`const f = id`, E0910): write a lambda, `(x: integer) => id(x)`;
- npm, Node and Python modules;
- `extern function` without a library in a program for an operating system (there is nothing to link it
  with), and C libraries where nothing loads them (kernels, firmware, WASI);
- fibers in a program that also uses tasks.

## Native

Translates the program to C and compiles that into an executable with the computer's C compiler:
MSVC (`cl`), clang or gcc, or the one named by the environment variable `AEVIUM_CC` (a Zig
toolchain under `~/.aevium/zig` is also found). Without one, building fails with error E0920,
which explains how to get one. The program has its own garbage collector. It cannot use npm, Node or
Python libraries, a generic function cannot be a plain value (E0910), and inline assembly needs clang or
gcc (not MSVC).

`AEVIUM_CFLAGS` adds options for the C compiler. The generated `app.c` stays in `dist/`.

## Building for another system: `--os`, `--arch`

```text
av build app.av --os linux --arch arm64      a Linux program for 64-bit ARM
av build app.av --os windows --arch x86_64   a Windows program
av build app.av --os macos --arch arm64      a macOS program for Apple's processors
av build app.av --os wasi                    stand-alone WebAssembly
```

| `--os` | Own backends: `--arch` | Through C (`-t native`): `--arch` |
|---|---|---|
| `linux` | `x86_64`, `x86`, `arm64` | also `arm` (32-bit, hardware floating point), `riscv64` |
| `windows` | `x86_64`, `x86`, `arm64` | the same |
| `macos` | `x86_64`, `arm64` | the same; apps for Intel Macs need this route (those for Apple's processors can use `-t arm64`) |
| `wasi` | (none) | (none) |

- Leaving out `--arch` means this computer's kind of processor; leaving out `--os`, this
  computer's system. Other combinations are errors.
- `-t native` for another system needs a C compiler that can build for it: the Zig toolchain's `zig cc`,
  found through `AEVIUM_CC`, `~/.aevium/zig`, or `zig` on the PATH; otherwise error E0923 says how to get
  it. A failed build is error E0924. Its files are named after the system: `app-linux-arm64`,
  `app-windows-x86_64.exe`, `app-macos-arm64`, `app-wasi.wasm`.
- The build prints which file it made and what it is for. `av run` refuses to start a program
  built for another system: copy the file there, or start it with an emulator.
- Linux programs carry everything they need inside them, so they run on any Linux for that processor (a
  program that uses C libraries needs those on the computer that runs it).
- Before a release, programs are run on: Windows and Linux PCs (32- and 64-bit), macOS on an Apple
  processor (ARM programs, and Intel programs through Rosetta 2), and Linux on 64-bit ARM. Linux programs
  for 32-bit ARM and RISC-V run under an emulator. Programs for Windows on ARM are only built, not run.

### Aevium's own ARM64 backend: `-t arm64`

`av build app.av -t arm64` makes a Linux aarch64 program, `--os macos` a signed Mach-O program for Apple's
processors, `--os windows` a PE program for Windows on ARM (`app.exe`). `--freestanding` makes a kernel for
QEMU `virt`.

- Linux programs are static, except that a program using `extern "lib" function` becomes a dynamic one: it
  asks `/lib/ld-linux-aarch64.so.1` for the libraries, so they must be on the machine that runs it.
- On macOS, `"System"`, `"c"` and `"m"` are libSystem, and any other library name is
  `/usr/lib/lib<name>.dylib`; on Windows, `"c"` is `ucrtbase.dll` and any other name `<name>.dll`.
  libSystem's functions are bound when the program starts; every other library is opened at the first call,
  and a missing library or function is an error the program can catch.
- C calls pass numbers, booleans, `string` (a copy that ends in a 0 byte), `raw` objects (their address) and
  function pointers. `mem.callback(f)` and `fnptr(f)` give C a function to call, also on a thread the C
  library made. C functions with any number of arguments (`...args: any[]`) work on all three systems.
- Tasks and channels are threads, as on x86.
- A kernel has the language, `internal.mem`, `asm`, and the parts of the library written in Aevium alone; `print`
  goes to the program's `aevium_putc`. `internal.json`, `regex`, `text`, `path`, `bits` (but for `band`, `bor`,
  `bxor`, `bnot` and the shifts), `fs`, `time`, `process` and tasks are refused there (E0954).
- A kernel with `function aevium_more` ([low-level](low-level.md#programs-without-an-operating-system---freestanding))
  is one with a start file of its own: `--boot start.S` has `_start`, sets up a stack and paging, clears the memory of
  `.bss` and calls the function `--entry` names. Its heap grows, it may have many stacks and up to 256 cores
  (more once it has given memory for them, `av_smp_room(at, count)`: 320 zeroed bytes for each core from number 256 on), and
  `internal.json`, `regex`, `text`, `path`, `random`, `math` and `bits` work there. Without `--boot` the result is the object
  file, for `av link`.

## Stand-alone WebAssembly: `--os wasi`

`av build app.av --os wasi` (or `-t wasi`) makes one `.wasm` file (`app-wasi.wasm`) that needs no
JavaScript: it runs in a WASI preview 1 runtime (`wasmtime app-wasi.wasm`, or Node's `node:wasi`).
Everything lives in the module's memory: strings, arrays, objects, every variable, and a garbage
collector with a heap of 256 MiB. `try` / `catch` work without WebAssembly's exception extension.

The whole language compiles, and the library works through WASI's calls:

- `internal.fs` sees the folders the runtime gives the program (`wasmtime --dir . app-wasi.wasm`; the
  current folder is `/`). There is no `fs.realPath`.
- `internal.process` has the arguments, the environment and `exit`; `run` and `exec` stop with "cannot
  start other programs", and so does what uses them.
- `internal.time` (`sleep` too), `random`, `math`, `text`, `regex`, `path`, `json` and `test` work as elsewhere.

Refused when building: `asm` and `extern function` (E0957), sockets (E0957), fibers (E0957) and tasks (E0927).
`av run -t wasi` cannot start the module: build it, then use the WASI runtime.

`-t native --os wasi` (through C, with Zig) makes such a module too, and can link C code. It has
no `try` / `catch` (E0926; an uncaught error prints its report and exits with code 101), and never gives
memory back.

<a id="x86"></a>

## x86

`-t x86` makes 32-bit x86 machine code, `--arch x86_64` [64-bit code](#64-bit-code---arch-x86_64), and
`--arch x86_16` [real-mode code](#16-bit-real-mode-and-the-bios---arch-x86_16): a program for Windows or Linux
(`--os windows|linux`), or with `--freestanding` one with no operating system
([low-level](low-level.md#the-x86-target)).

It compiles the whole language and the built-in library. Good to know:

- **Numbers.** Arithmetic, `sqrt`, reading a number from text and printing one give the same digits as the other
  targets, and so do the functions of `Math`. A result with a fraction is worked out with SSE2 and rounded once.
- **Arrays** of `u8`, `i8` and `boolean` keep each element in 1 byte, of `u16` and `i16` in 2, so `mem.data(xs)`
  of a `u8[]` is a byte buffer. A `ref` to such an element, or to a small field of a `raw` object, reads and
  writes just those bytes.
- **`usize`** is 32 bits, 4 bytes in a `raw` type (64 bits with `--arch x86_64`).
- **`ref`** to a value in a `raw` object: `ref o.v` as an argument passes a copy that is written back after the
  call; `ref v = o.v` reads and writes the object's bytes.
- **Tasks** are threads, each with its own heap. A task's stack is 2 MiB and a 32-bit program has 2 GiB of
  addresses, so several hundred tasks can exist at the same time. `await x` is `x`: what it waits for (a
  task, `sleep`, a socket) blocks only the thread that waits.
- **C libraries** (`extern "user32" function ...`, callbacks with `mem.callback` and `mem.stdcallCallback`,
  `mem.cString`, `wideString`, `readCString`, `readWideString`) work in Windows and Linux programs of both widths; the
  library must be installed in that width ([low-level](low-level.md#c-libraries-extern-library-function)).
  C functions with any number of arguments work; one that gives a string back is E0940 (read it with
  `mem.readCString`). C functions that keep state per thread (`errno`) should be called from one task at a time.
- **Apps** (`av build --app page.avp`) open their window on Windows and Linux; drawing without a window
  (`--render out.png`, `--click`) gives the same picture as native code.
- **Library modules that call C** (`internal.sqlite`, `gpuGl`, `gpuVk`, `webgpu`, `playback`, `certstore`) work on Windows
  and Linux; `gpuD3d` (Direct3D 12) in 64-bit Windows programs.
- **Errors.** An error nobody catches prints its message and the place, and ends the program with code 101. A
  panic inside a `try` (an index out of bounds, a division by zero) is caught as an `Error`.
- **Memory.** The heap grows as needed (a freestanding program has one fixed block: `--heap`, 1 MiB by default), and
  a garbage collector gives back what the program can no longer reach.

In a freestanding program there are also interrupt handlers
([`mem.interruptEntry`](low-level.md#interrupt-handlers-meminterruptentry)) and threads of a scheduler of its own
([`mem.stackSwitch`](internal-mem.md#threads-of-your-own-stackswitch-stackforget)); not there: tasks, C libraries,
npm and Python modules. A freestanding program that uses `number` must turn SSE on in its boot code first (clear
`CR0.EM`, set `CR0.MP` and `CR4.OSFXSR`), as for any SSE code.

What the target refuses is error E0914, which names it and says how to build the program instead.

<a id="x86-shared"></a>

### Shared libraries, kernel modules, UEFI applications: `--shared`, `--module`, `--uefi`

`av build lib.av -t x86 [--arch x86_64] --shared` makes a Windows DLL (`--os windows`, `lib.dll`) or a
Linux shared object (`--os linux`, `liblib.so`) of the file's `export function`s.

- Each exported function has a C entry point of its plain name (32-bit: cdecl; 64-bit: System V on Linux,
  Microsoft x64 on Windows). Parameters and results are numbers, `boolean` and `raw` pointers; a `string`, class, generic
  function, `ref` parameter, an `export` that is not a function, or no export at all is E0944.
- Another program loads it like any C library: `extern "path/to.dll" function name(...)` from Aevium,
  `LoadLibrary` / `dlopen` from anything else.
- The library has its own heap and collector. Its runtime and top-level variables start at the first call. It runs
  one call at a time: several threads may call it, and each waits for its turn. A function of the program that the
  library calls back must not wait for another thread that is calling the library: both would wait for ever.
- The DLL can be loaded at any address. The `.so` uses text relocations and one segment that can be read, written
  and executed, which some hardened systems refuse.

`av build mod.av -t x86 --freestanding --module` makes a kernel module: an ELF
relocatable object `mod.o` (ELF32, or ELF64 with `--arch x86_64`) with the same C entry points and no
entry function, for a running kernel of the same size to load. The module has no runtime of its own: its
strings, arrays and objects are on the loading kernel's heap, and the routines it calls (allocator, strings,
arrays, panics) are the kernel's, bound by the loader from a table the kernel carries. Errors cross the
boundary, and a panic inside it names the module's own file. The kernel may have one core or several: the module
reaches the runtime's per-core variables through the kernel's `av_tv_block()`, which gives the distance to the
running core's copy (0 in a kernel of one core).

`av build app.av -t x86 --arch x86_64 --freestanding --uefi [--heap 1M]` makes a UEFI application
`app.efi`: the file exports `efi_main(image: usize, table: usize): usize`, which the firmware calls with the
Microsoft x64 convention (the same convention `fnptr` calls use in this program, so boot services are called
through `fnptr`s). The heap is a block of the image (`--heap`). `print` calls the program's
`aevium_putc(c: u8)`, which can write through the firmware's ConOut. Copy the file to `EFI\BOOT\BOOTX64.EFI`
on a FAT disk to start it.

`av build app.av -t arm64 --freestanding --uefi [--heap 1M]` makes the same for ARM computers
(`EFI\BOOT\BOOTAA64.EFI`). A program without an `aevium_putc` of its own prints to the firmware's console there.

Windows programs, DLLs and UEFI applications can be signed with `--sign key.pem` (Authenticode;
`av cert` makes a key and a certificate to test with): [signing](tools.md#signing-windows-programs---sign-av-cert).

<a id="x86-64-bit"></a>

### 64-bit code: `--arch x86_64`

```text
av build app.av -t x86 --arch x86_64 --os linux                         a 64-bit Linux program
av build app.av -t x86 --arch x86_64 --os windows                       a 64-bit Windows program
av build app.av -t x86 --arch x86_64 --os macos                         a program for Intel Macs
av build kernel.av -t x86 --arch x86_64 --freestanding --boot boot.S    a 64-bit kernel image
```

`target.arch` is `"x86_64"` and `target.pointerBits` is 64, so library code picks its 64-bit side.

- `integer`, `u64`, `number` and every address are one 8-byte word; `usize` is 64 bits, and
  `usize` and pointer fields of a `raw` type take 8 bytes: `raw` layouts are those of C on
  64-bit systems (a `string || null` field is one word: 0, or the address of the string).
- Every address is relative to the code, so the program, its heap and its stacks can be anywhere in memory:
  `mem.*`, `Type.at(address)`, `mem.stringAt` and the atomic functions take any 64-bit address, and the heap
  grows past 4 GiB. A Windows program may be loaded anywhere (ASLR).
- `asm(...)` is 64-bit assembly: each value fills its whole register (`a:` is `%rax`), the
  result is `%rax` (or `%edx:%eax` with `result: "d:a"`). `%rbx`, `%rsi`, `%rdi` and `%rbp`
  are saved around every block.
- `extern function` calls, `mem.callback` and calls through a `fnptr` follow the System V
  convention (`%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`, `%xmm0`-`%xmm7`, then the stack);
  in a Windows program the Microsoft x64 one (`%rcx`, `%rdx`, `%r8`, `%r9` or `%xmm0`-`%xmm3`
  by position, 32 bytes of room, then the stack). `mem.stdcallCallback` is `mem.callback`. A string goes to an
  `extern function` as address and length (`AvStr`), to a `fnptr` or a C library as a copy with a 0 byte after it.
- The entry function (`kernel_main`) is called by the System V convention. Other top-level
  functions of a freestanding program have their plain name for assembly when their parameters
  and result are numbers or booleans.
- `mem.interruptEntry(handler)` takes the forms of the native target: `handler()`,
  `handler(code)`, and `handler(vector, code, frame)` with the vector given. It saves the
  registers and the floating-point state and returns with `iretq`.
- A Linux program that calls C libraries (`extern "c" function`, `"m"`) is a dynamic one, and ends through the C
  library's `exit`, so what C buffered is written out. A Windows program opens its C libraries at the first call.

`--os macos` makes a program for Intel Macs, which Apple's own processors run through Rosetta 2: a Mach-O file with an
ad-hoc code signature, whose system calls go through libSystem. `"c"`, `"m"` and `"System"` are libSystem; any other
library name is `/usr/lib/lib<name>.dylib`, opened at the first call. Files, processes, sockets, tasks and callbacks from
threads C made work. Not there: 32-bit code, `--shared`, and apps with a window (build those with `-t native`).

<a id="x86-real-mode"></a>

### 16-bit real mode and the BIOS: `--arch x86_16`

```text
av build app.av -t x86 --arch x86_16 --freestanding                  app.bin: for 0x800, its first byte the entry
av build app.av -t x86 --arch x86_16 --freestanding --boot bios      also app.img: a disk image a BIOS starts
av build loader.av ... --boot bios --kernel kernel.elf               with a kernel on the disk after the program
```

The code a PC with a BIOS runs first is in 16-bit real mode. `--arch x86_16` compiles the program
as GCC's `-m16` does: the 32-bit code of `-t x86`, assembled as 16-bit code (`.code16gcc` in `av
asm`: every 32-bit operation and address gets its 0x66 / 0x67 prefix, calls and the stack keep
32-bit sizes), so the whole language and runtime of the 32-bit freestanding target are there
(objects, strings, the collector, `try`, `number`). It needs a 386 or newer; `number` uses SSE2 (a
Pentium 4 or newer), which the start code switches on when the processor has it.

- `--boot bios` writes `<name>.img`: a 512-byte boot sector (built by `av` alone; it moves itself
  out of the way, reads the program from the boot drive with int 13h, the extensions or the old
  cylinder/head/sector calls, and jumps to it), the program from sector 1, and the `--kernel` file
  after it, each padded to whole sectors. Bytes 0x1A0.. of the boot sector say where they are
  ("AVB1", the program's sectors, the kernel's first sector and size); one partition entry
  (active, type 0xDA) covers the rest, for BIOSes that look for one. The image can be written to a
  USB stick as it is.
- Memory: the code is linked at 0x800 and must end below 64 KiB with room for the stack
  (0xE000; the build stops with E0914 otherwise: %ip is 16 bits). The constants, variables and the
  zeroed data start at 0x10000; the stack is the room between the code and 64 KiB; the heap is
  the memory below 640 KiB after the program (`--heap` is not used). The data segments have 4 GiB
  limits ("unreal mode"), so `mem.*` reaches memory above 1 MiB once A20 is on.
- `print` writes to the screen through the BIOS and to the serial port COM1 (an `aevium_putc` of
  the program's own replaces both); `aevium_halt` stops with `cli; hlt`. Interrupts stay on and
  stay the BIOS's: BIOS services are called with `int` in [`asm`](low-level.md).
- Not here: several processors, tasks, code above 64 KiB.

## Known differences between targets

Everything not listed here is the same on every target: the output, the order of a `Map`, the text of an error.

| Where | Difference |
|---|---|
| `integer` beyond 2^53 | rounded on JS and wasm ([numbers](numbers.md#differences-between-targets)) |
| an `f32` held in an `any` | prints all its digits on JS, wasm and native (`0.10000000149011612`), the short form (`0.1`) elsewhere |
| the last digit of `Math.sin`, `exp`, `log`, `asin`, `cosh`, `cbrt`, `hypot`, ..., and of `x ** y` with a fraction | Python uses its own `math`, which is the system's C library. Every other target gives the same bits ([Math](internal-math.md#how-exact-the-results-are)) |
| `==` of two enum values of different generic types (`Box<integer>`, `Box<number>`), both held in `any` | can be `true` on the interpreter, JS and wasm; `false` in compiled programs |
| `toUpperCase()` / `toLowerCase()` of letters that are new in Unicode | JS, wasm and Python use the tables of Node, the browser or Python: an older one leaves the newest letters as they are (97 of 3078 in Node 20). Elsewhere Aevium's own tables count, Unicode 18 |
| `toUpperCase()` / `toLowerCase()` on firmware (`-t thumb`, `-t riscv`) | a small built-in table (Latin, Greek, Cyrillic, Armenian, fullwidth letters, ß, İ, final sigma) to save flash; Georgian, Greek Extended, Cherokee, Deseret, Latin Extended-B and ligatures such as ﬁ stay as they are |
| messages from the operating system | worded differently per system ([internal.fs](internal-fs.md#errors)) |
| what a program prints when it stops | programs of the own backends print the message and the place, without the source line and the stack trace ([errors](errors.md#differences-between-targets)) |
| the column in an error's place | can point at another part of the same call on compiled targets |
| recursion depth | the depth at which "stack overflow" comes differs |
| `v.field = f()` or `xs[i].field += f()` where `f` puts another value of a value type into `v` or `xs[i]` | the field of the new value is written with `-t native`, that of the value from before (so the write is lost) elsewhere |
| a `sort` comparison that changes the length of the array it sorts | the array has its old length again on the interpreter and `-t x86`; elsewhere what was added or removed can stay |
| a `ref` to a whole fixed-size array field (`ref o.bytes`) | refused with `-t native` and `-t wasm` (E0910) |
| tasks | at the same time in compiled programs, in turns elsewhere; what has no fixed order is listed under [concurrency](concurrency.md#what-is-ordered-and-what-is-not) |
| a function that waits for a channel, passed as a value | refused for JS and wasm (E0928) |

See also: [tools](tools.md), [low-level](low-level.md), [known limits](known-limits.md), [error codes](error-codes.md).
