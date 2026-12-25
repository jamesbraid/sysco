<!-- generated from devices/elsc_nvram/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 85fc45db5c0cb1326aea69244c13a832e3c3be65dccc9916708c11abfb6f3464 -->

# configuration block of the module controller's non-volatile store

Byte addresses inside block 7 (0x700 to 0x7ff) of the module system controller's non-volatile
store, the controller-reserved part that the host-side request set reaches. The marker byte at
0x700 and the module number at 0x708 are already read from the host driver (formats/elsc_host/format.toml);
the offsets here are the other bytes of the block as the public Linux 2.5.0 SN driver names them,
checked against that source. The password, the two debug-switch bytes, the configuration byte and the
initial values are also confirmed in the module controller's own firmware source;
none is confirmed against a shipped image yet.

Unit `elsc_nvram`, macro prefix `ELSCNV`.
Default source: IRIX 6.5.7 module controller firmware source (nvram init and configuration masks); Linux 2.5.0 arch/ia64/sn/io/l1_command.c, NVRAM_* definitions; IP27 PROM Technical Reference 108-0170-001, printed page 4-22 (NVRAM addresses 1792 to 2047 reserved for the system controller); no image address recorded.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `CFG_CELL` | 0x70d | established | IRIX 6.5.7 PROM-side library NVRAM offset definitions | cell number |
| `CFG_CLOCK_SELECT_DEFAULT` | 0x78 | established | IRIX 6.5.7 module controller firmware source, nvram init | value the controller writes at 0x70b when it initialises the store on the full-clock midplane type (input bits 0xc0) and in the Origin 200 build; 0 for other midplane types |
| `CFG_CLUSTER` | 0x70c | established | IRIX 6.5.7 PROM-side library NVRAM offset definitions | cluster number |
| `CFG_CONTROLLER` | 0x707 | established | IRIX 6.5.7 module controller firmware source, configuration masks | controller configuration byte; bit 0 holds the fans at high speed through power cycles, bit 1 powers up automatically; the other bits are unknown |
| `CFG_CONTROLLER_AUTO_POWER` | 0x2 | established | IRIX 6.5.7 module controller firmware source, configuration masks | bit 1 of the controller configuration byte: power up automatically; the Origin 200 controller initialises the byte to this value, the other builds to zero |
| `CFG_CONTROLLER_FANS_HIGH` | 0x1 | established | IRIX 6.5.7 module controller firmware source, configuration masks | bit 0 of the controller configuration byte: fans stay at high speed through power cycles |
| `CFG_DOMAIN` | 0x70b | established | IRIX 6.5.7 PROM-side library NVRAM offset definitions; PROM start-up synchronisation (Origin 2000 reads it as the domain) | domain number as the Origin 2000 PROM reads it; the same byte is the controller's midplane clock-select store (CFG_CLOCK_SELECT_DEFAULT), so a fresh Origin 2000 module with the full-clock midplane reads domain 120 |
| `CFG_MARKER_VALUE` | 0x37 | established | IRIX 6.5.7 module controller firmware source, nvram init | value the controller finds at 0x700 when the store is initialised; any other value makes it write bytes 0 to 11 |
| `CFG_PARTITION` | 0x70a | established | IRIX 6.5.7 PROM-side library NVRAM offset definitions | partition number |
| `CFG_PASSWORD` | 0x701 | established | IRIX 6.5.7 module controller firmware source, nvram init and command offsets | first of four bytes holding the controller password; default text none |
| `CFG_PASSWORD_LEN` | 0x4 | established | IRIX 6.5.7 module controller firmware source, nvram init and command offsets | password length in bytes |
| `CFG_RESERVED_FIRST` | 0x70e | inferred | IRIX 6.5.7 module controller firmware source (nvram init and configuration masks); Linux 2.5.0 arch/ia64/sn/io/l1_command.c, NVRAM_* definitions; IP27 PROM Technical Reference 108-0170-001, printed page 4-22 (NVRAM addresses 1792 to 2047 reserved for the system controller); no image address recorded | first byte after the last offset the driver names; the manual reserves addresses 0x700 to 0x7ff for the controller |
| `CFG_SELFTEST` | 0x709 | established | IRIX 6.5.7 PROM-side library NVRAM offset definitions | self-test flags, two bits per node board |
| `CFG_SWITCH_PHYSICAL_XOR` | 0x706 | established | IRIX 6.5.7 module controller firmware source, nvram init and command offsets | physical debug-switch XOR override |
| `CFG_SWITCH_VIRTUAL_XOR` | 0x705 | established | IRIX 6.5.7 module controller firmware source, nvram init and command offsets | virtual debug-switch XOR override |
