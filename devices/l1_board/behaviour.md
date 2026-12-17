# L1 board behaviour: reset state, errors, timing, revisions, consumers and wiring

The answers to the behaviour questions that the [board contract](README.md) leaves implicit: what the board is in at reset, what happens when a part is missing or wrong, what depends on time, how the releases differ, what the guests and host tools require of the L1, and where each signal goes. The register, address, boot-order and per-brick tables stay in the contract; this page points into them. Image, package and grade conventions are those of [section 1 of the contract](README.md#1-scope-sources-grades). Where a fact rests on the MCF5206e manual, the page is the printed one.

**Grades on this page.** *Established (manual)* means a cited manual or data sheet page or a part marking on a photograph states it. *Software expectation* means it was read from the firmware image, the stock node PROM or a public driver: it says what that software does or needs, not what the hardware was measured to do. *Inferred* and *unknown* are as in [the contract](README.md#1-scope-sources-grades). The word *established* in the contract's own tables means the routine was read in full; unless a page is cited it is a software expectation in this sense.

## Reset state

What the hardware is in when the first instruction fetch happens, and what the program relies on. Chip-register reset values the firmware does not depend on are in [the MCF5206e register page](../mcf5206e/registers.md), not here.

| Item | State | Grade | Source |
|---|---|---|---|
| Module base register (`MBAR`) | The valid bit is clear and the other bits are uninitialised, so no on-chip register answers until the program writes it. The loader's byte read at `0x10000040` is therefore an external bus cycle | established (manual) for the valid bit; software expectation for the loader's read | MCF5206e manual p. 8-2 and 8-6 (Table 8-2); [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 5 |
| Chip select 0 | Global: it answers every external address except CPU space and internal peripheral accesses until `CSMR0` is first written. `CSAR0` and `CSMR0` reset to zero; `CSCR0` resets to a value chosen by the `IRQ7`, `IRQ4` and `IRQ1` pin levels at reset (port size and acknowledge) | established (manual) | manual p. 9-8, 9-27 (Table 9-4) |
| Strap levels on `IRQ7`, `IRQ4`, `IRQ1` | The board's levels are not visible to the image. The 16-bit port the program later writes into `CSCR0` makes a 16-bit boot-port strap likely | unknown (inferred 16-bit) | Unknown: strap levels; would be settled by a board schematic or a reset-time measurement |
| Flash byte read by the loader | The byte at flash offset `0x40` is `0xff` in packages 0, 1 and 2, so the loader sees bit 5 (the watchdog-reset bit of the real register) set on every start | software expectation (the bytes), inferred (that the global select decodes the address to the flash) | [contract section 2](README.md#2-boot-vector-loader-and-flash-layout) step 2 and unknown U3 |
| Reset status register (`RSR`, on chip) | `0x80` after a hard reset, `0x20` after a watchdog reset. The loader never sees it; the later reset-cause routine does | established (manual) | manual Table 8-2, p. 8-13 |
| System protection control register (`SYPCR`) | 0: watchdog and bus-timeout monitor both off. Write once after reset | established (manual) | manual p. 8-13 |
| Interrupt mask register (`IMR`) | Unreserved bits reset to one; the manual's Table 8-2 prints `0x3ffe`. Bits 15:14 (the two DMA sources) always read back as 0 whatever was written | established (manual) | manual p. 8-11, 8-6; errata rev. 3 item for 8.3.2.4 (p. 8-12) |
| Pin assignment register (`PAR`) | 0, all bits clear; the board set-up then writes `0x0071` | established (manual) | manual p. 8-16; errata rev. 3 item for 8.3.2.10 |
| Parallel-port direction and data (`PADDR`, `PADAT`) | 0 | established (manual) | manual p. 10-2 |
| On-chip SRAM | Contents undefined at power-on. The retained record (marker `0xa1b2c3d4` at `0x30101990`) is rebuilt when the marker is absent and survives a watchdog reset | software expectation | [contract section 2](README.md#2-boot-vector-loader-and-flash-layout) |
| Expander output pins | Not known before the firmware's first write. The photographed C-brick carries Philips 8574T parts (marking, see [fitted parts](#fitted-parts-on-a-photographed-c-brick)), but no PCF8574 data sheet is held. The power-on output state is expected to be all high (the public Linux driver for this part family says writing a one matches its reset state), and an input pin that nothing drives is expected to read high through the part's weak pull-up. The values the firmware applies at cold start are the "Applied" column of the [C-brick](README.md#81-c-brick-letter-c-descriptor-initialiser-0xffe45504-registration-0xffe453f8), [I-brick](README.md#82-i-brick-letter-i-shared-initialiser-0xffe4676c-for--i-n-p-x-y-registration-0xffe46028-i-branch-at-0xffe4606a) and [R-brick](README.md#83-r-brick-letter-r-initialiser-0xffe4a330-registration-0xffe4a234) tables; after an L1-only restart the firmware skips the re-application when the brick looks consistent (section 3 of [power-up-reads-restart-and-polling.md](../../software/firmware/l1/power-up-reads-restart-and-polling.md); [README section 8.1](README.md#8-the-m-bus-and-its-devices)), which assumes the latches keep their state, and an Origin 350 kept running through an L1 reboot (observed) | software expectation (all-high power-on state; latches survive an L1-only restart); unknown (whether the fitted part has a reset input that clears them) | Unknown: whether a latch survives a controller reset on the fitted part; would be settled by the Philips PCF8574 data sheet (not held) and the board schematic, for the reset pin and the pull-ups |
| NVRAM and clock | A header or record that fails its checksum is rebuilt (section 7 of the contract). A dead or blank clock chip boots to a date of 2106-02-07 06:28:15 and logs "nvram checksum error - initializing core data." The date comes from owner captures of other L1 boards and the text from the image | software expectation (the text and the rebuild), inferred for these bricks (the date comes from owner captures of other L1 boards) | [contract section 7](README.md#7-nvram-log-ring-and-clock-cs1) |

The 48 MHz clock is the firmware's own constant (software expectation). A 48.0000 MHz oscillator is fitted beside the processor on the photographed C-brick, which agrees with it ([fitted parts](#fitted-parts-on-a-photographed-c-brick); U1 in [contract section 12](README.md#12-unknowns-and-the-software-test-that-settles-each)).

## Byte order and access widths

- The processor is big-endian. Every multi-byte value the firmware stores or checks is a big-endian word: the vector table, the 48-byte bank record and its additive sum, the composite and package headers ([flash-nvram-and-image-records.md](../../software/firmware/l1/flash-nvram-and-image-records.md), [image-layout.md](../../software/firmware/l1/image-layout.md)), the setting bit fields cut from the first record word ([settings-record.md](../../software/firmware/l1/settings-record.md)), and the 16-bit request code and data length of a chunked request frame ([chunked-request-frames.md](../../software/firmware/l1/chunked-request-frames.md)). Software expectation, read from the image. The node-link reply code is a 32-bit big-endian signed value (the stock IP35 PROM's reply parser; software expectation).
- The power-bay link is the exception: its frame fields and record ids are little-endian 16-bit values, because the bay controller is not a ColdFire part ([power-bay-link.md](../../software/firmware/l1/power-bay-link.md)). Software expectation.
- Clock and calendar bytes are BCD, with flag bits kept in the unused top bits ([contract section 7](README.md#7-nvram-log-ring-and-clock-cs1)).
- Widths per device are the address-map table of [contract section 3](README.md#3-mcf5206e-sim-memory-map-and-chip-selects): flash 16-bit, NVRAM and clock, quad UART and USB controller 8-bit, external RAM 16-bit, on-chip SRAM 32-bit. The chip-select control values `0x1183`, `0x1143`, `0x0983`, `0x0953` and `0x095f` fix port size and wait states. Which byte lane of the 16-bit flash a byte read at an odd or even offset uses follows the board's data-bus wiring, which the image does not show (unknown).
- Expanders are single-byte devices on the two-wire bus: a write sends the wire address and one byte, a read sets the low address bit and returns one byte ([contract section 8](README.md#8-the-m-bus-and-its-devices)).

## Error behaviour

What the stock image does when something is missing or wrong. The first table is for a device that is absent or answers wrongly; the failures of the boot path on an entirely empty board, with every wait loop, are in [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) sections 6 to 8.

| Missing or wrong | What the image does | Grade |
|---|---|---|
| `MOVEC` to `RAMBAR` or `MBAR` has no effect | Nothing runs: the first instruction pair of the reset path depends on it | software expectation |
| `CS0` not at `0xffe00000`, or the flash not 16-bit | The size probe and the bank-record check read wrong data, no candidate passes and the loader halts | inferred |
| On-chip SRAM under 8 KB | The reset stack at `0x301017fc` and the retained record (to `0x30101e68`) fall outside it | software expectation |
| External RAM absent or under 128 KB | Initialised data and zeroed storage are lost; the size probe picks 128 KB on any part that fails the `+0x7fffc` test | software expectation |
| Timer 1 or its level-5 interrupt absent | No scheduler tick: every timed wait hangs, including the first two-wire transfer; once armed, the watchdog resets the controller | inferred |
| Watchdog expiry not honoured | `reboot_l1` and every severity-9 restart spin forever | inferred |
| Quad UART fails its scratch-register probe | An error is logged and the device is abandoned: no console, no node link, no peer links. The node-side PROM then sees no L1 | software expectation (abandonment), inferred (consequence) |
| USB controller probe fails | Logged; USB stays down and the serial paths go on | software expectation ([usb-controller-registers.md](../../software/firmware/l1/usb-controller-registers.md)) |
| Identity EEPROMs unreadable | The brick-type letter comes from setting 9; with none stored the board runs the unknown personality ("Defaulting to 'unknown' brick type") | software expectation (1.44.0 packages 0 and 2) |
| Monitors, expanders or DIMM EEPROMs unreadable | Per-device read errors are logged and environment and power control degrade; whether the node can be powered depends on the power-control expanders | inferred |
| NVRAM or clock absent | Settings and time are invalid and the brick-type fallback fails | inferred |
| JTAG scan target does not answer | The node release fails with "unable to reset scan hardware" (status -2301) and `power up` stops; there is no retry ([scan-interface.md](../../software/firmware/l1/scan-interface.md)) | software expectation (the scan), inferred (the text mapping) |

Status codes and refusals the board code returns are in the sections they belong to: the two-wire controller's -401 to -406 ([contract section 8](README.md#8-the-m-bus-and-its-devices)), the -900 refusal of the C-brick power and reset hooks when the board-flag byte is zero ([contract section 9](README.md#9-lines-that-drive-power-reset-nmi-and-the-front-panel)), and the scan-interface -2300 and -2301.

Faults the controller reports and recovers from by restarting, with the texts the image prints before it does: `controller firmware hang!   resetting...`, `controller firmware panic!   resetting...`, `memory fault!   resetting...`, `bus (alignment) error!   resetting...`, `unexpected interrupt N!  resetting...` and `reset for unknown reason (N)!  resetting...` (software expectation as texts; when each fires is not read). A severity-9 log line also restarts the controller: the restart routine arms the watchdog if needed, stores a reason and spins until the watchdog resets the chip ([contract section 4](README.md#4-timers-watchdog-reset-status)). If the chosen flash image fails during boot the L1 runs the other and logs `Running Flash image X because image Y failed during boot and is probably corrupt.`; with none valid it prints "WARNING!  NO VALID BOOT FLASH IMAGE!!". An image built for another product family shows "UNKNOWN" and "BRICK TYPE!!" on the two display lines.

## Timing and ordering

- **Order before the banner, and after it.** [Contract section 11](README.md#11-boot-order-and-every-access-before-the-banner). No serial port is opened and no two-wire, USB, scan-chain or watchdog access happens before the first log line; the only peripheral register writes there are the `PADDR` clear and the `RTS2`/`RSTO` pulse of the timer routine (contract section 11, step 3).
- **Tick.** Timer 1 reloads every 30,000 counts of the clock divided by 16: 480,000 clocks, so 100 Hz only if the clock is 48 MHz (inferred, U1 and U17). All delays in the hold and release sequences are counted in these ticks (typically 3 or 10; [contract section 9](README.md#9-lines-that-drive-power-reset-nmi-and-the-front-panel), [origin300-hold-release-sequence.md](../../software/firmware/l1/origin300-hold-release-sequence.md)).
- **Watchdog.** Armed once, after the banner, with `SYPCR` `0xfe` (enable, reset on timeout, bus monitor on); serviced every 20 ticks by a loop, by task loops and inside every pass of the flash toggle-bit poll, so a long erase does not starve it ([contract section 4](README.md#4-timers-watchdog-reset-status)). The timeout period is not known without the clock.
- **Two-wire bus.** Divider `0x13` is 480: 100 kHz at 48 MHz, and 68.75 kHz at the 33 MHz of the manual's example. The chip errata asks for a divider that keeps the bus strictly below 100 kHz, so 48 MHz sits on the ceiling; the clock is unknown (U1). Bus-free wait: at most 1,000 status reads, then -405 and a bus reset of at most 1,000 attempts ([empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 7).
- **Serial rates.** Quad UART channels run from a 12 MHz input at 16x oversampling: 107,142 (divisor 7), 38,400 requested and 37,500 actual (20), 57,600 requested and 57,692 actual (13); the on-chip UART runs 19,200 baud from the 48 MHz constant. These match the published `uart` output rows, which fixes the 16x arithmetic ([contract section 6](README.md#6-serial-ports-on-chip-uarts-and-the-quad-uart)). For letter `6` the first quad UART's constant is 24 MHz and the second device's 12 MHz.
- **Clock-pin pulse.** The timer routine pulls the `RTS2`/`RSTO` pin low through the second on-chip UART's output port, programs both timers, waits (ten dummy `PAR` reads), releases the pin, then waits again (a 1,000-read delay of `PAR`). That the pulse resets external parts, and that timer 2's 12 MHz output clocks the quad UART, is inferred and unproven (U1).
- **Node release.** Pulse, scan, pulse, with no delay routine between shift clocks: the scan code reads `PPDAT` before the rising edge of each clock, so a target's TDO must show the previous edge's bit while TCK is low ([scan-interface.md](../../software/firmware/l1/scan-interface.md) section 6).
- **Lifecycle.** The state kept across restarts and the power-on sequence are in [lifecycle.md](lifecycle.md). Rack, slot and brick-type changes take effect only at the next L1 boot or power cycle (the image prints "takes effect on next L1 reboot/power cycle"). A new flash image is used only after `reboot_l1` or a power cycle. About six seconds after `power up` the L1 resets the node a second time (`reset again MIPS`; observed on an Origin 350 capture, inferred for the Origin 300).
- **Time between `power up` and the PROM's first console line** is not captured (unknown; settled by a timestamped capture).

## Revision differences

| Axis | What differs | Grade | Where |
|---|---|---|---|
| Firmware package | Five ColdFire packages in the 1.44.0 container. Package 0 (`Base 1MB image`, letters `CIPXYN&?RG`) is the C, I and R reference; package 1 (`Fuel/PE/O300 1MB image`, `%4A?`) is the Origin 300; package 2 (`MIPS 2MB image`) carries the same C, I and R code on 2 MB flash; packages 3 and 5 are the legacy 2 MB images. The shared board contract was read in full for package 1 and package 0 and is inferred for package 2: same register values and offsets at shifted code and data addresses | software expectation (packages 0 and 1), inferred (package 2) | [personalities.md](../../software/firmware/l1/personalities.md), [package-container.md](../../software/firmware/l1/package-container.md), [contract section 1](README.md#1-scope-sources-grades) |
| Flash size | 1 MB or 2 MB, told by the size probe. Program copies start at `0xffe10000` and `0xffe80000` in the 1 MB images and `0xffe10000` and `0xfff00000` in the 2 MB ones; the 2 MB loader differs only in its flash upper bounds and keeps the 2 MB mask | software expectation | [image-layout.md](../../software/firmware/l1/image-layout.md), [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 9 |
| Brick type | The device tables, reset hooks and port records differ per letter; one image serves C, I and R | software expectation | [contract section 8](README.md#8-the-m-bus-and-its-devices), [personality-board-init.md](../../software/firmware/l1/personality-board-init.md) |
| Release | From 1.44.0 to 1.48.x the bodies of packages 0 to 3 differ only in strings, the bank record and its table; the ARM-based controllers of later bricks are a different architecture ([sn2-l1-1.62.1-packages.md](../../software/firmware/l1/sn2-l1-1.62.1-packages.md)) | software expectation (1.44.0 to 1.48.x) | [COVERAGE.md](../../COVERAGE.md), [firmware-versions.md](../../references/firmware-versions.md) |
| Processor part | The MCF5206e, not the plain MCF5206: the image executes the hardware divide instruction, the retained record and stack need about 7.8 KB of the on-chip SRAM (the 5206e has 8 KB). The `ICR14`/`ICR15` writes are weak evidence, since the held manual does not say the plain 5206 lacks them. That the fitted part is the 5206e is inferred; what the software requires is established | software expectation (requirement), inferred (fitted); the marking on the photographed C-brick is XCF5206EFT54, see [fitted parts](#fitted-parts-on-a-photographed-c-brick) | [cpu-features.md](../../software/firmware/l1/cpu-features.md) |
| Board and part revisions | Fitted oscillator, flash, NVRAM, quad UART, USB controller, monitor and expander parts and any board revision: no image names them | Fitted oscillator, flash, NVRAM, quad UART, USB controller, monitor and expander parts: no image names them. One photographed Origin 3400 C-brick board shows markings for each ([table below](#fitted-parts-on-a-photographed-c-brick)); the other boards, the Origin 300 and any board revision stay open | established (markings, that one board); Unknown for the rest: would be settled by component markings of a revision-matched board photograph | |
| Manual revision | The reference is the MCF5206e user's manual revision 1; the revision 3 errata corrects some of its register descriptions (see the errata section below) | stated | |

Part families the firmware's register use points at. No image names a part, so every row is inferred; the markings of one photographed board are in [the next section](#fitted-parts-on-a-photographed-c-brick). A data sheet for a family describes a possible part, not evidence that a given board uses it.

| Device | What the register use matches | Where |
|---|---|---|
| Boot flash (CS0) | 16-bit NOR flash with the AMD-style command set and a top-boot sector table; autoselect codes never compared | [contract section 2](README.md#2-boot-vector-loader-and-flash-layout) |
| NVRAM and clock (CS1) | 2 KB battery-backed SRAM with BCD calendar registers at the top, the layout of the DS1742 family (a Dallas part, which an owner found on an L1 board); a DS1742W is marked on the photographed C-brick | [contract section 7](README.md#7-nvram-log-ring-and-clock-cs1) |
| Quad UART (CS4) | 16C654-class: 16550 registers plus the enhanced feature register and Xon/Xoff characters | [quad-uart-and-serial-links.md](../../software/firmware/l1/quad-uart-and-serial-links.md) |
| USB device controller (CS3) | USS-820-shaped: revision at `+0x18`, scratch at `+0x1b`; the image's diagnostics name the family | [usb-controller-registers.md](../../software/firmware/l1/usb-controller-registers.md), [usb-controller-public-hardware.md](../../software/firmware/l1/usb-controller-public-hardware.md) |
| Hardware monitors | LM78/DS1780-shaped register map | [mbus-ds1780-candidate.md](../../software/firmware/l1/mbus-ds1780-candidate.md), [ip45-monitor-registers.md](../../software/firmware/l1/ip45-monitor-registers.md) |
| I/O expanders | PCF8574-class quasi-bidirectional single-byte ports | [ip45-io-expanders.md](../../software/firmware/l1/ip45-io-expanders.md) |
| Front-panel display | a 2-line, 12-character LCD behind the display expander and a two-wire module with its own controller at 7-bit address `0x78` on segment 0; no part number | [cbrick-env-pimm-display-usb.md](../../software/firmware/l1/cbrick-env-pimm-display-usb.md) |
| Power-bay controller | an 8051-family part (inferred from its image) | [power-bay-link.md](../../software/firmware/l1/power-bay-link.md) |

Which personality runs is not strapped: no strap, GPIO or flash record selects it. The letter comes from the board-name field of the identity EEPROM at wire `0xa4` and then the one at `0xa8`, falling back to setting 9; the only boot-time probe that differs between boards is the flash size, which sets the 1 MB or 2 MB text of the `brick` command and not the letter ([contract section 11](README.md#11-boot-order-and-every-access-before-the-banner) step 8, [personalities.md](../../software/firmware/l1/personalities.md)). A stored `4` in setting 9 is turned into `?`, so an Origin 300 whose node EEPROM cannot be read runs the unknown personality.

## Fitted parts on a photographed C-brick

No image names the parts around the processor. One public set of photographs does: a collector's [account of an Origin 3400](https://bukosek.si/hardware/collection/sgi-origin3400.html) shows the L1 board of a C-brick and of an R-brick at a resolution where the package markings can be read (the photographs named `origin_cbrick_board_l1_closeup`, `origin_cbrick_board_ds1780_closeup`, `origin_rbrick_l1_board_closeup` and `origin_rbrick_l1_board_ds1780` on that page). The markings below are read from those photographs. They are established as markings on that one board, not as the parts of every C, I or R board, of another board revision or of the Origin 300; no board revision is visible.

| Item | Marking read | What it settles | Grade |
|---|---|---|---|
| Processor | Motorola `COLDFIRE XCF5206EFT54` | The part is an MCF5206e (the `E` is in the name), which the manual's 45 MHz and 54 MHz grades fit; the `54` is the speed grade, so the "54 MHz" in the account is the part's rating and not the board clock | established (marking); that the suffix is a 54 MHz grade is inferred |
| Clock | An oscillator beside the processor marked `E 48.0000 C` | A 48 MHz oscillator is fitted (unknown U1 in the contract). That it is the processor clock agrees with every constant the firmware derives, and is inferred; the source of the quad UART's 12 MHz stays open | established (marking); inferred (role) |
| Boot flash | `AM29LV160DT -120FC`, AMD, 1998 | A 16 Mbit (2 MB) top-boot NOR flash. Linux `drivers/mtd/chips/jedec_probe.c` lists the AM29LV160DT as manufacturer `0x0001`, device `0x22c4`, 16-bit or 8-bit, with 31 sectors of 64 KB then 32 KB, 8 KB, 8 KB and 16 KB: the sector map of [contract section 2](README.md#2-boot-vector-loader-and-flash-layout). This is the 2 MB board; the 1 MB flash of other packages is not photographed. The firmware never compares the codes (U9) | established (marking); software expectation (the codes and layout, from the public driver table; the AMD data sheet is not held) |
| NVRAM and clock | `DALLAS DS1742W-120+ Timekeeping RAM` | A 2 KB timekeeping RAM. The held DS1742 data sheet (Analog Devices, revision 6/13, Table 2) puts the control byte at `0x7f8` (write bit 7, read bit 6, the rest the century digits), then seconds (bit 7 is the oscillator stop bit), minutes, hours, the day with the battery flag in bit 7 and the frequency-test bit in bit 6, date, month and year at `0x7ff`: the layout the contract reads. The image never reads the battery flag (U12) | established (marking and data sheet, for this board) |
| Quad UART | `ST16C654CQ`, Exar logo | A 16C654-class quad UART with 64-byte FIFOs. No ST16C654 data sheet is held (the ST16C550 and XR16C850 sheets are); the register map used is that of the public drivers | established (marking); software expectation (registers) |
| USB device controller | Read as `USS82TC` (the photograph is upside down and small; the fifth character may be a zero), date code `9947` | A Lucent USS-820-family controller, the family the image's diagnostics name ([usb-controller-registers.md](../../software/firmware/l1/usb-controller-registers.md)). No data sheet is held | established (marking, as read); inferred (family) |
| Monitors | Three `DS1780` on the C-brick, one on the R-brick | Monitors of the family whose register map the firmware uses ([mbus-ds1780-candidate.md](../../software/firmware/l1/mbus-ds1780-candidate.md)). Their two-wire addresses are not shown | established (marking) |
| Expanders | `Philips 8574T` beside the monitors on the C-brick | A PCF8574-family eight-bit expander. How many are fitted, and at which addresses, is not shown; the power-on output state is not settled because no PCF8574 data sheet is held | established (marking) |
| R-brick custom chip | `AMI D045LL8`, `SGI 1999`, `SICTM 1.0` on the R-brick L1 board | A custom AMI part made for SGI near the R-brick processor. That `SIC` is the scan-interface chip the R-brick personality drives is inferred from the name and the board's role | established (marking); inferred (role) |

## Software expectations

- **The firmware's own requirements** (what it asks of the processor, the chip selects, the interrupts and each peripheral) are the contract; start at [section 11](README.md#11-boot-order-and-every-access-before-the-banner).
- **What the node-side software requires of the L1.** Three public consumers (the Linux SN1 port, the OpenBSD Origin 300 port, a MIPS out-of-tree console port) and the stock IP35 PROM 6.210 reach the L1 through a 16550-style register block in the node's Hub special space: node base plus `0x3000_0080`, one register per 8 bytes, 64-bit loads and stores of which only the low byte counts. The request set, framing and replies are in [node-link-sn1-vs-sn2.md](../../software/firmware/l1/node-link-sn1-vs-sn2.md), [formats/l1_link_framing](../../formats/l1_link_framing/README.md) and the request-format pages linked from [the controllers page](../../software/firmware/controllers.md). What the consumers need from the block (software expectation, not a measured decode of the hardware window):

  | Offset | 16550 register | What the consumers do or need |
  |---|---|---|
  | `0x00` | data, divisor low with DLAB | a write hands a byte to the L1; a read pops the next byte the L1 has |
  | `0x08` | interrupt enable, divisor high | accepts writes; the Linux SN1 port writes 0 and the PROM writes 0 |
  | `0x10` | interrupt identification (read), FIFO control (write) | the SN1 port and the PROM write `0x01` then `0x07`; polled operation reads `0x01` |
  | `0x18` | line control | read-write; both write `0x80` for the divisor then `0x03` |
  | `0x20` | modem control | accepts writes; both write `0x22` |
  | `0x28` | line status | bit 5 (holding register empty) and bit 6 (transmitter empty) set whenever a byte can be sent; bit 0 set exactly while a received byte waits; bits 2 and 3 (parity, framing) clear unless the line has an error |
  | `0x30` | modem status | bit 4 (clear to send) set: the SN1 early console and the MIPS port spin forever without it; the PROM does not read it |
  | `0x38` | scratch | unused |

  The divisor is 13 on a 12 MHz clock, 57,600 baud, matching the L1's own report of its Bedrock-side port at 57,692 baud. A fourth configuration of the Linux port (L1 protocol off) registers the same window with the generic 8250 driver, register shift 3 and a baud base of 124,800, sending raw bytes: no consumer requires a particular divisor, so none should be enforced. All of this is a software expectation from the public sources and the stock PROM; which unit decodes the window in the Bedrock is not (open).
  The Bedrock's memory and directory unit has a junk-bus timing register whose setup-and-hold and enable fields cover this UART beside the flash PROM and the Synergy devices (Linux SN1 `sn1/hubmd.h` line 135 and lines 1059 to 1097; software expectation). What no public source states is whether that unit decodes the Hub special window at `+0x80` or another unit forwards it (unknown). The generic 8250 configuration's baud base of 124,800 implies a clock assumption of about 2 MHz, divisor 2 for 57,600 (inferred).
- **Stock IP35 PROM transport rules** (software expectation, from the PROM reading). Receive: a byte is taken only when line status bit 0 is set; with bit 0 clear and bit 2 or 3 set, the byte is a line error and the frame is abandoned. Transmit: before each byte, poll bit 5 every 10 microseconds for up to 50 ms; after 30 consecutive timeouts on one byte, abandon the frame. Set-up waits up to 100 ms for bit 6, then writes the sequence above, with the baud rate 57,600 when the console is the L1 protocol UART and 9,600 otherwise. A reply is awaited up to 2,000,000 microseconds with no retry; a short send is retried after 500 microseconds up to 49 more times; a frame whose running check is not `0xf0b8` is dropped and the wait continues. At most 127 payload bytes follow the header.
- **OpenBSD** never programs the UART and polls line status up to a million times per byte with no wall-clock bound; a silent UART costs it nine such waits per node plus one per on-board IOC3 (software expectation, public source).
- **IRIX host tools** (`l1cmd`, `l2cmd`, `flashsc`, `flashpbay`, `flashsvf`) drive the controllers over the USB and serial links; their option tables are in [host-tool-options.md](../../software/userland/host-tool-options.md), the image update path in [image-layout.md](../../software/firmware/l1/image-layout.md) section 5.
- **Display and console texts** the guests and operators see (`L1 booting`, `L1 running`, `Powering Up`, `Powered Down`, `L1 rebooted`) are in [console-behaviour.md](../../software/firmware/l1/console-behaviour.md) and [power-up-reads-restart-and-polling.md](../../software/firmware/l1/power-up-reads-restart-and-polling.md).
- **Restart and mode.** `reboot_l1` does not remove node power or reset the node: an Origin 350 flashed and rebooted both its L1s from IRIX with the node running (observed on that machine, inferred for the Origin 300). The L1 returns to L1 mode at the prompt. Whether console selection and the environmental thresholds survive a restart is open, with two opposed inferences (see [unknowns this page adds](#unknowns-this-page-adds)).

## Algorithms

- **Record checksums.** The NVRAM header sums its 8 bytes to zero modulo 256; each record's last byte is the two's complement of the sum of the bytes before it, mirrored copies take over from a failing one ([contract section 7](README.md#7-nvram-log-ring-and-clock-cs1)). The bank record is twelve big-endian words that sum to zero modulo 2^32; the loader checks only that sum ([contract section 2](README.md#2-boot-vector-loader-and-flash-layout)). The record check, the stamp comparison and the skip rule that choose the bank are in the same section and in [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 5.
- **Frame check.** The node link and the peer links use the PPP-style frame with a running check that ends at `0xf0b8` ([formats/l1_link_framing](../../formats/l1_link_framing/README.md), [node-link-receive-path.md](../../software/firmware/l1/node-link-receive-path.md)).
- **UART divisor.** `clock / (16 * baud)`, rounded, for the quad UART (12 MHz); for the on-chip UART the driver divides the 48 MHz constant by the requested rate; the chip errata gives the chip's own formula as `clock / (32 * baud)`.
- **Flash completion.** Two successive halfword reads of data bit 6 (toggle) must agree; bit 5 is the time-out flag ([contract section 2](README.md#2-boot-vector-loader-and-flash-layout)).
- **Two-wire status test.** A transaction is accepted when `(MBSR & 0xb2) == 0xa2` ([contract section 8](README.md#8-the-m-bus-and-its-devices)).
- **Scan chain.** TAP reset, the instruction and data scans, the compare constants and the bit order are in [scan-interface.md](../../software/firmware/l1/scan-interface.md) and [scan-brick-personalities.md](../../software/firmware/l1/scan-brick-personalities.md); the chain a model must present is a standard 1149.1 TAP with a 12-bit instruction register whose all-ones instruction selects a 1-bit bypass.
- **L1 address.** `((setting 1 & 0x3ff) << 6) | (setting 2 & 0x3f)` ([contract section 10](README.md#10-persistent-settings-that-the-boot-path-reads)).

## Errata and workarounds

**Chip errata that touch what the firmware does** (MCF5206e user's manual errata, revision 3, July 2001; established (manual) as published text, applied to this firmware by inference).

- `IMR` bits 15:14 always read as 0. The firmware changes `IMR` by 16-bit read-modify-write (software expectation), so each update writes zeros into those two DMA mask bits and unmasks both DMA sources. Nothing starts a DMA channel (see [DMA](#dma-and-descriptor-formats)), so no request can follow (inferred).
- A level 7 interrupt can go undetected when a `MOVE to SR` or `RTE` loads mask level 7. The firmware has no level 7 handler (the watchdog is a reset, not an interrupt), so it is not affected (inferred).
- The two-wire bus must stay below 100 kHz, and in slave mode the module ignores general call and gives no stop interrupt. The firmware writes `MADR` 0 and no use of slave mode was found (inferred).
- The manual's numbered cross-references and signal names for the parallel port are stale (`PPDDR`/`PPDAT` are `PADDR`/`PADAT`); neither affects the firmware.

**Workarounds visible in the firmware** (the purposes are inferred; what the code does is a software expectation). The loader also clears one byte fewer than the length of the retained record ([contract section 2](README.md#2-boot-vector-loader-and-flash-layout)); that is a quirk, not a workaround.

- The timer routine pads its pin pulse with ten dummy reads and a 1,000-read delay of `PAR`.
- The two-wire bring-up retries the bus-free test up to 1,000 times, pulsing `MBCR` `0xa0` and reading `MBDR` to clear a stuck bus.
- The quad UART probe abandons the device on any scratch-register mismatch rather than driving a part that does not store them.
- The flash toggle-bit poll services the watchdog on every pass.

Unknown: board-level errata and service notes for the C-, I- and R-brick L1 boards; would be settled by SGI service documentation for the brick, none of which is held. No software workaround for a board defect has been identified in 1.44.0.

## DMA and descriptor formats

The processor has a DMA module; the board does not use it. The module is the chip's, so what follows is the manual's account (MCF5206e user's manual revision 1, chapter 7, and the revision 3 errata), then what the image does about it. [The chip's register page](../mcf5206e/registers.md) does not repeat it.

**What the chip provides** (established by the manual; page numbers are the printed ones).

- Two independent channels, 0 and 1, each with a 32-bit source address register (`SAR`), a 32-bit destination address register (`DAR`), a 16-bit control register (`DCR`), a 16-bit byte count register (`BCR`), an 8-bit status register (`DSR`) and an 8-bit interrupt vector register (`DIVR`). Channel 0 starts at `MBAR+0x200` and channel 1 at `MBAR+0x240`: `SAR` at `+0x00`, `DAR` at `+0x04`, `DCR` at the top half of `+0x08`, `BCR` at the top half of `+0x0c`, `DSR` at the top byte of `+0x10`, `DIVR` at the top byte of `+0x14` (Figure 7-4, p. 7-6; Table 7-2, p. 7-6).
- Reset: every bit of `SAR`, `DAR`, `DCR` and `BCR` is 0; `DSR` bits 6:4 and 2:0 are 0 (bits 7 and 3 are reserved); `DIVR` is `0x0f` (pp. 7-6 to 7-12). The interrupt controller has one control register per channel, `ICR14` at `MBAR+0x21` and `ICR15` at `MBAR+0x22`, both resetting to 0, and mask bits 15:14 of `IMR` (Table 8-2; errata item 8.3.2.4, p. 8-12: those two mask bits read as 0).
- There is no descriptor, no linked list and no chaining: a transfer is one block between two addresses, set up entirely in the six registers, and started by writing the `DCR` `START` bit or by an external request (7.7.1, p. 7-14). `DCR` fields: `INT` (interrupt at completion or error), `EEXT` (enable the external request), `CS` (cycle steal), `AA` (auto-align), `BWC` (3-bit bandwidth control: off, or a block of 512 up to 32,768 bytes), `SAA` (single-address mode) with `S_RW`, `SINC`, `SSIZE`, `DINC`, `DSIZE` (size encodings: 00 longword, 01 byte, 10 word, 11 16-byte line) and `START` (pp. 7-8 to 7-10).
- `DSR` has `CE` (configuration error: the count or an address does not fit the size), `BES` and `BED` (bus error on the source or the destination read or write), `REQ`, `BSY` and `DONE`. Writing 1 to `DONE` resets the channel's state bits, clears the interrupt and kills a transfer in progress (7.4.5, p. 7-10). `BCR` counts bytes still to write and `DONE` sets when it reaches 0 (7.4.3, p. 7-7).
- The external requests `DREQ0` and `DREQ1` share pins with the timer 0 input and output. `PAR` bit 8 selects `DREQ0` over `TIN0`, bit 9 selects `DREQ1` over `TOUT0`, and both reset to the timer function (8.3.2.10, pp. 8-16 and 8-17; 7.2, p. 7-3). Channel 0 has priority unless the `BWC` of channel 1 is 0 and that of channel 0 is not (7.7.1.1, p. 7-14).
- Revision 3 errata: the on-chip SRAM and the on-chip peripherals cannot be a DMA source or destination (item 7.3, p. 7-3); reading `SAR` or `DAR` returns the bits 15:8 twice, so progress can only be watched in `BCR` (item 7.3); setting `DONE` does not disable the channel and a later request restarts an aborted transfer (item 7.4.5, p. 7-11); cycle-steal mode is ignored when a second channel starts (item 7.5.1); DMA writes can be starved unless the channel is started by the processor with `EEXT` clear (item 7.7.1.1).

**What the image does** (software expectation, read from the package 1 first-bank listing; inferred, because it is a bounded scan).

- It writes `ICR14` and `ICR15` (`0x09` and `0x0a`, the two DMA interrupt levels) in the interrupt set-up, and changes `IMR` by 16-bit read-modify-write, which writes zeros to the two DMA mask bits (see [errata](#errata-and-workarounds)).
- The scan found no write to the DMA block: it at the 27 sites that load the register-base pointer (RAM `0x300002e8`), over the 25 instructions after each, finds register offsets `0x1c5`, `0x1c9` and `0x1e0` to `0x1f0` (parallel port and two-wire module) and none in `0x200` to `0x25f`. The timer routine, which runs from a RAM copy, touches only `0x100` to `0x124`, `0x1b8` and `0x1bc`. A trace of every copy of the pointer would settle it.
- Board set-up writes `PAR` `0x0071`, whose bits 9 and 8 are clear, so the two shared pins carry the timer 0 input and output and no external DMA request reaches the chip (software expectation for the value; established by the manual for what the bits select).
- No second bus master appears anywhere in the image: nothing programs a device to master the board bus (inferred).

Not settled: whether any hardware outside the image drives the `DREQ` pins (they are the timer pins here), which the board schematic would show.

## Board wiring

The per-brick tables are the wiring answer; this is the index.

| Question | Where |
|---|---|
| Which chip select reaches which device, with width | [contract section 3](README.md#3-mcf5206e-sim-memory-map-and-chip-selects) |
| Which expander, at which two-wire address and segment, drives which supply, reset, NMI, strap, LED, power-good or slot signal, per brick | [C-brick](README.md#81-c-brick-letter-c-descriptor-initialiser-0xffe45504-registration-0xffe453f8), [I-brick](README.md#82-i-brick-letter-i-shared-initialiser-0xffe4676c-for--i-n-p-x-y-registration-0xffe46028-i-branch-at-0xffe4606a), [R-brick](README.md#83-r-brick-letter-r-initialiser-0xffe4a330-registration-0xffe4a234) tables of the contract, and the bit layouts in [registers.md](registers.md) |
| Which expander bits are the reset, soft-reset, NMI and strap lines | [contract section 9](README.md#9-lines-that-drive-power-reset-nmi-and-the-front-panel); the node-end names are unknown (U4, U5, U21) |
| Which quad UART channel is the console, the peer links and the node link, per brick letter | [contract section 6](README.md#6-serial-ports-on-chip-uarts-and-the-quad-uart), [peer-link-slots-and-cables.md](../../software/firmware/l1/peer-link-slots-and-cables.md) |
| Which interrupt level each device uses | [contract section 3](README.md#3-mcf5206e-sim-memory-map-and-chip-selects) (external interrupt wiring); level 1 and level 7 sources are unknown (U7) |
| Parallel-port pins as the JTAG master | [contract section 5](README.md#5-parallel-port-the-scan-chain-interface); the node-side chain is unknown |
| `RTS2`/`RSTO` pin | Pulsed low by the timer routine through the second on-chip UART's output port while `PAR` bit 7 is set (the pin is `RTS2`), then returned to `RSTO` (bit 7 clear, the state `0x0071` leaves it in). A watchdog reset therefore drives `RSTO` low for 32 clocks (established for the chip, manual p. 8-3 and 8-16). That the pin resets external parts is inferred (U1) |
| Timer 2 output | Toggles at 12 MHz and is probably the quad UART's clock (inferred, U1) |
| Clock | 48 MHz firmware assumption; a 48.0000 MHz oscillator is marked beside the processor on the photographed C-brick (U1) |

Not visible to the image and open: which cable each peer port reaches (U10), the bus switch behind the C-brick `BUS SELECT` (U11), the front-panel display part and data path (U16), and what drives external interrupt level 1 (U7). The unknowns table is [contract section 12](README.md#12-unknowns-and-the-software-test-that-settles-each).

## Unknowns this page adds

| Unknown | Would be settled by |
|---|---|
| Strap levels on `IRQ7`, `IRQ4`, `IRQ1` | a board schematic or a reset-time measurement |
| Whether an expander latch survives an L1-only restart (the power-on state is expected all high; the part is marked 8574T on the photographed C-brick) | the Philips PCF8574 data sheet (not held) and the board schematic for the part's reset pin and pull-ups |
| Board-level errata and service notes | SGI service documentation for the brick |
| Fitted parts on the I-brick, the Origin 300 and other C and R boards, and any board revision (one C-brick and one R-brick photographed) | component markings, from a revision-matched board photograph |
| Which Bedrock unit decodes the Hub special window at `+0x80` for the L1 UART, and the electrical path between channel 3 and that block | a node-side register document or a hardware read of the Hub special window on a physical machine |
| The real node-side scan chain behind the TAP and the role of the `PSI` line | a board net trace |
| Retained-record behaviour after a watchdog reset on real silicon | a reset-time trace on a board |
| Whether console selection and thresholds survive an L1 restart and a mains cycle | a capture of `select`, `env` and request `0x000e` before and after a restart and a mains cycle |

## Further readings from the Origin 300 node-side reading

### Hub-special UART seen by consumers: local-form window and the diagnostic monitor

The node-side register block is reached through the remote-form window at node HSPEC base plus `0x3000_0080`. The Origin 300 field-diagnostic monitor (sMDK, run under the stock PROM's `console=d`) writes its console straight to the L1 UART and polls line status through the local-form address, node HSPEC base plus `0x1000_0080`. No public consumer uses that form for the UART, and whether the Bedrock decodes the UART there is open. The stock PROM's L1-protocol client uses the remote form only.

Grade: inferred (consumer requirement; the Bedrock's decode of the local form is unknown). Source: the diagnostic monitor's own register accesses; the stock PROM's use of the remote form.

### UART interrupt output toward the node

The L1-facing UART's interrupt reaches the node as pending bank 0 bit 4 (established from a public SN1 header; the Origin 2000 Hub uses the same bit for its serial port and node microcontroller). Which processor-interface destination real silicon uses, and whether the line is broadcast to both interfaces or targets one, is not established by any public source.

Grade: established (bit), unknown (destination). Source: public SN1 headers; no hardware measurement.
