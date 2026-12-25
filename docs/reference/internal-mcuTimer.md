# internal.mcuTimer

> **In short.** Hardware timers of microcontrollers, for [firmware](firmware.md): the
> general-purpose timers of the TI LM3S chips, the CMSDK timers of ARM's MPS2 boards and the
> TIMERs of the Nordic nRF51, driven by one class, `Timer`, that runs one periodically with an
> interrupt. (SysTick, which every Cortex-M has, is in [internal.mcu](internal-mcu.md).)
> Firmware only; needs `"use manual memory"`.

```text
"use manual memory"
import * as mcu from internal.mcu
import * as timers from internal.mcuTimer

const timer = timers.boardTimer(0)
let fired: u32 = 0
function timer_handler() {              // every board's name for boardTimer(0)'s interrupt
    timer.clear()
    fired += 1
}
timer.startPeriodic(50000)
mcu.irqEnable(timer.irq)
```

## The board's timers

### `mcuTimer.boardTimer(n = 0)`

Timer `n` (from 0) of the board the program is built for (`target.board`), with its interrupt
number: the LM3S boards' timers 0 to 3 (interrupts 19, 21, 23, 35), the MPS2 boards' timers 0
and 1 (8, 9), the micro:bit's TIMER0 to TIMER2 (8, 9, 10). A handler for timer 0 is
`timer_handler` on every board. Without a board it throws.

## The class `Timer`

`new Timer(kind, base, irq = -1)`: a timer of kind `TIMER_STELLARIS`, `TIMER_CMSDK` or
`TIMER_NRF51` at `base`, whose interrupt is `irq`.

| Method | What it does |
|---|---|
| `startPeriodic(cycles, interrupt = true)` | runs out every `cycles` counts of its clock (the system clock on the LM3S and MPS2 boards, 16 MHz on the nRF51) and starts again; with `interrupt` it asks for its interrupt each time |
| `stop()` | stops it |
| `expired()` | whether it ran out since the last `clear()` |
| `clear()` | clears that flag and the interrupt: a handler calls it first |
| `value()` | the current count (down on the LM3S and MPS2 boards, up on the nRF51) |

QEMU emulates all three kinds.

See also: [firmware](firmware.md), [internal.mcu](internal-mcu.md).
