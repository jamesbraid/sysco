# L1 in the Origin 300 PCI expansion chassis

The Origin 300 PCI expansion chassis has an L1 of its own. It runs the same
selected L1 1.44.0 image as the compute chassis, and takes a different
personality from its type character and its board inventory. It has no
processor. The firmware registers four board-record positions: a power board,
a PCI logic board and two BIC positions. How many BIC boards the product
fits is not settled here.

Grades follow [l1-board-contract.md](../../devices/l1_board/README.md) section 1.

**Source and status.** Each item below was re-read in the 1.44.0 package 1
listing (the Fuel/PE/O300 1 MB image, load address `0xffe00000`) and carries
its address. Items marked inferred are call-path readings that were not traced
to the end.

## Identity

- General request `0x0003` returns the stored brick-type character (handler
  `0xffe11ffc`, [request-code-names.md](../../software/firmware/l1/request-code-names.md)),
  which is `0x25` on the expansion chassis (established;
  `PCI_EXPANSION_TYPE` in `devices/l1_board/registers.toml`). The identity
  routine sets `%` from the record names `PEBRICK` (record `0xfe`) or `BIC`
  (record `0xfc`) and tests for `0x25` at `0xffe555be`. The compute
  chassis returns `0x34` for the same request, the character `4` that
  [l1-board-contract.md](../../devices/l1_board/README.md) uses for the IP45 brick.
- `0x25` is the character `%`. The board-name table in the same contract
  assigns `%` to the BIC record, so the two readings agree.
- Because the reply is the stored character, the type comes from stored state,
  not from a probe of the chassis.

## Board-record positions

The expansion controller has four kind-1 board-record positions, registered
from the table at `0xffe44a14` (four 12-byte entries: selector, capacity, kind
and a name pointer to `POWER`, `LOGIC`, `BIC 0` and `BIC 1`). Each position's
configured M-Bus selector matches the default wire table for the four reserved
record numbers (`0xff` to `0xfc`) that
[l1-board-contract.md](../../devices/l1_board/README.md) section 8 gives:

| Ordinal | Owner | Configured selector | Default record number |
|---|---|---|---|
| 0 | Power board | `0xa4` | `0xff` |
| 1 | PCI logic board | `0xa8` | `0xfe` |
| 2 | BIC position 0 | `0xa0` | `0xfd` |
| 3 | BIC position 1 | `0xac` | `0xfc` |

- The table at `0xffe44a14` sets a capacity of `0x0200` for each position (established).
  This is a table value. It is not a probed EEPROM size and does not show that
  the device holds that many valid bytes.
- Inferred, not traced: request `0x0006` takes the same ordinal as its
  component argument and uses the kind-1 area, chunk and error rules of the
  compute chassis.
- Inferred, not traced: a read of a BIC position with no board fitted returns
  an absence error, and the present BIC record is returned. The error code is
  not carried here.
- The expansion personality's table at `0xffe44a14` and its registration
  routine `0xffe44544` list no IO-8 record and no memory-module record
  (established for the registered tables; other paths were not searched).

## Rack and bay latch writes at startup

Software expectation, selected 1.44.0 package 1 (Fuel/PE/O300 1 MB image, SHA-256 `0c969f9e98c73826495dc37bff685b3403e248993ba92194a288333d9d42b2f4`), read in the listing for this page.

- Controller startup calls the expansion initialiser through an installed product callback (call at `0xffe105c0`); it calls the rack/bay writer at `0xffe4464c`, which is the routine at `0xffe5da50`. The routine reads settings 1 (rack) and 2 (bay) and packs `((rack & 0x3ff) << 6) | (bay & 0x3f)`, the same packing the L1 uses for its own address.
- For each of two registered positions, and only when its presence byte is set, it writes the high byte of the packed word first and then the low byte, each as a one-byte-payload transfer through the common transfer routine at `0xffe65b3c`. A failed high write logs and the low write is still attempted; a failed low write logs and the loop moves to the next position (`0xffe5dade` to `0xffe5db8a`).
- The initialised flag at `0x30000418` is set at `0xffe5db90` after the loop, whatever the writes returned, so the flag does not show that a write completed.
- The transfer routine returns a completion status after command and payload processing, and the status can be an error after the firmware's own cache has changed.
- Carried from the Origami datasheet's earlier reading, not re-derived here: the destination is bus 0, address byte `0x8c` for position 0 and `0x8e` for position 1, with command `0x13` for the high byte and `0x12` for the low byte. These are software observations, not electrical address conventions or a register specification.

Unknown: what the BIC does with the writes (that it holds a latch read back at the second board window is inferred from the matching `(rack << 6) | bay` packing on the PROM side, on the chips repository's Origin 300 PCI expansion module page); would be settled by a capture of the controller bus during startup or a BIC register specification.

## UART selectors and slots

- Type `0x25` associates UART API selectors 3 and 4 with software slots 1 and 2
  (established: the peer-link initialiser `0xffe2dba4` jumps through a table at
  `0xffe2dcd6` indexed by type minus `0x21`; the `%` arm at `0xffe2dd96` stores
  3 and 4 in the slot 1 and slot 2 entries).
- Type `0x34` associates selectors 3 and 4 with slots 1 and 9 (arm
  `0xffe2dda2`). This matches the peer-slot mapping in
  [rs422-router.md](../../software/firmware/l1/rs422-router.md).
- These are software tables. They do not establish which connector a selector
  reaches, and they do not allow forwarding between slots with the same number.
- Software expectation (call paths; an earlier reading of the selected image, not repeated here), previously graded inferred: the expansion path skips the compute chassis's port
  naming, output queue and writer task, and its common endpoint initialiser
  writes a RAM descriptor without touching UART registers. Unknown whether that reading covered the type `0x25` initialiser in full; would be settled by reading it and citing its address.
- The selected image probes four external UART blocks and configures peer
  selectors 3 and 4 and management-console selector 5 for type `%`; the node
  link on selector 6 is configured for `4` and not for `%`
  ([l1-board-contract.md](../../devices/l1_board/README.md), table membership
  of the quad UART setup). These are call paths read from the image, not
  records of successful peripheral initialisation.

## Unknowns

- Whether the BIC's Bedrock UART register bank is present and ready. The
  expansion's UART probe is read from the call paths only.
- Which cable each expansion selector reaches, and whether the BIC connects
  electrically to the L1 selectors at all.
- Whether main-power control and BIC startup work as the image expects.
- What request `0x0003` returns on a real expansion chassis. A controller
  capture of that request, with the L1 version recorded, would test the reading
  above. No such capture is on record.

## Further readings from the Origin 300 node-side reading

### Expansion chassis: serial and port-service distinctions are read in full, not inferred

The selected 1.44.0 image takes a different path for type `0x25`: it skips the compute personality's port naming, output queue and writer task, and its common endpoint initialiser stores a RAM descriptor without touching any UART register. For type `0x34` it additionally configures selector 6 and attaches its processor packet service to it; type `0x25` omits both. Software expectation (call paths), not evidence that any UART initialised.

Grade: software expectation (call paths, from an earlier reading not repeated for this page; the page's own grade for the same statements is inferred). Source: an earlier reading of the selected 1.44.0 image's serial-service paths.

### Routing of I/O-brick requests by board word and class

12 of the Hub-special word at `0x34000000` and a brick class from the early `0x0003` type probe (letters `7 8 9 0 Q` are classes 1 to 5; any other letter class 0; only class 0 cached by the PROM). I/O-brick requests (`0x0003`, `0x0005`, `0x0008`, `0x000c`, `pci` text): board word `0x4`: local L1; class 3: local; `0xc` (PCI-expansion board): rack and bay from the Hub-special word at `0x35000000` then a concrete address; `0x8`: local, except a widget hint of 1 or a widget other than 14 and 15 selects the attached form; any other word with class 0 (the IP35 compute brick): always the attached form (`0x4ffff006` or `0x4ffff003`) whatever the widget; a failed request is retried with the hint cleared, to the same place (on every other row a hint-0 retry goes local); any other word with class 1, 2, 4 or 5: local for hints 0, 12 and 15, attached otherwise. `0x0008` and `0x000c` take no widget hint: local on `0x4` and `0x8` boards and any nonzero class, attached otherwise. Linux v2.5.40 `l1_command.c` sends `0x0003` and `0x0008` to the local-I/O address with no board case. A C-brick's board word reads 0 in bits 15:12 (OpenBSD `ip27.h`); a C-brick's own `0x0003` letter must not be one of `7 8 9 0 Q`, or the PROM and IRIX treat it as IP53-class and route locally."

Grade: software expectation. Source: kernel and PROM 6.210 objects.
