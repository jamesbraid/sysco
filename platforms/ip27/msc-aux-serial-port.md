# Origin 200 module controller: the alternate-console serial port and the operator manual

What the Origin 200 Owner's Guide (SGI 007-3708-002) says about the controller's rear serial port, its operator commands and the two-module roles, and what it leaves open. Controller behaviour behind the commands is in [msc-controller-behaviour.md](msc-controller-behaviour.md). Every row is a statement of the published manual (printed page numbers), not a measurement.

## Connector and line settings

**Port and cable.** The rear alternate-console ("diagnostic" in the manual's words) port is standard equipment on every Origin 200 and every configuration ships a cable for it. Connector: 8-pin mini-DIN on the rear of the CPU module (pages 18, 120, 187). Electrical: RS-232 (page 194). 9600 baud, 8 data bits, 1 stop bit, no parity (page 122). Flow control none or XON/XOFF (page 122). Pinout: 1 DTR, 2 CTS, 3 TXD, 4 GND, 5 RXD, 6 RTS, 7 DCD, 8 GND (page 187). The terminal cable SGI ships (part `018-8114-001`, page 194) wires transmit, receive and ground only, leaving DTR, CTS, RTS and DCD not connected; only the separate modem cable wires them, so the line must work with three conductors and a device that waits for carrier or CTS would never talk to it. Reachable module: master only (page 120). Cannot be used to log in to IRIX (page 121). The controller carries two connectors on the same circuitry, a mini-DIN and a rear DB-9; the disputed pinout figures concern the DB-9 only.

Grade: Established as a statement of the published manual; not a measurement. Source: SGI 007-3708-002 printed pages 18, 40, 42, 44, 46, 86, 120, 121, 122, 187, 194 (packing lists, rear panel, serial settings, pinout, cable).

**Pinout evidence caveat.** Six pinout figures across six Origin manuals were compared pin by pin; they are not six sources: every one carries the same idiosyncratic mislabelling of one signal, so they descend from one drawing. Three books show a standard-conforming assignment and two show a rearranged one that disagrees with itself on two pins. The mini-DIN figure is identical across every revision. Take the Owner's Guide mini-DIN row above (A1) as the single figure, not as corroborated by the others.

Grade: Inferred (comparison of figures). Source: Origin 2000 owner's guides (007-3453, 007-3456, 007-3454, 007-3457 families) and 007-3708-002 page 187.

**Closed list of external connectors.** The Owner's Guide's connector appendix states that it describes the following connectors and gives a closed list of five: the serial ports, the parallel port, the Ethernet port, the controller's own AUX port and the external interrupt ports. No bring-up serial connector is on it, and a vendor board drawing's rear edge carries serial, parallel and the interconnect only. So a shipped Origin 200 has nowhere to plug in the Hub's bring-up serial port; the PROM's first candidate probes and finds nothing, which fits the manual's "normally" for the controller being the initial console. A search for a third serial port hits the two-module block diagram, which numbers ports across the whole machine (the second module's ports are three and four). The negative bounds the set of external connectors only; it says nothing about the Hub's own interfaces.

Grade: Established as a statement of the published manual; not a measurement. Source: SGI 007-3708-002 connector appendix and block diagram.

## Escape prefix and input routing

**Escape prefix and routing.** The escape prefix is Ctrl+T, byte `0x14`. A sequence beginning `0x14` is the controller's own command; everything else typed is sent through to the selected CPU (page 132: "Anything typed on the MSC that is not an escaped command is sent through to the selected CPU"). The connection test is to type Ctrl+T and Enter and expect the prompt `MSC>` (page 122); the command form is Ctrl+T followed by the command (page 123). Input routing has three states: a selected CPU named by module and slice (`sel 1a`, `sel 2b` for a slave module), bare `sel` answering which is selected or `none`, and automatic mode, which page 132 names as the power-on default, selecting the last CPU to have produced output. Output filtering (`see`) defaults to showing every CPU's output intermixed by line (`see all`, the power-on default); `see 2a` shows only that CPU's output. The manual's `sel cpu`/`see cpu` rows have swapped descriptions relative to their command names; cite what the commands do, not the row alignment.

Grade: Established as a statement of the published manual; not a measurement. Source: SGI 007-3708-002 printed pages 122, 123, 132.

## Operator commands

**Operator command list.** The manual's command reference (pages 130 to 132) lists: `aut` (query/set automatic power-on), `clr` (resets all controller options to power-on defaults, "including echo mode, no heartbeats"), `ech`, `fan`, `nmi`, `pas`, `pas s`, `pwr` (query, `u`, `d`, `d N`, `c N`, `r`, `r y`, `r n`), `rst`, `sel`, `see`, `tmp`, `ver`. It documents no display command, no identity command and no NVRAM command; the operator list and the firmware-facing list overlap in `ver`, power control and reset and otherwise do not. Which list a given controller answers is not settled by either source. The manual states the `aut` default twice each way (pages 97 and 99: from firmware 3.2S the system powers on whenever the master switch is turned on, and page 130 says `aut 1` is the default; page 103 says by default power is not applied until the front switch is pressed, and the table row says the default is 0; page 127 says earlier firmware "had the exact opposite default"). A citation of the power-on default must name the page.

Grade: Established as a statement of the published manual; not a measurement. Source: SGI 007-3708-002 pages 97, 99, 103, 127, 130 to 132.

**Extra bytes on the console line from the operator manual.** Command echo is on by default after reset (the controller emits characters the firmware never sent), and the manual's reset-to-defaults command `clr` lists "no heartbeats" among defaults it restores. The manual never describes a periodic heartbeat output.

Grade: Software expectation (manual statement); whether a periodic heartbeat is ever output is unknown. Source: SGI 007-3708-002 page 130.

## Two-module roles

**Two-module role effects (manual).** Every CPU module ships configured as master. To connect two modules the operator leaves one master and sets switch 10 on the other module's controller board to Off for slave (On means master). The switch belongs to a ten-position block on each module, positions 1 to 9 defaulting Off and position 10 defaulting On (pages 53, 56 to 59, 77). Table 1-1 (page 5): a two-module system contains two controllers but only the master's is active, and the second AUX port is labelled inactive; the operator attaches the AUX cable to the master; the slave front-panel power switch is inactive; the master controls the system power sequence (pages 56, 102, 120, 122). The controller is powered by the power supply whenever the master switch is on and stays active until it is turned off; the front-panel switch then tells it to power everything else, so on real hardware the controller answers before any processor executes an instruction.

Grade: Established as a statement of the published manual; not a measurement. Source: SGI 007-3708-002, revision 002, printed pages 5, 53, 56 to 59, 77, 102, 120, 122.

## Boot-sequence statements of the manuals

**Boot-sequence manual statements.** SGI's diagnostics manual gives the console-selection order as a table checked in sequence and states the condition for choosing the controller's UART as "if no I/O controller is available and the controller is responsive". Each selected console is blinked as a two-value pattern on the node indicators, and the manual gives the value for each. A numbered boot sequence states the initial console is normally the controller's alternate console port, determined before the step that initialises the Hub's I/O section, the Bridge and PCI. Before it comes the debug-switch read from the same controller, so a controller that does not answer loses the switch read and then the initial console in that order.

Grade: Software expectation (manual). Source: SGI Origin 2000 hardware guide and the IP27 PROM Technical Reference (108-0170-001) boot sequence and diagnostics-mode console tables.
