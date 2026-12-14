# I-brick: XBridge, PCI buses, onboard functions and what the software expects

The I-brick as a system: its XBridge ports, PCI buses and slots, the onboard IO7 functions and their PCI identities, the interrupt and DMA route to the host C-brick, keyboard and mouse, rack placement and what IRIX 6.5.30 and the IP35 PROM 6.210 expect of the board. The controller side (power, reset, expanders) is in [power-reset-ibrick-rbrick.md](../../software/firmware/l1/power-reset-ibrick-rbrick.md); the IX and PX equivalent is [ix-px-brick-topology.md](../../software/firmware/ix-px-brick-topology.md).

Grades follow [AGENTS.md](../../AGENTS.md): published manuals state a fact as written, drivers and shipped binaries give software expectations, inventories posted publicly are observations of other people's machines, and nothing here is measured by us.

## XBridge and host ports

### XBridge ports and the two host ports

One XBridge sits in the I-brick. It has eight ports: Crosstown2 ports A and B, Crosstalk ports 8, 9, C and D, and PCI ports E and F. The architecture manual's figures label A as "Port A (10)" and B as "Port B (11)". Each Crosstown2 port runs at 800 or 1200 MB/s, selected by software, and connects to a compute node (C-brick). The I-brick drawing wires only A, B, E and F. The owner guide labels the two rear connectors XIO 10 and XIO 11; the matching numbers make XIO 10 host port A and XIO 11 host port B (inferred, no source states it). The second connector "can be connected to another C-brick to create a dual-ported I-brick", so the option exists; its behaviour is not described. Which port a booting I-brick uses is unknown. The public OpenBSD tables identify an XBridge head as vendor `0x0024`, product `0xd002`; the revision field is not given by any source read.

Grade: software expectation for the vendor and product identity (OpenBSD `sys/arch/sgi/xbow/xbowdevs`, XBridge entry under vendor `0x0024`, and the probe table in `xbridge.c`, commit `2df91d80c104`); unknown for the silicon revision and the revision field, which a widget scan of a real I-brick would settle. Established for the port list, speeds and connector labels (published manuals); inferred for XIO 10 = A, XIO 11 = B; unknown for the boot port and for uncabled-port behaviour. Inferred: the C-brick's two II ports are the other end of the I-brick's host ports A and B (the names match; no source draws the cabling to L1 indices). Source: *Origin 3000 System Architecture* 108-0240-002 pp. 2-26 to 2-29 (Figures 2-22, 2-23); *Origin 3000 Series Technical Configuration Owner's Guide* 007-4311-002 p. 48 (Table 4-3); *Origin 3000 Series Owner's Guide* 007-4240-002 pp. 132 to 133, 135 and Figure 3-12.

## Buses, slots and heads

### The two PCI bridge vertices and the heads

An I-brick presents exactly two PCI bridge vertices, `Ibrick/xtalk/14/pci` and `Ibrick/xtalk/15/pci`; the online diagnostics' bridge locator sample lists those two under one I-brick module. They are the XBridge's PCI ports E and F seen as Crosstalk widgets `0xe` and `0xf` (inferred: the manual names E and F as the PCI ports; the shipped Origin 300 base module, whose XBridge heads are `0xe` and `0xf`, prints the same two names; a public BSD driver probes an I-brick's widgets `0xf` then `0xe`, PCI buses first). The repeated barcode in the two public inventories is one board seen through two widgets. Bus 1 (three 33 MHz slots, the onboard devices) is on head F (widget 15) and bus 2 (two 33/66 MHz slots) on head E (widget 14).

Grade: established for the two vertex names; inferred for widgets `0xe`/`0xf` and for E/F = 14/15; established (published figure, two figures agree) for bus 1 on F and bus 2 on E. Source: Online Diagnostics 108-0286-007 (July 2002) and 108-0286-005 (July 2001), printed pp. 2-20 to 2-22 (bearing a confidentiality legend); 108-0240-002 Figure 2-23 and `xbow.c` in the public OpenBSD tree; two retained public hardware inventories.

### PCI buses, slots and power

The I-brick has two PCI buses. Bus 1 seats three 33 MHz cards; bus 2 seats two cards that run at 33 or 66 MHz. Both carry 32- and 64-bit data and addressing together; a 33 MHz card in bus 2 slows that bus to 33 MHz. The L1 powers slots from the lowest number upward; the supply averages 17.5 W per slot and a card may draw up to 25 W. The architecture manual draws the Fibre Channel controller in bus 1 slot 3, while both public inventories print it at PCI slot 1. The physical-slot to PCI-device-number mapping is unknown. A second Fibre Channel function at `xtalk/14/pci/1` is reported second-hand from three owners' forum inventories (the threads were not re-read here; unknown until a capture is retained). The Fibre Channel card drives one or two internal disks: the owner guide (007-4240-002 pp. 130 to 133) allows one or two and Figure 2-23 draws two. Which is the boot disk is unknown.

Grade: established for slot counts, speeds, power budget (published); unknown for slot-to-device mapping. Source: 108-0240-002 p. 2-28 and Figure 2-23 (p. 2-29); 007-4311-002 pp. 28 to 29, 48; 007-4240-002 p. 133.

## Onboard functions

### Onboard IO7 functions, PCI identities and device numbers

The onboard IO7 block provides one 10/100BaseT Ethernet port, one IEEE 1394 port and two USB ports, built from the IOC3, a USB host controller and an IEEE 1394 link layer. On head F:

| PCI device | Identity | Function |
|---|---|---|
| 1 | `1077:2200` | QLogic ISP2200 Fibre Channel, 33 MHz, bus 1 |
| 4 | `10a9:0003` | IOC3 (Ethernet `ef0`, serial, clock) |
| 5 | `11c1:5802` | Lucent USS-312, two-port OHCI USB |
| 6 | `104c:8009` | TI TSB12LV22 IEEE 1394 OHCI link layer |

The IRIX hardware graph places the IOC3 (online tests `olenet`, `olsio`, `olrti`) at `Ibrick/xtalk/15/pci/4` and the USB controller (`olusb`) at `Ibrick/xtalk/15/pci/5`. Device 6 for the 1394 link is inferred from the inventories. Linux sets the IOC3 identity at device 4 for board part prefix `030-1557-`, but treats IO7 as an unmatched board and so exposes only Ethernet, one-wire and PS/2 on it; that is a driver limit, not a hardware fact.

Grade: established for the identities and for IOC3 at device 4 and USB at device 5 (inventories plus a second first-party family); inferred for device 6 and device 1; the slot numbers are IRIX's. Source: Two retained public inventories (an Origin 3200 and an Origin 3400); 108-0240-002 p. 2-28; sMDK-based Field Diagnostics 108-0264-004 p. 2-5; 108-0286-007 pp. 2-20 to 2-22; public OpenBSD `pcidevs` and Linux `pci-xtalk-bridge.c`.

### IOC3 area coverage, real-time interrupt connectors, time-of-day part

The online IO7 test targets the IOC3 areas "SSRAM, parity on SSRAM, PHY and external loopback"; whether the SSRAM and PHY are separate parts is inferred, and the SSRAM size and map are unknown. The rear panel has one real-time interrupt output and one input (labelled RT0/RT1 in the owner guide text and RTO/RTI in the rear panel figure); direction is inferred from the RTO/RTI labels. The diagnostic's `-I` option loops RTO back to RTI externally. IO7 also carries a time-of-day and NVRAM part: the block diagram labels the IOC3 block "Ethernet / Serial / TOD/NVRAM", and the `io7bt` `-N` option tests NVRAM locations `0x7fd1` to `0x7ff7`. The part number, register map and timekeeper kind are unknown. The shipped IP35 PROM 6.210 clock reader accepts two layouts at offset `0x80000` of the IOC3 window, told apart by whether byte 6 holds a written `0xff`: an M48T35-style layout at `0x7ff8`, and a second with a command byte at `0xb`; it converts the BCD year as year plus 1970 in both. Which layout IO7 carries is unknown. With no time-of-day part IRIX 6.5.30 starts at December 1969 (emulator observation).

Grade: established for test coverage, connector count, labels and the NVRAM address range; software expectation for the PROM clock layouts and year base (disassembly of the shipped PROM); a clock reading December 1969 with no stored data is not a hardware observation. Source: 108-0264-004 pp. 2-5, 2-7; 007-4240-002 p. 133 and Table 5-1 (p. 134); 007-4240-001 Figure 5-3 (p. 126); 007-4311-002 Figure 3-12 (p. 29); 108-0286-007 pp. 2-50 to 2-51; the PROM readings come from disassembly of the shipped PROM.

### Ethernet, MII address, MAC source

The IP35 PROM 6.210's MII helpers hard-code PHY address 1, so the I-brick's transceiver answers at MII address 1 (inferred; the PHY part is unknown; the Origin 300 IO-8 uses a DP83843). Public BSD code takes an IP35-class machine's Ethernet address from the brick EEPROM through an L1 query; for an I-brick it may sit in the I-brick's EEPROM, reached through the C-brick's L1, or in the C-brick's. The same code expects no one-wire identity part on an IP35-class onboard IOC3; unconfirmed for this board. The CD-ROM connects to the internal IEEE 1394 connector of the PCI motherboard (007-4240-002 p. 130), and the inventories list an `IEEE1394 CDROM` on SCSI controller 5 (SBP-2).

Grade: software expectation / inferred; MAC source unknown. Source: OpenBSD `ioc.c` lines 520 to 546; PROM 6.210 disassembly (via the IO-8 contract); 007-4240-002 p. 130; public inventories.

## Interrupts, DMA and input

### IOC3 subsystem identity and interrupt wiring

Linux overlays subsystem device `0xc307` in its configuration reads for the IOC3 (software-supplied, not a capture). The I-brick follows the default bridge interrupt mapping, head F: pin A of device d goes to interrupt bit d, pin B goes to bit d xor 4. For the fitted devices: FC card (1) bits 1 and 5, IOC3 (4) bits 4 (Ethernet) and 0, USB (5) bits 5 and 1, 1394 (6) bits 6 and 2. Bit 5 is shared by the FC card's pin B and the USB controller's pin A. The IOC3 row rests on the Origin 300 IO-8, whose Ethernet INTA reaches head F bit 4 and whose SuperIO output reaches bit 0. A public BSD driver special-cases an onboard IOC3 that asks for pin D, sending its second interrupt to the first empty slot's bit; on this board's fitted devices (1, 4, 5, 6) the first empty slot is 0, giving the same bit 0 as the default rule. Which fits IO7 is unobserved. The head writes its interrupt to the programmed Hub address and can send an interrupt-clear packet when a pin falls from high to low; the public BSD driver enables that mode for every interrupt bit it uses so it need not clear sources itself (software expectation). Linux has board-specific interrupt overrides for other boards and none for part prefix `030-1557-`. Each interrupt write travels up the active host port to the C-brick's Bedrock, which sets a pending bit for the target CPU; the pending-bit number and CPU choice belong to the Bedrock (inferred, no source on the I-brick side states it).

Grade: software expectation (public drivers); inferred for the I-brick. Source: Linux `pci-xtalk-bridge.c` (mainline `db2ddb87143519e20a95aa36c60b36107b736a58`), lines 128 to 140, 503 to 506, 700 to 704; OpenBSD `xbridge.c` lines 1220 to 1290 and 1306 to 1412; the Origin 300 IO-8 contract.

### DMA route and byte swap

A head's direct DMA map is programmed from the destination memory window and the Hub widget id of the node that owns the memory. Per-device byte swapping is enabled for every device except the IOC3, IOC4 and one SGI audio part, so on this board the IOC3 passes DMA without the swap bit while the FC, USB and 1394 functions use it. Every DMA leaves by the active host port and lands in the memory of the node chosen through the direct map or a page translation. A C-brick has no separate I/O crossbar: its I/O port cables straight to the XBridge Crosstown2 port. With two C-bricks on a direct link, a DMA aimed at the second brick's memory has to cross the first brick's NI link (inferred from the figures; whether real hardware does so, and from which port, is the Bedrock's contract). Whether the PROM and IRIX use direct or translated windows on an I-brick, the swap defaults of the head and what an unmapped DMA does are unknown.

Grade: software expectation (driver); inferred for the route. Source: OpenBSD `xbridge.c` lines 2050 to 2068 and 2440 to 2475; 108-0240-002 Figures 2-22, 2-23.

### Keyboard and mouse path

The Onyx 3000 takes keyboard and mouse over USB on the I-brick's IO7 OHCI controller (PCI device 5). The I-brick rear panel has two USB connectors usable for keyboard or mouse and no PS/2 connector. The system ships with a 101-key USB keyboard and a USB mouse, plugged into the two rear USB ports or through a four-port USB extender and hub. IRIX gives each USB device a device ID of -1 when the driver finds it; later in boot `ioconfig` replaces that with the ID recorded for the device's hardware path in `/etc/ioconfig.conf`, or allocates the next free ID of that type and appends a line, for example `0 /hw/module/001c13/Ibrick/xtalk/15/pci/5/usb/1/1/keyboard`. IDs are unique per device type: ID 0 appears under `/dev/input`, ID N above 0 under `/dev/inputN`, and the X server reads `/dev/input` by default. `/dev/input/keyboard` and `/dev/input/mouse` are always created, even with nothing attached. The graphics guide never mentions PS/2, and none of the sources read mentions a graphics-brick, L1 or console-device keyboard path for the Onyx 3000.

Grade: established (published manuals). Source: *Graphics system guide* 007-4264-002 printed pp. 4, 8, 76 to 81; 007-4240-002 pp. 133 to 134 (Table 5-1).

## Operator names and placement

### L1 operator indices and brick id

A brick id prints as rack (three digits), a type letter and slot (two digits), for example `004i01`; the letter `i` means I-brick. An I-brick's L1 knows only its attached C-brick, as index `:1` (host port A) or `:2` (host port B). A C-brick reaches its I-brick with `iia` or `iib` (IIA/II0 and IIB/II1). The `config` example shows an I-brick as `:1 - 004i01`. The `ioport` output for an I-brick prints "XBridge port A" and "XBridge port B"; the guide says XBridge is the ASIC in the I-, P-, PE-, X- and V-bricks. The C-brick side uses `:2` and `:3` for the attached C-brick and its I/O brick. These are operator commands and text, not request encodings. The I-brick has an L1 display and controller on its power board and monitors the enclosure; a C-brick's L1 talks to an I/O brick's L1 over the XIO/II connection, an Origin 3200 C-brick can talk to another C-brick's L1 over NI, and a rack L2 is optional there (007-4240-002 pp. 121 to 122 and 127 to 131; 108-0240-002 p. 2-28). A C-brick `* power up` powers "the bricks connected to the C-brick" on a system without an L2, and a C-brick holds information only about its attached I/O brick (007-4240-002 p. 48).

Grade: established as published text; the mapping of `:1`/`:2` to XBridge ports A/B is inferred from the `ioport` sentence. Source: 007-4240-002 printed p. 106; 007-3938-001 printed pp. 16 to 17, 41 to 42, 55; 007-4240-001 Tables B-4, B-5; 007-3938-006 printed pp. 25 to 27, 60 (Table 3-1, Example 3-12). Several of these tables disagree; see Conflicts.

### Position in a large system and rack naming

An Origin 3800 has at least two racks: a compute rack that holds only C-bricks and R-bricks and an I/O rack that holds the I-, P-, X- and D-bricks, up to eight I/O bricks per I/O rack. The base I/O rack is one power bay, one I-brick with its Fibre Channel card and system disk, one P-brick and two 2-metre NUMAlink cables. The Origin 3200 and 3400 keep the I-brick in the single compute rack. I/O racks are numbered with a leading 1, then a quadrant digit and a position digit; the first I/O racks, 101 and 102, sit at the left of the first row of compute racks, 111 and 112 at its right, 121/122 and 131/132 at the ends of the second row. A one-rack system is rack 001. A brick is named by its bottom rack unit, called the slot or bay. In a 128-processor system the I-brick occupies units 20 to 23, the middle of five 4-U I/O positions (units 28, 24, 20, 16 and 12), so the I-brick of the left I/O rack is `101i20` (composed from two figures, inferred). Rack and bay are not wired in: they are set on the brick's L1 with `brick rack` and `brick slot` (reached from the C-brick's L1 for an attached I/O brick), and the L2 `config` listing then shows names like `004i01`. The PROM compares the L1's answer with its own record and prints an "inconsistent rack and bay location" text when they differ. IRIX names an I-brick's widgets under its host C-brick's module (`module/001c07/Ibrick/...`), never under an `i` module of its own. The two-metre Crosstown2 cable runs from the C-brick XIO port to the I-brick's XIO 10 or XIO 11; the I-brick's cable in the owner guide's example drawing is at XIO 10 (by figure orientation, not a printed label). Which C-brick an I/O brick reaches is not given by any shipped page (the cabling draft's I/O chapter reads "Information to be provided"); the cable table that exists is headed "invalid information, needs updating", so its 24 U and length figures are unreliable.

Grade: established for rack numbering, contents and bay 20 (two independent figures); inferred for `101i20`; established as example-only for the cable assignment; unknown for real cabling. Source: 007-4311-002 printed pp. 79 to 81, 93 to 97 (Appendix C); 007-4240-002 pp. 14, 19 to 20, 112 to 113, 123, 132, 141, 222 (Figures 1-6, 1-9, 5-3, 6-2, 12-9); the System Cabling guide (a preliminary SGI draft, number printed `108-xxxx-PR2`) Figure 1-2 p. 1-6, Table 2-1 p. 2-19, p. 2-155.

## Software expectations

### What IRIX 6.5.30 and PROM 6.210 expect of an I-brick

`I` is the I-brick's L1 type letter in every table; the Origin 300 letters `4` and `A` convert to it. It gives module class `i` (`001iNN`), hardware-graph name `Ibrick`, PROM board type `0x71` and a PROM expected I/O-port speed of 400 MHz. Widget paths are `module/<C-brick module>/Ibrick/xtalk/<widget>`, under the host C-brick's identifier; the kernel also builds `module/<C-brick module>/Ibrick/L1` for the I-brick's L1 and links the node's `xtalk/0` to `module/<C-brick module>/Ibrick`. Widget 14 is bus 2 and widget 15 bus 1. For an `I` brick the XBridge attach sets an initial read-response buffer allocation of devices 1 to 6 on widget 15 and devices 1 to 2 (reset limit 2) on widget 14; this does not say which devices exist: the attach's slot scans run over a fixed 0 to 7 on the XBridge (0 to 3 on the PIC). After the PROM reads the letter with `0x0003`, KLCONFIG gets a type `0x42` record for the crossbar and a type `0x71` record for each XBridge head. The C-brick node registers the I-brick's rack and bay in the kernel's I/O brick list, used only to check L1 event sources. With no IEEE 1394 controller found the PROM prints `No 1394 Firewire found on BASEIO`, `io_config_spac FAIL diag_rc = 53` and `diag_io6confSpace_sanity: /hw/module/001c00/xtalk/15: FAILED` before a summary that still reads `ALL DIAGS PASSED` (observed on an emulator; the strings are the PROM's).

Grade: software expectation (shipped binaries); established paths (matched by real captures). Source: IRIX 6.5.30 IP35 kernel objects and PROM 6.210, by disassembly, symbol and relocation tables (an earlier note's own reading, not re-checked); public captures print `/hw/module/001c07/Ibrick/xtalk/14` and `/15` and `/hw/module/001c04/Ibrick/xtalk/14`.

## Public inventories

### Board, revision and public inventory facts

IBRICK board `030-1557-007`, revision `-A`, appears in a retained public Origin 3200 inventory (`hinv -mv`, posted 2010-06-18) and revision `-D` in an Origin 3400 inventory (`hinv -vm`, posted 2009-04-06). Both print one barcode at two `xtalk` vertices (`/xtalk/14`, `/xtalk/15`) under the host C-brick (`001c04` and `001c07`), the FC controller (QL2200A, 33 MHz PCI) at PCI slot 1, IOC3 at slot 4 with `ef0` at PCI 4, USB OHCI at slot 5, 1394 OHCI at slot 6 with a CD-ROM on SCSI controller 5, PROM 6.210 and Hub revision 2 at 200 MHz; four and eleven disks respectively. The software-visible PCI tree matches across revisions A and D; silicon, straps and L1 records are not shown to match. Each inventory prints its I-brick under one C module only, so each captured I-brick most likely had one working host cable (inferred); a dual-attached I-brick would plausibly show under both. Neither capture says whether the cable was on port A or B.

Grade: observed (published captures); not hardware-measured by us. Source: two retained public usenet inventory posts (2009-04-06 and 2010-06-18). Unknown: their message ids are not recorded here; would be settled by re-reading the retained captures.

## Source disagreements

- IO7 PCI device numbers. The sMDK diagnostic option tables (108-0264-003 Table 2-2 and 108-0264-004 Table 2-3, p. 2-6) label the IOC3 "slot 0", USB "slot 4" and 1394 "slot 5"; both public inventories, Linux and the online diagnostics (108-0286-005 and -007) say IOC3 4, USB 5, 1394 6. The same manual's IO8 table (p. 2-11) says IOC3 device 4 and USB device 5, matching the Origin 300 inventories. This page uses 4, 5 and 6. Unknown why the option table differs; would be settled by a configuration-space scan or an `io7bt` run on a real I-brick.
- The `io7bt` error example on 108-0264-004 p. 2-8 reports "Port 0x008" with failing address `0x9200000008220178`. By the IP35 small-window rule that is widget 8, offset `0x220178` (the IOC3 serial-A offset in a device-0 window), which does not match widgets `0xe` and `0xf`. Unknown (a lab or early configuration); would be settled by a scan on real hardware.
- Fibre Channel card slot. Figure 2-23 draws it in bus 1 slot 3; both inventories print PCI slot 1. Unknown whether the figure uses physical slots or is illustrative.
- Host ports C and D in the L1 index: 007-3938-001 Table 3-3 and 007-4240-002 Table B-3 list index 1 to 4 for an I/O brick (ports A to D); 007-4240-001 Table B-4, the earlier revision of the owner's guide, lists A and B only, so the four-port table is the later one; the text of every revision and the XBridge figures give A and B only. This page takes A and B; C and D are unknown (the four-port table may cover other I/O bricks).
- C-brick L1 indices: 007-3938-001 Table 3-2 and 007-4240-002 Table B-2 give "2 or 3" and "3 or 4"; 007-3938-001 p. 17 text says `:3` and `:4` but its own example shows `:2` and `:3`; 007-4240-001 and 007-4240-002 p. 106 say `:2` and `:3`. This page uses `:2` and `:3` (later text and example agree).
- 007-3938-006 (an Altix-oriented guide) lists index 1 = IIA, 2 = IIB, 5 = NIA, 10 = NIB and says only 0 has a valid meaning; it is cited here only for the id format, Table 3-1, `iia`/`iib` and the `config` example.
- Rack bay. An early draft cabling figure suggested the I-brick near unit 21 and the shipped configuration guide about unit 20; a later reading puts both at units 20 to 23, bay 20, which is established.
- The online diagnostics sample dated July 2000 was taken on an internal IP35 host running IRIX 6.5.9m; treat it as a documentation sample, not a retail I-brick capture, so it weakens (but does not remove) its use as second-source evidence for PCI devices 4 and 5 and widgets 14 and 15.
