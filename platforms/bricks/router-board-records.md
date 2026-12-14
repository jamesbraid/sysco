# Router board records in the L1 EEPROM

A router's board record sits in an EEPROM on the router board. The L1 of the
enclosure that holds the board serves it to the host, through the router's own
UART, when the host sends request `0x0006` (EEPROM read) for component 1. This
note covers the records for the three router boards that Origin 3000-family
machines carry:

- the R-brick router (Origin 3400 and 3800, Onyx R-bricks), personality `R`;
- the NUMAlink module of the Origin 300 and Origin 350, inferred to run
  personality `R`;
- the router inside the Origin 3900 Cx-brick, personality `6`.

It also covers the component numbering the L1 uses for each requesting port
on a Cx-brick, the other answers its handler gives that personality, the power
inlet record and the DIMM SPD records of the Cx-brick.

**Grades.** The sysco scheme applies: **established** is read in full from the
L1 image, **inferred** is a reasoned step from partial evidence, **unknown**
is not settled by any source found. Host software behaviour (the boot firmware
and the IRIX kernel), public driver source, and inventories posted by owners of
real machines are software expectations or observations, so they are inferred
here, not established.

**Status.** The personality `6` table, the port rule and the other `6` answers
were taken from a separate reading of L1 1.44.0 package 2 (the `MIPS 2MB image`
body, sha256 `ac81f501f01c6789e756ab1f5ec69fadb1e4c04225511d541340831686e04e70`).
That reading is not repeated in this repository. Those entries are Unverified.
The `0x0006` and `0x0007` handlers of package 2 are the ones at `0xffe14876` and
`0xffe146ba` in [l1/ip53-eeprom-record-tables-1.44.0.md](../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md).

## Short answers

- **What does the L1 answer for an absent record, and for a number past the table?** `-104` for both, and for a board-area request aimed at a memory-module record (or the reverse). Established for the Cx-brick handler (personality `6`, 38 entries); see "Component numbers by requesting port".
- **How does the `0x0006` handler map the requesting port onto the 38-entry table?** A request on a node board's port *n* (0 to 3) maps component *c* to *c* + 9*n*, except component 0, which maps to `NODE` *n* (entry 2 + 9*n*); a request on the router port (4) maps component 0 to the power inlet (entry 0) and component 1 to `ROUTER` (entry 1), and every higher component to `-104`. Established, with the rule table above.
- **What does component 0 (the power inlet) hold, and what reads it?** A checksummed board record at bus selector 0, wire `0xa4`, registered as `PWR INLET`; its field contents are unknown. The L1's own identity routine reads that address at start-up, and only a router-port request for component 0 reaches it from a host; neither the boot firmware nor any traced host path asks for it. A model may leave it absent and answer `-104` if it says so. Unknown contents would be settled by an L1 `eeprom` or `serial all` listing from a Cx-brick.
- **What is the RISER record?** In the type-7 (2U server) table of the Origin 300-family L1 it is board-record entry 3 (wire `0xa8`, selector 3), served in the common board-record format below; a request for it answers `-104` when the probe failed. Its field contents are unknown; see [../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md](../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md).
- **Which router registers does the PROM's diagnostic read, and which reads fail on real hardware?** Unknown here. This page and the L1 images hold no router register map and no capture of the diagnostic; the one L1-side read that answers `-104` on a real router link is a board-area request for component 2 or above (above). The "Error on EEPROM vector read" line seen on a real Origin 3400 capture is not explained by anything in the L1 images. Would be settled by reading the router-diagnostic and vector-read routines of the IP35 PROM, or by a second real capture.

## Open items for the PROM's router state

- **Is bit 2 of a router's flag word a PROM artefact?** Unknown here: the flag word is a PROM data structure and no controller image touches it. Would be settled by the PROM's number-calculation routines.
- **Which routine sets bit 5 (`0x20`) on routers in the pre-calculation graph?** Unknown for the same reason; the same PROM reading would settle it.
- **What does the I-brick's PHY expect?** Unknown: no controller image or capture here names the I-brick's 1394 PHY part or its register 1 traffic. Would be settled by the I-brick's board parts list or the PROM's PHY routine.

## Who asks for the record

Two host programs read the router record (inferred, from the readings of host
software that are not repeated here):

- the boot firmware, once per router, to build the router's manufacturing string;
- the IRIX kernel, at router set-up, to label the router's hardware graph vertex.

Both send `0x0006` to the L1 for component 1: area 1 (chassis), then area 2
(board). Public Linux SN1 code does the same for the router motherboard, at the
L1's logic component (1). Its router power board is component 0, board area only
(inferred, public Linux `v2.5.40` `arch/ia64/sn/io/eeprom.c`).

Neither host program was seen to read component 0 on the router path, so the
power board record matters only if something else asks for it (see unknowns).

## Records per product

| Router | Personality | Component 0 | Component 1 | Board name, part, revision | Grade |
|---|---|---|---|---|---|
| Origin 3400/3800 R-brick | `R` | power board, wire `0xa4` | logic board, wire `0xa8` | `ROUTER`, `030-1634-002`, `-B` | established for the component table; inferred for the name, part and revision (see below) |
| Origin 300 and Origin 350 NUMAlink module | `R` (inferred) | power board (inferred) | router board (inferred) | `ROUTER`, `030-1634-003`, `-A` | inferred for everything here |
| Origin 3900 Cx-brick router | `6` | power inlet, wire `0xa4` | router board, wire `0xa8` | unknown | established for the table and for these numbers as the router UART asks them; unknown for the record contents |

## Personality `R`

Established, L1 1.44.0 package 2. The firmware picks `R` when the board record at
wire `0xa4` is named `RPWR`, or, if no record at `0xa4` has a matching name, when
the record at `0xa8` is named `ROUTER`. The `R` installer registers two records
in this order:

| Component | Wire address | Kind | Registry name |
|---|---|---|---|
| 0 | `0xa4` | board record | `POWER` |
| 1 | `0xa8` | board record | `LOGIC` |

Component 1 is the logic board. The same two records appear in the R-brick
table of [l1-board-contract.md](../../devices/l1_board/README.md).

The NUMAlink module is inferred to run `R`. Its board is named `ROUTER` in the
inventories below, and only the two Origin 3000 images carry an `R` personality.
The Origin 300 base module's own image has none. A `brick` command on a NUMAlink
module L1, reading its `type` and `source` fields, would settle it.

## Personality `6` (Cx-brick): the record table

Established (L1 1.44.0 package 2; table at `0xffe5596c`, 38 entries, registered by `0xffe50d18`; re-read). The identity routine maps one
product name, read at wire `0xa4`, to letter `6`. The installer for `6` registers
38 EEPROM records. Their names are plain words (`PWR INLET`, `ROUTER`,
`NODE 0` to `NODE 3`, `N0 DIMM0` and so on). This is the only table in the image
with four node boards, so it is the Cx-brick personality. The identification from
the names and count is inferred; the table itself is established.

| Component | Bus selector, wire address | Kind | Registry name |
|---|---|---|---|
| 0 | 0, `0xa4` | board record | `PWR INLET` |
| 1 | 0, `0xa8` | board record | `ROUTER` |
| 2 | 2, `0xac` | board record | `NODE 0` |
| 3 to 10 | selector bytes `0x12` to `0x82`, `0xa0` | SPD | node 0 DIMMs, in the order the table lists them |
| 11 | 3, `0xac` | board record | `NODE 1` |
| 12 to 19 | selector bytes `0x13` to `0x83`, `0xa0` | SPD | node 1 DIMMs, same order |
| 20 | 4, `0xac` | board record | `NODE 2` |
| 21 to 28 | selector bytes `0x14` to `0x84`, `0xa0` | SPD | node 2 DIMMs |
| 29 | 5, `0xac` | board record | `NODE 3` |
| 30 to 37 | selector bytes `0x15` to `0x85`, `0xa0` | SPD | node 3 DIMMs |

The node board records use selectors 2 to 5 for nodes 0 to 3 (established). The
selector byte of an SPD record is inferred to pick a multiplexer channel: its low
nibble follows the node and its high nibble the DIMM. The source gives only the
range of those bytes, so the byte for each DIMM is not listed here. The DIMM order
per node is 0, 2, 4, 6, 1, 3, 5, 7 in table order.

The table numbers are not the numbers a host sends. Requests are renumbered by
the port they arrive on, as described next.

## Component numbers by requesting port (Cx-brick)

Established, L1 1.44.0 package 2. Unverified.

Every `0x0006` and `0x0007` request passes its component number through a
translation step before the presence and range checks. Package 2 installs the
step for every personality. For most letters it changes nothing. Letters `0`,
`7`, `8`, `9`, `E`, `Q` and `V` swap components 0 and 4. Letter `5` and letter
`O` have rules of their own. Letter `6` uses the rule below.

**Ports.** Personality `6` opens five serial ports on the system-controller side.
Each port has its own receive task. A request that arrives on port *p* is stamped
with a source field of *p* × 24 plus the request's subchannel number modulo 24.
The translation recovers *p* by dividing that field by 24. Ports 0 to 3 are the
four node boards' Bedrock chips, in board order. Port 4 is the router ASIC's UART
(inferred from the brick-serial lookup below, which maps positions 0 to 3 to the
`NODE` records and position 4 to `ROUTER`). So the four Bedrocks and the router
reach the L1 on five separate ports (inferred for the physical wiring).

**Rule** for a request for component *c* on port *p* (established):

| Port | *c* = 0 | *c* = 1 | *c* ≥ 2 |
|---|---|---|---|
| node board *n* (*p* = *n*, 0 to 3) | 2 + 9*n*, `NODE` *n* | 3 + 9*n*, node *n*'s DIMM 0 SPD | *c* + 9*n* |
| router UART (*p* = 4) | 0, power inlet | 1, `ROUTER` | *c* + 36, past the table |

After translation the handler checks the number. If the record is absent, or the
number is 38 or more, it answers minus 104. A board-area request (areas 0 to 3)
to an SPD record, or an SPD request (area 4) to a board record, also answers
minus 104 (established, the same checks as the handler for the Origin 300 table in
[l1/mbus.md](../../software/firmware/l1/mbus.md)).

What this means for the requests a host sends (established for the rule; the
requests themselves are inferred from the host readings above):

- A node board's component 0 request reaches its own `NODE` record: node 0 gets
  record 2, node 1 gets 11, node 2 gets 20 and node 3 gets 29.
- A node board's components 3 to 10 reach its own eight DIMM SPD records, entries
  3 + 9*n* to 10 + 9*n*.
- A node board's component 2 also reaches its own `NODE` record (2 + 9*n*), the
  same record as its component 0.
- A node board's component 1 reaches its own DIMM 0 SPD record, not the router. A
  board-area request there answers minus 104. The host asks components 1 and 2 for
  a board area only through its local I/O-board path, which a Cx-brick node may
  not take. Whether it does was not traced (unknown).
- A node board's component 11 or more reaches another board's entries (node 0 asking
  11 gets `NODE 1`), or from 38 on answers minus 104. No host request of this kind
  is known.
- The router UART reaches only the power inlet (0) and the router (1). Its component
  1 request is the host's router read, so that read reaches the `ROUTER` record.
  Components 2 and above answer minus 104.

The Origin 300 port rule in [l1/ip53-eeprom-record-tables-1.44.0.md](../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md)
differs in three places for a Cx-brick node link: component 1 is that node's DIMM 0
SPD, not the router; components 11 and above are *c* + 9*n*, not the table number
(link 0 gives the same result either way); and on the router link components 2
and above answer minus 104, not the table record.

## Other answers from the same handler (personality `6`)

Established, L1 1.44.0 package 2. Unverified.

- **`0x0003`** returns rack and bay, then the personality letter. On a Cx-brick that
  letter is `6` (byte `0x36`).
- **`0x0004`** (brick serial number) answers per position: the board serial of
  `NODE 0` to `NODE 3` for positions 0 to 3, of `ROUTER` for position 4, and of the
  power inlet for any higher position. It answers minus 104 when that record is
  absent or has no serial. The brick serial the L1 reports for itself is the
  `ROUTER` record's serial on letter `6`. Other letters use the record at index 0.
- **`0x000e`** returns the position, the port number *p* above. Each node's request
  gets its own position.

## Router port records (Cx-brick), re-read 2026-11-14

The table is established; the mapping from table position to router port number is inferred (reasoning below). L1 1.44.0 package 2 (`l1.bin` container sha256 `c355c542554a41b23b69dca4c201c566e8352e8f9fb870d2365c74cdd8ab0c0f`; container offset = `0x1dfb5c + 0x2c` + (address - `0xffe00000`)). The personality `6` installer registers a table of 24-byte port records: sixteen blocks of sixteen records at a stride of `0x180`, the first block's records from `0xffe5ae14`, the names from `0xffe5dec7`. A record is four bytes (expander index, half selector, a byte that is `0x09` in all eight router records and is not interpreted here, one-bit mask), four zero bytes, a pointer to the name at offset 8 and twelve zero bytes. Positions 1 to 8 are identical in all sixteen blocks (compared byte for byte); the blocks differ only at the `XIO` positions 10, 12, 14 and 16, in the pattern of the four-bit node variant (see the node-record arrays in [cbrick-node-reset-and-disable.md](cbrick-node-reset-and-disable.md), section 9.2). Block 0, positions 1 to 8:

| Position | Address | Record bytes | Name |
|---|---|---|---|
| 1 | `0xffe5ae14` | `0e 00 09 02` | `PORT A` |
| 2 | `0xffe5ae2c` | `0b 00 09 04` | `INT N1` |
| 3 | `0xffe5ae44` | `0c 01 09 08` | `INT N2` |
| 4 | `0xffe5ae5c` | `0b 01 09 10` | `INT N0` |
| 5 | `0xffe5ae74` | `0c 00 09 20` | `INT N3` |
| 6 | `0xffe5ae8c` | `0d 01 09 40` | `PORT F` |
| 7 | `0xffe5aea4` | `0d 00 09 80` | `PORT G` |
| 8 | `0xffe5aebc` | `0e 01 09 01` | `PORT H` |

Positions 9 to 16 are `NI 0`, `XIO 0`, `NI 1`, `XIO 1`, `NI 2`, `XIO 2`, `NI 3`, `XIO 3`; in block 0 the first byte of each is `0x15`, `0x15`, `0x21`, `0x21`, `0x2d`, `0x2d`, `0x39`, `0x39`. Other blocks differ only at positions 10, 12, 14 and 16, whose first bytes are `0x1a`, `0x26`, `0x32` and `0x3e` (block 1's `XIO 3` starts `0x3e`). The name pointers of positions 1 to 8 are `0xffe5dec7`, `0xffe5dece`, `0xffe5ded5`, `0xffe5dedc`, `0xffe5dee3`, `0xffe5deea`, `0xffe5def1`, `0xffe5def8`.

The expander indexes are shared in pairs with opposite halves: `INT N1` and `INT N0` (`0x0b`), `INT N2` and `INT N3` (`0x0c`), `PORT F` and `PORT G` (`0x0d`), `PORT A` and `PORT H` (`0x0e`). The masks are `1 << (k mod 8)` for position `k` (`0x02` to `0x80`, then `0x01` for position 8).

Reading (inferred): if the record at position `k` is router port `k`, the masks fall out exactly (port 8 wraps to bit 0), and the external names land on ports 1, 6, 7, 8 as the connector labels say. That puts the internal links at port 2 = node 1, port 3 = node 2, port 4 = node 0, port 5 = node 3. The image never states a router port number, so the mapping from position to number is not read. It differs from a plain "node *n* on port *n* + 2" order: here node 0 sits on port 4 and nodes 1 and 2 on ports 2 and 3. The pairing of the internal links on expanders (`N0` with `N1`, `N2` with `N3`) holds in either order. No IRIX 6.5.7 source maps an Origin 3000 node board to a router port (that tree has no Origin 3000 compute-brick code), and the IP35 boot firmware was not read for this.

**What the Cx-brick addendum says (published manual, `007-4572-001` printed page 11, front-panel figure on page 10).** The four NUMAlink 3 connectors are labelled left to right `NUMAlink 1 Port A`, `NUMAlink 8 Port H`, `NUMAlink 7 Port G` and `NUMAlink 6 Port F`; ports A and F connect to a single Cx-brick (one and the same, as the manual words it), and ports G and H each to a separate R-brick. The figure draws the four node boards N3, N2, N1 and N0 between the connectors, with no line from a node to a port. So the manual fixes the external port letters and what each connects to, and says nothing about which router port each node board uses: that stays the inferred reading above (the firmware's internal record names, `INT N0` to `INT N3`, carry the node numbers).

## Power inlet record (Cx-brick component 0)

Table component 0 is a board record (header, chassis, board and internal-use
areas) at bus selector 0, wire `0xa4`, registered as `PWR INLET` (established for
the registration). It is inferred to be the EEPROM of the Cx-brick's power entry
module, from the registry name and the manual's name for that module, the inlet
board. That module carries the four 48 V to 12 V converter sets, the power switch,
the console and L1 USB ports and the display connector (established in the
Origin 3900 user's guide, `007-4653-001`, printed page 57). The record's field
contents are unknown.

What can read it:

- The L1 itself. At start the identity routine reads the board record at `0xa4`
  and maps one product name there to personality `6`. This is inferred to be the
  same EEPROM, since it has the same selector and address.
- A host request on port 4 for component 0. No request on ports 0 to 3 can reach
  it. The boot firmware never asks component 0 on the router path. The kernel's
  router read has a power-board branch that asks component 0's board area, which
  on a Cx-brick would land here. Its callers were not traced (unknown).

A reimplementation of the L1 may leave this record absent and answer minus 104, as
long as it states that limitation. A record that is served must be a checksummed
board record. Its contents would be an approximation.

## DIMM SPD records (Cx-brick)

**Record length.** The registration table at `0xffe5596c` gives each SPD entry a capacity of
`0x0100` (256 bytes; established, entries 3 to 10 and the like). An earlier version of this note said
package 2 sizes each SPD record at 160 bytes and the host reads all 160. No instruction that serves
160 bytes of SPD was found (the `0xa0` immediates near the request handlers are array element
sizes), so the 160-byte figure is unconfirmed and the 256-byte table capacity is the established one.

**Which component the host asks for.** During memory set-up the boot firmware reads
the eight SPDs of each node, one area 4 read per DIMM in 64-byte chunks, until the
remaining count is 0. It picks the component for DIMM *k* (0 to 7) from a formula
chosen by the node's board class and the L1's type letter (inferred, host
software):

| Node | Component for DIMM *k* |
|---|---|
| board class `0x8` (matches the Origin 300 table) | 2 + (*k* >> 1) + 2(*k* & 1), *k* ≤ 3 |
| board class `0x4` (matches the components a Fuel's OpenBSD kernel asks for) | 4 + (*k* >> 1) + 2(*k* & 1), *k* ≤ 3 |
| L1 type letter `7`, `8`, `9`, `0` or `Q` | 5 + (*k* >> 1) + 4(*k* & 1) |
| any other, Cx-brick letter `6` included | 3 + (*k* >> 1) + 4(*k* & 1) |

On a Cx-brick node, DIMMs 0, 2, 4, 6, 1, 3, 5, 7 are components 3 to 10 (inferred),
and the port rule then reaches that node's own DIMMs.

**What the L1 must serve.** Inferred, from the host's checks on the bytes:

- An SPD only where a DIMM is fitted. An empty socket answers minus 104.
- Bytes 0 to 63, with byte 63 the checksum of bytes 0 to 62 (modulo 256). The host
  counts a DIMM as present only when the checksum matches. The L1 is reported to
  answer minus 107 when its own check of those bytes fails. Package 2's check is
  inferred, not established.
- Byte 64 not `0xff`. A real JEDEC manufacturer code is the natural choice.
- Byte 13 zero, or the real device width, the same in both DIMMs of a pair.
- Byte 31 consistent with the memory the bank really has.
- Bytes 2 and the timing bytes are not read by the host. Zero passes, as long as
  byte 63 matches. A real DDR DIMM carries real values here (unknown in detail).

The L1's `serial all` printer shows bytes 95 to 98 as the DIMM serial. Its
DIMM-validation step reads bytes 95 to 98 and 128 to 151, but only for some type
letters. On letter `6` the column prints `N/A` (established for the printer). Nothing
traced reads byte 99.

**Real Cx-brick SPDs.** Cx-brick DIMMs are DDR SDRAM: 512 MB DIMMs built from
128-Mbit devices and 1 GB DIMMs from 256-Mbit devices, sold as premium-directory
kits (established in the Cx-brick addendum, `007-4572-001` table 2, page 4). No
Cx-brick SPD dump is known. The nearest real data is the `serial all` DIMM table of
an Origin 350 node board, which prints bytes 64 to 71 and 95 to 98, the part number
from bytes 73 to 90, the revision from bytes 91 and 92, and a speed from byte 9.
That capture shows Samsung parts (`M3 46L2820DT2-CA0`, revision `2D`, speed `10.0`),
so byte 9 is `0xa0` (observed in the posted output).

The fitted DIMM population per node is unknown. The Cx-brick addendum's rules for
DIMM pairs (first pair in slots 0 and 1, both DIMMs of a pair alike) are the only
published source for it.

## Board record format

The router records use the board-record format the L1 serves for every board
(inferred, from public Linux `v2.5.40` `include/asm-ia64/sn/eeprom.h` and
`arch/ia64/sn/io/eeprom.c`). A field's type/length byte has the type in bits 7:6
(`11` is 8-bit ASCII) and the length in bits 5:0. An area's byte 1 is its length in
8-byte units. The area's bytes, `8 x` that length, sum to zero modulo 256, the last
byte being the checksum.

- **Chassis area (area 1):** format byte, length, chassis type, part-number field
  (up to 20 bytes), serial-number field (up to 10 bytes), padding, checksum. Public
  Linux says the chassis type is always `0x17`, rack mount (inferred for the driver;
  unknown for a router).
- **Board area (area 2):** format byte, length, language (0), three-byte
  manufacturing date in minutes from 1996-01-01, then type/length-prefixed fields:
  manufacturer (up to 10 bytes), product name (up to 14), serial number (up to 10),
  part number (up to 20), one FRU file byte, board revision, an EEPROM-size field and
  one size byte, a temperature-waiver field, then the end marker `0xc1` or, on main
  boards, further key fields. The area pads to its length and ends with the checksum.

Field text: the router's EEPROM stores the part as `030_1634_002` with revision `_B`
(R-brick) or `030_1634_003` with `_A` (NUMAlink module). Software prints them with
hyphens. The product name is not converted (inferred, from the one printed C-brick
EEPROM dump in `007-3938-001` page 47, part `030_1604_001`, revision `_F`, and the
underscore-to-hyphen conversion in public Linux).

Keep each area at or under 512 bytes. The host's read buffers are 512 bytes and its
chunk loop has no bound of its own (inferred).

## Part numbers and names by product

**R-brick (Origin 3400/3800, Onyx R-bricks).** `ROUTER`, `030-1634-002`, revision
`-B`. Observed on both R-bricks of an Origin 3400 `hinv -vm` posted 2009-04-06
(inferred, a posted inventory). The 3800 and Onyx R-brick rows are inferred, with no
inventory retained.

**NUMAlink module (Origin 300 and Origin 350, Onyx 350).** `ROUTER`, `030-1634-003`,
revision `-A`. Observed in retained inventories from three machines: an Origin 300
`hinv -vm` posted 2013-03-02, an Origin 350 `hinv -vm` posted 2009-12-12, and Onyx
350 inventories posted 2021-07-22 to 2021-07-29 (inferred, posted outputs). The two
part numbers differ in the last group and the revision letter, so they are different
boards for this note's purpose. Whether the router silicon differs is unknown.

A 2004 reseller stock list in `comp.sys.sgi.marketplace` names `030-1631-002` as
"ROUTER POWER BOARD, R-BRICK" and `030-1634-002` as the "SN1, ROUTER BOARD, O3000"
(Usenet message `a47377f9.0401261309.38ca70ab@posting.google.com`). That is inferred
as the R-brick's power board part, but no boot path reads component 0, so this note
does not depend on it.

**Cx-brick router.** The name `ROUTER` is inferred. Every retained Origin 3000-family
router label uses it, and the Cx table names the entry `ROUTER`. The part and revision
are unknown. The Cx router is a different board from the R-brick's. It carries the
same router ASIC, the brick's L1 controller, four NUMAlink 3 connectors, two internal
XIO connectors, four sets of node-board connectors and its own 48 V to 2.5 V converter
(established in `007-4653-001` printed page 57 and `007-4572-001` page 4). So its part
is neither `030-1634-002` nor `030-1634-003` (inferred). The brick serial the L1 shows
is the `ROUTER` record's serial, so on a real Cx-brick it is the router board's barcode
(inferred).

No retained Origin 3900 or Onyx 3000-with-Cx-brick inventory exists. The inventories
of IP53 and IP59 systems are all Origin 350, Onyx 350 and Tezro machines, which have no
router.

## Boot firmware and kernel reads of the router record

### Who reads the record, and when

The boot firmware reads a router's record once per router, during the global boot sequence after the KLCONFIG updates for routers and hubs (which follow the `Checking partitioning information` console line). Each node's local master looks at its own hub's NUMAlink neighbour. If the neighbour is a router, it finds the highest-numbered router port that has a hub attached and reads the router's record only when its own hub is the one on that port (inferred: the compared byte of the hub entry is the router port it arrives on). So exactly one node per router performs the read. A second pass, run by a local master when one bit of a boot-firmware global state word is set (the bit depends on a boot flag; what sets either is unknown), reads the record again for every router whose board entry matches the pass's argument.

Grade: software expectation (read from the shipped firmware); `inferred` for the "one node per router" reading. Source: PROM 6.210 (SGI IP35 boot firmware), router-record path.

### How the boot firmware reaches and reads the record

1. Find the vector route from the local hub to the router. If there is none, print `Internal error: could not find route to dest` and give up.
2. Take the router's lock, the same lock the router-identity step uses: a vector read of the router's scratch register 3 through its set-if-zero alias at offset `0x518`, retried with a 10,000 microsecond pause for up to 3,000,000 microseconds (units inferred from the clock and delay calls). If it cannot take it, print a could-not-lock line that names the route.
3. Open an L1 context through the router's UART on that route, then a subchannel to address `0x0ffff000` (the local L1).
4. Send `0x0006` for component 1, area 1, offset 0, length 64; repeat with the offset advanced by 64 and the length the smaller of the remaining count and 64, until the reply's remaining count is 0. Then do the same for area 2. The two area buffers are 512 bytes and the chunk loop has no bound of its own, so an area longer than 512 bytes overruns them (inferred).
5. Release the lock with a vector write of 0 to offset `0x118`. A failure here prints a could-not-unlock line naming the route and returns without the `Error on EEPROM vector read` line.

The L1 answers a request whose offset equals the area length with minus 105 (the generic out-of-range answer the L1 gives every EEPROM read).

Grade: software expectation; units of the lock timing inferred; minus 105 for an offset equal to the area length inferred from the generic handler. Source: PROM 6.210 router-record path; L1 firmware 1.44.0 range 2 `0x0006` handler for the minus 105 answer (the same codes appear in `software/firmware/l1/sn2-dimm-spd-request.md` for the later generation).

### Failure conditions and messages

A router read fails when any `0x0006` reply carries an error code, when an area's length byte is 0, or when an area's checksum is not zero. The label step then fails with `WARNING: <component>: bad part number format in EEPROM` (or `product name`, `serial number`, `board revision`) when one of those four board-area fields is not typed 8-bit ASCII (type bits `11`), or with `no board info area in EEPROM` when there is no board area (not reachable on this path). On any failure the firmware prints `Error on EEPROM vector read (vec=0x<route>)`, where the value is the route found in R2 step 1, and continues; boot is not stopped and the caller does not test the result. After an area-read failure the label is empty (the buffer is cleared first); after a field-type failure it holds the fields built so far, such as `Part:<part>;Name:`. Which route value appears for the router cabled to the reading hub is not established; no real capture prints the line.

Grade: software expectation for the conditions and messages; unknown for the route value. Source: PROM 6.210 router-record path.

### The label the boot firmware builds

The label is built from the board area only: `Part:` part number, `;Name:` product name, `;Serial:` serial number, `;Revision:` revision, then the fixed text `;Group:ff;Capability:ffffffff;Variety:ff`, then `;Laser:` and a value derived from the serial (R6). The label is stored in KLCONFIG storage and its offset recorded in the router's board record on each node. A line `*** ROUTER MFG NIC <label>` (first pass) or `*** M ROUTER MFG NIC <label>` (second pass) is printed only when a firmware output condition is set (inferred: verbose mode); no retained console shows it. The chassis area is read and its length and checksum are checked, but none of its fields reaches the label. The power board (component 0) is not read on this path.

Grade: software expectation. Source: PROM 6.210 router-record path and label builder.

### What the IRIX 6.5.30 kernel does

The IRIX 6.5.30 IP35 kernel's EEPROM routine, for a router board, opens a subchannel to the local L1 through the router's UART and reads component 1's chassis area, then its board area. For the router power board it reads component 0's board area only. Any failure returns an error and no label is attached to the router vertex. The label has the format in R4. For a router whose read succeeds, `hinv -m` prints under `Location: /hw/module/<rack><r><slot>/router` the line `ROUTER Board: barcode <serial> part <part> rev <revision>`, and with `-mvv` also `Group ff Capability ffffffff Variety ff Laser <16 hex digits>`. When the read fails `hinv -m` prints no router `Board:` line (inferred from the return path).

Grade: software expectation; observed for the printed form; inferred for the failed-read result. Source: IRIX 6.5.30 IP35 kernel EEPROM object, router read routine and label return path; retained `hinv` output from real machines.

### The `Laser` value

The `Laser` value is the board serial's alphanumeric characters read as a base-36 number and printed as 16 hex digits (public Linux computes it this way). An `hinv -mvv` capture of an Onyx 350 prints the router line `Group ff Capability ffffffff Variety ff Laser 00000000542f15ec` for barcode `NCW164`, and base 36 `NCW164` is `0x542f15ec`. Of the 22 `Laser` lines in that capture, 20 match their barcode this way; the two that do not are crosstalk option cards, whose values are also shorter, so their identity probably does not come from an L1 EEPROM record. The formula is confirmed only for the boards the L1 serves. Serial numbers in the posted inventories are three letters and three digits.

Grade: observed (formula checked against 20 hardware printouts); established as the public driver's rule. Source: Public Linux 2.5.40 IA-64 SN1 I/O code (the label routine); Onyx 350 `hinv -mvv` posted 2021-07-22.

### Real consoles and inventories print no router EEPROM error

No retained real capture prints `Error on EEPROM vector read`. Two real PROM 6.210 consoles that contain a router go from `Checking partitioning information` straight to `Local slave entering slave loop` with no error line: an Origin 300 with two base modules and a NUMAlink module (posted 2010-11-11, discovery line `Found 3 objects (2 hubs, 1 routers)`) and an Onyx 4 with eight hubs and one router (posted 2014-08-30). Inventories from three machines print the NUMAlink module's router board, and an Origin 3400 `hinv -vm` (posted 2009-04-06; no PROM console in it) prints both R-brick boards, so the kernel's read succeeded there. So on hardware the router L1 answers component 1's chassis and board areas with valid, checksummed data and the firmware prints nothing (inferred; the R-brick case rests on its inventory and the shared code path, since no real R-brick console is retained). One observation does not fit: the 2010-11-11 Origin 300's `hinv -vm` under IRIX 6.5.22 lists no router lines at all although its firmware printed no error. Whether 6.5.22 inventories routers differently or that kernel's read failed is unknown; the same machine under 6.5.30 would settle it.

Grade: observed for each capture; inferred for the conclusion. Source: Posted PROM consoles and `hinv` captures named above.

## SPD use by the boot firmware, real SPDs and the validation step

### SPD presence check by the boot firmware

During node memory set-up the boot firmware reads each node's eight SPD records with one area-4 `0x0006` read per DIMM, in 64-byte chunks until the remaining count is 0. A DIMM counts as present when the read succeeds, byte 64 is not `0xff`, and byte 63 equals the low byte of the sum of bytes 0 to 62. A minus 107 reply (the L1 found the SPD checksum bad) makes the firmware set byte 64 to `0xff`, so that DIMM counts as absent. The L1 checks bytes 0 to 63 (established for the Origin 300 image, inferred for range 2). Every one of bytes 0 to 62 counts towards the checksum.

Grade: software expectation; inferred for range 2's own check. Source: PROM 6.210 node memory set-up; the Origin 300 image's SPD check as documented in `software/firmware/l1/` (L1 request notes).

### Device width from SPD byte 13

The firmware decides each DIMM pair's device width. A memory self-test, run first, decides it where it can. For a pair the self-test leaves undecided, it uses byte 13 of the present DIMMs: 4 marks the pair x4, 8 or 16 marks it not x4, and two DIMMs of a pair that disagree leave it undecided; other values are ignored. The result is one bit per pair in the memory configuration register.

Grade: software expectation. Source: PROM 6.210 node memory set-up.

### Bank size from SPD byte 31, and the sizing probe

The firmware sizes each bank with an address-pattern probe of the memory itself, which also decides premium or standard directory. Only when the probe finds nothing for a bank, and that bank's DIMM is present by R8, does it take the size from byte 31: `0x10`, `0x20`, `0x40`, `0x80` and `0x01` give size codes 1 to 5 (64 MB to 1 GB) and any other value gives 0. A bank sized that way counts as standard directory. When the two banks of a pair come out nonzero and different, by either route, the firmware prints a memory sizing warning and sets both to the smaller. Promlog variables can override both size and directory type. Memory timing comes from fixed values, the hub clock and a promlog override, not from the SPD. So an SPD that says a DIMM is present while its bank's probe finds nothing makes the firmware configure that bank at the byte 31 size with no memory behind it. No other SPD byte is interpreted on this path: not the memory type (byte 2), the timing bytes or bytes 65 to 127; byte 99 and bytes 95 to 98 are not read by the firmware.

Grade: software expectation. Source: PROM 6.210 node memory set-up (SPD reads, size-code step, bank probe).

### Real SPD observations

The Origin 350 capture posted 2010-10-22, from the L1 `serial all` DIMM table of the IP53 node, shows for all eight DIMMs of both nodes the manufacturer bytes `CE 00 00 00 00 00 00 00` (Samsung), part `M3 46L2820DT2-CA0`, revision `2D` and speed `10.0`, so byte 9 is `0xa0`. An Origin 300 capture posted 2010-11-11 shows the same Samsung family (`-ET3-CA0`, revision `3E`) beside `CM2201B` parts whose manufacturer bytes start `7F 7F FE`, at speed `8.0`. No retained capture prints bytes 2, 5, 13 or 31. That they hold 7 (DDR SDRAM), the rank count, the device width and the rank density of a 512 MB or 1 GB DDR DIMM is inferred from the manual and the JEDEC layout; the exact values are unknown.

Grade: observed for the printed values; inferred for the rest. Source: Posted `serial all` tables above; JEDEC SPD layout.

### L1 DIMM-validation step and `serial all` printer

The L1's DIMM-validation step behind the `SGI` column of `serial all` reads bytes 95 to 98 and a block at bytes 128 to 151, and runs only for personality letters `5`, `@`, `O`, `B`, `F`, `H` and `L`; on letter `6` the column prints `N/A`. The printer needs an SPD record at least 99 bytes long; range 2 sizes the record larger than that. Nothing traced reads byte 99.

Grade: established for the letter list if the routine was read in full (an earlier note says it was read); the RE page already says "only for some type letters". Source: L1 firmware 1.44.0 range 2 `serial all` DIMM printer and validation step.

## Further identity readings

### `0x0003` stored letter and the identity read window

The letter the L1's constructor stores for a Cx-brick (`L`) is not the byte `0x0003` returns; the reply is the stored personality letter `6` (`0x36`), with the two substitutions listed on the request-by-personality page, neither for `6`. The identity routine's read of the board record at `0xa4` uses a 256-byte window, while the registered table entry for the same record has a capacity of 512 bytes; both are inferred to be the same EEPROM (same selector and address).

Grade: inferred for the sameness; established for the letters by an earlier note's reading. Source: L1 firmware 1.44.0 range 2 `0x0003` handler and identity routine (an earlier reading, not re-read for this page).

### Origin 300 and R-brick `hinv` form and per-product serials

Every retained Origin 3000-family inventory prints the router as `ROUTER Board`; Origin 2000 captures print `ROUTER_IR1 Board`, a different board. The name word is taken from the board area's product-name field (public Linux; the IRIX kernel builds the same label). Barcodes in the retained inventories are three letters and three digits; the three machines with the NUMAlink module board are an Origin 300 (`hinv -vm` posted 2013-03-02), an Origin 350 (posted 2009-12-12) and one Onyx 350 (inventories posted 2021-07-22, 2021-07-27 and 2021-07-29; same barcode in each), all `030-1634-003 rev -A`; the Origin 3400 prints `030-1634-002 rev -B` for both its R-bricks.

Grade: observed. Source: Retained captures named in an earlier note.

Unknown (SPD record length): the page's registration table gives each SPD entry a capacity of `0x0100` (256 bytes), while an earlier reading says range 2 sizes each record at 160 bytes and the boot firmware reads all 160; the table capacity is a ceiling and the length the handler reports for an area-4 read could differ. Would be settled by reading the area-4 reply path of the range 2 `0x0006` handler at `0xffe14876`.

## Unknowns

| Unknown | What settles it |
|---|---|
| Power-board (component 0) record contents, and which software reads it. On a Cx-brick, the power inlet record's contents | an L1 `eeprom` or `serial all` listing on an R-brick, NUMAlink module or Cx-brick; tracing the kernel's power-board read callers |
| Router board chassis-area contents (type, part, serial) | the same listing |
| Board-area manufacturer, date and extension fields of a router record | the same listing |
| Cx-brick router name, part and revision | an IRIX `hinv -m` on an Origin 3900 or Onyx 3000 with Cx-bricks, or an L1 `serial all` from a Cx-brick |
| Real Cx-brick SPD bytes 2, 5, 13, 31 and the timing bytes, and the fitted DIMM population per node | an L1 `serial all` or SPD dump from a Cx-brick, or the JEDEC data sheet for the DIMM part |
| Whether the host asks components 1 and 2 for a board area on a Cx-brick node link (component 1 answers minus 104) | tracing the local I/O-board path's callers in the boot firmware and the kernel |
| Which kernel paths ask for DIMM SPDs | tracing the callers of the kernel's node-board EEPROM reader |
| Whether a NUMAlink module L1 runs personality `R` | `brick` output from a NUMAlink module L1 |
| Why an Origin 300 under IRIX 6.5.22 lists no router although its boot firmware printed no error | that machine under IRIX 6.5.30, or the 6.5.22 kernel's router path |

## Sources

- L1 1.44.0 package 2 (`MIPS 2MB image`), container range sha256
  `22e340c4657850647ce06e36173f6e671359ed8d26a6468c3c0ef6bde644540c`, body sha256
  `ac81f501f01c6789e756ab1f5ec69fadb1e4c04225511d541340831686e04e70`. Source of the
  personality `6` table, the port rule and the other `6` answers (Unverified here).
- Public Linux `v2.5.40`: `arch/ia64/sn/io/eeprom.c`, `include/asm-ia64/sn/eeprom.h`,
  `include/asm-ia64/sn/ksys/l1.h`.
- `007-4653-001`, *SGI Origin 3900 Server User's Guide*, printed page 57 (router board
  and power entry module contents).
- `007-4572-001`, Cx-brick addendum, page 4 (router board contents; table 2, DDR SDRAM
  DIMMs and device densities).
- `007-3938-001`, printed page 47 (C-brick EEPROM dump, field text form).
- Usenet message `a47377f9.0401261309.38ca70ab@posting.google.com` (reseller stock list,
  posted 2004-01-26).
- Posted inventories and consoles: Origin 3400 `hinv -vm` (2009-04-06), Origin 350
  `hinv -vm` (2009-12-12), Origin 300 `hinv -vm` (2013-03-02), Onyx 350 `hinv` and
  `hinv -mv`/`-mvv` (2021-07-22 to 2021-07-29), Origin 350 `hinv -mv` with `serial all`
  DIMM tables (2010-10-22), Origin 300 console and `hinv -vm` (2010-11-11).
