# mcf5206e

On-chip registers of the ColdFire MCF5206e that the L1 firmware uses. Offsets are from the module base register and are given as constants; the registers are not modelled as a register block. Only registers the L1 firmware touches are listed. Widths marked inferred follow the chip manual's layout because the firmware access size was not separately read. The reset values are not stated by any image, so they are unknown. Established means the firmware writes or tests the register as stated; inferred means the layout is the public manual's and was not re-read in an image.

Source: IRIX 6.5.30 l1.bin (L1 1.44.0) start-up code; MCF5206e manual layouts where graded inferred.

The values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

Also looked up as: the ColdFire SIM and peripherals, the MCF5206 or 5206E, MBAR, the "system integration module",
the chip's M-Bus (I2C) module, the on-chip UARTs, timers and parallel port, the chip-select and DRAM controller.

Grades on this page follow the rule in the generic [M-Bus page](mbus.md): a fact read only from the MCF5206e
User's Manual (MCF5206EUM rev. 1, 1998) or its errata (MCF5206EUMAD rev. 3, 2001) is inferred, because no shipped
image states it; a value the L1 image writes is a software expectation (the image writes it), as the constants in [registers.md](registers.md)
say. Page numbers below are the manual's printed ones. The M-Bus module has its own page; this page covers the
rest of the chip as far as the L1 image touches it.

## Reset values

Manual register tables (chapter 8 table 8-2, chapter 9 table 9-4, chapter 10 table 10-1, chapter 11 table 11-10,
chapter 12 and 14 register diagrams), inferred. The module base register is written by software and has no
reset value but a cleared valid bit; every other register below is reached through it.

| Register | Reset |
|---|---|
| MBAR (via `movec` `0xc0f`, write-only) | valid bit clear, the rest uninitialised; no internal register answers until it is written |
| SIMR `+0x03` | `0xc0` |
| ICR1 to ICR7 `+0x14` to `+0x1a` | `0x04`, `0x08`, `0x0c`, `0x10`, `0x14`, `0x18`, `0x1c` (levels 1 to 7) |
| ICR8 (watchdog) | `0x1c` |
| ICR9, ICR10, ICR11 (timer 1, timer 2, M-Bus) | `0x80` each (autovector set, level and priority zero) |
| ICR12 to ICR15 (UART 1, UART 2, DMA 0, DMA 1) | `0x00` |
| IMR `+0x36` | all unreserved bits set (reads `0x3ffe`; bits 15 and 14 always read zero, per the errata) |
| IPR `+0x3a` | `0x0000` |
| RSR `+0x40` | `0x80` after an external hard reset, `0x20` after a watchdog reset |
| SYPCR `+0x41` | `0x00`: watchdog and bus monitor disabled; written once only |
| SWIVR `+0x42` | `0x0f` |
| PAR `+0xca` | `0x0000` (all bits cleared, 16-bit per the errata) |
| CSAR0, CSMR0 | `0x0000`, `0x00000000`; CSCR0 reset from the IRQ7, IRQ4 and IRQ1 pins (acknowledge mode and port size) |
| CSAR1 to CSAR7, CSMR1 to CSMR7, CSCR1 to CSCR7 | uninitialised, except the CSCR burst, address-set-up, hold and read/write-only bits are zero |
| PPDDR `+0x1c5`, PPDAT `+0x1c9` | `0x00` |
| DCRR, DCTR (DRAM) | `0x0000` after a master reset, uninitialised after a normal reset; DCCR0 and DCCR1 `0x00` |
| TMR (timer mode, both timers) | `0x0000`, cleared by reset |
| UART mode registers | UMR1 `0x00`; the mode pointer returns to UMR1 on reset |
| M-Bus | MADR, MFDR, MBCR, MBDR `0x00`; MBSR `0x81` ([M-Bus page](mbus.md#registers)) |

Software that reads before writing: the L1 loader reads the reset status byte at `0x10000040` before MBAR is
written (software expectation); the manual says no internal register answers then, so on silicon that read is an external
cycle ([board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#watchdog-reset-cause-and-restart)).
A read after firmware start-up is not a reset value. Unknown: the other registers' values after a normal reset
that the manual marks uninitialised; would be settled by a capture straight from reset on real hardware, which no
image or document here supplies.

## Bring-up sequence

A software expectation from the L1 image; the full ordered list with addresses is
[board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#reset-entry-and-early-initialisation-order).
In order: write RAMBAR (`0x30100001`, 8 KB of SRAM), set the stack and status register, write MBAR `0x10000001`
(base `0x10000000`, valid), then set up the board: SIMR `0xc0`, IMR `0xfffe` (every source masked), the
fifteen interrupt control registers to the values in [registers.md](registers.md#constants), PAR `0x0071`
(encoded interrupt levels on), the chip selects, the parallel port direction cleared; copy the vectors; invalidate
and enable the instruction cache; start the kernel. Later: the timer routine, the software watchdog (SYPCR `0xfe`,
serviced `0x55` then `0xaa`), the UART openers and the scan-chain interface. The manual asks for all interrupt
control registers to be programmed before IMR is touched (chapter 8, note on table 8-3); the image does so.

## Interrupts

Chapter 8, inferred unless the image writes it:

- Each interrupt source has an ICR: AVEC in bit 7, level in bits 4 to 2, priority in bits 1 and 0. A nonzero level
  requests an interrupt, level 7 is highest, level 0 requests none. Every source needs a unique level and
  priority pair; non-unique pairs give unpredictable results. The ICRs have no valid pair out of reset, so all must
  be programmed first. For the timers and M-Bus the AVEC bit is reserved and always one, so the SIM supplies
  vector 24 plus the level; for the watchdog it is zero and `SWIVR` supplies the vector.
- The pending bit in IPR sets one clock after an internal request and clears when the request clears or the
  acknowledge ends. IPR shows requests whether or not they are masked. The mask is IMR (one masks).
- The core samples level 7 on an edge. Per the errata (section 8.2.5.1), a `move to SR` or `rte` that loads mask
  level 7 can make the core miss a level-7 request that arrives in a very small window; loading 6 avoids it. The
  L1 image installs no level-7 handler: the watchdog is set to reset, not interrupt (software expectation, board note below).
- The SIM generates spurious-interrupt vector 24 if an external device answers an interrupt acknowledge with a
  transfer error, or if no interrupt is pending at the level being acknowledged (section 8.2.3).
- The generic M-Bus routing, ICR11, IMR bit 11 and IPR bit 11, is in
  [mbus.md](mbus.md#interrupt-routing-through-the-sim). An ICR11 write of `0x0c` reads back `0x8c` because AVEC is
  forced; with level 3 set and the mask clear the M-Bus beats a separately programmed lower-level input and the
  acknowledge returns autovector 27 (the manual's arithmetic, inferred).
- What the L1 programs and which devices it expects at which levels:
  [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#interrupts-established-for-the-writes-inferred-where-noted).

## DMA channels

The chip has two DMA channels, with no descriptor or chaining mechanism: each channel is programmed through a fixed register set and moves one block (MCF5206EUM rev 1, chapter 7, inferred). Per channel, MBAR-relative: source address (+0x200, channel 1 at +0x240), destination address (+0x204), control (+0x208), byte count (+0x20c), status (+0x210) and interrupt vector (+0x214). The source address holds the address in single-address mode and the destination address is used only for dual-address transfers. The byte count is a 16-bit remaining-bytes counter; a count or address not divisible by the transfer size sets the configuration-error bit in the status register and the transfer does not run. The status register reports configuration error, bus error on source, bus error on destination, request, busy and done; a bus error halts the transfer, and writing one to the done bit clears the status bits and the interrupt. Writes to the control registers during a transfer are not blocked. Transfers are 8, 16, 32 or 128 bits through a 16-byte buffer, with independent source and destination widths. The DMA request pins are multiplexed with the Timer 0 pins (see Revision differences).

The L1 image never accesses these registers, and no source of a DMA request exists on the board as far as the image shows, so no DMA behaviour is exercised (inferred from the absence of accesses; the board-side request wiring is not documented). The M-Bus has no DMA request ([M-Bus page](mbus.md#no-dma-request)).

## Byte order and access widths

- The core is big-endian: the most significant byte of an operand is at the lowest address (manual section 6.5,
  operand ordering; inferred). The L1 image's vector table, instruction stream and data tables read big-endian
  (software expectation, [image layout](../../software/firmware/l1/image-layout.md)).
- Register widths are 8, 16 or 32 bits per register, and the image uses the width its constant gives in
  [registers.md](registers.md#constants) (`rw8`, `rw16`, `rw32`). Reserved addresses read zero and ignore writes in
  the SIM, chip-select and parallel-port blocks (manual tables 8-2, 9-4, 10-1). A write to a read-only register is
  ignored, and a read of a write-only register returns zeros. Wider or misaligned access to the 8-bit M-Bus
  registers is unspecified ([M-Bus page](mbus.md#registers)).
- Misaligned operands for ordinary memory are converted by the core to a sequence of aligned accesses; instruction
  words must sit on word boundaries, and an odd prefetch address raises an address error (manual section 6.6).
- The UART block has addresses marked "do not access" whose reads change state (manual table 12-1).

## Error behaviour

- Bus errors: an external cycle ends with a bus error when the transfer-error input is asserted or the bus
  timeout monitor expires; a multi-transfer access aborts without finishing (manual section 6.8). The bus monitor
  covers external cycles, can be disabled with SYPCR bit BME, and cannot be disabled for internal peripheral
  cycles (section 8.2.2). The image enables it with `0xfe` (timing `10`, 256 clocks;
  [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#watchdog-reset-cause-and-restart)).
- Every access that misses MBAR's range, or finds its valid bit clear, goes to the external bus; with CSMR0 still
  zero, CS0 answers every such access until CSMR0 is written (manual sections 8.2.1 and 9.3.2; the image's early
  reset-status read depends on this being read as the boot flash, inferred, see the loader note above).
- An exception taken before the vector table is installed reaches a `halt` in the image (software expectation,
  [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#reset-entry-and-early-initialisation-order)).
- The software watchdog, when enabled with reset-on-timeout, resets the chip and sets RSR bit 5; RSTO is asserted
  at the pin only if PAR bit 7 is set. The image never sets that bit except for the RTS2 pulse, so a watchdog reset
  does not assert RSTO there (software expectation, same note).
- M-Bus errors: arbitration loss and NAK are reported in MBSR ([M-Bus page](mbus.md#status-and-interrupt-request)).

## Timing and ordering

- Software watchdog period (SYPCR SWP and SWT bits, manual table 8-6): 2^9, 2^11, 2^13 or 2^15 system clocks
  unprescaled, or 2^18, 2^20, 2^22 or 2^24 prescaled. The image's `0xfe` selects 2^24 clocks, 0.35 s at the
  inferred 48 MHz clock ([board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#processor-clock-inferred)).
  Service is the byte pair `0x55` then `0xaa` to SWSR, in that order and with nothing between that resets the
  sequence; SYPCR is write-once after reset.
- Bus monitor period: 1024, 512, 256 or 128 system clocks (table 8-7); reset leaves the maximum.
- M-Bus clock: CPU clock divided by the table 13-2 divider ([clock selector](mbus.md#clock-selector)); the L1
  writes selector `0x13` (divide by 480).
- Timer period: clock, divided by 1 or 16, times the prescaler plus one, times the reference count (errata section
  14.5 gives a worked example that uses the reference value itself); the image's timer 1 (reference `0x752f`,
  divide by 16) gives a 100 Hz tick at the inferred 48 MHz if the count is the reference plus one, as the L1 note
  assumes. Unknown: whether the period is the reference or the reference plus one; would be settled by the chip
  manual's timer chapter read with a measured tick.
- Order dependences in the image: interrupt control registers before IMR; MBAR before any other on-chip access; a
  chip select's mask and address before its control register is relied on (see the loader's use of CS0). The
  M-Bus has its own ordering rules in [mbus.md](mbus.md#enable-start-and-stop).
- Unknown: the fitted oscillator (the image never reads a clock; the divisor, tick and baud values agree on 48 MHz);
  would be settled by the board's oscillator marking or a measured tick.

## Revision differences

- The MCF5206e is the enhanced MCF5206: same peripheral set, larger cache and SRAM, DMA, MAC and hardware divide
  added, DMA pins muxed with the Timer 0 pins; pin compatible (manual section 1.1). The L1 image uses the 32-bit
  divides and no MAC ([L1 CPU features](../../software/firmware/l1/cpu-features.md#what-the-image-asks-of-a-core)),
  so it needs the 5206e's divide and not the original part's.
- Manual rev. 1 against the rev. 3 errata (MCF5206EUMAD): the timers are Timer 0 and Timer 1, not 1 and 2 (the
  register names `TMR1` and `TMR2` in [registers.md](registers.md) follow the older manual); the top clock speed is
  40 MHz, not 45; IMR resets with the DMA bits set; PAR is a 16-bit register cleared at reset; MBAR's base-address
  field is bits 31 to 14; the M-Bus divider and slave-mode corrections in [mbus.md](mbus.md); a level-7 interrupt
  can be missed after a `move to SR` or `rte` that loads mask 7; and the UART is the 5307's, with differences to
  watch.
- Unknown: the mask revision of the part fitted on any L1 board; would be settled by a board photograph of the
  chip marking.

## Errata and driver workarounds

Errata that bear on the L1 image (MCF5206EUMAD rev. 3; none confirmed on hardware):

- Level-7 interrupts can be missed (above); the image installs no level-7 handler.
- M-Bus: a general call to address zero is not recognised, and STOP gives a slave no interrupt
  ([M-Bus page](mbus.md#status-and-interrupt-request)).
- The UART baud divisor is the system clock divided by 32 times the rate (section 12.3.1.1 of the errata), split
  across UBG1 and UBG2.
- Reserved IMR bits 15 and 14 (the DMA masks) read zero even after a write. The image changes IMR by read, modify
  and write (the timer routine ANDs it with `0xfdff`), so after its first such change those two bits are written back
  as zero, which unmasks the DMA interrupts. No DMA source exists in the image, so this is harmless (inferred).

Driver workarounds in the image (software expectation, [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md)):
chip-select 0 sized by a mirror test between the two halves of the flash window and chip-select 2 by an alias
probe; a restart through the watchdog with a retained boot record; the register `MBAR+7`, cleared at the end of the
chip-select set-up, names no register in the manual (unknown whether the chip accepts it, see that note's
"Not settled" table).

## Board wiring

What the L1 image shows of the board, all software expectation as register values and inferred as to meaning
([board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md#chip-selects-dram-and-the-memory-map),
[mcf5206e-peripherals.md](../../software/firmware/l1/mcf5206e-peripherals.md)):

- Chip selects: CS0 the boot flash at `0xffe00000` (16-bit, 1 or 2 MB), CS1 `0x20000000` (8-bit), CS2 the RAM at
  `0x30000000` (16-bit, 128 or 512 KB), CS3 and CS5 USB controllers, CS4 and CS5 four-channel UARTs, CS6 and CS7
  given to the write enables. The SRAM is at `0x30100000` and the peripheral block at `0x10000000`.
- External interrupt levels: the quad UART at level 4 (second one level 3), USB slots at levels 2 and 3. Which
  physical pin each device uses is inferred from the software level.
- Parallel port: the scan-chain interface, with TDI on bit 7, TCK 6, TMS 5, TRST 4, PSI 3 and TDO on bit 0
  (software expectation from the firmware's own pin-print routine).
- The shared RTS2 and reset-out pin is pulsed once by the timer routine; what the board connects to it is not in
  any image.
- The M-Bus bus, its devices and pull-ups: [l1/mbus.md](../../software/firmware/l1/mbus.md) and
  [IP45 fitment](../../software/firmware/l1/ip45-mbus-public-fitment.md). Unknown: the clock oscillator and the
  reset circuit; would be settled by a board photograph or schematic of an L1 board.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers the L1 touches](registers.md#constants) and the [M-Bus registers](mbus.md#registers) |
| reset values | [Reset values](#reset-values) |
| bring-up sequence | [Bring-up sequence](#bring-up-sequence) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [DMA channels](#dma-channels) |
| byte order | [Byte order and access widths](#byte-order-and-access-widths) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Bring-up sequence](#bring-up-sequence) |
| pixel formats and arithmetic | Not applicable: the chip handles no pixel data |
| algorithms | [Timing and ordering](#timing-and-ordering) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Used by

- [L1 to Bedrock hand-offs: the ordered events the firmware drives](../../platforms/bricks/l1-bedrock-handoffs.md)
- [L1 notes](../../software/firmware/l1/README.md)
- [Origin 300 L1 1.44.0: what the processor and board must provide](../../software/firmware/l1/board-boot-contract.md)
- [L1 conditional byte-copy and clear paths](../../software/firmware/l1/byte-status-paths.md)
- [Chunked request frames on the processor link (L1 side)](../../software/firmware/l1/chunked-request-frames.md)
- [Console command tables of the ColdFire L1 packages](../../software/firmware/l1/console-command-tables.md)
- [L1 console and log messages](../../software/firmware/l1/console-messages.md)
- [L1 pointer-relative controller write loops](../../software/firmware/l1/controller-write-loops.md)
- [L1 CPU features beyond plain ColdFire](../../software/firmware/l1/cpu-features.md)
- [L1 1.8.0 to 1.16.0 pointer-relative setup callers](../../software/firmware/l1/early-window-callers.md)
- [L1 firmware image layout: the 1.44.0 container, its ColdFire packages, how a controller picks and runs one, and what a C-brick needs](../../software/firmware/l1/image-layout.md)
- [Origin 300 L1 1.44.0: chunked requests, L2 attach and request 0x0ffff00e](../../software/firmware/l1/packet-chunks-and-l2-attach.md)
- [L1 pointer-relative setup and window-call paths](../../software/firmware/l1/window-callers.md)
