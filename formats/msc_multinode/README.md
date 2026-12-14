# Multi-node console and master election

On a machine with more than one module, each module has its own module
system controller (MSC, also called ELSC; see [controllers.md](../../software/firmware/controllers.md)).
A four-node Origin 2000 module has one MSC for its four nodes (SGI 108-0164-002, Figure B-1; see
[module management](../../platforms/ip27/module-management.md)), so the earlier wording "each node has its
own module and MSC" was wrong for that product. The console
and the diagnostic output then span those controllers. This note records which module owns
the interactive console, where a failing node's output goes, how the kernel relays messages
to every module, and which facts are still open.

Also searched as: dual-tower Origin 200, the second tower's controller, master and slave controller, master/slave
sense, the AUX or ACP or diagnostic port, `console=d`, the pre-IOC3 console, "bad path" console, POD console,
General Exception, module letter prefix.

Every fact here is restated from the IRIX 6.5.7 IP27 PROM (console selection, master
election and output formatting) and from the IRIX 6.5.7 kernel system-controller driver
(the console and warning broadcast). The PROM and kernel images are not re-read against the
files in this repository, and no image address is recorded for these facts. Each one is
therefore graded inferred. Constants are in [formats/msc_multinode/format.toml](format.toml).
Cite the IRIX release with any of these facts, because PROM revisions differ.

## Master election

The interactive console lives on the module that wins master arbitration. Arbitration has
two tiers. Within a node, the two processors elect a local master. Across nodes, the local
masters elect one global master, and a partitioned machine also has one partition master per
partition.

- The election prefers a hub that carries a BASEIO, the I/O board with the console serial
  chip (IOC3). It honours an operator GlobalMaster override variable. If the winner has no
  BASEIO, the firmware says so ("master ... does not have a console").
- The winner is a software decision: network-interface comparison, the BASEIO preference and
  the override. It is recorded as the global or partition master index in the PROM
  configuration. The per-hub master queries read that index.
- A boot-status-word bit for "system controller passed arbitration" is declared. The PROM
  neither sets nor reads it, so it is not a live record. The PROM-configuration index and the
  scratch-register advertisement carry the result instead. Nothing here is a hardware line.

Discovery runs over the hub network-interface (NI) scratch registers, not over any
controller-to-controller channel. The Hub NI registers are described in the Hub documentation,
which this repository does not hold.

- At power-on each hub writes its board identity and partition id into NI scratch register 0.
- Each hub writes into NI scratch register 1 its node-identity and status fields: a master
  request bit (set from the console or a forced-console override), console presence, power and
  diagnostic flags, the slot, the module and the firmware version. The node number is added to
  register 1 after arbitration. No CPU-mask field exists.
- Discovery reads both registers on each remote hub with a routed network-vector read over
  CrayLink, not a local access. Routers cache the slow NIC read in their own scratch registers.

## The console device

The console device is chosen by probing, and the probe depends on the role of the module:

- The IOC3 serial console and the manufacturing "junk" UART console are usable only by the
  local master. Both are tied to that node's I/O board.
- The controller's own serial (the MSC or ELSC UART) is not role-gated. Any node can use its
  own controller serial as a console.

So the master module normally uses its IOC3 serial, and the controller serial is the fallback
available on every node. In the normal selection walk the console stays on the IOC3 serial; a
POD entry whose reason is a failure tries the controller serial before the IOC3 (see "Console
selection order" below), so it moves to the controller serial whenever the controller answers,
even with a healthy IOC3, while the non-failure reasons (debug, passed, field analysis) keep the
IOC3 first.

## Relay to every module

The kernel's system-controller code has a broadcast primitive. It walks every module in the
partition and sends a string to each module's controller. The string goes to that module's
alternate-console serial (the AUX port) or to its eight-character LED display. So a system
warning reaches every module's controller. This relay is separate from the console device
choice above.

Per-module identity therefore comes from two sources. Each module owns its own controller
console, and the kernel broadcast reaches each controller.

## Reading a console line

The firmware prefixes each line with a one-character CPU letter. The letter is `A` plus the
processor's slice number within its node: `A` for slice 0, `B` for slice 1, and so on up to
`D` on a four-processor node. Every node's slice 0 prints `A`, so the letter alone does not
tell nodes or modules apart. The module is printed as a `/hw/module/<n>/slot/...` path, and
the node by its NASID. A line that names a node or module therefore carries a number for it
and a letter for the processor, for example "NASID n CPU letter".

A bare `A:` or `B:` prefix can be two CPU slices of one node. It does not show two modules.

## Module serial publication

The module's one-wire manufacturing identity and its KLCONFIG serial field have different
owners. The module system controller exposes the module's one-wire line. The PROM reads that
line through the controller and publishes the decoded serial into the midplane KLCONFIG
record. The controller does not write KLCONFIG.

The PROM skips the controller read when the module-inventory path finds a populated,
non-memoryless first node. That path returns before it sends any one-wire command. The
zero-initialised KLCONFIG serial field then stays empty, unless an earlier hub manufacturing
record supplied the same module identity. That earlier path reads a separate family `0x09`
module record while it enumerates the node-local hub bus. The family `0x0b` node and PIMM
record sits on the same bus. The hub-side responder is distinct from the later controller
route, even though both use the same device family code. The skip is read from the IRIX 6.5.7 PROM source. Whether the later IP27 PROM 6.156 skips the controller read the same way was not followed instruction for instruction: unknown; would be settled by reading its module-inventory path.

## Module id

The module's controller storage is the primary source of the module id. Each node also keeps
a persistent backup in its own PROM log. Firmware reconciles the two during discovery. The
complete Origin 2000 storage, voting and persistence rules are not covered here.

## Console selection order

**Established** (IRIX 6.5.7 IP27 PROM `pod_console`). The firmware picks its console by trying a list of
devices in order and taking the first that answers. The letters are: `j` junk UART (the manufacturing serial
on the Hub, local master only), `e` the controller's own serial port (the ACP or AUX port), `i` IOC3 serial on the
base I/O board (local master only, and not if I/O is disabled), `n` the network UART (always last, so
there is always a console).

- Early boot, before I/O is up: `jen`. With no junk UART attached the controller serial is taken whenever the
  controller answers a `ver` request. That is why the earliest lines of every boot appear on the controller AUX
  port and nowhere else.
- After I/O discovery: `jien`, with the operator's "use default console" virtual DIP switch selecting
  the default IOC3 port. IOC3 serial A is the normal console from here on. `console=d` is a kernel setting
  and does not choose a firmware serial port.

**What `console=d` does, and which serial port is the console (established, IRIX 6.5.7 kernel and IP27 PROM).**
The kernel's console setup tests only whether the `console` boot argument starts with `g` (graphics console) or is
unset (also graphics); any other value, `d` included, selects the one serial console. It never names a port. The
port is the PROM's: its base I/O discovery takes the first IOC3 whose NVRAM `ConsolePath` matches (or accepts
`default`, a module id of 0, or a forced console) and sets the console UART to that IOC3's serial port A
(register offset `IOC3_SIO_UA_BASE`), baud from the IOC3 NVRAM `dbaud`; port B is never chosen by that code. So a
model that routes `console=d` to IOC3 serial A matches the software; one that sends it to B, or to the controller's own port,
does not. Only a mapping in prose said otherwise. Whether any emulator version routed it wrongly is an emulator
question this repository does not hold the answer to.
- On entry to the POD prompt for a failure ("bad path": a diagnostic failure, a General Exception, an NMI, a
  cache error, and the other reasons that are not a request for the debugger or a pass): `jein`. The controller
  serial now comes before IOC3, so the console moves to the AUX port whenever the controller answers, even
  if IOC3 is healthy. For the non-failure reasons (debug, passed, field analysis) the list stays `jien` and the
  prompt stays on IOC3.

So the AUX port is not an "always-on diagnostic channel", and it is not only the fallback for a failed IOC3.
It carries (a) everything printed before the second selection, which includes early diagnostic result lines and
partition warnings, and (b) the whole POD session of any failing processor whose controller answers. A General
Exception is a failure entry, so it takes the same `jein` choice: the exception text appears on the AUX port
of its module when the controller answers `ver`, and on IOC3 otherwise. A run that shows it on IOC3 either
had no controller answer at that moment or never reached the POD entry.

Each processor selects independently; the junk and IOC3 choices are skipped on a processor that is not its node's
local master. The controller-serial choice is not role-gated, so a non-master processor can end up on the AUX
port while the master is on IOC3.

## Console line prefix

**Established** (6.5.7 PROM POD code and the controller serial driver). A line on the controller serial port is
prefixed `<slot digit><cpu letter> <nasid, three digits>: `: the slot (1 to 4) of the node board, the letter `A`
plus the processor number in the node (`A` or `B`), and the node's NASID, for example `1B 000: `. The prefix is added
at the start of every line by the controller-serial writer. On IOC3 the POD prompt carries the same text,
produced by the POD code only while it is not on the controller serial, so a POD prompt such as
`1B 000: POD IOC3 Cac>` names the slot, the processor and the node, and does not mean a second module. The
module number appears in a different place: in the `Module: N from MSC` line the PROM prints during start-up
when diagnostic output is on (`from PROM backup` when the number was not read from the controller).

## Two towers of an Origin 200

**Established** (controller firmware source for the Origin 200 variant, and the 6.5.7 host driver). Both towers'
Hubs sit on one I2C bus with the **master** controller. The second tower's controller is a **slave**: it is the
fifth token slot (code 4, byte `0xe4`) of the master's rotation, it does not send tokens itself, and it
does not run the NVRAM or the module-number logic.

- The interconnect is the same I2C bus, not a separate cable. The slave is a bus slave at 7-bit address `0x04`
  and the master at `0x08`; each acts as a master transmitter to the other when it has something to say.
- Master or slave is read once at power-up from a control input on each controller (physical DIP switch 10 on the
  Origin 200: on means master, off means slave).
- The slave announces itself repeatedly with `sla` and a "present" code until the master accepts; after that it
  sends `sla` with a one-character code whenever its state changes: normal, high or over temperature (`n`, `h`,
  `o`), fan failure, multiple fan failure, or power-supply failure. The master raises the matching interrupt
  toward the Hubs and begins a power-down for the severe ones. The master folds the slave's temperature and fan
  state into its own `tmp` and `fan` replies once the slave is present.
- Inferred: because only the master sends tokens, the host driver can arbitrate with and talk to only the
  master controller, so a processor's controller-serial console is the master's serial port. The slave's own
  serial port is not reachable by host requests in anything read.

Not read: how the second tower's Hubs reach the shared bus in the physical cabling (the source says nothing
beyond the bus), so the claim is that the controllers are on one bus, not that each tower has a separate
bus.

## Console probe order and two-module notes

**`get` does not poll before acceptance; probe sequence at boot.** For a boot that reaches and accepts the system-controller console the forced sequence is: sixteen reads of EEPROM `0x57` (page 7 offsets 0 to 15, each its own combined write-then-read transaction with its own arbitration wait); then `rsw` to the controller at `0x08` (its failure is ignored); then `ver` to `0x08`, which must return a correctly framed, correctly checksummed reply beginning `ok`. No `get` occurs before acceptance (input polling belongs to the session that follows). Each ELSC transaction ends with the closing repeated start to the invalid address, which must NAK. A failure of `rsw` is survivable: its result is folded into a status register only if it succeeded, the candidate loop is not gated on it, and the routine does not propagate its result, so `err cmd` is enough as long as the transaction completes; both callers of that read tolerate a negative return but not a stalled bus. The interactive monitor's own console-selection call passes no cache, so the routine goes to EEPROM `0x57` itself for the magic byte and, only if it matches, two debug-switch bytes. Firmware's opening line then reports the debug switches unavailable, prints its table of what they select, prints a switch value of zero and carries on.

Grade: Software expectation (PROM source plus disassembly). Source: IRIX 6.5.7 IP27 PROM console-selection routine and its start-up caller; 6.5.30 PROM disassembly.

**Candidate loop gates.** The candidate loop stops at the first candidate that succeeds, so an earlier candidate winning means the controller is never probed on that pass. The controller case is guarded by a variable intended to carry the chip-initialisation result; in the firmware release read here that call is compiled out and the variable is set to zero, so the guard is open unconditionally. The bring-up serial port is the first candidate in all three of the PROM's device lists and its presence probe writes a value to one of its registers and reads it back, so a register block that behaves as plain read-write scratch makes the probe pass by accident, the loop stops there and the controller is never probed. The PROM's first candidate list contains no I/O-controller entry; its later list does. SGI's numbered boot sequence places the initial console determination before the step that initialises the Hub's I/O section, the Bridge and PCI, and says the initial console is normally the alternate console port on the system controller, with a switch away to base I/O later if a console port is found there. The same manual's diagnostics-mode table instead prefers the I/O controller over the controller when the controller is responsive: "if no I/O controller is available and the controller is responsive". Both are correct for the situation they describe.

Grade: Software expectation (source) and vendor-manual statement. Source: IRIX 6.5.7 IP27 PROM `pod.c`/`main.c`; SGI Origin 2000 hardware guide tables (diagnostics console table; boot-sequence list).

**Cross-module wire path: inference.** The Owner's Guide shows only a grounding lead and the CrayLink cable connecting the two modules and no separate management-bus cable (printed pages 77 to 78). Combined with the shared five-position grant schedule this suggests the arbitration and bus visibility ride sideband conductors in the CrayLink cable assembly; neither the manual nor the firmware identifies the pins, levels, buffering, or whether raw I2C lines or encoded grant state cross the cable. The existing page states the controllers are on "the same I2C bus" as established; this is the supporting reading.

Grade: Inferred. Source: SGI 007-3708-002 pages 77 to 78; module controller firmware (master-owned five-position schedule).

**Role effects on traffic.** Only the master controller makes the NVRAM check at its start; the slave controller neither checks nor initialises the page, so the slave module's store has no controller-defined contents; the slave controller does not run the module-number logic, and the master's NVRAM initialisation does not apply to it. (See N3.)

Grade: Established. Source: IRIX 6.5.7 module controller firmware.

**Controller-to-controller forwarding (Origin 200).** A master sends its slave, as I2C bus master: `pwr d 0` whenever it removes its own module's power, `pwr u` whenever it powers up, `nmi` on every NMI by command or button (and on a heartbeat NMI only once the link is up), and `fan h`/`fan n` when it receives them while the link is up. Only one forward can be pending (a later one replaces an earlier one not yet sent); each is attempted when the master holds the bus grant, at most five times, then dropped. The slave treats each as an ordinary I2C command. `rst` is never forwarded. The slave's own `sla` announcements repeat until the master accepts.

Grade: Established. Source: IRIX 6.5.7 module controller firmware; from an earlier reading, not re-read for this page.

## Topology: open

The master election and the console relay both use the existing fabric. Arbitration is a
routed read of the hub NI scratch registers over CrayLink. The relay is a kernel broadcast
to each module's controller over the same fabric. Nothing in the PROM or kernel reading
above needs a separate hardware channel between controllers.

For the two towers of an Origin 200 the interconnect is the shared I2C bus (section above). For separate
Origin 2000 modules whether real hardware carries a dedicated controller-to-controller interconnect
is unknown. The IRIX PROM and kernel reading above names no such channel, and nothing here
settles the question. The next route is a wiring description of a multi-module chassis, or
a published hardware manual that shows the controller connectors. The arrangement above
holds without that channel.

## Sources

- IRIX 6.5.7 IP27 PROM: console selection, master election and output formatting.
- IRIX 6.5.7 kernel system-controller driver: the console and warning broadcast.
- Hub NI scratch registers: described in the Hub documentation, not held here.
- ELSC host driver and the request set it sends: [elsc-host-requests.md](../elsc_host/README.md).

## Used by

- [Origin 2000 module management](../../platforms/ip27/module-management.md)
