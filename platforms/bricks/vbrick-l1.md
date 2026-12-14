# V-brick L1 controller: published sources

The Onyx 3000 V-brick carries an L1 controller of its own. No firmware image
sysco reads covers it, and no reply it gives has been captured. This page
collects what the published SGI manuals and one public OpenBSD header say about
it, and what they leave open.

Grades follow [l1-board-contract.md](../../devices/l1_board/README.md) section 1, with one
addition: a fact taken from a manual or a driver that no firmware image confirms
is a **hint**, not established. Nothing here gives a register, a reply value or
an address in an image.

## Short answers

- **What brick type should a V-brick report?** The best-supported letter is `V`: the IP35 PROM and the IRIX kernel name the type letter `V` `CGbrick` (board type `0x78` in the PROM's naming switch), and the L1 1.44.0 Chimera profile has a `V` letter (`CG Voyager`) with its own fan table ([../../software/firmware/l1/chimera-env-tables.md](../../software/firmware/l1/chimera-env-tables.md)). Software expectation; no source shows that a `CGbrick` is the Onyx 3000 V-brick, so that tie is inferred. Whether a real V-brick L1 reports `V` (rather than `?`, `0` or another letter) is unknown, would be settled by a `brick` or `config` line from a real V-brick.
- **Does the V-brick L1 answer with the X-brick's board records?** Unknown. No retained image or capture holds a V-brick L1's record table; the closest evidence is the Chimera tables above. Would be settled by an `eeprom` or `serial all` listing from a V-brick.
- **Does anything in the N-brick or attached-brick identity duplicate when a second graphics pipe sits behind it?** Each brick's L1 answers its own rack and bay from settings 1 and 2 (request `0x0003`/`0x0002`, [../../software/firmware/l1/serial-number-requests.md](../../software/firmware/l1/serial-number-requests.md) and [../../software/firmware/l2/config-request-reply.md](../../software/firmware/l2/config-request-reply.md)), so a duplicate rack and bay can arise only when two L1 models carry the same two settings; nothing in a real L1's identity is shared between bricks. Inferred.

## Topology

- Hint. The *SGI Onyx 3000 Series Graphics System Hardware Owner's Guide*,
  007-4264-002, printed pages 52 to 55 (PDF pages 70 to 73), places an L1 controller on the V-brick
  power board. That controller is separate from the XBridge midplane board and
  the V12 boards. The guide does not give the controller's type, firmware or
  serial.
- Hint. The same guide, printed page 131 (PDF page 149), describes an Onyx 3000 management
  connection that runs from the C-brick and R-brick to an L2. It is written for
  Onyx 3000. It does not show how a V-brick L1 attaches to anything, and it does
  not apply to the Origin 300.

## Type character

- Hint. The *SGI L1 and L2 Controller Software User's Guide*, 007-3938-002,
  printed page 39 (PDF page 61), lists `?` as an unknown brick type in its configuration
  table. `?` is byte `0x3f`. The table is a label, not a reply. No source held
  shows that a V-brick L1 returns `0x3f` for the brick-type request.

## No-data reply status

- Inferred, from a software expectation. The OpenBSD SGI L1 header,
  `sys/arch/sgi/sgi/l1.h` at commit `2df91d80c104636deeef8124252ddd5951b55fbf`,
  names local addressing, general task 6 (EEPROM read) and a reply status for "no data" called
  `L1_RESP_NXDATA`, defined as the unsigned `-0x68`, which is -104.
- The L1 request tables for packages 1, 3 and 5 return -104 as "no data" for
  brick serial and system serial when the value is absent, and package 1 does
  the same for inventory (see
  `formats/l1_pkg1_requests/format.toml`, `formats/l1_pkg3_requests/format.toml` and
  `formats/l1_pkg5_requests/format.toml`; established there). The driver name and the
  image value agree on the number.
- The same header defines no V-brick reply and no reply for an unknown
  identity. A reply of -104 from a V-brick L1 would be a choice, not something
  the header or the manuals establish.

## Unknown

- Whether a V-brick L1 answers the brick-type, serial, EEPROM or sensor
  requests at all, and with what.
- The V-brick type character, and whether any type character is assigned.
- Whether the stock IRIX host command enumerates a V-brick L1. The manuals and
  the OpenBSD header do not say.

Routes tried: the two Onyx 3000 and L1/L2 manuals, checked by title and printed
page, and the OpenBSD header at the commit above. A reading of an image that
carries a V-brick controller would settle the first two unknowns. Nothing held
here includes one.
