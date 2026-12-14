# One-wire records of an Origin 2000 module: `MODULEID` and `8P12_MPLN`

Byte layouts of the two module-level one-wire parts the node PROM formats into the manufacturing string, and the check
value both pages carry. How the records reach the kernel and the module serial is in
[module-management.md](module-management.md#module-serial-record-path). Layout read from the IRIX 6.5.7 PROM's node
board record formatter and compared with real captures for the stored values; the check algorithm was reproduced
against known records. Established for the layout and the algorithm.

## `MODULEID`, family `0x09`

Format byte `0x01`, a ten-byte module serial, `0xff` in the part, revision, group, capability, variety and unused name
bytes, name `MODULEID`, a stored check value per page, two pages.

## `8P12_MPLN`, family `0x0b`

A DS2505-class record, two 32-byte pages, in the node board layout:

| Bytes | Field |
|---|---|
| 0 | format `0x01` |
| 1 to 10 | barcode (ten characters, space padded) |
| 11 to 29 | part, first portion (right-aligned: ten spaces then `030-0762-` for part `030-0762-006`) |
| 30 to 31 | check value for page 1 |
| 32 to 37 | part, dash number (three spaces then `006`) |
| 38 to 41 | revision (`H`, then three spaces) |
| 42 to 47 | group, capability, variety: `0xff` six times |
| 48 to 61 | name `8P12_MPLN`, space padded |
| 62 to 63 | check value for page 2 |

Each check value is the ones' complement of the reflected CRC-16 (polynomial `0xa001`, initial value 0) computed over the
page's first thirty bytes, stored low byte first, so a page including its check value leaves the residue `0xb001`. The same
routine reproduces the check bytes `b4 c5` and `e3 24` of the Origin 200 node board record. The device's ROM serial is a
family code, six serial bytes and a CRC-8. Memory beyond the two pages reads `0xff`.

Part numbers that carry the `8P12_MPLN` name in captures are listed in
[module-management.md](module-management.md#midplane-part-for-a-four-node-module).
