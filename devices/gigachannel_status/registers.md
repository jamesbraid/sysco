<!-- generated from devices/gigachannel_status/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 c283424be83c4c826873bca39af802cfd433004b7945c9cd22aa1ba9259c8bcb -->

# GIGAchannel cabinet system-controller status word, as IRIX and the BASEIO PROM read it

The 16-bit status word that the GIGAchannel expansion cabinet presents to the node it hangs off, read
by the IRIX kernel and by the BASEIO PROM. The word sits in the cabinet Bridge's external-flash port
(second chip select), which is widget 8 behind the cabinet's Crossbow. Nothing in the held images writes it, so the bit meanings below are
the software's reading only. Each status bit is graded software expectation: the shipped software reads it that way and nothing shows what sets it. The Crossbow identification word's layout and the part values are graded established. The reset value is unknown; a model with no redundant
supply fitted should answer 0, an approximation.

Unit `gigachannel_status`, macro prefix `GCSTATUS`.
Default source: shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation.

Every item has a grade: established, observed, software expectation, inferred, approximation or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `STATUS` | 16 | inferred | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation |
| `XBOW_ID` | 32 | inferred | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation |

### Word `STATUS`

Cabinet status word, read at STATUS_OFFSET within the widget-8 window of the node's Hub I/O space (the cabinet Bridge). Software only reads it. No software writes it in the images read, and what a write would do is unknown. Bits 7 to 15 have no meaning that software reads. After start-up the IRIX kernel examines only bits 0 to 5, and bit 6 only once, at start-up.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 6 | `redundant_supply` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | A redundant supply is fitted in the cabinet unit. The BASEIO PROM prints its one redundant-supply line, `Redundant Power Supply in Gigachannel unit on Module %M (%s)`, only while it is set. The kernel records the unit's inventory only while it is set at start-up. |
| 5 | `manufacturing_mode` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Cabinet in manufacturing mode. The kernel prints its notice once per boot. |
| 4 | `redundancy_lost` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Backup power supply has taken over and redundancy is lost. The kernel prints the notice when it sees the bit newly set and never sees it clear again, so once per boot. The BASEIO PROM appends `Lost Redundancy` to its redundant-supply line while it is set (and bit 6 is set). |
| 3 | `event_3` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Power supply over temperature. The kernel prints `Power supply over temperature` at level 4 on every poll while set and starts the orderly shutdown once per boot, the same as bit 0. |
| 2 | `event_2` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | The kernel prints `Gigachannel unknown system controller event` at level 4 on every poll while set. Same text as bit 1. |
| 1 | `event_1` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | The kernel prints `Gigachannel unknown system controller event` at level 4 on every poll while set. |
| 0 | `blower_failure` | software expectation |  | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Cabinet blower failure. The kernel prints the blower message on every poll while set and starts the orderly shutdown once per boot. |

### Word `XBOW_ID`

Identification word of the Crossbow, read through each node's Hub at the widget-0 offset below. The kernel reads it at start-up to decide whether the node has a cabinet.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:28 | `revision` | established |  |  | Revision of the Crossbow, counting from 1. No cabinet code here reads it. The kernel's Crossbow driver reads it and warns for values 0 and 1 only; the README has the decode. |
| 27:12 | `part` | established |  |  | Part field. The kernel accepts only zero; the BASEIO PROM also accepts the value in the constant below. The PROM shifts the word right by 12, keeps the low 16 bits and compares the result with zero and with the constant below (BASEIO PROM 6.156); the kernel masks the same field and compares it with zero. |
| 11:1 | `manufacturer` | established |  |  | Manufacturer identity, zero in the XBridge crossbar's register. No cabinet code reads it. |
| 0 | `always_one` | established |  |  | Reads as 1, as in the JTAG device identification format. No cabinet code reads it. |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `STATUS_OFFSET` | 0xe00000 | inferred | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Offset of the status word within the widget-8 window of the node's Hub I/O window. |
| `WIDGET0_ID_OFFSET` | 0xe0000004 | inferred | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Offset of the Crossbow identification word through the Hub top big I/O window (window 6), the form the IRIX kernel uses. The BASEIO PROM reaches the same word at offset 0x4 through small window 0. Both are one register at widget offset 4. |
| `XBOW_PART_KERNEL` | 0x0 | inferred | shipped IRIX kernel and BASEIO PROM images, read by disassembly: software expectation | Part field the IRIX kernel accepts as a Crossbow. |
| `XBOW_PART_PROM` | 0xd000 | established |  | Second part field the BASEIO PROM accepts as a Crossbow. It is the part number of the crossbar built into the XBridge ASIC (XBridge ASIC specification revision 0.5, section 4.3.8; public Linux names it XXBOW_WIDGET_PART_NUM). |
