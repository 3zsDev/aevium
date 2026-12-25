# internal.mcuGpio

> **In short.** Input and output pins (GPIO) of microcontrollers, for [firmware](firmware.md):
> the GPIO ports of the TI LM3S chips (an ARM PL061), the CMSDK GPIO ports and the FPGA's LEDs
> on ARM's MPS2 boards, and the GPIO port of the Nordic nRF51, driven by one class, `Gpio`.
> Firmware only; needs `"use manual memory"`.

```text
"use manual memory"
import * as gpio from internal.mcuGpio

const port = new gpio.Gpio(gpio.GPIO_PL061, gpio.LM3S_GPIOF)
port.output(0)                          // PF0: the LED of the LM3S6965 board
port.set(0, true)
print(port.get(0))                      // true
```

## Kinds and addresses

The kinds of port: `GPIO_PL061` (LM3S), `GPIO_CMSDK` (MPS2), `GPIO_NRF51` (micro:bit) and
`GPIO_FPGA_LEDS` (the MPS2 FPGA's LED register: pins 0 and 1, output only); on RISC-V
`GPIO_SIFIVE` (the 32-pin port of SiFive's FE310 and FU540).

Addresses: the LM3S6965's ports `LM3S_GPIOA`, `LM3S_GPIOB`, `LM3S_GPIOC`, `LM3S_GPIOD`
(0x40004000 to 0x40007000), `LM3S_GPIOE`, `LM3S_GPIOF`, `LM3S_GPIOG` (0x40024000 to
0x40026000); the MPS2 boards' `MPS2_GPIO0` (0x40010000) and `MPS2_LEDS` (0x40028000); the
nRF51's `NRF51_GPIO` (0x50000000); `sifive_e`'s `SIFIVE_E_GPIO` (0x10012000) and `sifive_u`'s
`SIFIVE_U_GPIO` (0x10060000; its pin 10 resets the chip, which is how `mcu.reset()` does it).

What QEMU emulates: the LM3S ports, the MPS2 LEDs, the nRF51 port and the SiFive ports; the
MPS2 boards' CMSDK GPIO ports are not emulated (they read 0).

## The class `Gpio`

`new Gpio(kind, base)`: the port of that kind at `base`. Pins are numbered from 0 (0 to 7 on
a PL061, 0 to 15 on a CMSDK port, 0 to 31 on the nRF51).

| Method | What it does |
|---|---|
| `output(pin, on = true)` | makes the pin an output (or an input with `false`); on the LM3S it also switches the pin's digital function on |
| `set(pin, high)` | drives an output high or low |
| `get(pin)` | whether the pin is high (an output reads back what it drives) |
| `toggle(pin)` | turns an output over |
| `readAll()` | every pin as bits |
| `writeAll(bits)` | sets every output pin at once |

Real LM3S chips also need the port's clock switched on (`RCGC2` in the system control at
0x400FE108) before its registers answer; QEMU does not.

See also: [firmware](firmware.md), [internal.mcu](internal-mcu.md).
