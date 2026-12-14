# GIGAchannel cabinet system-controller status word

The GIGAchannel expansion cabinet reports its power and fan state as one 16-bit status word. The
word sits in the widget-8 window of the Crossbow in that cabinet, and the node's IRIX kernel and
BASEIO PROM read it there. The register, field and constant layout is in
[devices/gigachannel_status/registers.toml](registers.toml), with the generated reference at
[devices/gigachannel_status/registers.md](registers.md).

Also looked up as: the XBOX, the Origin 200 expansion cabinet, the cabinet's system controller, the status
word at widget 8 offset `0xe0_0000`, the blower failure and backup supply notices, `xbox_rps`.

**Partly checked.** This page holds one author's readings of the IRIX 6.5.30 kernel and the BASEIO PROM
6.156, made by disassembly. A later byte scan of an IRIX IP27 kernel image found the literal
`0x9200000008e00000` and the three notice strings the table quotes (blower failure, backup supply and
redundancy lost, manufacturing mode). The kernel image checked is not the one whose hash is given under
Sources, so the match is a consistency check only. The mapping from each bit to its notice, the poll
and shutdown behaviour, and the BASEIO PROM readings were not re-derived, and the BASEIO PROM was not
reachable. Every item is inferred, because each one is what the software expects the word to mean.
No image here writes the word, so nothing says what sets its bits.

## The word and how it is reached

- **Processor address.** The kernel forms `(nasid << 32) + 0x9200_0000_08e0_0000` for the status
  word, where `nasid` is the node whose Hub reaches the cabinet. That is the uncached Hub I/O window
  for widget 8, at widget offset `0xe0_0000`. Inferred.
- **Width.** Read as a 16-bit value. The kernel's read keeps only the low byte, so bits 8 to 15 do not
  reach any software decision. Inferred.
- **Access and reset.** The images only read the word. What a write would do is unknown, and so is the
  reset value. A read taken after firmware start-up is not a reset value.
- **Crossbow identity.** Each node reads the Crossbow identification word through its Hub, at the
  widget-0 offset in the defs file. The part field, bits 27 to 12, decides whether the node has a
  cabinet. The kernel accepts part zero only. The BASEIO PROM accepts part zero and `0xd000`. How the
  PROM pulls the part value out of the word was not traced.
- **IP27 PROM.** A byte scan of the IP27 PROM 6.156 payload and of 6.11 found no 64-bit address
  literal, no `lui` of the widget-8 high half and no immediate that forms it. The only hit in 6.11
  is a structure offset that is not an address. It is inferred that the IP27 PROM does not read the
  word. A scan cannot rule out an address built some other way.

## Bits as the software reads them

| Bit | Mask | Software's reading | Read by | Grade |
|---|---|---|---|---|
| 0 | `0x01` | Blower failure. The kernel prints `Gigachannel blower failure` on every poll while set, and starts the orderly shutdown once per boot. | IRIX kernel | inferred |
| 1 | `0x02` | Level-4 notice on every poll while set. Text not recorded. | IRIX kernel | inferred |
| 2 | `0x04` | Level-4 notice on every poll while set. Text not recorded. | IRIX kernel | inferred |
| 3 | `0x08` | Level-4 notice on every poll while set. Also starts the orderly shutdown once per boot, the same as bit 0. Text not recorded. | IRIX kernel | inferred |
| 4 | `0x10` | Backup power supply has taken over, redundancy lost. The kernel prints `Backup power supply kicked in - redundancy lost` once per boot, and the BASEIO PROM appends `Lost Redundancy` to its one redundant-supply line when bit 6 is also set (`Enabled` when bit 4 is clear). | IRIX kernel, BASEIO PROM | inferred |
| 5 | `0x20` | Manufacturing mode. The kernel prints `Manufacturing mode` once per boot. | IRIX kernel | inferred |
| 6 | `0x40` | Redundant supply fitted in the cabinet unit. The BASEIO PROM prints `Redundant Power Supply in Gigachannel unit on Module %M (%s)` while set, and prints nothing for the cabinet supply when clear. The kernel records the inventory item only at start-up. | BASEIO PROM, IRIX kernel | inferred |
| 7 to 15 | `0xff80` | No reading. The kernel keeps only the low byte, and the PROM tests only bits 4 and 6. | none | unknown |

Two things to keep in mind. Bits 0 to 3 repeat their notice on every poll for as long as they stay
set. Bits 4 and 5 are reported once per boot, and the kernel's record for bit 4 never returns to
zero: it never looks at a cleared bit again after start-up, so a loss of redundancy that clears and
returns is not reported a second time.

## What the kernel does with it

The kernel starts one poll thread per cabinet node at start-up. Each thread waits one period, reads
the word and handles the bits above. The period and the shutdown delay are kernel tunables, not
hardware. The poll period reads as one minute at a 100 Hz clock tick. That clock rate is inferred.
When bit 0 or bit 3 first sets, the kernel asks init for an orderly shutdown, and if the system is
still up two minutes later it sends the module-controller reset text command and, if that fails,
writes a warm reset to the Hub port-reset register. The sequence is software behaviour and is only
inferred here. The Hub register's bit meanings are not in this repository.

## Further readings: PROM line, kernel tables and addresses

### What the BASEIO PROM prints for the cabinet supply, exactly

The BASEIO PROM's cabinet-supply line is produced by one routine. It first checks the machine-type word at physical `0x1000_0090`, then reads the node's widget-0 identification word and accepts part `0` or `0xd000` (compare at `0xc000000011c4a84c`). If both pass it loads the status halfword at `(nasid << 32) + 0x9200_0000_08e0_0000` (load at `0xc000000011c4aa94`). With bit 6 set it prints one line, `Redundant Power Supply in Gigachannel unit on Module %M (%s)`, where `%s` is `Lost Redundancy` when bit 4 is set and `Enabled` when bit 4 is clear. With bit 6 clear it prints nothing for the cabinet supply. So there is one line, whose tail follows bit 4, not a separate lost-redundancy line. The path from the `hinv` command to this routine was not traced.

Grade: Inferred (single reading; established on a second). Source: BASEIO PROM 6.156 (payload above), code `0xc000000011c4aa4c` to `0xc000000011c4ab20` (routine extends to `0xc000000011c4ab74`), strings at `0xc000000011c91af8`, `0xc000000011c91b38` and `0xc000000011c91b48`.

### The kernel's notice table and literal addresses

The kernel's table of notices sits at `0xc000000001487590`: six 16-byte entries, one per bit 0 to 5, each a string pointer and a 32-bit flags word. Flags value 2 marks the bits that start the orderly shutdown (bits 0 and 3). The status address is held in the kernel as one 64-bit literal `0x9200_0000_08e0_0000` at `0xc0000000015602a8`; a scan of the kernel text for global-pointer-relative loads of that literal finds two, at `0xc00000000003ffac` and `0xc00000000003ffe4`. Other literals the routines load: the machine-type address `0x9000_0000_1000_0090`, the widget-0 identification base `0x9200_0000_e000_0000`, the warm-reset address `0x9200_0000_0160_0008`. String addresses: `xscd%d` at `0xc00000000147dc58`, `Gigachannel System Controller[%s]: %s` at `0xc00000000147dc20`, `Shutting down the system` at `0xc00000000147dc00`, `Powering off the system.` at `0xc00000000147dbb0`, the reset-failure message at `0xc00000000147dbd0`, `xbox_rps` at `0xc00000000147e408`, `_detail_invent` at `0xc00000000147e198`, `XboxNasid` at `0xc00000000147d690`, and the text command `rst` at `0xc000000000428388`.

Grade: Inferred (software expectation read by disassembly). Source: IRIX 6.5.30 IP27 kernel (SHA-256 above); its global pointer is `0xc000000001565e70`, from the options record and the `_gp` symbol.

### Message levels per event

Levels the kernel passes to its error-message routine: bits 0 to 3 print at level 4 on every poll while set; bit 4 prints at level `0x401` when it newly sets; bit 5 prints at level 4, once per boot; `Shutting down the system` goes out at level 6; `Powering off the system.` at level 4; the `MSC Reset command failed.Doing warm reset` text is printed with the plain print routine, not at a level. Which console prefix (`NOTICE:`, `WARNING:`, `ALERT:` or none) levels 4, 6 and `0x401` give is unknown.

Grade: Inferred. Source: The kernel's status-check, shutdown and forced-reset routines (`0xc00000000003fd1c`, `0xc00000000003fcb8`, `0xc00000000003fc54`).

### Where the thread name in the notice comes from

The `%s` in `Gigachannel System Controller[%s]: %s` is the running thread's name when the running thread is a kernel thread, copied out of the thread record, and `xscd` otherwise. The poll thread is always a kernel thread, so the name reads `xscd` plus the node number plus one (`xscd1` for node 0). That the test selects kernel threads is inferred from the code.

Grade: Inferred. Source: Kernel status-check routine, string `xscd%d`.

### A bit 4 that is already set at start-up is never reported

At start-up the kernel stores `status & 0x10` in a per-node word (`0xc000000001571ff0 + 4 * nasid`). The poller prints the bit-4 notice only when the set bit differs from that word, so if bit 4 was already set when the first read was taken nothing is ever printed for it. The inventory record for the redundant supply is built with byte 4 equal to 1 when bit 4 was clear at start-up. A clear bit 4 is never examined afterwards, so the stored value never returns to zero and a loss of redundancy is reported at most once per boot and its return is never reported.

Grade: Inferred. Source: Kernel first-read routine (`0xc00000000003ffd8`) and status check.

### The inventory edge and record in full

The first read, with bit 6 set, adds a hardware-graph edge named `xbox_rps` under the vertex stored at offset `0x5150` of the node's per-node data, and attaches to it, as its `_detail_invent` label, a 16-byte inventory record of class `0x17`. Byte 4 of the record is 1 when bit 4 is clear (redundancy good) and 0 when it is set; the word at offset `0xc` is 1. Which `/hw` path the vertex has, and what `hinv` prints for class `0x17`, are unknown.

Grade: Inferred. Source: Kernel first-read routine and the hardware-graph helper it calls.

### The warm-reset write address

The forced reset's fallback stores the 64-bit value `0x81` to `0x9200_0000_0160_0008`: widget 1's window on node zero plus `0x60_0008`. That is the position-independent path to the executing processor's own Hub, not necessarily node 0's; offset `0x60_0008` is the Hub network-interface port-reset register, where bit 7 sends a warm reset over the CrayLink port and bit 0 resets the Hub itself.

Grade: Inferred. Source: Kernel forced-reset routine; literal read from the global-pointer table at offset `-0x5e90`.

### The IP27 PROM scan, as run

The scan of the IP27 PROM payloads (6.156, SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, and 6.11, SHA-256 prefix `14e0d0a77b92`) was 4-byte aligned and looked for the 64-bit value `0x9200000008e00000`, for `lui` of `0x08e0`, and for `ori`, `addiu` or `daddiu` with immediate `0x08e0`. The only hit, in 6.11 at image address `0x1fc4b6e0`, is a `daddiu` of a structure offset, not an address.

Grade: Inferred (negative result; a scan cannot rule out an address built another way).

The cabinet itself and how the IP27 PROM finds it are in [../../platforms/ip27/gigachannel-cabinet.md](../../platforms/ip27/gigachannel-cabinet.md).

## Unknowns

| Unknown | Why it matters | What would settle it |
|---|---|---|
| What sets the bits and when | Decides which states the word can reach | The cabinet's own controller firmware, or a capture of the word from a real cabinet |
| Notice text for bits 1, 2 and 3 | Only a test that reads the console can match them | The kernel's notice table, read in full |
| Meaning of bits 7 to 15 | Whether the word carries more than the software reads | A capture from a cabinet in a state that sets them |
| Reset value and writes | Whether the word survives a reset and whether software writes it | A capture after reset, and the write path if one exists |
| Part-value extraction in the PROM | Whether `0xd000` is a field value or a raw word value | Trace of the PROM routine that reads the identification word |

## Sources

- IRIX 6.5.30 IP27 kernel image, SHA-256 `cbdb02ea5d334ecac949a6524a363e6c945f94baf438d41e8d9248eda0377bdf`:
  disassembly of the status poll and the start-up routine, and of the data they read. Software
  expectation.
- BASEIO PROM 6.156, the decompressed payload of the IO6 image, SHA-256
  `bf341a71821541233cb96459f6b99f6f4ecd2cf90f7e9321d918686ee6c25047`: disassembly of the cabinet
  supply line routine. Software expectation.
- IP27 PROM 6.156, SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, and
  6.11: byte scans for the address forms above. Negative result, inferred.

## Start-up and per-bit rules

Moved from the earlier cabinet datasheet, which reads these by disassembly of the shipped 6.5.30 kernel and
names their addresses. This page has not re-read the routines, so each stays inferred here.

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
  compares with bit 4. Which `/hw` path the vertex has, and what `hinv` prints for class `0x17`, are unknown;
  would be settled by disassembly of the code that fills the per-node vertex and of the `hinv` case for that
  class, or a real `hinv -vm` from a cabinet.
- **Poll thread.** Named `xscd` plus the NASID plus one (`xscd1` for NASID 0), it loops forever: delay, then
  check. The first check is one full period after the thread starts.
- **Per poll.** The check reads the word with a 16-bit load, keeps the low byte and acts only on set bits 0 to 5
  in order; clear bits and bits 6 to 15 are never looked at. Every message is printed through the kernel's
  error-message routine as `Gigachannel System Controller[<thread>]: <text>`. Bits 0 and 3 repeat their message
  every poll and start the orderly shutdown if none has started this boot; bits 1 and 2 repeat their message;
  bit 4 prints once when it differs from the per-node word, then updates the inventory byte to "redundancy
  lost" (nothing changes if bit 6 was clear at start); bit 5 prints once per boot for the whole system. The two
  once-per-boot flags are single kernel variables shared by every cabinet node.
- **Message level.** Which console prefix levels 4, 6 and `0x401` give is unknown; would be settled by the
  kernel's message-level table.
- **Orderly shutdown.** At most once per boot it prints `Shutting down the system` at level 6, sends signal 2 to
  process 1 (init; that this asks for an orderly shutdown is inferred), and schedules the forced reset.
- **Forced reset.** If the system is still up when the timer fires it prints `Powering off the system.`, waits
  half a second, and sends the module controller the text command `rst`, the same request the kernel's normal
  restart makes. If that returns a negative value it prints `MSC Reset command failed.Doing warm reset`, waits a
  second and writes `0x81` to the Hub network interface's port-reset register through the executing
  processor's own Hub window (bit 7 warm reset over the CrayLink port, bit 0 reset of the Hub itself). What
  `XboxNasid` in the channel record steers when `rst` is sent is unknown; would be settled by disassembly of the
  kernel's controller-command routine.

Kernel virtual addresses in the 6.5.30 IP27 kernel (SHA-256 under Sources), for a reader checking the readings
above: start-up routine `0xc00000000004006c` (start-up table entry `0xc0000000014d4160`); channel record
`0xc000000001571d78` (the set-up stores the node number and sets two more fields, at offsets `0x1b0` and `0x1b4`,
to -1 and 1; their meaning was not traced); first-read routine `0xc00000000003ffd8`; per-node word
`0xc000000001571ff0 + 4 * nasid`; poll-thread start `0xc00000000003ff64`; poll loop `0xc00000000003ff18`; per-poll
check `0xc00000000003fd1c`; shutdown routine `0xc00000000003fcb8`; forced reset `0xc00000000003fc54`; the
shutdown-started flag `0xc00000000155df78` and the bit-5 flag `0xc00000000155df7c`.

## Timing and ordering

The tunables are kernel variables, not hardware (inferred, same reading):

| Tunable | Image value | Use |
|---|---|---|
| `xbox_sysctlr_poll_interval` (`0xc00000000155ed14`) | 60 | poll period, times 100 ticks |
| `clean_shutdown_time` (`0xc00000000155ed10`) | 120 | delay before the forced reset, times 100 ticks |
| `ignore_xsc` (`0xc00000000155ed0c`) | 0 | nonzero disables everything above |
| `xbox_poll_pri` (`0xc00000000155e800`) | 90 | poll thread priority |

Reading 6000 and 12000 ticks as 60 s and 120 s assumes a 100 Hz clock tick. The word itself has no timing
contract: it is read, never written, and nothing says how soon after an event the cabinet changes it.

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
  `0xd000`; the IP27 PROM 6.156 accepts both and the IP27 PROM 6.11 `0x0000` only (the BASEIO PROM of release 6.11 was not read). `0x0000` is the Crossbow. What `0xd000` identifies is unknown; would
  be settled by a public header or specification naming that part.
- Cabinet Bridge: widget revision 4 (Bridge revision D), from three inventories in the earlier cabinet datasheet.
  Whether the word differs between cabinet revisions is unknown; would be settled by a capture from another
  cabinet revision.
- Releases read: IRIX 6.5.30 kernel and BASEIO PROM 6.156; IP27 PROM 6.156 and 6.11 do not read the word (scan,
  inferred). No other release has been read; would be settled by repeating the poll-routine reading on another
  kernel.

## Board wiring

- The word is at widget 8, offset `0xe0_0000`, of the cabinet's Crossbow link 8: the second external-flash chip
  select of the cabinet's Bridge. The first, at widget 8 offset `0xc0_0000`, is the BASEIO PROM flash that the
  IP27 PROM loads (address form `(own << 32) | ((xbox << 32) + 0x9200_0000_08c0_0000)`; established by
  disassembly of PROM 6.156, per the earlier cabinet datasheet).
- The cabinet is one Crossbow and one Bridge with four PCI slots and five XIO slots, joined to an Origin 200 CPU
  module by two XIO cables.
- The notices suggest the bits come from the cabinet's blower and power-supply sensors through its system
  controller (inferred from the notice text). Which sensor drives which bit, and the controller part, are
  unknown; would be settled by the controller's firmware or a board photograph and schematic.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [The word and how it is reached](#the-word-and-how-it-is-reached) |
| reset values | Unknown: the word's value at reset (a read after firmware start-up is not one); would be settled by a capture straight after cabinet power-up, or the cabinet controller's firmware |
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
