# V-brick: enclosure, ports, midplane XBridge and host-side expectations

The Onyx 3000 V-brick as a system: what it holds, how it attaches to a host, how its bandwidth is quoted, and what the IP35 PROM 6.210 and IRIX 6.5.30 expect of it. Its L1 controller identity is in [vbrick-l1.md](vbrick-l1.md); the type-letter folding is in [../../software/firmware/l1/personalities.md](../../software/firmware/l1/personalities.md); the X-brick-family topology is in [../../software/firmware/ix-px-brick-topology.md](../../software/firmware/ix-px-brick-topology.md). Nothing here is measured on a V-brick: no V-brick capture is held.

## Enclosure and ports

### What a V-brick is

A V-brick is the Onyx 3000 enclosure for VPro (Odyssey) graphics, sold as InfinitePerformance. It holds one or two pipes; each pipe is one V12 board, and each V12 takes two of the four board slots. A system holds up to eight pipes. The midplane carries one XBridge, "the interface between the V-brick's two ports and the V12 boards". The two external ports are labelled `XIO 11` and `XIO 10` on the rear panel and "Port A" and "Port B" in the block diagram, at 800 MB/s each. One port connects a C-brick; with one pipe fitted, the second port may connect another C-brick. The V-brick has its own L1 controller on its power board, which controls its voltage regulators and reads its ID PROMs, and it is powered from the power bay at 48 VDC. A system may use G-bricks or V-bricks, "but not both types of bricks in the same system". Each pipe needs a dedicated C-brick, so a graphics system needs at least as many C-bricks as pipes plus one for the system I-brick. The owner guide's V-brick figures all cable it to a C-brick.

Grade: established (published manuals). Source: *Onyx 3000 Series Graphics System Hardware Owner's Guide*, 007-4264-002, printed pp. 8, 10, 19, 20, 21, 52 to 56, 63, 128 to 129 (revision -001 predates the V-brick); SGI *Origin 3000 Series* data sheet 3399 (printed 10.08.2003), second page, for the pipe counts.

### Host interface board and port naming

The block diagram (Figure 2-14, 007-4264-002 printed p. 54) draws a "host interface board" between the two external ports and the XBridge, with a link in each direction for each port. Its function is unknown (a passive connector board, a retimer or a link converter). The system diagram (Figure 1-7, printed p. 20) draws each V-brick XIO connector straight into the XBridge. The two links from the board are inferred to land on the XBridge's Crosstown2 ports A and B (the only ports the chip documents for host cabling); the diagram names no XBridge port. The N-brick is a same-chip precedent: each N-brick board carries one XBridge whose two cable ports are A and B, with ports 8, 9, C, D, E and F logically disconnected (N-brick Overview, revision 10/24/01, printed p. 3). Therefore the rear labels `XIO 10` and `XIO 11` and the XBridge port numbers must be kept as separate facts. The XBridge's Crosstown2 ports are A (10) and B (11); ports 8, 9, C and D are its Crosstalk ports (Origin 3000 System Architecture 108-0240-002 printed pp. 2-26 to 2-27).

Grade: established as drawn; inferred for A/B; unknown for the board's function. Source: As named.

### The midplane XBridge, its slot links and mode

Figure 2-14 draws one bidirectional link from the XBridge to each of slots 1 to 4, with slots 1 and 2 joined as "two slots for one V12 board" and slots 3 and 4 likewise. No PCI device appears in the diagram. The four slot links are inferred to be the XBridge's four Crosstalk ports (8, 9, C and D), one per slot; the chip has no other port that carries Crosstalk to a board, so its PCI ports E and F would be unused. Which Crosstalk port serves which slot, whether a two-slot V12 presents one XIO widget on one port or two, the fitted XBridge revision and the operating mode are unknown. The chip has an XBridge mode with an internal crossbar and a Super Bridge mode without one; XBridge mode is the natural reading (inferred): a shared crossbar is what lets the host reach several Crosstalk ports through one cable.

Grade: established for the single midplane XBridge and for the drawn slot links; inferred for ports 8, 9, C, D; unknown for revision and mode. Source: 007-4264-002 printed pp. 52, 54 (Figure 2-14); 108-0240-002 printed pp. 2-26 to 2-27.

## Host: C-brick and Cx-brick

### The Cx-brick as host

The Cx-brick Addendum (007-4572-001) lists InfinitePerformance graphics (the V-brick) among the products the Cx-brick is "compatible with" (printed p. 2). A Cx-brick has four external XIO connectors, described as Crosstown2 connectors for I/O and graphics bricks (printed pp. 5, 10). The rear panel labels them `XIO 2`, `XIO 1`, `XIO 3` and `XIO 0`; each belongs to its own IP53 node board and so has its own Bedrock (printed pp. 4, 5, 10). The port table gives 1.2 GB/s each direction for the XIO ports (printed p. 12). Between a node's Bedrock and an external connector the addendum places a router board and XIO jumper boards: each node board's XIO connector goes to the router board, whose two internal XIO connectors each feed a jumper board that carries two of the external connectors (printed pp. 5, 6); their effect on the link is unknown. The addendum's Onyx 3000 InfinitePerformance example has two Cx-bricks, three V-bricks, three Scalable Graphics Compositors and one I-brick in one rack (printed pp. 16, 17; Figure 7 is a rack elevation and draws no cables). Two Cx-bricks provide eight external connectors, enough for six pipe cables plus one for the I-brick; which Cx-brick connector serves which V-brick port, and what a Cx-brick counts as the "dedicated" unit for a pipe (node, connector or Bedrock), is unknown (inferred, per-connector).

Grade: established for the connector count, labels, router and jumper boards; inferred for the per-connector reading; unknown for cabling. Source: Cx-brick Addendum 007-4572-001 printed pp. 2, 4, 5, 6, 10, 12, 14, 16, 17.

### Pipes and cabling rules

One pipe: one V12 fills slots 1 and 2 or slots 3 and 4 (which pair is unknown); one C-brick cable is enough; the guide allows a second C-brick cable on the other port for more bandwidth, only where that C-brick is not already needed for a second pipe (007-4264-002 printed p. 56). Two pipes: each board needs its own dedicated C-brick; Figure 1-7 cables each V-brick's two ports to two different C-bricks. One port per pipe is inferred, and which port goes with which board is unknown. The guide calls the two pipes "independent" (printed p. 10); whether one pipe's host link can reset or starve the other through the shared XBridge is unknown. A C-brick running an XIO cable to a V-brick has nothing else on that connector (it has one external connector), so it carries no I-brick and no system disk (inferred); the system I-brick sits on a different C-brick (printed p. 19). The V-brick's L1 reaches the L2 through the C-brick and then the R-brick (printed p. 131); an L2 selects bricks by rack and slot or bay (printed p. 102). The architecture manual says a C-brick's L1 talks to an I/O brick's L1 over RS-422 signals in the Crosstown2 cable (108-0240-002 printed pp. 2-41, 2-47); applying this to the V-brick is an inference.

Grade: established for the printed rules; inferred where marked; unknown where marked. Source: As named.

Further printed details. The Onyx 3000 graphics guide (007-4264-002, printed p. 8) describes a direct C-brick connection to a V-brick and says a G-brick connects through an I-, X- or N-brick; its I-brick paragraph also lists a V-brick connection without stating the route. The C-brick's I/O interface is the Hub's port to the Crosstown2 cabling, and its documented peer is an I/O brick (108-0240-002 printed pp. 2-10 and 2-16); that manual describes only a G-brick graphics system and never a V-brick. Whether the G-brick and V-brick exclusion extends across racks or partitions is not stated, and whether the reason is software, firmware or cabling is unknown. The Origin 350 carries a V12 in the compute module's PCI riser (printed p. 120) and in the MPX expansion module (printed p. 138), behind the PIC (007-4566-001). Unknown: whether the V-brick's two bridge halves answer when no PCI bus is fitted; a widget-0 crossbar view through a cabled V-brick XBridge is inferred only from the Origin 300 observation, which is a different topology.

## Bandwidth

### Port bandwidth: the sources disagree and it is not settled

The owner guide gives 800 MB/s per V-brick port (printed p. 54, Figure 2-14); its page 8 rates the I-brick ports at 800 MB/s "in each direction". The architecture manual labels an XBridge's Crosstown2 ports 1200 MB/s (printed p. 2-27). The Cx-brick Addendum rates its XIO ports at 1.2 GB/s each direction (printed p. 12). The N-brick Overview calls the two cable ports of each N-brick XBridge "800-MB/s" ports and "400-MHz 16-bit differential XIO ports" (printed pp. 1, 3); 400 MHz times 16 bits is 6.4 Gbit/s, or 800 MB/s, and Figure 5 draws one link per direction per port, so the N-brick figure reads as per direction (inferred). The 2003 data sheet prints "Total I/O bandwidth" of 1.6 GB/s peak for an X-brick (3.2 GB/s "dual-ported") and 2.4 GB/s for an IX-brick or PX-brick (4.8 GB/s "dual-ported"), never saying per port or per direction; halving them does not give a clean split by brick side. Whether one cable runs at one rate, whether the two ends negotiate, or whether the labels count different things is unknown. An SGI engineer's public 2003 newsgroup post says an XBridge port can negotiate down for the older G-brick link and that not all Crosstown2 ports are electrically the same (opinion; message id `3E390BBB.4010606@brussels.sgi.com`, 2003-01-30). A V-brick link-status capture or a published Onyx 3000 channel table would settle it.

Grade: established for each printed number; unknown for the reconciliation. Source: As named; data sheet 3399; N-brick Overview printed pp. 1, 3.

## Widget positions

### Widget positions

The widget a V12 answers at differs by machine. A captured Tezro prints `/hw/module/001c01/IXbrick/xtalk/12`. For a V-brick no capture exists: one pipe is inferred at widget 8 or 12, a second at 9 or 13, from the shared X-brick chassis and midplane XBridge and the X-brick slot map (slot 1 widget 8, slot 2 widget 12, slot 3 widget 9, slot 4 widget 13; IRIX kernel table and public Linux `ml_iograph.c` at `e5945d7f9ad6`, lines 1369 to 1430). One V12 fills slots 1 and 2 (007-4653-001 printed p. 176). A real Onyx 3000 X-brick shows both PCI heads (widgets 14 and 15) with an `XBRICK` board record and no PCI devices, at `/hw/module/001c10/Xbrick/xtalk/11`, `/12`, `/14`, `/15`. If the XBridge acts as an ordinary crossbar a V12's widget number is the Crosstalk port it sits on (8, 9, C or D). The I-brick inventory shows the XBridge as two bridge halves at widgets 14 and 15 and no crossbar vertex. The V12's XIO identity is part `0xc013`, manufacturer `0x0023`.

Grade: observed (Tezro, X-brick captures); inferred for the V-brick candidates. Source: Tezro `hinv` capture posted 2018-12-29 (forum thread); Onyx 3000 `hinv -vm` capture posted 2008-12-05; 007-4653-001 p. 176; the public Linux file above.

## What the PROM and IRIX do with a V-brick

### PROM 6.210 behaviour on the crossbar and board records

The PROM walks a crossbar when widget 0 answers part `0xd000` (XBridge crossbar) and only when the crossbar's master link is the Hub's own port. It visits every link 8 to 15 whose link status says alive and present and records the widget by part number; a present-but-dead link gets a failed board of class `0x70` and a `Widget present, but link not alive!` warning. It writes a `0x42` crossbar board with a crossbar component, one class-`0x70` board per live XBridge head (`0x73` Xbrick for `X`, `0x78` CGbrick for `V`, `0x70` WEIRDIO for an unknown letter) and one class-`0x50`, type-`0x54` graphics board with a graphics component (widget and nasid) for each V12. The PROM does not require the heads. The head board's EEPROM is read as component 4 for `V` or `0` and component 1 for `X`. If the heads are absent, the PROM prints `Reading link e` and `f` failures and a crossbar set-up exception.

Grade: software expectation (shipped PROM). Source: PROM 6.210 local I/O discovery, crossbar walk and board record builders (disassembly; not re-read).

### IRIX 6.5.30 needs a head board for every crossbar widget

IRIX 6.5.30 requires, for each enumerated crossbar widget (the V12 included), a board record of the I/O-brick class (class `0x70`) on the node or its crossbar peer, and only live heads (or a dead link) give one. Without it the kernel stops in an early assertion while initialising the V-brick's crossbar widgets. The hardware-graph path is `module/<node module>/<name>/xtalk/<widget>` where the name comes from the brick's L1 letter: `X` gives `Xbrick`, `V` and `0` give `CGbrick`. A real X-brick of this chassis has `/hw/module/001c10/Xbrick/xtalk/{11,12,14,15}`.

Grade: software expectation; observed for the X-brick path. Source: kernel crossbar widget initialisation and naming (disassembly); capture of an Onyx 3000 X-brick.

### PROM link-speed expectation per letter

PROM 6.210 reads the port speed from the C-brick's own L1 with request `0x000a`: a first reply integer of 0 means 400 MHz and any other value 600 MHz. It expects 600 MHz for classes `#`, `%`, `=`, `P` and `V`, and 400 MHz for `I`, `N` and `X`, and prints a warning on a mismatch; boot continues. A 400 MHz answer also makes it set the Hub I/O interface's `i_d_avail_sel` field. The owner guide's 800 MB/s per V-brick port is 400 MHz on a 16-bit link, so the 600 MHz expectation belongs to the CG-family meaning of `V` (inferred). Also, the PROM's board type for `I` is `0x71` and it expects an I/O-port speed of 400 MHz (already in the I-brick page entry).

Grade: software expectation. Source: PROM I/O interface initialisation and the port-speed request. `request-code-names.md` has the request name (`L1P1_CMD_CODE_GENERAL_REQ_PORT_SPEEDS`); it does not have the PROM's reading of the integer.

### Widget ownership with two hosts

With two hosts on one crossbar the kernel's widget-ownership routine follows a per-letter map: under `V`, widgets 8, 9 and 12 to 15 all go to the first host; under `X`, widgets 8 and 9 go to one host and 12 and 13 to the other. Hardware behaviour is unknown. The kernel's I/O-brick module-id path packs both `V` and a folded `0` into module class `i`, and only an unfolded `0` goes to class `c`.

Grade: software expectation. Source: kernel widget-ownership routine and module-id packer.

### What the VPro driver does at attach

The VPro driver finds pipes from the PROM's `0x50`/`0x54` records, in module then slot order, matches the attaching widget by widget number and nasid, labels it from the V12's NIC at `+0x10dc` on a C-brick node, and sends no request to the V-brick's L1. Its only L1 request is `0x2007`, sent to the node's (the C-brick's) L1 while loading the DVI FPGA; a failure is logged and set-up continues. No routine read places the V12 on a particular widget.

Grade: software expectation. Source: Odyssey driver archive and graphics-pipe lookup (disassembly).

## Source disagreements

- Type letter: see [vbrick-l1.md](vbrick-l1.md); the firmware rules favour `X` over `V` (inferred). Unknown for a real V-brick; would be settled by a `brick` or `eeprom` listing from one.
- The Cx-brick addendum describes three V-bricks as "six pipes (three pipes, each of which has two VPro V12 boards)"; the owner's guide and the data sheet give one V12 per pipe and one or two pipes per V-brick. The counts agree on six pipes in three bricks, so the parenthetical is read as loose wording (inferred).
- A public 2003 newsgroup post calls the Origin 300 port the XBridge port rather than the "Xbow" of a C-brick; the architecture manual describes a Hub-side I/O interface for the C-brick's cable. Not reconciled; the manual is followed.
- Port bandwidth, 800 MB/s versus 1200 MB/s: see the bandwidth section. Unknown; would be settled by a V-brick link-status capture or a published Onyx 3000 channel table.
