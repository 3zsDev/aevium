# Firmware for microcontrollers

> **In short.** `av build app.av --board lm3s6965evb` (or `--arch cortex-m3` with a memory
> layout) turns an Aevium program into firmware for an ARM Cortex-M microcontroller: an ELF
> image with its own vector table and start-up code, plus a raw `.bin` and an Intel `.hex` to
> write into flash. Interrupt handlers are ordinary functions named for their interrupt
> (`systick_handler`, `uart0_handler`). Four library modules drive the chip: `internal.mcu`
> (every Cortex-M), `internal.mcuUart`, `internal.mcuGpio` and `internal.mcuTimer`.
> RISC-V microcontrollers in machine mode work the same way (`--board sifive_e`, `--arch
> rv32imac`): see [RISC-V](#risc-v-microcontrollers); the same program builds for both.

**On this page**

- [Building firmware](#building-firmware)
- [Processors](#processors)
- [Boards](#boards)
- [The memory layout: `[firmware]`](#the-memory-layout-firmware)
- [How the program runs](#how-the-program-runs)
- [Interrupt handlers](#interrupt-handlers)
- [Device registers](#device-registers)
- [Inline assembly on ARM](#inline-assembly-on-arm)
- [RISC-V microcontrollers](#risc-v-microcontrollers)
- [Running it in QEMU](#running-it-in-qemu)
- [Sizes: `av size`](#sizes-av-size)
- [The libraries](#the-libraries)
- [For other backends: `compiler/firmware.av`](#for-other-backends-compilerfirmwareav)
- [What is missing](#what-is-missing)

## Building firmware

```text
av build hello.av --board lm3s6965evb
av build hello.av -t native --freestanding --arch cortex-m3     (layout from control/config.avc)
av build                                                       (a project with a [firmware] section)
```

Without `-t`, a Cortex-M board or processor is built with the own thumb backend (`-t thumb`) and a
RISC-V one (32- or 64-bit, the board's own processor: `--board virt` is `rv64gc`) with `-t riscv`:
no C compiler. Written out, `-t riscv` on `virt` builds the 32-bit `rv32imac` instead, whether
`--board virt` or `board = "virt"` under `[firmware]` names the board; `--arch` (or `cpu` under
`[firmware]`) picks another processor. `-t native` is the C route, for comparison.

The output folder (`dist/`, or `-o`) then holds:

| File | What it is |
|---|---|
| `hello.elf` | the linked image, with symbols (for QEMU, a debugger, `av size`) |
| `hello.bin` | the bytes of flash from its first address, gaps filled with `0xFF` |
| `hello.hex` | the same as Intel HEX (what most flashing tools take) |
| `hello.S`, `hello.o` | the generated assembly and its object file |
| `hello.link.avc` | the layout `av` linked it with (for reading) |

`av size dist/hello.elf` lists what takes the room.

With `-t native` the folder holds `hello.c` and the linker script `hello.ld` in place of `hello.S` and
`hello.link.avc`, and the build prints how much of flash and RAM the image takes:

```text
    Firmware for cortex-m3 (lm3s6965evb): flash 25590 bytes (9.8% of 256 KiB), RAM 18328 bytes (28.0% of 64 KiB; heap 16 KiB, plus 4 KiB kept for the stack)
```

On that route the program goes through C; the C compiler must know ARM: a Zig
toolchain under `~/.aevium/zig` (its `zig cc`), `AEVIUM_CC`, or clang on the PATH. Its helper
routines (64-bit division, and floating point on processors without an FPU) are linked in.

## Processors

`--arch` takes a Cortex-M name, written one way only (`cortex-m3`; LLVM / Rust triples such as
`thumbv7m-none-eabi`, and `m3` or `cortex_m3`, are an error that names the right word):

| `--arch` | Instructions | Floating point |
|---|---|---|
| `cortex-m0`, `cortex-m0plus` | Thumb-1 (ARMv6-M) | software |
| `cortex-m3` | Thumb-2 (ARMv7-M) | software |
| `cortex-m4`, `cortex-m7` | Thumb-2 with DSP (ARMv7E-M) | software |
| `cortex-m4f` | the same | `f32` in hardware (FPv4-SP); `number` in software |
| `cortex-m7f` | the same | `f32` and `number` in hardware (FPv5-D16) |
| `cortex-m33` | ARMv8-M Mainline | software |
| `cortex-m33f` | the same | `f32` in hardware |

An `f` at the end means the FPU is used: the start-up code switches it on. The table says what
the C route (`-t native`) does, which also passes values in the FPU's registers. The default
Thumb backend computes only `f32` in hardware (also on `cortex-m7f`), computes `number` in
software, and passes values in the ordinary registers. Without the `f`, numbers are computed in
software even on a chip that has an FPU. The processor saves the FPU's registers on an interrupt by itself (lazy stacking,
on from reset), so handlers may compute with `f32` and `number`.

In the program, `target.arch` is `"arm"`, `target.cpu` the processor (`"cortex-m3"`),
`target.board` the board (`"lm3s6965evb"`, or `""`), `target.os` `"none"` and
`target.pointerBits` 32 (a `usize` is 32 bits): see [compile time](compile-time.md#what-the-program-is-compiled-for-target).

## Boards

`--board` (or `board =` under `[firmware]`) names a board, which gives the processor, the
memory and the names of its interrupts. These are the boards the QEMU emulator has:

| `--board` | Processor | Flash | RAM | Serial port | Emulated by QEMU |
|---|---|---|---|---|---|
| `lm3s6965evb` | `cortex-m3` | 256 KiB at 0 | 64 KiB at 0x20000000 | Stellaris UART (PL011) at 0x4000C000, interrupt 5 | UARTs, GPIO (PL061), timers, SysTick |
| `lm3s811evb` | `cortex-m3` | 64 KiB | 8 KiB | the same | the same |
| `mps2-an385` | `cortex-m3` | 4 MiB at 0 | 4 MiB at 0x20000000 | CMSDK UART at 0x40004000, interrupts 0 (receive) and 1 | UARTs, timers, the FPGA's LEDs; not the GPIO ports |
| `mps2-an386` | `cortex-m4f` | the same | the same | the same | the same |
| `mps2-an500` | `cortex-m7` | the same | the same | the same | the same |
| `microbit` | `cortex-m0` | 256 KiB | 16 KiB | nRF51 UART at 0x40002000, interrupt 2 | UART, GPIO, timers |

For any other chip, give `--arch` and the memory under `[firmware]`.

## The memory layout: `[firmware]`

```text
// control/config.avc
[firmware]
board = "lm3s6965evb"
flash = "0x00000000:256K"     // where the program is stored, and its size
ram = "0x20000000:64K"
heap = "16K"
stack = "4K"
interrupts = 48
optimize = "size"
```

| Key | Meaning | Default |
|---|---|---|
| `board` | the board (see above) | none |
| `cpu` | the processor, as `--arch` takes it | the board's |
| `flash` | `"<start>:<size>"` of the memory the program is stored in | the board's |
| `ram` | `"<start>:<size>"` of RAM | the board's |
| `heap` | bytes of the garbage-collected heap (at least `3K`); `"0"`: none (the first string, array, object or function value made stops the program with a message: `print("text")` of a literal works, `print(n)`, several values, template strings and the drivers' classes, `uart.console()`, need the heap) | a quarter of RAM, at most `64K` |
| `stack` | bytes kept free for the stack at the top of RAM | an eighth of RAM, at most `4K` |
| `interrupts` | device interrupts in the vector table | the board's, else 32 |
| `optimize` | `"size"` (`-Os`), `"smallest"` (`-Oz`) or `"speed"` (`-O2`); used by `-t native` only | `"size"` |
| `early_console` | `true` or `false`: the early console (see [How the program runs](#how-the-program-runs)) | `true` |
| `link` | C libraries and object files for `-t thumb` / `-t riscv`, as a list (`"vendor/libhal.a, mylib.o"`; paths from the project's folder): see [C libraries](#c-libraries-on-the-own-backends) | none |
| `ram_functions` | top-level functions that run from RAM (`"fast_copy, systick_handler"`): kept in flash with `.data` and copied to RAM by the reset code (section `.ramfunc`) | none |

Sizes are bytes, or with `K` / `M`; numbers may be hexadecimal. `--arch` and `--board` on the
command line win over the file. A project with a `[firmware]` section that names a board or
processor builds firmware with a plain `av build` (unless `-t` asks for another target).

The image is laid out in this order:

```text
flash:  .vectors   the initial stack pointer, then one address per exception and interrupt
        .text      the code
        .rodata    constants
        (the starting values of .data, copied to RAM at reset)
RAM:    .data      variables with a starting value
        .bss       variables that start as zero, the heap among them
        ...        free
        stack      at the top of RAM, growing down (`stack` bytes are checked to be free)
```

When the program does not fit, linking fails (E0925) and says so.

## How the program runs

At reset the processor loads the stack pointer and jumps to the reset code, which copies
`.data` from flash, zeroes `.bss`, switches the FPU on (processors with `f`), and starts the
program: its top-level statements, then `main()` if it has one (`--entry name` picks another
function). Then `aevium_halt()` is called.

As in every [freestanding program](low-level.md#programs-without-an-operating-system---freestanding),
the program supplies two functions if it wants them:

- `function aevium_putc(c: u8)` gets every byte `print` writes, and the report of an error that
  nobody catches: send it to a serial port. (An error before the port is switched on, or before
  the variable that holds it has its value, is not seen: make the port first.) Without one,
  `print` is not silent: it goes to the early console, below.
- `function aevium_halt()` is called when the program ends or stops on an error. Without one,
  firmware turns interrupts off, stops at a breakpoint if a debugger is attached (without one a
  breakpoint would be a fault), and sleeps for good. `mcu.reset()` restarts the chip (and ends
  QEMU started with `-no-reboot`); `mcu.semihostExit()` ends a debugging session.

The **early console** is the board's first serial port, which the reset code switches on before
the program runs (8 bits, no parity, 115200 baud at the clock the chip has after reset; QEMU
ignores the speed) when the board is known and its port is of a kind `av` knows (the PL011,
CMSDK, nRF51, SiFive and 16550 ports of the [boards](#boards)). A program with no `aevium_putc`
prints there, and so does the report of an error that nobody catches, even when it comes before
the program has made its own port. When the program does have an `aevium_putc` and that function
fails while printing (an error report coming back into it), the report goes to the early console
too. `early_console = false` under `[firmware]` leaves it out (about 300 bytes of flash). The
own Thumb and RISC-V backends (`-t thumb`, `-t riscv`) switch it on and print there too when the
program has no `aevium_putc`; with one of its own that fails, they do not fall back to it.

A method called on an object that is still `null` (a port used by `aevium_putc` before the line
that makes it has run) is a panic with the place, "cannot call `put` on null", in firmware and
other freestanding programs too.

The whole language works: classes, arrays, maps, closures, `try`. Strings, arrays and objects
come from the heap (`heap` under `[firmware]`), which the garbage collector reclaims. Of the library, `internal.mem`,
`internal.bits`, `internal.text` and the `mcu` modules work; modules that need an operating system are compile errors. Tasks are not
available (E0927).

## Interrupt handlers

A Cortex-M saves the registers a C function may change before it calls a handler, so a handler
is a plain function. Its **name** puts it in the vector table:

| Name | Slot | Exception |
|---|---|---|
| `nmi_handler` | 2 | non-maskable interrupt |
| `hard_fault_handler` | 3 | hard fault (every fault on ARMv6-M) |
| `mem_fault_handler`, `bus_fault_handler`, `usage_fault_handler` | 4, 5, 6 | faults (ARMv7-M and later, after `mcu.enableFaults()`) |
| `secure_fault_handler` | 7 | ARMv8-M |
| `svc_handler` | 11 | the `svc` instruction |
| `debug_monitor_handler` | 12 | ARMv7-M and later |
| `pendsv_handler` | 14 | `mcu.pendsv()` |
| `systick_handler` | 15 | SysTick |
| `irq<N>_handler` | 16 + N | device interrupt N (`irq5_handler`) |
| `<name>_handler` | 16 + N | the board's name for interrupt N: `uart0_handler`, `timer0a_handler` (LM3S), `uart0_rx_handler`, `timer0_handler` (MPS2), ... |
| `console_handler`, `timer_handler` | | on every board: the receive interrupt of the first serial port, and of `mcuTimer.boardTimer(0)` |

```text
"use manual memory"
import * as mcu from internal.mcu

let ticks: u32 = 0
function systick_handler() {
    ticks += 1
}

mcu.systickStart(20000)            // every 20000 processor cycles
mcu.interruptsOff()
while (ticks < 25) {
    mcu.sleep()                     // sleep until an interrupt, and let it run
}
mcu.interruptsOn()
```

- A handler takes nothing and gives back nothing; a name that does not fit (parameters, an
  interrupt past `interrupts`, a slot the processor does not have, two handlers for one slot)
  is error E0980.
- A device interrupt also has to be let through: `mcu.irqEnable(n)`, and the device told to
  ask for it (`port.rxInterrupt(true)`).
- An exception without a handler prints `firmware: no handler for exception N` through
  `aevium_putc` and calls `aevium_halt`.
- A handler may interrupt the program anywhere, also in the middle of the garbage collector:
  it should not make strings, arrays or objects (write into a buffer made
  beforehand), and should keep shared variables small (`u32`, `boolean`: an `integer` is
  two words on a 32-bit processor).
- A loop that waits for a handler checks with interrupts off and sleeps in `mcu.sleep()`, as
  above: with a plain `mcu.wfi()` the interrupt could come between the check and the sleep, and
  the loop would wait for the next one (for ever, if there is none). Any `mcu` call also makes
  the compiler read the variable again.
- `mcu.criticalBegin()` / `mcu.criticalEnd(state)` (or `mcu.critical(f)`) keep interrupts out
  of a few statements.

## Device registers

In freestanding programs the fields of a `raw`, `packed` or `union` type are `volatile`: an
object placed at a device's address with `Type.at(address)` reads and writes its registers
each time, in the order written. `internal.mem`'s `readU32` / `writeU32` are volatile too.

```text
raw class Pl011Regs {
    data: u32               // 0x00
    receive_status: u32     // 0x04
    reserved0: u32[4]       // 0x08 to 0x17
    flags: u32              // 0x18
}
const uart = Pl011Regs.at(0x4000C000)
while ((uart.flags & 0x20) != 0) { }     // read again each time
uart.data = 65
```

`internal.mcu` has `setBits`, `clearBits` and `modifyBits` for read-change-write.

## Inline assembly on ARM

`asm("...")` takes ARM instructions (unified syntax, `\n` between them). The named values go
into registers by the same names as on x86: `a` `b` `c` `d` are r0 r1 r2 r3, and `r8` ...
`r12` are themselves; the result is r0. Every register that gets a value may be changed by the
instructions, and the compiler assumes they may read and write any memory.

```text
function primask(): integer => asm("mrs r0, primask")
asm("msr basepri, r0", a: 0x40)
asm("movs r0, #0x18\nbkpt 0xab", b: 0x20026)       // semihosting: exit
```

On a Cortex-M0, only Thumb-1 instructions assemble. Choose by processor with
`if (comptime target.cpu == "cortex-m0")`.

## RISC-V microcontrollers

```text
av build hello.av --board sifive_e
av build hello.av --board virt --arch rv32imac
av build hello.av -t native --freestanding --arch rv64imac     (layout from control/config.avc)
```

The program runs in machine mode. With `-t native` it goes through C as on Cortex-M (Zig's `zig cc -target
riscv32-freestanding-none -mcpu=generic_rv32+m+a+c+zicsr+zifencei`, code model `medany`).

| `--arch` | Floating point |
|---|---|
| `rv32i` | software (no multiply either: helper routines) |
| `rv32imac` | software |
| `rv32imafc` | `f32` in hardware (ilp32f) |
| `rv32gc` | `f32` and `number` in hardware (ilp32d) |
| `rv64imac` | software |
| `rv64gc` | `f32` and `number` in hardware (lp64d) |

`-t riscv` (no C compiler) uses the F and D instructions of the letters in `--arch`: `rv32imafc`
does `f32` + - * / < == `sqrt` and conversions in hardware (`number` stays in software), `rv32gc` and
`rv64gc` do `number` too; `rem`, `pow`, `floor` ... and the text of numbers stay in the runtime
(exact). Values are kept in integer registers; only calls into C libraries use the float registers
(ilp32f / ilp32d / lp64d, see [C libraries](#c-libraries-on-the-own-backends)),
the reset code switches the FPU on (`mstatus.FS`), the trap entry saves ft0 / ft1. Without F
(`rv32imac`, `rv64imac`, `sifive_e`) the output code is unchanged.

`-t riscv` does not build for `rv32i`, which has no multiply instructions (E0952): use
`-t native` there.

`target.arch` is `"riscv"`, `target.cpu` the processor, `target.pointerBits` 32 or 64.

| `--board` | Processor | Flash | RAM | Serial port | Timer (`mtime`) |
|---|---|---|---|---|---|
| `sifive_e` | `rv32imac` (FE310) | 12 MiB at 0x20400000 | 16 KiB at 0x80000000 | SiFive UART at 0x10013000, PLIC source 3 | 32768 Hz |
| `sifive_u` | `rv64imac` (FU540, hart 0) | 4 MiB at 0x80000000 | 4 MiB at 0x80400000 | SiFive UART at 0x10010000, source 4 | 1 MHz |
| `virt` | `rv64gc` (`rv32imac` with `-t riscv`); any other with `--arch` | 4 MiB at 0x80000000 | 4 MiB at 0x80400000 | 16550 at 0x10000000, source 10 | 10 MHz |

Every board has the CLINT at 0x2000000 and the PLIC at 0xC000000 (also the defaults without a
board). `sifive_e` also has its GPIO port (`mcuGpio.GPIO_SIFIVE`); QEMU has no other timer on
these boards.

**How it starts.** RISC-V has no table of addresses: the processor starts at the first byte of
flash, where the reset code is (section `.init`). It parks every hart but hart 0, turns
interrupts off, sets the stack pointer, points `mtvec` at the trap entry, turns the FPU on
(`mstatus.FS`, processors with `f` / `g`), copies `.data`, zeroes `.bss` (the compiler's small
sections `.sdata` / `.sbss` with them) and runs the program as on Cortex-M.

### Interrupt handlers on RISC-V

Every trap goes to one trap entry, which saves the registers a function may change (with the
FPU's) and calls a dispatcher; it calls the function named for what came:

| Name | What calls it |
|---|---|
| `systick_handler` | the core timer (`mtimecmp`); a tick started with `mcu.systickStart` is moved on to its next period first |
| `pendsv_handler` | the software interrupt (`mcu.pendsv()`), cleared first |
| `irq<N>_handler`, `<name>_handler` | the PLIC's source N (the board's names: `uart0`, `console`, ...), claimed before and completed after |
| `illegal_instruction_handler`, `breakpoint_handler`, `ecall_handler`, `load_fault_handler`, `store_fault_handler`, `load_misaligned_handler`, `store_misaligned_handler`, `instruction_fault_handler`, `instruction_misaligned_handler` | that exception (`mcause` 2, 3, 11, 5, 7, 4, 6, 1, 0) |
| `exception_handler` | every exception without a handler of its own |

After an exception's handler the program goes on after the instruction (2 or 4 bytes), unless
the handler moved `mepc` (`mcuRiscv.setMepc`). Without a handler the dispatcher says what
came, through `aevium_putc`, and calls `aevium_halt`:

```text
firmware: no handler for exception 2 (illegal instruction) at 0x800022ec, mtval 0x0
firmware: no handler for interrupt 11 (device interrupt 10)
```

The same mistakes as on Cortex-M are errors (E0980): a handler that takes or gives back
something, a PLIC source past the board's count (or 0), two names for one interrupt.

### Inline assembly on RISC-V

`a` `b` `c` `d` are the registers a0 to a3; the result is a0 (`result: "d:a"`: a3:a0). CSRs a
library function does not cover are read and written so: `asm("csrr a0, mcounteren")`,
`asm("csrw mscratch, a0", a: value)`. (The tick's period lives in `mscratch`: see
[internal.mcuRiscv](internal-mcuRiscv.md#the-timer-clint).)

### Running RISC-V firmware in QEMU

```text
qemu-system-riscv32 -M sifive_e -bios none -nographic -no-reboot -kernel dist/hello.elf
qemu-system-riscv64 -M sifive_u -bios none -nographic -no-reboot -kernel dist/hello.elf
qemu-system-riscv64 -M virt -bios none -nographic -no-reboot -kernel dist/hello.elf
qemu-system-riscv32 -M virt -bios none -nographic -no-reboot -kernel dist/hello.elf   (--arch rv32...)
```

`-bios none`: no OpenSBI; the program is the machine's first code. `mcu.reset()` ends QEMU
(sifive_e: the watchdog; sifive_u: GPIO 10; virt: the test device). `examples/firmware/hello`
and `echo` are the same sources as for Cortex-M. They, and programs using exceptions,
the timer with and without its interrupt, the software interrupt, critical sections, delays,
GPIO, `f32` and panics, have been run on `sifive_e`, `sifive_u` and `virt` (32 and 64
bits, `rv32i` to `rv64gc`).

Sizes of `examples/firmware/hello` built with `-t native` (`optimize = "size"`):

| Board | Processor | flash | RAM (heap) |
|---|---|---|---|
| `sifive_e` | `rv32imac` | 33,738 bytes | 6,024 bytes (4 KiB) |
| `virt` | `rv32imac` | 33,660 bytes | 67,464 bytes (64 KiB) |
| `sifive_u` | `rv64imac` | 31,530 bytes | 68,232 bytes (64 KiB) |
| `virt` | `rv64gc` | 26,172 bytes | 68,232 bytes (64 KiB) |
| `virt` | `rv32i` | 44,664 bytes | 67,464 bytes (64 KiB) |

32-bit processors without an FPU are the largest: `number` (64-bit floating point) in software
(`rv32i` multiplies and divides in software too). `echo` is 22,198 bytes on `sifive_e` and
16,714 on `virt` (`rv64gc`).

## Running it in QEMU

```text
qemu-system-arm -M lm3s6965evb -nographic -no-reboot -kernel dist/hello.elf
qemu-system-arm -M mps2-an385 -nographic -no-reboot -kernel dist/hello.elf
qemu-system-arm -M microbit -nographic -no-reboot -kernel dist/hello.elf
```

The board's first serial port is the terminal. `-no-reboot` makes `mcu.reset()` end QEMU;
`-semihosting` lets `mcu.semihostPutc` and `mcu.semihostExit` work. (Ctrl-A, then X, ends
QEMU by hand.) `examples/firmware` has `hello` (prints, counts SysTick interrupts, writes numbers
without the heap) and `echo` (echoes what is typed, from the receive interrupt).
Both, and a program using the devices (GPIO, a timer's interrupt, critical sections, `f32` on the FPU),
have been run on `lm3s6965evb`, `mps2-an385`, `mps2-an386`, `mps2-an500` and `microbit`.

## C libraries on the own backends

Firmware has no dynamic loader, so a "C library" for `-t thumb` and `-t riscv` is a static archive
(`libhal.a`) or object files (`hal.o`) built by a C compiler (`arm-none-eabi-gcc`,
`riscv64-unknown-elf-gcc`) and linked into the image by `av link`. Name them with `--link`
(repeatable) or `link` under `[firmware]`, and declare what the program calls with `extern`:

```text
"use manual memory"
extern "hal" function hal_add(a: i32, b: i32): i32
extern "hal" function hal_len(s: string): u32          // a NUL-terminated copy of the text
extern "hal" function plus(a: i32, b: i32): i32 = "hal_add"    // a name of its own for the C symbol
extern "hal" function hal_apply(f: usize, x: i32): i32
function twice(x: i32): i32 { x * 2 }
print(hal_apply(usize(mem.callback(twice)), i32(21)))   // C calls the program back
```

```text
av build app.av --board lm3s6965evb --link libhal.a --link $(arm-none-eabi-gcc -mcpu=cortex-m3 -print-libgcc-file-name)
```

- The library name after `extern` only says "this is C"; the code comes from the linked files. A
  plain `extern function` (no library name) keeps Aevium's own convention (a string is address
  and length), for routines in assembly (`--boot`).
- Calls use the processor's C convention: AAPCS on Thumb (Cortex-M0, Thumb-1, to M7), ilp32 on RV32 and lp64 on RV64,
  registers and then the stack, 64-bit values in register pairs, results in `r0`/`r1` or `a0`/`a1`.
  Numbers with a fraction follow the float ABI of the processor you build for:
  - Thumb (all Cortex-M, also the `f` ones): floats are passed in integer registers, so build the
    library with `-mfloat-abi=soft` or `softfp`. (The Thumb backend passes nothing in FPU
    registers, so there is no hard-float option there.)
  - RISC-V without F/D (`rv32imac`, `rv64imac`, `sifive_e`): soft, `-mabi=ilp32` / `lp64`.
  - RISC-V with F/D (`--arch rv32imafc`: `-mabi=ilp32f`, `f32` in fa registers, `number` in integer
    registers; `rv32gc`: `-mabi=ilp32d`; `rv64gc`: `-mabi=lp64d`): floats go in fa0..fa7 both ways
    (the first eight of them; the rest like integers), results in fa0. C may call a function
    through `mem.callback(f)` / `fnptr(f)`: a small bridge routine (`cb_<f>`) moves the registers
    (stack arguments too). A library built for another ABI is refused at link time, naming the file and both ABIs. Build the library for the same ABI (`-march=rv32imafdc
    -mabi=ilp32d`), soft `-mabi=ilp32` objects do not mix.
- RISC-V 64: build the library with `-mcmodel=medany` (RAM is above 2 GiB on `virt`).
- A `string` argument is a copy on the garbage-collected heap with a 0 byte after it (C must not
  keep the address); `mem.readCString(address)` and `mem.stringAt(address, n)` copy text C
  gave back; `raw` objects go by address; `fnptr` values are C function pointers (text arguments
  as copies).
- `mem.callback(f)` is the address of the top-level function `f` (its parameters and result
  numbers, booleans, `raw` objects; not text); C may call it at any time on the program's stack,
  also while the collector is about to run (it looks at C's frames too).
- `av link` takes the members of an archive that something already linked names (as `ld` does),
  so `libgcc.a` for 64-bit division and soft floating point in C code works. Sections for unwind
  tables are dropped; RISC-V relaxation padding is kept (no relaxation is done).
- `mem.alloc(n)`, `mem.cString(s)` and `mem.free(address)` work too: blocks of the heap that the
  program frees itself (kept alive by a list the collector finds; zeroed); `free` of an address that
  did not come from `mem.alloc`, or twice, panics with the x86 target's text. Handy to hand C memory
  it keeps; the heap (`heap` under `[firmware]`) must be big enough.
- A project builds with a plain `av build` when `control/config.avc` has `[build] target = "thumb"`
  (or `"riscv"`) and `[firmware]` names the board and the `link` files.
- Variadic C functions (`extern "clib" function f(fmt: string, ...args: any[])`): each extra value
  goes as C's `...` takes it (after C's promotions: `f32` as `double`, small numbers and `bool` as
  `int`; Thumb: core registers, a 64-bit value in an even register pair or an 8-aligned stack slot;
  RISC-V: floats in integer registers also with F/D, RV32 64-bit values in an aligned pair).
- Not supported: C's own `malloc` and the C library's
  start-up (`newlib`: give it system calls of your own, or build with `-nostdlib`), thread-local data.

## Sizes: `av size`

```text
av size dist/hello.elf
av size dist/hello.elf --top 30
```

lists the image's sections (address, size, whether they take flash, RAM or both), the totals,
and the largest functions and data. The `examples/firmware/hello` image for the LM3S6965, built
with `-t native`:

| `optimize` | flash | RAM (with a 16 KiB heap) |
|---|---|---|
| `"size"` (`-Os`, the default) | 25,590 bytes | 18,328 bytes |
| `"smallest"` (`-Oz`) | the same: Zig's `zig cc` treats `-Oz` as `-Os` (clang makes it smaller) | |
| `"speed"` (`-O2`) | 60,498 bytes | 18,328 bytes |

On the micro:bit (Cortex-M0, Thumb-1 code is larger, 4 KiB heap) it is 26,132 bytes of flash
and 6,040 bytes of RAM; `echo` is 18,748 bytes of flash. Most of it is the runtime (the garbage
collector, printing of values, errors with their places) and software floating point for
printing numbers; `av size` shows the largest parts. RAM is mostly the heap.

The default build (the Thumb backend, no `-t`) makes a different image: `hello` for the
LM3S6965 is 27,236 bytes of flash and 17,096 bytes of RAM.

## The libraries

- [internal.mcu](internal-mcu.md): every Cortex-M: `wfi`, interrupts on and off, barriers,
  critical sections, the interrupt controller (NVIC), SysTick and delays, the system control
  block (reset, faults, the vector table), semihosting.
- [internal.mcuUart](internal-mcuUart.md): the serial ports of the LM3S (PL011), the MPS2
  boards (CMSDK) and the nRF51, as one class `Uart`; `console()` for the board's first port.
- [internal.mcuGpio](internal-mcuGpio.md): input and output pins, class `Gpio`.
- [internal.mcuTimer](internal-mcuTimer.md): hardware timers, class `Timer`;
  `boardTimer(n)`.

## For other backends: `compiler/firmware.av`

The processors, the boards, the `[firmware]` settings, the slots of the vector table and the
names that fill them, the symbols the start-up code and the linker script share, the linker
script, and the `.bin` / `.hex` writers and `av size` are in `compiler/firmware.av`, as data and
plain functions, so that a backend that makes Thumb code itself lays out the same image. For
RISC-V the same file has the handler names by `mcause` (`RV_EXCEPTIONS`, `RV_INTERRUPTS`),
the registers the trap entry saves (`RV_SAVED`, `RV_SAVED_FP`), the CLINT and PLIC offsets,
the CSR of the tick (`RV_TICK_CSR`), `Cpu.zigMcpu` / `march` / `mabi`, and `Layout.qemu`.

## What is missing

- No Cortex-A or RISC-V supervisor mode without an operating system beyond `--arch arm` /
  `arm64` with your own boot code; RISC-V firmware runs in machine mode only, on hart 0.
- No tasks. The C route needs an outside compiler that knows ARM (Zig); Aevium's own backends (`-t thumb` for
  Cortex-M0 to M7, `-t riscv` for RV32 and RV64 with multiplication) need none, compile the same language, and
  [link C libraries in](#c-libraries-on-the-own-backends)
  ([low-level](low-level.md#the-thumb-target-firmware-without-a-c-compiler)).
- No `volatile` word: instead every top-level `let` of a number or boolean is `volatile` in
  firmware, so a variable an interrupt handler changes is read again each time, also inside an
  empty loop (strings, arrays and objects are not).
- No way to put a variable in a section of its own (code in RAM: `ram_functions`).
- Handlers by name only (no table built while the program runs; `mcu.setVectorTable` moves
  a whole table).
- The heap is needed for strings, arrays and objects and is at least 3 KiB (the runtime's own
  tables live there), or none (`heap = "0"`: then making one stops the program at run time,
  not at compile time); `print` of numbers with a fraction pulls in software floating point.
  A program that keeps a lot of live data needs a bigger `heap` than a small board has: measured, a program that
  keeps about 300 small records with their strings and arrays alive and one that builds
  and deletes many map entries stop with "out of memory (the heap under
  `[firmware]` is full)" on `lm3s6965evb` with `heap = "40K"` and `"56K"` (64 KiB of RAM: no larger heap fits), but
  get through with `heap = "1M"` on `mps2-an385` (4 MiB of RAM) and `heap = "2M"` on `virt` (RISC-V; `"4M"` is
  refused, the stack has to fit too). Both then print what the interpreter prints.
- Drivers for the boards QEMU emulates only; the clock and pin set-up of real chips (Stellaris
  `RCGC` registers, nRF51 pin numbers) is the program's.
