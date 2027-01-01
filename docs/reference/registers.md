# The register generator: `av regs`

> **In short.** `av regs` turns a description of a device's registers into an Aevium module of
> [`raw` types](low-level.md#raw-packed-and-union-types): one type per register with its fields
> as [bitfields](low-level.md#bitfields), one type per register block with the registers at
> their offsets, constants for base addresses, interrupts and field values, and a function that
> gives the block at its address. It reads CMSIS-SVD files (the XML the microcontroller vendors
> publish), its own small format for tables copied from specifications (PCI, NVMe, xHCI, AHCI),
> and C headers in the style of AMD's GPU register headers. Written in Aevium (`tools/regs.av`).

**On this page**: [running it](#running-it) · [what the module has](#what-the-module-has) ·
[CMSIS-SVD](#cmsis-svd) · [the own format](#the-own-format-regs) · [AMD-style headers](#amd-style-c-headers) ·
[an example](#an-example-firmware) · [limits](#limits)

## Running it

```text
av regs device.svd -o device.av                 CMSIS-SVD
av regs device.svd --peripheral UART0           only UART0 (and the peripherals derived from it)
av regs nvme.regs -o nvme.av                    the own format
av regs gc_offset.h gc_sh_mask.h -o gc.av       AMD-style headers (both files)
```

Without `-o`, the module is written to standard output. `--name NAME` changes the name in the
module's first line. A mistake prints `regs error:` with the file and line, and `av regs` ends
with exit code 1. It is part of `av`, like `av asm`.

## What the module has

For a register `CTRL` of a peripheral `UART0` with fields:

```text
/** The fields of CTRL. */
export raw class Uart0CtrlBits {
    /** TXEN: TX Enable (bit 0) */
    txen: u32 : 1
    /** RXEN: RX Enable (bit 1) */
    rxen: u32 : 1
    reserved2: u32 : 30
}
/** CTRL as a whole (`value`) or by its fields (`bits`). */
export union class Uart0Ctrl {
    value: u32
    bits: inline Uart0CtrlBits
}
```

- **A register with fields** has a `raw` type `<Block><Register>Bits`: one bitfield per field,
  from bit 0 up, as large as the register (`u8`, `u16`, `u32` or `u64`); the bits no field
  names are `reservedN` (N: the first bit). Its `union` type `<Block><Register>` is the whole
  register (`value`) or its fields (`bits`). Writing a field (`r.ctrl.bits.txen = 1`) reads the
  register, changes the bits and writes it back; writing `value` is one write, which is what a
  write-only or write-1-to-clear register needs.
- **A register block** (an SVD peripheral or cluster, a `block` of the own format) is a `raw`
  type with each register at its offset: a register without fields is a plain number (`u32`),
  one with fields its union (`inline Uart0Ctrl`), a cluster its block (`inline Timer0Ch`), and a
  row of them an array (`u32[4]`, `inline Timer0Ch[2]`). The gaps are `reservedNNN` arrays
  (NNN: the offset in hexadecimal). Registers that share an offset (SVD's alternate registers,
  such as a read-only status and a write-only clear register) share a `union` of both.
- **The access**: a read-only field, or a read-only register without fields, is `readonly`
  (writing it is error E0382); a write-only one is `writeonly` (reading it is error E0400; see
  [low-level](low-level.md)). A register's `value` stays read-write, so the whole register can
  always be read or written (a test that plays the hardware sets a read-only field that way).
  Every access (also write 1 to clear, set or clear by reading) and the reset value are written
  in the doc comments too.
- **Constants**: `UART0_BASE` (the base address), `UART0_RX_IRQ` (interrupt numbers), and the
  enumerated values of fields, typed as the register (`UART0_CTRL_TXEN_ENABLE: u32 = 1`), so
  they can be written into a bitfield as they are.
- **A function per placed block**: `uart0()` is `Uart0.at(UART0_BASE)`. A peripheral derived
  from another (`derivedFrom`) has its own base address and function, and the other's types.
- Names: types in CamelCase (`Uart0Ctrl`), members in lower case with `_` (`int_status`; a
  keyword gets a `_` after it: `in_`), constants in capitals.

The module starts with `"use manual memory"` (`at` and reading `inline` members need it). It
compiles for native code, the x86 target (64 and 32 bits), and the thumb and riscv firmware
targets; in freestanding programs every field access is `volatile`
([firmware](firmware.md#device-registers)).

## CMSIS-SVD

The vendors' SVD files describe each peripheral of a microcontroller (most are Apache-2.0 or
BSD licensed). `av regs` reads peripherals, registers, clusters, fields and their enumerated
values; `derivedFrom` on peripherals, clusters, registers, fields and enumerated values; rows
(`dim`, `dimIncrement`, `dimIndex`): a name with `[%s]` becomes an array, one with `%s` one
member per element (`IRQ%s` with `dimIndex` `A,B`: `irqa`, `irqb`); sizes, access and reset
values passed down from the device to the register; field positions as `bitOffset` /
`bitWidth`, `lsb` / `msb` or `bitRange` (`[7:4]`); values as `12`, `0x0C` or `#1100`. An
enumerated value with `x` bits (any value) or `isDefault` is left out. The XML is read with
[internal.xml](internal-xml.md).

## The own format (`.regs`)

For registers copied from a specification's tables. One line per item; `//` or `#` starts a
comment, and text in quotes is a description. Lines at the left edge:

```text
device nvme "NVMe controller registers"
const NVME_DOORBELLS 0x1000 "where the doorbells start"
block Nvme "controller registers" [at 0xFEB00000] [size 0x1000]
```

`block TYPE` starts a block whose type is `TYPE`; `at` gives it a base address (and the
function), `size` a size at least that large. Indented under it, its registers; indented more,
the fields of the register above; more again, the values of the field above:

```text
block Nvme "NVMe controller registers"
    0x00 CAP u64 ro "Controller Capabilities"
        15:0 MQES "Maximum Queue Entries Supported"
        35:32 DSTRD "Doorbell Stride"
    0x14 CC u32 rw "Controller Configuration"
        0 EN "Enable"
        15:14 SHN "Shutdown Notification"
            1 NORMAL "normal shutdown"
    0x1C CSTS u32 ro "Controller Status"
        4 NSSRO rw1c "NVM Subsystem Reset Occurred"
```

- A register: offset, name, size (`u8`, `u16`, `u32`, `u64`, or the name of a block declared
  above, which is stored inside), then optionally the access and the description; `[N]` after
  the size makes a row (`u32[4]`, `Doorbell[2]`); `reset=0x10` gives the reset value.
- A field: its bits (`hi:lo` as the specifications write them, or one bit), its name, then
  optionally its access (else the register's) and the description.
- Access words: `ro`, `wo`, `rw`, `rw1c` (write 1 to clear), `rw1s` (write 1 to set), `rc`
  (cleared by reading), `rsvd`, `wo1` (write once).
- A value: the number, its name, the description.

## AMD-style C headers

AMD's GPU register headers (MIT licensed) come in pairs: `*_offset.h` with
`#define regGRBM_STATUS 0x0da4` (older ones: `mmGRBM_STATUS`) and
`#define regGRBM_STATUS_BASE_IDX 0`, and `*_sh_mask.h` with
`#define GRBM_STATUS__GUI_ACTIVE__SHIFT 0x1f` and `#define GRBM_STATUS__GUI_ACTIVE_MASK 0x80000000L`.
Give both files: each register with fields becomes its two types (as above), and each register
two constants:

```text
/** GRBM_STATUS: at 0x0DA4 (32-bit words) in segment 0; its byte address is 4 * (segment base + offset). */
export const GRBM_STATUS_OFFSET: integer = 0x0DA4
export const GRBM_STATUS_BASE_IDX: integer = 0
```

The offsets are in 32-bit words from the start of a segment whose base the driver learns at
run time (`BASE_IDX` says which), and the registers are spread over a large space, so there is
no block type for them: `GrbmStatus.at(mmio + 4 * (segment_base + GRBM_STATUS_OFFSET))`.

## An example: firmware

This drives the serial port of ARM's MPS2-AN385 board through the module
made from ARM's `CMSDK_CM3.svd`, built with `-t thumb` and with the C route, and run in QEMU (`qemu-system-arm -M mps2-an385`):

```text
import * as cm from "./cmsdk_cm3.av"

function aevium_putc(c: u8) {
    const u = cm.uart0()
    while (u.state.bits.txbf != 0) { }          // the transmit buffer is full
    u.data = c
}

function main() {
    const u = cm.uart0()
    u.bauddiv = 16
    u.ctrl.bits.txen = cm.UART0_CTRL_TXEN_ENABLE
    print("regs: UART0 driven through the generated module")
}
```

## Limits

- The module's bitfields are numbers, and a field's enumerated values are constants: no `enum`
  types are generated. (A bitfield you write yourself can have an
  [enum type](low-level.md#bitfields).)
- Fields that overlap another field, or a register that overlaps the one before it without
  starting at the same offset, are left out with a comment.
- A row of registers whose elements are further apart than they are large becomes one member per
  element (`ch0`, `ch1`, ...), because an `inline` array has no stride of its own.
- Register sizes other than 8, 16, 32 and 64 bits are refused.
- Plain-number registers must be given in a literal of the block type (only `inline` members
  may be left out); for registers, use the block function (`Type.at(address)`) instead.
