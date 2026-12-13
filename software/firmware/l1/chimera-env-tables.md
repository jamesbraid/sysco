# Chimera `env` tables: the 2U server, blade, rack workstation and workstation profiles

Read from L1 1.44.0, package 2 (`MIPS 2MB image`, body at `0xffe00000`, first bank, container sha256 in [env-fan-power-margin.md](env-fan-power-margin.md)). Addresses are first-bank addresses. The type letters, the shared printer and the tables of the other personalities are in that note; this one covers the letters `7 8 Q V E 0` (the 2U family) and `9` (the workstation). Grades: E established from the bytes named, I inferred.

## Short answers

- **Where do the VCPU limits on an IP59 come from, when its supply record is byte-identical to the IP53's?** The VCPU row carries no nominal of its own: the limits are the usual plus or minus 10 and 20 percent of a nominal "supplied by the board" (section "Supply rows"). So two bricks with identical records can still report different limits if the node-board side gives a different nominal. Inferred. Which nominal the IP59 arm supplies (and so the captured 1.14 and 1.40) is unknown, would be settled by reading the VCPU hook of the `7` profile (not traced).
- **Does high altitude lower the operating limits for `BEDROCK` on types `7` and `Q`?** Yes. Setting 12 lowers advisory, critical, fault, maximum and okay by 3, 4, 5, 5 and 2 on the `BEDROCK` sensor of both letters (a kind 3 sensor, or kind 4 or 5 on any other letter, is not adjusted). The resulting values are 28, 44, 50 (maximum 55, okay 26) on `7` and 67, 67, 67 (maximum 70, okay 68) on `Q`; see "Temperature limits for these letters". Established.
- **What does `brick` print for the partition, and for a brick with no serial?** The partition is `N/A` for letters `D` and `R`, `none` for 0, `?` for 255 or more, otherwise the decimal number; the serial is the stored string, printed as `(null)` when empty, followed by `source:` `EEPROM`, `NVRAM` or `OTHER` by the word at `0x300008d4` (1, 2, anything else). Established; end of this page.

## How a Chimera brick picks its tables

- **Profile by letter (E for the code, U for the reachability).** The profile dispatcher at `0xffea38f8` sends letter `7` to the profile builder `0xffe5f858` and letter `9` to `0xffe61bc0`; the builder stores the board's init routine at record `+4` (`0xffe5ef60` for `7`, `0xffe616c0` for `9`) and nothing else stores either address. The `7` init routine switches on the stored type byte (`0xffe75fc8`) and has arms for `8`, `Q`, `0`, `E` and `V`, but the dispatcher's own ladder (and the second ladder at `0xffe4a404`) sends those five letters to the "brick type is not supported" log line, as [cbrick-node-reset-and-disable.md](../../../platforms/bricks/cbrick-node-reset-and-disable.md) section 7 says. How a brick of those letters reaches the `7` init routine, or whether the identity code hands the dispatcher `7` for them while a second type byte (set from setting 16 at `0xffe75efa` to `0xffe75f92`) carries the letter, was not traced. The tables below are therefore exact for what the routine registers per letter, and U for which real bricks take each arm.
- **Generation (E).** the init routine tests the result of `0xffe62e20`: 0 takes the IP53 arm and logs `ChiServ IP53`, 8 takes the IP59 arm and logs `ChiServ IP59`, anything else logs an unknown-PIMM message and registers none of the tables (what `0xffe62e20` reads to decide was not traced). The supply and temperature tables depend on the generation and on `7`-family versus `9`; the fan table also depends on the letter (E: the letter switch at `0xffe5f170` to `0xffe5f2ea` and the registration calls that follow).
- **Registration (E).** The `7` routine hands six things to the registration routines: expanders (`0xffe5f9f0`, 27 rows), temperatures (`0xffe5fe10` for IP53, `0xffe5fe64` for IP59), supplies (`0xffe5fec4` and `0xffe600bc`, 21 rows each), VRM entries (below), fan controls and fans. The `9` routine does the same with 27 expanders, 7 (IP53) or 8 (IP59) temperatures, 19 supplies and 8 (IP53) or 11 (IP59) fans.

## Supply rows (E)

A supply row is 24 bytes: byte 0 indexes the supply type table of [env-fan-power-margin.md](env-fan-power-margin.md) (nominal voltage and, when the name pointer is null, the printed name); the name pointer is the **last** word of the row (`+0x14`), zero for the rows that take the type's name. Read the same way, the C-brick table at `0xffe4b834` (20 rows) has the same layout: `PIMM0 VCPU` is type 20 (VCPU) and `PIMM1 SRAM` is type 21 (SRAM). So the open question of which type index a board's supply record carries has this answer for the rows read here: byte 0 of the table row, E for the Chimera and C-brick tables, not read for the I-brick, router and G-brick tables.

| Table | Rows in order (a bracketed name comes from the type table) |
|---|---|
| 2U letters `7 8 Q V 0 E` (21 rows) | `[1.8V]`, `[12V]`, `12V #2`, `[3.3V]`, `12V IO`, `[5V aux]`, `[3.3V aux]`, `PCI 5V AUX`, `PCI 3.3V`, `PCI 2.5V`, `PCI 5V`, `XIO 12V BIAS`, `XIO 5V`, `XIO 2.5V`, `XIO 3.3V AUX`, then `IP53` or `IP59` followed by `3.3V AUX`, `5V AUX`, `12V`, `VCPU`, `SRAM`, `1.5V` |
| workstation letter `9` (19 rows) | `[1.8V]`, `[12V]`, `12V #2`, `[3.3V]`, `[2.5V]`, `12V IO`, `[5V aux]`, `[3.3V aux]`, `[5V]`, `XIO 12V BIAS`, `XIO 5V`, `XIO 2.5V`, `XIO 3.3V AUX`, then the same six `IP5x` rows |

The limits are the usual plus or minus 10 and 20 percent of the type nominal; VCPU is board supplied. The `power` listing reads the same supply table as `env` (I: both walk the registered supplies), so these are also its rows.

## Temperature rows (E)

12-byte rows with the name pointer last. 2U: `INTERFACE 0`, `INTERFACE 1`, `INTERFACE 2`, `PCI RISER`, `ODYSSEY`, `NODE`, `BEDROCK`; the IP59 table has an eighth row `NODE FANS` (monitor kind 6) that is registered with the other rows (the registration count is 8 on IP59 and 7 on IP53); whether the `env` printer skips it on a 2U brick was not traced (unknown). Workstation: `INTERFACE 0` to `INTERFACE 3`, `ODYSSEY`, `NODE`, `BEDROCK`, plus the same eighth row on IP59. The `BEDROCK` row's monitor kind is 4.

Wait Pwr (E): the temperature printer (`0xffe307d8`, the test at `0xffe30992` to `0xffe309c4`) tests the sensor's monitor kind; for kind 4 or 5 whose state byte is 2 or more it prints the text `Not currently available` (`0xffe322f7`) in place of the four limit pairs and the reading, so the on-node row (`BEDROCK`) is the one that changes when the node is unpowered. Every other row, and every supply and fan row, keeps its full format. Which rows enter Wait Pwr when the node powers down was not traced (unknown, see [questions](../../../questions/README.md)).

## Fan rows by letter (E)

Rows are 12 bytes, name pointer second; the first four bytes are a bus byte, a fan-control index and two more bytes (not decoded).

| Letter | IP53 | IP59 |
|---|---|---|
| `7` | `EXHST 1`, `EXHST 2`, `PS`, `PCI 1`, `PCI 2` at `0xffe602d4`; when the board sub-type byte from `0xffe76014` is 3, eight rows at `0xffe603e8` (the five and three rows named `NULL`) | the five and `N0 LEFT`, `N0 CNTR`, `N0 RIGHT` (eight rows, `0xffe6034c`); sub-type 3 uses `0xffe60484` and logs a warning |
| `8`, `Q` | `EXHST 1`, `PS`, `PCI 1`, `PCI 2`, `ODY` (`0xffe6050c`) | the five and the three `N0` fans (`0xffe606f0`) |
| `E` | `EXHST 1`, `EXHST 2`, `PS`, `PCI 1`, `PCI 2` (`0xffe608d8`) | logs a warning, then the IP53 table |
| `V` | `EXHST 1`, `PS`, `PCI 1`, `PCI 2` (`0xffe60934`) | logs a warning, then the IP53 table |
| `0` | `EXHST 1`, `PS`, `PCI 1`, `PCI 2` (`0xffe60984`) | the four and the three `N0` fans (`0xffe60a74`) |
| `9` | `NODE 1`, `NODE 2`, `NODE 3`, `PCI 1`, `PCI 2`, `HD`, `ODY 1`, `ODY 2` (`0xffe62584`) | the eight and the three `N0` fans (`0xffe626e4`) |

**Q against 7 and 9 (E).** `Q` registers the same supply and temperature tables as `7` and differs in its fan table (the `ODY` fan replaces `EXHST 2`) and in the zone table below, which only the autofan letters (`8`, `Q`, `0`, `9`) carry. `9` differs from `Q` in all three tables.

## Autofan zones (E for the tables; I for the byte meanings)

A zone record is 44 bytes: a flag byte, the sensor count and list, the fan list, a target temperature byte at `+0x13`, a minimum drive byte at `+0x14`, and the name pointer last. The printed minimum percentage is the drive byte over 255, inverted when the flag byte is 2 (I: 140 gives 55 percent and 210 inverted gives 18 percent; the flag meaning is read from these two cases).

| Letters, generation | Zone (sensors; fans) | Target C | Minimum drive byte |
|---|---|---:|---:|
| `8`, `Q` (`0xffe60548`) | `NODE` (0 1 2 5 6; fan 0), `PS` (same; fan 1), `PCI` (3; 2 3), `ODY` (4; 4) | 47, 47, 45, 48 | 210 (flag 2), 140, 140, 140 |
| `8`, `Q`, sub-type byte 4 (`0xffe605f8`) | `EXHST`, `PS`, `PCI`, `SNO` (4; 4) | 47, 47, 45, 35 | 210, 140, 140, 140 |
| `9`, IP53 (`0xffe625e4`) | `Node` (5 6), `PCI` (0 1 2 3), `ODY` (4), `HD` (5) | 62, 45, 50, 40 | 118, 146, 162, 98 |
| `9`, IP59 (`0xffe62768`) | `NODE`, `BOOST`, `HD`, `PCI`, `ODY` (`BOOST` and `HD` have no sensor and print `N/A`) | 53, none, none, 45, 50 | 118, 7, 98, 146, 162 |

Only these letters register a zone table (`7`, `E` and `V` register none). The zone printer and the zone state column with `fan auto off` were not re-read here (unknown).

## Drive bytes at idle

The three-entry fan-control table of the 2U `7` profile (`0xffe602b4`) holds 16-bit values `0x018c`, `0x01d2` and `0x029e` for control indexes 0, 1 and 3, so the low bytes are 140, 210 and 158. The IP59 copy (`0xffe60310`) differs in the second entry only (`0x01be`, low byte 190). `fan speed` prints the byte read back from the fan-speed expander through `0xffe6b224` (E: the print loop at `0xffe1c68c` to `0xffe1c74c`), so a freshly started brick shows 140 for `PS` (control 0), 210 for the exhaust fans on IP53 and 190 on IP59 (control 1), and 158 for the PCI fans (control 3). I: the link from a fan row's second byte to the control index, and that the expander still holds the table value at idle. The high byte of each table value (1, 1, 2) is not decoded.

## Temperature limits for these letters (E)

The per-sensor limit loop `0xffe2d7b8` to `0xffe2d928` gives a monitor kind 4 or 5 sensor on letters `7`, `8` or `Q` the board override at record `+0x54` to `+0x64` of the profile block (`0x3000281c`), and all other kind 1, 2 and 6 sensors the same override when it is non-zero; without an override they get 30, 35, 40, 45, 27. Those five numbers are advisory, critical, fault, maximum and okay. The name `advisory` for the `+0x54` field is inferred (I) from the copy loop at `0xffe2d870` to `0xffe2d892`, which copies `+0x54` to `+0x64` in order into the sensor records.

- **Type `7`:** the profile builder stores 31, 48, 55, 60 and 28 at `0xffe5f8f2` to `0xffe5f91a`, so `BEDROCK` on a `7` runs 31, 48, 55 with maximum 60 and okay 28. The letter's set-up routine then replaces the advisory with 34 (the store is at `0xffe5e7e6`, its `moveq` at `0xffe5e7e4`) when the byte at `0x300023c8` (read through `0xffe64584(0)`) is zero; what that byte records is unknown, so the 31 holds only where it is non-zero.
- **Types `8` and `Q`:** 70, 71, 72, 75, 70 (the per-brick set-up in [env-fan-power-margin.md](env-fan-power-margin.md)).
- **Type `9`:** the builder at `0xffe61c10` to `0xffe61c28` stores 70, 72, 74, 76 and 68.
- **High altitude (E):** setting 12 lowers advisory, critical, fault, maximum and okay by 3, 4, 5, 5 and 2 (`0xffe2d8bc` to `0xffe2d8e0`), so `BEDROCK` on `7` runs 28, 44, 50 (maximum 55, okay 26) and on `Q` 67, 67, 67 (maximum 70, okay 68). A sensor whose kind is 3, or 4 or 5 on any other letter, is not adjusted.
- **`env test`:** a hidden console command `env test` with five numbers sets the five limits in that order (advisory, critical, fault, maximum, okay) and replies `temperature limits set.` (E: the entry is 68 bytes at `0xffe22cec`. Words 0 and 1 are `env` and `test`, words 2 to 6 are five number tokens, word 10 at `0xffe22d14` is the handler `0xffe1ad00`, word 11 is selector 9, word 15 at `0xffe22d28` is the help text and word 16 is 1 (hidden). The handler's switch table at `0xffe1ad28` sends selector 9 to `0xffe1ae30`, which calls `0xffe315f8`; that stores the five values at `0x30001058` to `0x30001068` and sets the override flag at `0x30001050`). The reply text is at `0xffe29df9`.

## The brick line and the serial line (E)

The `brick` status routine at `0xffe19c34` prints `rack: %03d, slot: %02d, partition: ` and then, for the partition setting (setting 14), `N/A, ` when the brick letter is `D` or `R`, `none, ` when the value is 0, `?, ` when it is 255 or more, otherwise the decimal number (`0xffe19cfe` to `0xffe19d48`; package 1, the Origin 300 image, has the same code at `0xffe1451c` to `0xffe14574`). Then `type: `; letters `1` and `2` add a `T1-` or `T2-` prefix, every other letter prints the name that the switch routine at `0xffe81cdc` selects, with no letter prefix (`0xffe81cdc` is a switch, not a table: its jump table at `0xffe81cfe` is indexed by the letter minus `0x23` and has 60 entries, each case loads an immediate pointer to the name, and the shared tail calls `0xffea729c` with buffer `0x30003108`; `7` Chimera Server, `8` Chimera Blade, `9` Chimera WS, `Q` Rackmount WS, `E` 2UPX, `V` CG Voyager, `0` CGN Voyager), then ` [1MB flash]`, ` [2MB flash]` or ` [?MB flash]` by the byte at `0x300008cf` (1, 2, other), then `, serial:%s, source: %s` where the source is `EEPROM` for the word at `0x300008d4` equal to 1, `NVRAM` for 2 and `OTHER` for anything else. The serial text is the string pointer at `0x300008cc` plus 4; when it is null the image's formatter substitutes `(null)` (`0xffea529a`; I that the `%s` path reaches it). Which flash size code a Chimera brick carries at run time was not traced (unknown).

## `power vrm` and `power check`

`power vrm` prints the header `   VRM Type     Location  Present  Okay` (`0xffe2c245`) and then rows built from the VRM entries the init routine registers through `0xffe784d4`. The `7` routine registers five six-byte entries, at `0xffe60d00` (IP53) and `0xffe60d1e` (IP59) with identical contents: `03 01 01 04 40 01`, `04 02 02 04 40 01`, `0f 12 03 40 20 01`, `0e 14 04 08 04 07`, `0e 13 05 80 40 07` (E for the bytes; what each byte means, and so which VRM each row is, is unknown). `power check` prints one of `power appears on`, `power appears off` and `power appears mixed - some supplies on, some supplies off` from a three-way state (E, strings in [env-fan-power-margin.md](env-fan-power-margin.md)).

## Column widths

Each of the supply, fan and temperature row formats exists once in the image (`0xffe32071`, `0xffe3213f` and `0xffe3215a`, `0xffe322ba`; E: searched for in the first bank), so one printer serves every personality: supply names right aligned in 14 columns, fan lines `FAN %2d %8s`, temperature rows `%2d %-14s`. A narrower layout in a captured listing therefore cannot come from the firmware (I: the cause is the capture medium, which this repository has no copy of).
