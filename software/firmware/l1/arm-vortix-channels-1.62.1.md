# The CR-brick L1 (ARM 1.62.1, Vortix): its six channels, what it tells each router, and its port table

One L1 serves the whole CR-brick: four SHub nodes and both NUMAlink 4 routers. This page records how it tells the six apart, what
each router gets when the node PROM asks the router for its identity, and which SHub network pin its port table puts on which router
port. The brick family is `Vortix`, type `@` ([arm-brick-identity-1.62.1.md](arm-brick-identity-1.62.1.md)). Grades follow
[AGENTS.md](../../../AGENTS.md). Nothing was run.

Source: `/stand/sysco/bin/l1` of the `Linux L1 image` (package 4) of `l1-1.62.1.bin` (container SHA-256
`b4b5634949a93f05ad6eb24462e6cd7f10104dd42ff5c2ae8616dd5d87697790`), 1,999,676 bytes, SHA-256
`22cb62871e447a394acbd662f4f49f3146580afec93839953b37a5354545bfc5`. Addresses are of that program; names are its dynamic symbols.
Read in a Capstone ARM listing.

## Answers

- **One L1 answers for both routers, over two scan-chain channels** (established).
- **Each router gets the same rack, bay and type, slot 0, and its own slab: 4 for router `RTR T`, 5 for router `RTR B`**
  (established for the L1's replies). Nodes get slabs 0 to 3.
- **`RTR T` is the guide's router A and `RTR B` its router B** (established, by all eight node links matching).
- **Each node's NI0 goes to the router on its own board**: nodes 0 and 1 to the top router, nodes 2 and 3 to the bottom one
  (established as the L1's port table).

## The six channels

**Established.** `SysComConfig` (`0xc0584`) jumps on the brick type; type `@` calls `config` (`0xbf570`) with 6 entries from the
table at `0x17b70c` (24 bytes each; words are device, transport, protocol, I/O-expander pin, two more):

| Channel | Device word | Transport | Protocol word | Expander index | What it is |
|---:|---|---|---:|---:|---|
| 0 to 3 | `0x29` to `0x2c` | 0, UART | 2 | 0 | the four SHub nodes |
| 4 | `0x600` | 1, JTAG | 2 | 2 | router `RTR T` |
| 5 | `0x10600` | 1, JTAG | 2 | 11 | router `RTR B` |

Protocol word 2 takes PPP or raw from setting 8 (`0xbfb3c` to `0xbfb9c`). The router ties are read three ways that agree: the
router configuration table passed to `NL4R_Cfg_Init` (`0x162dd4`, count 2, from `Vortix_i2cConfig` `0x34ef4` to `0x34f00`) names
JTAG id `0x600` `RTR T` and `0x10600` `RTR B`; the I/O-expander table `Vortix_ioExpCfg` (`0x161a74`) has `RTR T INTR` at index 2 and
`RTR B INTR` at index 11, both with handler `NL4R_SysComInt` (`0x37d80`), which finds the channel by that index
(`SysComIOExpIndex`, `0xc1f08`) and reads the router over JTAG. That SHub channels 0 to 3 are nodes N0 to N3 in order is inferred
from the table order and the `SHUB N0` to `N3` naming; which device number is wired to which node was not read.

## What a router is told

**Established.** `syscom_process_inbound_request` (`0xc2284`) tags a request with `SysComSetTasknum(channel, subchannel)`, which for
type `@` is `channel * 20 + subchannel % 20` (`0xc1418`), in bits 11:5 of the source word. `SysComGetSlab` (`0xc1084`) for type `@`
divides that by 20 (`0xc1134`). So the slab is the channel number. A Vortix brick has one slot: `brickNumSlots` (`0x32cf4`) returns 1
unless blade support was started, and `bladeInit` is called only from the `IP69`, `RTR1010`, `PCIXHS` and `RTR55` initialisers.

| Request | Handler | Reply to a router |
|---|---|---|
| `0x0003` | `0xc8bb8` | rack and bay as `rack << 6 \| bay` from settings 1 and 2, then type `@`; the same on every channel |
| `0x0013` | `0xca2f8`, one-slot path `0xca5a8` | status 0, integer 0 (the slot the PROM keeps), then the type |
| `0x000e` | `0xca214` | status 0, the slab: 4 on channel 4, 5 on channel 5. The blade workaround is skipped for type `@` with one slot |

So the two routers differ only in slab. The node PROM keys a router on module, slot, slab and kind, so it counts two (chips
repository, `software/firmware/snprom/numalink-object-count.md`).

## The port table

**Established.** `Vortix_portCfg` (`0x162f04`, 26 entries of 24 bytes; the third word is the name, the fifth the chip's scan id, the
sixth the port number) lists every link end. Router port numbers run A = 0 to H = 7: the external entries `T RTR F`, `G`, `H`, `A`
carry 5, 6, 7, 0. Node entries are `N0 NI0` to `N3 NI1` with port 0 for NI0 and 1 for NI1. Each node link is a pair of entries:

| Node pin | Router entry | Router port |
|---|---|---|
| N0 NI0 | `T RTR N0 NI0` | 3 (D) |
| N0 NI1 | `B RTR N0 NI1` | 1 (B) |
| N1 NI0 | `T RTR N1 NI0` | 2 (C) |
| N1 NI1 | `B RTR N1 NI1` | 4 (E) |
| N2 NI0 | `B RTR N2 NI0` | 3 (D) |
| N2 NI1 | `T RTR N2 NI1` | 1 (B) |
| N3 NI0 | `B RTR N3 NI0` | 2 (C) |
| N3 NI1 | `T RTR N3 NI1` | 4 (E) |

The eight router ports agree, node for node, with the eight links drawn in the CR-brick block diagram of the *Altix 3700 Bx2 User's
Guide* (`007-4377-002`, Figure 5-2, p.68) when `T` is read as router A and `B` as router B. The remaining entries are `T RTR` and
`B RTR` ports F, G, H and A, and `N1 XIO` and `N3 XIO`. **The table names only this brick's own ends**: it holds no far end for the
eight external ports, so it is not a cable map.

## Unknown

- The routers' register 0: chip revision (bits 31:28) and position pins (bits 47:44). The tables read here (channel, router
  configuration, expander and port tables) fix neither. A read of the register, or an SGI router specification, would settle it.
