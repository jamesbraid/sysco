# The CR-brick L1 (ARM 1.62.1): console mode at start, node output, and the reset order

What the Vortix L1 does with its operator console when it starts, how it prints the four nodes' output, and in which order a brick
reset drives the routers and SHubs. The channels are on [arm-vortix-channels-1.62.1.md](arm-vortix-channels-1.62.1.md). Grades
follow [AGENTS.md](../../../AGENTS.md). Nothing was run.

Source: `/stand/sysco/bin/l1` of the `Linux L1 image` of `l1-1.62.1.bin`, SHA-256
`22cb62871e447a394acbd662f4f49f3146580afec93839953b37a5354545bfc5`. Addresses are of that program. Capstone ARM listing.

## Answers

- **A freshly started L1 is at its own command processor, not in console mode** (established). Ctrl-D enters console mode.
- **Node output reaches the operator only in console mode. Every node is printed, in arrival order, with no tag** (established).
  The L1 has no notion of a master node.
- **A brick reset holds the SHubs and then the routers, and releases the routers and then the SHubs** (established). The L1 is
  what drives it, and its console state survives it.

## Console state

One word at `SMP + 0x2b4` (`SMP` is at `0x3318b0`) holds the state: 1 console mode, 2 the L1 prompt reached from console mode,
3 command processor engaged.

| Event | Where | State |
|---|---|---|
| `SMPInit`, so every L1 start | `0x9af3c` | 3 |
| Ctrl-D (`0x04`) in state 3, brick type in the console list (which has `@`) | `0x9c160` to `0x9c338` | 1, prints `entering console mode ..., <CTRL_T> to escape to L1` |
| Ctrl-T (`0x14`) in state 1 | `0x9c110` to `0x9c128` | 2, prints `escaping to L1 system controller` |
| Enter on a line in state 2 | `0x9c42c` to `0x9c4ac` | 1, prints `returning to console mode ...` |
| The engage command | `0xd6660` | 3 |

No other store to the word was found (a scan of `.text` for stores through the `SMP` address). Ctrl-D in state 2 does not enter
console mode. Power being off only adds a warning. Power-on of the brick does not enter console mode either.

## Node output

**Established.** `syscom_process_inbound_event` (`0xc271c`) records the sender's subchannel for its slab, moves the console target,
and passes the event on with no slab test and no added text. The target rule scans the four node slabs (`brickOps + 0x128` is 4):
the lowest slab whose last subchannel was 4 wins, else the sender. So the rule of the C-brick L1
([cbrick-console-routing-1.62.1.md](cbrick-console-routing-1.62.1.md)) holds here with four slabs. Setting `0x81`
(`select disable`) stops forwarding. The SMP write task (`0x9ba1c`) prints a node link's event only in state 1
(`0x9bc64` to `0x9bc70`), writes each string argument as it came, and frees events in states 2 and 3: they are not queued. Setting
10 (`select filter on`) adds a comparison of the source word with the target's rack and bay; it is off unless set.

So two PROMs that both print interleave at frame boundaries, untagged. Whether a node that is not the partition master prints at all
is up to its PROM.

## Reset order

**Established.** The Vortix brick operations (`Vortix_BrickOpsInit` `0x3523c`) set three hooks:

| Hook | `brickOps` offset | Routine | Order |
|---|---|---|---|
| hold | `0x138` | `0x33ed4` | `IP57_ResetHold` on each node (`nodeOp`, ascending), then `NL4R_ResetHold` |
| release | `0x13c` | `0x33f90` | `NL4R_ResetRelease`, then `IP57_ResetRelease` on each node |
| soft reset | `0x144` | `0x34068` | `IP57_SoftReset` on each node, then `NL4R_SoftReset` |

The routers are included when the whole brick is addressed (mask `0xff`). `resetBrick` (`0x7259c`) calls hold (`0x73d04`), waits 10
task-delay units (`0x72644`; the unit was not read), then release (`0x73d38`). Before the release hooks run, the common release path
(`0x74060`) resets the node channels (`SysComReset`), stops the L1's environment events to the node (`SysComEventDisable`) and calls
`SMPConsoleReset` (`0x9ce04`), which clears the per-slab console records. None of these writes the console state word, so a brick
reset leaves the console state as it was.

## Unknown

- The order of supply switching at `power up` and where it calls the release hook: the power sequence tables were not read.
- The length of the reset pulse in time.
