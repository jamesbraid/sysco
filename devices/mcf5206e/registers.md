<!-- generated from devices/mcf5206e/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 1b74e3e3fc55ae415a6029aaeeaf5a95adb6d478e4241869aa4ae3d72a02dbfd -->

# on-chip registers of the ColdFire MCF5206e as the L1 firmware uses them

On-chip registers of the ColdFire MCF5206e that the L1 firmware uses. Offsets are from the
module base register and are given as constants; the registers are not modelled as a register
block. Only registers the L1 firmware touches are listed. Widths marked inferred follow the chip
manual's layout because the firmware access size was not separately read. No image states a reset
value; the reset values are the manual's, inferred. Established means the firmware writes or tests the
register as stated; inferred means the layout is the public manual's and was not re-read in an
image.

Unit `mcf5206e`, macro prefix `SIM`.
Default source: IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `CSMR0` | 32 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `CSMR2` | 32 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `MADR` | 8 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, register diagrams |
| `MBCR` | 8 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |
| `MBDR` | 8 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, section 13.5.5 |
| `MBSR` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `MFDR` | 8 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), table 13-2; errata MCF5206EUMAD rev. 3, section 13.5.2 |
| `PADAT` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `PAR` | 16 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `RSR` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |
| `SYPCR` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |

### Word `CSMR0`

The firmware sizes the CS0 flash by writing the mask for 2 MB, then rewrites it
for 1 MB when the two halves of the window read back the same.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:16 | `bam` | established | size_1mb=15, size_2mb=31 | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

### Word `CSMR2`

Chip-select 1 (battery-backed RAM and clock, 8-bit) and chip-select 2 (external RAM,
16-bit) values the board set-up writes. The RAM mask is cut from 512 KB to 128 KB when
the firmware's alias probe fails. The port-size decode of each control value is the
manual's and was not re-read in an image.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:16 | `bam` | established | size_128kb=1, size_512kb=7 | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

### Word `MADR`

M-Bus address register: the module's own seven-bit slave address, in bits 7 to 1. Bit 0 is
reserved. Reset value 0x00. Not the calling byte a master sends. Layout from the manual; the
firmware's own use is not re-read here.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:1 | `adr` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, register diagrams |  |

### Word `MBCR`

M-Bus control register, reset value 0x00. MEN holds the module in reset while clear.
RSTA is write-one and always reads zero. Bits 1 and 0 are reserved. Other control bits have no
effect while MEN is clear.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `men` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |  |
| 6 | `mien` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |  |
| 5 | `msta` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |  |
| 4 | `mtx` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |  |
| 3 | `txak` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 |  |
| 2 | `rsta` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, sections 13.3 to 13.5 | write one for repeated START; reads zero |

### Word `MBDR`

M-Bus data register, reset value 0x00. A write starts the next transmit byte, most
significant bit first. A read in receive mode returns the received byte and starts receipt of the
next one.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:0 | `data` | inferred |  | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), chapter 13, section 13.5.5 |  |

### Word `MBSR`

M-Bus module. The offsets are the manual's, as the firmware adds them to the module base.
Reset value 0x81 (MCF and RXAK set). Software writes clear only MAL and MIF, by writing zero;
the other bits report hardware state.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `mcf` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | byte transfer complete; clears during a transfer, sets on the ninth clock |
| 6 | `maas` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | addressed as slave; an MBCR write clears it |
| 5 | `bus_busy` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 4 | `mal` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | arbitration lost; software clears it by writing zero |
| 2 | `srw` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | slave-mode direction of the completed address match |
| 1 | `mif` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | interrupt flag; software clears it by writing zero |
| 0 | `rxak` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | received acknowledge; one means NACK |

### Word `MFDR`

M-Bus frequency divider register, reset value 0x00. MBC5 to MBC0 select a divider
from the manual's table 13-2. The table value is a divider, not a bit rate. The errata says the
SCL frequency is the CPU frequency divided by the selected divider, and that the selection must
keep the M-Bus below 100 kHz. The rate in hertz is unknown until the controller clock is known.
Bits 7 and 6 are reserved; their readback is unknown.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5:0 | `mbc` | inferred | divide_28=0, divide_68=7, divide_480=19, divide_20=32, divide_2048=63 | MCF5206e User's Manual MCF5206EUM rev. 1 (1998), table 13-2; errata MCF5206EUMAD rev. 3, section 13.5.2 | selector into the manual's divider table, not the divider itself |

### Word `PADAT`

Parallel port: direction and data, used as the scan-chain interface.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `tdi` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 6 | `tck` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 5 | `tms` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 4 | `trst` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 3 | `psi` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 0 | `tdo` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

### Word `PAR`

Pin assignment: bit 7 is pulsed by the timer set-up, bits 5:4 are cleared by the scan set-up.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `timer_pulse` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| 5:4 | `scan_sel` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

### Word `RSR`

Reset status: one bit is tested at start-up to record the reset cause.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5 | `cause5` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

### Word `SYPCR`

Software watchdog control: write-once, armed once by the firmware.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `swe` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `CS0_START_CSAR` | 0xffe0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS0_START_CSCR` | 0x1183 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS1_START_CSAR` | 0x2000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS1_START_CSCR` | 0x1143 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS1_START_CSMR` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS2_START_CSAR` | 0x3000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS2_START_CSCR` | 0x983 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS3_START_CSAR` | 0x4000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS3_START_CSCR` | 0x953 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS3_START_CSMR` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS4_START_CSAR` | 0x5000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS4_START_CSCR` | 0x95f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `CS4_START_CSMR` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `DMCR_START_VALUE` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR10_START_VALUE` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR11_RESET_VALUE` | 0x80 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1, register summary (ICR11 at MBAR+0x1e, reset $80) and section 8.3.2.3 (autovector bit forced to one for the M-Bus) | hardware reset from the manual's chapter 8; autovector bit forced to one |
| `ICR11_START_VALUE` | 0x99 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR12_START_VALUE` | 0x1a | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR13_START_VALUE` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | cleared, UART 2 unused |
| `ICR14_START_VALUE` | 0x9 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR15_START_VALUE` | 0xa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR1_START_VALUE` | 0x84 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR2_START_VALUE` | 0x88 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR3_START_VALUE` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR4_START_VALUE` | 0x90 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR5_START_VALUE` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR6_START_VALUE` | 0x98 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR7_START_VALUE` | 0x9c | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR8_START_VALUE` | 0x1d | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `ICR9_START_VALUE` | 0x94 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `IMR_START_VALUE` | 0xfffe | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `MBSR_RESET_VALUE` | 0x81 | inferred | MCF5206e User's Manual MCF5206EUM rev. 1, section 13.5.4 and the MBSR register diagram, p. 13-9 (MCF and RXAK set at reset) | hardware reset from the manual's register diagram |
| `MFDR_INIT` | 0x13 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | written at bring-up, 100 kHz at the inferred 48 MHz clock |
| `OFFSET_CSAR0` | 0x64 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSAR1` | 0x70 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSAR2` | 0x7c | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSAR3` | 0x88 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSAR4` | 0x94 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSAR5` | 0xa0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR0` | 0x6e | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR1` | 0x7a | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR2` | 0x86 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR3` | 0x92 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR4` | 0x9e | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSCR5` | 0xaa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_CSMR0` | 0x68 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_CSMR1` | 0x74 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_CSMR2` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_CSMR3` | 0x8c | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_CSMR4` | 0x98 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_CSMR5` | 0xa4 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw32 |
| `OFFSET_DMCR` | 0xc6 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_ICR1` | 0x14 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR10` | 0x1d | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR11` | 0x1e | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR12` | 0x1f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR13` | 0x20 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR14` | 0x21 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR15` | 0x22 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR2` | 0x15 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR3` | 0x16 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR4` | 0x17 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR5` | 0x18 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR6` | 0x19 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR7` | 0x1a | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR8` | 0x1b | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_ICR9` | 0x1c | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_IMR` | 0x36 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_MADR` | 0x1e0 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_MBCR` | 0x1e8 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_MBDR` | 0x1f0 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_MBSR` | 0x1ec | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_MFDR` | 0x1e4 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_PADAT` | 0x1c9 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_PADDR` | 0x1c5 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_PAR` | 0xca | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_RSR` | 0x40 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_SIMR` | 0x3 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_SWIVR` | 0x42 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_SWSR` | 0x43 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | w8 |
| `OFFSET_SYPCR` | 0x41 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw8 |
| `OFFSET_TMR1` | 0x100 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_TMR2` | 0x120 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_TMR_AUX_A` | 0x1b8 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | w8 |
| `OFFSET_TMR_AUX_B` | 0x1bc | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | w8 |
| `OFFSET_TRR1` | 0x104 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_TRR2` | 0x124 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | rw16 |
| `OFFSET_UART1` | 0x140 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `PADDR_SCAN_SETUP` | 0xfe | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `SIMR_START_VALUE` | 0xc0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `SWSR_SERVICE_FIRST` | 0x55 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `SWSR_SERVICE_SECOND` | 0xaa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `TMR1_INIT` | 0x1d | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | value written; field meaning inferred from the manual |
| `TMR2_INIT` | 0x2b | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | value written; field meaning inferred |
| `TRR1_TICK_REFERENCE` | 0x752f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | written to the timer 1 reference |
| `TRR2_REFERENCE` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred |  |
| `UART1_VECTOR` | 0x42 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred | argument to the UART 1 open, not a register offset |

## Test vectors

A vector is a value recorded from a source. An example only shows the layout.

| Target | Value | Kind | Decoded |
|---|---|---|---|
| `CSMR0` | 0xf0000 | vector | bam=15 |
| `CSMR0` | 0x1f0000 | vector | bam=31 |
| `CSMR2` | 0x10000 | vector | bam=1 |
| `CSMR2` | 0x70000 | vector | bam=7 |
| `MADR` | 0x58 | vector | adr=44 |
| `MBCR` | 0xf0 | vector | men=1, mien=1, msta=1, mtx=1, txak=0, rsta=0 |
| `MBSR` | 0x81 | vector | mcf=1, rxak=1 |
| `MFDR` | 0x13 | vector | mbc=19 |
| `SYPCR` | 0xfe | vector | swe=1 |
