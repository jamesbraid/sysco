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

- **What brick type should a V-brick report?** Inferred: `X`, not `V`. The L1 1.44.0 firmware takes its letter from the name fields of two board EEPROMs (I2C `0xa4`, then `0xa8`) and falls back to a stored setting only when neither name is known; a logic board named `XBRICK` gives `X`, and the owner's guide describes the V-brick as the same 4U chassis with a midplane XBridge. `V` is written only by the IP53 2U graphics personality (riser EEPROM `2U_AGP_RISER`, node disabled), a stored `V` is refused at start-up and becomes `?`, and `brick type` cannot store `V` ([../../software/firmware/l1/personalities.md](../../software/firmware/l1/personalities.md)). The IP35 PROM and IRIX name the letter `V` `CGbrick` (board type `0x78`), and the L1 1.44.0 Chimera profile has a `V` letter (`CG Voyager`) with its own fan table ([../../software/firmware/l1/chimera-env-tables.md](../../software/firmware/l1/chimera-env-tables.md)), but that is the Onyx4 graphics brick that holds a node board, not the V-brick. An earlier version of this page named `V`; the firmware letter rules above supersede it. No V-brick L1 reply has been captured: would be settled by a `brick` or `eeprom` listing from a real V-brick.
- **Does the V-brick L1 answer with the X-brick's board records?** Unknown. No retained image or capture holds a V-brick L1's record table; the closest evidence is the Chimera tables above. Would be settled by an `eeprom` or `serial all` listing from a V-brick.
- **Does anything in the N-brick or attached-brick identity duplicate when a second graphics pipe sits behind it?** Each brick's L1 answers its own rack and bay from settings 1 and 2 (request `0x0003`/`0x0002`, [../../software/firmware/l1/serial-number-requests.md](../../software/firmware/l1/serial-number-requests.md) and [../../software/firmware/l2/config-request-reply.md](../../software/firmware/l2/config-request-reply.md)), so a duplicate rack and bay can arise only when two L1 models carry the same two settings; nothing in a real L1's identity is shared between bricks. Inferred.

## Topology

- Hint. The *SGI Onyx 3000 Series Graphics System Hardware Owner's Guide*,
  007-4264-002, printed pages 52 to 55 (PDF pages 70 to 73), places an L1 controller on the V-brick
  power board; the guide (printed p. 54) says it drives the front panel display. That controller is separate from the XBridge midplane board and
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

## Further readings: lowercase `v`, the host-side letter table and open identity questions

### Lowercase `v` is the CG brick

The byte `0x76` (lowercase `v`) is the L1 brick-type code that the later SN2-era public headers name `L1_BRICKTYPE_CHI_CG` and map to the CG brick (the Onyx4 graphics brick that also holds a node board) and its hardware-graph name `CGbrick`. The public SN2 kernel lowercases a letter before its table lookup; PROM 6.210 and IRIX 6.5.30 do not. They match uppercase only and give a lowercase letter no case, so a V-brick answering lowercase `v` would get a board record of the unknown type and an "Unexpected I/O brick type" line. Public Linux IP35-era headers list the type replies `4 C I P R X Y N #`, uppercase, with no graphics brick; the module-type table `crikxdpn%#012345` has no `v` or `g`. The L1 guide's brick-type table lists c, i, p, r, x, n and g, yet the same guide counts the V-brick among the bricks whose L1 runs the XBridge `ioport` commands (007-3938-001 printed pp. 42, 55).

Grade: inferred for "0x76 is the CG brick, not the V-brick" (public headers plus published inventories); established for the PROM and kernel matching uppercase only (from the shipped objects, per an earlier note's reading). Source: Public Linux headers `arch/ia64/include/asm/sn/l1.h` (line 29) and `include/asm-ia64/sn/ksys/l1.h` (lines 290 to 299, 121); `arch/ia64/sn/io/sn1/klconflib.c` line 847; `arch/ia64/sn/io/sn2/l1_command.c` lines 122 to 123, 149, 207 to 208; Onyx4 guide 007-4634-002 printed pp. 1, 2, 68 (pipes at `001c12/CG:15/0`); two public PROM inventories listing `CGBRICK Bridge` in a module that holds an IP35 node board.

### IRIX 6.5.30 per-head lookup: accepted letters and what each changes

The XBridge/Bridge attach routine in the IRIX 6.5.30 IP35 kernel checks the raw type letter from the brick's own `0x0003` reply (unchanged except that `#` becomes `=` on a node with base I/O). It does not read the module id, KLCONFIG or the PROM's name. It accepts, uppercase only, `# % & 0 4 7 8 = A I N P Q X Y`. Slot discovery always covers 0 to 7 whatever the letter. The letter selects only the slot range for initial read-response buffers and reset: the default is 0 to 7 with reset up to slot 3; `P` and `%` narrow it to slots 1 and 2 and reserve eight buffers for each; `I`, `A` and `4` narrow it to 1 to 6 (or 1 to 5) on widget 15 and to 1 and 2 on widget 14; the other accepted letters change nothing. Any other letter, `V` among them, prints `Unknown bricktype: 0x<letter>` once per PCI head and leaves the bridge as an accepted `0` leaves it. For a V-brick with no cards the warning has no effect on the attach path beyond the message. Of the accepted letters, `0` would silence the warning with no other change on the attach paths read, and `I` would silence it while renaming the brick Ibrick and narrowing the buffer and reset range; IRIX ties `0` to a graphics brick with a node board and `I` to the I-brick, so neither is a V-brick letter (inferred). A wider buffer and reset range changes nothing visible on an empty bus (inferred from the public SN2 `pcibr_rrb.c`). The PIC attach (kernel `pic.o`) names a `V` or `0` brick's buses `agp/0` and `agp/1` and limits its buffer and reset range to slot 0; the XBridge attach has no case for `V`.

Grade: software expectation (shipped kernel; drivers); established by the sysco rule on reading a whole routine for the accepted-letter list, per an earlier note. Source: 5.30 IP35 objects (the XBridge/Bridge attach routine and the PIC attach routine); the buffer-range semantics were compared against the public SN2 Linux driver `pcibr_rrb.c` lines 763 to 846.

### V-brick L1 reply and the model-independent identity facts

No public source assigns a V-brick type code. The brick-type table of the L1 guide, the OpenBSD and Linux headers, and the owner guides give none. The V-brick's front-panel location string or its L1 `brick` command, which prints a `type:` field (the form is on 007-4634-002 printed p. 19), would settle it. The CMN compliance list for the Origin and Onyx 3000 bricks names a G-brick and no V-brick (007-4476-001).

Grade: unknown. Source: As named.

## Origin 300 attachment

### Origin 300 and V-brick

No SGI manual documents an Origin 300 with a V-brick or a V12 behind its rear XIO connector. The Origin 300's rear XIO connector is a Crosstown2 connector cabled at 800 MB/s that SGI documents for an InfiniteReality pipe (Origin 300 User's Guide 007-4365-002 printed p. 8; Onyx 300 Graphics System User's Guide 007-4509-002 printed pp. 3 to 5, 13, one compute module per pipe). In January 2003 an SGI engineer said in a public newsgroup post that the Origin 300 chassis has an XBridge rather than the "Xbow" a C-brick has, and that its port is the same kind of port as one slot of an X-brick, not the port that connects I-, P- and X-bricks to a C-brick; his later posts say the XBridge-to-XBridge links inside a P-brick are not electrically the same as a Bedrock-to-XBridge link, and that an Origin 300's XBridge cannot be tied to a P-brick's XBridge across a cable while a Bedrock can tie to a remote XBridge (message ids `3E2FF491.5080706@brussels.sgi.com`, `3E3875FB.6000800@brussels.sgi.com`, `3E392983.7060905@brussels.sgi.com`, 2003). Opinion, not a manual. The Origin 300's rear connector's XBridge port is unknown.

Grade: unknown for the route; the posts are opinion. Source: As named.

The enclosure, ports, midplane XBridge and what the PROM and kernel do with a V-brick are in [vbrick-enclosure-and-attachment.md](vbrick-enclosure-and-attachment.md).
