# GIGAchannel cabinet system-controller status word

The GIGAchannel expansion cabinet reports its power and fan state as one 16-bit status word. The
word sits at offset `0xe0_0000` of widget 8, which is the cabinet's Bridge, in the second 2 MB chip
select of the Bridge's external-flash port. The cabinet's Crossbow (widget 0) only routes the access;
it does not hold the word. The node's IRIX kernel and BASEIO PROM read it there. The register, field
and constant layout is in
[devices/gigachannel_status/registers.toml](registers.toml), with the generated reference at
[devices/gigachannel_status/registers.md](registers.md).

Also looked up as: the XBOX, the Origin 200 expansion cabinet, the cabinet's system controller, the status
word at widget 8 offset `0xe0_0000`, the blower failure and backup supply notices, `xbox_rps`.

**How this was read.** Everything here comes from disassembly of shipped software: the IRIX 6.5.30 IP27
kernel, the BASEIO PROM 6.156 and 6.11, and the IP27 PROM 6.156 and 6.11. No image writes the word, so
nothing says what sets its bits. Each fact carries one of three labels. *Established*: the routine or
table was read in full in the binary and the claim follows from it. *Inferred*: a reasoned reading
from partial evidence. *Unknown*: no held source settles it. The three labels are used as the manual
pages define them.

## The word and how it is reached

- **Processor address.** The kernel and the BASEIO PROM form `(nasid << 32) + 0x9200_0000_08e0_0000`
  for the status word, where `nasid` is the node whose Hub reaches the cabinet. That is the uncached
  Hub I/O window for widget 8, at widget offset `0xe0_0000`. Established for the address the code
  forms. Which chip answers it is inferred: widget 8 is the cabinet's Bridge in every captured
  inventory (`ASIC BRIDGE Rev 4, (widget 8)`), and `0xc0_0000` to `0xff_ffff` of a Bridge is its
  external-flash port, whose first chip select holds the BASEIO PROM the IP27 PROM loads. Inferred.
- **Width.** Read as a 16-bit value. The kernel's read keeps only the low byte, so bits 8 to 15 do not
  reach any software decision. Established.
- **Access and reset.** The images only read the word. What a write would do is unknown. The reset
  value is unknown, and a read taken after firmware start-up is not a reset value. A model with no
  redundant supply fitted should answer `0`; that is inferred, not a measured value. Bit 6
  clear makes both programs treat the cabinet as having no redundant supply, and bits 0 to 5 clear
  report nothing, so `0` is the one value that leaves the console quiet and the inventory empty. A
  model that wants to show a fitted redundant supply sets bit 6 (`0x40`), which is established.
- **The rest of the chip select.** Only the halfword at `0xe0_0000` is read by any software. What the
  other offsets of that chip select return, and what any write does, is unknown: no shipped software
  touches them, and the Bridge's external-flash port is a generic window that gives no reason to expect
  the word to repeat. A model may answer the word at the one offset and treat the rest as unmapped; an
  answer repeated at every 16-bit position is the model's choice, not a page fact. Would be settled by
  the cabinet controller's firmware or a read of the other offsets on a real cabinet.
- **Crossbow identity.** Each node reads the 32-bit Crossbow identification word through its Hub. The
  BASEIO PROM forms the address as `(nasid << 32) + (widget << 24) + 0x9200_0000_0000_0004` with
  widget 0; the kernel loads from `(nasid << 32) + 0x9200_0000_e000_0004` (the defs constant). The
  kernel's address has `0xe0` in address bits 31 to 24 where the PROM's has none. Those bits are a window
  choice, not a different register: the kernel reaches widget 0 through the Hub's top big I/O window
  (window 6) because a fault in the Hub's processor interface makes the software use the top big window
  as a stand-in for small window 0. Each big window is 512 MB and the first starts 512 MB above the
  node's I/O base, so window 6 starts at 7 * `0x2000_0000` = `0xe000_0000`. The PROM uses small window
  0, whose offset is `0`. Both forms read the same Crossbow word, so a model that answers the word at the
  small-window address and forwards the big-window address to it serves both. Established for the
  arithmetic and the window choice (IRIX 6.5 kernel source headers read for their values, and the
  literal `0x9200_0000_e000_0004` in the image);
  that the Hub treats the two forms alike is established. The part field is bits 27 to 12. The kernel accepts part zero only. The BASEIO PROM 6.156 reads the word through a routine that
  catches a bus error and returns -1 for it, shifts the word right by 12, keeps the low 16 bits and
  accepts the result when it is `0` or `0xd000` (routine at `0xc000000011c4a84c`, shift at
  `0xc000000011c4a85c`, compares at `0xc000000011c4a86c` and `0xc000000011c4a874`). So `0xd000` is a value of the part field, not of the whole word: the word
  reads `0x0d00_0xxx` there, with bits 31 to 28 (the revision) ignored. A failed read gives -1, which
  matches neither value, so the PROM sees no cabinet. Established. Part `0xd000` is the part number of
  the crossbar built into the XBridge ASIC: that chip's specification (XBridge ASIC Specification,
  revision 0.5, section 4.3.8, page 71) defines its Crossbow identification register as revision in bits
  31 to 28 (counting from 1), part `0xD000` in bits 27 to 12, manufacturer `0` in bits 11 to 1 and a
  constant 1 in bit 0, and public Linux names the value `XXBOW_WIDGET_PART_NUM` ("Xbow in Xbridge").
  The kernel's Crossbow driver also names codes with part `0xd000` "Xbridge 1.0" and "Xbridge 2.0"
  (see the revision paragraph below). Established.
- **Crossbow revision.** Neither cabinet reader looks at bits 31 to 28: the kernel's cabinet test keeps
  only bits 27 to 12, and so does the PROM's. The kernel's general Crossbow driver does read them when it
  attaches to widget 0 (IRIX 6.5.30 kernel, attach routine `0xc000000000064c78`). It forms a code from
  the revision field plus the part field shifted left by 4. A code below 2 prints a level-4 warning,
  `DOWNREV Crossbow ASIC: rev <name> (code=<n>) at <path>`, and every code from 2 up attaches without
  a message. The name table has `1.0` for code 1, `1.2` for 3, `1.3` for 4, `2.0` for 5, `Xbridge 1.0` for
  `0xd0001` and `Xbridge 2.0` for `0xd0002`, and `unknown` otherwise, so code 0 prints `unknown` and
  code 2 (revision field 2, public Linux's `XBOW_REV_1_1`) has no name but is not warned about. A model that
  reports revision field 2 is therefore accepted silently by the shipped kernel. Established for the decode
  and the warning. Which revision a real cabinet's Crossbow carries is unknown; a `hinv -v` or boot log
  from a real cabinet that lists the Crossbow revision, or the cabinet's Crossbow documentation, would
  settle it. The IP27 PROM copies the revision field into the Crossbow's configuration record and does not test
  it (IRIX 6.5.7 PROM source, established for that release; the 6.156 image was not traced); the BASEIO PROM
  holds no Crossbow text.
- **IP27 PROM.** A byte scan of the IP27 PROM 6.156 payload and of 6.11 found no 64-bit address
  literal, no `lui` of the widget-8 high half and no immediate that forms it. The only hit in 6.11
  is a structure offset that is not an address. It is inferred that the IP27 PROM does not read the
  word. A scan cannot rule out an address built some other way.
- **BASEIO PROM 6.11.** The decompressed BASEIO PROM 6.11 image (banner `SGI Version 6.11 built
  01:15:22 AM Apr 27, 1998`, SHA-256 `da2ed5de42f29a777b94809c8dd17b57bd5026e1bbff782ae199f1110d677482`)
  holds neither redundant-power-supply line nor any Gigachannel text. It has no instruction pair that
  forms the status address, no shift-and-mask of the identification word, and no part test against
  `0xd000`. It does not read the status word and does not test the Crossbow part. Inferred: the scan
  looked for the strings and the instruction forms, and cannot rule out an address built some other way.

## Bits as the software reads them

The Rating column uses the three labels; [registers.toml](registers.toml) grades each bit the same way.

| Bit | Mask | Software's reading | Read by | Rating |
|---|---|---|---|---|
| 0 | `0x01` | Blower failure. The kernel prints `Gigachannel blower failure` on every poll while set, and starts the orderly shutdown once per boot. | IRIX kernel | established |
| 1 | `0x02` | Unknown event. The kernel prints `Gigachannel unknown system controller event` on every poll while set. | IRIX kernel | established |
| 2 | `0x04` | Unknown event. The kernel prints `Gigachannel unknown system controller event` on every poll while set. | IRIX kernel | established |
| 3 | `0x08` | Power supply over temperature. The kernel prints `Power supply over temperature` on every poll while set, and starts the orderly shutdown once per boot, the same as bit 0. | IRIX kernel | established |
| 4 | `0x10` | Backup power supply has taken over, redundancy lost. The kernel prints `Backup power supply kicked in - redundancy lost` once per boot, and the BASEIO PROM appends `Lost Redundancy` to its one redundant-supply line when bit 6 is also set (`Enabled` when bit 4 is clear). | IRIX kernel, BASEIO PROM | established |
| 5 | `0x20` | Manufacturing mode. The kernel prints `Manufacturing mode` once per boot. | IRIX kernel | established |
| 6 | `0x40` | Redundant supply fitted in the cabinet unit. The BASEIO PROM prints `Redundant Power Supply in Gigachannel unit on Module %M (%s)` while set, and prints nothing for the cabinet supply when clear. The kernel records the inventory item only at start-up. | BASEIO PROM, IRIX kernel | established |
| 7 to 15 | `0xff80` | No reading. Bit 7 is in the low byte the kernel keeps, but no reader tests it; bits 8 to 15 are dropped; the PROM tests only bits 4 and 6. | none | unknown |

The notice texts are the six strings of the kernel's notice table, read in full (table under
[the kernel's notice table](#the-kernels-notice-table-and-literal-addresses)); the text of each bit is
established. What each bit means on the cabinet is the software's expectation from those texts. The
texts for bits 1 and 2 are the same string, so software gives no way to tell those two events apart.
What hardware condition sets bits 1, 2 and 7 to 15 is unknown.

Two things to keep in mind. Bits 0 to 3 repeat their notice on every poll for as long as they stay
set. Bits 4 and 5 are reported once per boot, and the kernel's record for bit 4 never returns to
zero: it never looks at a cleared bit again after start-up, so a loss of redundancy that clears and
returns is not reported a second time.

## What the kernel does with it

The kernel starts one poll thread per cabinet node at start-up. Each thread waits one period, reads
the word and handles the bits above. The period and the shutdown delay are kernel tunables, not
hardware. The poll period is one minute. The poll loop (`0xc00000000003ff18`) multiplies its period tunable (60 in
the image) by 100 and hands the result to the kernel's `delay` routine, which converts ticks to time with
a tick of 10,000,000 ns, so the multiplier and the tick agree and the period is 60 s. Established for the
loop and `delay` in the 6.5.30 image. The tunable's default is a kernel configuration value, not hardware.
The first time bit 0 or bit 3 sets in a boot, the kernel asks init for an orderly shutdown, and if the system is
still up two minutes later it sends the module-controller reset text command and, if that fails,
writes a warm reset to the Hub port-reset register. The sequence is what the kernel does
(established by the routines named below); that init treats the signal as a shutdown request is
inferred. The Hub register's bits are given under [the warm-reset write address](#the-warm-reset-write-address).

## Further readings: PROM line, kernel tables and addresses

### What the BASEIO PROM prints for the cabinet supply, exactly

The BASEIO PROM's cabinet-supply line is produced by one routine. It first checks the machine-type word at physical `0x1000_0090`, then reads the node's widget-0 identification word and accepts part `0` or `0xd000` (the Crossbow test routine at `0xc000000011c4a84c`). If both pass it loads the status halfword at `(nasid << 32) + 0x9200_0000_08e0_0000` (load at `0xc000000011c4aa94`). With bit 6 set it prints one line, `Redundant Power Supply in Gigachannel unit on Module %M (%s)`, where `%s` is `Lost Redundancy` when bit 4 is set and `Enabled` when bit 4 is clear. With bit 6 clear it prints nothing for the cabinet supply. So there is one line, whose tail follows bit 4, not a separate lost-redundancy line. The path from the `hinv` command to this routine was not traced.

Rating: established. Source: BASEIO PROM 6.156 (payload above), code `0xc000000011c4aa4c` to `0xc000000011c4ab20` (routine extends to `0xc000000011c4ab74`), strings at `0xc000000011c91af8`, `0xc000000011c91b38` and `0xc000000011c91b48`.

### The kernel's notice table and literal addresses

The kernel's table of notices sits at `0xc000000001487590`: six 16-byte entries, one per bit 0 to 5, each a string pointer and a 32-bit flags word. Flags value 2 marks the bits that start the orderly shutdown (bits 0 and 3). The entries, in full:

| Bit | Text | Flags |
|---|---|---|
| 0 | `Gigachannel blower failure` | 2 |
| 1 | `Gigachannel unknown system controller event` | 1 |
| 2 | `Gigachannel unknown system controller event` | 1 |
| 3 | `Power supply over temperature` | 2 |
| 4 | `Backup power supply kicked in - redundancy lost` | 1 |
| 5 | `Manufacturing mode` | 1 |

Bits 1 and 2 share one string. Bit 4 and bit 5 have their own once-per-boot handling in the check routine, which tests those entries by index rather than by flags.

The status address is held in the kernel as one 64-bit literal `0x9200_0000_08e0_0000` at `0xc0000000015602a8`; a scan of the kernel text for global-pointer-relative loads of that literal finds two, at `0xc00000000003ffac` and `0xc00000000003ffe4`. Other literals the routines load: the machine-type address `0x9000_0000_1000_0090`, the widget-0 identification base `0x9200_0000_e000_0000`, the warm-reset address `0x9200_0000_0160_0008`. String addresses: `xscd%d` at `0xc00000000147dc58`, `Gigachannel System Controller[%s]: %s` at `0xc00000000147dc20`, `Shutting down the system` at `0xc00000000147dc00`, `Powering off the system.` at `0xc00000000147dbb0`, the reset-failure message at `0xc00000000147dbd0`, `xbox_rps` at `0xc00000000147e408`, `_detail_invent` at `0xc00000000147e198`, `XboxNasid` at `0xc00000000147d690`, and the text command `rst` at `0xc000000000428388`.

Rating: established. Source: IRIX 6.5.30 IP27 kernel (SHA-256 above); its global pointer is `0xc000000001565e70`, from the options record and the `_gp` symbol.

### Message levels per event

Levels the kernel passes to its error-message routine: bits 0 to 3 print at level 4 on every poll while set; bit 4 prints at level `0x401` when it newly sets; bit 5 prints at level 4, once per boot; `Shutting down the system` goes out at level 6; `Powering off the system.` at level 4; the `MSC Reset command failed.Doing warm reset` text is printed with the plain print routine, not at a level. 

What the console prints for each level comes from the kernel's message routine (`icmn_err_tag`, `0xc00000000020f224`). It keeps the low three bits of the level and jumps through an eight-entry table, one handler per syslog severity (0 emergency to 7 debug), which is the same numbering the shipped `cmn_err.h` and syslog headers use. Each handler prints its own prefix before the text:

| Level passed | Severity | Console prefix |
|---|---|---|
| 4 | warning | `WARNING: ` |
| 6 | informational (continuation) | none, the text follows directly |
| `0x401` | alert (1), plus the maintenance-needed flag `0x400` | `ALERT: `, then the availability tag `(MAINT-NEEDED):`, then the text |

The prefix strings `WARNING: ` and `ALERT: ` and the tag text `MAINT-NEEDED` are in the kernel's string pool next to `NOTICE: ` (level 5), which none of the cabinet messages use. So a blower failure, an unknown event, an over-temperature and manufacturing mode print as `WARNING: Gigachannel System Controller[xscd1]: ...`, the shutdown notice prints with no prefix, and the backup-supply notice prints as `ALERT: (MAINT-NEEDED): ...`. The prefix per level is established; the exact placement of the tag relative to the text, and whether the line reaches the console as well as the system log, were read in the handlers but not through the output routine, so the full rendered line is inferred.

Rating: established for the level-to-prefix mapping, inferred for the rendered line. Source: the kernel's status-check, shutdown and forced-reset routines (`0xc00000000003fd1c`, `0xc00000000003fcb8`, `0xc00000000003fc54`) and its message routine and tag routine (`0xc00000000020f224`, `0xc00000000020f0d4`), handler table at `0xc00000000044af50 + 0xe0`.

### Where the thread name in the notice comes from

The `%s` in `Gigachannel System Controller[%s]: %s` is the running thread's name when the running thread is a kernel thread, copied out of the thread record, and `xscd` otherwise. The poll thread is always a kernel thread, so the name reads `xscd` plus the node number plus one (`xscd1` for node 0). That the test selects kernel threads is inferred from the code.

Rating: inferred. Source: kernel status-check routine, string `xscd%d`.

### A bit 4 that is already set at start-up is never reported

At start-up the kernel stores `status & 0x10` in a per-node word (`0xc000000001571ff0 + 4 * nasid`). The poller prints the bit-4 notice only when the set bit differs from that word, so if bit 4 was already set when the first read was taken nothing is ever printed for it. The inventory record for the redundant supply is built with byte 4 equal to 1 when bit 4 was clear at start-up. A clear bit 4 is never examined afterwards, so the stored value never returns to zero and a loss of redundancy is reported at most once per boot and its return is never reported.

Rating: established. Source: kernel first-read routine (`0xc00000000003ffd8`) and status check (`0xc00000000003fd1c`).

### The inventory edge and record in full

The first read, with bit 6 set, adds a hardware-graph edge named `xbox_rps` under the vertex stored at offset `0x5150` of the node's per-node data, and attaches to it, as its `_detail_invent` label, a 16-byte inventory record of class `0x17`. Byte 4 of the record is 1 when bit 4 is clear (redundancy good) and 0 when it is set; the word at offset `0xc` is 1. 

The vertex at offset `0x5150` is the node vertex that the kernel marks when it builds the node's hardware-graph entry: the routine that marks a node vertex stores the vertex there. The node-add routine creates that vertex under the hardware-graph root at a path the board-path routine (`0xc00000000001e638`) formats as `module/<module>/slot/<slot name>/node`. The module part comes from the kernel's `%H` print conversion, which expands to `module/` and the decimal module number (the `%M` conversion gives the number alone). The slot name for a node board is `n` and the slot number, because the slot byte has no class bits set. So the edge is `/hw/module/<module>/slot/n<slot>/node/xbox_rps`, for example `/hw/module/1/slot/n1/node/xbox_rps`; the root vertex is the kernel's hardware-graph root, which public naming calls `/hw`. Established for the path format and the slot name, read from the routines named; the module number and slot number of a given node depend on the machine's configuration.

Class `0x17` is the shipped inventory header's redundant power source class (`INV_RPS`), whose record carries a flag byte at offset 4 (enabled), the class word at offset 8 and an "is connected to an xbox" word at offset `0xc`. `hinv` handles that class in one routine (`0x10009a24` in `/sbin/hinv` of the 6.5.30 media). It prints `Redundant Power Supply in <unit>Module <module> (<state>)`. `<unit>` is `Gigachannel unit on ` when the word at offset `0xc` is nonzero and empty otherwise; `<state>` is `Enabled` when byte 4 is 1 and `Lost Redundancy` otherwise. The kernel sets the word at `0xc` to 1, so a cabinet prints `Redundant Power Supply in Gigachannel unit on Module <module> (Enabled)` at first and `(Lost Redundancy)` after bit 4 sets. The BASEIO PROM prints the same text from its own read of the word, with `%M` for the module.

Rating: established for the `/hw` path and the `hinv` line. Source: kernel first-read routine (`0xc00000000003ffd8`), the hardware-graph helper it calls (`0xc000000000041674`), the node-add and board-path routines (`0xc000000000041a2c`, `0xc00000000001e638`), the slot-name routine (`0xc00000000003cc9c`), the node-vertex marking routine (`0xc0000000002c7318`), the print-conversion helper (`0xc00000000001f200`) and `hinv` of the 6.5.30 media (SHA-256 prefix `4f430d6c4da73656`).

### The warm-reset write address

The forced reset's fallback stores the 64-bit value `0x81` to `0x9200_0000_0160_0008`: widget 1's window on node zero plus `0x60_0008`. That is the position-independent path to the executing processor's own Hub, not necessarily node 0's; offset `0x60_0008` is the Hub network-interface port-reset register, where bit 7 sends a warm reset over the CrayLink port and bit 0 resets the Hub itself.

Rating: established. Source: kernel forced-reset routine; literal read from the global-pointer table at offset `-0x5e90`. The bit meanings are those of public Linux `arch/mips/include/asm/sn/sn0/hubni.h` (`NI_PORT_RESET`, `0x600008`: bit 7 sends a warm reset, bit 0 resets the whole Hub), which the IRIX source confirms.

### What the node number in the channel record steers

The channel record the kernel builds at start-up (`0xc000000001571d78`) begins with a 16-bit node number, set from `XboxNasid`. The module-controller command routine (`0xc000000000093f28`) takes the command text that `elsc_system_reset` formatted into the record (`rst`, sent with a checksum and a length byte), and hands it to the I2C master routine (`0xc00000000009654c`) as `(node number, slave address 8, buffer, ...)`. That routine forms the I2C controller's register address from the node number, as `(node << 32) +` a fixed register base (`0x9200_0000_01a2_0000` on node 0). So the node number selects whose I2C controller, and so whose module controller, receives `rst`: the node `XboxNasid` names, which is the one attached to the cabinet. The kernel's ordinary restart builds its record from the executing node's own number (`0xc000000000029814`), so it resets the module it runs on instead. Rating: established for the routing, established for what the controller does with `rst` (see [../../platforms/ip27/msc-controller-behaviour.md](../../platforms/ip27/msc-controller-behaviour.md)).

### The IP27 PROM scan, as run

The scan of the IP27 PROM payloads (6.156, SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, and 6.11, SHA-256 prefix `14e0d0a77b92`) was 4-byte aligned and looked for the 64-bit value `0x9200000008e00000`, for `lui` of `0x08e0`, and for `ori`, `addiu` or `daddiu` with immediate `0x08e0`. The only hit, in 6.11 at image address `0x1fc4b6e0`, is a `daddiu` of a structure offset, not an address.

Rating: inferred (negative result; a scan cannot rule out an address built another way).

The cabinet itself and how the IP27 PROM finds it are in [../../platforms/ip27/gigachannel-cabinet.md](../../platforms/ip27/gigachannel-cabinet.md).

## Unknowns

| Unknown | Why it matters | What would settle it |
|---|---|---|
| What sets the bits and when | Decides which states the word can reach | The cabinet's own controller firmware, or a capture of the word from a real cabinet |
| What sets bits 1 and 2 | The kernel gives both the same text, so software cannot tell them apart | The cabinet controller's firmware, or SGI service documentation for the cabinet |
| Meaning of bits 7 to 15 | Whether the word carries more than the software reads | A capture from a cabinet in a state that sets them |
| Reset value and writes | Whether the word survives a reset and whether software writes it | A capture straight after cabinet power-up, and the write path if one exists |
| What the rest of the chip select returns, and what a write does | Whether a model may leave the other offsets unmapped | The cabinet controller's firmware, or a read of the other offsets on a real cabinet |
| Which revision a real cabinet's Crossbow reports | Whether a model's revision field matches hardware; the shipped kernel accepts any value from 2 up silently | A `hinv -v` or boot log from a real cabinet that lists the Crossbow revision, or the cabinet's Crossbow documentation |

## Sources

- IRIX 6.5.30 IP27 kernel image, SHA-256 `cbdb02ea5d334ecac949a6524a363e6c945f94baf438d41e8d9248eda0377bdf`:
  disassembly of the status poll, the notice table, the message routine, the start-up and first-read
  routines, the module-controller command path and the data they read. Established.
- BASEIO PROM 6.156, the decompressed payload of the IO6 image, SHA-256
  `bf341a71821541233cb96459f6b99f6f4ecd2cf90f7e9321d918686ee6c25047`: disassembly of the cabinet
  supply line routine and the part test. Established.
- BASEIO PROM 6.11, the decompressed payload of the IO6 image on the 6.5 base media, SHA-256
  `da2ed5de42f29a777b94809c8dd17b57bd5026e1bbff782ae199f1110d677482`: string and instruction-form scans.
  Negative result, inferred.
- `hinv` from the 6.5.30 media, SHA-256 prefix `4f430d6c4da73656`: the inventory case for class
  `0x17`. Established.
- IP27 PROM 6.156, SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, and
  6.11: byte scans for the address forms above. Negative result, inferred.

## Start-up and per-bit rules

Read by disassembly of the shipped 6.5.30 kernel; the addresses are listed below the rules. Unless a rule
says otherwise, each is established.

- **Start-up.** A routine in the kernel's start-up table runs once, between the module-controller and
  partition set-up. It returns at once unless the machine-type word at physical `0x1000_0090` is nonzero and the
  tunable `ignore_xsc` is zero. It reads the PROM log variable `XboxNasid` of the running node, passes it to the
  controller-channel set-up with a 0x278-byte channel record, and for each node asks whether widget 0 is a
  Crossbow: the 32-bit identification word at `(nasid << 32) + 0x9200_0000_e000_0004`, part field bits 27:12 equal
  to zero. For each such node it reads the status word once and starts one poll thread. The kernel never changes
  `XboxNasid`.
- **First read.** With bit 6 set it adds an inventory edge named `xbox_rps` under the node's hardware-graph
  vertex and attaches a 16-byte inventory record of class `0x17`; the record's byte 4 is 1 when bit 4 is clear.
  With bit 6 clear it adds nothing. Either way it stores `word & 0x10` in a per-node word that the poller later
  compares with bit 4. The edge is expected at `/hw/module/<module>/slot/n<slot>/node/xbox_rps` and `hinv`
  prints `Redundant Power Supply in Gigachannel unit on Module <module> (Enabled)` (established; see
  [the inventory edge](#the-inventory-edge-and-record-in-full)).
- **Poll thread.** Named `xscd` plus the NASID plus one (`xscd1` for NASID 0), it loops forever: delay, then
  check. The first check is one full period after the thread starts.
- **Per poll.** The check reads the word with a 16-bit load, keeps the low byte and acts only on set bits 0 to 5
  in order; clear bits and bits 6 to 15 are never looked at. Every message is printed through the kernel's
  error-message routine as `Gigachannel System Controller[<thread>]: <text>`. Bits 0 and 3 repeat their message
  every poll and start the orderly shutdown if none has started this boot; bits 1 and 2 repeat their message;
  bit 4 prints once when it differs from the per-node word, then updates the inventory byte to "redundancy
  lost" (nothing changes if bit 6 was clear at start); bit 5 prints once per boot for the whole system. The two
  once-per-boot flags are single kernel variables shared by every cabinet node.
- **Message level.** Level 4 prints with the prefix `WARNING: `, level 6 with none, and level `0x401` with
  `ALERT: ` followed by the tag `(MAINT-NEEDED):` (see [message levels](#message-levels-per-event)).
- **Orderly shutdown.** At most once per boot it prints `Shutting down the system` at level 6, sends signal 2 to
  process 1 (init; that this asks for an orderly shutdown is inferred), and schedules the forced reset.
- **Forced reset.** If the system is still up when the timer fires it prints `Powering off the system.`, waits
  half a second, and sends the module controller the text command `rst`, the same request the kernel's normal
  restart makes. If that returns a negative value it prints `MSC Reset command failed.Doing warm reset`, waits a
  second and writes `0x81` to the Hub network interface's port-reset register through the executing
  processor's own Hub window (bit 7 warm reset over the CrayLink port, bit 0 reset of the Hub itself). The
  `XboxNasid` value in the channel record names the node whose I2C controller carries `rst`, the one attached
  to the cabinet; the kernel's ordinary restart uses the executing node (see [the channel
  record](#what-the-node-number-in-the-channel-record-steers)).

Kernel virtual addresses in the 6.5.30 IP27 kernel (SHA-256 under Sources), for a reader checking the readings
above: start-up routine `0xc00000000004006c` (start-up table entry `0xc0000000014d4160`); channel record
`0xc000000001571d78` (the set-up stores the node number and sets two more fields, at offsets `0x1b0` and `0x1b4`,
to -1 and 1; their meaning was not traced); first-read routine `0xc00000000003ffd8`; per-node word
`0xc000000001571ff0 + 4 * nasid`; poll-thread start `0xc00000000003ff64`; poll loop `0xc00000000003ff18`; per-poll
check `0xc00000000003fd1c`; shutdown routine `0xc00000000003fcb8`; forced reset `0xc00000000003fc54`; the
shutdown-started flag `0xc00000000155df78` and the bit-5 flag `0xc00000000155df7c`.

## Timing and ordering

The tunables are kernel variables, not hardware (values read from the image's data):

| Tunable | Image value | Use |
|---|---|---|
| `xbox_sysctlr_poll_interval` (`0xc00000000155ed14`) | 60 | poll period, times 100 ticks |
| `clean_shutdown_time` (`0xc00000000155ed10`) | 120 | delay before the forced reset, times 100 ticks |
| `ignore_xsc` (`0xc00000000155ed0c`) | 0 | nonzero disables everything above |
| `xbox_poll_pri` (`0xc00000000155e800`) | 90 | poll thread priority |

The poll loop multiplies the first tunable by 100 ticks and `delay` takes a tick as 10 ms, so 6000 ticks is
60 s (established, `0xc00000000003ff18` and `delay` at `0xc0000000001c7e1c` in the 6.5.30 image). The shutdown
routine multiplies the second tunable by 100 the same way and passes it to the kernel's `timeout` routine; that
`timeout` counts the same 10 ms tick is established, since `timeout` was not read. The word itself
has no timing contract: it is read, never written, and nothing says how soon after an event the cabinet changes it.

## Width and byte order

Software reads the word with a 16-bit load at the processor address above, and the kernel keeps only the low
byte, so bit 0 is `0x01` of the value the processor sees. Unknown: how the cabinet's flash-port data lanes carry
that value, which byte lane is the low byte on the cabinet side; would be settled by the cabinet Bridge's
external-flash port description or the cabinet's schematic.

## Error behaviour

Neither the kernel nor the BASEIO PROM checks for a failed read of the word, and neither writes it. Real
cabinets must answer it, because real GIGAchannel systems boot IRIX and print `hinv` (inferred). An emulation of
the cabinet that gave no answer made the BASEIO PROM's `hinv` take a bus error and IRIX 6.5.30 panic with a
CrayLink error, because the kernel's bus-error handler blamed the unconnected CrayLink port. That is emulation
behaviour, not hardware evidence; it shows only that the software has no handler for a missing word. What a write does, and what happens to a
read while the cabinet's controller is powered down, are unknown; would be settled by the cabinet controller's
firmware or a capture from a real cabinet.

## Interrupts

Software only polls the word. Unknown: whether the cabinet controller raises an interrupt when a bit changes;
would be settled by the cabinet controller's firmware or the Bridge and Crossbow interrupt wiring.

## Revision differences

- Crossbow identification: the kernel accepts part `0x0000` only. BASEIO PROM 6.156 accepts `0x0000` and
  `0xd000`; the IP27 PROM 6.156 accepts both and the IP27 PROM 6.11 `0x0000` only ([the cabinet page](../../platforms/ip27/gigachannel-cabinet.md#how-the-prom-detects-the-cabinet-and-the-per-node-variable-it-records)). The BASEIO PROM 6.11 has
  no part test and no status read at all (inferred from a string and instruction scan; see [the word and how
  it is reached](#the-word-and-how-it-is-reached)), so it prints no cabinet supply line. `0x0000` is the
  Crossbow and `0xd000` is the crossbar of the XBridge ASIC (see [the Crossbow identity bullet](#the-word-and-how-it-is-reached)).
  The revision field in bits 31 to 28 is not used by either cabinet reader (see the Crossbow revision bullet there).
- Cabinet Bridge: widget revision 4 (Bridge revision D), observed in three public inventories (see
  [the cabinet page](../../platforms/ip27/gigachannel-cabinet.md#cabinet-bridge-revision-and-inventory-positions)).
  Whether the word differs between cabinet revisions is unknown; would be settled by a capture from another
  cabinet revision.
- Releases read: IRIX 6.5.30 kernel and BASEIO PROM 6.156 read the word; IP27 PROM 6.156 and 6.11 and BASEIO
  PROM 6.11 do not (scan, inferred). No other release has been read; would be settled by repeating the poll-routine reading on another
  kernel.

## Board wiring

- The word is owned by the cabinet's Bridge, not by its Crossbow. Widget 8 is the Bridge, reached through the
  Crossbow's link 8; the word is at widget 8 offset `0xe0_0000`, the second external-flash chip select of that
  Bridge (a Bridge's external-flash window starts at `0xc0_0000`; the window layout is in the public Linux
  Bridge header). The first chip select, at widget 8 offset `0xc0_0000`, is the BASEIO PROM flash that the
  IP27 PROM loads (address form `(own << 32) | ((xbox << 32) + 0x9200_0000_08c0_0000)`; established by
  disassembly of PROM 6.156; see
  [the cabinet page](../../platforms/ip27/gigachannel-cabinet.md#the-cabinet-flash-address-the-loader-forms)).
- The cabinet is one Crossbow and one Bridge with four PCI slots and five XIO slots, joined to an Origin 200 CPU
  module by two XIO cables.
- The notices suggest the bits come from the cabinet's blower and power-supply sensors through its system
  controller (inferred from the notice text). Which sensor drives which bit, and the controller part, are
  unknown; would be settled by the controller's firmware or a board photograph and schematic.
- Unknown: whether any interrupt pin or GPIO carries a change in the word, and which pin or GPIO the cabinet's sensors use. Software only polls the word, so no image assigns one; would be settled by the cabinet schematic.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [The word and how it is reached](#the-word-and-how-it-is-reached) |
| reset values | Unknown: the word's value at reset (a read after firmware start-up is not one); would be settled by a capture straight after cabinet power-up, or the cabinet controller's firmware. Until then a model should answer `0` (no redundant supply, nothing to report), an approximation, since it is the one value that keeps both programs quiet |
| bring-up sequence | [Start-up and per-bit rules](#start-up-and-per-bit-rules) |
| interrupts | Unknown: whether the cabinet raises an interrupt when a bit changes (software only polls, see [Interrupts](#interrupts)); would be settled by the cabinet controller's firmware or the Bridge and Crossbow interrupt wiring |
| DMA and descriptor formats | Not applicable: a read-only 16-bit word, no bus master and no descriptors |
| byte order | [Width and byte order](#width-and-byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Bits as the software reads them](#bits-as-the-software-reads-them) |
| pixel formats and arithmetic | Not applicable: the word carries no pixel data |
| algorithms | [Start-up and per-bit rules](#start-up-and-per-bit-rules) |
| errata and driver workarounds | Unknown: no cabinet erratum or service bulletin is held (the kernel's once-only handling of bits 4 and 5 is a software quirk, in [Bits as the software reads them](#bits-as-the-software-reads-them)); would be settled by SGI service documentation for the GIGAchannel cabinet |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Used by

No software page touches this unit yet.

## Cold read

Last read at ee043a3f60b5 on 2026-12-24: 6 gaps fixed, 13 hardware-only, 6 model approximations listed below.

- Reset value: the model answers 0 by default. Partial: the value a real cabinet's word holds at power-up.
- Other offsets: the model repeats the word at every 16-bit position of the chip select. Partial: what the other offsets return on a real cabinet.
- Writes: the model logs and drops them. Partial: what a write to the word does.
- Static word: the model fixes the word at construction, so it never changes, raises no interrupt and never reports a powered-down controller. Partial: what sets the bits and when, whether a change raises an interrupt, and what a read returns while the controller is off.
- Byte lane: the model presents the word as a big-endian halfword. Partial: which byte lane carries the value on the cabinet's flash port.
- Crossbow revision: the model's cabinet Crossbow reports revision 2, which the model notes no capture confirms. Partial: which revision a real cabinet's Crossbow reports.
