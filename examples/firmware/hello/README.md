# Firmware in Aevium

Two small programs for ARM Cortex-M microcontrollers, as they run on boards the QEMU emulator
has (see docs/reference/firmware.md):

| Folder | What it does |
|---|---|
| `hello` | prints over the serial port, counts SysTick interrupts, writes numbers without the heap, uses classes, arrays, closures and `try`, then resets the chip |
| `../echo` | echoes what comes in over the serial port, in capitals, from the port's receive interrupt; a `.` ends it |

## Building

```text
cd examples/firmware/hello
av build                                   the board in control/config.avc (lm3s6965evb)
av build hello.av --board mps2-an385       another board
av build hello.av --board microbit         a Cortex-M0 (Thumb-1 only)
av build hello.av --board sifive_e         RISC-V: SiFive FE310 (rv32imac), the same source
av build hello.av --board virt --arch rv32imac
```

The same two programs build for RISC-V boards unchanged: `internal.mcu` has the same functions
there, `systick_handler` is the core timer's handler and `console_handler` the serial port's
PLIC interrupt. Start them with `qemu-system-riscv32 -M sifive_e -bios none -nographic
-no-reboot -kernel dist/hello.elf` (`qemu-system-riscv64 -M virt` / `-M sifive_u` for 64 bits).

Each build writes `dist/hello.elf`, `dist/hello.bin` and `dist/hello.hex`. `av size dist/hello.elf`
lists what takes the room in flash and RAM. No C compiler is needed.

## Starting it

```text
qemu-system-arm -M lm3s6965evb -nographic -no-reboot -kernel dist/hello.elf
```

```text
Hello from Aevium firmware
processor: cortex-m3, board: lm3s6965evb
cpuid part 0xc23
SysTick interrupts counted: 25
squares: [1, 4, 9, 16, 25] sum: 55
caught: index out of bounds: the length is 3 but the index is 5
done
```

The program ends with `mcu.reset()` (its `aevium_halt`), which ends QEMU because of
`-no-reboot`. For `echo`, type a line ending in `.`, or pipe it in:

```text
printf 'hello firmware.' | qemu-system-arm -M lm3s6965evb -nographic -no-reboot -monitor none -serial stdio -kernel dist/echo.elf
```

```text
echo: type something, `.` ends
HELLO FIRMWARE
echoed 14 bytes
```

## How it fits together

- `control/config.avc` names the board under `[firmware]`; the board gives the processor, where
  flash and RAM are, and the names of its interrupts. A project with that section builds
  firmware with a plain `av build`.
- `av` writes the vector table and the reset code itself: the reset code
  copies the variables' starting values to RAM, zeroes the rest, and runs the program.
- `systick_handler` and `console_handler` are ordinary functions; their names put them in the
  vector table. The processor saves the registers before it calls them.
- `aevium_putc` sends what `print` writes to the serial port (`internal.mcu_uart`).
