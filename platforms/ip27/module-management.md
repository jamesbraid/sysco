# Origin 2000 module management

How a four-node Origin 2000 module wires its management resources: the module system
controller (MSC, also called ELSC), the shared I2C bus, the node-side controller interfaces,
the shared management NVRAM and the module number. The [ELSC host request set](../../formats/elsc_host/README.md)
covers what the IRIX host driver sends to the MSC. The [multi-node console note](../../formats/msc_multinode/README.md)
covers console ownership across modules. This page covers the hardware they sit on.

Also searched as: the `Slot` and `Module ... from MSC` words of the PROM's debug start-up line, slot-identity decode, "variant declaration" of the slot.

Sections that cite the IRIX 6.5.7 PROM are established; for the rest no shipped image was re-read, so
nothing is graded established. Each item says what it rests on, following [the published sources](../../references/documents/published-sources.md): a
hint is a claim from a manual or a public post that no image has confirmed yet. Facts that
rest only on non-public source were left out.

## Module population

- **Hint.** One module controller (the MSC) serves the four nodes of a module. It sits on one
  shared management I2C bus, with a branch to each of Nodes 1 to 4. The module's NVRAM and
  its voltage-margin and UST control block sit on that same bus. Source:
  SGI 108-0164-002, *Origin2000 and Onyx2 Diagnostic Roadmap*, printed B-1 (PDF page 55),
  Figure B-1.
- **Hint.** The figure shows no four independent MSCs behind the four nodes and no private
  NVRAM copy for each node. Each node has its own interface to the bus, one per Hub.
- **Hint.** The MSC has one RS-232 alternate-console port (ACP). Four node interfaces
  do not mean four console ports or four module controllers. A deskside module can attach a
  terminal to that port; a rack module's ACP connects to the multimodule system controller.
  Source: SGI 108-0164-002, section B.1 and Figure B-1 (the figure also shows the display,
  DIP switches, power and fan control, voltage margin control, NVRAM and UST control on the MSC).
- The [multi-node console note](../../formats/msc_multinode/README.md) once said each node has its own module
  and MSC. It now says one MSC serves the four nodes of a module, in line with Figure B-1.

## Management NVRAM

- **Hint.** The four nodes share one logical NVRAM space on the management bus. Nothing in the
  figure makes it per-node.
- **Unknown.** How many physical EEPROM packages hold that space. Nothing read so far settles
  it, and a bill of materials or a board photograph would be the route.
- The controller-reserved words in that space are already in the [ELSC host request set](../../formats/elsc_host/README.md#non-volatile-store),
  with the magic byte at 0x700 and the module number at 0x708. This page adds no new addresses.

## Controller configuration block

The bytes at 0x700 to 0x7ff are reserved for the controller. The marker at 0x700 and the module
number at 0x708 are already in the host request set. The rest of the block is as named in the
public Linux 2.5.0 SN controller driver (`NVRAM_*` definitions) and the IP27 PROM Technical Reference
(printed page 4-22: addresses 1792 to 2047 are reserved for the controller, the password defaults
to none, the debug switches are virtual then physical). Inferred, not checked against an image. Constants are in [devices/elsc_nvram/registers.toml](../../devices/elsc_nvram/registers.toml).

| Byte | Meaning |
|---|---|
| 0x701 to 0x704 | four-character controller password; the default text is `none` |
| 0x705 | virtual debug-switch XOR override |
| 0x706 | physical debug-switch XOR override |
| 0x707 | controller configuration (the driver names the byte and uses no bits; the bit meanings are unknown) |
| 0x709 | self-test flags, two bits per node board |
| 0x70a | partition |
| 0x70b | domain |
| 0x70c | cluster |
| 0x70d | cell |
| 0x70e to 0x7ff | controller-reserved; the driver names nothing here |

**Conflict (owner's guide figure unverified).** The Origin 2000 Deskside Owner's Guide (007-3453-002,
PDF page 83) is said to give the controller's NVRAM as 1024 by 8 bits; that page's text was not
reachable here, so the figure is unconfirmed. The PROM Technical Reference addresses 2048 bytes
(0 to 2047), including the reserved block 7. The page keeps both and treats the size as unknown.

## Module number

- **Hint.** The module number is an integer from 1 to 255. Zero means the module is unassigned. Through the
  PROM's power-on path the byte is read as signed, so values 128 to 255 read as negative there and take the
  backup path; which range the hardware, the kernel's module-identifier width and the manual support end to end
  is unknown (would be settled by the manual's printed range and the kernel's module-id type width).
  Assigned numbers are unique within a system, and duplicates stop the boot. The manual calls it the identifier
  IRIX uses for modules in the hardware graph. Inferred, not stated in those words: it is not a node NASID, a physical
  slot number or an array index. Source: SGI 108-0170-001, *Origin200/2000
  IP27 PROM Technical Reference Manual*, printed pages 1-4 and 1-5 (PDF pages 18 and 19).
- **Hint.** The MSC keeps the number in its shared NVRAM. A documented maintenance change to the
  system's identity takes effect at the next reboot. The same manual pages (1-4 and 1-5) describe automatic
  assignment for a module that has no number, followed by a reboot. The manual is the only source for these three
  points, and the automatic-assignment procedure itself is not written up here.
- **Hint.** Node-card PROM logs keep backup copies of the module number, for use
  when the MSC's NVRAM cannot be read (PROM Technical Reference, printed page 1-4, section 1.5).
- The module number lives in the MSC's NVRAM, which the host request set reaches at byte 0x708
  (decimal 1800). The validity marker is byte 0x700 (decimal 1792), read as 0x37. Those are the
  existing sysco readings, not from this page.

## Module serial and midplane records

Each module's serial comes from two one-wire parts: a `MODULEID` record (family 0x09 in
[formats/msc_multinode/format.toml](../../formats/msc_multinode/format.toml)) and a midplane record whose name ends
in `_MPLN` (family 0x0b).

- **Inferred.** In the public captures that show locations, both parts appear under the `n1`
  node only. The one capture with locations is a `hinv -mvv` from a two-module Origin 2400 rack
  posted on 2007-11-08, with midplane part `030-0762-006` rev H. The `n2` to `n4` nodes show only
  their own node and PIMM records. A 2001 Usenet `hinv -m` for a one-module, four-node Origin 2000
  (message `9uhh6o$j75@dispatch.concentric.net`, part `013-1547-003` rev E) shows one of each but
  gives no locations. The reading that the parts are wired to the `n1` Hub's one-wire net only
  is therefore inferred from captures, not observed on hardware.
- **Inferred.** The module controller's midplane one-wire pin reaches the same `MODULEID` and midplane parts as
  the `n1` Hub's line: the PROM's own fallback (below) reads the module's records through the controller's `nic`
  passthrough when `n1` holds no node, and only makes sense if the two nets share the parts. A wiring description
  of the midplane would settle it.
- **Inferred.** The `MODULEID` record in those captures has empty part and revision fields and
  `ff` in its group, capability and variety bytes.

## DIP switches and diagnostic level

**Established** (IRIX 6.5.7 IP27 PROM, `read_dip_switches` and its users), with the switch meanings from SGI
*Origin 2000 hardware guide* tables 53 to 66 (cached in the Library). The PROM keeps sixteen switch bits in the high
half of its boot status word: switches 1 to 8 are the physical DIP switches and 9 to 16 are "virtual" switches that
exist only as a byte in the controller's NVRAM.

- Source of the bits. The PROM sends `rsw` and gets the physical port back, inverted by the driver so that a
  closed switch reads as a one. It then XORs that byte with the controller NVRAM byte at `0x706` (the physical
  override) and takes the virtual byte straight from NVRAM byte `0x705`. So the PROM honours a diagnostic setting
  stored in NVRAM as well as the physical switches, and the `dbg` console command edits those two bytes. If the
  controller answers `rsw`, the "DIP switches available" bit is set in the status word; if it does not, both bytes
  default to zero and the PROM prints "MSC DIP switches unavailable", lists the values below and waits five
  seconds for a four-digit hex entry (default `0000`).
- Diagnostic level, switches 1 and 2 (bit 0 and bit 1 of the physical byte): both off is Normal, switch 2 only
  is Heavy, switch 1 only is None (no diagnostics), both on is Manufacturing (extra FRU output; the guide says the
  console is then the controller port). Mode numbers: normal 0, heavy 1, none 2, manufacturing 3, with
  switch 1 the high bit. In the PROM's manual entry format these are hex `01` (none), `02` (heavy), `03` (manufacturing).
- Switch 3 (`04`): verbose. Switches 4 and 5 (`08`, `10`): boot stop point (`08` global POD, `10` local POD,
  `18` stop before memory diagnostics). Switch 6 (`20`): default environment. Switch 7 (`40`): bypass the I/O
  base board. Switch 8 (`80`): do not become global master. Origin 200 only: physical switch 10 selects whether this
  controller is the master (on) or slave (off) of a two-tower system; see
  [two towers](../../formats/msc_multinode/README.md#two-towers-of-an-origin-200).
- Virtual switches: 9 override CPU disabling, 10 override partitioning, 11 use the default console, 12 router oven
  mode, 13 show error state, 14 ignore autoboot, 15 skip I/O and network discovery for midplane diagnostics,
  16 meta-router diagnostics.

### Controller role bit

**Origin 200 control inputs and `rsw`.** `rsw` answers `ok <hex>` with the raw eight-bit switch byte as lowercase hex with no leading zero; the host driver complements it. In the Origin 200 build the controller reads its master or slave role from this byte once at start: bit `0x04` set in the raw value means master, clear means slave. Which physical switch drives that bit is not stated in the firmware (inferred to be the module's configuration switch; the Owner's Guide has switch 10 Off for slave and On for master). A build option that reads a ten-switch variant from a different input exists but is off in the source. The Owner's Guide never mentions `rsw`; the two Remote Access Tool guides (`108-0168-001`, `108-0168-002`) take their switch meanings from the Origin2000 PROM reference (switches 1 to 8; revision 002 extends beyond 8 and calls 10 unassigned) and do not bridge the gap.

Grade: Established for bit `0x04`; unknown for the switch number mapping (would be settled by the controller board schematic or a read of the switch byte while toggling switch 10). Source: IRIX 6.5.7 module controller firmware (switch input read at start); SGI 007-3708-002 printed pages 53, 56 to 59, 77; RAT Reference Guide 108-0168-001 pages 1-1, 2-1, 4-3, 4-6 and 108-0168-002 pages 1-1, 2-1, 4-9, 4-12.

## Where the module number comes from

**Established** (6.5.7 PROM). The PROM reads the module number from controller NVRAM byte `0x708`; the helper that
reads it (`elsc_module_get`) is valid only when the controller's NVRAM marker byte `0x700` is `0x37`, but the
first selection at power-on uses a node-local cache of the controller block and tests only that the cached byte is
positive (below). If the read fails or the value is zero
or negative, the PROM falls back to the module number it has kept in its own log (the node board's PROM log) and
records that choice in its status; its start-up line then ends "from PROM backup" instead of "from MSC". On a
single-node system with no module controller (SN00) the number is always the PROM-log value. A number read from the
controller is saved into the node's PROM log as the backup. A number the PROM assigns itself (the
first-boot module-assignment pass) is written to the node PROM logs and followed by a reset; it reaches the
controller on the next pass, when the vote over the per-node backups writes it to the controller's NVRAM, and a
vote that recovered a backup also writes the controller (sections "Module number at power-on" and "Automatic
assignment"). So a controller that
does not answer makes the module identity fall back to the PROM log, and the DIP switches are then also
"unavailable". In the debug start-up line `Slot` is the slot number decoded from the node's slot-identity
register (1 to 4), the same quantity the arbitration code number is built from; it is not the module number.

**Is the printed Slot the quantity the firmware decodes? Yes (established, IRIX 6.5.7 PROM and its node library).**
There is no separately declared slot value: the start-up line prints the result of the PROM's slot decode, which
takes the slot-identity field of the Hub's micro-controller status register (`MD_SLOTID_USTAT`), turns the raw bits
into a slot id (class in the high nibble, slot in the low nibble) and returns the low nibble: 1 (rightmost) to 4
(leftmost), or, for a two-node variant whose slots are numbered 5 and 6, those folded to 1 and 2. The same decode feeds the POD prompt prefix (`<slot><cpu letter>
<nasid>`), the two-digit progress display, the node-advertisement word and the I2C own-address and arbitration code
([Hub driver](../../devices/pcf8584/README.md#hub-driver)). The module number is the other half of that line and
comes from the controller or the PROM log, not from the slot decode. Rated established for the decode and its
consumers; whether a given board's identity bits reach the register as the manual draws them is a hardware fact not
decided here.

## Module number at power-on

All rows are established from the public IRIX 6.5.7 IP27 PROM and ELSC library unless marked.

- **Controller storage is direct NVRAM access.** `elsc_module_get` and `elsc_module_set` do not send an MSC command
  frame. They read and write the shared management NVRAM over I2C. The sixteen-byte controller-reserved block starts
  at logical address `0x700`: byte 0 is the validity marker `0x37`, byte 8 the module number, byte 10 the partition
  number. The getter checks the marker before it reads byte 8, so a store whose byte 8 holds a module number but
  whose marker is not `0x37` does not present an assigned module to the getter. The module controller's serial `mod`
  command reads or changes the same byte. The IP27 POD `module` command also changes the shared byte and, outside
  DEX execution, copies the value to every node-card PROM log of the physical module. These paths converge on one
  stored identity; they are not independent sources.
- **First choice: a node-local cache.** Each node's local master first reads the controller-reserved block into a
  node-local firmware cache. The path uses a positive cached module byte as the primary identity without checking the
  marker. If the byte is zero or negative (signed), the node reads its own `LastModule` entry from its PROM log,
  using zero when no valid backup can be read. The cache fill discards the I2C result, so this path cannot tell a
  failed read from returned data. The node advertises the selected value, and whether it came from the backup, in its
  Hub network-interface scratch state before fabric discovery. Values 128 to 255 read as negative.
- **After discovery: controller read, then a vote.** The firmware reads the shared controller storage for each Hub. A
  failed controller read (negative signed byte) falls back to a vote among the non-headless nodes of the same
  physical module. Headless nodes do not vote but receive the result. A candidate wins only when strictly more than
  half of the eligible nodes advertise it. Firmware then updates the discovered Hub records and tries to copy the
  module and partition values into that node's PROM log; this early copy does not initialise an erased or corrupt log
  and the path does not act on its write error. A failed partition read is voted the same way and defaults to zero.
- **Second vote after a backup was used.** A local master that used its PROM-log backup repeats the vote after
  discovery. A successful result updates the local advertisement, every discovered Hub record in the module, the
  local PROM-log backup and the shared controller NVRAM. If the vote fails the PROM prints `Module voting failed!
  Assign module #s to MSC` and stops with the no-module-id code. Zero can win when every eligible node advertises
  zero; the later I/O-board firmware still treats zero as unassigned.
- **I/O-board grouping rules.** The I/O-board firmware groups node boards by the discovered router topology. Every node
  in one physical module must carry the same module number and different modules different nonzero numbers.
- **The key.** The PROM log key is `LastModule` on the Origin 2000 and `Origin200Module` on the Origin 200; the log
  holds the backup copy the vote reads.
- **Numeric identity is not the serial.** The module number is distinct from the module serial of the one-wire
  identity device. The four node-card PROM logs are separate stores whose backups converge on the single shared
  controller byte.

## Automatic module assignment

For an otherwise unnumbered one-module system the I/O-board firmware picks one more than the highest number present
(1 when none is assigned). It writes the value to each node's PROM log and requests a hard reset. A node whose PROM
log is invalid makes the write fail and sends the machine to POD, with a message naming the first NASID whose log
rejected it. This path does not update the controller NVRAM before the reset; on the next pass the valid per-node
backups vote the value back into the controller. Established (IRIX 6.5.7 IO6 PROM); the manual (108-0170-001, printed
pp. 1-4 and 1-5) agrees that an unassigned module is assigned automatically.

## Node PROM logs

The four node PROMs of a module each keep their own final two flash sectors for environment and messages (the PROM
log). Those four stores are distinct from the shared management NVRAM, and the base I/O board's nonvolatile storage
is another separate resource that is not part of it. Software expectation (IP27 PROM flash layout and PROM log
source; the physical sector count of the flash part is not independently read).

A log sector erased to `0xff` is a real flash state but is not writable through the PROM-log variable interface until
the firmware's `initlog` operation formats it. Ordinary reset, controller reset and migration retain the log.
`initalllogs` reinitialises every discovered node log and removes its saved module value; with a valid controller
module number the next boot repopulates each backup. Established.

## Module serial record path

Each node's PROM enumerates every device on its own Hub's one-wire bus and formats each family-`0x0b` (DS2505-class)
and family-`0x09` (DS1982-class) device's manufacturing pages as one `Part:...;Name:...;Serial:...;...;Laser:...;`
record, concatenating the records into that node's manufacturing string. Nothing in that path tests the slot. The
module-serial record is a family-`0x09` part whose name field reads `MODULEID`; the midplane record is a family-`0x0b`
part whose name ends in `_MPLN`. Established (IRIX 6.5.7 PROM and kernel).

- **Controller `nic` fallback.** When the module's `n1` slot holds no node, or holds a node without memory, the
  lowest-NASID non-headless node reads the module's manufacturing records through the module controller's `nic`
  passthrough, which drives the controller's midplane one-wire pin, and splices them into its own string. With a
  populated, memory-bearing `n1` node the PROM returns before issuing any `nic`. Established for the fallback;
  that the two lines reach the same parts is inferred.
- **How the serial reaches the kernel.** Every Hub that discovers a Crossbow builds a midplane board record from its
  own manufacturing string, taking the serial from the `MODULEID` record and the midplane's laser identity from the
  first `MPLN` record that follows it. With no `MODULEID` in that Hub's string it records neither, even if a midplane
  record is present. A Hub that is not the Crossbow's master marks its copy as a duplicate. At start-up the kernel
  visits nodes in compact-node order and, for each module still lacking a serial, takes it from that node's
  non-duplicate midplane record. A node with no midplane record is skipped silently. A non-duplicate record with an
  empty serial prints `WARNING: Invalid serial number for module N, possible missing or invalid NIC.` and the search
  continues; if no module yields a serial the kernel also prints `WARNING: No serial number found.` The kernel's
  module-information query rejects a decoded serial that does not begin with `K`. With the parts on `n1` only, a
  four-node module gives a valid serial only if the `n1` Hub is its Crossbow's master and `n1` is visited first
  (compact-node order normally visits `n1` first: inferred). Established for the rules and texts.
- **`hinv -mvv`.** The `MODULEID` and `MPLN` lines appear under `slot/n1` because they are part of the `n1` node's
  manufacturing string, in the order the one-wire search returned the devices (a Usenet capture interleaves them with
  the `n1` PIMM record). Observed in captures (the 2007-11-08 Origin 2400 rack `hinv -mvv`; the 2001 Usenet `hinv -m`).
- **Midplane record contents and absence.** The record is an ordinary DS2505-class manufacturing record in the
  node-board layout: name `8P12_MPLN`, barcode serial, part number, revision, and in the captures group, capability
  and variety all `ff`. In the controller fallback path the PROM also reads three hex digits just before the name
  field's separator (the end of the part field, e.g. the `006` of `030-0762-006`) as a number and keeps it only when it
  is 9 or more; what it does with that number is unknown. If the midplane part is absent, no `MPLN` line is printed
  and the midplane board's laser identity stays zero; the kernel prints nothing. The same holds when the part is
  present but no `MODULEID` precedes it. The PROM's system-identity check accepts either the `MODULEID` or the `MPLN`
  laser as the system identity; what else uses the midplane laser identity is unknown.
- **Origin 200.** The Origin 200 build of the PROM creates a placeholder midplane board that holds the module serial,
  and takes the system identity from its own motherboard part rather than from a midplane or `MODULEID` record. Real
  Origin 200 inventories show no midplane record. Established.

Record byte layouts of the two parts are in [midplane-record.md](midplane-record.md).

## Module controller scope

Established from the IRIX 6.5.7 controller source unless marked. The Origin 2000 module controller runs the default
build of the controller firmware (a compile-time option selects the Origin 200 variant). One controller acts on the
whole module: power-up, power-down, power-cycle, reset and NMI drive module-wide supply, reset, clock-reset and NMI
outputs and no command selects a node, so a `rst` from any of the four Hubs resets every node (inferred from the
firmware driving the shared midplane outputs; which slots each of the two reset outputs reaches is not visible in
firmware). The controller-to-controller link exists only in the Origin 200 build; an Origin 2000 module controller never
forwards a power, reset or NMI request to another module. Rack-wide coordination belongs to the multimodule
controller, which talks to each module controller over serial; its firmware is a separate image not read for these
points. Hub notification is module-wide: reset, power-down and key-switch events queue one message for the Hubs and set
message-waiting for all eight processor codes. Supervisor mode follows the key switch on this build (the diagnostic
position sets it; on and off positions clear it) and gates only the serial line; every Hub request over I2C runs
without it. `dsc` and `dsp` from any node write the same eight-character display, which the controller's own status
messages overwrite on power, reset, NMI and key-switch events. One `sel`/`see` selection, one `tas` byte, one
heartbeat and one set of margins are shared by all four nodes. The `tas` lock is released by reset, NMI and power-up.

### What the 6.5.30 software sends this controller

Established (whole routines read in the IP27 PROM, IO6 PROM and kernel). Each node's lead processor writes its boot
progress code to two display positions, 2s-1 and 2s for its slot s, so the four nodes share the eight positions two
each; the replies are ignored (which physical positions those are is unknown). At power-off the kernel sends `dsp
PowerOff` and then `pwr d 1` to every module's controller, each through the first node it saw in that module, then spins
until power goes. If a request in the shutdown-extend routine fails, the kernel prints `module N MSC: Unable to delay shutdown` followed by the reason (established from the 6.5.30 kernel reading). On the `dsc` writes, a slot of 5 or more gives a position the Origin 2000 build rejects with `err arg`, and slot 0 gives position -1, formatted as `ffffffff` and also rejected (inferred; harmless because the reply is ignored). A controller-initiated shutdown sends `pwr d 8` about once a second to the modules that reported the
event. A normal or panic reboot resets through the Hub's network-interface port reset and sends no `rst` unless the
reboot-on-panic tunable is 2; a module-wide `rst` therefore reaches the module only from that setting or from the I/O
PROM's SCSI-timeout recovery. Every command is one exchange; error replies are not retried; no code in the three
binaries sends `tas`.

### What shared attachment does not settle

Shared attachment alone does not establish whether any MSC command's state or notification other than the grant
rotation, console selection and the items above is global, per reader or multiplexed by processor. The scheduler does
not settle simultaneous controller-transfer semantics, interrupt wiring, electrical contention or an active master's
reset waveform; each needs its own evidence (unknown). The Origin 200's per-node controller and alternate-console
statements must not be transferred to the four-node module (one MSC, one ACP).

## Slot decode

**Raw slot-identity decode table.** The PROM's slot decode indexes an eight-entry table with the low three bits of the Hub's slot-identity field: index 0 and 1 invalid; index 2 maps to a class-"knode" slot 2, index 3 to knode slot 1; index 4 to node slot 4, 5 to node slot 3, 6 to node slot 2, 7 to node slot 1. The Origin 2000 firmware decodes raw 7, 6, 5, 4 as physical slots 1, 2, 3, 4 (slot 1 rightmost). A separate table for the 12-processor, four-I/O configuration maps index 2 to slot 6, 3 to slot 5, 4 to 4, 5 to 3, 6 to 2, 7 to 1. Slot identity is a class in the high nibble and the slot in the low; the consumers use the low nibble. A slot-identity register that returns the same low three bits for every node (for example binary `101`, which decodes to physical slot 3) gives every node the same arbitration identity.

Grade: Established (table read in the 6.5.7 PROM library source). Source: IRIX 6.5.7 PROM slot library.

## Midplane part for a four-node module

- **Inferred.** A four-node Origin 2000 module, deskside or rack, carries an `8P12_MPLN`
  midplane. Part numbers seen with that name in captures are `030-0762-006` (revs H and K),
  `013-1547-003` (revs D and E) and `030-1535-001` (rev B). Every held capture of these uses
  IP31 nodes. None shows the IP27 180 or 195 MHz nodes, so no capture ties a midplane part to
  that era. Observed in captures: `030-0762-006` appears in two Origin 2400 racks (2007 and 2016) and an Onyx2;
  `013-1547-003` in a 2001 Origin 2000 and an Onyx2; `030-1535-001` rev B in an Origin 2200 and an Onyx2 with
  400 MHz nodes.
- **Inferred.** The Onyx2 deskside two-node midplane is `4P1G5_MPLN` (`013-1839-001`). It is
  not the four-node module's midplane.
- **Unknown.** Whether the `013-` and `030-` part number prefixes are related. Whether a
  two-node Origin 2000 deskside uses `8P12_MPLN` or another midplane. A `hinv -mv` from one of
  those machines would show it.

## Sources

- SGI 108-0164-002, *Origin2000 and Onyx2 Diagnostic Roadmap*, printed B-1 (PDF page 55), Figure B-1.
- SGI 108-0170-001, *Origin200/2000 IP27 PROM Technical Reference Manual*, printed pages 1-4 and 1-5.
- Public inventory output: a 2001 Usenet `hinv -m` (message `9uhh6o$j75@dispatch.concentric.net`)
  and a 2007-11-08 posted `hinv -mvv` from a two-module Origin 2400 rack.
- [Published sources](../../references/documents/published-sources.md), for the other documents this repository cites.
