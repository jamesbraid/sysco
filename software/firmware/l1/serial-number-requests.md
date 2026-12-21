# Serial numbers on the L1: requests 0x0004 and 0x0008, the formats they carry, and who consumes them

Question. What does an IP53 or IP59 compute brick's L1 answer to the brick-serial request (code 4) and the
system-serial request (code 8)? What do the IP35 PROM and the IRIX kernel do with those strings (length, character
classes, a letter prefix, a checksum)? What do real Origin 350 and Tezro units print?

Short answer.

- Request 8 returns the stored system serial number (SSN) verbatim; request 4 returns the brick serial number (BSN),
  which on the IP53/IP59 bricks is a verbatim copy of the serial text in the first board EEPROM record, the interface
  board's. Neither reply is checked, padded or checksummed. An empty value is the error `-104`.
- The SSN format is enforced only where it is written or used to power up, not where it is read: eight characters, a
  letter, one of `0` to `3`, then six digits. The letter is fixed per brick family (`M` for the 2U Origin 350 profile,
  `P` for the workstation Tezro profile). There is no checksum.
- The BSN is a six-character board serial: three uppercase letters then three digits (all 54 distinct barcodes of
  IP53, IP59, interface and IO9 boards in the retained captures fit, first letter `M`, `N` or `R`). It carries no
  checksum the firmware tests; the only test on the EEPROM field is its type byte.
- The PROM and the kernel treat both strings as opaque text. The kernel copies at most twelve bytes and turns bytes 4
  to 11 into a 32-bit host identifier by reading them as hexadecimal digits.

Sources. L1 firmware 1.44.0 as shipped with IRIX 6.5.30 (`l1.bin`, container sha256
`c355c542554a41b23b69dca4c201c566e8352e8f9fb870d2365c74cdd8ab0c0f`): package 1 (`Fuel/PE/O300 1MB image`) and package 2
(`MIPS 2MB image`, the compute-brick package for IP35, IP53 and IP59), ColdFire, body address = 0xffe00000 + offset.
IP35 PROM SGI Version 6.210 (unpacked segment sha256 `554924380189a03a512156af2faa38344902f251b49fd5c80c253c23ecaff27b`).
IRIX 6.5.30 IP35 boot kernel objects `kernel.o`, `l1_command.o` and `eeprom.o` (symbol names, `.text` offsets).
Published: SGI L1 and L2 Controller Software User's Guide, 007-3938-006, printed pages 93 and 94 (the `serial`
command) and 131 (L2 `serial set`, example `L0000010`). Published console captures of `serial all`, `hinv -v` and PROM
inventories from Origin 350, Onyx 350, rack and tower Tezro and Origin 300 systems, described generically below.

## Short answers

- **Where is the system serial format checked, and what is accepted?** In the L1 only, where it is set (`serial set`) and before power-up. The `serial set` validator wants exactly 8 characters; the first character equal to the one letter the brick family requires (`M` for the 2U and Origin 300 profiles, `P` for the workstation profile; no check at all when no letter is required); characters 2 to 8 not `9999999` and not `3999999` (a disabled brick); character 2 `0` to `3`; characters 3 to 8 digits. The pre-power check applies the same format (a first letter from `L` to `R` when none is required) and fails power-up with `-2100` (brick serial mismatch), `-2101` (system serial differs from the attached bricks'), `-2102` (disabled suffix), `-2103` (bad format) or `-2104` (not assigned); the brick types `A` and a nonzero setting `0x50` skip it. `L0000000` is the cleared value and `L3999999` the disabling value in the package-2 error text. Established for L1 1.44.0 packages 1 and 2; section "System serial number (SSN)".
- **Do the PROM and the L2 validate it?** The IP35 PROM does not: it sends request `0x0008`, copies the reply, treats a failure as empty, and stores the text through a fixed byte transform with no length, character or checksum test (established, section "What the PROM does with them"). The kernel copies at most twelve bytes and likewise tests nothing. Unknown for the L2: no serial validator has been found in the L2 programs read; it would be settled by searching the L2 daemon and its libraries for the format-error text.
- **What do the request replies carry?** Request `0x0008` returns the stored system serial as text and request `0x0004` the brick serial; `-104` for an empty value; no padding or checksum. On a Fuel, request `0x0008` returns the twelve-digit Ethernet address of its own MAC EEPROM instead of a serial (section "Request 8 on a Fuel"); so on a Fuel the machine-level Ethernet address is the L1's request-8 reply. On an Origin 200 or 2000 (IP27) the module controller has no command that returns an Ethernet address: its commands are `ver`, `rsw`, `tas`, `pwr`, `rst`, `nic`, `acp`, `get` and a few others ([../../../formats/elsc_host/README.md](../../../formats/elsc_host/README.md)), and `nic` only passes one-wire bit slices through. The PROM-variable side is settled too (established, IRIX 6.5.7 kernel and IP27 PROM source): the IP27 stored-variable table has 29 names (`console`, `dbaud`, `netaddr` and so on, kept in the base I/O board's IOC3 NVRAM) and none is a MAC address; `netaddr` has a 4-byte slot, which fits an IPv4 address and not a 6-byte Ethernet one. Nothing in the IP27 kernel or PROM reads an `eaddr` or `enaddr` variable (the older IP20 to IP28 and IP32 kernels do). The on-board IOC3 Ethernet reads its own address from the IOC3's one-wire part through the IOC3 control register, and the system-wide unique-id routine simply takes the address of the first Ethernet interface that attached. So an IP27 machine has no machine-level Ethernet address for a discrete NIC to read; such a NIC's address comes from the NIC's own storage, or from whatever the host provisions for it. Established for both command sets and for the absence on IP27.
- **How does the IRIX system ID derive from the serial?** `getsysid` fills a 64-byte buffer from request 8 and `getsysid_snum` shifts bytes 4 to 11 in as hexadecimal digits, one per byte, any other byte counting as zero; with an eight-character serial only characters 5 to 8 contribute, so `M2100887` gives `0x08870000` (inferred; the consumer of the value was not traced). Established for the routines.
- **What serial formats do real units print?** Origin 350 and Onyx 350 modules print `M` plus seven digits, an Onyx 350 class system with an IP57 node `R2003602`; the user guide example is `L0000010`; no tower Tezro system serial is retained (whether it starts with `P` is unknown). Brick serials are three letters and three digits. Observed; sections "Real values".
- **How does a board-area record become the label text?** The board name is the area's product name field (`IP35`, `IP53_4CPU`, `2U_INT_53`), the part is its part-number field and the revision its revision field; `serial all` prints the part with underscores and the revision bare (`030_1868_001`, `C`), `hinv` prints the part with hyphens and the revision with a leading hyphen (`030-1868-001`, `-C`), and the PROM's formatter writes `Serial:<text>` for the serial. Observed in retained captures; the conversion is punctuation only. See "IP53 node board part numbers".
- **Which 800 MHz board does a 4-processor Tezro use?** Both `030-1956-002` and `030-1959-003` are `IP53_4CPU` boards at 800 MHz; they differ in secondary cache (4 MB and 8 MB respectively), not in revision. Inferred from retained inventories; board table.
- **Which board class and hub clock pair with a real 1 GHz module?** The one retained rack Tezro record names an `IP59` board with 1.0 GHz processors. The hub clock is unknown for it: the IP35 PROM's per-code table gives a hub clock of 200 MHz for every C-brick code ([cbrick-pimm-psc-codes.md](cbrick-pimm-psc-codes.md)) and nothing read covers the IP59 board. Would be settled by the IP53 and IP59 rows of the PROM's board tables.
- **What does the IO8 board area hold for the Ethernet address, and does the IO8 carry a one-wire part?** Unknown: no IO8 board record or capture is held here. The only Ethernet-address record read is the Fuel's MAC EEPROM (the first network field of its board area). Would be settled by an `eeprom` or `serial all` listing of an IO8, or the PROM's IO8 reader.
- **Which request prints "unable to retrieve system serial number"?** Not located in the L1 images or the PROM readings here; request `0x0008` to the local L1 is the request that supplies the system serial, and an empty reply is `-104`. Unknown which routine prints the text.

## The two L1 requests

Established (package 2 read at the handlers; package 1 handler shape matches).

| Code | Handler (package 2) | Reply | Grade |
|---|---|---|---|
| `0x0004` brick serial | `0xffe145f8` | For brick types `6` and `@` the per-node serial routine `0xffe76048`; for every other type the brick-serial routine `0xffe7616c`. A null result is error `-104`; otherwise status 0 and the text. | established |
| `0x0008` system serial | `0xffe14b98` | If a hook is installed at `0x3000281c + 0xe0` it supplies the string, otherwise persistent setting `0xd`. An empty string is error `-104` (`moveq #$98` at `0xffe14bd4`); otherwise status 0 and the string with its terminator. | established |

The SSN is stored in the persistent record as eight characters plus a terminator (setting `0xd`). Established in
package 1: the setter at `0xffe58a86` clears nine bytes and truncates a longer input at eight characters
(`0xffe58aa6` to `0xffe58ab8`). The package 2 setter was not re-read (inferred the same).

Brick-serial routine (`0xffe7616c`, package 2). Established. The cached result lives at `0x300008cc + 4`. For most
brick types, including `7` (the 2U interface board `2U_INT_53`) and `9` (the workstation board `WS_INT_53`), the
routine selects board record 0, and when that record is a board record (kind 1) with a serial pointer at record
`+0x50` it returns a copy of that string (`strdup` at `0xffea682c`). Records are 0x78 bytes apart. Type `6` selects
record 1. Types `1` and `2` build `"%3.3s%1d%02d"` from a prefix and two counters (`0xffe76226` to `0xffe76392`) and type
`T` returns the constant `TTT000` (`0xffe7650e`); neither applies to IP53 or IP59.

Record 0 is the first board listed by `serial all`. On the 2U profile that is `INTERFACE` (`2U_INT_53`). Matches the
captures: in every capture where the line is not redacted (7 of 7) the `Local Brick Serial Number` equals the
serial of the `INTERFACE` row; three posts show a one-digit difference between the two lines that is consistent with
the poster masking digits (e.g. `MYE999` against `MYE900`).

Width of the brick serial (established for the decoder's code, L1 1.44.0, package 2). The board-area decoder `0xffe8d18c` skips the manufacturer field (its length byte is at area offset 6), then copies each following text field into a heap block of (type and length byte & `0x3f`) + 1 bytes and terminates it: the second field is stored at record `+0x4c` (`0xffe8d1f8` to `0xffe8d224`) and the third, the serial that the brick-serial routine returns, at `+0x50` (`0xffe8d23e` to `0xffe8d246`, copied by the same steps). The width is the field's own six-bit length, 0 to 63 characters, with no fixed buffer and no truncation in the decoder; the instructions read do not test the two type bits. Whether the type bits are tested before the decoder runs was not read here.

## Request 8 on a Fuel returns the Ethernet address, not a serial (package 1, board type `A`)

Established, L1 1.44.0 package 1 (`Fuel/PE/O300 1MB image`, body sha256 `9db44f3b...fdd1`, addresses in the first bank).

- The type `A` initialiser (`0xffe49820`, chosen by the dispatcher `0xffe79968`, see [personality-board-init.md](personality-board-init.md)) fills three
  hooks in the descriptor block at `0x30001f20` that the Origin 300 (`4`) initialiser `0xffe45bac` never writes: `+0xdc` = `0xffe48aac`, `+0xe0` = `0xffe48a90`,
  `+0xe4` = `0xffe489b0`. The request 8 handler `0xffe12848` tests `+0xe0` first and, when it is set, calls it with one zero argument and replies with the
  text it returns. `0xffe48a90` returns `0x30001b96` for argument 0 and `0x30001b84` for a nonzero argument. So on a Fuel request 8 never reads setting `0xd`
  (the system serial); on an Origin 300 it does.
- `0x30001b96` holds twelve characters and a terminator: the first network field of the board information area of EEPROM record 1, copied by the boot routine
  `0xffe48aac` (copy at `0xffe48c2e` to `0xffe48c42`, terminator stored at `+0xc`). `0x30001b84` holds the same digits as `xx:xx:xx:xx:xx:xx`
  (17 characters, colons stored at `0xffe48c54` and following). The zero argument that the handler passes selects the twelve-digit form.
- Record 1 of the type `A` table (`0xffe49a38`, eight 12-byte entries, registered with `0xffe6ac90`) is named `MAC`: bus selector 2, wire address `0xa0`,
  512-byte capacity, board record. The other entries are `NODE` (selector 0, `0xa4`), `PIMM` (4, `0xa8`), `XIO` (5, `0xac`) and four `DIMM`s (selector 6 to 9, `0xa0`).
  So the Fuel's address lives in its own I2C EEPROM, not in an I/O-board record at `0xa4`.
- Boot behaviour of `0xffe48aac`: it loads record 1; when the board area is invalid it prints `MAC address EEPROM not initialized` and, if setting `0x68` is a
  twelve-character string, rewrites the EEPROM through `0xffe489b0` (default image `0xffe49926`, 0x70 bytes, placeholder `123456789ABC`); otherwise it prints
  `System Serial Number needs to be set!`. When the part-number field still holds the factory placeholder `030_9999_001` it prints `Reformatting MAC address EEPROM.`
  and writes a local byte holding `0xbb` (length argument 2) at EEPROM offsets 7, 0x17 and 0x6f (calls at `0xffe48b94`, `0xffe48bae`, `0xffe48bc8`). When the network field is absent it prints `NULL MAC address in EEPROM.` and leaves `0x30001b96`
  unfilled (request 8 then answers -104). When setting `0x68` differs from the EEPROM it prints `NVRAM doesn't match EEPROM` and overwrites the setting from the EEPROM.
  The EEPROM therefore wins over the setting.
- The `+0xdc` hook is reached from `0xffe533f8`, which the boot task calls at `0xffe105c6` (the `serial set` handler calls it too, at `0xffe161c6`). The function reads
  settings `0x3d`, `0xd` and `0xf`, then tests `tst.l $dc(a4)` at `0xffe53440`; a set hook is called and the rest of the function is skipped (branch to `0xffe5372e`).
  I did not read the skipped part. On a Fuel the MAC text is therefore loaded once per L1 start. The console command `eeprom Fuel write default` (command table entry 193)
  calls the default-image writer `0xffe48370` through the pointer at `0x300002f4`.

What this means for the host: the IRIX kernel's Fuel branch (system serial number request, twelve hex digits or the colon form) is satisfied by the twelve-digit
text. The colon branch matches the `0xffe48a90` nonzero-argument form; the IRIX request passes no argument, so it sees the twelve-digit form (the kernel side is on the
chips repository's IOC3 Ethernet address page). The factory placeholder `123456789ABC` and `NA` fields are what an unprogrammed MAC EEPROM carries. What a real
Fuel's EEPROM holds is unknown.

## Where the serials live, what "assigned" means, and what the `serial` command writes (packages 0 and 1)

Read in the 6.5.30 `l1.bin` (L1 1.44.0), package 0 (`Base 1MB`, C-brick) and package 1 (`Fuel/PE/O300 1MB`). The pre-power check (package 1 `0xffe52d18`, package 0 `0xffe530c8`) and the `serial` handler (`0xffe16110` in both) are instruction-identical between the two packages with addresses masked (300 and 900 instructions compared). Grades: E established, S a published manual, I inferred, U unknown. **Observed** and **software expectation** are as in [AGENTS.md](../../../AGENTS.md), and so is **approximation**.

**Storage (E).** Both serials are plain ASCII strings in settings record 1 ([settings-record.md](settings-record.md); window layout in [settings-window-blank-image.md](settings-window-blank-image.md)):

| Serial | Setting | Where | Width |
|---|---|---|---|
| system serial number (SSN) | 13 (`0xd`) | record 1 `+0x08`, window `0x010` | 8 characters and a terminator (`+0x08` to `+0x10`; the setter clears nine bytes and keeps at most eight) |
| brick serial number (BSN) | 15 (`0xf`) | record 1 `+0x68`, window `0x070` | 6 characters and a terminator; the compare uses six characters, and the upgrade and record 3 rebuild zero seven bytes |

Both lie inside record 1, so they are covered by its byte-sum checksum (`+0x6f`) and by the mirror at `+0x70`; the setter recomputes the checksum and copies the mirror after every write. There is no separate checksum, prefix byte or length byte: the SSN is the eight ASCII characters, a letter, then `0` to `3`, then six digits (`L0000010`, `M2100629`), and the BSN is the board serial text (three letters and three digits). A record 3 whose byte 0 is not 3 is rebuilt at start-up and zeroes the BSN field, so a window that carries a BSN must carry a valid record 3.

**Where the values come from at start (E).** The module-record initialiser (`0xffe313a6` onward in package 0) copies the board EEPROM's brick serial into setting 15 (skipped for brick types `1` and `2`), and copies the stored SSN into the reference-SSN string at `0x30004d04`. The reference is later replaced by the SSN of attached bricks or an L2 (the learn rules are above). So on a lone brick the reference starts equal to the stored SSN.

**The start-up sanitiser (E, `0xffe537a8`, called from the boot task at `0xffe105c6` and from `serial set` on type `A`).** For brick types that do not enforce serial security (every type except `R D 6 5 @ O F H B L`; `C` and `4` are not in the list), it:

1. replaces the first character of the SSN with the brick family's required letter when it differs (`L` for the C-brick, `M` for the Origin 300 node board, from the profile byte at `0x30001e30 + 0xc`), writing the template `L0000000` with that letter;
2. rewrites an SSN that fails the format test (letter between `L` and `R`, second character `0` to `3`, six digits) to `L0000000`, printing "** fixing invalid SSN value";
3. rewrites a stored BSN that differs from the board EEPROM's (six characters) with the board's, printing "** fixing BSN mismatch".

A window whose SSN field is zero therefore comes up as `L0000000` (or `M0000000`), which is what a stock launch shows in `serial all` (observed by the requester, and the reading predicts it).

**What "assigned" means (E, the pre-power check, run at the start of `power up`).** It is skipped when the brick type is `A` or when setting 80 (`0x50`, record 1 `+0x17` bit 3) is nonzero. A blank window with a valid clock rebuilds `+0x17` as `0xf4`, so setting 80 is zero and the check runs; a blank window with no valid clock gets `0xfa` and skips it. When it runs, in this order:

1. the board EEPROM must carry a brick serial; if it does not, the check logs "Brick Serial Number not set in EEPROM!" and **passes**;
2. the first six characters of setting 15 must equal the board's, else -2100 (brick serial number mismatch);
3. characters 2 to 8 of the SSN must not be `9999999` or `3999999`, else -2102 (brick disabled);
4. format: with a required letter the first character must equal it, otherwise it must be `L` to `R`; the second character `0` to `3`; characters 3 to 8 digits; else -2103;
5. the SSN must equal the reference SSN, else -2101 (mismatch, printing "Local SSN" and "Reference SSN" with the source: attached I/O, C or L2);
6. if the SSN and the reference are equal and characters 2 to 8 are `0000000`, -2104, "No system serial number assigned".

So the unassigned value is any SSN whose seven characters after the first are zero, equal to the reference. Any other value that passes steps 3 and 4 counts as assigned: the check has no list of issued serials and no checksum. The error the requester saw is step 6, which a first-boot SSN of `L0000000` always reaches. E.

**The `serial` command and the key (E for the code, S for the manual).** The handler dispatches on the table entry's sub-command word (`command-table.tsv`, entries 177 to 189):

| Command | Hidden | What it does | Key or security check |
|---|---|---|---|
| `serial` | no | prints the secure serial summary (BSN, SSN, time, security state) | none |
| `serial all`, `serial dimm`, `serial verify` | no | display and readiness test | none |
| `serial set <word>` | yes | validates the word with the same format rule as step 4 (length exactly 8, the required letter, characters 2 to 8 not `9999999` or `3999999`, second character `0` to `3`, six digits), stores it in setting 13 and prints `system serial number set "<value>"` and "Reboot L1 to take effect." | **none for the types outside the list above.** On `R D 6 5 @ O F H B L` it is refused ("cannot be explicitly set with security enabled") unless setting 80 is nonzero |
| `serial clear` | no | stores `L0000000` in setting 13 | none outside the list. On the listed types with security on it prints "command not supported on bricks that enforce security" |
| `serial <word> <word> <word> <word>` | no | four words are passed to the authenticator checker (`0xffe535c8`); on success the SSN is erased and reassigned (stored as `L0000000`) | **the key check.** Without a passing key nothing is written |
| `serial security off <word> x4` | yes | the same checker; on success sets setting 80 | **the key check**, and it is the only way to turn security off |
| `serial security on` | no | sets setting 80 to 0 | none |
| `serial brick disable`, `... confirm` | yes | prints a warning, then stores `L3999999` (the disabled marker) | none |

The manual documents `serial`, `serial verify`, `serial all`, `serial dimm`, `serial clear`, `serial <str> <str> <str> <str>` and `serial security on` (007-3938-004, printed pp. 90 and 91), and says the four-word form takes "a security key that is provided only to SGI employees". It does not document `serial set <word>`, which the firmware hides. The key is checked in one routine and gates only the two four-word forms; this note does not describe how a key is formed.

**Manual coverage and console text.** The 007-3938-004 printing documents neither `serial set`, `serial security off` nor `serial brick disable` (established for what its pages say; the hidden commands exist only in the firmware). Its page footers read 007-3938-003 on printed pp. 90 and 116 and 007-3938-004 on p. 91, which disagrees with the cover revision; the L2 `serial set L0000010` example is on printed p. 116 of that printing (PDF page 140, Example 3-93; established for the L2). When the pre-power check fails, the L1 console prints `ERROR: SerNum:` followed by the message for the error code (for the unassigned case of -2104: `No assigned System Serial Number. See log for details.`), and `power up` does nothing further (software expectation, from the firmware's strings and branches; not measured on hardware). The code-to-message pairing is inferred from the order of the firmware's two tables, not from a direct reference.

**A kept record 1 with a version nibble other than 0xa.** When a repair is flagged, such a record is rewritten with nibble 4 and the brick serial cleared (software expectation, from package 0's record initialiser, which this page has not re-read; the arm table in [settings-window-blank-image.md](settings-window-blank-image.md) gives the upgrade arms). A window that carries a brick serial therefore needs a current record 1 and a valid record 3.

**Paths that assign a serial without the key (E).** On a C-brick or Origin 300 brick: the hidden console command `serial set <word>`, or a settings window whose record 1 holds the SSN at `+0x08` (with the checksum and mirror rewritten); the sanitiser keeps any value that passes the format test and carries the required letter. Alternatively a window with setting 80 nonzero skips the pre-power check altogether (record 1 `+0x17` bit 3), which is what a window with no valid clock yields. On the security-enforcing types the only assignment path is the keyed form.

**Values a model can use (S and I).** The user guide's own example is `L0000010` (007-3938-006, L2 `serial`; see Real values below). Origin 350 and Onyx 350 systems print `M` plus seven digits (`M2100629`, `M1234567`); a rack Onyx with an IP57 node prints `R2003602`. For a C-brick the required letter is `L`, so `L0000010` or `L1234567` passes; for the Origin 300 node board it is `M`, so `M2100629` passes. Second character `0` to `3`, never `9999999` or `3999999` as the last seven, never all zero after the letter. The BSN needs no value: the L1 copies the board EEPROM's.

**Other settings a first `power up` reads (E for direct reads, scope stated).** Besides rack, bay, partition and brick type: setting 80 (the check skip), setting 13 and 15 (the serial check), setting 61 (the series, which picks the R-brick port arm), settings 40, 41 and 42 (`0x28`, `0x29`, `0x2a`: the strap bits written at the C-brick release), settings 86 and 87 (`0x56`, `0x57`: the stored PIMM codes, compared with the PSC probe at hold; a mismatch only logs "PIMM type changed, setting the default voltage margins") and setting 45 (`0x2d`, PIMM code 8 handling). A literal-key scan of the C-brick power-up, release, hold and board routines found no others; callees of those routines were not scanned.

## Formats

### System serial number (SSN)

Established, package 1 (`Fuel/PE/O300`), validator `0xffe2f968` called from the `serial set` branch; constants read
today. Applies when a required first letter is set (the byte at `0x30001f20 + 0xc`; zero means no requirement and the
validator accepts anything):

1. length exactly 8 (`strlen - 8`, `0xffe2f984` to `0xffe2f98e`);
2. the first character equals the required letter (the lookup at `0xffe2fa26` to `0xffe2fa3c`);
3. characters 2 to 8 are not `9999999` and not `3999999` (those suffixes mark a disabled brick; compared at
   `0xffe2fa42` to `0xffe2fa6e`);
4. character 2 is `0` to `3` (`0xffe2fa74` to `0xffe2fa8c`);
5. characters 3 to 8 are digits per the C library character table (`0xffe2fa90` to `0xffe2faf4`).

The failure text is `ERROR: invalid system serial number '%s'` then `System serial number must be [LMN]0000000
through [LMN]3999999` (package 2 strings at `0x2a33a` and `0x2a364`; the validator is narrower than that text: one
letter per family, and the exact suffix `3999999` is refused). Package 2's strings name `L0000000` as the cleared value
(`0x2a430`, `0x2a466`) and `L3999999` as the value that disables a brick (`0x287c1`); the stores themselves were read
only in package 1.

Pre-power check, package 1 `0xffe52d18`, called from the power-up path. Established (constants and return codes read
today): skipped when the brick type is `A` or setting `0x50` is nonzero; with a required letter the first character
must equal it, otherwise it must lie between `L` (0x4c) and `R` (0x52); character 2 is `0` to `3`; characters 3 to 8
are digits; the length is not tested (only eight characters are examined). Failures: BSN mismatch `-2100`
(`0xfffff7cc`), SSN differing from the reference value learned from attached bricks `-2101`, disabled suffix `-2102`,
bad format `-2103`, no assignment (equal reference and suffix `0000000`) `-2104`. Each makes power-up fail before
the hardware is touched. The reference-value rules ("learn" from attached C-brick or L2) were read in package 1 and are not repeated here.

Package 2 forms (established, L1 1.44.0, package 2, read in full). The `serial set` validator `0xffe35140` returns 1 at once when the required-letter byte is zero (`0xffe35152`). Otherwise it needs length exactly 8 (`0xffe3515c` to `0xffe35164`), then a first character found by a string search (`0xffea7210`) in a local string that starts with the required letter, characters 2 to 8 not equal to `9999999` or `3999999` (strings at `0xffe3574d`, `0xffe35755`, compared at `0xffe3521a` to `0xffe35242`), character 2 from `0` to `3` (`0xffe3524c` to `0xffe35264`) and characters 3 to 8 digits by the character table (`0xffe35268` to `0xffe352cc`). That is the package 1 shape. Two differences: for brick type `7` the local string is extended with `P` when the byte at `0x300008ce` is 3 (`0xffe3518e` to `0xffe351b0`), so a type 7 module in that state also accepts `P` as first letter; and for type `8` an input that starts with `P` and whose other seven characters are not `0000000` runs an extra pair of calls (`0xffe795e8` with 0x7a, `0xffe76e68`) whose roles were not read. The routine stores only the first byte of the local string, so the search also scans whatever the stack holds after it (observed from the instruction sequence, not run).

The pre-power check `0xffe7352c` has the package 1 form: it is skipped for brick type `A` (`0xffe73560`) and when setting `0x50` is nonzero (`0xffe73568` to `0xffe73576`); compares six characters of the brick serial with the first board record's serial (`-2100`, `0xffe735e2`); rejects the `9999999` and `3999999` suffixes (`-2102`, `0xffe73628`); with the required byte nonzero demands first character equal to it, otherwise first character from `L` to `R` (`0xffe7364e` to `0xffe73662`); character 2 from `0` to `3` and characters 3 to 8 digits (`0xffe73664` to `0xffe736f6`); any of these failing returns `-2103` (`0xffe73772`); a differing reference serial returns `-2101` (`0xffe7381c`). The `-2104` case was not read.

Required first letter by brick family. The profile set-up functions store the letter into the shared structure.
Package 2: the dispatch at `0xffea38f6` to `0xffea3970` sends type `7` to `0xffe5f858`, which stores `M` at
`0xffe5f890`, and type `9` to `0xffe61bc0`, which stores `P` at `0xffe61bd8` (E for the stores and the dispatch). The
validator and the pre-power check in package 2 read that same structure field. Established (L1 1.44.0, package 2): the structure is at `0x3000281c` (the type dispatch is called with that address, `0xffe75fae`) and its required-letter byte at `+0xc` is `0x30002828`; the validator `0xffe35140` tests it at `0xffe35152` and the pre-power check `0xffe7352c` at `0xffe73632`. The profile stores above (`0xffe5f890`, `0xffe61bd8`) write `+0xc` of the structure passed in.
Package 1 stores `M` for the Origin 300 node board (`IP45`).
Not repeated: `L` for the original `IP35` C-brick profile.

Real values. Origin 350 and Onyx 350 2U modules print `M` plus seven digits (`M2100629`, `M2008888`, `M2100887`,
`M1234567` set by an owner); an Onyx 350/InfiniteReality-class system with an `IP57` node prints `R2003602`. The
user guide's own example is `L0000010`. No retained capture shows a tower Tezro's SSN. Unknown: whether tower Tezros
ship with a `P` serial; the `P` letter is established only as the constant the workstation profile stores.

### Brick serial number (BSN) and board serials

Established. The board EEPROM's serial is a field of a type-and-length encoded board information area. The PROM's
reader of that area (`0x1fc505a4` to `0x1fc505e4`) requires the type bits `0xc0` (8-bit text) and takes the length
from the low six bits, otherwise it logs "bad serial number format in EEPROM" and skips the record. The L1 passes the
text on without further tests. Neither examines a character class or a checksum.

Real values, inferred as the format of production boards: 54 of 54 distinct barcodes printed for `IP53_4CPU` (12),
`IP59_4CPU` (8), `2U_INT_53` (17), `WS_INT_53` (2) and `IO9` (15) boards in the retained `hinv -v` and `serial all`
captures match three uppercase letters then three digits (first letter `M` 18, `N` 19, `R` 17). Tower Tezro captures
print `NER934` and `NET662` (`IP53_4CPU` boards) and `NBY982` and `NKX689` (`WS_INT_53`). Power-supply serials in the
same listings are longer (`XPD0323001887`). `R`-prefixed serials appear on `IP59_4CPU` revisions -C and -D and on
`2U_INT_53` revision -D, `M` and `N` on the earlier revisions. What the letters mean in the factory is not in any
shipped image (unknown).

### IP53 node board part numbers

Each IP53 node board prints a part number and revision in two places: the `NODE` row of the L1 board record (`serial all`,
with the part written as `030_1868_001` and the revision as `C`) and the `hinv` board line (`030-1868-001`, revision
printed as `-C`). The two forms differ only in punctuation. The rows below come from public `hinv` and `serial all`
postings from 2004 to 2024. They are printed in captures, not in a shipped image, so each is inferred. The
processor count and slice population are the same postings' reading; the PROM's own board names (`IP53_4CPU`,
`IP53_2CPU`) are in the firmware.

| Board name | Part | Revision | Processors | Slices populated | Clock, secondary cache |
|---|---|---|---|---|---|
| `IP53_4CPU` | `030-1868-001` | `C` | 4 | A, B, C, D | 700 MHz, 4 MB |
| `IP53_2CPU` | `030-1869-001` | `C` | 2 | A and C | 700 MHz, 4 MB |

The 700 MHz boards carry R16000 processors at CPU revision 2.1 in the postings. The two-processor part also
prints revision `D` (two posted boards), so `C` is one of two revisions seen, not the only one.

The same postings show other parts. Revisions and the `Tap` value as printed are below (inferred, from the postings,
not checked against an image; the postings themselves were not re-read when this table was checked, so each row is unverified). Each row is one part with the revisions seen:

| Part | Board name | Revisions seen | Clock, cache | `Tap` and CPU revision | Note |
|---|---|---|---|---|---|
| `030-1868-002` | `IP53_4CPU` | `A` | 700 MHz, 4 MB | `0xc`, 2.2 | |
| `030-1812-002` | `IP53_4CPU` | `C` | 700 MHz, 8 MB | `0xa`, 2.1 | one Onyx 350 inventory |
| `030-1863-001` | `IP53_2CPU` | `D` | 600 MHz, 4 MB | `0xc`, 2.1 | slices A and C |
| `030-1956-002` | `IP53_4CPU` | `B`, `C` | 800 MHz, 4 MB | `0xa`, 2.2 | |
| `030-1956-003` | `IP53_4CPU` | `A` | 800 MHz, 4 MB | `0xa`, 2.2 | |
| `030-1959-002` | `IP53_4CPU` | `A`, `B` | 800 MHz, 8 MB | `0xa`, 2.2 | |
| `030-1959-003` | `IP53_4CPU` | `C` | 800 MHz, 8 MB | `0xa`, 2.2 | |
| `030-2013-001` | `IP53_4CPU` | `D` | 800 MHz, 8 MB | `0xa`, 3.0 | |
| `030-2029-001` | `IP53_2CPU` | `D` | 800 MHz, 4 MB | `0xa`, 3.0 | slices A and C |

The Tezro prints the 800 MHz parts too.

Origin 350 inventories (the `2U_INT_53` enclosure) print `030-1868-001` and `030-1869-001`, revision `C`, at 700 MHz
and 4 MB. Posts from 2008 to 2010 show five `030-1868-001` boards (two posts, one board in both) and two
`030-1869-001` boards. So the same node boards serve the Origin 350 and the Tezro (inferred from the postings).

One owner's 2013 post describes a two-processor board replaced by a four-processor board in the same tower, with the
same interface and I/O boards. The owner says the four-processor board came from an Origin 350. The memory total
changed because the owner disabled two memory banks, not because of the board. So the workstation interface board
(`WS_INT_53`) takes either node board (inferred from one owner's statement).

A 2014 post from the same owner's thread lists a 700 MHz four-processor board with 8 MB of cache and no board line.
Its part is unknown. The only printed 700 MHz 8 MB part is `030-1812-002` above, and whether it is the same board
is unknown.

No retained record shows an IP53 node board in a rack Tezro. The one retained rack Tezro L1 record, posted 2008, names
an `IP59` board with 1.0 GHz processors. The rack enclosure uses the 2U interface family, which the Origin 350 also
uses and which carries these node boards, so an IP53 board in a rack is plausible (inferred). Whether a rack Tezro
takes IP53 boards is unknown. What would settle it: an inventory of a rack Tezro with an IP53 node board.

No retained capture prints a part for an `IP53_1CPU` board, though the name is in the firmware, so its
part number is unknown.

## What the PROM does with them

Established (PROM 6.210).

- System serial: the request builder `0x1fc49cf8` sends code 8; its only caller (`0x1fc4aa8c`) copies the reply
  into a stack buffer and sets it empty on failure. The result is passed through `0x1fc49c90`, which adds `0x6e`
  to each of ten bytes in a fixed interleaved order and stores them at offset `0x38` of the record being built. No
  format test.
- Board serial text: the formatter at `0x1fc505a0` to `0x1fc506fc` writes `Serial:<text>` into the node record string.
- The PROM also calls the brick-serial request for the primary node identity unless the `OverrideNIC` variable is
  set (read earlier; not re-traced). The strings "Warning: found invalid serial number, possible missing or
  invalid NIC" and "Could not find serial num struct" belong to code in the BaseIO image, which was not read for this
  note (unknown).

## What the IRIX kernel does with them

Established (IRIX 6.5.30 IP35 boot kernel; symbol names and `.text` offsets).

- `iobrick_get_sys_snum` (`l1_command.o` `+0x2730`) opens a system-controller channel, builds a general request with
  function 6 and code 8, and passes the reply text through `sc_interpret_resp`; any failure becomes `-100`.
- `get_kmod_sys_snum` (`kernel.o` `+0x251e4`) fills a buffer for one module. If the board identification register
  class (bits 15:12) is `0x4000` it copies up to twelve bytes of the cached reply with no test; for other classes it
  decodes the ten-byte shuffled-and-offset form with `decode_str_serial` (`+0x24a74`, subtracts `0x6e` per byte, the
  inverse of the PROM's transform). `encode_str_serial` (`+0x249f8`) is the writer.
- `getsysid` (`+0x690c`) zeroes 64 bytes and calls it; `getsysid_snum` (`+0x6978`) reads bytes 4 to 11 of that
  buffer and builds a 32-bit value by shifting in one hexadecimal digit per byte (`0`-`9`, `a`-`f`, `A`-`F`; any other
  byte contributes zero). No letter, length or checksum test. Inferred consequence: with an eight-character SSN in
  bytes 0 to 7 and zeros after it, only characters 5 to 8 are hexadecimal digits in bytes 4 to 7, so `M2100887` would
  give `0x08870000`. The consumer of the 32-bit value was not traced here.
- `eeprom.o` carries `fake_a_serial_number` (`+0x1900`), the routine that fabricates a serial for hardware without an
  EEPROM; it is the reason the PROM's board record can hold text that no EEPROM supplied.
- No kernel path in `l1_command.o` sends request code 4; the brick serial reaches IRIX through the PROM-built board
  records only (inferred from the absence of a caller in the three objects).

## Not settled

- Whether a tower Tezro's SSN starts with `P`. Route: a `serial all` or `hinv` capture from one, or a package 2 profile that stores a different letter. The package 2 validator and pre-power check were read (above); for brick type `9` they require `P`.

## Further readings from the Origin 300 node-side reading

### `0x0008` Fuel value, `0x0004` D class

`0x0008` on an IP34 (Fuel) returns the twelve-hex-digit station address, which the base-I/O PROM 6.210 converts directly into six Ethernet-address bytes; elsewhere the stored system serial number. `0x0004` returns the serial as stored in the board EEPROM, the stored length.

Grade: established for the firmware, inferred for the PROM conversion. Source: firmware package 1; reviewed PROM binary reading.

### Fuel L1 1.44.0 MAC-text EEPROM parsing

Selected when the parsed board-identity record begins `IP34`, giving runtime platform value `0x41`. The request-`0x0008` hook returns a RAM copy of the twelve MAC characters filled at initialisation; it does not clock the EEPROM per request; a separate buffer holds the colon form. Initialisation: EEPROM is authoritative; when it differs from NVRAM setting `0x68`, the setting is overwritten. If the read fails, a twelve-character setting `0x68` seeds a rebuilt record, after which the controller reboots (first reading, pending independent review). The generic system-serial setting `0x0d` is limited to eight characters and cannot hold a MAC. Record checks: the eight-byte header and the selected area each need a byte sum of zero modulo 256; header byte 3 gives the area start in 8-byte units, the area's byte 1 its length in the same units, accepted only if start plus length is below 512 (in units as stored). Field walk: cursor starts at `7 + (area[6] & 63)`; each field prefix's low six bits are its length; first two fields advance length + 1 (the second is shortened by one when it ends in a tab, and the shortened length is used for the advance), a third advances length + 2, a fourth length + 3, a fifth length + 2, then 14 bytes over three four-byte values and two intervening bytes; when the first field begins `MAC ` the next length-prefixed field is the MAC text. The firmware does not bound each field within the area and does not require hex characters. The initial record template places the twelve characters at device offset `0x5a` (template-specific). The recovery writer asks to transfer 112 bytes from a template area allocated for 88 bytes (overrun).

Grade: established for the firmware reading except the reboot-after-recovery (single reading) and the chip identity (inferred). Source: independent binary review of L1 1.44.0 package 1; public Fuel photographs (DS1742W-120, Atmel 24C04-family) and AT24C04 specification (512 bytes, 16-byte write pages).

### Prints on power-on and refusal

`power up` prints nothing itself (007-3938-001 pp. 18 and 73); then the L1 switches into console mode on its own and prints the mode message (see lifecycle step 4). A refused power-up prints an error in the standard form and leaves the node off: `001c01 ERROR: SerNum:No assigned System Serial Number. See log for details.`, once per brick for `* power up` on a two-chassis Origin 300 (Usenet 2005); a router printed `001r07 ERROR: SerNum:Invalid System Serial Number format. See log for details.` The image's pre-power check texts: `System failed pre-power check`, `Brick serial number mismatch`, `System serial number mismatch`, `Brick disabled`, `System serial number invalid format`, `No system serial number assigned`. Rules, from 108-0240-002 p. 3-2 for the family: the brick serial in NVRAM must match the EEPROM; the system serial must be of the form `Lnnnnnnn`, must not be the disabling value and must match neighbours; a blank `L0000000` is learned from a neighbour. A `power up` while on prints `Power is already on`. Display `Powering Up` then `Powered Up` (007-4498-002 p. 181). Log `power up (COMMAND)` or `power up (PANEL)`.

Grade: established / software expectation. Source: as stated.
