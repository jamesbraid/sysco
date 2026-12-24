# L1 board contract: C-brick, I-brick and R-brick (ColdFire L1, firmware 1.44.0)

This is the hardware contract the shipped L1 firmware assumes on the C-brick, the I-brick and the R-brick: which on-chip peripherals and external devices it touches, at which address and width, what it writes and what it expects back, in the order it does so up to the first line it logs. It is a reading of the firmware, not of a board. Where the firmware does not say what a device is, the entry says so and names the software test that would settle it.

Also looked up as: the L1 board, the L1 system controller board, the ColdFire L1, the MCF5206e controller board, the brick L1 controller (C-brick, I-brick, R-brick; the Origin 3000 and Origin 3900 system controller), the `Base 1MB image` and `MIPS 2MB image` packages of `l1.bin`. The Origin 300 board (IP45, package 1) shares this contract: see [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md). Reset state, errors, timing, revisions, consumers and wiring are in [behaviour.md](behaviour.md); what the L1 keeps across restarts, and its power-on from mains, in [lifecycle.md](lifecycle.md).

## 1. Scope, sources, grades

**Image.** IRIX 6.5.30 `usr/cpu/firmware/sysco/l1.bin` (sha256 `c355c542554a41b23b69dca4c201c566e8352e8f9fb870d2365c74cdd8ab0c0f`), L1 version 1.44.0, build stamp `20060717181954`. Five ColdFire packages sit in the container, numbered 0, 1, 2, 3 and 5 after their container ranges (ranges 4 and 6 are the two ARM Linux images, [package-container.md](../../software/firmware/l1/package-container.md)); this note reads package 0, `Base 1MB image` (container offset `0x68`, 982,376 bytes, body sha256 `3c8a7aa93eb38502289cf0c2921ea91e6800228005bd8abd67425ce615f7b364`, load address `0xffe00000`). Its supported-brick string is `CIPXYN&?RG`, so one image serves the C-brick (type character `C`), the I-brick (`I`) and the R-brick (`R`) plus the P, X, Y, N, `&` and G boards. Every address below is a first-bank address in package 0. The second bank is the same program `0x70000` higher with relocated pointers ([personalities.md](../../software/firmware/l1/personalities.md), [package-container.md](../../software/firmware/l1/package-container.md)). Package 2 (`MIPS 2MB image`) carries the same C, I and R device tables: every non-pointer byte and every pointed-to name matches, and the three registration routines match with address operands masked (established; package 2 tables from `0xffe4b64c` (C), `0xffe4c858` (I) and `0xffe6945c` (R), container offset `0x1dfb5c + 0x2c` plus the address minus `0xffe00000`).

**Relation to the Origin 300 notes.** The shared base of package 0 pairs with package 1 (`Fuel/PE/O300 1MB image`, the reference reading in [board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md)) as same bytes, same code moved, or same code with different RAM and pointer constants (the pairing is [personality-diffs/routines.tsv](../../generated/personality-diffs/routines.tsv)). Where a fact below was read in package 1 and the package 0 routine pairs with it that way, the entry says "package 0 pairs" and gives both addresses; where the package 0 bytes were read directly the entry gives only package 0 addresses. The board-specific parts (descriptor initialisers, registration routines, device tables, reset and power hooks) were read in package 0 directly.

| Routine | Package 1 | Package 0 | Pairing |
|---|---|---|---|
| interrupt and SIM set-up | `0xffe54960` | `0xffe54d10` | same bytes |
| chip-select set-up | `0xffe549d8` | `0xffe54d88` | RAM constants differ |
| M-Bus controller bring-up | `0xffe6caa8` | `0xffe6cbf8` | RAM constants differ |
| M-Bus status check | `0xffe6cfac` | `0xffe6d0fc` | RAM constants differ |
| EEPROM read, header, SPD | `0xffe6b03c`, `0xffe6ba58`, `0xffe6b1e8` | `0xffe6b18c`, `0xffe6bba8`, `0xffe6b338` | same code, moved |
| NVRAM start-up | `0xffe5a188` | `0xffe5abb4` | RAM constants differ |
| watchdog arm | `0xffe562d4` | `0xffe56684` | RAM constants differ |
| quad UART probe and init | `0xffe636b0`, `0xffe638f4` | `0xffe639f8`, `0xffe63c3c` | RAM constants differ |
| USB controller probe | `0xffe6db6c` | `0xffe6dcbc` | same bytes |
| clock read | `0xffe5e32c` | `0xffe5e674` | same bytes |
| parallel-port scan set-up | `0xffe71d90` | `0xffe71ee0` | same code, moved |
| flash toggle-bit poll | `0xffe7f810` | `0xffe7f814` | RAM constants differ |

**Grades.** *Established*: the whole routine or table was read in the image and the claim follows. *Inferred*: reasoned from partial evidence; the reasoning is given. *Unknown*: no shipped image or public source settles it; section 12 lists the exact software test for each. A grade in the first column of a table applies to the whole row. *Established* is a statement about what the firmware does or expects, so for the hardware it is established; it is a hardware fact only where a manual or data sheet page or a part marking is cited, as in [behaviour.md](behaviour.md), which uses *established (manual)* and *established* to keep the two apart.

**Sources used.** The image above; the committed listings and tables in this repository; the IRIX L1 host tool command tables ([host-tool-options.md](../../software/userland/host-tool-options.md)); the public Linux file `arch/m68k/include/asm/m5206sim.h` (v6.1) for MCF5206e register offsets; public Linux `drivers/hwmon/lm78.c` and `drivers/gpio/gpio-pcf857x.c` as hints for device behaviour. The Motorola MCF5206e user's manual (revision 1) and its revision 3 errata are held; [behaviour.md](behaviour.md) cites them by printed page, and a register row below that cites no page records what the image does with the register, not what the chip does. Decoding used capstone in 68040 mode, which covers the ColdFire ISA_A subset the compiler emitted; data embedded in code decodes as nonsense and was checked against the raw bytes.

## 2. Boot vector, loader and flash layout

**Flash content (established, package 0 bytes).**

| Range | Content | Grade |
|---|---|---|
| `0xffe00000` word 0, word 1 | initial stack pointer `0x301017fc`, reset entry `0xffe00400` | established |
| `0xffe00004`..`0xffe003ff` | 254 vector words, all pointing into a run of `bsr` stubs that join one routine ending in a `halt` word (`0xffe00b1c` for the loader failure; `0xffe0083e` for stray vectors) | established |
| `0xffe00400`..`0xffe00b2b` | reset entry and loader | established |
| `0xffe01000` | pointer table: `0xffe10000`, `0xffe80000`, then all-ones | established |
| `0xffe10000`..`0xffe7ffff` | bank 1 program (0x70000 bytes); bank record at `0xffe7fd24` | established |
| `0xffe80000`..`0xffeeffff` | bank 2 program, same build; bank record at `0xffeefd24` | established |
| `0xffeefd68`..`0xffefffff` | unused in the 1 MB package | established |

A bank record is 48 bytes, twelve big-endian words that add to zero modulo 2^32: type/length `0x00040030`, bank start, bank size, used length, pointer to the build stamp string, pointer to the version string `1.44.0`, end pointer, a balancing word, an additive sum of the bank, a pointer to the supported-brick string, the flash class (1 here) and a pointer to the label `Base 1MB image` ([personalities.md](../../software/firmware/l1/personalities.md), table of the bank record). The loader verifies only the twelve-word sum.

**Flash device (established for the command stream; part unknown).** The flash is a 16-bit port on CS0. Commands are halfword writes at byte offsets `0xaaa` and `0x554` from the flash base: unlock `0xaa`/`0x55`, reset `0xf0`, program `0xa0`, sector erase `0x80` + unlock + `0x30` (with erase-suspend `0xb0` and resume `0x30` while it polls), autoselect `0x90`. Completion is read by comparing two successive halfword reads of data bit 6 (toggle) with bit 5 as the time-out flag. The sector map is the common top-boot layout: for the 1 MB part fifteen 64 KB sectors then 32 KB, 8 KB, 8 KB, 16 KB; for 2 MB thirty-one 64 KB sectors then the same four ([flash-nvram-and-image-records.md](../../software/firmware/l1/flash-nvram-and-image-records.md); the flash routines pair with package 1 as above). The autoselect result is stored for the caller and never compared in the image, so the manufacturer and device codes are unknown (U9).

**Loader order (established, `0xffe00400`, `0xffe00a80`..`0xffe00b26`).**

1. `RAMBAR` (control register `0xc04`) := `0x30100001`: the on-chip SRAM is enabled at `0x30100000`. Stack pointer := `0x30101800`; status register := `0x2700`.
2. The reset entry pushes two arguments and calls the loader (`0xffe0041a`..`0xffe00426`): first the register `a6` exactly as it stands at reset (pushed first, so the loader's second argument), then `0x10000000` (the intended module base, the loader's first argument). `MBAR` is not yet written, so the loader's read of the reset-status byte at `0x10000040` (first argument plus `0x40`) is an ordinary bus cycle. The flash byte at offset `0x40` is `0xff`; the cycle is external and global `CS0` answers it (established chip side, U3), while the flash address wiring that returns offset `0x40` is inferred.
3. A 0x4d8-byte retained record at `0x30101990` is marked by the word `0xa1b2c3d4` (layout below). If the marker is absent the loader zeroes the first `0x4d7` bytes (the loop count is one short of the length), writes the marker, version 1 and length `0x4d8`. The loader then stores its second argument, the reset-time value of `a6`, at record offset 8 (`0xffe00abe`); the module base is not stored. The value of `a6` at reset is not set by anything in the image. The reset-cause routine hands record offsets 8 and `0xc` to a stack-walking diagnostic (`0xffe56770`) when a watchdog reset left no reason word (`0xffe569d2`..`0xffe569f2`), which makes offset 8 a saved frame pointer (inferred; the diagnostic was read only as far as its argument use).
4. A byte read at `0x10000040` decides the branch. It is a flash read, not the reset-status register ([image-layout.md](../../software/firmware/l1/image-layout.md) section 3.1 step 2): the byte is `0xff`, so bit 5 reads set on every start and the clear arm (`0xffe00b02`, which would empty offset `0x10` before the table scan) is never taken with the shipped flash. With the bit set, the loader first tries the word at offset `0x18`: it must lie in `0xffe00000`..`0xffefffff` and its 48-byte record must pass the check at `0xffe008fc`, and then that image is started without a scan (`0xffe00ad2`..`0xffe00b00`). Offset `0x18` is cleared every time the jump routine starts an image (below). The restart routine behind `reboot_l1` stores its image argument there when the reason is 1 (package 0 `0xffe56a90`, package 1 `0xffe566e0`); the store is base plus displacement, which a search for the literal address misses. In package 1 the `reboot_l1` caller passes the running-bank word, so a controller restart asks for the bank already running ([image-layout.md](../../software/firmware/l1/image-layout.md) section 3.2). Package 0 has nine reason-1 call sites (U19): two pass the counterpart of that word (inferred to be the same word), three pass 0, two pass a value the caller holds and two a word from an indexed block.
5. With no image from step 4 the loader walks the pointer table at `0xffe01000` backwards (`0xffe00994`): each entry must be aligned and in range and its 48-byte record must pass the check at `0xffe008fc`; a set low bit forces the entry; otherwise the build stamps are compared as signed bytes and the greater wins, equal stamps keep the later table entry (the first one met, walking backwards). The check at `0xffe008fc` fails with `-1` before it sums anything when the marker is present and the candidate equals the record's offset-`0x10` word (`0xffe00916`..`0xffe0091e`), so an image recorded there is skipped by this scan. Both banks carry the stamp `20060717181954`, so on a cold start (marker absent, offset `0x10` zero) bank 2 (`0xffe80000`) is chosen. When offset `0x10` holds bank 2 (the first image started since the word was last cleared) the scan skips it and boots bank 1; when it holds bank 1 the scan boots bank 2. If the one surviving candidate is the skipped image, nothing is chosen and the loader halts.
6. The chosen bank's first 1 KB (from its second word) is copied to `0x30100000`, `VBR` := `0x30100000`, and the entry address (`0xffe10b02` or `0xffe80b02`) is called through the jump routine `0xffe00840`. If the marker is present the jump routine first moves offset `0x14` to `0xc`, stores the image address at `0x14`, clears `0x18`, and stores the image address at `0x10` only if that word is zero (`0xffe00876`..`0xffe0088a`). If every candidate fails, or the entry returns, execution reaches the `halt` word at `0xffe00b1c`.

Retained-record words the loader and the first boot steps use (established from the loader and the reset-cause routine, `0xffe56964`):

| Offset | Content | Grade |
|---|---|---|
| `+0x00` | marker `0xa1b2c3d4` | established |
| `+0x04`, `+0x06` | version (1) and length (`0x4d8`) halfwords | established |
| `+0x08` | second loader argument, the reset-time `a6` | established |
| `+0x0c` | image started before the last one (copied from `+0x14` at each jump) | established |
| `+0x10` | first image started since the word was last cleared | established |
| `+0x14` | image started last | established |
| `+0x18` | watchdog-restart candidate; cleared at each jump | established |
| `+0x1c` | "reset-status bit 5 was set", stored by the reset-cause routine | established |
| `+0x24` | copy of the word at `0x30101800` (the restart reason) | established |

Offset `+0x10` is cleared by the main task (the loader's own clear arm is not taken, step 4), at `0xffe10764` (`jsr 0xffe56700`, which clears `0x301019a0`), immediately before the watchdog is armed at `0xffe1076a`. A reset that reaches the loader after the main task passed that point therefore finds `+0x10` clear whatever the status byte says, and the skip rule does not fire; it fires only for a reset with the marker intact between the jump and `0xffe10764`. The watchdog is not armed before `0xffe1076a`, so the program's own watchdog cannot cause such a reset; which reset source can, and what the status byte then reads, is open (U3, U20).

**The SRAM words by absolute address (package 1 body, sha256 `9db44f3bb06ec90475035781766e1ca7e924f15a0ed215cf855c1f491275fdd1`).** The same words as the table above and the boot stack, indexed by the address a routine writes, so that a site can be looked up by the constant it uses. A grade of established means the listed routines do exactly this; what the loader's callers do with it is covered above.

| Address | What the code does with it | Grade | Source |
|---|---|---|---|
| `0x301017fc` | The first word the reset entry pushes on the boot stack, which starts at `0x30101800`. It holds the reset-time value of `a6`, pushed before the module base so the loader receives it as its second argument and files it at record offset 8 | established | at 0xffe0041a, 0xffe0041c, 0xffe00abe |
| `0x30101800` | The word just above the stack top, which the stack never overwrites. The restart routine stores its reason argument there before it does anything else, the reset-cause routine copies it to record offset `0x24`, and a routine clears it when its call to 0xffe42550 returns zero | established | at 0xffe566a2, 0xffe565f0, 0xffe562c6 |
| `0x30101990` | Marker word `0xa1b2c3d4` of the retained record. Three routines compare it and, when it differs, zero 0x4d7 bytes and write the marker again; a loader that finds it intact keeps the earlier record across a watchdog restart | established | at 0xffe00a96, 0xffe565c8, 0xffe5667a |
| `0x30101994` | Record version halfword, written as 1 each time the record is recreated. Written beside the length, it marks which record layout the retained words follow | established | at 0xffe00ab2, 0xffe565e4, 0xffe56696 |
| `0x30101996` | Record length halfword, written as `0x4d8` each time the record is recreated; the clearing loop that runs beside it covers one byte fewer | established | at 0xffe00aba, 0xffe565ec, 0xffe5669e |
| `0x30101998` | The loader's second argument, stored on every entry whether or not the record was valid. The reset-cause routine passes it with the next word to the stack-walking routine at 0xffe563c0 when a watchdog reset left no reason word | established | at 0xffe00abe, 0xffe5662e, 0xffe56636 |
| `0x3010199c` | The image address that was current before the latest start. The jump routine copies the word at offset `0x14` here just before it overwrites that word | established | at 0xffe00876, 0xffe56636 |
| `0x301019a0` | The first image address recorded since the word was last cleared. The jump routine fills it only when it is zero and the loader skips an image that matches it. Three places clear it: the loader's clear arm (never taken with the shipped flash, step 4), a one-line routine at 0xffe56350, and an in-line clear at 0xffe48bd2 that is followed at once by a restart call with reason 1 and no image | established | at 0xffe0088a, 0xffe00916, 0xffe00b02, 0xffe56354 |
| `0x301019a8` | The watchdog-restart target. The loader accepts it when it lies in the flash range and its record passes the check; the jump routine clears it at every start and the restart routine stores the requested image there when the reason is 1 | established | at 0xffe00adc, 0xffe00af2, 0xffe00b00, 0xffe566e0 |
| `0x301019ac` | Flag stored by the reset-cause routine: 1 when bit 5 of the reset-status byte was set. A two-line routine at 0xffe56338 returns 1 or 0 from it, and the restart handler at 0xffe56ae4 branches away from its reason switch when it is zero | established | at 0xffe56612, 0xffe5633c, 0xffe56af4 |
| `0x301019b4` | Copy of the word at `0x30101800` taken by the reset-cause routine. The handler at 0xffe56ae4 switches on it to pick what to report, so it holds the restart reason code | established | at 0xffe565f6, 0xffe56afc, 0xffe56b00 |

## 3. MCF5206e: SIM, memory map and chip selects

**Module base.** `MBAR` is written `0x10000001` by the program entry (`0xffe10b22`..`0xffe10b2e`): registers live at `0x10000000`..`0x100001ff`. Offsets below are from `MBAR` and agree with the Linux register header named in section 1. One routine reaches the registers by absolute address: the timer 1 interrupt stub (`0xffe10ff4`) writes `0xff` to `0x10000111` (the timer 1 event register); everything else goes through the base pointer stored at RAM `0x300002bc`.

**SIM and interrupt set-up (established, `0xffe54d10`, same bytes as package 1).**

| Register (offset) | Value written | Reading | Grade |
|---|---|---|---|
| `SIMR` (`+0x03`) | `0xc0` | freeze the software watchdog and the bus monitor while the core is in debug mode (field meaning from the manual, chapter 8) | established for the value, inferred for the meaning |
| `IMR` (`+0x36`, word) | `0xfffe` | every source masked; drivers unmask their own bit | established |
| `ICR1`..`ICR7` (`+0x14`..`+0x1a`) | `84 88 80 90 80 98 9c` | external levels 1 to 7, autovector bit set; level field `1 2 0 4 0 6 7` | established |
| `ICR8` (`+0x1b`, watchdog) | `0x1d` | level 7 priority 1, not autovectored; no handler installed | established |
| `ICR9` (`+0x1c`, timer 1) | `0x94` | autovector, level 5 | established |
| `ICR10` (`+0x1d`, timer 2) | `0x80` | autovector, level 0: never interrupts | established |
| `ICR11` (`+0x1e`, M-Bus) | `0x99` | autovector, level 6 priority 1 | established |
| `ICR12` (`+0x1f`, UART 1) | `0x1a` | vectored, level 6 priority 2 (vector from `UIVR`, `0x42`) | established |
| `ICR13` (`+0x20`, UART 2) | `0x00` | not used | established |
| `ICR14`, `ICR15` (`+0x21`, `+0x22`, DMA) | `0x09`, `0x0a` | level 2; no DMA register access was found in the package 1 reading (not rechecked in package 0) | established |
| `PAR` (`+0xca`, word) | `0x0071` | pin assignment, fields from the manual (p. 8-16 to 8-17): bit 7 clear is `RSTO` on the `RTS2`/`RSTO` pin, pulsed by the timer routine (section 4); bit 6 set makes the three external-interrupt inputs an encoded priority level (`IPL[2:0]`), so levels 1 to 7 all work; bits 5:4 set put the debug-mode signals on the parallel-port pins until the scan set-up clears them (section 5, leaving `0x0041`); bits 3:0 `0001` select `WE0`, `WE1`, `CS5`, `CS4` on the high address and select pins | established for the value, inferred for the use of the pins |
| byte `+0x07` | cleared | the manual's bus-master arbitration control register (`MARB`, renamed `MPARK` in the revision 3 errata), reset value 0 (p. 8-18); clearing it writes the reset value, so it changes nothing. It is not in the Linux header | established for the write, inferred for the name |

Each `ICR` byte has the autovector bit in bit 7, the interrupt level in bits 4:2 and the priority in bits 1:0 (MCF5206e User's Manual, revision 1, section 8.3.2.3; established). The M-Bus `ICR` forces autovector to 1. The byte at `MBAR+0x07` is the bus-master arbitration control register (`MARB` in revision 1, section 8.9.1), reset value 0x00, so the firmware's zero write changes nothing. The timer routine's byte writes at `+0x1b8` and `+0x1bc` are the second on-chip UART's output-port bit-set and bit-reset commands (`UOP1`, `UOP0`), which drive the `RTS2`/`RSTO` pin low and release it (established, appendix A).

**External interrupt wiring (established, package 0).** Handlers are installed at run time into a kernel dispatch table through `0xffe42550(vector, routine, slot)`; the vectors 24 to 31 in the flash image (copied to `0x30100000`) are stubs, except vector 29 (level 5), which points straight at the timer 1 stub `0xffe10ff4`. A scan for stores to RAM vector entries therefore finds nothing. The callers of `0xffe42550` in package 0 are `0xffe56666` (vector 24), `0xffe631fa` (on-chip UART), `0xffe63ac6` (quad UART), `0xffe6c9ec` (level 1 poll group), `0xffe6cd24` (M-Bus) and `0xffe6eb20`/`0xffe6eb3c` (USB).

| External level | Vector | What is installed |
|---|---|---|
| 1 | 25 | the level-1 poll group's service routine `0xffe6c6c4`: it sets the group's mask bit in `IMR` (`+0x36`, masking the source until the worker is done), counts the interrupt and posts the group's event, which wakes the group's worker task (`0xffe6c3ac`); the worker calls each registered handler with its two byte arguments. Installed by `0xffe6c9a8` from the main task's group set-up |
| 2 | 26 | USB device controller (C, R) |
| 3 | 27 | nothing found on C, I or R; on letter `6` the second quad UART or USB slot 1 on `CS5`, with `ICR3` rewritten `0x8c` (level 3) when that window is used |
| 4 | 28 | quad UART |
| 5 | 29 | timer 1 stub `0xffe10ff4`, in the flash vector table |
| 6 | 30 | the M-Bus service routine `0xffe6d318` (installed by `0xffe6cc98(6)`). It reads `ISR` (`+0x3a`) masked by `IMR`; if the M-Bus bit is pending it runs the M-Bus handler, and if the level-6 poll group's bit (kept at `0x30000650+6`) is pending it calls the group's service routine `0xffe6c628`, which `0xffe6c9a8` stored at `0x30000650+0x24` instead of installing a second handler (level 6 equals the M-Bus level). With no routine stored it masks the bit |
| 7 | 31 | nothing found; the watchdog's `ICR8` also names level 7 |

The main task calls the group set-up `0xffe6c2f4` at `0xffe106ce`, after board registration and before the watchdog is armed. It builds two poll groups with `0xffe6c204`: level 6 at `0x30003294+0x154` (service routine `0xffe6c628`) and level 1 at `0x30003294` (service routine `0xffe6c6c4`); each group gets a worker task with the entry `0xffe6c3ac` and a name string. Then clears the `IMR` bits for external interrupts 6 and 1. The set-up routine writes only the group header, the mask, the worker task and its objects (package 1 listing `0xffe6c0b4`..`0xffe6c1a2`, the same routine as `0xffe6c204`); it does not store the registry count, so handlers registered before it (section 11, step 11) stay in place. The callees it reaches were not followed. External interrupt 1 is therefore a live interrupt on every brick; what drives the pin is not visible (U7). Each group holds a three-entry registry of handlers (eight bytes each; count at group `+0x14c`): `0xffe6c15c` registers into the level-1 group and `0xffe6c0d4` into the level-6 group; a fourth registration logs an error. Which devices share each line is the registration arguments of each brick (section 8).

**Chip selects (established, `0xffe54d88`, plus `0xffe54f90` and `0xffe55548` for the late selects).** Each select is a 16-bit address register, a 32-bit mask register and a 16-bit control register at `CSARn` `+0x64+0xc*n`, `CSMRn` `+0x68+0xc*n`, `CSCRn` `+0x6e+0xc*n`.

| Select | When written | CSAR | CSMR | CSCR | Device and port | Grade |
|---|---|---|---|---|---|---|
| CS0 | board set-up | `0xffe0` | `0x001f0000`, rewritten `0x000f0000` when the first 1024 words at `0xffe00000` equal the 1024 words at `0xfff00000` | `0x1183` | boot flash, 16-bit | established |
| CS1 | board set-up | `0x2000` | `0` | `0x1143` | NVRAM and clock, 8-bit | established |
| CS2 | board set-up | `0x3000` | `0x00070000`, rewritten `0x00010000` when the alias probe fails | `0x0983` | external RAM, 16-bit | established |
| CS3 | USB start (`0xffe55548`), count > 0 only | `0x4000` | `0` | `0x0953` | USB device controller slot 0 | established |
| CS4 | UART set-up (`0xffe54f90`), all letters but G | `0x5000` | `0` | `0x095f` | quad UART | established |
| CS5 | letter `6` (second quad UART) or USB count 2 only | `0x6000` | `0` | `0x095f` or `0x0953` | not used on C, I, R | established |
| CS6, CS7 and the DRAM controller | board set-up | cleared | cleared | cleared | `DMCR` (`+0xc6`) cleared too; no DRAM, no default-memory responder | established |

Size probes (established): flash is 1 MB when the two 1 KB-word windows are equal; RAM is 512 KB when, after saving `0x3001fffc`, clearing it and writing all ones at `0x3007fffc`, the cleared word still reads zero, otherwise the mask is cut to 128 KB; the size and end are kept in the block at `0x300002bc` (word 0 the module base pointer, word 1 at `0x300002c0` the size, word 2 at `0x300002c4` the end, `0xffe54e76`..`0xffe54e86`; the stores are repeated after the initialised-data copy at `0xffe54f72`..`0xffe54f78` because that copy overwrites the block). The words at `0x300002ec`/`0x300002f0` hold unrelated initial data. The control-register field decode (port size, wait states, internal acknowledge) rests on the manual: inferred. USB count by brick (established, descriptor word `+0x10`): C 1, R 1, I 0; so CS3 is programmed on the C-brick and R-brick and never on the I-brick.

**Address map the firmware relies on.**

| Range | Device | Width | Notes | Grade |
|---|---|---|---|---|
| `0x10000000`..`0x100001ff` | MCF5206e module registers | 8/16/32 | section 3 | base established (`MBAR` written `0x10000001`); widths as section 3 |
| `0x20000000`..`0x200007ff` | NVRAM and clock, 2 KB in a 64 KB window | 8 | section 7 | base established (`CSAR1` `0x2000`); 8-bit width and 64 KB window inferred from the manual's field decode of `CSCR1` `0x1143` and `CSMR1` 0 |
| `0x30000000`..`0x30080000` | external RAM | 16 | 512 KB fitted per the probe; 128 KB if it aliases | base and both mask values established (`CSAR2` `0x3000`, `CSMR2` `0x00070000` or `0x00010000`); 16-bit width inferred (manual's `CSCR2` decode) |
| `0x30100000`..`0x30101fff` | on-chip SRAM | 32 | vectors `0x30100000` (1 KB), stack top `0x30101800`, retained record `0x30101990`..`0x30101e68` | base, stack top and record bounds established (package 1 `0xffe00400`, `0xffe00410`, `0xffe54656`, `0xffe00866`); 32-bit width and the 1 KB vector size not re-read |
| `0x40000000`..`0x4000001f` | USB device controller (C, R) | 8 | revision register at offset `0x18` | base established (`CSAR3` `0x4000`, `CSCR3` `0x0953`; package 1 `0xffe551ce`, `0xffe551de`); 8-bit width inferred; the revision offset was not re-read |
| `0x50000000`..`0x5000001f` | quad UART | 8 | four channels at stride 8 | base established (`CSAR4` `0x5000`, `CSCR4` `0x095f`; package 1 `0xffe54c6a`, `0xffe54c78`); stride established by the probe's per-channel scratch writes; 8-bit width inferred |
| `0xffe00000`..`0xffefffff` | boot flash | 16 | 1 MB | base and the 1 MB size probe established (`CSAR0` `0xffe0`, `CSMR0` `0x001f0000` rewritten `0x000f0000`; package 1 `0xffe549e8`..`0xffe54a48`); 16-bit width inferred |

The program's own address validator accepts only `0xffexxxxx`, `0x200xxxxx`, `0x300xxxxx` and `0x301xxxxx` (package 1 `0xffe56388`).

**Clock (inferred; the image never reads or states it).** Four constants agree on 48 MHz: the on-chip UART divisor constant (48,000,000), timer 1 (section 4), the M-Bus divider `0x13` (divide by 480, 100 kHz) and timer 2. A 48.0000 MHz oscillator (marking `E 48.0000 C`) sits beside the processor on the photographed C-brick ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick); established as a marking). That it is the processor clock is inferred from the agreeing constants, and the source of the quad UART's 12 MHz is open (U1).

## 4. Timers, watchdog, reset status

**Timers (established, routine copied to RAM `0x30000234`, flash `0xffe7f348`, called last in board set-up).** In order: byte `MBAR+0x1b8` := 1; `PAR` bit 7 set; timer 1 mode `+0x100` := 0, reference `+0x104` := `0x752f`, mode := `0x1d`; `IMR` bit 9 cleared (timer 1 interrupt unmasked); timer 2 mode `+0x120` := 0, reference `+0x124` := 1, mode := `0x2b`; ten dummy reads of `PAR`; `PAR` bit 7 cleared; byte `MBAR+0x1bc` := 1; a 1000-read delay of `PAR`. Timer 1 mode `0x1d` reads (manual layout, hint) as prescale 1, clock divided by 16, restart on reference, interrupt on reference, enabled: a 30,000-count period, 100 Hz at the inferred 48 MHz. Timer 2 mode `0x2b` is toggle output on reference 1 of the undivided clock: 12 MHz at 48 MHz, equal to the quad UART's assumed clock (that the board wires it there is inferred, U1). The two byte writes at `+0x1b8` and `+0x1bc` hit offsets that are not in the Linux register header (U2).

**Watchdog (established, arm `0xffe56684`, called from the main task at `0xffe1076a`, after the banner).** If the RAM flag at `0x300002e0` (initial value 1) is nonzero it is cleared and `SYPCR` (`+0x41`) := `0xfe` (watchdog enabled, timeout is a reset and not a level 7 interrupt, prescaler on, both timeout bits set, bus monitor on; the period is 2^24 system clocks, 0.35 s at the inferred 48 MHz, established from table 8-6 of the manual as given on [the chip page](../mcf5206e/README.md), with the clock inferred, U1), `SWIVR` (`+0x42`) := 0, then the service pair `0x55`, `0xaa` is written to `SWSR` (`+0x43`). The routine is the only writer of `SYPCR`, which is write-once. Servicing is the same pair, written by a loop every 20 kernel ticks (`0xffe566bc`), by several task loops (`0xffe107ac`, `0xffe107b4`) and inside the flash toggle-bit poll (`0xffe7f814`: each pass of its loop writes `0x55`, `0xaa` to `SWSR` before it reads the status halfword twice), so a long flash erase does not starve the watchdog. Nothing services or arms the watchdog before the banner. The retained-record word that marks the first image started (offset `0x10`, section 2) is cleared at `0xffe10764`, just before the arm. The code treats timeout as a reset, not an interrupt (`ICR8` has no handler).

**Late-start guard and reset-hook gate (established for the code, inferred for the guard's purpose).** Each package tests `SYPCR` bit 7 (`SWE`) after the arm routine returns and executes `HALT` (`0x4ac8`) when it is clear; read as an assertion that the watchdog got armed. The arm routine writes `0xfe` only when the once-only RAM flag at `0x300002e0` is nonzero and then clears it. The flag starts at 1 in the copied data image (established), so the first call arms the watchdog and the guard is skipped when `SYPCR` reads back the byte just written; a second call finds the flag clear, writes nothing and relies on `SYPCR` keeping bit 7 (write-once, inferred). Unknown: whether any other writer of the flag, or of `SYPCR` with bit 7 clear, can make the guard halt; would be settled by a search of every store to `MBAR+0x41` and every store through a pointer that can alias the flag, and if none is found the guard never executes. The same bit gates the reset hook: step 2 of the release wrapper runs the reset-brick routine only when `SYPCR` bit 7 is set (established), so clearing it is the only way to skip the release's pin pulses and scans ([scan interface](../../software/firmware/l1/scan-interface.md), [wrappers around every hook](../../platforms/bricks/l1-bedrock-handoffs.md#2-wrappers-around-every-hook)).

**Restart routine (package 0, `0xffe56a04`; established for the stores, read in full).** In order: store the reason argument at `0x30101800`; call the watchdog arm routine (call at `0xffe56a58`); test `SYPCR` (`0xffe56a5c` to `0xffe56a6c`) and execute `HALT` if the watchdog is still off. Otherwise, when the reason is 1, overwrite the first vector-table words at `0x30100000` and `0x30100400` (`0xffe56a74` to `0xffe56a8c`), then store the image argument in the retained record at offset `0x18` (`0xffe56a90`), and stop servicing the watchdog so that it resets the chip. On the `HALT` path the store at offset `0x18` never happens. The argument comes from the caller, not from the operator. The `reboot_l1` request passes the running-bank word, the bank the program executes from, and the loader tries that word first at the next reset, so a controller restart asks for the bank already running (package 1 established; the package 0 request caller passes the counterpart word, inferred). The other package 0 call sites pass 0 or a value they hold, and so leave offset `0x18` clear or name another image (U19).

**Reset cause (established, `0xffe56964`, called in board set-up).** It creates the retained record if the marker is absent, copies the word at `0x30101800` into record offset `0x24`, reads `RSR` (`+0x40`), stores "bit 5 set" at record offset `0x1c`, and writes the byte back to clear it. A restart request (`reboot_l1`, request `0x4002`) leaves a reason word at `0x30101800`, arms the watchdog if needed and spins with interrupts masked until the watchdog resets the chip ([board-boot-contract.md](../../software/firmware/l1/board-boot-contract.md), watchdog section; package 0 routine `0xffe56a04`).

## 5. Parallel port: the scan-chain interface

Established (package 1 `0xffe71d90`, `0xffe72254`; package 0 pairs at `0xffe71ee0`). The data-direction byte (`+0x1c5`) is cleared at board set-up. The scan set-up (`0xffe71ee0`, run after the UART set-up) clears `PAR` bits 5:4, writes the data byte (`+0x1c9`) `0x31`, the direction byte `0xfe` (bit 0 input, bits 1 to 7 outputs), then the data byte `0x38`, `0x28`, `0x38`, `0x30`; the scan code reads and writes the data byte afterwards. Pin roles from the firmware's own pin-print routine: bit 0 TDO (input), bit 3 PSI, bit 4 TRST, bit 5 TMS, bit 6 TCK, bit 7 TDI. The reset-release wrapper calls the reset-brick routine `0xffe72214` only when bit 7 of `SYPCR` (`MBAR+0x41`, the watchdog enable) is set (established, `0xffe4f17e`..`0xffe4f194`), so it runs on every brick once the watchdog is armed. While the scan-initialised word `0x30000044` is zero the routine touches no line and returns an error. Otherwise it pulses the port (`0xffe7219c`: data byte bit 3 set, bit 4 set, then `0x38`, `0x28`, `0x38`, `0x30`), calls the descriptor hook at `+0xc0` if one is stored (no C, I or R initialiser stores one, inferred) or else runs a scan chosen by type letter (operation `0x18` of `0xffe74474` with arguments `0`, `7` on C, `0xa`, `0xb` on I, `0`, `1` on R), and after a successful scan pulses the port again. The word `0x30000040` only turns on debug prints (established, `0xffe72214`..`0xffe72384`, jump table `0xffe722a8`).

## 6. Serial ports: on-chip UARTs and the quad UART

**On-chip UARTs.** The MCF5206e has two; the Linux header calls them UART0/UART1 at `+0x140`/`+0x180` and the manual UART 1/UART 2. The driver's port 1 selects the block at `MBAR+0x140`, port 2 the block at `+0x180` (`0xffe62de8` in package 1). Only port 1 is ever opened (the open routine `0xffe63130` has two callers, `0xffe54fec` for letter G and `0xffe55534`; `+0x180` is never registered).

| Port | Register block | C | I | R | Use |
|---|---|---|---|---|---|
| on-chip UART at `+0x140` | opened at 19,200 baud (`0x4b00`), vector `0x42`, level 6 | opened | opened | opened | the power-bay link: framed 8N1 packets with start byte `0xa0`, end byte `0xa5` and `0xaa` byte stuffing, addressed by the L1's rack and bay numbers ([power-bay-link.md](../../software/firmware/l1/power-bay-link.md)). Established: the UART set-up opens software port 1 and the power-bay task uses it. Inferred: software port 1 is the on-chip block, from the register base the driver adds for port 1 |
| on-chip UART at `+0x180` | never opened | - | - | - | unused |

On the letter `G` board the quad UART is not initialised (`CS4` is never programmed); the firmware instead opens the on-chip UART 1 at 38,400 baud, and that is the board's only serial port. For every other letter that opens UART 1 the rate is 19,200 baud. The vector is the UART's own (`UIVR` `0x42`) at level 6 in both cases. Established (read in the open call's argument; not re-read for this page).

The table of letters that leave this port closed is `0 4 7 8 9 A E Q V` (jump table at `0xffe554be`); C, I and R are not in it. The power-bay task itself is started for C, I and R (main task jump table at `0xffe1065e`, arm B).

**Quad UART at CS4 (`0x50000000`, established for the register use, part unknown).** Four channels at byte offsets 0, 8, 0x10, 0x18, each a 16550-style register set (`+0` data/divisor low, `+1` interrupt enable/divisor high, `+2` interrupt id/FIFO control, `+3` line control, `+4` modem control, `+5` line status, `+6` modem status, `+7` scratch). The probe clears line control, writes `0xa0 | channel` to each scratch register and reads all four back; a mismatch abandons the device. The enhanced register set (line control `0xbf`, then `+2` as the enhanced feature register `0x10`/`0xd0`/`0x1a`, `+4`/`+6` as Xon/Xoff characters `0x11`/`0x13`) is the 16C654 family's. The image does not name the part; an Exar `ST16C654CQ` is marked on the photographed C-brick ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick); established as a marking on that board, no data sheet held). The divisor is `clock / (16 * baud)` rounded with a 12,000,000 Hz clock (so 107,142 baud is divisor 7, 57,600 is 13, 38,400 is 20), and the interrupt line is external level 4 (vector 28, handler `0xffe63d44` in package 1 numbering) ([quad-uart-and-serial-links.md](../../software/firmware/l1/quad-uart-and-serial-links.md)). A model needs one more thing from that page: the FIFO control byte is `0x0f` or `0x8f`, and on a receive-trigger interrupt of a posted block read (not on the console) the handler takes the smaller of 56 and the outstanding request length in one burst without reading line status and counts them all, even past the bytes queued (established for the code, [quad-uart-and-serial-links.md](../../software/firmware/l1/quad-uart-and-serial-links.md)). A receive trigger below 56 bytes at `0x8f` would therefore let that read run past the data (inferred).

Port assignment by brick, decoded in package 0 from five jump tables indexed by the type character (`0xffe5506c`, `0xffe55158`, `0xffe5524e`, `0xffe553d6`, `0xffe554be`; the first three are indexed from `#` (`0x23`), the last two from `0` (`0x30`)):

| Software port | Quad channel | Baud (nominal/actual) | Flow | Client | C | I | R | Grade |
|---|---|---|---|---|---|---|---|---|
| 3 | 0 | 107,142 / 107,143 | software, `0x11`/`0x13` | RS-422 peer link | yes | yes | no | established for the port, channel, divisor and C/I/R membership (read entry by entry, see below); the actual rate is the divisor arithmetic with the 12,000,000 Hz clock, which gives 7 for 107,142 baud; that clock is inferred (U1) |
| 4 | 1 | 107,142 / 107,143 | software | RS-422 peer link | yes | yes | no | as the row above |
| 5 | 2 | 38,400 / 37,500 | none | L1 console | yes | yes | yes | established for the port, channel, divisor (20 gives 37,500) and membership |
| 6 | 3 | 57,600 / 57,692 | automatic RTS/CTS | link to the node processor | yes | no | yes | established for the port, channel, divisor (13 gives 57,692) and membership |

Table membership read entry by entry (established): quad UART initialised for `# % & 0 1 2 4 7 8 9 = ? A C E I N P Q R T V X Y` (not G); console on port 5 for `# % 0 1 2 4 7 8 9 = ? A C E I P Q R T V X Y` (not `&` or N); peers on ports 3 and 4 for `# % 0 1 2 4 7 8 = ? C E I P Q T V X Y` (not R, 9, A); node link on port 6 for `0 1 2 4 7 8 9 A C E Q R V`. The peer-link routing is in [rs422-router.md](../../software/firmware/l1/rs422-router.md): a C-brick maps router slot 1 to device 3 and slot 9 to device 4, an I-brick slot 9 to device 3 and slot 10 to device 4, and an R-brick has no peer slots ([power-reset-ibrick-rbrick.md](../../software/firmware/l1/power-reset-ibrick-rbrick.md)). Which cable each port reaches is not visible to the image (U10). The console port and the peer ports are UART channels of the quad device; the node link is the fourth channel.

**USB device controller (C, R; `0x40000000`).** Probed by `0xffe6dcbc` (pairs with package 1 `0xffe6db6c`, same bytes): scratch register `+0x1b` := `0xb5`, revision `+0x18` read twice; revision `0x81` leaves the USB side inert, other values take the register-driven path ([usb-controller-registers.md](../../software/firmware/l1/usb-controller-registers.md)). The interrupt is external level 2 (`ICR2`), passed to the driver at `0xffe5559a`. This is the link to an L2 on these bricks; the I-brick has none.

## 7. NVRAM, log ring and clock (CS1)

**Layout (established, start-up `0xffe5b184`/`0xffe5b0d4`/`0xffe5abb4`, checks `0xffe5bdd0`, `0xffe5bdf8`).** 2 KB at `0x20000000`.

| Offset | Content | Grade |
|---|---|---|
| `0x000`..`0x007` | header: low nibble of byte 0 is the header version (1 when created), byte 1 the record-area offset in 8-byte units (1), byte 7 makes the 8-byte byte-sum zero. A header failing the sum, with version nibble 0 or offset 0, is rebuilt (`0xffe5b0d4`) | established |
| `0x008`..`0x077` | settings record, 0x70 bytes, last byte (`+0x6f`) the checksum; first-word bits 27:24 are the record version, stepped by a jump table from 0 to `0xa` | established |
| `0x078`..`0x0e7` | mirror of the settings record | established |
| `0x0e8`..`0x10b` | 0x24-byte log-control record: version byte (1 when created) at `+0xe0` of the record area, then four pointers at record-area offsets `+0xe4` start, `+0xe8` end, `+0xec` tail, `+0xf0` head, checksum at `+0x103` | established |
| `0x10c`..`0x12f` | mirror of the log-control record | established |
| `0x130`..`0x1e3` | 0xb4-byte record (authenticator keys, below), version byte 3 when created at record-area `+0x128`, checksum at `+0x1db` | established |
| `0x1e4`..`0x297` | mirror of that record | established |
| `0x298`..`0x7f7` | log ring: start pointer `0x20000298`, end pointer `0x200007f8`, 0x560 bytes | established |
| `0x7f8`..`0x7ff` | clock registers | established |

Offsets are device offsets; the "record area" starts at `0x20000008`. Checksums: each record's last byte is the two's complement of the byte sum of the preceding bytes (so the whole record sums to zero modulo 256); the header uses the same rule over 8 bytes. Start-up rule: a record failing its sum is replaced by its mirror and the mirror copied over it; with neither valid the record is zeroed, given its current version and a fresh checksum. If the log pointers are inconsistent (outside the ring or not equal to the ring bounds) they are reset to the ring bounds and the control record's checksum and mirror are rewritten (`0xffe5b836`..`0xffe5b8b2`, `0xffe5a8c0`). Settings number to byte mapping is in [settings-record.md](../../software/firmware/l1/settings-record.md) (read in package 1; the NVRAM routines pair as above). The 0xb4-byte record holds the entered authenticator keys (established, `0xffe53424`, `0xffe53514`, `0xffe5b6d0`..`0xffe5b752`):

| Record area | Content |
|---|---|
| `+0x128` | version, 3 |
| `+0x129`..`+0x12b` | six nibbles, settings 170 to 175 ([settings-record.md](../../software/firmware/l1/settings-record.md)) |
| `+0x12c` | setting `0x51`: the next key slot, 0 to 23 |
| `+0x12d`..`+0x12f` | setting `0x52`: one bit per slot, set when that key is disabled |
| `+0x130`..`+0x1d7` | setting `0x53`: 24 slots of 7 bytes, three big-endian numbers of 2, 2 and 3 bytes decoded from characters 3 to 7, 8 to 12 and 13 to 18 of the key (`0xffe52fc8`) |
| `+0x1db` | checksum |

Adding a key writes the next slot, clears its bit and advances the slot number modulo 24. A key found with its bit set is refused (`Key has been disable by clock setting change`, `0xffe535f2`). Setting the date earlier than it was sets all 24 bits (`0xffe1a776`..`0xffe1a792`). The key check also compares the numbers with the clock and refuses an expired key (`0xffe53700`..`0xffe53762`). Unknown: what settings 170 to 175 mean; no call with one of those numbers as a constant was found in package 0, so a computed-key reader or the other packages would settle it.

**Log writes (established).** Every log line is written at the head pointer in the ring; after each line the control record is re-summed and mirrored (`0xffe5aae4`..`0xffe5ab60`). Each line is timestamped, which reads the clock first (below). The ring therefore holds the banner before any serial port is open.

**Clock registers (established layout; part family inferred).** `0x200007f8` control: bit 6 is a read latch (set before a read, cleared after: `0xffe5e68a`, `0xffe5e776`), bit 7 write enable, low six bits the two century digits (the thousands digit of the year in bits 5:4 and the hundreds digit in bits 3:0; the register layout names them the century's tens and units); then BCD bytes at `0x7f9` seconds, `0x7fa` minutes, `0x7fb` hours, `0x7fc` day of week, `0x7fd` date, `0x7fe` month (bit 4 tens), `0x7ff` year. The read assembles `thousands*1000 + hundreds*100 + year`; the write adds 1900 to a broken-down year. The map is that of the 2 KB battery-backed RAM with calendar at the top of its window. The image never names the part; a DS1742W is marked on a photographed C-brick and its data sheet's register table is this layout ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick), U12).

**Clock register map in the 1.44.0 O300 body.** Read from the body of package 1 (`l1.bin` of `field_diags_sysco`, body sha256 `9db44f3bb06ec90475035781766e1ca7e924f15a0ed215cf855c1f491275fdd1`, load `0xffe00000`). The full read is the routine at `0xffe5e334`, the year-only read the routine at `0xffe5f074`, and the set routine is the block `0xffe5e5c4` to `0xffe5e74e`. Every access is one byte through an absolute address, and each BCD digit is split with a shift by 4 and a mask of `0xf`. Each row says what the code does to that byte; the meaning of the byte as a clock register is inferred from the layout, because the image never names the part.

| Address | What the firmware does with it | Grade | Source |
|---|---|---|---|
| `0x200007f8` | The control byte. A read sets bit 6 first so the calendar bytes stop changing, builds the year from bits 5:4 (thousands) and bits 3:0 (hundreds), and clears bit 6 again. A set sets bit 7 to open the write window, stores the two century digits in the low six bits and clears bit 7 at the end. The constant is also stored as the end pointer of the log ring | established (code); clock meaning inferred | at 0xffe5e33c, 0xffe5e342, 0xffe5e42e, 0xffe5e5d8, 0xffe5e740, 0xffe5a740 |
| `0x200007f9` | Seconds in BCD. A read takes the tens digit from bits 6:4 and the units from the low nibble. A set first clears the whole byte, so bit 7 always ends up 0, then ors in the tens digit shifted left by 4 and the units | established (code); register meaning inferred | at 0xffe5e40e, 0xffe5e6fa, 0xffe5e706 to 0xffe5e724 |
| `0x200007fa` | Minutes in BCD, tens digit in bits 6:4. A set keeps bit 7 of the old byte and replaces the rest, so a flag in the top bit survives a time change | established (code); register meaning inferred | at 0xffe5e3ec, 0xffe5e6d0, 0xffe5e6d8 |
| `0x200007fb` | Hours in BCD, tens digit in bits 5:4. A set keeps bits 7:6 of the old byte and replaces the low six bits; the read masks the tens digit with 3, so the hour is held as a 24-hour count | established (code); register meaning inferred | at 0xffe5e3cc, 0xffe5e6a6, 0xffe5e6ae |
| `0x200007fc` | Day of week. Only the set routine touches it in this body: it keeps bits 7:3 of the old byte and replaces the low three bits with the weekday number it was handed. No routine of this body reads it back | established (code); register meaning inferred | at 0xffe5e726, 0xffe5e72e, 0xffe5e736 |
| `0x200007fd` | Date of the month in BCD, tens digit in bits 5:4. The read masks the tens digit with 3 and a set keeps bits 7:6 of the old byte | established (code); register meaning inferred | at 0xffe5e3ac, 0xffe5e676, 0xffe5e67e |
| `0x200007fe` | Month in BCD, tens digit in bit 4 only. A read masks the tens digit with 1, a set keeps bits 7:5 of the old byte and adds the month, counted from 1 | established (code); register meaning inferred | at 0xffe5e38c, 0xffe5e648, 0xffe5e650 |
| `0x200007ff` | Year within the century in BCD, both nibbles used. The read adds it to the century from `0x200007f8`; the year-only read at `0xffe5f074` uses just these two bytes. A set clears the byte and writes the last two digits | established (code); register meaning inferred | at 0xffe5e36a, 0xffe5e61a, 0xffe5f0ae |

## 8. The M-Bus and its devices

**Controller (established, `0xffe6cbf8`, `0xffe6d0fc`; package 0 pairs with package 1 `0xffe6caa8`, `0xffe6cfac`).** On-chip M-Bus module at `MADR` `+0x1e0`, `MFDR` `+0x1e4`, `MBCR` `+0x1e8`, `MBSR` `+0x1ec`, `MBDR` `+0x1f0` (offsets from the manual's chapter 13). Bring-up: `MBCR` := 0, `MFDR` := `0x13`, `MADR` := 0, `MBCR` := `0x80`; if `MBSR` bit 5 (bus busy) is set it writes `MBCR` := `0xa0`, reads `MBDR`, clears `MBSR` and `MBCR`, and retries up to 1000 times, logging the last two status values if the bus never frees. A transaction writes `MBCR` := `0xf0` and the address byte, continues in the level-6 interrupt (`ICR11`), uses `0xf4` for a repeated start, `0xe0` for receive, `0xe8` before the last byte and `0x80` to stop; there is no retry above the controller ([mbus.md](../../software/firmware/l1/mbus.md)). Status accepted when `(MBSR & 0xb2) == 0xa2`; otherwise -406, -401, -402 or -403, and -404 for no acknowledge. The M-Bus is started by the board identity routine, which calls `0xffe6cc98(6)` first (after the banner, section 11).

**Expander access (established, shared code at `0xffe65974`, `0xffe65bf4`).** Every expander is a single-byte device: a write sends the 8-bit wire address then one byte (the shadow with the masked bits replaced), a read sends the wire address with bit 0 set and returns one byte. The firmware sets every input bit to one in the byte it writes, as a quasi-bidirectional port needs (the Linux `pcf857x` driver describes the same convention; the part is not named in the image, so this is inferred). An input bit therefore reads as the level on its pin; a pin nothing drives is expected to read high through the part's weak pull-up (inferred, no data sheet held, U6). Power-on output state: the Linux driver writes ones "to match the reset state" of this chip family, so all outputs are expected high before the firmware's first write (established, public driver; the board's external pull-ups are not known). Whether a latch survives a reset of the controller is unknown: the firmware's restart path assumes it does (after a watchdog restart it reads the expanders and keeps their outputs when the brick looks consistent, section 11 step 11; established), and that holds if the part has no reset input, which would be settled by the PCF8574 data sheet (not held; `8574T` is marked on the photographed C-brick) and the board schematic for any reset wiring to the expanders. Each descriptor is 16 bytes: byte 0 access form (0 here), byte 1 bus segment, byte 2 the 8-bit wire address (`0xff` marks absent), byte 4 input-bit mask, byte 6 the value applied at cold start, byte 7 input bits whose changes are reported, +8 a change hook, +12 the name. "Wire" below is the 8-bit form and its 7-bit form.

**Bus segments (established).** Segment 0 is "no select". The C-brick registers a select hook (`0xffe452d0`, registered through `0xffe6c9fc`) that writes expander 0 (`BUS SELECT`, 7-bit `0x27`) with a value per segment, skipping the write when the shadow already holds it: segment 1 `0xff` (the shadow is cleared first so the write always happens), 2 `0x78`, 3 `0xb8`, 4 `0xd8`, 5 `0xe8`, 6 to 13 `0xf0` to `0xf7`; segment above 13 logs an error. The I-brick and R-brick register no select hook and use segment 0 only. The select device behind the values is not named (U11).

### 8.1 C-brick (letter `C`; descriptor initialiser `0xffe45504`, registration `0xffe453f8`)

The registration routine installs, in order: the select hook, 17 expanders (`0xffe455dc`), 11 identity EEPROM records (`0xffe456ec`), 7 monitor chips (`0xffe45770`), 20 supply records (`0xffe457c4`), one fan-control record (`0xffe459a4`), 3 tachometers (`0xffe459b0`), 4 temperature records (`0xffe459d4`), 8 PSC status rows (`0xffe45a24`), 2 port records (`0xffe459f4`), the display on expander 16, then the board's own initialisation (`0xffe4482c`, the PIMM and DIMM probe: U18), the cold-start check `0xffe4a83c`, a second board routine (`0xffe44ae0`) and the two interrupt-polling workers. Established from the table bytes; the array start addresses correct the arrays that [ip45-io-expanders.md](../../software/firmware/l1/ip45-io-expanders.md) lists for package 0, which cut some of them at the wrong entry.

Expanders:

| Idx | Seg | Wire (8-bit / 7-bit) | Input bits | Applied | Int bits | Hook | Name | Grade |
|---:|---:|---|---|---|---|---|---|---|
| 0 | 0 | `0x4e` / `0x27` | `0x00` | `0xff` | `0x00` | - | BUS SELECT | established |
| 1 | 2 | `0x42` / `0x21` | `0xff` | `0xff` | `0x00` | - | LED0 LOW | established |
| 2 | 2 | `0x44` / `0x22` | `0xff` | `0xff` | `0x00` | - | LED0 HIGH | established |
| 3 | 2 | `0x46` / `0x23` | `0xff` | `0xff` | `0x00` | - | LED1 LOW | established |
| 4 | 2 | `0x48` / `0x24` | `0xff` | `0xff` | `0x00` | - | LED1 HIGH | established |
| 5 | 2 | `0x4c` / `0x26` | `0xf1` | `0xff` | `0x00` | yes | COM CONTROL | established |
| 6 | 3 | `0x42` / `0x21` | `0x00` | `0x72` | `0x00` | - | BEDROCK CNTL 1 | established |
| 7 | 3 | `0x44` / `0x22` | `0x00` | `0x8a` | `0x00` | - | BEDROCK CNTL 2 | established |
| 8 | 3 | `0x46` / `0x23` | `0x55` | `0xdd` | `0x11` | yes | PORT CONTROL | established |
| 9 | 3 | `0x48` / `0x24` | `0xde` | `0xff` | `0xde` | yes | POWER CONTROL | established |
| 10 | 3 | `0x4a` / `0x25` | `0xff` | `0xff` | `0x00` | - | PIMM PSC | established |
| 11 | 3 | `0x4c` / `0x26` | `0x40` | `0xff` | `0x40` | yes | FAN CONTROL | established |
| 12 | 4 | `0x44` / `0x22` | `0x36` | `0xff` | `0x36` | yes | PIMM0 POWER | established |
| 13 | 4 | `0x42` / `0x21` | `0x3c` | `0xff` | `0x00` | yes | PIMM0 VCC OK | established |
| 14 | 5 | `0x44` / `0x22` | `0x36` | `0xff` | `0x36` | yes | PIMM1 POWER | established |
| 15 | 5 | `0x42` / `0x21` | `0x3c` | `0xff` | `0x00` | yes | PIMM1 VCC OK | established |
| 16 | 0 | `0x40` / `0x20` | `0x0f` | `0xff` | `0x07` | yes | DISPLAY CONTROL | established |

The names are the firmware's own log labels. Input-bit mask bits are never driven by the firmware; the applied value is written (ORed with the input bits) once at cold start. The write runs when the sanity routine at the end of registration returns nonzero, which it does at once when the restarted word is clear (any reset that was not a watchdog reset) and otherwise only if a read-back, supply or front-panel check fails (section 11, step 11). It is then read back once into the expander's last-read byte. Nothing compares that byte with what was written: the firmware needs only that the write and the read are acknowledged, and takes any value, which then serves as the previous value for the input poll's change detection. An error on the write or the read-back is not checked by the routine that loops over all expanders; that expander's interrupt-report set-up is skipped (package 1 `0xffe66234`, `0xffe66304`).

Identity EEPROMs (kind 1 board record, kind 2 memory serial-presence record; capacity is the configured length, not a probed size):

| Idx | Seg | Wire (8-bit / 7-bit) | Capacity | Kind | Name | Grade |
|---:|---:|---|---|---:|---|---|
| 0 | 0 | `0xa4` / `0x52` | 512 | 1 | NODE | established |
| 1 | 4 | `0xa8` / `0x54` | 512 | 1 | PIMM 0 | established |
| 2 | 5 | `0xa8` / `0x54` | 512 | 1 | PIMM 1 | established |
| 3 | 6 | `0xa0` / `0x50` | 256 | 2 | DIMM 0 | established |
| 4 | 7 | `0xa0` / `0x50` | 256 | 2 | DIMM 2 | established |
| 5 | 8 | `0xa0` / `0x50` | 256 | 2 | DIMM 4 | established |
| 6 | 9 | `0xa0` / `0x50` | 256 | 2 | DIMM 6 | established |
| 7 | 10 | `0xa0` / `0x50` | 256 | 2 | DIMM 1 | established |
| 8 | 11 | `0xa0` / `0x50` | 256 | 2 | DIMM 3 | established |
| 9 | 12 | `0xa0` / `0x50` | 256 | 2 | DIMM 5 | established |
| 10 | 13 | `0xa0` / `0x50` | 256 | 2 | DIMM 7 | established |

The generic EEPROM reader takes at most 32 bytes at a time within a 256-byte page: it puts the upper offset bits into the slave-address byte and sends the low offset byte before the receive phase, so offsets from 256 of a 512-byte record are read at the next wire address (established for the reader, [mbus.md](../../software/firmware/l1/mbus.md)). DIMM numbering follows the table order, so segments 6 to 13 carry DIMM 0, 2, 4, 6, 1, 3, 5, 7. Board record validation (common header sum, area sums, SPD byte-63 sum) is in [board-records.md](../../software/firmware/l1/board-records.md) and [mbus.md](../../software/firmware/l1/mbus.md).

Monitor chips (twelve bytes each; type 1 with the register layout of the LM78 family, a hint from the registers written):

| Idx | Type | Seg | Wire (8-bit / 7-bit) | Flags | Halfword at +4 | Name | Grade |
|---:|---:|---:|---|---|---|---|---|
| 0 | 1 | 2 | `0x58` / `0x2c` | `0x00` | `0x00a0` | NODE 0 | established |
| 1 | 1 | 2 | `0x5a` / `0x2d` | `0x00` | `0x0020` | NODE 1 | established |
| 2 | 1 | 2 | `0x5c` / `0x2e` | `0x01` | `0x0000` | NODE 2 | established |
| 3 | 1 | 4 | `0x5c` / `0x2e` | `0x00` | `0x0000` | PIMM0 A | established |
| 4 | 1 | 4 | `0x5e` / `0x2f` | `0x00` | `0x0000` | PIMM0 B | established |
| 5 | 1 | 5 | `0x5c` / `0x2e` | `0x00` | `0x0000` | PIMM1 A | established |
| 6 | 1 | 5 | `0x5e` / `0x2f` | `0x00` | `0x0000` | PIMM1 B | established |

Initialisation of each monitor (established, package 1 `0xffe6836c`; the monitor code pairs): register `0x40` := `0x80`, `0x43` := `0xdf`, `0x44` := `0x13`, `0x47` := low byte of the halfword at +4 (`0xa0`, `0x20`, or 0), then `0x40` := `0x03` unless descriptor flag bit 0 is set (monitor 2 has it set). Reads (type 1; package 1 `0xffe68954`, `0xffe684cc`, `0xffe67b54`, which package 0 pairs at `0xffe68c9c`, `0xffe68814`, `0xffe67e9c`): every reading is one register byte, and all values below are established from the routines.

| Channel | Register | Conversion |
|---|---|---|
| voltage 0 | `0x20` | byte x 0.0130 V |
| voltage 1 | `0x21` | byte x 0.0141 V |
| voltage 2 | `0x22` | byte x 0.0172 V |
| voltage 3 | `0x23` | byte x 0.0260 V |
| voltage 8 | `0x24` | byte x 0.0625 V |
| voltage 9 | `0x25` | byte x 0.0141 V |
| temperature 4 | `0x27` | signed byte, one degree Celsius per count |
| tachometer 6 | `0x28` | 1,350,000 / (count x divisor) |
| tachometer 7 | `0x29` | 1,350,000 / (count x divisor) |

Voltage channels 4 to 7 and above 9 are refused, and the factors are single-precision constants in the scale routine; that the printed volts are the byte times the factor rests on the call order (inferred). A tachometer count of 0 or `0xff` counts as no reading and leaves the result unchanged. The divisor is 1, 2, 4 or 8 from bits 5:4 (channel 6) or 7:6 (channel 7) of the byte written to register `0x47`, the low byte of the halfword at +4 above; the two start values `0xa0` and `0x20` both give 4 for the channels in use, so the speed is 337,500 / count. A C-brick fan at the nominal 2400 to 4100 rpm of [env-fan-power-margin.md](../../software/firmware/l1/env-fan-power-margin.md) therefore reads a count of about 141 down to 82 (inferred from that arithmetic). The rail and fan conversions are in [cbrick-ibrick-env-readings.md](../../software/firmware/l1/cbrick-ibrick-env-readings.md). The registers agree with the LM78/DS1780 map, and the public Linux `lm78` driver reads the same registers (`0x20` + n, `0x28` + n) with the same `1,350,000` rule and treats a count of `0xff` as a stopped fan; the part is not named in the image (U6).

`NODE 2` (flag bit 0 set) is initialised up to register `0x47` and never started: its configuration register stays at `0x80`. No supply, tachometer or temperature record names monitor 2, so the firmware takes no measurement from it. It reads the interrupt status registers `0x41` and `0x42` at each poll (zero is quiet) and writes register `0x19` as the margin of the `DIMM` supply (established, [cbrick-ibrick-env-readings.md](../../software/firmware/l1/cbrick-ibrick-env-readings.md) section 4). What a stopped chip answers for a conversion register is not visible to the image (U25).

Supplies (24-byte records; "nominal entry" indexes the 32-entry name and nominal-voltage table at `0xffe4e6e8`, entries 0 to 29 supplies, 30 `ALL`, 31 `NONE`; "enable" is expander index and mask, active low except supply type `0x17`, which no C-brick record uses):

| Idx | Nominal entry | Enable (exp idx, mask) | Monitor, channel | Name | Grade |
|---:|---|---|---|---|---|
| 0 | 8 48V (48) | 11, `0x80` | none | - | established |
| 1 | 20 VCPU (0) | 12, `0x01` | 3, 1 | PIMM0 VCPU | established |
| 2 | 20 VCPU (0) | 14, `0x01` | 5, 1 | PIMM1 VCPU | established |
| 3 | 15 2.5V (2.5) | 9, `0x20` | 1, 0 | DIMM | established |
| 4 | 15 2.5V (2.5) | 9, `0x01` | 0, 0 | - | established |
| 5 | 12 1.5V (1.5) | none | 0, 1 | - | established |
| 6 | 16 3.3V (3.3) | none | 0, 2 | 3.3V AUX | established |
| 7 | 16 3.3V (3.3) | none | 1, 2 | 3.3V L1 | established |
| 8 | 17 5V (5) | none | 0, 3 | 5V AUX | established |
| 9 | 9 12V (12) | none | 0, 8 | 12 BIAS | established |
| 10 | 21 SRAM (2.5) | 12, `0x08` | 3, 0 | PIMM0 SRAM | established |
| 11 | 12 1.5V (1.5) | none | 3, 9 | PIMM0 1.5V | established |
| 12 | 16 3.3V (3.3) | none | 3, 2 | PIMM0 3.3V AUX | established |
| 13 | 17 5V (5) | none | 3, 3 | PIMM0 5V AUX | established |
| 14 | 9 12V (12) | none | 3, 8 | PIMM0 12V BIAS | established |
| 15 | 21 SRAM (2.5) | 14, `0x08` | 5, 0 | PIMM1 SRAM | established |
| 16 | 12 1.5V (1.5) | none | 5, 9 | PIMM1 1.5V | established |
| 17 | 16 3.3V (3.3) | none | 5, 2 | PIMM1 3.3V AUX | established |
| 18 | 17 5V (5) | none | 5, 3 | PIMM1 5V AUX | established |
| 19 | 9 12V (12) | none | 5, 8 | PIMM1 12V BIAS | established |

Tachometers and temperatures:

| Idx | Monitor, channel | Name | Grade |
|---:|---|---|---|
| 0 | 0, 6 | LEFT | established |
| 1 | 0, 7 | CENTER | established |
| 2 | 1, 6 | RIGHT | established |

| Idx | Monitor, channel, offset | Grade |
|---:|---|---|
| 0 | 3, 4, 0 | established |
| 1 | 4, 4, 0 | established |
| 2 | 5, 4, 0 | established |
| 3 | 6, 4, 0 | established |

Both tables of every brick were re-read from the data (1.44.0 `l1.bin`, package 0 body at file offset `0x68`: C tachometers `0xffe459b0`, C temperatures `0xffe459d4`, I `0xffe469d8` and `0xffe469fc`, R `0xffe4a4f0` and `0xffe4a508`). A tachometer record is 12 bytes: monitor, channel, a pointer to the name string and a zero word. A temperature record is 8 bytes: monitor, channel and the offset word shown in the second table, zero in every row. The names are the three strings the pointers reach (established).

The temperature records name monitors 3 to 6 (the two PIMM sensors each); the tachometers sit on monitors 0 and 1. The 10-byte fan-control record is `01 0b 20 0b 00 1f 03 09 15 1f` at `0xffe459a4`; its fields are in section 8.4.

### 8.2 I-brick (letter `I`; shared initialiser `0xffe4676c` for `& I N P X Y`, registration `0xffe46028`, `I` branch at `0xffe4606a`)

The initialiser sets USB count 0, no soft-reset hook, no NMI hook, no power-down hook, reset hold `0xffe47ddc`, reset release `0xffe48370`. The registration installs 13 expanders (`0xffe467e8`), 2 EEPROMs (`0xffe468b8`), 3 monitors (`0xffe468d0`), 9 supplies (`0xffe468f4`), fan control (`0xffe469cc`), 3 tachometers (`0xffe469d8`), 2 temperatures (`0xffe469fc`), 7 PSC status rows (`0xffe46a7a`), 2 port records (`0xffe46a24`), the display on expander 12, and a one-entry reset table (`0xffe46a0c`, registered by `0xffe47ed8`). Everything is on segment 0.

| Idx | Seg | Wire (8-bit / 7-bit) | Input bits | Applied | Int bits | Hook | Name | Grade |
|---:|---:|---|---|---|---|---|---|---|
| 0 | 0 | `0x70` / `0x38` | `0x00` | `0xff` | `0x00` | - | POWER ENABLE | established |
| 1 | 0 | `0x72` / `0x39` | `0x20` | `0xff` | `0x00` | - | FAN SPEED | established |
| 2 | 0 | `0x74` / `0x3a` | `0xff` | `0xff` | `0x0f` | yes | POWER STATUS 1 | established |
| 3 | 0 | `0x76` / `0x3b` | `0xff` | `0xff` | `0xff` | yes | POWER STATUS 2 | established |
| 4 | 0 | `0x46` / `0x23` | `0x55` | `0xdd` | `0x11` | yes | PORT CONTROL | established |
| 5 | 0 | `0x48` / `0x24` | `0x00` | `0xd4` | `0x00` | - | XBRIDGE CONTROL | established |
| 6 | 0 | `0x4a` / `0x25` | `0x0b` | `0x7f` | `0x0b` | yes | PCI BUS1 SLOT1 | established |
| 7 | 0 | `0x4c` / `0x26` | `0x0b` | `0x7f` | `0x0b` | yes | PCI BUS1 SLOT2 | established |
| 8 | 0 | `0x4e` / `0x27` | `0x0b` | `0x7f` | `0x0b` | yes | PCI BUS1 SLOT3 | established |
| 9 | 0 | `0x42` / `0x21` | `0x7f` | `0x7f` | `0x0b` | yes | PCI BUS1 SLOT4 | established |
| 10 | 0 | `0x7c` / `0x3e` | `0x0b` | `0x7f` | `0x0b` | yes | PCI BUS2 SLOT1 | established |
| 11 | 0 | `0x7e` / `0x3f` | `0x0b` | `0x7f` | `0x0b` | yes | PCI BUS2 SLOT2 | established |
| 12 | 0 | `0x40` / `0x20` | `0x0f` | `0xff` | `0x07` | yes | DISPLAY CONTROL | established |

| Idx | Seg | Wire (8-bit / 7-bit) | Capacity | Kind | Name | Grade |
|---:|---:|---|---|---:|---|---|
| 0 | 0 | `0xa4` / `0x52` | 512 | 1 | POWER | established |
| 1 | 0 | `0xa8` / `0x54` | 512 | 1 | LOGIC | established |

| Idx | Type | Seg | Wire (8-bit / 7-bit) | Flags | Halfword at +4 | Name | Grade |
|---:|---:|---:|---|---|---|---|---|
| 0 | 1 | 0 | `0x58` / `0x2c` | `0x00` | `0x00a0` | POWER 0 | established |
| 1 | 1 | 0 | `0x5a` / `0x2d` | `0x00` | `0x0020` | POWER 1 | established |
| 2 | 1 | 0 | `0x5c` / `0x2e` | `0x01` | `0x0000` | POWER 2 | established |

| Idx | Nominal entry | Enable (exp idx, mask) | Monitor, channel | Name | Grade |
|---:|---|---|---|---|---|
| 0 | 8 48V (48) | 0, `0x01` | none | - | established |
| 1 | 9 12V (12) | 0, `0x04` | 1, 8 | 12V BIAS | established |
| 2 | 15 2.5V (2.5) | 0, `0x08` | 0, 0 | - | established |
| 3 | 16 3.3V (3.3) | 0, `0x10` | 0, 2 | - | established |
| 4 | 9 12V (12) | 0, `0x40` | 0, 8 | - | established |
| 5 | 17 5V (5) | 0, `0x20` | 0, 3 | - | established |
| 6 | 18 -12V (-12) | 0, `0x80` | 1, 9 | - | established |
| 7 | 16 3.3V (3.3) | none | 1, 2 | 3.3V AUX | established |
| 8 | 17 5V (5) | none | 1, 3 | 5V AUX | established |

| Idx | Monitor, channel | Name | Grade |
|---:|---|---|---|
| 0 | 0, 6 | LEFT | established |
| 1 | 0, 7 | CENTER | established |
| 2 | 1, 6 | RIGHT | established |

| Idx | Monitor, channel, offset | Grade |
|---:|---|---|
| 0 | 0, 4, 0 | established |
| 1 | 1, 4, 0 | established |

Expander 0 (`POWER ENABLE`, `0x70`/`0x38`) drives the seven switched supplies, active low: masks `0x01` (48 V), `0x04` (12 V bias), `0x08` (2.5 V), `0x10` (3.3 V), `0x40` (12 V), `0x20` (5 V), `0x80` (-12 V); bit `0x02` drives no supply and disables the fans when set (section 8.4). The 3.3 V and 5 V auxiliary supplies have no enable and are only monitored.

### 8.3 R-brick (letter `R`; initialiser `0xffe4a330`, registration `0xffe4a234`)

USB count 1; reset hold `0xffe49fe0`, reset release `0xffe4a1b4`; no soft-reset, no NMI, no power-up veto. The registration installs 8 expanders (`0xffe4a3bc`), 2 EEPROMs (`0xffe4a43c`), 1 monitor (`0xffe4a454`), 5 supplies (`0xffe4a460`), 2 PSC status rows (`0xffe4a4d8`), fan control (`0xffe4a4e4`), 2 tachometers (`0xffe4a4f0`), 1 temperature (`0xffe4a508`), 8 port records (`0xffe4a510`, named `A` to `H`), the display on expander 7, the sanity routine, one reset-table entry (`0xffe4a5d0`) and the two polling workers.

| Idx | Seg | Wire (8-bit / 7-bit) | Input bits | Applied | Int bits | Hook | Name | Grade |
|---:|---:|---|---|---|---|---|---|---|
| 0 | 0 | `0x72` / `0x39` | `0xe0` | `0xff` | `0xe0` | yes | POWER CONTROL | established |
| 1 | 0 | `0x44` / `0x22` | `0x00` | `0x00` | `0x00` | yes | WIDGET PRESENT | established |
| 2 | 0 | `0x46` / `0x23` | `0x00` | `0xf1` | `0x00` | yes | ROUTER CONTROL | established |
| 3 | 0 | `0x48` / `0x24` | `0x55` | `0xd5` | `0x11` | yes | PORT HA CONTROL | established |
| 4 | 0 | `0x4a` / `0x25` | `0x55` | `0xdd` | `0x11` | yes | PORT BC CONTROL | established |
| 5 | 0 | `0x4c` / `0x26` | `0x55` | `0xdd` | `0x11` | yes | PORT DE CONTROL | established |
| 6 | 0 | `0x4e` / `0x27` | `0x55` | `0x5d` | `0x11` | yes | PORT FG CONTROL | established |
| 7 | 0 | `0x40` / `0x20` | `0x0f` | `0xff` | `0x07` | yes | DISPLAY CONTROL | established |

Each brick personality has its own expander array, so one 7-bit address names different expanders on different bricks: `0x24` is the XBRIDGE CONTROL expander on the I-brick (section 8.2) and PORT HA CONTROL here, and `0x39` is FAN SPEED on the I-brick and POWER CONTROL here. Both arrays use segment 0, so no segment tells them apart. Established: each array is a separate table installed by its own registration routine. Inferred: that only the registration routine for the board's own type character runs, which is why the two are not in conflict. The three expander arrays were re-read byte for byte from the package 0 tables at `0xffe455dc`, `0xffe467e8` and `0xffe4a3bc`, and the EEPROM, monitor and supply records of all three bricks from the tables at the addresses listed in each subsection; every row above matches.

| Idx | Seg | Wire (8-bit / 7-bit) | Capacity | Kind | Name | Grade |
|---:|---:|---|---|---:|---|---|
| 0 | 0 | `0xa4` / `0x52` | 512 | 1 | POWER | established |
| 1 | 0 | `0xa8` / `0x54` | 512 | 1 | LOGIC | established |

| Idx | Type | Seg | Wire (8-bit / 7-bit) | Flags | Halfword at +4 | Name | Grade |
|---:|---:|---:|---|---|---|---|---|
| 0 | 1 | 0 | `0x58` / `0x2c` | `0x00` | `0x00a0` | POWER | established |

| Idx | Nominal entry | Enable (exp idx, mask) | Monitor, channel | Name | Grade |
|---:|---|---|---|---|---|
| 0 | 8 48V (48) | 0, `0x01` | none | - | established |
| 1 | 9 12V (12) | none | 0, 8 | 12 BIAS | established |
| 2 | 15 2.5V (2.5) | 0, `0x04` | 0, 0 | - | established |
| 3 | 5 3.3V AUX (3.3) | none | 0, 2 | - | established |
| 4 | 6 5V AUX (5) | none | 0, 3 | - | established |

| Idx | Monitor, channel | Name | Grade |
|---:|---|---|---|
| 0 | 0, 6 | LEFT | established |
| 1 | 0, 7 | RIGHT | established |

| Idx | Monitor, channel, offset | Grade |
|---:|---|---|
| 0 | 0, 4, 0 | established |

Switched supplies on expander 0 (`POWER CONTROL`, `0x72`/`0x39`), active low: mask `0x01` (48 V) and `0x04` (2.5 V); mask `0x02` disables the fans when set (section 8.4). Expander 2 carries the router-type nibble (section 9).

### 8.4 Port, fan-control and status records

Established as table contents (bytes read), not as meaning. Field positions below follow the pattern across the three bricks and are inferred. The C-brick power-supply row and port-record formats have since been read elsewhere (U14 in [section 12](#12-unknowns-and-the-software-test-that-settles-each)).

Port records (24 bytes each; byte 0 an expander index, byte 3 a one-bit mask, name pointer at +8): the expander index and mask agree with the `PORT CONTROL` expanders of each brick, so these name per-port bits on them (inferred).

| Brick | Name | Expander idx | Byte 1 | Byte 2 | Mask |
|---|---|---:|---:|---:|---|
| C | NI | 8 | 0 | 6 | `0x04` |
| C | II | 8 | 1 | 6 | `0x08` |
| I | 10 | 4 | 0 | 5 | `0x40` |
| I | 11 | 4 | 1 | 5 | `0x80` |
| R | A | 3 | 1 | 1 | `0x02` |
| R | B | 4 | 0 | 1 | `0x04` |
| R | C | 4 | 1 | 1 | `0x08` |
| R | D | 5 | 0 | 1 | `0x10` |
| R | E | 5 | 1 | 1 | `0x20` |
| R | F | 6 | 0 | 1 | `0x40` |
| R | G | 6 | 1 | 1 | `0x80` |
| R | H | 3 | 0 | 1 | `0x01` |

Raw bytes of the other tables:

| Table | Address | Rows x size | Bytes |
|---|---|---|---|
| C fan control | `0xffe459a4` | 1 x 10 | `01 0b 20 0b 00 1f 03 09 15 1f` |
| I fan control | `0xffe469cc` | 1 x 10 | `01 00 02 01 00 1f 03 09 15 1f` |
| R fan control | `0xffe4a4e4` | 1 x 10 | `01 00 02 ff 00 00 02 00 00 00` |
| C PSC status rows | `0xffe45a24` | 8 x 6 | `09 04 01 02 04 00 09 04 02 08 10 00 09 03 03 40 80 00 0c 0a 04 10 20 00 0c 01 05 02 04 00 0e 0f 06 10 20 00 0e 02 07 02 04 00 0b 00 00 00 40 00` |
| I PSC status rows | `0xffe46a7a` | 7 x 6 | `03 04 01 04 08 00 03 05 02 01 02 00 02 03 03 01 02 00 02 03 04 04 08 00 03 02 07 10 20 00 03 06 00 00 80 00 03 00 00 00 40 00` |
| R PSC status rows | `0xffe4a4d8` | 2 x 6 | `00 02 01 40 80 00 00 00 00 00 20 00` |

Fan-control record (established from the `fan.c` routines, `0xffe4a9b4`..`0xffe4b830`; byte 6 unknown):

| Byte | Meaning | C | I | R |
|---:|---|---|---|---|
| 0 | device type: 1 expander, 2 monitor output, 99 no action | 1 | 1 | 1 |
| 1 | expander holding the fan-disable bit (`0xff` none) | 11 | 0 | 0 |
| 2 | disable mask; set disables, clear enables (`0xffe4b5d2`, `0xffe4b73e`) | `0x20` | `0x02` | `0x02` |
| 3 | speed expander or monitor index (`0xff` none) | 11 | 1 | `0xff` |
| 4 | speed field shift | 0 | 0 | 0 |
| 5 | speed field mask | `0x1f` | `0x1f` | 0 |
| 6 | not read by `fan.c`; meaning unknown (C and I have three speed-level values and R none) | 3 | 3 | 2 |
| 7, 8, 9 | values for speed levels 0, 1, 2 (`0xffe4b412`..`0xffe4b422`) | `09 15 1f` | `09 15 1f` | 0 |

On an expander the field written is the complement of the value, shifted and masked. The complement is kept in setting 5, with setting 4 set to 1, and start-up writes it back (`0xffe4b27c`..`0xffe4b2dc`, `0xffe4aed4`..`0xffe4af3c`). A monitor output takes the value as it is.

## 9. Lines that drive power, reset, NMI and the front panel

All are outputs of the expanders in section 8; the firmware names no downstream pin. Writes use the masked helpers `0xffe65e84(index, mask, value)`, set `0xffe65ef8(index, mask)` and clear `0xffe65f1c(index, mask)`; each sends the whole shadow byte once. Tick counts are kernel ticks (the 100 Hz timer at the inferred clock).

**C-brick (established, each hook read in package 0).**

| Line | Expander bit | Written by | Cold-start level | Grade |
|---|---|---|---|---|
| reset group, line a | `BEDROCK CNTL 1` (index 6) bit 0 | hold clears it last of four; release sets it third | low (`0x72` has it clear) | established |
| reset group, line b | `BEDROCK CNTL 1` bit 1 | hold clears it second; release sets it last | high | established |
| reset group, line c | `BEDROCK CNTL 2` (index 7) bit 0 | hold clears it third; release sets it second to last | low (`0x8a` has it clear) | established |
| soft reset | `BEDROCK CNTL 1` bit 7 | `softreset`: set, 10 ticks, clear (`0xffe445e8`); hold clears it first | low | established |
| NMI | `BEDROCK CNTL 1` bit 6 | `nmi`: clear then set with no delay (`0xffe4463c`) | high | established |
| strap bits | `BEDROCK CNTL 2` bits 3 to 7 | written once at release under mask `0xf8`; bit 6 is written 0 | `0x8a` | established |
| processor-module bits | `PIMM0 VCC OK`, `PIMM1 VCC OK` bits 7:6 | hold sets both, release clears both | not applied | established |

Reset hold (`0xffe44bd4`): for each processor-module type byte (`0x30000090`, `0x30000091`) other than `0xf` (which skips the compare), compare it with setting `0x56` or `0x57`; on a mismatch, log it and call `0xffe4e40c(0)` to reset the voltage margins, and when that returns zero store both type bytes into settings `0x56` and `0x57` (`0xffe44c80`..`0xffe44ca4`), so the next hold sees no mismatch; then refuse with -900 if the board-initialised byte at `0x30000098` is zero (the margin reset and the settings update happen before this refusal); clear the four lines in the order above; for each module run `0xffe44b48`. The `softreset` hook (`0xffe445e8`) and the `nmi` hook (`0xffe4463c`) make the same flag-byte test first and return -900 when it is zero; so do the two power entry points `0xffe44a90` and `0xffe44ab8`. The byte is established as follows: it is zero in the initialised-data image copied to RAM at start, and its only store in package 0 is at `0xffe44b18`, in the board's second routine (`0xffe44ae0`, called from the end of the registration at `0xffe454c8`, after the cold-start check). That routine sets it to 1 (logging at severity 9 first if it was already set), then applies the persistent per-processor disable settings `0x58` to `0x5b` to the four processor enable lines through `0xffe449e4` ([cbrick-node-reset-and-disable.md](../../platforms/bricks/cbrick-node-reset-and-disable.md)). So the reset, soft-reset, NMI and power hooks refuse until board registration has finished. Release (`0xffe44dfc`): strap write (`BEDROCK CNTL 2` under mask `0xf8`: bit 3 always, bit 5 when persistent setting `0x28` is nonzero, bit 4 when `0x29` is nonzero, bit 7 when `0x2a` is nonzero or, with the global word at `0x30000130` clear, when module record 1 is valid with a nonzero word at `+0x30`; setting `0x2b` is not read; section 10 says what the settings are), 10 ticks, clear strap bit 3, 10 ticks, set line a, 10 ticks, clear the module bits with 3- and 10-tick waits, set line c, set line b. Supply enables (active low): 48 V on `FAN CONTROL` (index 11) mask `0x80`; each PIMM's core supply on `PIMM0 POWER`/`PIMM1 POWER` (indexes 12, 14) mask `0x01` and its SRAM supply mask `0x08`; two 2.5 V rails on `POWER CONTROL` (index 9) masks `0x20` and `0x01`. The power-sanity and power-up sequences are in [power-reset-cbrick.md](../../software/firmware/l1/power-reset-cbrick.md) and [power-reset-ibrick-rbrick.md](../../software/firmware/l1/power-reset-ibrick-rbrick.md).

**I-brick (established).** `POWER ENABLE` as in 8.2. Reset lines: `XBRIDGE CONTROL` (index 5, 7-bit `0x24`) bits 0, 1 and 3 form the reset group, driven low by hold and raised by release (bits 1 and 3 together, then bit 0 ten ticks later); bits 2 and 4 are set by release from module records 1 and 2 and the port speed settings `0x2a` and `0x2b` (read at `0xffe48456` and `0xffe4848c`); bit 5 selects between the clocks of host ports A and B. Bits 6 and 7 are never written by hold or release; the cold-start write of `0xd4` is the only write that reaches them, and it drives both high. No soft reset, no NMI line.

A module record is an entry of the L1's table of neighbours: 0x70 bytes each from `0x30000a78`, filled by the neighbour handshake (not read), reached through `0xffe31f00(n)`. On an I-brick record 1 is the C-brick on host port A and record 2 the one on host port B (the `:1` and `:2` that `config` prints; inferred from [ibrick-io-topology.md](../../platforms/bricks/ibrick-io-topology.md)). Settings `0x2a` and `0x2b` are the I/O port A and B speed selections that `ioport a|b 400|600` sets: `ioport` prints value 0 as `400 MHz`, 1 as `600 MHz` and 2 and 3 as `ALT1` and `ALT2` (established, `0xffe30fd4`), and `(no attached C-brick, defaulting to 400 MHz)` when the record is absent. Release sets bit 2 (bit 4) when record 1 (2) is valid and its setting is nonzero, so a set bit is read as the faster port speed and not as an enable (inferred from the text; which XBridge pin it reaches is unknown, U5). Bit 5 comes from the helper at `0xffe480a4`. A port is acceptable when its module record names a neighbour of one of 17 brick type letters (the compute and I/O bricks that can host this one), or, for the type letter `%`, when a further check at `0xffe2d178` passes. Acceptable A alone gives bit 5 set, acceptable B alone gives it clear. When both are acceptable, setting `0x2c` (`ioport clksrc a|b`, the clock source preference) decides: nonzero picks A unless port A's status byte (read through `0xffe4f8d0`) has bit 0 clear and port B's has it set, and zero picks B unless B's bit 0 is clear and A's is set. When neither is acceptable it logs `Neither port is okay for UST clock selection` and follows setting `0x2c` alone (nonzero gives set). The reader at `0xffe47fd8` prints `A` for a set bit and `B` for a clear one, so a set bit selects the clock arriving on host port A and a clear bit the clock on port B (established for the logic). What the status bit means and what the two clocks are electrically is unknown, and so is what `UST` stands for; a vendor document naming the term or the XBridge board schematic would settle it (U5).

**I-brick PCI slot power.** The I-brick registration calls `0xffe487c0` (`0xffe465b0`) with two bus rows at `0xffe46a54` (`00 01 04 00`, `04 02 02 01`: first slot row, bus, slot count, a flag), six 5-byte slot rows at `0xffe46a5c` (expander index, bus, slot) and the float 87.5 (established). Powering a slot (`0xffe49580`..`0xffe49626`) returns -304 when bits 1:0 of its expander both read 1, and, unless setting `0x6a` is nonzero, -305 when the powered slots plus this one exceed 87.5; otherwise it clears bit 2. A slot counts 7.5, 15 or 25 for bits 1:0 of 0, 1 or 2 (table `0xffe49da8`); the sum (`0xffe489e4`) skips a slot with bit 2 set and counts 25 for one it cannot read (established; the direction of the soft-float compare is inferred). These are watts decided from the two presence pins (inferred; 007-4240-002 pp. 127 to 131).

**R-brick (established).** `POWER CONTROL` bit 3 (`0x08`) is cleared by hold. `ROUTER CONTROL` (index 2, 7-bit `0x23`): hold writes bits `0x0d` := `0x01` ("bits `M` := `V`" is the masked write helper `0xffe65e84(index, M, V)`: the bits in `M` take the matching bits of `V` and the other bits of the output byte stay as they were); release writes bits `0xf0` from persistent setting `0x3c` (a value outside the three accepted ones is replaced by `0xf` and stored), and then calls the supply-state routine `0xffe4c6ac`. Only if that returns nonzero does release go on: 10 ticks, set `POWER CONTROL` bit 3 (index 0, mask `0x08`, from the reset-table row `00 02 00 08` at `0xffe4a5d0`), 10 ticks, then step the router bits `0x0d` through `0x09`, `0x0d`, `0x0c` with 10 ticks between (`0xffe4a060`..`0xffe4a1a8`). On a zero return release ends after the router-type write and `POWER CONTROL` bit 3 stays as hold left it. Cold-start value `0xf1`. No NMI, no soft reset. Bits 3, 2 and 0 (mask `0x0d`) are the three bits that hold and release write, and bit 1 is never written. Release steps them through `0x09`, `0x0d` and `0x0c`, with `POWER CONTROL` bit 3 set before the first step; which router chip pins they reach, and which of them is the reset, is unknown (U5; the router board schematic or the router chip's data sheet would settle it).

**Router role (setting `0x3c`): what the L1 stores, reports and drives (package 0 of the 6.5.30 image; the R-brick release also read in package 2).** The setting is bits 7:4 of byte `+0x17` of the first NVRAM record ([settings-record.md](../../software/firmware/l1/settings-record.md)), so it holds a nibble.

- **Values the L1 accepts (established).** Three: `0xc`, `0xe`, `0xf`. The R-brick release (`0xffe4a060`; package 2 `0xffe69100`) takes the nibble from byte 0 of its reset-table row when that byte is nonzero (the R row, `00 02 00 08`, has zero there, so the setting is read: call `0xffe4a078`), compares the low byte with the three values (`0xffe4a086`..`0xffe4a094`; package 2 `0xffe69126`..`0xffe69134`) and, for anything else, uses `0xf` and stores it back to the setting (`0xffe4a0a2`). The record initialiser does the same check (`0xffe31594`..`0xffe315ca`), so an invalid stored value is repaired at start-up, before any release.
- **Names (established).** The `router` console command ([command-table.tsv](../../software/firmware/l1/command-table.tsv), entries 199 to 201 of table 1) sets `0xf` with `ordinary` (alias `ord`), `0xe` with `meta` and `0xc` with `repeater` (alias `rep`); the status form prints one of those three words for the stored value, or a line carrying the raw value for anything else (display routine `0xffe19f08`, value dispatch from `0xffe1a026`, three-way compare at `0xffe1a032`). A set stores the value through the setting setter (`0xffe1a09e`) and prints a notice that the change takes effect at the next power-up or reset; it does not touch the expander. The command is offered for brick types `1 2 6 R @ D` only (the set letters in the table row), and it is separate from the `router 6 port`, `8 port` and `service` forms, which use setting `0x3d` and are not a role.
- **Pins (established for the write, inferred for the electrical meaning).** Only the R-brick release drives it: `ROUTER CONTROL` (index 2) bits 7:4 receive the nibble, by the masked write under mask `0xf0` (`0xffe4a0b8`..`0xffe4a0c4`; package 2 `0xffe69164`). Bits 3:0 are not part of it. Cold start applies `0xf1` (nibble `0xf`, "ordinary"), hold leaves bits 7:4 as they were, and the next release rewrites them, so a role change reaches the pins at the next release and not before (inferred from the order of the two hooks). In packages 0, 1, 2 and 3 the encoded getter and setter calls with argument `0x3c` are the display, the record initialiser and, in packages 0 and 2 only, the release; packages 1 and 3 have no R-brick release. Package 5 also calls the getter and setter with `0x3c` (sites in the last bullet) and was not decoded for this. The scan was for the encoded `moveq #0x3c`, push, call sequence, so a call through a computed register would be missed.
- **Which nibble bits distinguish the roles (established arithmetic).** `0xf` is `1111`, `0xe` is `1110` and `0xc` is `1100`: bits 7:6 are set in all three, bit 4 is clear only for meta and repeater, and bit 5 is clear only for repeater. So if the setting reaches a two-bit role field anywhere, only `ROUTER CONTROL` bits 5:4 can carry the difference (inferred: it assumes the nibble is the only route). Read as a number, bits 5:4 are `3` for ordinary, `2` for meta and `0` for repeater; the value `1` (nibble `0xd`) is never produced because the L1 rejects it. Which of those bits is wired to which strap input, and whether the chip inverts them, is not in the image (U21).
- **Reported to the host side (established for the store, unknown for the reader).** For brick types `6 @ D R` the record initialiser (arm at `0xffe3155e` of the type switch at `0xffe314da`; table of 55 words from `0xffe314f0`) copies the validated nibble into word `+0x2c` of the L1's own 0x70-byte table entry (`0xffe3159e`), so the configuration reply carries it; the same arm clears the partition word at `+0x3c` and setting `0x0e` for `R` and `D` only. The L2 keeps that word as byte `+0x0f` of its brick record and its route search does not read it ([l2/config-request-reply.md](../../software/firmware/l2/config-request-reply.md)). Nothing found in the L2 or L1 reads it (U24). This also settles part of what [l2-l1-conversation.md](../../software/firmware/l2/l1-conversation.md) leaves open for the partition field: an R-brick or D-brick L1 reports partition 0.
- **Roles the L1 can therefore report (established for the images read).** Ordinary, meta and repeater. For brick types `6 @ D R` a stored value outside the three is repaired at start-up (a zeroed record becomes `0xf`, so a never-written router brick reports ordinary); the raw-value print path of the `router` command can only be reached on the other types the command is offered for (`1`, `2`), which skip the repair.
- **Other writers and package 5 (detail in [router-role-setting.md](../../platforms/bricks/router-role-setting.md)).** Package 5 calls the getter and setter with `0x3c` at `0xffe1678a`, `0xffe1683e`, `0xffe1686e`, `0xffe43ecc` and `0xffe43f2c`; the three addresses in the pins bullet are `moveq` instructions inside those sites, and packages 3 and 5 have no further encoded `0x3c` call. The partition clear holds for `R` and `D` in packages 0 to 3; package 5 also clears for `-`, and only when the word is nonzero. Package 5 has no R-brick release hook, so a metarouter level never reaches a pin in any image that can drive one. A further writer exists: the task-14 event arm for code `0x66` (package 0 `0xffe33c50`) calls the setter with a key and value taken from the message, unfiltered; the only senders inside the L1 pass keys `0x7f` and `0x80`.

**Front panel (established for the bits; polarity inferred; carried from the package 1 reading, whose routines pair with package 0: the three LED routines at `0xffe51778`, `0xffe51830`, `0xffe518e4` and the change hook `0xffe51b3c`).** `DISPLAY CONTROL` (7-bit `0x20`, segment 0, input mask `0x0f`, change-reported bits `0x07`) is expander 16 on the C-brick, 12 on the I-brick, 7 on the R-brick. LED bits are the output bits `0x40`, `0x10`, `0x20`; a clear bit is the lit state (inferred from the state query). The change hook (package 1 `0xffe517b0`..`0xffe51c6e`) tests bits 0, 1 and 2 of the changed value: bit 0 is the power button (it calls the power-up or power-down routine), bit 1 the NMI button (on the brick types that have one) and bit 2 the reset button. Each press is refused, with a log line and a display text (`Pwr Btn Disabled`, `Reset Btn Disabled`), when its persistent setting is nonzero: `0x77` (decimal 119, byte `+0x2c` bit 0) for power, `0x78` (120, `+0x2d` bit 7) for NMI and `0x79` (121, `+0x2d` bit 6) for reset. The `button pwr|nmi|rst enable|disable` console command sets them ([command-table.tsv](../../software/firmware/l1/command-table.tsv); numbers as in [settings-record.md](../../software/firmware/l1/settings-record.md), where decimal is first and hex in brackets). Established for the tests and settings; which button a bit is wired to is inferred from the log strings.

The text display is a separate part on segment 0 at 7-bit `0x78` (wire `0xf0` write, `0xf1` read), with its reset on `DISPLAY CONTROL` bit 7 (inferred: the firmware pulses that bit around the display's start-up). After the reset the firmware does one read at `0xf1`: any acknowledged byte passes, and a value of `0x10` or more also installs the one-character write path. A line write is one plain write whose first byte is the command and the rest the text: `1` (line 1, 12 text bytes, 13 total), `2` (line 2, 13 total) or `6` (line 2 longer than the width, up to 72 text bytes, 73 total); the one-character form is `3` or `4`, a position byte and the character. The line writer pads to 12 characters. The part must acknowledge every byte; a failed write logs `Display write error`. Detail in [cbrick-env-pimm-display-usb.md](../../software/firmware/l1/cbrick-env-pimm-display-usb.md). Established for the framing; the display part itself is unnamed (U16).

The C-brick also has four `LED0/LED1 LOW/HIGH` expanders on segment 2 (7-bit `0x21`..`0x24`, all bits input-masked, applied `0xff`). They are inputs: the processor status LEDs of CPUs A to D, which the `leds` console command reads (published manual 007-4240-002 p. 251; established for the pin-to-CPU order, which this page does not decode).

**Power button, power state and the automatic power-up.** The task that sends `* power up` after start-up is created for `C 3 5 4 A 6 9 7 8 0 Q @ O B F H L` only; I and R come up with supplies off and bridges or router held in reset until a `power up` request arrives from their own console, an L2 over USB (R) or a C-brick over the peer link (I) ([power-reset-ibrick-rbrick.md](../../software/firmware/l1/power-reset-ibrick-rbrick.md)).

## 10. Persistent settings that the boot path reads

Settings 1 and 2 (rack, bay) from the first NVRAM record form the L1's own 16-bit address, `((setting 1 & 0x3ff) << 6) | (setting 2 & 0x3f)`, stored by `0xffe78464` at `0xffe10602`; setting 9 holds the brick-type character written by the identity routine; setting 16 the sub-type. Settings `0x56` and `0x57` (C-brick processor-module types) are read and written by the C-brick reset hold. The C-brick release reads `0x2a` (`0xffe44e1c`), `0x28` (`0xffe44e50`) and `0x29` (`0xffe44e66`) for its strap bits, and does not read `0x2b`. Setting `0x28` is the PIMM clock source (`pimm clksrc internal|external`; the console prints `internal` for a nonzero value), `0x29` the PIMM clock mode (`pimm clkmode synchronous|asynchronous`; `synchronous` for nonzero) and `0x2a` and `0x2b` the I/O port A and B speeds (`ioport a|b 400|600`), all established from the command handlers `0xffe19624` and `0xffe171bc`. The `pimm clksrc` and `pimm clkmode` forms are hidden from the short help; which strap pin each bit drives is not known (U4); the I-brick release reads `0x2a` and `0x2b` (`0xffe48456`, `0xffe4848c`). `0x3c` (router role) is read and, when invalid, written by the R-brick release (`0xffe4a078`, `0xffe4a0a2`), by the record initialiser (`0xffe31594`, `0xffe315ca`) and by the `router` command (`0xffe1a026`, `0xffe1a09e`); see the router-role paragraph in section 9. Setting `0x50` is not read by any brick hook; it is read by the power-up path at `0xffe53104` and by the host-command code (`0xffe1625e` and others), and the note [settings-record.md](../../software/firmware/l1/settings-record.md) holds its meaning (not re-read here). The full mapping is [settings-record.md](../../software/firmware/l1/settings-record.md).

## 11. Boot order and every access before the banner

"Banner" means the first log line the main task writes, `L1 booting 1.44.0` (format string `L1 booting %s\n` at `0xffe10a99`, version string at `0xffe10aa8`), formatted at `0xffe10592`. It goes to the log ring in NVRAM, not to a serial port: no serial port is open at that point. The front-panel text `L1 booting` is written later by the display driver (`0xffe5232e`). Everything listed under "before" is the complete set of device accesses on the path from reset to that call, in order; the later steps are listed so the order of the probes is on record.

**Before the banner (established).**

1. Reset: instruction fetch of the vector words at `0xffe00000`; `RAMBAR` write; loader reads (section 2): the retained record at `0x30101990` (read, possibly cleared), byte `0x10000040` (external cycle, MBAR not yet valid), the pointer table at `0xffe01000`, the 48-byte records of both banks, the bank bytes for the sums, the build-stamp strings; copy of 1 KB from flash to `0x30100000`; `VBR` write.
2. Program entry `0xffe10b02`: `RAMBAR` again; `MBAR` := `0x10000001`; call `0xffe54ebc(0x10000000)`.
3. Board set-up: the SIM, interrupt and `PAR` writes (section 3); the DRAM registers cleared; CS0, CS1, CS2 writes with the flash (1024 words at `0xffe00000` and `0xfff00000`) and RAM probes (`0x3001fffc` read, cleared, restored; `0x3007fffc` written all ones); CS3 to CS7 and `DMCR` cleared; `PADDR` (`+0x1c5`) cleared; reset-cause read and clear (`RSR`, `0x30101800`); 1 KB of vectors copied from `0xffe10004` to `0x30100000`; RAM `0x30000c10`..`0x300060e8` zeroed; `0xc10` bytes of initialised data copied from `0xffe7f114` to `0x30000000`; the timer routine run from RAM (section 4).
4. `VBR` := `0x30100000`, cache invalidate and enable (`CACR` `0x01000000`, then `0x80000000`), kernel start `0xffe4264c`. The kernel start path (`0xffe41300`..`0xffe44000`) contains no peripheral address and no `movec`; it creates the first task (`0xffe1040c`), which calls `0xffe56654` (a kernel object, no device) and the task create routine.
5. Main task `0xffe10570`: `0xffe5b184`, the NVRAM start-up: reads the 8 header bytes at `0x20000000` and checks the sum; if bad, rewrites the header (`0xffe5b0d4`); reads the record version nibble and dispatches; checks the settings record and its mirror and repairs from the mirror; checks the log-control and 0xb4-byte records the same way; validates the log pointers; every repair writes NVRAM and recomputes sums and mirrors.
6. The banner call `0xffe5b904(format, "1.44.0")` formats the line and calls the log writer `0xffe5a92c`, which first reads the clock (`0xffe5e674`: set read latch `0x200007f8` bit 6, read `0x7f8`, `0x7ff`, `0x7fe`, `0x7fd`, `0x7fb`, `0x7fa`, `0x7f9`, clear the latch) and then stores the text and a newline into the ring and rewrites the control record, its checksum and its mirror.

No serial port is opened and no M-Bus, USB, scan-chain or watchdog access happens before the banner. Two peripheral register writes do: step 3 clears `PADDR` (the register's reset value, so no direction bit changes), and the timer routine writes the second on-chip UART's output-port set and reset commands (`+0x1b8`, `+0x1bc`) to pulse the `RTS2`/`RSTO` pin. Cold-boot detail not settled: whether the reset-status byte read in step 1 returns the flash byte or a register (U3).

**After the banner, in order (established, main task `0xffe10570`).**

7. `0xffe549b0`: clears a 32-byte descriptor scratch at `0x30001e10`, sets the retained-record pointer if unset, reads the "restarted" word at `0x301019ac` (via `0xffe566e8`). This decides later whether the expander cold-start application runs.
8. Identity `0xffe55604`: start the M-Bus (`0xffe6cc98(6)`: create the bus lock, run the controller bring-up of section 8 directly, then clear `IMR` bit 11 to unmask the M-Bus interrupt); store the flash class from a read of `CSMR0` (`MBAR+0x68`: `0x000f0000` gives 1, `0x001f0000` gives 2); read board EEPROM record `0xff`; if the type is still `?` read record `0xfe`; records `0xfd` and then `0xfc` are read only when the type has become `%` (compare with `0x25` at `0xffe555be` in package 1; re-read and executed, [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md)), so a board where every read fails reads exactly `0xff` and `0xfe`. These four reserved record numbers resolve to M-Bus slave addresses on segment 0 through a four-row default table at `0xffe6be3c` (`0xffe6b0b8`): `0xff` wire `0xa4` (7-bit `0x52`), `0xfe` `0xa8` (`0x54`), `0xfd` `0xa0` (`0x50`), `0xfc` `0xac` (`0x56`), each 256 bytes. The decoded name string is compared by prefix: on record `0xff` `IP35` gives C, `KCARL1` G, `IP34` A, `POWERON` T, `X2PWR` Y, `NIPWR` `&`, `NPWR` N, `RPWR` R, `TWPWRIN` 6, `WS_INT_53` 9, `2U_INT_53` 7; on record `0xfe` `ROUTER` R, `PBRICK` P, `IBRICK` I, `XBRICK` X, `X2BRICK` Y, `PXBRICK` `#`, `IP45` 4, `PEBRICK` `%`, `2U_INT_53` 7; on record `0xfc` the name `BIC` gives `%`. If still unknown the stored setting 9 supplies the type. Then the type's descriptor initialiser runs (section 8) through `0xffe79ab8`. A type not in the supported set logs "Defaulting to 'unknown' brick type" and uses the blank board.
9. UART and USB (`0xffe55548`, calling `0xffe54f90`): CS4 write; quad UART probe and port opens (section 6); on-chip UART 1 open; if the USB count is nonzero CS3 write and USB probe; letter `6` only: second quad UART and USB slot 1. Console output starts here.
10. Parallel-port scan set-up (`0xffe71ee0`).
11. Board registration (`0xffe453f8` C, `0xffe46028` I, `0xffe4a234` R): installs the select hook, expanders, EEPROM records, monitors, supplies, fans, temperatures and ports and starts the display. All three then call `0xffe4a83c`: a sanity check (`0xffe4a7b0`) that returns nonzero at once when the "restarted" word is clear (every start that was not a watchdog restart) and otherwise runs its read-back, supply and display checks, returning nonzero only if one fails. Only when it returns nonzero is every enabled expander written once with its applied value ORed with its input bits and read back (`0xffe6664c`); a clean pass skips the write, so a restarted brick keeps its outputs (section 8.1); then the EEPROM scan of every registered record (board header, areas, SPD; `0xffe6bdfc`), the monitor initialisation (`0xffe69ca0`) and five more calls (established, `0xffe4a860`..`0xffe4a878`): `0xffe4e600` writes each supply's margin device according to its stored level (setting `0x14` plus the supply record's byte `+0x10`: levels 1 to 4 write the value in setting `0x82` plus that byte, level 0 a computed value), first disabling the expander interrupts of the power-controller status rows if supplies are on; `0xffe58340` enables those interrupts when supplies are on and disables them otherwise; `0xffe4ae94` restores fan speeds (section 8.4) and tachometer divisors; `0xffe50ab4` re-applies the port records whose state is 2 or higher; `0xffe52244` initialises the display. Each registration routine then adds handlers to the two interrupt poll groups of section 3: `0xffe6c15c` registers into the level-1 group and `0xffe6c0d4` into the level-6 group (each brick registers `0xffe66798` at level 1 and `0xffe69a80` at level 6, with the two byte arguments stored in the entry: C-brick `0`, `0xf` and `0`, `6`; I-brick `2`, `0xb` and `0`, `1`; R-brick `0`, `6` and `0`, `0`; read at `0xffe454d8`, `0xffe465c8`/`0xffe46702`/`0xffe46764` and `0xffe4a30e`/`0xffe4a322`; the shared I-brick registration also has arms for other letters that register more entries). These are the last registrations on the I-brick and R-brick; the C-brick calls `0xffe544c8` after them (`0xffe454f8`), which writes bits `0x0e` of `COM CONTROL` (index 5): `0x04` for the serial UART mode, or, when setting `0x34` is nonzero, `0x0a` for the USB mode followed by a USB controller reset (established, `0xffe54250`, `0xffe543bc`). The C-brick runs its own board initialisation (`0xffe4482c`) before `0xffe4a83c`, and a second board routine (`0xffe44ae0`) after it (section 9).
12. The poll-group set-up (`0xffe6c2f4`, call at `0xffe106ce`) installs the level-1 service routine and unmasks external interrupts 1 and 6 (section 3). Settings 1 and 2 form the L1 address; request router, general, command, loopback, flash, peer-link, management and node-link tasks start; the type-specific start-up arm; the retained-record first-image word is cleared (`0xffe10764`) and then the watchdog is armed (`0xffe1076a`); the power-bay task starts for C, I and R; the display shows `L1 running`, or `L1 rebooted` when the restarted word is set.

**Idle task and halts (established, all five ColdFire packages of 1.44.0).** The idle task cannot run `STOP`: the word `0x4e72` occurs at no even offset in any of the five bodies (it occurs at 4, 4, 6, 6 and 8 odd offsets in packages 0, 1, 2, 3 and 5, where it straddles two instructions and cannot be fetched), so a processor with nothing to run keeps executing instructions, and only an interrupt that readies a task (the kernel tick on timer 1, the M-Bus, the UARTs, the external lines) moves it on. The only `HALT` words (`0x4ac8`) that can execute are the exception stub before the real vector table exists (package 1 `0xffe0083e`), the loader's end of line (`0xffe00b1c`) and the late-start guard in the restart routine, after the watchdog arm (`0xffe566bc` in package 1; `0xffe56a6c`, `0xffe76ed0`, `0xffe69a08` and `0xffe78764` in packages 0, 2, 3 and 5; the routine's own spin comes later; the vector stub and loader end are at the same addresses in every package). Package 2 carries two more `0x4ac8` words (`0xffeab156`, `0xffeb42aa`) inside its relocation table, which are data. The log-severity names include `ALERT`; the text `Error reading the display I/O expander, %s.` (`0xffe520d4` in package 1) is printed from the display set-up at `0xffe50f1c`. An emulated run of the image against modelled devices, not a hardware capture, shows the first byte written to the quad UART console on a board where every probe fails to be the `A` of an `ALERT` line for that expander read, followed by lines for the board EEPROM probes and the missing serial number; this is inferred: it rests on that emulated run, and a static trace of the order of the console lines was not done.

## 12. Unknowns and the software test that settles each

| ID | Unknown | Why open | Test |
|---|---|---|---|
| U1 | Fitted processor clock, and whether timer 2's output is the quad UART clock | no image reads or states the clock; four derived constants agree on 48 MHz. **Part settled:** an oscillator marked `E 48.0000 C` sits beside the processor on a photographed C-brick ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick)); that it clocks the processor is inferred. The quad UART's 12 MHz source stays open | search the L2 root file system and kernel (`l2.bin`) and the IRIX host tools for a constant or message giving the L1 link or tick rate (107,142 or 57,692 baud, a crystal frequency); decode the divisor used for the same link on the L2 side and solve for the clock; trace the oscillator and timer 2 output nets of a board **Searched 2026-12:** the L2 never talks to the L1 over a serial link (it uses USB, [board contract](../../platforms/l2/board-contract.md)), so there is no L2 divisor to solve for, and the host tools carry no L1 baud constant; the published `uart` rows (Owner's Guide 007-4498-002, printed p. 204) are the L1's own report from its 12 MHz constant, which does not test the clock. Only the board schematic or a trace of the oscillator nets settles the rest. |
| U2 | Meaning of byte writes to `MBAR+0x07`, `+0x1b8`, `+0x1bc` | **Closed for the chip.** `+0x07` is the bus-master arbitration register (section 3). `+0x1b8` and `+0x1bc` are the second on-chip UART's output-port set and reset commands that drive the `RTS2` pin ([mcf5206e-peripherals.md](../../software/firmware/l1/mcf5206e-peripherals.md)) | closed; only the other four packages' use of the same writes is unchecked |
| U3 | What the loader's read of `0x10000040` returns before `MBAR` is written | **Chip side settled (established):** reset clears the `MBAR` valid bit, so the cycle is external; global `CS0` is asserted for it (manual 8-2, 9-8, 9-27), so the boot flash answers; only bit 5 is tested, in the loader and in the later reset-cause routine, in packages 0, 1 and 2. Board side, the flash address wiring: inferred. Outcome table for every retained-record state and reset-status byte: [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 5 (executed loader, all three packages). | closed except the wiring (inferred). The board-side flash address wiring would be settled by the board schematic's flash address nets on CS0, or by a flash data sheet showing the address lines the 1 MB and 2 MB parts leave unconnected (the boot read at `0x10000040` returns the byte at flash offset `0x40` only if no high address line differs). |
| U4 | Which Bedrock input each C-brick reset, soft-reset, NMI and strap bit reaches | the image labels only `BEDROCK CNTL 1/2` | search the IRIX kernel and PROM symbol and string tables and the L2 daemon for register or pin names that the `reset`, `softreset` and `nmi` commands correspond to; read the Bedrock (SHub-predecessor) register documentation in the SGI manuals for reset-control bits **Searched 2026-12:** the image names only the expander; the Bedrock reset-control register layout belongs to the Bedrock pages of the chips repository, not this one, so matching an expander bit to a Bedrock input needs the C-brick schematic; no software test remains here. |
| U5 | Which chip pins the I-brick `XBRIDGE CONTROL` and R-brick `ROUTER CONTROL` reset bits reach | same | same search for the XBridge and router control documents; compare the release order (bits 1 and 3, then 0) with the documented reset sequence **Searched 2026-12:** as U4; the R-brick role nibble's relation to the router chip is in [router-role-setting.md](../../platforms/bricks/router-role-setting.md) section 5 (the nibble and the router register's bits 23:20 are both four bits wide; the bit-to-pin mapping is a fit, not a read). The XBridge control bits of the I-brick have no such document held. |
| U6 | Fitted monitor, expander, bus-switch, EEPROM and quad-UART parts | no image names them. **Part settled for one C-brick and one R-brick:** `DS1780` monitors (three on the C-brick), a Philips `8574T` expander and an Exar `ST16C654CQ` quad UART are marked ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick)). The bus switch and the EEPROMs are not seen, and the I-brick and the Origin 300 are not photographed | photograph the remaining parts and boards; the data sheets for the PCF8574, DS1780 and ST16C654 are not held; decode the register traffic against their register maps and look for a distinguishing read the firmware makes, for example identification registers `0x3e`/`0x3f` |
| U7 | What drives external interrupt level 1 on these bricks (a live line, section 3), and whether levels 3 and 7 are used at all | level 1 has a handler, but the registered handlers read expanders and monitors through the bus and name no pin; no handler install for levels 3 and 7 | decode the level-1 registry handler (`0xffe66798`, registered on every brick) and list the expander input bits whose change they test, then match those bits to the interrupt outputs of the expanders in section 8; scan packages 0, 1, 2, 3 and 5 for any call of `0xffe42550` or `0xffe6c9a8` with vector 27 or 31 (relocated addresses in the other banks and packages) **Answered 2026-12 for the C-brick (established for the table):** the level-1 callback polls expanders 0 to 15 and reports changes only in `POWER CONTROL` (index 9, bits `0xde`), `FAN CONTROL` (11, `0x40`), `PIMM0 POWER` (12, `0x36`), `PIMM1 POWER` (14, `0x36`) and `PORT CONTROL` (8, `0x11`) ([power-up-reads-restart-and-polling.md](../../software/firmware/l1/power-up-reads-restart-and-polling.md) section 4); the level-6 poll group does the same for monitors 0 to 6. Which expander output pulls the pin is not visible and is wiring. Level 3 is installed only for the second quad UART (letter `6`) or USB slot 1, and level 7 by no package 0 path; the I-brick and R-brick tables and the other packages were not scanned. |
| U8 | What gates the reset-brick pulse sequence on C, I, R | **Closed:** `SYPCR` bit 7 and the scan-initialised word (section 5) | closed |
| U9 | Flash manufacturer and device codes | autoselect result unused. **Settled for the photographed C-brick:** `AM29LV160DT-120` (AMD, 2 MB, top boot); the public Linux driver table gives manufacturer `0x0001`, device `0x22c4` ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick)). The 1 MB boards are not photographed | a photograph of a 1 MB board; the AMD data sheet (not held); or search packages 0, 1, 2, 3 and 5 and `flashsc` for comparison constants against the two autoselect halfwords |
| U10 | Which cable each peer port reaches; C slot 1/9 against I slot 9/10 | selectors only | read the router slot tables and the neighbour handshake that fills the module records for the pairing **Not attempted** beyond the route above; which cable each peer port reaches is cable wiring, and only the slot tables or the owner's guide cabling pages give it. |
| U11 | The bus switch behind the C-brick `BUS SELECT` values | not named | read the user guide wiring text and look in IRIX for the same segment values **Partly answered 2026-12:** the segment values written to the select expander at `0x4e` are known (segments 2 to 5 clear one of bits 7:4, segments 6 to 13 write `0xf0` to `0xf7`) and which devices sit behind each ([cbrick-mbus-registration.md](../../software/firmware/l1/cbrick-mbus-registration.md) section 4); the switch part and the eight-way selector behind bits 7:4 are not named by any image, so a photograph or schematic would settle them. |
| U12 | NVRAM and clock part, battery-low flag | image uses only the register layout. **Settled for the photographed C-brick:** a `DS1742W-120+`; its data sheet (held, revision 6/13, Table 2) puts the battery flag in bit 7 of the day register (`0x7fc`) and the century in the low six bits of `0x7f8`. No routine of this body reads `0x7fc` back, so the flag is never tested ([behaviour.md](behaviour.md#fitted-parts-on-a-photographed-c-brick)) | closed for the photographed board; a photograph of the other boards would settle their part |
| U13 | Contents of the 0xb4-byte NVRAM record | **Closed** for the authenticator key table (section 7). Unknown: what settings 170 to 175 mean | find the computed-key callers of the settings getter `0xffe59fbc`, or constant-key callers in the other packages |
| U14 | The fan-control record fields, the power-supply-controller row format (`0xffe45a24`), the port-record format (`0xffe459f4`) | **Closed:** fan control in section 8.4; the power-supply table is eight six-byte records `{expander, supply-record index, VRM number, not-present mask, not-OK mask, flags}` ([cbrick-mbus-registration.md](../../software/firmware/l1/cbrick-mbus-registration.md), the "Pin meanings, completed" section); the port record is 24 bytes: expander index, nibble, second expander and mask, flags halfword at `+4`, name pointer at `+8` ([power-up-reads-restart-and-polling.md](../../software/firmware/l1/power-up-reads-restart-and-polling.md) section 5) | closed |
| U15 | Whether package 2's C, I and R tables equal package 0's | **Closed:** they do (section 1) | closed |
| U16 | Which part the front-panel text display is, and which CPU each `LED0/LED1` input bit shows | the bus framing is decoded (section 9); no part name or data sheet is held | a photograph of the display module's marking and its data sheet; for the LEDs, the C-brick schematic or the `leds` output with one CPU forced into a known state |
| U17 | The time of a kernel tick in real time | inferred 100 Hz | arithmetic once U1 is known: the timer 1 reference is `0x752f`, so a count is 30,000 timer clocks; with mode `0x1d` (the manual's layout, a hint: bus clock divided by 16, prescaler 1) a tick is 480,000 bus clocks, which is 100 Hz only at 48 MHz. Independently, read the millisecond-to-tick conversion in the firmware's sleep helper and compare its ticks-per-second constant **Searched 2026-12:** the delay helper takes a tick count (read in one of the other packages) and a millisecond conversion was not found; the 100 Hz figure stays arithmetic from the timer constants, so it holds only if U1 is 48 MHz. |
| U18 | The C-brick board initialisation (`0xffe4482c`), the I-brick table registration (`0xffe487c0`), the routines at the end of `0xffe4a83c` and the C-brick's last call `0xffe544c8` | **Closed:** `0xffe4482c` is the PIMM and DIMM probe (one read of PIMM PSC, then one 8-byte read at offset 0 of EEPROM records 3 to 10; [cbrick-mbus-registration.md](../../software/firmware/l1/cbrick-mbus-registration.md) sections 1 and 3, [cbrick-env-pimm-display-usb.md](../../software/firmware/l1/cbrick-env-pimm-display-usb.md)); the I-brick PCI tables are in section 9, the rest in section 11 | closed |
| U19 | What the package 0 callers of the restart routine pass as the image stored at retained-record offset `0x18` | the writer is found (section 2 step 4); the package 1 caller passes the running-bank word, package 0's callers were not read | read the callers of the package 0 restart routine and the argument each pushes **Answered 2026-12 (established for the call sites, inferred for the word):** the package 0 restart routine at `0xffe56a04` has 13 callers. Nine pass reason 1: `0xffe13d8e` and `0xffe3b700` pass the word at `0x300008fc`, which package 1's `reboot_l1` caller passes as the running-bank word ([image-layout.md](../../software/firmware/l1/image-layout.md) section 3.2; that it is the same word here is inferred); `0xffe2fa1e`, `0xffe3b678` and `0xffe5b0c0` pass 0; `0xffe3b6ce` and `0xffe3b850` pass a value the caller holds in a register; `0xffe3b78c` and `0xffe3b7ec` pass a word read from an indexed block, at offset 0 and `+8`. The other four pass reasons `0x3e6` (`0xffe56ad2`) and `0x3e7` (`0xffe58e9e`, `0xffe58eb2`, `0xffe58f28`) with image 0, so they leave offset `0x18` clear. This matches the package 1 callers. |
| U20 | Which reset sources can reach the loader between the jump and the clear at `0xffe10764`, and what the reset-status byte shows for them | The loader's byte is the flash byte for every source (the base register is invalid after any reset, so the read is external), so no source changes the loader's choice through the byte. Sources found in the program ahead of the clear: none arms a timeout; the severity-9 log path (for example a failed console UART open) calls the restart routine, which arms the watchdog itself and spins, so a restart can reach the loader before the clear. Executed, empty board: [empty-board-boot-path.md](../../software/firmware/l1/empty-board-boot-path.md) section 7. | closed for the byte (established chip side); the reset-source list is inferred from the routines named |
| U21 | Which chip inputs `ROUTER CONTROL` bits 7:4 reach, whether bits 5:4 feed a two-bit role strap the boot firmware reads, and in which polarity | the image labels only the expander; no board document is read | in the boot firmware image (`ip35prom.payload.bin`) find the read of the router-chip register at offset `0x50`, decode the two bits it tests and the role names it prints, and match the three L1 nibbles (`0xf`, `0xe`, `0xc`) to those values; search the router-brick and routing-chip manuals for the strap table **Partly answered 2026-12:** [router-role-setting.md](../../platforms/bricks/router-role-setting.md) section 5 fits the three values to the IP35 PROM's reading of router register `0x50` bits 21:20 (both four-bit fields, nested bits as the PROM needs); the pin mapping itself is not read from a board. |
| U22 | Whether bricks `6`, `@` and `D` drive any pin from the stored role | only the R-brick release writes the nibble to an expander; the other three keep it in table word `+0x2c` | list every load with displacement `0x2c` through the table pointer at `0x30000aa4` (and the record accessor `0xffe31f00`) in packages 0, 1 and 2, and every caller of the getter with argument `0x3c` that does not use `moveq` **Answered 2026-12 (established for the sites read, inferred for "nothing else"):** only the R-brick release writes the role to an expander, in packages 0 and 2; bricks `6`, `@` and `D` keep it in table word `+0x2c` and drive nothing from it ([router-role-setting.md](../../platforms/bricks/router-role-setting.md) sections 1 and 3). |
| U23 | Whether other releases and the ARM L1 images accept the same three values, encode them the same way and print the same three names | only the 6.5.30 ColdFire images were read | scan each other ColdFire image for the compare ladder (`moveq #-12` then add, two decrements) and the three-word name string; unpack the ARM images and search their `router` command for the same values **Partly answered 2026-12:** packages 0, 1, 2 and 3 accept the same three values and package 5 six, in the same encoding ([router-role-setting.md](../../platforms/bricks/router-role-setting.md) section 2); the ColdFire images of other IRIX releases and the ARM images were not scanned. |
| U24 | Who, if anyone, reads the role from table word `+0x2c` (L2 brick byte `+0x0f`, the `config` display, the boot firmware) | the L2 route search does not; the display routine was not read | read the L2 `config` printer for brick byte `+0x0f`; in the boot firmware find any use of the L1 configuration reply's word at record offset `0x2c` **Searched 2026-12:** the L2 route search does not use the word (L2 brick byte `+0x0f`, [config-request-reply.md](../../software/firmware/l2/config-request-reply.md)); the L2 `config` printer was not read, so only that printer and the boot firmware's use of the word remain. |
| U25 | What the second system monitor chip (NODE 2) returns from its conversion registers when it was never started | the initialisation stops before the start bit for NODE 2; the firmware reads only its status registers and writes one margin register | the DS1780 data sheet statement for the start bit clear, or a read of the chip on a board with a second monitor fitted |

## 13. RAM words by absolute address

The RAM words of the L1 that the per-topic notes describe, indexed by the address a routine uses so that each site can be looked up. Addresses are in the 0x30000000 RAM window. Every routine address is an instruction in the package 1 body (sha256 `9db44f3bb06ec90475035781766e1ca7e924f15a0ed215cf855c1f491275fdd1`, loaded at 0xffe00000), and each row says what the instructions at those addresses do. The same offset holds a different variable in other packages: sections 3, 4 and 9 give package 0 addresses, and the variables they name sit at other addresses here (the peripheral-base pointer `0x300002bc` in package 0 is `0x300002e8` here, the watchdog arm flag `0x300002e0` is `0x3000030c`, the timer routine's run-time address `0x30000234` is `0x30000260`, the module-record flag `0x30000130` is `0x3000015c`). The linked note carries the derivation.

| Address | What the word is and who touches it | Grade | Source |
|---|---|---|---|
| `0x30000040` | Head of the scan-interface state block, a debug word. The reset-hold routine at 0xffe7204c and the dispatch routine at 0xffe720c4 both test it and call the logging routine at 0xffe7a098 with a message when it is nonzero; the initialiser at 0xffe71d90 holds the block base in a register and writes the word after it. | established | at 0xffe72052, 0xffe72058, 0xffe720da, 0xffe71d96; [scan interface](../../software/firmware/l1/scan-interface.md) |
| `0x30000044` | The scan interface's initialised flag, the word after the debug word. The initialiser at 0xffe71d90 logs an error when it is already 1 and otherwise stores 1 at its end, and start-up calls it at 0xffe105ba. While the flag is zero the reset-hold routine returns 0 without touching any line, and the dispatch routine at 0xffe720c4 stores -2300 (0xfffff704) into its result slot and returns. | established | at 0xffe71d9c, 0xffe71e5a, 0xffe105ba, 0xffe7206a, 0xffe720f4, 0xffe720fa; [scan interface](../../software/firmware/l1/scan-interface.md) |
| `0x30000060` | First of two function-pointer words used by the scan-interface tap routines. Routines load it and call through it with `jsr (a0)` and several stack arguments, as at 0xffe76088 and 0xffe7609e. The base is also loaded as a register at 0xffe76292, which calls through the first word, and at 0xffe75f3a, which calls through the word at +4. | established | at 0xffe76088, 0xffe7617a, 0xffe75f3a, 0xffe76292; [scan interface](../../software/firmware/l1/scan-interface.md) |
| `0x30000064` | Second of the two function-pointer words used by the scan-interface tap routines. The routines that clock bits out and in load it by absolute address and call through it, as at 0xffe75ed8, 0xffe760ce and 0xffe76136. | established | at 0xffe75ed8, 0xffe760ce, 0xffe76136; [scan interface](../../software/firmware/l1/scan-interface.md) |
| `0x30000070` | Base of the state block of the packet layer, loaded by many routines. The routine at 0xffe78314 stores 1 or 2 at +0x0c (0xffe78330, chosen from a byte argument) and a 20-bit value at +0x10 (0xffe78350), which is the word at 0x30000080. | established | at 0xffe776e0, 0xffe7832a, 0xffe78330; [L2 request replies](../../software/firmware/l2/config-request-reply.md) |
| `0x30000080` | The word at +0x10 of the packet-layer block. The routine at 0xffe78314 stores its argument masked to 20 bits there at 0xffe78350, and the routine at 0xffe782b8 reads it by absolute address and ands it with another value. | established | at 0xffe78350, 0xffe782b8; [L2 request replies](../../software/firmware/l2/config-request-reply.md) |
| `0x3000009c` | Board byte of package 1 that starts at 0xff. The setter at 0xffe44ff4 calls the logging routine at 0xffe58380 when the byte is not 0xff and then stores its byte argument; other routines read it by absolute address at 0xffe4508a and 0xffe450e6. | established | at 0xffe45000, 0xffe45032, 0xffe4508a, 0xffe450e6; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x3000009d` | Board code byte of package 1. The test at 0xffe45060 subtracts 2, 3 and 4 in turn from the byte and returns 1 when any of them gives zero, otherwise 0; the byte is read by absolute address at 0xffe45066, 0xffe45372 and 0xffe454ec. | established | at 0xffe45066, 0xffe45372, 0xffe454ec; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x300000fc` | Base of a small record of package 1 whose first byte is a state number from 0 to 0xe, used as a jump-table index by the routine at 0xffe48698. The bytes at +1 and +3 start at 0xff and are stored once by the routine at 0xffe48394 (stores at 0xffe483dc and 0xffe4840e, each preceded by a log call when the byte is not 0xff); the routine at 0xffe48480 returns -2700 (0xfffff574) while +1 is still 0xff. | established | at 0xffe483a8, 0xffe48486, 0xffe4869e; [board contract](README.md) |
| `0x30000114` | Base of a record of word fields in package 1. The setter at 0xffe4a604 calls the logging routine at 0xffe58380 when the field at +0x10 is already nonzero and then stores its argument there (0xffe4a636); the routine at 0xffe4a6b4 does the same check on the field at +8; the check at 0xffe4a664 compares a byte argument with the word at +0 and branches on the result. | established | at 0xffe4a60a, 0xffe4a664, 0xffe4a6c4; [board contract](README.md) |
| `0x3000012c` | Count of the 24-byte records that the table at 0x30000128 holds in package 1. The loop at 0xffe4dcda skips its body unless the count is above zero and ends when the index reaches it (0xffe4dd1a); the routine at 0xffe4bd94 returns -501 (0xfffffe0b) when it is nonzero and -500 (0xfffffe0c) when it is zero. | established | at 0xffe4bd94, 0xffe4dcda, 0xffe4dd1a; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x30000130` | Pointer to an array with one byte per record of the table at 0x30000128. The loop at 0xffe4dce2 loads it, adds the record index and skips the record when its byte is zero; the same load recurs at 0xffe4dd9a in the second loop of the routine. | established | at 0xffe4dce2, 0xffe4dd9a; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x30000134` | Word with a getter at 0xffe4b7c0, which returns it and nothing else. The routine at 0xffe4dcc4 stores the value 5 at 0xffe4dd7c and passes the word to the routine at 0xffe33298; the code at 0xffe4e03c stores its own argument at 0xffe4e040 and passes it on the same way. | established | at 0xffe4b7c4, 0xffe4dd7c, 0xffe4e040; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x3000015c` | Global flag of package 1 tested by the routine at 0xffe4552c and by several others. When it is nonzero the routine calls the setting lookup at 0xffe59590 with argument 0x2a and sets its first result to 0x80 and its second to 0 if the lookup returns nonzero, otherwise to 0 and 4; when it is zero the routine decides from fields of the module record instead. The word is stored at 0xffe179fc. | established | at 0xffe45556, 0xffe179fc; [bedrock hand-offs](../../platforms/bricks/l1-bedrock-handoffs.md) |
| `0x30000234` | Word that the set-up routine at 0xffe54118 clears at 0xffe54136, after it has called the check at 0xffe59590 with argument 0x34 and run one of the two paths at 0xffe53ea0 and 0xffe5400c. The body refers to the word by absolute address nowhere else. | established | at 0xffe54118, 0xffe54136; [board contract](README.md) |
| `0x30000260` | Run-time address of the peripheral set-up routine whose flash image is at 0xffe7f344: board set-up copies the initial data block from 0xffe7f0e4 to 0x30000000 (loop at 0xffe54bbc) and then calls this address with the peripheral base as the only argument. The routine writes 1 to byte +0x1b8 of that base. | established | at 0xffe54ba6, 0xffe54bce, 0xffe7f344, 0xffe7f34e; [MCF5206e peripherals](../../software/firmware/l1/mcf5206e-peripherals.md) |
| `0x300002e8` | Pointer to the MCF5206e peripheral base. Routines load this word and index the registers through it, as the watchdog arming routine does at 0xffe562e4 and the identity initialiser at 0xffe55278; the peripherals note measures its offsets from the value the word holds. | established | at 0xffe562e4, 0xffe55278, 0xffe56600; [MCF5206e peripherals](../../software/firmware/l1/mcf5206e-peripherals.md) |
| `0x300002f4` | Function-pointer word of package 1. The small routine at 0xffe49624 stores the address 0xffe48370 in it, and the routine near 0xffe16b6c loads it at 0xffe16b7a, calls through it with `jsr (a0)` and tests the result. | established | at 0xffe4962e, 0xffe16b7a, 0xffe16b80; [serial-number requests](../../software/firmware/l1/serial-number-requests.md) |
| `0x300002f8` | Brick-kind byte of package 1. The getter at 0xffe557b4 returns it, the setter at 0xffe557c4 stores it, and start-up calls the setter with 0x3f at 0xffe79a0c. The prompt builder at 0xffe36ec4 tests the byte for 0x31 and 0x32 and picks the strings at 0xffe3887e and 0xffe38882, which read T1- and T2-. | established | at 0xffe557b8, 0xffe557cc, 0xffe79a0c, 0xffe36eec; [console behaviour](../../software/firmware/l1/console-behaviour.md) |
| `0x300002fb` | Flash-size class byte of package 1, three above the brick-kind byte. The identity initialiser at 0xffe55254 stores 1 at 0xffe552a0 when the chip-select-0 mask register, offset 0x68 of the peripheral base, reads 0x000f0000 and 2 when it reads 0x001f0000; the getter at 0xffe55824 returns the byte. | established | at 0xffe552a0, 0xffe55828; [flash and NVRAM records](../../software/firmware/l1/flash-nvram-and-image-records.md) |
| `0x3000030c` | Watchdog arm flag of package 1. The arming routine at 0xffe562d4 returns at once when it is zero, and otherwise clears it and writes the control byte 0xfe, a zero byte and the pair 0x55 then 0xaa at offsets 0x41, 0x42 and 0x43 of the peripheral base, so only the first call arms the watchdog. | established | at 0xffe562d8, 0xffe562e2, 0xffe562ee; [board boot contract](../../software/firmware/l1/board-boot-contract.md) |
| `0x30000368` | Base of a table of 32-bit entries in package 1, indexed by a counter times four. The message routine loads the base at 0xffe58526, 0xffe5855e and 0xffe585b6 and pushes the entry, with a format string at 0xffe5871c or 0xffe5872e, as arguments to the formatting routine at 0xffe7a55c. | established | at 0xffe58526, 0xffe5855e, 0xffe585b6; [console messages](../../software/firmware/l1/console-messages.md) |

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Address map](#3-mcf5206e-sim-memory-map-and-chip-selects), [peripheral registers](#4-timers-watchdog-reset-status) and the [bit layouts](registers.md) |
| reset values | [Reset state](behaviour.md#reset-state); state kept across resets: [What the L1 keeps](lifecycle.md#what-the-l1-keeps) |
| bring-up sequence | [Boot order and every access before the banner](#11-boot-order-and-every-access-before-the-banner); from mains: [Power-on from mains](lifecycle.md#power-on-from-mains) |
| interrupts | [External interrupt wiring](#3-mcf5206e-sim-memory-map-and-chip-selects) |
| DMA and descriptor formats | [The chip's two DMA channels, their registers and errata, and the scan that finds the image never using them](behaviour.md#dma-and-descriptor-formats); there is no descriptor format |
| byte order | [Byte order and access widths](behaviour.md#byte-order-and-access-widths) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Timing and ordering](behaviour.md#timing-and-ordering) |
| revision differences | [Revision differences](behaviour.md#revision-differences) |
| software expectations | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | Not applicable: the L1 has no framebuffer, pixel path or image arithmetic; its front-panel display is a two-line character module ([display notes](../../software/firmware/l1/cbrick-env-pimm-display-usb.md)) |
| algorithms | [Algorithms](behaviour.md#algorithms) |
| errata and driver workarounds | [Errata and workarounds](behaviour.md#errata-and-workarounds) |
| board wiring | [Board wiring](behaviour.md#board-wiring) |

Checklist: complete

## Used by

- [L1 in the Origin 300 PCI expansion chassis](../../platforms/bricks/l1-pci-expansion.md)
- [Router board records in the L1 EEPROM](../../platforms/bricks/router-board-records.md)
- [Tezro L1 brick identity](../../platforms/bricks/tezro-l1-brick-identity.md)
- [V-brick L1 controller: published sources](../../platforms/bricks/vbrick-l1.md)
- [L1 `env`, `fan`, `power`, `margin` and `pbay`: applicability, output, sensor tables](../../software/firmware/l1/env-fan-power-margin.md)
- [L1 firmware image layout: the 1.44.0 container, its ColdFire packages, how a controller picks and runs one, and what a C-brick needs](../../software/firmware/l1/image-layout.md)
- [I-brick and R-brick: what `power up`, `power down` and `reset` drive, and what reaches them](../../software/firmware/l1/power-reset-ibrick-rbrick.md)
- [Origin 300 L1 1.44.0: where each persistent setting lives](../../software/firmware/l1/settings-record.md)
- [The L2's side of the conversation with an L1](../../software/firmware/l2/l1-conversation.md)

## Cold read

Last read at 60b1aba47156 on 2026-12-24: 5 gaps fixed, 12 hardware-only, 13 model approximations listed below. Partial: what NVRAM settings 170 to 175, held in the 0xb4-byte record, mean (U13); what byte 6 of the fan-control record is for (section 8.4).

The model is the `sgi-l1-board` machine at sgi-origami 632d1149b12c (C-brick and I-brick; no R-brick). Its manual page is `docs/system/mips/sgi/hardware/l1-board.rst`.

- Core is QEMU's `m5206`, not an MCF5206e; clock is 48 MHz (U1); `CSCR0` resets to `0x3d9f` for unknown straps.
- Flash repeats every 1 MiB, so the `0x10000040` read returns offset `0x40` (U3); RAM and SRAM are zero at power-on and kept over reset.
- Flash is read-only: the command set on this page is not modelled.
- Quad UART: 64-byte FIFO, receive trigger of 56 bytes at level 10, no automatic RTS/CTS on the node link, no pacing, the four lines ORed onto level 4.
- No source on external levels 1, 2, 3 and 7, though this page has level 1 live (U7).
- Expanders start at `0xff` and keep their latches over reset; input pins read high except the few status pins the model holds low.
- Bus select is decoded bit by bit, so bytes the firmware never writes can enable several segments (U11).
- Monitors report fixed nominal voltages, temperatures and fan counts.
- Identity EEPROMs answer only the first 256-byte page of the 512-byte records.
- Display at `0x78` acknowledges everything and reads `0x00`; its reset bit is not wired (U16).
- USB controller has only revision (`0x13`, the part's is unknown), scratch and one enable bit.
- Clock is an M48T02 on host time: century digits are not part of the time and the RAM is not kept between runs.
- Scan chain is one TAP that captures the selected address; signal-link reset, NMI and soft-reset polarities are chosen (U4).

