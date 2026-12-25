# internal.mcuRiscv

> **In short.** What a RISC-V microcontroller has in machine mode, for [firmware](firmware.md):
> the control and status registers (CSRs), the core-local interruptor (CLINT: the timer
> `mtime` / `mtimecmp` and the software interrupt), and the platform-level interrupt controller
> (PLIC). The functions every microcontroller has (sleeping, interrupts on and off, critical
> sections, `irqEnable`, `systickStart`, `delayMs`, `reset`) are in
> [internal.mcu](internal-mcu.md), with the same names on Cortex-M and RISC-V; they use these.
> Firmware only (`--arch rv32imac` and the other RISC-V processors, or `--board sifive_e`,
> `sifive_u`, `virt`); needs `"use manual memory"`.

**On this page**

- [CSRs](#csrs): `mstatus` `mie` `mip` `mcause` `causeIsInterrupt` `causeCode` `mepc` `mtval` `misa` `hartId` `mtvec` `cycles` `instructions` `ecall` (and `set_` / `clear_` forms)
- [The timer (CLINT)](#the-timer-clint): `timerHz` `clockHz` `timerNow` `timerCompare` `setTimerCompare` `tickStart` `tickStop` `tickPassed` `tickPeriod` `setTickPeriod` `waitTicks`
- [The software interrupt](#the-software-interrupt): `softwareInterrupt` `softwareInterruptEnable` `softwarePending`
- [The PLIC](#the-plic): `plicEnable` `plicDisable` `plicEnabled` `plicPending` `plicPriority` `plicThreshold`
- [Addresses and bits](#addresses-and-bits)

```text
"use manual memory"
import * as mcu from internal.mcu
import * as rv from internal.mcuRiscv

let ticks = 0
function systick_handler() { ticks += 1 }
function illegal_instruction_handler() {          // then on after the instruction
    print("illegal instruction at", rv.mepc())
}

rv.tickStart(rv.timerHz() / 1000)               // a tick every millisecond
mcu.interruptsOff()
while (ticks < 10) { mcu.sleep() }
rv.tickStop()
mcu.interruptsOn()
```

The handlers and how the start-up code calls them are in
[firmware: interrupt handlers](firmware.md#interrupt-handlers-on-risc-v). Other CSRs are read
and written with `asm`, whose values `a` `b` `c` `d` are the registers a0 to a3 (the result
is a0): `asm("csrr a0, mcountinhibit")`, `asm("csrw mcountinhibit, a0", a: 0)`.

## CSRs

### `rv.mstatus()`, `rv.setMstatus(bits)`, `rv.clearMstatus(bits)`

`mstatus`, and setting or clearing bits of it (`csrs`, `csrc`): bit 3 (`MSTATUS_MIE`) lets
interrupts come, bits 13-14 are the FPU's state (the start-up code turns the FPU on on
processors that have one).

### `rv.mie()`, `rv.setMie(bits)`, `rv.clearMie(bits)`

`mie`: which interrupts may come, `MIE_SOFTWARE`, `MIE_TIMER`, `MIE_EXTERNAL` (the PLIC's).
`tickStart`, `softwareInterruptEnable` and `plicEnable` set their bit.

### `rv.mip()`

`mip`: which interrupts are pending (the same bits).

### `rv.mcause()`, `rv.causeIsInterrupt(cause)`, `rv.causeCode(cause)`

`mcause` of the trap being handled (in a handler; outside one, of the last), whether it is an
interrupt (the top bit), and its code without that bit: an exception's (2 illegal instruction,
3 breakpoint, 5 load access fault, 11 `ecall`, ...) or an interrupt's (3 software, 7 timer,
11 external).

### `rv.mepc()`, `rv.setMepc(address)`

`mepc`: where the trap came from; in an exception's handler the instruction that caused it.
When the handler returns without changing it, the program goes on after that instruction;
`setMepc` makes it go on elsewhere.

### `rv.mtval()`

`mtval`: the address of a misaligned or faulting access, or the instruction that was illegal
(0 where the processor does not say).

### `rv.misa()`

`misa`: the extensions, bit n for the letter `A` + n (bit 8 I, 12 M, 0 A, 5 F, 3 D, 2 C), and
the width in the top two bits. What the processor has, not what the program was built for.

### `rv.hartId()`

`mhartid`: the number of this hart. The start-up code runs the program on hart 0 and parks
the others.

### `rv.mtvec()`, `rv.setMtvec(address)`

`mtvec`: where traps go (the start-up code's trap entry, 4-byte aligned).

### `rv.cycles()`, `rv.instructions()`

Processor cycles (`mcycle`) and instructions retired (`minstret`) since reset, 64 bits also
on 32-bit processors.

### `rv.ecall()`

An `ecall`: exception 11, which goes to `ecall_handler` (or `exception_handler`); the program
continues after it.

## The timer (CLINT)

### `rv.timerHz()`, `rv.clockHz()`

How many times a second `mtime` counts on the board the program is built for (sifive_e 32768,
sifive_u 1 MHz, virt 10 MHz) and the processor clock of the board's chip (nominal: QEMU has
none), which `mcu.systickStart(cycles)` uses to turn cycles into ticks.

### `rv.timerNow()`, `rv.timerCompare()`, `rv.setTimerCompare(at)`

`mtime` (always counting) and `mtimecmp` (when `mtime` reaches it, the timer interrupt is
pending). On 32-bit processors each is read and written as two halves, safely.

### `rv.tickStart(ticks, interrupt?)`, `rv.tickStop()`

A tick every `ticks` ticks of `mtime`: with `interrupt` (the default) `systick_handler` runs at
each. The CLINT does not reload by itself: the start-up code's dispatcher moves `mtimecmp` on
by the period (kept in the CSR `mscratch`) before it calls the handler, and ticks that passed
while interrupts were off are dropped, not made up. `tickStop` ends it. `mcu.systickStart`
and `mcu.systickStop` call these.

### `rv.tickPassed()`

For a tick started without the interrupt: whether a period passed since this was last asked
(`mcu.systickWrapped`).

### `rv.tickPeriod()`, `rv.setTickPeriod(ticks)`

The tick's period in `mscratch` (0: no tick; the dispatcher then moves `mtimecmp` to the end of
time, so a timer interrupt set up by hand with `setTimerCompare` comes once).

### `rv.waitTicks(ticks)`

Waits until `mtime` has counted `ticks` more (`mcu.delayMs` waits so).

## The software interrupt

### `rv.softwareInterrupt()`, `rv.softwareInterruptEnable(on?)`, `rv.softwarePending()`

Makes the software interrupt pending (`msip`), lets it come (`mie`), and tells whether it is
pending. Its handler is `pendsv_handler` (`mcu.pendsv()` does
both of the first two); the dispatcher clears `msip` before calling it.

## The PLIC

### `rv.plicEnable(n)`, `rv.plicDisable(n)`, `rv.plicEnabled(n)`

Lets source `n` come to hart 0 (its priority at least 1, its enable bit, and `MIE_EXTERNAL`),
or not, and whether it may. `mcu.irqEnable(n)` is the same. The handler of source `n` is
`irq<n>_handler` (also `external<n>_handler`, or the board's name for it: `uart0_handler`,
`console_handler`); the dispatcher claims the source before calling it and completes it after.

### `rv.plicPending(n)`

Whether source `n` is pending. (Only its device makes it so: the PLIC cannot, and
`mcu.irqPend` is an error on RISC-V.)

### `rv.plicPriority(n, priority)`, `rv.plicThreshold(threshold)`

Source `n`'s priority, 1 (least urgent) to 7 (0: it never comes), and the threshold: only
sources above it come (0, the default: all). `mcu.irqPriority` maps Cortex-M's 0 to 255 onto
these levels.

## Addresses and bits

`CLINT` (0x2000000), `CLINT_MSIP`, `CLINT_MTIMECMP` and `CLINT_MTIME` (hart 0's); `PLIC`
(0xC000000, the priorities), `PLIC_PENDING`, `PLIC_ENABLE`, `PLIC_THRESHOLD` and `PLIC_CLAIM`
(hart 0's machine-mode context). The same on SiFive's chips and every QEMU board.
`MSTATUS_MIE` (0x8), `MIE_SOFTWARE` (0x8), `MIE_TIMER` (0x80) and `MIE_EXTERNAL` (0x800).
