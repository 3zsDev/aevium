# internal.mcu

> **In short.** What every ARM Cortex-M microcontroller has, for [firmware](firmware.md): the
> instructions for sleeping, interrupts and memory barriers; critical sections; the interrupt
> controller (NVIC); the SysTick timer and delays; the system control block (reset, faults,
> the vector table); and semihosting. Firmware only (`--arch cortex-m3` and the other Cortex-M
> processors, or `--board`); needs `"use manual memory"`.
>
> **RISC-V too.** The same functions work on RISC-V microcontrollers (`target.arch ==
> "riscv"`), so one program builds for both: sleeping and interrupts through `mstatus`, the
> barriers as `fence`, `irq_*` on the PLIC, the SysTick functions on the core timer (`mtime`;
> `systick_handler` is its timer interrupt there), `pendsv` as the software interrupt, `reset` by
> the board's means. Where a function differs there, its text says so; what only RISC-V has
> (CSRs, the CLINT, the PLIC's priorities) is in [internal.mcuRiscv](internal-mcuRiscv.md).

**On this page**

- [Instructions](#instructions): `wfi` `sleep` `wfe` `sev` `nop` `breakpoint` `interruptsOff` `interruptsOn` `interruptsEnabled` `dmb` `dsb` `isb`
- [Critical sections](#critical-sections): `criticalBegin` `criticalEnd` `critical`
- [Registers](#registers): `setBits` `clearBits` `modifyBits`, the addresses
- [The interrupt controller (NVIC)](#the-interrupt-controller-nvic): `irqEnable` `irqDisable` `irqEnabled` `irqPend` `irqUnpend` `irqPending` `irqActive` `irqPriority` `exceptionPriority`
- [SysTick and delays](#systick-and-delays): `systickStart` `systickStartHz` `systickStop` `systickValue` `systickWrapped` `delayTicks` `delayMs` `spin`
- [The system control block](#the-system-control-block): `reset` `cpuId` `activeException` `pendsv` `setVectorTable` `enableFaults` `faultStatus` `hardFaultStatus` `busFaultAddress` `deepSleep`
- [Semihosting](#semihosting): `semihostPutc` `semihostExit`

```text
"use manual memory"
import * as mcu from internal.mcu

let ticks: u32 = 0
function systick_handler() { ticks += 1 }

mcu.systickStart(20000)                 // SysTick every 20000 processor cycles
mcu.interruptsOff()
while (ticks < 25) { mcu.sleep() }       // sleep until an interrupt, let it run
mcu.interruptsOn()
mcu.systickStop()
```

Registers are read and written through `internal.mem`, whose accesses are `volatile`: each
happens, in the order written. Device interrupt numbers are the chip's (the board tables in
[firmware](firmware.md#boards)); a handler for one is a function named `irq<N>_handler` (see
[interrupt handlers](firmware.md#interrupt-handlers)).

## Instructions

### `mcu.wfi()`, `mcu.wfe()`, `mcu.sev()`, `mcu.nop()`

Sleep until an interrupt (`wfi`), until an event or interrupt (`wfe`); signal an event (`sev`);
nothing for one instruction (`nop`). Each is also a point where the compiler reads memory
again, so a loop around them sees what a handler changed (to wait for a handler, use `sleep`).

### `mcu.sleep()`

For waiting on something an interrupt handler does: called with interrupts off, it sleeps
until an interrupt is pending (`wfi` wakes for one even then), lets it run, and turns
interrupts off again. With a plain `wfi` an interrupt could come between checking the variable
and going to sleep, and the program would then sleep until the next one (perhaps for ever).

```text
mcu.interruptsOff()
while (!done) {
    mcu.sleep()
}
mcu.interruptsOn()
```

### `mcu.breakpoint()`

Stops at a breakpoint (`bkpt #0`). Without a debugger attached this is a fault.

### `mcu.interruptsOff()`, `mcu.interruptsOn()`, `mcu.interruptsEnabled()`

Turn interrupts off and on (`cpsid i` / `cpsie i`, the PRIMASK bit; the NMI and the hard fault
still come), and whether they are on.

### `mcu.dmb()`, `mcu.dsb()`, `mcu.isb()`

Memory barriers: accesses before `dmb` are seen before those after it; `dsb` waits until they
are done; `isb` fetches the following instructions again (after changing the vector table or
the system registers). On RISC-V: `fence rw, rw`, `fence iorw, iorw` and `fence.i`.

### `mcu.fence()`

RISC-V's name for `dsb`: every memory and device access before it is done before any after it
(`fence iorw, iorw`; `dsb` on Cortex-M).

## Critical sections

### `mcu.criticalBegin()`, `mcu.criticalEnd(state)`

`criticalBegin()` turns interrupts off and gives back whether they were on before;
`criticalEnd(state)` turns them on again only if they were. Pairs nest.

```text
const s = mcu.criticalBegin()
queueHead += 1                         // no handler can come in between
mcu.criticalEnd(s)
```

### `mcu.critical(f)`

Runs the function `f` with interrupts off, and puts them back also when `f` throws. Making
the function value can allocate: inside an interrupt handler use the two calls above.

## Registers

### `mcu.setBits(address, mask)`, `mcu.clearBits(address, mask)`, `mcu.modifyBits(address, mask, value)`

Read the 32-bit register at `address`, set or clear the bits of `mask` (or replace them with
those of `value`), and write it back. (Not one indivisible step: an interrupt handler that
changes the same register needs a critical section around it.)

The addresses of the core's registers are constants: SysTick `SYST_CSR`, `SYST_RVR`,
`SYST_CVR`; the NVIC's `NVIC_ISER` (set enable), `NVIC_ICER` (clear enable), `NVIC_ISPR`
(set pending), `NVIC_ICPR` (clear pending), `NVIC_IABR` (active), `NVIC_IPR` (priorities); the
system control block's `SCB_CPUID`, `SCB_ICSR`, `SCB_VTOR`, `SCB_AIRCR`, `SCB_SCR`, `SCB_CCR`,
`SCB_SHPR` (the first of three exception priority registers), `SCB_SHCSR`, `SCB_CFSR`,
`SCB_HFSR`, `SCB_MMFAR`, `SCB_BFAR`, and `SCB_CPACR` (coprocessor access: the FPU).

## The interrupt controller (NVIC)

### `mcu.irqEnable(irq)`, `mcu.irqDisable(irq)`, `mcu.irqEnabled(irq)`

Let device interrupt `irq` through, keep it out (waiting until that has taken effect), and
whether it is let through. The device must also be told to ask for it.

### `mcu.irqPend(irq)`, `mcu.irqUnpend(irq)`, `mcu.irqPending(irq)`

Make a device interrupt pending as if the device had asked (its handler runs when it is
enabled and nothing more urgent runs), take that back, and whether it is pending.

### `mcu.irqActive(irq)`

Whether the handler of device interrupt `irq` is running, or was interrupted by a more urgent
one. Always false on ARMv6-M (Cortex-M0), which has no such register.

### `mcu.irqPriority(irq, priority)`

Sets the priority of a device interrupt: 0 is the most urgent, 255 the least. A processor
keeps only the upper bits (2 on a Cortex-M0, 3 on the LM3S6965, up to 8): `0x40` and `0x60`
may be the same.

### `mcu.exceptionPriority(slot, priority)`

The same for the processor's own exceptions, by slot: 11 (SVC), 14 (PendSV) and 15 (SysTick),
and on ARMv7-M and later 4, 5, 6 (the faults). The usual set-up of a scheduler makes PendSV
the least urgent: `mcu.exceptionPriority(14, 255)`.

## SysTick and delays

SysTick is a 24-bit timer every Cortex-M has. It counts processor cycles down and wraps.

### `mcu.systickStart(cycles, interrupt = true)`

Starts SysTick so that it wraps every `cycles` processor cycles (1 to 16777216); with
`interrupt` each wrap calls `systick_handler`. The number of cycles a second is the chip's
clock (QEMU's MPS2 boards: 25 MHz).

### `mcu.systickStartHz(clockHz, rateHz, interrupt = true)`

Starts SysTick `rateHz` times a second on a processor running at `clockHz`, and remembers
the rate for `delayMs`.

### `mcu.systickStop()`, `mcu.systickValue()`, `mcu.systickWrapped()`

Stop SysTick; where it is in its count; whether it wrapped since this was last asked (asking
clears it).

### `mcu.delayTicks(periods)`, `mcu.delayMs(ms)`

Wait for `periods` wraps of SysTick (it must be running), or `ms` milliseconds (after
`systickStartHz`). They work with and without the interrupt. They throw an error when SysTick
is not set up.

### `mcu.spin(n)`

Waits about `n` rounds of an empty loop: no timer needed, the time depends on the clock.

## The system control block

### `mcu.reset()`

Resets the whole chip (AIRCR SYSRESETREQ). QEMU started with `-no-reboot` ends instead, which
makes it the usual `aevium_halt` of firmware run in QEMU.

### `mcu.cpuId()`

The CPUID register; its part number is `(mcu.cpuId() >> 4) & 0xFFF`: `0xC20` Cortex-M0, `0xC23`
M3, `0xC24` M4, `0xC27` M7, `0xD21` M33.

### `mcu.activeException()`

The number of the exception being handled: 0 none, 3 hard fault, 15 SysTick, 16 + n device
interrupt n.

### `mcu.pendsv()`

Asks for the PendSV exception (`pendsv_handler`), which runs when nothing more urgent does:
the usual place to switch threads.

### `mcu.setVectorTable(address)`

Moves the vector table (VTOR) to `address`, aligned to its size rounded up to a power of two
(128 bytes at least): for a boot loader that starts another program. ARMv7-M and later.

### `mcu.enableFaults()`, `mcu.faultStatus()`, `mcu.hardFaultStatus()`, `mcu.busFaultAddress()`

`enableFaults()` lets memory-management, bus and usage faults arrive at their own handlers
instead of as a hard fault. `faultStatus()` is the configurable fault status register (CFSR:
memory-management bits 0-7, bus 8-15, usage 16-31), `hardFaultStatus()` the hard fault status
(HFSR), `busFaultAddress()` the address of a bus fault (-1 when it is not known). ARMv6-M
has none of these: nothing happens, and they give 0 / -1.

### `mcu.deepSleep(on)`

Makes the next `wfi` a deep sleep (SCR SLEEPDEEP: what stops depends on the chip), or a light
one again.

## Semihosting

Semihosting asks a debugger, or QEMU started with `-semihosting`, to do something for the
program (`bkpt 0xab`). Without one attached each call is a fault.

### `mcu.semihostPutc(c)`

Writes one byte to the debugger's console (`SYS_WRITEC`).

### `mcu.semihostExit(ok = true)`

Ends the session (`SYS_EXIT`): QEMU exits with code 0 when `ok`, 1 otherwise.

See also: [firmware](firmware.md), [internal.mcuUart](internal-mcuUart.md),
[internal.mcuGpio](internal-mcuGpio.md), [internal.mcuTimer](internal-mcuTimer.md),
[internal.mem](internal-mem.md).
