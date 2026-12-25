# internal.mcuUart

> **In short.** Serial ports (UARTs) of microcontrollers, for [firmware](firmware.md): the
> Stellaris UART of the TI LM3S chips (an ARM PL011), the CMSDK APB UART of ARM's MPS2 boards,
> and the UART of the Nordic nRF51 (the micro:bit), all driven by one class, `Uart`: bytes and
> text in and out, and the receive interrupt. `console()` gives the first port of the board the
> program is built for. Firmware only; needs `"use manual memory"`.

**On this page**

- [The board's port: `console`](#the-boards-port-console)
- [The class `Uart`](#the-class-uart)
- [The registers](#the-registers)

```text
"use manual memory"
import * as uart from internal.mcuUart

const serial = uart.console()
serial.init()
function aevium_putc(c: u8) { serial.put(integer(c)) }   // `print` goes to the port

print("hello")
```

## The board's port: `console`

### `mcuUart.console()`

A `Uart` for the first serial port of the board the program is built for (`target.board`,
from `--board` or `[firmware] board`), with its receive interrupt: the LM3S boards' UART0
(`PL011` at 0x4000C000, interrupt 5), the MPS2 boards' UART0 (`CMSDK` at 0x40004000, interrupt
0), the micro:bit's UART (`NRF51` at 0x40002000, interrupt 2); on RISC-V `sifive_e`'s UART0
(`SIFIVE` at 0x10013000, PLIC source 3), `sifive_u`'s (`SIFIVE` at 0x10010000, source 4) and
`virt`'s 16550 (`NS16550` at 0x10000000, source 10). QEMU shows it in the terminal
with `-nographic`. It is not switched on yet: call `init()`. Without a board it throws; make
the port yourself with `new Uart(kind, address, irq)`.

## The class `Uart`

`new Uart(kind, base, irq = -1)`: a port of kind `PL011`, `CMSDK`, `NRF51`, `SIFIVE` or `NS16550` at address
`base`, whose receive interrupt is `irq`. Its fields `kind`, `base`, `irq`, and `crlf` (whether
`write` sends `\n` as `\r\n`; off at first).

| Method | What it does |
|---|---|
| `init(clockHz = 0, baud = 115200)` | switches the port on: 8 bits, no parity, one stop bit; with `clockHz` (the clock the port runs from) also the speed. QEMU ignores the speed. |
| `canWrite()` | whether the port can take another byte |
| `received()` | whether a byte has come in |
| `put(b)` | sends one byte (waits while the port is full, for a while at most) |
| `get()` | the next byte received, or -1 when none has come |
| `write(s)` | sends a string as UTF-8, allocating nothing |
| `writeBytes(buf, from, to)` | sends bytes of a buffer |
| `rxInterrupt(on)` | the port asks for its interrupt when a byte comes in (or not); the NVIC must let it through: `mcu.irqEnable(port.irq)` |
| `clearInterrupt()` | clears the port's interrupt flags (reading every byte with `get` does too) |

A receive handler, named `console_handler` on every board (see
[interrupt handlers](firmware.md#interrupt-handlers)):

```text
function console_handler() {
    let b = serial.get()
    while (b >= 0) {
        serial.put(b)                   // echo
        b = serial.get()
    }
    serial.clearInterrupt()
}
serial.rxInterrupt(true)
mcu.irqEnable(serial.irq)
```

The PL011 runs with its FIFOs off, so each byte that comes in asks for the interrupt. The SiFive
UART and the 16550 ask for theirs while bytes wait (nothing to clear); `init` leaves the 16550's
FIFOs as they are, since switching them on empties them.

## The registers

`PL011`, `CMSDK` and `NRF51` are the kinds of port on Cortex-M boards (`Nrf51UartRegs` is
the register block of the last: tasks `start_rx` 0x000, `stop_rx`, `start_tx` 0x008; events
`rx_ready` 0x108 and `tx_ready` 0x11C, which are 1 when it happened and are cleared by writing
0; `int_set` 0x304, `int_clear`; `enable` 0x500, 4 for on; `rxd` 0x518, `txd` 0x51C; `baud`
0x524); `SIFIVE` (the UART of
SiFive's FE310 and FU540: `txdata` 0x00, `rxdata` 0x04, `txctrl`, `rxctrl`, `ie` 0x10, `ip`
0x14, `div`) and `NS16550` (the PC's 16550, byte registers) on RISC-V ones. The register blocks are `raw` types, for
direct use with `Type.at(address)`; in firmware their fields are `volatile`:

- `Pl011Regs`: `data` (0x00), `receive_status`, `flags` (0x18: bit 5 sending full, bit 4
  nothing received), `int_baud`, `frac_baud`, `line_control`, `control` (0x30), `fifo_level`,
  `int_mask` (0x38), `raw_int`, `masked_int`, `int_clear` (0x44).
- `CmsdkUartRegs`: `data`, `state` (bit 0 sending full, bit 1 received), `control` (bits 0-3:
  sending, receiving, their interrupts), `int_status` (write 1s to clear), `baud_div`.

```text
const regs = uart.Pl011Regs.at(0x4000C000)
regs.data = 65                          // "A"
```

See also: [firmware](firmware.md), [internal.mcu](internal-mcu.md).
