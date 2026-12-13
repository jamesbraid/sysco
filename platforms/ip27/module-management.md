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

- **Hint.** The module number is an integer from 1 to 255. Zero means the module is unassigned.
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
- **Unknown.** Which node's one-wire net the module controller's midplane pin reaches. A wiring
  description of the midplane would settle it; the captures do not.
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

## Where the module number comes from

**Established** (6.5.7 PROM). The PROM reads the module number from controller NVRAM byte `0x708`; the read
is valid only when the controller's NVRAM marker byte `0x700` is `0x37`. If the read fails or the value is zero
or negative, the PROM falls back to the module number it has kept in its own log (the node board's PROM log) and
records that choice in its status; its start-up line then ends "from PROM backup" instead of "from MSC". On a
single-node system with no module controller (SN00) the number is always the PROM-log value. A number read from the
controller is saved into the node's PROM log as the backup; only a number the PROM itself assigns (the
first-boot module-assignment pass) is written into the controller. So a controller that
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

## Midplane part for a four-node module

- **Inferred.** A four-node Origin 2000 module, deskside or rack, carries an `8P12_MPLN`
  midplane. Part numbers seen with that name in captures are `030-0762-006` (revs H and K),
  `013-1547-003` (revs D and E) and `030-1535-001` (rev B). Every held capture of these uses
  IP31 nodes. None shows the IP27 180 or 195 MHz nodes, so no capture ties a midplane part to
  that era.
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
