# elsc_nvram

Byte addresses inside block 7 (0x700 to 0x7ff) of the module system controller's non-volatile store, the controller-reserved part that the host-side request set reaches. The marker byte at 0x700 and the module number at 0x708 are already read from the host driver (formats/elsc_host/format.toml); the offsets here are the other bytes of the block as the public Linux 2.5.0 SN driver names them, checked against that source. None of them is confirmed against a shipped image yet.

Source: public Linux 2.5.0 SN controller driver (arch/ia64/sn/io/l1_command.c, NVRAM_* definitions); IP27 PROM Technical Reference 108-0170-001, printed page 4-22 (addresses 1792 to 2047 reserved for the controller); no image address recorded.

The values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

Also looked up as: the module controller's NVRAM, the controller EEPROM, block 7, the configuration store, the
24C16-style store at I2C `0x50` to `0x57`, the marker byte `0x37`, the "ELSC configuration byte".

Grades on this page. The marker, initialisation, configuration bits and slave rule come from the module controller's
own firmware source in IRIX 6.5.7, read for this page (established for that release). No controller firmware image of
any release is held, so whether a later release writes the same bytes is unknown; an image of the controller firmware
of IRIX 6.5.30 would settle it. Statements marked "ELSC datasheet" are the "Configuration NVRAM" and PROM
sections of the Origami datasheet `docs/datasheets/pcf8584-elsc.md` as of Origami commit `93a7d1a993a` (its last full
revision, before it was cut to a stub). They rest on a reading of IRIX 6.5.7 PROM and
kernel source and of the 6.5.30 PROM, not re-read for this page; they are rated inferred, or established
where they describe what the PROM does. The sixteen-byte cache, its offset-12 site and the Origin 200 and Origin 2000
split in the start-up identity synchronisation were re-read in the IRIX 6.5.7 PROM source for this page and are
marked below. Runs on an emulated machine are not used.

## Topology and access

- One 2048-byte store per module controller on the module's management bus, addresses 0 to 2047; the IP27 PROM
  Technical Reference (108-0170-001, printed page 4-22) reserves 1792 to 2047, block 7, for the controller.
- Address `A` answers at 7-bit I2C address `0x50 + (A >> 8)` with the one-byte word address `A & 0xff`, the same
  convention as a 24C16 EEPROM. The controller itself uses 8-bit address `0xa0` or-ed with page value `0x0e`, which
  is 7-bit `0x57`, page 7 (established, controller source).
- An Origin 200 module has one store. An Origin 2000 module has one store shared by its four Hubs. In a
  two-module Origin 200 only the master module's controller is active. The store belongs to the controller, not to
  the node board, BaseIO or midplane (ELSC datasheet).
- Unknown: the part, the number of packages and the board that carries them. One 24C16-class part fits the
  addressing; would be settled by a module-controller parts list, board photograph or replacement-part document.
- Inferred: the store holds 2048 bytes, and the owner's guides' figure is not its capacity. Four Origin 2000 and Onyx2
  guides give the controller's NVRAM as 1024 x 8 bits (007-3453-002, printed page 65; 007-3456-003, page 113;
  007-3454-005, page 91; 007-3457-005, page 128). The IP27 PROM Technical Reference gives addresses 0 to 2047
  (108-0170-001, printed page 4-22), the controller keeps block 7 at `0x57`, and both its configuration dump and the
  PROM's inventory log use `0x000` upwards with `0x700` as the limit (IRIX 6.5.7 controller and PROM source). The
  guides may be wrong or may count one of two parts. Software alone cannot exclude a 1024-byte part that repeats
  through the address range, which would show only once the log passed `0x2ff` and overwrote block 7's alias.
- Unknown: which store the second module's Hub reaches in a two-module Origin 200; would be settled by a capture of
  that module's I2C traffic or the module wiring.

The machine's clock component is a different device. It is a battery-backed Timekeeper on the I/O controller's byte bus at chip select 0 (inferred from the PROM's clock accesses), not on the Hub's I2C bus, and the controller never sees its accesses. The configuration store above is reached by raw I2C transactions on the Hub bus.

## Layout

Block 7, as named by the public Linux 2.5.0 SN driver and the controller's own constants (offsets are within block
7; the full address adds `0x700`):

| Address | Meaning | Source and grade |
|---|---|---|
| `0x700` | validity marker, `0x37` | controller source, established |
| `0x701` to `0x704` | four-character controller password, default `none` | controller source, established |
| `0x705`, `0x706` | virtual and physical debug-switch XOR values | controller source (debug register, two bytes), established |
| `0x707` | controller configuration: bit 0 holds the fans at high speed through power cycles, bit 1 powers up automatically | controller source (`FAN_HI_CFG` `0x01`, `AUTO_BOOT_CFG` `0x02`), established |
| `0x708` | module number, 0 unassigned | controller source, established |
| `0x709` | self-test flags, two bits per node board | IRIX 6.5.7 PROM-side library offset definitions, established |
| `0x70a` | partition | same definitions, established |
| `0x70b` | domain as the Origin 2000 PROM reads it; also the controller's midplane clock-select byte (initialised to `0x78` on the full-clock midplane) | both established for 6.5.7, see below |
| `0x70c`, `0x70d` | cluster, cell | same definitions, established |
| `0x70e` to `0x7ff` | reserved for the controller, no known use | the manual reserves all of block 7 (established); that none of these bytes is used is inferred, from no source naming one |
| `0x000` to `0x6ff` | board inventory log | ELSC datasheet, inferred |

The controller source names byte `0x0b` of block 7 the second midplane clock-select store and byte `0x0a` the
first, while the PROM-side library and the Linux driver call `0x70b` the domain (established for IRIX 6.5.7: both
sources read). The two uses are one byte with two readers, and they do not exclude each other. At start-up the
controller reads `0x70b` and writes it, unchanged, to the midplane's clock-select expander for every midplane type
except one (test-clock select bits 6:3 and core-clock select bit 7 by its constants; only `0x0b` is read, `0x0a` is
defined and never read). On an Origin 2000 the PROM's start-up synchronisation reads the same byte as the module's
domain through the library's domain accessor and copies it into each node's PROM log; on an Origin 200 it does not
read it as the domain, and takes the domain from the node's own log. A controller command (`fre`, not on the Origin
200 build) reads and writes the byte as the clock selects. So a domain written with any of bits 7:3 set changes the
clock selects at the controller's next start (inferred from the two code paths; no source says the domain setters
avoid it). The first-power-up value `0x78` is also the domain value 120.

## Fresh-store values

What a model should hold in a store that has never been written (first power-up values, established for IRIX 6.5.7
controller source, see below). The marker is `0x37` and the password `none` in every build.

| Product | `0x707` configuration | `0x708` module | `0x70b` clock select |
|---|---|---|---|
| Origin 200 master | `0x02` | 0 | `0x78` |
| Origin 200 slave | never initialised, contents unknown | | |
| Origin 2000 module | 0 | 0 | `0x78` if the midplane's input bits read `0xc0`, otherwise 0 (inferred that they read `0xc0`; see [Initialisation](#initialisation-by-the-controller)) |

Bytes `0x705`, `0x706`, `0x709` and `0x70a` are written as 0 in the same transaction. Bytes `0x70c` and `0x70d` and
everything outside bytes 0 to 11 are not written, so their fresh contents are unknown (see
[Reset values](#reset-values-and-persistence)). A model holds 0 there, an approximation: an erased EEPROM usually
reads `0xff`, but the factory state of this part is not documented. A model that does not know its midplane type may
use 0 at `0x70b`, also an approximation.

## Initialisation by the controller

Established, controller source. At power-up a controller that is not the Origin 200 slave reads `0x700`. If it is
not `0x37` it writes bytes 0 to 11 of block 7 in one transaction: marker `0x37`, `none`, zero for the two switch
values, the configuration byte, module number 0, self-test 0, partition 0 and the clock-select byte. The
configuration byte is `0x02` (automatic power-up) in the Origin 200 build and 0 in the others. The clock-select
byte is `0x78` for the midplane type whose two input bits read `0xc0` and 0 for the others. The Origin 200 build
fixes that type at `0xc0`, so its fresh store reads `0x78` at `0x70b`; the other builds read the type from the
midplane. The Origin 200 slave controller never initialises its store. The controller then reads byte 7 for the
fan and auto-power bits, and at start-up byte `0x0b` for the clock select it applies to the midplane.

Inferred: an Origin 2000 module's midplane reads as `0xc0`, so its fresh store holds `0x78` at `0x70b`. The
controller's midplane-type table is established; that these midplanes read `0xc0` is not, because the pin levels
were never observed.
The controller's own midplane-type table gives `0xc0` to the Origin 2000 and Origin 200 midplanes and `0x40` and
`0x00` to two other midplane types (IRIX 6.5.7 controller source, re-read; the mapping of the table's two midplane
names to the Origin 2000 and the Origin 200 is inferred from how that tree's slot code uses them). Unknown: whether
every shipped Origin 2000 midplane strapped its two input bits that way, since the pin levels were never observed;
would be settled by a POD `scr 0 2048` dump from a surviving Origin 2000 module or the midplane's input-bit wiring.

The IP27 PROM never writes the marker itself (an operator can, with the POD `scw` command) and refuses to read the
module, partition or switch bytes while the marker is wrong (ELSC datasheet).

## Who reads and writes it

ELSC datasheet, from IRIX 6.5.7 source (inferred here):

- The IP27 PROM reads a sixteen-byte cache of block 7 on its early boot path, before console selection; a failed
  read is tolerated. One start-up site reads offset 12 as the partition.
- Origin 200: both PROMs take the module number from the node's PROM log, not the store, and no PROM path on this
  product writes `0x708`. Only operator action does: the controller's `mod` command, the POD `scw` command or the
  root-only byte interface in IRIX. The domain likewise comes from the node's PROM log.
- Origin 2000: the PROMs use `0x70b` as the domain and copy it, and the cluster and cell bytes, into every node's PROM log (IRIX 6.5.7 PROM source, re-read; a read that fails leaves the log entry alone), and the domain and cluster
  setup command writes it. A module whose midplane type bits read `0xc0` has `0x78` written there by the controller
  on first power-up, so it presents domain 120 until something rewrites the byte (established for IRIX 6.5.7 from
  the controller's initialisation and the PROM's synchronisation code, both read; that a given Origin 2000
  midplane reads `0xc0` is the open point under Initialisation).
- Inventory log: after reading board identities, the lowest-NASID Hub with a processor and memory among those whose
  module number equals byte `0x708` writes one ASCII record per configuration board that is not a duplicate, from
  address 0, one byte per I2C transaction, ending with a NUL and never reaching `0x700`. Nothing compares it with
  the previous log, nothing in the PROMs or IRIX reads it back, and the controller's serial configuration-dump
  command prints it. When the marker is wrong or no Hub's module number matches, nothing is written.
- Other single-byte writers: the Origin 2000 PROM module vote and IO6 module assignment, POD `scw`, `dbg` and
  password commands, the POD `module` command outside the Origin 200, IO6 PROM partition setup, the PROM's
  self-test result update, controller operator commands and IRIX's root-only byte interface used by partitioning.

## Transactions and errors

ELSC datasheet (inferred here):

- A store must accept a one-byte write of the word address followed by a repeated START and a one-byte or
  sequential read; a write of the word address and one data byte; and a write of the word address and up to twelve
  data bytes at block 7 offset 0, which the controller issues to initialise the block. Sequential reads advance
  through a block.
- A store must not NAK during an assumed write cycle: the Hub firmware's log writer does not retry, so a refused
  byte leaves that record cut short and unterminated while the next record is still written at its computed
  address. Nothing recorded shows a busy NAK.
- Every transaction first passes the controller arbitration wait ([PCF8584 page](../pcf8584/README.md#bus-arbitration)),
  which sets the pace of the inventory log, not the store.
- Unknown: behaviour at a block's end, the write-buffer size and the write-cycle time; would be settled by a
  module-controller parts list or replacement-part document, and the real per-byte timing by a POD `scr 0 2048`
  dump and timing from a surviving Origin 200.

## Reset values and persistence

The store is non-volatile: its contents survive guest software, resets, controller reset, power-down and power-up
commands (ELSC datasheet, inferred). Nothing resets it. A new store is whatever the controller's first
power-up leaves (above). Unknown: the factory contents outside block 7 bytes 0 to 11; an erased EEPROM usually
reads `0xff` (inferred from the part class), but no document here gives this part's state, so the model's 0 is inferred; would be settled by a POD `scr 0 2048` dump from a
surviving module controller. A slave controller never initialises its store, so a slave module's store has no
controller-defined contents, and what it holds is unknown by the same route.

## Revisions

- The configuration default differs by controller build: `0x02` in the Origin 200 build, 0 in the others
  (established); the clock-select default depends on the midplane type, as above.
- Whether shipped Origin 200 controllers had a module number set is unknown; would be settled by the same POD dump.

## Further readings

**Boot-time sixteen-byte cache layout.** The IP27 PROM fills a 16-byte cache of page 7 offsets 0 to 15 with sixteen separate combined transactions to slave `0x57`, each preceded by its own arbitration wait. Offsets: 0 magic (compared with `0x37`; the whole page is untrustworthy if different), 1 to 4 password, 5 and 6 debug-switch values (read straight out of the cache by the console-selection routine), 7 configuration, 8 module number, 9 self-test flags, 10 to 13 identity bytes (partition at 10, domain at 11, cluster at 12, cell at 13). Only the magic byte changes what firmware does on this path; the identity bytes are displayed rather than acted on. The return value of each read is discarded and the receive buffer is not written on failure, yet its byte is copied into the cache regardless, so a refused read leaves the cache holding whatever was on the firmware's stack; on real hardware the controller is powered before any processor runs, so the reads succeed.

Grade: established (IRIX 6.5.7 IP27 PROM start-up code and the PROM-side ELSC library, re-read for this page: sixteen reads, one per byte, offsets 0 to 15 of page 7, each a one-byte word-address write then a one-byte read; the identity bytes' names are the library's constants).

**Offset 12 disagreement.** Two consumers of byte 12 disagree: the driver's accessors place partition at 10 and cluster at 12 (agreeing with the header, with a compiled later-release kernel, and with the controller's own library constants), but one start-up site subscripts the raw cache with the literal 12 and calls it the partition, twice (a front-panel message labelled for a partition and a range check). The reading that fits is a long-standing defect at that site rather than a moved layout; nobody has observed its consequence; the module number read from the same cache four bytes earlier (offset 8) at that site is correct.

Grade: established for the two layouts; inferred that the site is a defect. Source: IRIX 6.5.7 PROM start-up code (literal `12` subscript at a front-panel message and at a range check; re-read for this page) and the library's offset constants; the later-release kernel's accessor offsets were not re-read. Unknown: whether the site misbehaves on a real module; would be settled by a POD `scw` of the partition byte and a console capture of the front-panel message.

**Transactions, wear-free writes and write pacing.** Per-byte writes: the Hub firmware's inventory-log writer does not retry; a refused byte cuts the record short and unterminated while the next record is still written at its computed address. Nothing recorded shows a busy NAK. The controller writes bytes 0 to 11 of block 7 in one transaction (write of the word address then up to twelve data bytes). Every transaction passes the arbitration wait. A 24C16-class part fits the addressing; the owner's guides' 1024 x 8 bits figure is weighed under Topology and access.

Grade: inferred for the log writer (read in the IRIX 6.5.7 PROM; not re-read for this page); established for the controller's initialisation write (controller source above); unknown for the busy NAK, which would be settled by the part's data sheet.

**Board-inventory log details.** The inventory log is written by the lowest-NASID Hub that has a processor and memory among those whose discovered module number equals byte `0x708`; one ASCII record per KLCONFIG board not flagged duplicate, from address 0, one byte per I2C transaction, NUL-terminated and never reaching `0x700`; each record names board class, NASID and PROM version where they apply, NIC and revision and ends with a space, newline and carriage return; nothing compares the old log with the new; when the marker is wrong or no Hub's module number matches `0x708` nothing is written; the controller's serial configuration-dump command prints it and no PROM or IRIX path reads it back. Addresses `0x000` to `0x6ff` hold it.

Grade: inferred (read in the IRIX 6.5.7 PROM; not re-read for this page).

**Origin 200 module number.** On the Origin 200 the IP27 PROM takes the module number from the node's own PROM log and sets that log entry to 1 when a one-node system's node becomes partition master; no PROM path on this product writes `0x708`; only operator action does (the controller's `mod` command, POD `scw`, IRIX's root-only byte interface). A store left at the controller's 0 gets the log on a boot where the node's PROM log holds no module number and not on later boots; a store set to 1 gets it on every boot. Which of these states shipped machines were in is unknown; a POD dump of a surviving Origin 200 controller store would settle it.

Grade: inferred (read in the IRIX 6.5.7 PROM; not re-read for this page).

**Initial-store values and checks.** The NVRAM page is checked only once, at the controller's own start (Origin 200 build: only by a master), looking only at offset 0: if it already holds `0x37` nothing is written even if the configuration byte holds `0`; module power-up does not check it. A page holding `0x37` with configuration `0` stays that way: `aut` answers `ok 0` and an Origin 200 master does not power on at start. A fresh Origin 200 store reads `0x37`, `none`, `0x02` at `0x707`, 0 at `0x708`, `0x78` at `0x70b`; the Origin 2000 build writes configuration 0, module 0 and a clock-select byte depending on midplane type. Whether anything other than the controller writes the page on real machines was not read (unknown). On the Origin 200 the PROM fetches `0x70b` in its sixteen-byte read but neither PROM uses it as the domain.

Grade: established for IRIX 6.5.7 (module controller firmware start-up: the store is initialised only when byte 0 is not `0x37`; bytes 0 to `0xb` written are `0x37`, `none`, 0, 0, configuration, 0, 0, 0, clock select; the clock-select default is `0x78`); unknown for later releases, see the grades paragraph.

**Accessors are write-and-display.** All four identity accessors (partition, domain, cluster, cell) have no callers anywhere in the shipped later-release kernel outside the driver that defines them; the group is write-and-display, so a naming disagreement could persist (the one start-up site subscripting offset 12 as the partition).

Grade: established (a compiled later-release kernel's symbol and call-site survey, not re-read for this page).

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Layout](#layout) |
| reset values | [Reset values and persistence](#reset-values-and-persistence) |
| bring-up sequence | [Initialisation by the controller](#initialisation-by-the-controller) |
| interrupts | Not applicable: a passive EEPROM on the I2C bus with no interrupt output |
| DMA and descriptor formats | Not applicable: a byte-wide serial store, no bus master or descriptors |
| byte order | Not applicable: every field is one byte; the password is four characters stored in reading order |
| error behaviour | [Transactions and errors](#transactions-and-errors) |
| timing and ordering | [Transactions and errors](#transactions-and-errors) |
| revision differences | [Revisions](#revisions) |
| software expectations | [Who reads and writes it](#who-reads-and-writes-it) |
| pixel formats and arithmetic | Not applicable: no pixel data |
| algorithms | Not applicable: no computation; the store holds bytes |
| errata and driver workarounds | Unknown: no erratum for the part is known (the one open conflict is the `0x70b` double use in [Layout](#layout)); would be settled by the part's data sheet once the part is identified |
| board wiring | [Topology and access](#topology-and-access) |

Checklist: complete

## Used by

- [Origin 2000 module management](../../platforms/ip27/module-management.md)

## Cold read

Last read at 60b1aba47156 on 2026-12-24: 4 gaps fixed, 8 hardware-only, 6 model approximations listed below.

- Origin 2000 fresh store writes 0 at `0x70b`; the page's table gives `0x78` when the midplane reads `0xc0` (inferred).
- Origin 2000 fresh store holds the machine's selected module number at `0x708`; the page's table gives 0.
- Origin 200 slave module starts with the master's store; the page says the slave never initialises its store.
- Writes complete at once and are never NAKed as busy; busy NAK and write-cycle time are unknown here.
- Sequential reads and writes past a block's end wrap to the block start; block-end behaviour is unknown here.
- Bytes `0x70c`, `0x70d` and everything outside `0x700` to `0x70b` hold 0; factory contents are unknown.
