# Origin 200 GIGAchannel (XBOX) expansion cabinet: identity, composition and how the IP27 PROM finds it

The cabinet that adds Crosstalk (XIO) and PCI slots to an Origin 200 CPU module pair, and how the IP27 boot PROM detects it and loads its I/O PROM. The cabinet's status word is on [../../devices/gigachannel_status/README.md](../../devices/gigachannel_status/README.md); the CPU board is described in [../l2/board-contract.md](../l2/board-contract.md) only for the controller side. Facts about the Bridge's external flash port (write-enable bit, header magic, per-segment checksums) and the Crossbow identification word belong to the Bridge and Crossbow chip pages.

Grades: photographs and public inventories are observations of other people's machines; the PROM readings are of IP27 PROM 6.156 (the payload shipped with IRIX 6.5.30) and 6.11 by disassembly, not repeated for this page. Where the text says established for code, the routine was read in full.

## Identity and physical layout

### Cabinet label values and what they print as

The cabinet's rear label prints two values: `XBOX-RM` and `DYP511`. Which field each fills is not settled. By comparison with the label on the companion CPU module (CMN A018), where the marketing code prints near the "Marketing Code:" line and the serial between that line and "Serial No:", `XBOX-RM` reads as the marketing code and `DYP511` as the serial (inferred; the print is offset on the photographed label).

Grade: Established that both strings are printed; inferred which field is which. Source: Photographs of an Origin 200 CPU-module pair and cabinet lot offered by an equipment retailer (title "Silicon Graphics Origin 200 Server CMN A018 Master and Slave, CMN A019 Expansion", retrieved 2026-08-30), images of the CMN A019 rear label and the CMN A018 labels.

### Physical layout of the cabinet as photographed

The cabinet chassis is labelled CMN A019; both CPU modules of the lot carry CMN A018. The rear of the CMN A019 chassis shows five XIO slots labelled 15, 14, 13, 12 and 11 from left to right; a Crosstown panel with two connectors labelled XIO A (upper) and XIO B (lower), each beside a pair of LEDs labelled RMT and LINK; and four PCI openings labelled 0 to 3. The backplane photograph shows three PCI connectors clearly (the fourth is out of view). The word "CRAYLINK" visible on the units is a plain paper site label of the same kind as the "UNITY", "SLAVE" and "IFMX4" labels on the two CPU modules, not an SGI port marking. A common earlier description (a four-XIO-slot, CrayLink-port chassis with a three-slot backplane, and a "CMN A019 slave" CPU module) is wrong.

Grade: Established (photographs). Source: Same photograph set as gap 1 (images of the A019 rear label, the rear of all three chassis, and the cabinet interior and PCI backplane). A `030-1275-004` shoehorn also appears in the lot.

### Part-number recognition of the cabinet board

The IP27 PROM classifies a board whose identity-record part number begins `030-1250-` or `030-1252-` as board type `0x26`, which public Linux names `KLTYPE_HAROLD` (class `KLCLASS_IO` is `0x20`, `KLTYPE_HAROLD` is `KLCLASS_IO | 0x6`) and which IRIX's inventory prints as `PCI_XIO`. The classifier compares nine-character prefixes and returns `0x26` on either match. The prefix `030-1264-` is in a separate string list in the same routine; what it classifies as was not traced.

Grade: Established. Source: IP27 PROM 6.156 (IRIX 6.5.30 payload above), classifier at image address `0x1fc41538`; public Linux `arch/mips/include/asm/sn/klconfig.h`.

### Two numberings for the cabinet's boards

The shipped IP27 header that comes with IRIX 6.5.30 names three part prefixes for the cabinet: `030-1250-` as its bridge part, `030-1251-` as its midplane and `030-1252-` as its Crosstown part (established that the header says this). Seller listings give `030-1252-001` as the "XBOX XTALK interface board", `030-1250-001` as the "XBOX PCI backplane" and, for the midplane, `030-1380-002` "PCA XBOX MIDPLANE O200"; a community part-number table lists both `030-1251-002` and `030-1380-002` as an Origin 200 XBOX midplane. The PROM classifier knows only 030-1250 and 030-1252, and gives both the same board type, so it does not separate a bridge part from a Crosstown part.

Unknown: what 030-1250 is (the header's "bridge" against the listings' "PCI backplane"), and whether 030-1251 and 030-1380-002 are the same midplane, two revisions of it, or different boards. No capture shows either midplane's board record, and no manual read prints either number. A parts catalogue with supersession data, or the number on a cabinet's midplane, would settle it.

Grade: Established for the header's names and the listings' text; unknown for the reconciliation. Source: IRIX 6.5.30 `sys/SN/SN0/klhwinit.h`; the sellers' parts pages and the community part-number table held in the Library.

## Composition and inventory

### Cabinet Bridge revision and inventory positions

The cabinet's Bridge reports widget revision 4 (Bridge revision D). PROM `hinv -v` prints the cabinet as `PCI_XIO IO Board, Module 1, Slot io7` with `ASIC BRIDGE Rev 4, (widget 8)`. On a one-module system the PROM inventory shows widget 8 as `io7` (the cabinet's Bridge), widget 9 as `io1` (the CPU module's own base I/O Bridge) and widget 11 as `io2` (the first cabinet XIO position). The upgrade guide's example that prints module 1's base I/O as `Slot MotherBoard` at widget 8 cannot hold beside a second widget-8 Bridge under one Crossbow (it matches the guide's loopback example line for line), so the real capture's positions stand. XIO positions `io2` to `io6` are widgets 11 to 15. Real two-module inventories show an InfiniteReality `kona` at `io6` and, on a one-module system, MSCSI at `io2` and `io4` with a MENET at `io3`.

Grade: Established (three independent inventories agree on widget 4 / rev D); the `io2` to `io6` equals widgets 11 to 15 mapping is inferred from the inventories (widgets 11, 12, 13 and 15 observed). Source: The Origin 200 GIGAchannel upgrade instructions (section pages 3-4 and 3-8; the document number is not known), a hobbyist wiki's *SGI Origin 200* page with two `hinv -vm` inventories, and a 2012 forum thread "Building an Onyx 200. Success" with a PROM `hinv -v` (widgets 8 `io7`, 9 `io1`, 11 `io2`) and a PROM 6.156 boot log.

### Slot numbers in the owner's guide against the chassis and IRIX

The owner's guide's block diagram draws the cabinet's five XIO slots as 11 to 15 on the Crossbow and its four PCI slots as 1 to 4 on the PCI backplane behind the cabinet Bridge, with two cables, each labelled A at one end and B at the other, between the module's Crosstown board and the cabinet's. The chassis labels the PCI openings 0 to 3, and the guide says IRIX numbers PCI slots from 0, so the diagram's PCI numbers run one above the chassis and the hardware graph (inferred: the diagram counts from 1; no capture pairs a slot with a Bridge device). The XIO slot labels 11 to 15 equal the widget numbers `io2` to `io6` take, which is why they are read as links B to F; the one-to-one pairing is not printed anywhere. Which of the two cables carries which Crosstalk link is not stated either (unknown).

Grade: Established that the diagram and text say this; inferred for the slot-to-widget and PCI-number readings; unknown for the cable-to-link pairing. Source: *Origin200 and Origin200 GIGAchannel Owner's Guide* 007-3708-002, Figure 1-5 (printed page 7) and printed page 135; upgrade instructions 108-0187-001 pages 3-4 and 3-8.

### Base I/O feed passes through the cabinet's Crossbow

On an Origin 200 with a cabinet, the CPU module's base I/O Bridge is reached through the cabinet's Crossbow rather than directly from the Hub (a forum participant's statement); the Crossbow joins the Hub, the CPU module's own base I/O Bridge, the cabinet Bridge on link 8 and the XIO positions. A one-module boot log from IP27 PROM 6.25 shows the IP29 board part number `030-1389-001`, the base I/O at `slot/io1`, and the XBOX form of the I/O PROM load message.

Grade: Established (boot log, part number and message); inferred (the link layout around the Crossbow, from one participant's statement). Source: 2012 forum thread "Building an Onyx 200. Success" (post by a later participant); 1999 Usenet post "Inst rbaud weirdness" (comp.sys.sgi.misc, 6 December 1999), a PROM 6.25 boot log.

## Cabling and a missing cabinet

### A GIGAchannel module will not boot without the cabinet or a loopback cable

An Origin 200 CPU module configured for a cabinet cannot boot without either the cabinet or a loopback cable on its two XIO cables (loopback mode). Both chassis must be powered off before XIO cables are removed. What the PROM prints and where it stops when neither is present is not established. The PROM 6.156 image contains the text `HubIO Link is down. Never came out of reset` (file offsets `0x60308`, `0x60330`, `0x6ccd8`, `0x70fe8`, `0x70ff8` and `0x710f8` in the decompressed IP27 payload, SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`) and is a plausible but unconfirmed candidate for the message in that state.

Grade: Established that the module cannot boot (manuals); unknown what the PROM prints; the string match is a candidate only (inferred). Source: *Origin200 Owner's Guide* (printed page 63 / PDF 89 for the boot requirement; printed pages 109 to 110 / PDF 135 to 136 for loopback and power-off), and the GIGAchannel upgrade instructions (section page 3-4). Document numbers are not known.

### The guide's loopback inventory

With the XIO A to XIO B loopback cable and no cabinet, the upgrade instructions' example PROM `hinv -m` lists one added board record on module 1, named `2G_MPLN`, part `030-1264-001`, revision B, beside the node's `MotherBoard` record, and its `hinv -v` prints `ASIC BRIDGE Rev 3, (widget 8)` for each module's base I/O. Real inventories print the same part number as `XBOX_EXT` revision C and the base I/O Bridge as revision 4 once a cabinet is fitted, so the guide's names and revisions are those of an example listing, not a measurement; the record is still the one board added, and the base I/O stays at `Slot MotherBoard` with widget 8, which fits there being no Crossbow in the path (inferred).

Grade: Established that the guide prints these lines; inferred that the name and revision differences are the example's, not a second board. Source: upgrade instructions 108-0187-001, printed pages 2-9 to 2-11 (loopback cabling and the two listings).

### IRIX 6.4 needs a patch before the hardware

SGI's notice for GIGAchannel upgrades (007-3907-001) says patch 3174, a 6.4 kernel rollup for IP27 and IP30 that SGI shipped on the *Origin200 GIGAchannel System Disk Patch Supplement* CD (part 812-0788-001, June 1998), is required on IRIX 6.4 and must be installed before the upgrade hardware (the XIO adapter board and connectors) is fitted; fitting the hardware first leaves the system unable to boot. Patch 2980 is incompatible with it and must be removed first. IRIX 6.5 and later need no patch for the upgrade. The patch's payload was not examined.

Grade: Established (first-party notice). Source: SGI 007-3907-001, "You Must Install Patch 3174 to Upgrade to a GIGAchannel Server" and the two sections after it; the patch's own release note (patchSG0003174-relnotes.txt on the 812-0788-001 CD) for the platform scope.

## PROM detection

### When the PROM looks for a cabinet

The whole cabinet path is gated on the 32-bit machine-type field at physical `0x1000_0090`, which is nonzero on a real Origin 200 (real cabinet boots print the XBOX load line, which only a nonzero value reaches). With the value zero, as on an Origin 2000, the cabinet path is not taken.

Grade: Established (code); the nonzero value on a real Origin 200 is inferred from the boot logs showing the XBOX line. Source: IP27 PROM 6.156 disassembly; real boot logs as in gap 4.

### How the PROM detects the cabinet, and the per-node variable it records

On every boot, early in the main sequence (call at `0x1fc527c0` to the routine at `0x1fc484c0`), the PROM walks the nodes of its partition. For each node it first clears a per-node variable named `XboxNasid`, then reads the 32-bit identification word of widget 0 through that node's Hub (Hub I/O space, widget 0, offset 4) under a bus-error guard. If the part field (bits 27:12) is `0x0000` or `0xd000`, the node has a cabinet. PROM 6.11 accepts `0x0000` only. `0x0000` is the Crossbow's part number; `0xd000` is the part number of the crossbar built into the XBridge ASIC (see [the status-word page](../../devices/gigachannel_status/README.md#the-word-and-how-it-is-reached)). If any node qualifies, the PROM writes `XboxNasid` equal to that node's number on every node of the partition; with two cabinets the last node found wins. No board identity record takes part in the decision. After a boot with a cabinet every node's PROM log holds `XboxNasid` equal to the attached node's number; after a boot without one it has been cleared. The PROM rewrites the variable on every boot. The variable lives in the PROM's per-node log (the kernel's `ip27log_xbox_nasid_*` routines place it there); the lookup routine was not traced to the flash sector, so the location is inferred.

Grade: Established for the detection logic and for what `0xd000` identifies; inferred for the variable's storage location. Source: IP27 PROM 6.156, routines: detection `0x1fc484c0`, per-node Crossbow tests `0x1fc50fc0` and `0x1fc3722c`, widget-identity read `0x1fc157fc`, `XboxNasid` get `0x1fc478d0`, set `0x1fc394bc`, clear `0x1fc39508`. IP27 PROM 6.11 (SHA-256 prefix `14e0d0a77b92`): the Crossbow test at `0x1fc49a40` accepts part `0x0000` only; its detection loop is near `0x1fc0e2f4`.

### Other uses of the Crossbow test, and a second machine-type-gated input

Ten other call sites in IP27 PROM 6.156 test whether a node's I/O is reached through a Crossbow. At `0x1fc410e4` the test is exactly "machine type zero, or a Crossbow at widget 0". The main-sequence test at `0x1fc51734` to `0x1fc5175c` has a second input: with machine type zero it also reads bit 0 of the 32-bit word at physical `0x1000_00a8`; when that bit is set, an Origin 2000 is sent down the same path (`0x1fc5338c`) as an Origin 200 without a cabinet. Otherwise an Origin 200 with a cabinet takes the Origin 2000's path (`0x1fc51764`). It is inferred that the latter is the Crossbow link walk and the former the direct-Bridge path. Neither path, the meaning of the `0x1000_00a8` bit, nor the other eight sites was read in detail.

Grade: Inferred (path identity); unknown (bit meaning, other sites). Source: IP27 PROM 6.156 disassembly.

## Loading the I/O PROM

### The two load messages and the loader flags

Once the console is found, the main sequence reads `XboxNasid`. If it holds a node number the PROM prints `Loading %s from XBOX Flashprom....` and calls the I/O PROM loader (image address `0x1fc47c9c`) with flags `5`. Otherwise it prints the plain `Loading %s ....` and, on an Origin 200, calls the loader with flags `4`. Flag bit 0 selects the external flash; bit 2 allows the fallback to the PROM's internal copy. With bit 0 clear the loader copies the reduced I/O PROM stored inside the PROM's own image, so a plain Origin 200 never reads its onboard Bridge's flash window. Flag `5` also comes from the Origin 2000 base I/O path (call at `0x1fc53654`), `4` from `0x1fc535d8`, and the XBOX path from `0x1fc53348`. The message selection spans `0x1fc532f4` to `0x1fc535dc`. A real cabinet boot prints the XBOX load line, `DONE`, the flash build's banner (build time `11:26:28`, against the internal copy's `built 11:05:48 AM Nov 18, 2003`) and ALL DIAGS PASSED.

Grade: Established for code; observed for the printed sequence on a real cabinet (from the logs). Source: IP27 PROM 6.156 disassembly as above; real boot logs (gap 4).

### The cabinet flash address the loader forms

With flag bit 0 set the loader reads `XboxNasid` again and forms the processor address
`address = (own << 32) | ((xbox << 32) + 0x9200_0000_08c0_0000)`,
where `xbox` is `XboxNasid` and `own` is the executing node's number read from the Hub network-interface status register (at `0x1fc5ac1c`), each sign-extended from 16 bits (forming at `0x1fc47ce8` to `0x1fc47d1c`). The constant selects widget 8, offset `0xc0_0000`: the external-flash window of the cabinet's Bridge on Crossbow link 8. When the two node numbers are equal, as with one module, the address is that node's widget 8 window. When they differ the OR merges two node numbers, so what a second module's node fetches on a two-module system is unknown. The only hard-coded link number found for the flash is widget 8.

Grade: Established for the formula; unknown for the two-module case. Source: IP27 PROM 6.156, loader `0x1fc47c9c` (ranges above).

### The same loader on an Origin 2000 base I/O card, and the shared probe path

When `XboxNasid` holds no node, the same loader with bit 0 set reads a widget number through the node's Hub (`0x1fc48118` to `0x1fc481d8`; inferred to be the base I/O entry in the node's configuration record) and forms `0x9200_0000_00c0_0000` plus that widget. Both address forms join one path at `0x1fc47d24`. That path sets the Bridge control register's flash write enable (bit 31 of the register at widget offset `0x24`; code at `0x1fc48080`), then probes the part (routine `0x1fc2ad8c` calling `0x1fc0a888`; probe call sites at `0x1fc480a0` and `0x1fc48224`), trying a second port setting if the first fails. The probe writes the AMD unlock sequence at word addresses `0x5555` and `0x2aaa`, reads manufacturer and device as halfwords at offsets 0 and 2, and marks three identities as sixteen-bit parts: AMD `0x01`/`0x22da`, ST `0x20`/`0xd7` and Fujitsu `0x04`/`0x22da`. Four more identities pass without that mark: `0x01` with `0xd5` or `0xad`, `0x20`/`0xf1`, and `0xad`/`0xd5`. The identity table is at `0x1fc0a918` to `0x1fc0a970`. No step depends on which path formed the address, and no size limit, window, byte-lane or strap difference separates the cabinet from a base I/O card. The image is then copied through the Bridge flash-port sequence (header magic, per-segment checksums; chip page).

Grade: Established. Source: IP27 PROM 6.156 as above.

### Fallback and error strings of the loader

A bus error in the flash window prints `Bus error trying to access BASEIO PROM at 0x...`. An unrecognised part, bad header magic or a bad segment checksum fails the same way. With flags `5` the loader then prints `Retrying using the IP27 PROM internal copy of BASEIO PROM` and loads the internal copy, so a cabinet whose flash is missing or blank still boots, with that message on the console. The internal copy's banner reads `BASEIO PROM Monitor SGI Version 6.156 built 11:05:48 AM Nov 18, 2003 (BE64)`.

Grade: Established (strings and code); the banner text is a firmware string. Source: IP27 PROM 6.156 strings and loader; PROM 6.156 payload SHA-256 as above.

## Source disagreements

- Which PROM accepts crossbar part `0xd000`. The status-word page says BASEIO PROM 6.156 accepts `0x0000` and `0xd000` and PROM 6.11 accepts `0x0000` only; the detection routines read here say the same for the IP27 PROM (6.156 accepts both, 6.11 `0x0000` only, test at `0x1fc49a40`). The BASEIO PROM of release 6.11 was scanned and holds neither the Crossbow part test nor the status read, so it reads no part (inferred: a scan cannot rule out an address built some other way). Tracing the 6.11 BASEIO PROM's `hinv` path would settle it.
- Crossbow link map. Link 8 for the cabinet Bridge is supported by the PROM address constant above; link 9 for the CPU module's base I/O Bridge and link A for the Hub are not evidenced in the retained text. Unknown; would be settled by a Crossbow link map or a real boot capture with `hinv -v` widget numbers.
