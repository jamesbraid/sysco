# L2 1.44.0 operator commands, targets and prompts

What the L2 command interpreter offers an operator, how a command is aimed at bricks, partitions or other L2s, and the refusal texts that bound the system serial number and partition numbers. The wire behaviour of the commands that become L1 traffic is in [l1-conversation.md](l1-conversation.md) and [power-queue.md](power-queue.md); the Altix-era command list is in [altix-l2-model.md](altix-l2-model.md).

Grades follow [AGENTS.md](../../../AGENTS.md): **established** here means a published manual and the image's own help text agree, or a routine was read in full; **inferred** and **unknown** as there.

Sources: *SGI L1 and L2 Controller Software User's Guide* 007-3938-005 (April 2006), printed pp. 8 to 15, 63 to 64, 96 to 97 and 118 to 143; *Origin 3000 Series Owner's Guide* 007-4240-002, pp. 97 and 267 to 284; L2 1.44.0 help strings and daemon.

## Command table

The interpreter runs on the Console and Modem ports, over telnet and from the L3 connection. The earliest published set (007-4240-002, appendix B) is the smaller one: `autopower`, `config` (`summary`, `verbose`, `l2`, `rescan`), `destination`, `env`, `help`, `ip`, `l1`, `l2`, `multisys`, `partition`, `power`, `quit`, `rackid`, `select` (subchannel, rack and slot, partition, `filter`, `reset`), `serial`, `shell`, `smp`, `sysname` and `version`. The 2006 guide and the 1.44.0 help text agree on these rows (established):

| Command | Role |
|---|---|
| `autopower` (`apwr`) `[on\|off\|abort]` | show, enable, disable or abort automatic power-up; the firmware enforces a minimum delay of 30 seconds |
| `config` (`cfg`) `[summary\|verbose\|l2\|rescan\|auto\|manual\|print]` | list every L1 under every L2 with address and module name; `auto` and `manual` force or stop automatic L1 configuration updates |
| `date` | show or set the L2 clock and time zone; `date sync` sets every L1 and L2 to this L2's time |
| `destination` (`dest`) `[reset]` | show or set the default destination |
| `dhcpserver` (`dhcps`) `[on\|off]` | allow or prevent the L2's own DHCP server |
| `env` | environmental summary |
| `help` (`hlp`) | list commands or explain one |
| `ip` | static IP configuration |
| `l1` | enter L1 mode at a rack and slot, or send one L1 command |
| `l2` | lock L2 mode, or send a command to a selected L2 |
| `l2find` | list L2s on the subnet, grouped by matching, unset or different system serial number |
| `l2display` (`l2dsp`) | lock or unlock the touch display |
| `log` | dump, clear or insert into the L2 log |
| `multisys` (`msys`) | whether L2s on one network talk to all L2s or only to those with the same system serial number |
| `nvram reset` | factory defaults (needs a reboot to take effect) |
| `password` (`pw`) | set, clear or show the L2 password |
| `pbay` | send a power-bay command to one L1 attached to each power bay, or list them |
| `ping` | L2-to-L2 and L2-to-L1 keep-alive intervals and limits |
| `power` (`pwr`) `[up\|down\|summary\|delay\|mode]` | power status, power up or down the selected bricks, inter-command delay, router power-up mode |
| `quit` | leave the L2 interpreter |
| `rackid` | show or set the L2's rack number |
| `reboot_l2 [force]` | restart the L2; `force` even with an invalid image |
| `reset` (`rst`) | reset the selected bricks; at the L2 prompt with no target it resets every brick |
| `select` (`sel`) | choose console brick, subchannel and partition, and the output filter |
| `serial [set <str>]` | show or set the L2 system serial number |
| `shell` (`!`) | run a command in the L2's operating system |
| `smp` | system maintenance port sessions |
| `sysname` | show or set the system name |
| `version` (`ver`) | L2 firmware version; `check` and `summary` compare L1 and L2 versions across the system |

The L2, not the L1s, interprets `power`, because bricks must come up in a set order.

## Undocumented commands

The 1.44.0 help table carries rows the 2006 guide does not document: `psmode` (primary or secondary L2), `halt_l2`, `tty`, `route` (trace the route to an L1), `loopback` (echo data through an L1) and `hreboot_l1` (reboot an L1 with the L1's reboot request). Their existence and help text are established; their wire effects were not traced (unknown; would be settled by reading each handler). Debug-only commands (`l2dbg` and its sub-commands, `mmalloc`, `demo`) are in the firmware and are not part of the supported interface; `l2dbg brspto` sets the reply timer described in [power-queue.md](power-queue.md).

## Serial number

`serial set` refuses a bad system serial number with a text that gives the accepted form as `[LMNPRTU]0000000 through [LMNPRT]3999999`: one letter then seven digits. The two letter sets differ (`U` appears in the lower bound only), so the range the check really enforces is unknown; reading the validator in the L2 daemon would settle it. The text is established; the validator was not disassembled.

The L2 holds the system serial number in its NVRAM (string setting 3). Each brick's L1 keeps a local copy and reports the L2's copy as the reference: a real L1 `serial all` listing, as posted for six Origin 300s and a router brick in 2013, shows a line `Reference System Serial Number  Attached L2` (two spaces before `Attached L2`) beside the local value (established for the listing line). When an L1 detects an L2 it aborts its own automatic power-up (`auto power up aborted, L2 detected`, [packet-chunks-and-l2-attach.md](../l1/packet-chunks-and-l2-attach.md)); that the L2 then owns automatic power-up is inferred.

## Partition targets

The L2 targets a partition with `partition <n> <command>` (or `p <n>`), keeps one system console per partition, and prints `ERROR: invalid partition, partitions are 1 through %d` when the number is out of range. The partitioning section of 007-3938-005 (pp. 11, 13, 15) gives partition numbers 1 to 63, with 0 meaning unpartitioned; the numbers are stored in the L1s. The target parser of the text-command path accepts 1 to 63 (an item not below 64 is a parse error, see [two-partition-nvram-and-console.md](two-partition-nvram-and-console.md)), while the console's `select partition` uses a separate parser whose error text names 1 through 255. Established for the strings and the manual; the strings are in the L2 1.44.0 image.

The L1 prints `partition database enabled - brick gets partition from L2` and `brick gets partition from OS via L2` (L1 1.44.0). They tie the L1's partition number to the L2's partition database (task 10 service) or to the operating system through the L2. That an L1 can take its partition from the database is established as text; the setting that selects the source is setting 18 (the same one that makes `brick partition` print `WARNING: brick appears to get partition from L2.`), an inferred link. The database format is in [partition-record.md](partition-record.md); who writes it is `partmgr` (task 10 code 5, set database).

## Targets and prompts

A command can be aimed with `rack <rng> slot <rng>`, `<rack>.<slot>`, `<ip>:<port>:<l1>`, `:<port>:<l1>`, `<ip>` (another L2) or `partition <n>`. A command the L2 does not recognise is passed to the L1s of the current or default destination; the word `l1` forces L1 interpretation. The default destination at start is every rack and slot. In operator output the L2 names an L1 as `a.b.c.d:x:y` (the L2's IP address, the L2's USB port, the L1 index). The prompt is `L2>`, or `L2:p<n>>` when a partition is selected, prefixed by the system serial number or system name and the rack as `<ssn>-<rack>-L2>`; a real session prints `<serial>-001-L2>`. Established (007-3938-005 pp. 10 to 12, 15, 63 to 64 and 135; 007-4240-002 pp. 97 and 268 to 269; the 2013 session; L2 1.44.0 strings).
