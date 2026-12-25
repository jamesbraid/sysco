<!-- generated from devices/l1_board/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 09a3550a4a30002ad52bd206ca5afa3c16ce15e8487dab296cfbcfaaf622aa5f -->

# board-level bit layouts and constants of the ColdFire L1 firmware

Board-level bit layouts and constants of the ColdFire L1 firmware: bit positions of the I/O
expander bytes the L1 drives, the flash command stream, the quad UART, the battery-backed clock
window and the hardware monitor start-up values. Window offsets are relative to the base of the
device's chip select. Expander addresses come in the 8-bit wire form and the 7-bit form. Each
field carries the grade of the reading; polarity grades are given separately where the firmware
only shows that a bit is written.

Unit `l1_board`, macro prefix `L1B`.
Default source: IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `CACR` | 32 | inferred | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `CLOCK` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `CNTL1` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `CNTL2` | 8 | unknown | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `DISPLAY` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `FLASH_STATUS` | 16 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `PIMM_VCC` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `ROUTER` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `ROUTER_DEST` | 32 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `RPOWER` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |
| `XBRIDGE` | 8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |

### Word `CACR`

Control-register codes of the MOVEC extension word and the values the firmware writes
at start-up. The register names are the manual's. Instruction cache control is written
twice: invalidate, then enable.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31 | `cenb` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 24 | `cinv` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `CLOCK`

Battery-backed clock: control byte at the top of the window; BCD time bytes follow it.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `write_enable` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 6 | `read_latch` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 5:4 | `century_tens` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | tens digit of the century, which is the thousands digit of the year |
| 3:0 | `century_hundreds` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | units digit of the century, which is the hundreds digit of the year |

### Word `CNTL1`

Processor-module control expanders, wire addresses 0x42 and 0x44 (7-bit 0x21 and 0x22).

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `soft_reset` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | Soft-reset line: idle low, set then cleared by the soft-reset command (polarity inferred). |
| 6 | `nmi` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | Non-maskable-interrupt line: idle high, driven low then high by the nmi command (polarity inferred). |
| 1 | `reset_b` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 0 | `reset_a` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `CNTL2`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:3 | `strap` | unknown |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | Strap or configuration bits written once per release; what they select is unknown. |
| 0 | `reset_c` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `DISPLAY`

Front-panel expander: 7-bit address 0x20, low nibble input.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 6 | `led_6` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 5 | `led_5` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 4 | `led_4` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `FLASH_STATUS`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 6 | `toggle` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 5 | `timeout` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | Completion is read by comparing two successive halfword reads. |

### Word `PIMM_VCC`

Processor-module supply-good expanders: one per module, at the wire address of the first
control expander but on its own bus segment (segment 4 for module 0, segment 5 for module 1).
Reset hold sets both bits of the field; release clears both. The mask is not applied to
the written byte as an input mask.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:6 | `ok` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `ROUTER`

R-brick router expanders.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:4 | `router_type` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `ROUTER_DEST`

Router packet destination word, as the L2 router and the L1 target list both build and
read it for brick-directed packets (any destination form other than the L2 form and the
node form): the rack takes 10 bits and the slot 6.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 27:18 | `rack` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 17:12 | `slot` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `RPOWER`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 3 | `router_power` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

### Word `XBRIDGE`

I-brick bridge control expander: expander index 5, 7-bit address 0x24.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5 | `clock_select` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 4 | `host_enable_b` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | set by release when module record 2 is valid and the port B speed setting is nonzero; read as a speed select, not an enable, and the pin it reaches is unknown; the field name does not describe the function |
| 3 | `reset_3` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 2 | `host_enable_a` | inferred |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | as bit 4, for module record 1 and the port A speed setting |
| 1 | `reset_1` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| 0 | `reset_0` | established |  | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `BANK_RECORD_WORD0` | 0x40030 | established | L1 1.44.0 package 1 (and the same loader bytes in packages 0, 2, 3 and 5), first word of the bank records at 0xffe7fd1c and 0xffeefd1c | first word of each bank's 48-byte record: record type 4, length 0x30; the same in all ten records |
| `BUS_SELECT_ADDR7` | 0x27 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG1` | 0xff | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG13_LAST` | 0xf7 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG2` | 0x78 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG3` | 0xb8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG4` | 0xd8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG5` | 0xe8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `BUS_SELECT_SEG6_FIRST` | 0xf0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | segments 6 to 13 are 0xf0 to 0xf7 |
| `CACR_FIRST_WRITE` | 0x1000000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | invalidate |
| `CACR_SECOND_WRITE` | 0x80000000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | enable |
| `CLOCK_CONTROL_INDEX` | 0x7f8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL1_INPUT_MASK_CBRICK` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL1_INPUT_MASK_O300` | 0x20 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL1_START_VALUE` | 0x72 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | applied at cold start |
| `CNTL1_WIRE` | 0x42 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL2_INPUT_MASK_CBRICK` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL2_INPUT_MASK_O300` | 0x2 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `CNTL2_START_VALUE` | 0x8a | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | applied at cold start |
| `CNTL2_WIRE` | 0x44 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `DISPLAY_CHANGE_MASK` | 0x7 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | bits whose changes are reported |
| `DISPLAY_CONTROL_ADDR7` | 0x20 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `DISPLAY_INPUT_MASK` | 0xf | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_CX_NODE_ADDR7` | 0x56 | established | L1 1.44.0 package 2, personality 6 registration table at 0xffe5596c (38 twelve-byte entries, registered by the routine at 0xffe50d18): entries 2, 11, 20 and 29, selectors 2 to 5, wire byte 0xac | Cx-brick node board records, one per node on bus selectors 2 to 5 (wire 0xac) |
| `EEPROM_CX_RECORD_COUNT` | 0x26 | established | L1 1.44.0 package 2, personality 6 registration table at 0xffe5596c (38 twelve-byte entries, registered by the routine at 0xffe50d18): count 0x26 pushed at 0xffe50d52 | records the Cx-brick personality registers |
| `EEPROM_CX_SPD_CAPACITY` | 0xa0 | inferred | router board records note, record length section; the registration table at 0xffe5596c gives each SPD entry a capacity halfword of 0x0100, not 0xa0 | length the importing note gives for each SPD record the Cx-brick personality serves; the registration table shows a capacity of 0x100 for these entries and no instruction showing 0xa0 as a served length was found, so this is unconfirmed |
| `EEPROM_DIMM_ADDR7` | 0x50 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | DIMM 0 to 7 on segments 6 to 13 |
| `EEPROM_DIMM_CAPACITY` | 0x100 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_KIND_BOARD` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_KIND_MEMORY` | 0x2 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_LOGIC_ADDR7` | 0x54 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | I-brick and R-brick logic board |
| `EEPROM_LOGIC_CAPACITY` | 0x200 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_NODE_ADDR7` | 0x52 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | C-brick node board, segment 0 |
| `EEPROM_NODE_CAPACITY` | 0x200 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_PIMM_ADDR7` | 0x54 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | PIMM 0 on segment 4, PIMM 1 on segment 5 |
| `EEPROM_PIMM_CAPACITY` | 0x200 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `EEPROM_POWER_ADDR7` | 0x52 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | I-brick and R-brick power board |
| `EEPROM_POWER_CAPACITY` | 0x200 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_AUTOSELECT` | 0x90 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_ERASE_RESUME` | 0x30 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_ERASE_SETUP` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | followed by the unlock pair and sector erase |
| `FLASH_CMD_ERASE_SUSPEND` | 0xb0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_PROGRAM` | 0xa0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_RESET` | 0xf0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_CMD_SECTOR_ERASE` | 0x30 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_HELPER_ERR_PROGRAM` | 0xfffffaeb | established | L1 1.44.0 package 1, write helper 0xffe706c8, return at 0xffe7078c | returned by the write helper on a program failure; package 1 |
| `FLASH_HELPER_ERR_RANGE` | 0xfffffaec | established | L1 1.44.0 package 1, erase helper 0xffe704d4 (0xffe7053e, 0xffe70558, 0xffe705e8) and write helper 0xffe706c8 (0xffe70722) | returned by the erase helper and the write helper when the span lies outside the flash limits block held in RAM, and by the erase helper when a sector range overlaps a second range held in the same block; package 1 |
| `FLASH_HELPER_ERR_VERIFY` | 0xfffffaea | established | L1 1.44.0 package 1, write helper 0xffe706c8, return at 0xffe707b6 | returned by the write helper on a verify mismatch; package 1 |
| `FLASH_UNLOCK_ADDR_1` | 0xaaa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_UNLOCK_ADDR_2` | 0x554 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_UNLOCK_DATA_1` | 0xaa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `FLASH_UNLOCK_DATA_2` | 0x55 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_FAN_SPEED_ADDR7` | 0x39 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS1_SLOT1_ADDR7` | 0x25 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS1_SLOT2_ADDR7` | 0x26 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS1_SLOT3_ADDR7` | 0x27 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS1_SLOT4_ADDR7` | 0x21 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS2_SLOT1_ADDR7` | 0x3e | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PCI_BUS2_SLOT2_ADDR7` | 0x3f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_PORT_CONTROL_ADDR7` | 0x23 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_POWER_ENABLE_ADDR7` | 0x38 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_POWER_STATUS1_ADDR7` | 0x3a | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_POWER_STATUS2_ADDR7` | 0x3b | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_12V_BIAS_ENABLE` | 0x4 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_12V_ENABLE` | 0x40 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_2V5_ENABLE` | 0x8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_3V3_ENABLE` | 0x10 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_48V_ENABLE` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_5V_ENABLE` | 0x20 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `IBRICK_SUPPLY_M12V_ENABLE` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MBAR_START_VALUE` | 0x10000001 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | peripheral block base with the valid bit |
| `MONITOR_ADDR7_0` | 0x2c | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_ADDR7_1` | 0x2d | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_ADDR7_2` | 0x2e | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_ADDR7_3` | 0x2f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_FLAG_NO_START` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_INIT_REG_40` | 0x80 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | register 0x40 |
| `MONITOR_INIT_REG_43` | 0xdf | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | register 0x43 |
| `MONITOR_INIT_REG_44` | 0x13 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | register 0x44 |
| `MONITOR_INIT_REG_47_ADDR7_0` | 0xa0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_INIT_REG_47_ADDR7_1` | 0x20 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MONITOR_INIT_REG_47_OTHER` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MOVEC_CODE_CACR` | 0x2 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MOVEC_CODE_MBAR` | 0xc0f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MOVEC_CODE_RAMBAR` | 0xc04 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MOVEC_CODE_VBR` | 0x801 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `MOVEC_RN_RC_OPCODE` | 0x4e7b | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `PCI_EXPANSION_TYPE` | 0x25 | established | L1 1.44.0 package 1, identity routine compare at 0xffe555be, personality dispatcher 0xffe79968, request 0x0003 handler 0xffe11ffc | type character the Origin 300 PCI expansion chassis returns in general request 0x0003; the compute chassis returns 0x34 |
| `PIMM_VCC_OK_WIRE` | 0x42 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_CHANNEL0` | 0x0 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | byte offset in the chip-select window |
| `QUART_CHANNEL1` | 0x8 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_CHANNEL2` | 0x10 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_CHANNEL3` | 0x18 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_FIFO_CONTROL_TRIGGER_A` | 0xf | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_FIFO_CONTROL_TRIGGER_B` | 0x8f | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_LINE_CONTROL_8E1` | 0x1b | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_LINE_CONTROL_8N1` | 0x3 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_LINE_CONTROL_8O1` | 0xb | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_MODEM_CONTROL_DTR_RTS` | 0x3 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | normal use |
| `QUART_MODEM_CONTROL_LOOPBACK` | 0x10 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | only when the channel loop-back flag is set |
| `QUART_REG_FIFO_CONTROL` | 0x2 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | write; interrupt identification on read |
| `QUART_REG_LINE_CONTROL` | 0x3 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `QUART_REG_MODEM_CONTROL` | 0x4 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RACK_MAX` | 0x3ff | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RACK_WIDTH_BITS` | 0xa | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RAMBAR_START_VALUE` | 0x30100001 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | on-chip SRAM base with the valid bit |
| `RBRICK_PORT_BC_CONTROL_ADDR7` | 0x25 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_PORT_DE_CONTROL_ADDR7` | 0x26 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_PORT_FG_CONTROL_ADDR7` | 0x27 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_PORT_HA_CONTROL_ADDR7` | 0x24 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_POWER_CONTROL_ADDR7` | 0x39 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_SUPPLY_2V5_ENABLE` | 0x4 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_SUPPLY_48V_ENABLE` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RBRICK_WIDGET_PRESENT_ADDR7` | 0x22 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `RETAINED_RECORD_BASE` | 0x30101990 | established | L1 1.44.0 package 1 (and the same loader bytes in packages 0, 2, 3 and 5), loader 0xffe00a80 to 0xffe00ab8 | retained record in the on-chip SRAM; the loader is shared by the same shape in all five packages |
| `RETAINED_RECORD_MARKER` | 0xa1b2c3d4 | established | L1 1.44.0 package 1 (and the same loader bytes in packages 0, 2, 3 and 5), loader 0xffe00a8a and 0xffe0086e | first word of the retained record |
| `RETAINED_RECORD_SIZE` | 0x4d8 | established | L1 1.44.0 package 1 (and the same loader bytes in packages 0, 2, 3 and 5), loader 0xffe00ab6 (length halfword stored at +6) |  |
| `ROUTER_CONTROL_ADDR7` | 0x23 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | expander index 2 |
| `ROUTER_HOLD_VALUE` | 0x1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | written under that mask by hold |
| `ROUTER_RESET_BITS_MASK` | 0xd | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | bits stepped through hold and release |
| `ROUTER_START_VALUE` | 0xf1 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `TIMER1_LEVEL` | 0x5 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `TIMER1_VECTOR` | 0x1d | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | external level 5 |
| `UART_BAUD` | 0x4b00 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `UART_LEVEL` | 0x6 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `UART_VECTOR` | 0x42 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | on-chip UART |
| `VBR_START_VALUE` | 0x30100000 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code | vector table at the SRAM base |
| `XBRIDGE_ADDR7` | 0x24 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
| `XBRIDGE_START_VALUE` | 0xd4 | established | IRIX 6.5.30 l1.bin (L1 1.44.0) board set-up code |  |
