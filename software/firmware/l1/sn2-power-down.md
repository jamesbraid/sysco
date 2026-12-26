# What the L1 does when an SN2 PROM powers the machine down (L1 1.62.1)

The node side, per PROM version, is in the chips repository, `software/firmware/snprom/power-down.md`. In short: SAL 4.43 and later
send these frames only on a lone node whose L1 reports type `L`; SAL 3.32 to 4.20 send `* pwr d` from any machine.

Read from `l1-1.62.1.bin` (sha256 `b4b5634949a93f05ad6eb24462e6cd7f10104dd42ff5c2ae8616dd5d87697790`), the newest L1 held: the
Linux L1 `l1` program of package 4 (sha256 `22cb62871e447a394acbd662f4f49f3146580afec93839953b37a5354545bfc5`, ARM, Ghidra;
routine names are its own exported symbols) and, for the ColdFire 2 MB image (package 3), the existing pages. Grades as in
[AGENTS.md](../../../AGENTS.md). Nothing was run.

## The request

The frame is request code `0x0000` on task 3 with one string, `* pwr d`, addressed to the node's own L1 (`0x0ffff003`). No other
controller is addressed unless an L2 answered the PROM's `version` probe.

| Step | ARM Linux L1 | ColdFire 2 MB L1 | Grade |
|---|---|---|---|
| `*` entry | handler `0xd0cac`; its brick list includes `F`, `L` and `O` | handler `0xffe1196c` | established |
| what `*` does | builds one destination per brick in the L1's configuration table, nearest hop first, duplicates dropped | one per distinct module, else the local brick | established |
| local brick runs it too | yes (**inferred**: the table holds it) | yes | inferred for ARM, established for ColdFire |
| `pwr d` entry | handler `0xd8fe0`, selector 1 | handler `0xffe15a48`, selector 1 | established |
| what it calls | the `powerDown` hook | the hook word `0x3000093c` | established |

So one `* pwr d` powers off every brick the L1 knows, not only the sender's, and not only the sender's partition (**inferred** for
the reach on a cabled system; nothing was run).

## The ARM power-down routine

`powerInit` (`0x60f90`) installs `0x621a4` for a single-slot brick and `0x63ad4` for a bladed chassis. A 350's `F` is single-slot
(**inferred**: one node per module). `0x621a4`, in order (established):

1. For type `L` only, when an event subchannel is registered and the source code is 1, 5 or 7, the first call sends event
   `0x8000` asking for the command again and returns without powering down. The PROM's `0x100a` clears the subchannel first.
2. Log `power down`, show "Pwring Down", hold the node reset, take the ports down.
3. Switch the supplies off in reverse table order.
4. Show "Powered Down", publish the power state.

What the supplies feed, and that the L1 itself stays up on standby power, is **inferred** from the routine and the sibling bricks.
The ColdFire hook's body for type `O` was not read: that it cuts the same supplies is **inferred** from
[power-reset-cbrick.md](power-reset-cbrick.md) and [power-reset-ibrick-rbrick.md](power-reset-ibrick-rbrick.md).

## `0x100a`

Both L1 programs clear the event subchannel and reply status 0. In the ARM dispatcher `L1ReqIRouter` the reply is initialised to
status 0 before the dispatch and the `0x100a` case only calls `SysComEventDisable` (established). `0x100b` is the request that
sends nothing.

## What an L1 model must do

- `0x100a`: clear the event subchannel, reply status 0.
- `* pwr d` or `pwr d` on task 3: power the brick off (with `*`, every brick).
- `version` or `p <n> pwr d` to `0x1ffff003` with no L2: an error status, never 0.
