# mpc8xx

Start-up values of the PowerPC communications controller on the L2 board: the values the L2 reset code and its second stage write to the machine state register, the clock and reset registers, the serial-management channel parameter page and the PCI bridge. Register offsets are from the internal memory map base. The register and field names are the public Linux headers'; the firmware's own reading of each field was not decoded, so the layouts of the clock registers and the bridge are not given. A value is established when the image writes it as stated.

Source: IRIX 6.5.30 l2.bin (L2 1.44.0) reset code; register names from the public Linux 8xx_immap.h.

The values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

Also looked up as: MPC860, MPC860T, PowerQUICC, MPC8xx, SIU, CPM, IMMR, SIUMCR, SYPCR, SWSR, PLPRCR, SCCR, TBSCR, BRGC, UPM, MAMR, MCR, MPTPR.

Grades: a value the firmware writes is a software expectation (the repository grades it established in registers.toml). A field decode comes from the Freescale MPC860 PowerQUICC Family User's Manual (MPC860UM, Rev. 3, 07/2004), which covers the whole MPC860 family, so the decode is inferred for this board until the part is identified. Reset defaults are the manual's, also inferred. The manual was read from the publisher's copy (it is not in the document library), and section numbers below are the manual's.

## Reset values

The manual's reset state for the registers the firmware relies on or leaves alone (inferred; HRESET is a hard reset, SRESET a soft one):

| Register | Reset state | Affected by |
|---|---|---|
| SYPCR (+0x004) | `SWTC=0xffff`, `BMT=0xff`, `BME=0`, `SWF=0`, `SWE=1`, `SWRI=1`, `SWP=1`, so `0xffffff07` | HRESET, not SRESET |
| SWSR (+0x00e) | write-only service register; the two-write sequence `0x556c` then `0xaa39` reloads the counter | n/a |
| SIPEND, SIMASK (+0x010, +0x014) | zero | HRESET and SRESET |
| SIEL (+0x018) | zero (level-sensitive, no wake-up) | HRESET, not SRESET |
| SIUMCR (+0x000) | `EARB`, `DBGC` and `DBPC` from the hard reset configuration word, the other defined fields zero | HRESET, not SRESET |
| SCCR (+0x280) | `COM` cleared, `CRQEN` and `PRQEN` zero, `TBS` zero at power-on, `RTDIV` and `RTSEL` from the mode pins at power-on, `DFSYNC`, `DFBRG`, `DFNL`, `DFNH` zero | HRESET, not SRESET |
| PLPRCR (+0x284) | `MF` from the mode pins at power-on, `TEXPS=1`, the other control bits zero | HRESET and SRESET |
| BR0 / OR0 (+0x100 / +0x104) | `PS` from the boot port size, `V` from boot-disable; `OR0` reads as `AM=0`, `BIH=1`, `SCY=15` | HRESET |
| BR1..BR7 (+0x108..), MSTAT, MPTPR | `V` of BR1..BR7 is zero (banks invalid), the other fields undefined; MSTAT zero; MPTPR `PTP` field `0000_001x` | HRESET, not SRESET |
| MDR (+0x17c), MAR (+0x164) | not affected by reset | none |
| BRGC1..4 (+0x9f0..) | zero, so each baud-rate generator is disabled | HRESET |
| TBSCR (+0x200) | zero, so the time base is off until `TBE` is set | HRESET |
| MSR | `ME=0`, `RI=0`, `LE=0`; `IP` from the hard reset configuration word | reset |

Hard reset configuration word: the chip samples it from the data bus while HRESET is low, and the default is all zeros from the internal pull-downs: internal arbitration, `IIP=0` (so `MSR[IP]=1`, exceptions at `0xfff0_0000`), 32-bit boot port, bank 0 valid, `ISB=00` (internal map at `0x00000000`), full-speed bus, big-endian. What the L2 board drives on the data bus during reset is not in any image; see the checklist below.

## Decoded start-up values

The values the reset code writes ([board contract, section 3](../../platforms/l2/board-contract.md#3-reset-and-early-hardware-setup)) read against the manual's layouts (inferred; the write is a software expectation).

| Register | Written | Decode |
|---|---|---|
| IMMR (SPR 0x27e) | `0xfa200000` | `ISB=0xfa20`; the part-number and mask-number bytes are read-only, so the write sets only the base |
| SIUMCR | `0x707a0900` | `EARB=0` (internal arbitration), `EARP=7`, `DSHW=0`, `DBGC=3`, `DBPC=3`, `FRC=1` (the FRZ/IRQ6 pin is IRQ6), `DLK=0`, `OPAR=PNCS=DPC=MPRE=0` (the DP and RSV/CR pins are the IRQ2 to IRQ6 inputs, no parity), `MLRC=2` (KR/RETRY pin function), `AEME=0`, `SEME=1` (a TS not driven by the chip is seen as an external master), `BSC=GB5E=B2DD=B3DD=0` |
| SCCR | `0x62000000` | `COM=3` (CLKOUT held high, disabled), `TBS=1` (time base from GCLK2 divided by 16), `RTDIV=0`, `RTSEL=0` (crystal oscillator for the real-time clock and periodic timer), `CRQEN=PRQEN=0`, `EBDF=0` (full-speed bus), `DFSYNC=DFBRG=0` and `DFNH=0` (divide by 1), `DFNL=0` (divide by 2, used only in low-power mode) |
| PLPRCR | `0x00005040` | `MF=0` (multiplication factor 1), `SPLSS=0`, `TEXPS=1`, `TMIST=1` (both clear on a write of one), `CSRC=0` (the high-frequency divider drives the system clock), `LPM=0`, `CSR=0`; bit 25, which the manual says should be cleared, is written as one |
| TBSCR | `0x00c3` | `TBIRQ=0`, `REFA=REFB=1` (write-one-to-clear), `REFAE=REFBE=0`, `TBF=1` (the freeze signal stops the time base), `TBE=1` (time base on) |
| Key registers | `0x55ccaa33` | the manual's unlock value; any other value written to a key register locks the register it guards |
| MPTPR / MAMR | `0x0200` / `0x18804000` | `PTP=0x02` (divide by 32); `PTA=24`, `PTAE=1`, `AMA=0`, `DSA=0`, `G0CLA=2` (address line A10), `GPLA4DIS=0`, `RLFA=WLFA=TLFA=0` (a loop count of 16) |
| MCR | `0x8000202d`, `0x80002030` (eight times), `0x80002013` | `OP=2` (run the pattern), `UM=0` (UPM A), `MB=1` (bank 1, the DRAM bank), `MCLF=0` (loop 16 times), `MAD=0x2d`, `0x30`, `0x13`; the preceding word-by-word load uses `OP=0` (write) with `MAD` as the index |
| BRGC1 | `0x10000` | `EN=1`, `EXTC=0` (internal clock), `ATB=0`, `CD=0`, `DIV16=0` |

The memory banks, with fields from the manual's BR and OR layouts (`PS` 0 is 32 bit, 1 is 8 bit, 2 is 16 bit; `MS` 0 is the general-purpose chip-select machine, 2 is UPM A; every `V` is 1, `PARE`, `WP`, `AT` and `ATM` are 0):

| Bank | Base, size | Port | Machine | Other decoded OR fields | Contents |
|---|---|---|---|---|---|
| 0 | `0xfe000000`, 8 MiB | 32 bit | GPCM | `CSNT=1`, `BIH=1`, `SCY=4` | flash holding the images |
| 1 | `0x00000000`, 16 MiB | 32 bit | UPM A | `SAM=0`, `G5LS=0` | DRAM |
| 2 | `0x10000000`, 128 KiB | 16 bit | GPCM | `CSNT=1`, `BIH=1`, `SCY=3`, `SETA=1` (the peripheral supplies transfer acknowledge) | LCD controller |
| 3 | unused | n/a | n/a | `V=0` | none |
| 4 | `0xfa100000`, 128 KiB | 8 bit | GPCM | `CSNT=1`, `BIH=1`, `SCY=3` | byte-wide peripheral |
| 5 | `0x80000000`, address mask `0xa0000000` | 32 bit | GPCM | `SETA=1` | PCI memory window |
| 6 | `0xfa210000`, 64 KiB | 32 bit | GPCM | `BIH=1`, `SETA=1` | PCI bridge registers |
| 7 | `0xfc000000`, 8 MiB | 8 bit | GPCM | `CSNT=1`, `BIH=1`, `SCY=3` | not identified |

The low bit `0x8` of OR5 that the board contract left open is `SETA` (the external device acknowledges the cycle), the same bit as in OR2 and OR6; that settles the meaning, not why the mask leaves bit 30 free.

## Bring-up sequence

The order the firmware uses is in [the board contract](../../platforms/l2/board-contract.md#3-reset-and-early-hardware-setup): IMMR, SIUMCR, clock registers, time-base and real-time-clock keys, memory controller (UPM load, then bank 1 through the run commands), chip selects, vector copy, the byte-wide device. It agrees with the manual's constraints (inferred): BR0 is written before OR0, which the manual requires because the base reset value is undefined, and the key registers are opened before TBSCR is written. The reset code writes `MSR=0x00001002` (`ME` and `RI` set, `IP` clear, translation off), so exceptions go to `0x00000100` in the RAM copy of the stubs.

## Interrupts

Inferred from the manual's SIU chapter: IRQ0 is non-maskable and takes the system-reset vector; the other fifteen sources (IRQ1 to IRQ7 and internal levels 0 to 7 from the communications processor) share the external interrupt. `SIPEND`, `SIMASK` and `SIEL` have the same interleaved layout (IRQ0, LVL0, IRQ1, LVL1 and so on); `SIVEC` returns the highest-priority pending number times four in its top byte, which the kernel reads shifted right by 26 ([register index](../../platforms/l2/board-contract.md#6a-on-chip-register-index-by-absolute-address)). The firmware's SIUMCR makes IRQ2 to IRQ6 available as pins. In the SIU numbering IRQ4 is number 8 and IRQ5 is number 10, which are the two numbers the kernel requests for the USB controllers, if that reading of the numbers is right; the wiring of those pins is not settled (board contract U21). The software watchdog on expiry gives a hard reset while `SWRI=1`, the reset state. Which interrupt each device requests, and the CPM's own interrupt mask, are not decoded.

## Buffer descriptors and DMA

Writes seen in the image: stage A and the wrapper drive SCC2 with one-byte buffers, parameter RAM at IMMR+`0x3d00`, descriptor bases `0x800` and `0x808`, `MRBLR=1` ([board contract, serial section](../../platforms/l2/board-contract.md#a-serial-console-and-the-operator-ports-on-chip-cpm-serial-controllers)). Per the manual (inferred) every serial-channel descriptor is eight bytes in dual-port RAM: a status and control halfword, a data-length halfword and a 32-bit buffer pointer (the receive pointer must be even); the status bits differ by protocol. The SDMA configuration register at +0x030 resets to zero; the kernel and boot code write it, with the value one in the 6.5.30 kernel (the register index), which in the manual's layout is `RAID=1`, the receive-side arbitration priority the manual recommends. A decode of every other descriptor and parameter page the L2 uses (the SMC, the Ethernet controller and the I2C controller) is not on this page.

## Byte order and access widths

The reset code writes `MSR=0x00001002`, so `LE=0` and the core runs big-endian (the write is a software expectation; the manual's `MSR[LE]` is bit 31). The hard reset configuration word's `CLES` bit defaults to zero. On-chip registers are big-endian 16- or 32-bit halves: for example SYPCR is a halfword at +0x004 and a halfword at +0x006, and the firmware writes it as one word. The memory banks have the port sizes in the bank table; the byte-wide device at bank 4 is accessed in bytes. PCI configuration through the bridge uses an address and a data register at +0x500 and +0x504 of bank 6; the byte order of the bridge's own registers and the PCI side is not known (board contract section 7, device C).

## Error behaviour

All from the manual (inferred) except where noted. The bus monitor ends a cycle that gets no acknowledge within `BMT` times eight system clocks (at most 2,040) by asserting a transfer error, but only while `BME=1`; at reset `BME=0`, so the monitor does not end an unacknowledged cycle. The firmware's failure path writes SYPCR `0xffffff80` (established): `BME=1`, maximum monitor time, watchdog disabled, then prints `BOOT FAILED`. SYPCR can be written once after a hard reset. TESR (+0x020) records which data or instruction access ended in a transfer error or monitor time-out, cleared by writing ones. MSTAT (+0x178) records parity and write-protect errors per bank, and a bank with `V=0` that is accessed can end in a bus-monitor time-out. A write to a locked key-guarded register takes a machine check (a time-base write takes a software-emulation exception). A software-watchdog expiry gives a hard reset when `SWRI=1`, a non-maskable interrupt when `SWRI=0`.

## Timing and ordering

- The watchdog counter counts the system clock divided by 2,048 when `SWP=1`; at the reset count `0xffff` and 50 MHz that is about 2.7 seconds between services (inferred; the 50 MHz is the figure in the firmware's board-information block, see the board contract, section 2). The service is two halfword writes to SWSR, `0x556c` then `0xaa39`, any number of instructions apart; any other value restarts the sequence.
- The periodic timer period for bank 1 is `PTA x PTP x NCS / clock`: 24 x 32 x 1 / 50 MHz = 15.36 microseconds, just under the 15.625 microseconds that a 4096-row, 64 ms DRAM needs (inferred; this agrees with the 50 MHz figure and `DFBRG=0`).
- The time base runs at GCLK2 divided by 16, 3.125 MHz at 50 MHz, a 320 ns tick (inferred, and only as good as the 50 MHz figure). That is the tick length board contract U2 asks about; how the firmware's delay routine uses it was not re-read here.
- With `MF=0` (multiplier 1) and every divider at 1, the system clock equals the oscillator input, so a 50 MHz system clock would mean a 50 MHz input (inferred; the crystal is not named in any image).
- BRGC1 `0x10000` gives the baud-rate generator output at the full input clock, so the console rate depends on the SCC's oversampling setting, not read here (board contract U9b).

## Revision differences

The manual covers the MPC860 family: MPC860P, DE, DT, DP, EN, SR and T, differing in cache size, number of Ethernet and serial channels and the presence of a 10/100 Ethernet controller (the manual's overview table lists it for the P, DT, DP and T). The L2 kernel carries a fast-Ethernet driver, so the part is one of those with the 10/100 controller (inferred). The board contract's statement that only the T variants have it is too narrow by this table. No part marking, product-summary part number or mask number is in any image: the part-number and mask-number bytes of IMMR are readable by `mfspr` and would settle it, but no shipped code is known to read them. Hardware stepping errata are not covered here.

## Errata and driver workarounds

Unknown: the fitted stepping is not identified, so no mask-set errata sheet was matched to it; would be settled by the mask number from an IMMR read on a board or a part marking, then that stepping's published errata. The only workaround visible in the firmware is the kernel's handling of the watchdog: it tests `SWE` in the register the firmware left, services SWSR with the two keys, and ors in `0xffff0003` ([board contract, timers](../../platforms/l2/board-contract.md#g-real-time-clock-watchdog-and-timers)).

## Board wiring

The chip-select map is the bank table above; the devices behind each bank are in [the board contract's devices section](../../platforms/l2/board-contract.md#7-devices). The pin multiplexing the firmware selects: IRQ2 to IRQ6 as interrupt inputs, FRZ/IRQ6 as IRQ6, KR/RETRY as a bus function, and the development-port pins, `DBGC` 3 and `DBPC` 3, as the debug signals the manual gives for those codes (inferred). The serial controllers' pin selection (port A to C writes) is not decoded (board contract U9, U11). CLKOUT is disabled by `COM=3`.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers) |
| reset values | [Reset values](#reset-values) |
| bring-up sequence | [Bring-up sequence](#bring-up-sequence) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [Buffer descriptors and DMA](#buffer-descriptors-and-dma) |
| byte order | [Byte order and access widths](#byte-order-and-access-widths) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Decoded start-up values](#decoded-start-up-values) |
| pixel formats and arithmetic | Not applicable: the communications controller has no pixel path; the LCD controller is a separate device on bank 2 |
| algorithms | [Timing and ordering](#timing-and-ordering) |
| errata and driver workarounds | Unknown: the stepping fitted to the board and its errata; would be settled by the IMMR part and mask number from a running board or a part marking, then that stepping's published errata |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Used by

- [L2 board contract: the core, the memory map and the devices the shipped firmware expects](../../platforms/l2/board-contract.md)
- [L2 image: container, kernel and root file system](../../software/firmware/l2/image-layout.md)
- [L2: what the user-space programs need from the kernel and the board](../../software/firmware/l2/kernel-interface.md)
