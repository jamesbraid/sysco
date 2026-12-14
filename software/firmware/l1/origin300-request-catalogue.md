# Origin 300 L1: the node-side request catalogue

What the Origin 300 (Fuel, Origin 300/350, Tezro) L1 serves to the node and how each consumer (the stock IP35 PROM 6.210, the IRIX 6.5.30 IP35 kernel, OpenBSD and the public Linux SN1 driver) uses it. Handler addresses and shapes are in [request-code-names.md](request-code-names.md) and [brick-request-handlers.md](brick-request-handlers.md); the frame layout is in [node-link-sn1-vs-sn2.md](node-link-sn1-vs-sn2.md) and [chunked-request-frames.md](chunked-request-frames.md); the router is in [router-receivers-and-b2b-errors.md](router-receivers-and-b2b-errors.md). Firmware facts are read from the L1 1.44.0 package 1 image unless a line says otherwise. Consumer rows are software expectations from disassembly of shipped binaries or from public drivers, not captures of hardware.

### Frame emitter versus consumers: which consumers tolerate repeated flags

A sender must put exactly one opening and one closing flag on each frame, no idle flags between frames, and never let one flag close a frame and open the next. The SN1 port's receiver tolerates repeated flags. OpenBSD waits for one flag and reads to the next, so a doubled flag ends an empty frame it rejects and its retry discards the real frame that follows. The out-of-tree MIPS console port returns to idle after every frame and ignores everything but a flag, so a doubled flag loses the next frame and a flag shared between two frames loses the second. The L1 itself tolerates all of these.

Grade: software expectation (public drivers). Source: OpenBSD `sys/arch/sgi/sgi/l1.c` lines 266-293, 525-526; Linux SN1 `arch/ia64/sn/io/l1.c` 1239-1242, 1327; the L1 side is covered on `node-link-receive-path.md`.

### Payload ceilings and subchannel allocation by consumer

Payload sent to the L1 is at most 127 bytes (the SN1 send-side clamp, the seven-bit binary length). Subchannels 0 to 3 are the per-processor consoles, 4 the system console, 16 to 31 for operating-system requests: OpenBSD uses 16 for everything, the SN1 port allocates 16 to 31 and its compiled-out listener would hold 31. A response returns on the request's subchannel.

Grade: software expectation. Source: Linux SN1 `l1.c`; OpenBSD `l1.c`; manual 007-3938-006 printed pp. 9-12.

### Response code word as each consumer reads it

OpenBSD decodes the whole 32-bit code and maps the named values to errors. The SN1 port keeps only the low byte of each reply word and tests for a negative result, so it never sees a negative code: minus 104 arrives as 152 and minus 1 as 255, both read as success with the output fields left as they were. The stock PROM and IRIX decode the whole word and fail a reply whose field count or tags differ from what they expect.

Grade: software expectation. Source: Linux SN1 `l1.c` lines 133-139, 2467-2471; OpenBSD `l1.c`.

### Request payload: zero-argument form and builders

After the header a request carries a four-byte big-endian destination, a two-byte code and, when there are arguments, a count byte and typed arguments (`0x00` plus four bytes integer, `0x01` plus text plus terminator, `0x80 | n` plus n bytes binary). The SN1 port omits the count byte on zero-argument requests; OpenBSD always includes it. The L1 accepts both: a frame of seven bytes (header, destination, code) is a zero-argument request, and the count byte is read only when the frame is at least eight bytes.

Grade: established for the L1 (read in full), software expectation for the consumers. Source: firmware request parser `0xffe35634` (partly in `node-link-sn1-vs-sn2.md` section 3, which lists the layout but not the consumers' differing forms).

### Request parser limits and unchecked fields

The argument count is not checked against the frame length: a count larger than the frame's contents makes the handler read stale bytes past the frame. Text arguments end at the first zero byte; binary arguments carry at most 127 bytes; the code is stored as argument zero, so at most 63 wire arguments are delivered and a frame declaring more is dropped without a reply. An integer handler given a text or binary argument takes the field's storage pointer as its value and answers no error. Only the display requests check the tag (minus 102). The receive frame is at most 256 unescaped payload bytes plus two check bytes; a 259th byte drops the frame.

Grade: established (partly: 256-byte cap and receive path are on `node-link-receive-path.md`; the 63-argument cap, pointer-as-value and stale-read are not found). Source: firmware `request_frame_parse`, 1.44.0 package 1.

### Task registry of the Origin 300 L1 (who answers what)

Task 2 queue, system-management-port command relay (one text argument, replies text). Task 3 queue, command interpreter (code not examined, one text argument). Task 5 queue, Bedrock console: the request is re-sent to the processor as a console-input frame. Task 6 routine in link context, general requests. Task 14 routine, configuration exchange between L1s (responses dispatched on codes 0 to 15). Task 15 queue, JTAG scan. Task 16 queue, flash programming codes `0x0072` to `0x0074` (first argument at most 4 for `0x0072`). Task 18 routine, loopback: echoes up to three arguments and the code. Task 19 queue, power-bay flash codes `0x0092` to `0x0094`, exactly one argument. Task 21 queue shared with task 5, chunked output. Tasks 1, 4, 7 to 13, 17, 20 and 22 to 24 have no request handler (silent drop, with a log line); 0 and 25 to 31 are invalid. Task 4 is the environmental monitor: it registers no request handler and is the source of environmental events. Task 1 (peer router) has no local handler. A full handler queue drops the request silently." Unknown codes on task 16 log `Flash task received unknown request <n>` and on task 19 `PBay flash task received unknown request <n>`.

Grade: established for registration, inferred for task 14/18 shapes. Source: firmware dispatch tables 1.44.0 package 1 (partly in `functions.tsv` and `protocols.tsv`).

### Reply codes of the general task, with conditions

0 success; minus 1 router/chunk error (see the router error reply layout); minus 100 too few arguments (extra accepted) and also `0x2002` to `0x2004` when the hook is absent; minus 101 unknown code on task 6 (no fields); minus 102 display argument not text; minus 104 data not available (EEPROM component absent or index at or beyond the record count, record of the wrong kind, brick serial absent, empty system serial, empty inventory); minus 105 out of range (EEPROM area above 4, offset at or past the area; `0x1009` selector above 2); minus 106 an action failed, with one integer, the internal status; minus 107 the requested EEPROM area was flagged invalid when the L1 read the device; minus 108 not supported on this brick type (`0x2007`, `0x2008` on an Origin 300) or no processors (`0x0010`). Minus 103 is never sent. Local delivery failures (unknown task, unregistered task, full queue) produce no reply. Every dispatched request is answered: the dispatcher initialises the reply list with code 0, so an action handler that adds nothing answers 0 with no fields.

Grade: established. Source: firmware 1.44.0 package 1.

### Reply serializer limit and the count quirk

The response and event serializers accept a field when its offset (counting the header byte, not the field's tag byte) plus its length is below 128. A trailing integer therefore keeps the payload at 127 bytes or fewer; the largest binary field is 116 bytes and the frame then carries 128 payload bytes including the header. A field that does not fit is dropped together with every later field, but the count byte still counts the first dropped field, so a 117-byte EEPROM chunk answers count 2 with only an integer. `0x0006` never answers minus 105 for size.

Grade: established (partly on `node-link-sn1-vs-sn2.md` section 2 maximum payload row; the "never minus 105" and the 116-byte EEPROM consequence are not stated). Source: firmware serializer `0xffe35c08` (read twice).

### General-task table, consumer column (who sends each code)

`0x0001` read by the stock PROM once on the master CPU after `0x100a`, into its flags word (value `0x10d` gives the verbose transcript); `0x0002` none (SN1 port has the function); `0x0003` SN1 port at every node and PCI attach, the stock PROM before `0x000e` and on `0x4ffff006` for its link-good line, IRIX at every controller-context initialisation, per node hwgraph path, per I/O bridge attach and per crosstalk widget (widgets 14 and 15 on an Origin 300 use the local address); `0x0004` stock PROM as primary node identity when the `OverrideNIC` variable is absent; `0x0005` stock PROM once (checks against 1.12.5), IRIX per module and I/O widget and once per R14000 node for a 1.3.20 check; `0x0006` OpenBSD for each SPD record (size probe then 64-byte chunks) and the Ethernet address, SN1 port for chassis/board areas, stock PROM in 64-byte chunks from offset 0 with no size probe, IRIX component 0 (chassis then board area) and component 1 until the remaining count is 0; `0x0008` stock PROM during local I/O discovery, IRIX on demand from its system-id call; `0x0009` stock PROM partition check, IRIX only when it believes the system is partitioned; `0x000a` stock PROM after its link-good check (first integer 0 selects 400); `0x000b` stock PROM partition check (nonzero starts a bulk transfer toward an L2); `0x000c` stock PROM once from its crossbar arbitration routine before the banner on `0x4ffff006`, only when the crosstalk widget-0 part number is `0xd000` or `0xd100`, the brick class is 0 with board word other than `0x4` or `0x8`, and the I/O brick is not an N-brick, so never on an Origin 300 and not behind an XBridge; `0x000d`, `0x000f`, `0x0010`, `0x0011`, `0x1001`, `0x1008`, `0x4000`, `0x4002`: neither the PROM nor IRIX; `0x1002`, `0x1003`: SN1 port has the function, no caller; `0x1004`, `0x1005`: OpenBSD writes the twelve space-padded characters "OpenBSD/sgi " at every node attach, the PROM only on failure paths (`Mem Cfg Err`, `Prom Cpy Err`, `Scache Err`), IRIX never on an Origin 300; `0x1006` stock PROM after a nonzero `0x000b` and from a third handler at `0x1fc1adec`; `0x1007` IRIX once with subchannel 23 at its console driver attach; `0x1009` stock PROM in pairs around stage changes and on error paths, IRIX only on IP34 and letter-`9` boards; `0x100a` stock PROM once on the master CPU after brick classification; `0x100b` neither; `0x100c` stock PROM as its first request (stage 20, each CPU on its own subchannel) and at diagnostic-monitor entry (stage 70), IRIX with states 30, 10, 50, 80 and 90; `0x2001` IRIX at every restart or reboot when its panic-reboot setting is 2; `0x2005` IRIX at halt after an L1 power-off event; `0x2006` stock PROM on failure paths (secondary-cache test, a PLL workaround) and from its diagnostic monitor, never IRIX, printing `ERROR: power cycle requst failed[%d], old L1 version ?` if it keeps running; `0x2007`, `0x2008` IRIX's Odyssey graphics driver, not on an Origin 300.

Grade: software expectation (consumer readings); the sysco pages `brick-request-handlers*.md`, `request-code-names.md` give shapes only. Source: stock IP35 PROM 6.210 payload and IRIX 6.5.30 IP35 kernel objects, from an earlier reading (stage numbers are the PROM's own).

### `0x0003` brick-type character and its substitutions

`0x0003` returns rack shifted left 6 or-ed with bay, then the stored brick-type character verbatim: `0x34` (`4`) when the type is set to `ip45`, `0x43` (`C`) for `ip35`, `0x33` (`3`) for `ip37`. Two products substitute: a type `8` module reports `7` under one identity byte, and a type `=` module reports `#` when its per-position settings value is zero. The stock PROM maps `4`, `A`, `6`, `7`, `8`, `9`, `Q` and `0` to `C` for its module identity, so `4` and `C` both give `001c01`; IRIX derives `001c01` from `4` by the same table and names the I/O side 'Ibrick' from the raw letter, so a stored `C` would produce 'Cbrick' device paths that no real Origin 300 has. The PROM takes bay from the first integer's low six bits and rack from the next ten.

Grade: established for the handler and name-to-character map, software expectation for the consumer mappings. Source: firmware handler `0xffe11ffc`; PROM/IRIX readings; `brick` on an Origin 300 prints `C (IP45)` (007-4498-002 printed p. 179).

### `0x0006` EEPROM read: area, order of errors, component table

Areas: 0 the eight-byte common header, 1 chassis, 2 board, 3 internal use (board records only), 4 SPD (memory-module records only). Arguments are four integers: component index, area, byte offset, byte length; fewer than four answer minus 100, extra are accepted. Reply: 0, then an integer holding the bytes of the area left after this chunk, then (only when the length is nonzero) one binary field of the smaller of length and (area size minus offset) bytes. Error order: absent check first (component index at or beyond the six-entry record count, or its EEPROM read failed, or the record kind does not fit the area) answers minus 104, then area above 4 or offset at or past the area size answers minus 105, then an area flagged invalid when the L1 read the EEPROM answers minus 107 (board and chassis areas included). The component index is the record index unchanged (an identity mapper the general task installs when the board installs none). On an Origin 300 the six records are: 0 node board, 1 IO-8 board, 2 memory module 0, 3 memory module 2, 4 memory module 1, 5 memory module 3; indexes 6 and above answer minus 104 because the presence check runs first. Consumers read 64-byte chunks until the integer is 0; IRIX's IP45 arm computes components 2, 4, 3 and 5 for memory modules 0 to 3.

Grade: established (the record table is on `mbus.md`; the error order, area meanings and identity mapper are partly in `brick-request-handlers-detail.md`; the consumer chunk sizes and IRIX component arithmetic are not). Source: firmware board module registration and handler `0xffe12526`, package 1.

### `0x000e`: reply value and source-field decoding

`0x000e` takes no argument, reads none, has no failure path and changes no state. It replies 0 and one integer: the position part of the seven-bit field in bits 11:5 of the request's source address. For the Origin 300 brick class the position is address bits 11:10 and the subchannel bits 9:5 (positions 0 to 3); two later multi-node brick classes (type characters `6` and `@`) divide the field by 24 or by 20 instead, so their subchannel ranges are 0 to 23 and 0 to 19. On a standalone Origin 300 the value is 0 because the settings record starts at zero and no writer sets position bits. `0x1002` rewrites that stored byte as (current field and `0x60`) or-ed with its integer argument (argument not masked, so 32 or more lands in the position bits) and then recomputes the port address from the low seven bits. The byte lives in a 128-byte settings record in on-chip RAM, checksummed with a backup copy, reinitialised to zeros when both copies fail their checksums or a restart flag is set.

Grade: established (handler), inferred (value 0 on an Origin 300 and survival across restart). Source: firmware reading; 007-3938-006 printed p. 10 (console subchannels per node).

### `0x1009`, `0x100a`, `0x100b`, `0x100c`: arguments and effects

`0x1009` takes two integers, value then selector (low four bits 0, 1 or 2; bits 7:4 an extra parameter for selector 2); a selector above 2 answers minus 105; it performs one of three panel actions. `0x100a` disables L1-to-processor events and clears the persisted subchannel, replying 0 with no fields. `0x100b` takes exactly three integers (major, minor, patch-release), stores the value per port, writes `N<port>: PROM <major>.<minor> (PR <patch>)` to the log (major and minor in hexadecimal) and, if the event subchannel is on this port, clears it as `0x100a`. `0x100c` takes exactly two integers (value in the low byte, processor number) and writes the per-processor entry indexed by port times 4 plus processor.

Grade: established for shape. Source: firmware 1.44.0 package 1 handlers `0xffe13060`, `0xffe131b2`, `0xffe131bc`, `0xffe132ca`.

### `0x1004` and `0x1005`: display text effects

Both codes take one text argument and write the same line, display line 2, the software line; line 1 keeps the brick identity. Non-printable bytes become `?`, short text is space-padded to the line width and up to 72 characters are kept for the scrolling display path. A non-text argument answers minus 102 and a missing argument minus 100; the reply is 0 with no fields (established, 1.44.0 package 1 handlers). The PROM's display helper writes the first 12 characters of a message, so `0x1005` is its second display line; IRIX issues the same pair only on boards whose type probe returned code 3 (letter `9`), where it refuses strings over 12 characters before sending.

### `0x1007` persistence rule

`0x1007` with one integer stores position times 32 plus the argument as the event-subchannel field and persists the subchannel (five bits; the position bits are not stored); reply 0 with no fields; fewer than one argument answers minus 100. At L1 start the field is 'none' (minus 1); a stored value is restored only if it is 4 or more, under a start-time condition not identified, so subchannels 0 to 3 do not survive a restart. While the field is none no event is sent. The `syscom` (`junkbus`) command prints `system event subchannel <n>` (n includes the position bits) or `system events are disabled`.

Grade: established for the branches, unknown for the start condition. Source: firmware 1.44.0 package 1.

### `0x2001`, `0x2005`, `0x2006` effects and log lines

`0x2000` is not recognised (minus 101 unless a board hook is installed; no installer exists). `0x2001` performs the `reset` command's action, logs `reset (OS)` (reason code 3 prints as `OS`) and replies 0 with no fields, a reply the reset may cut off; failure answers minus 106 and an integer. `0x2005` performs `power down` and logs `power down (OS)`. `0x2006` is power down then power up, both with reason code 3 (`power down (OS)` then the power-up line). The last-event reason names are 1 COMMAND, 2 PANEL, 3 OS, 4 ENVIRONMENTAL, 5 DON'T CARE. `0x4002` logs `L1REQ_REBOOT requested...` and restarts the controller; it sends its fieldless reply only if the restart routine returns.

Grade: established for dispatch and strings, inferred for `0x4002` return. Source: firmware 1.44.0 package 1.

### `0x2002`-`0x2004` PCI slot operations: arguments and reply

Two integers, low bytes used: bus and slot (`0xff` means all). On successful hook completion no reply is sent. Absent hook answers minus 100; failure minus 106 and an integer. Which of the three is up, down or reset is not established; the three hooks are installed by the PCI-expander module at start and whether that runs on an IP45 was not traced.

Grade: established for shape. Source: firmware `0xffe1336c`, `0xffe13406`, `0xffe134bc`.

### `0x2007`/`0x2008` expander read/write

`0x2007` takes no argument and returns 0 and an integer (a byte masked with `0xf8`); `0x2008` takes exactly two integers, value byte and mask (bits 7:4). Both answer minus 108 on brick types other than the router and I/O types, so an Origin 300 answers minus 108. Sender: IRIX's Odyssey graphics driver.

Grade: established. Source: firmware `0xffe135de`, `0xffe136bc`.

### `0x4000` inventory record text

`0x4000` takes no argument and replies 0 plus one text field per inventory record: comma-separated fields starting with the record index and one of `IPMI,...`, `JEDEC,...`, `PIROM,...` with states `OKAY`, `DISABLED`, `NOT_PRESENT`, `ERROR,<text>`, or `UNKNOWN`; empty inventory answers minus 104.

Grade: established for shape. Source: firmware `0xffe137e8`.

### Origin 300 `l1cmd` guest request bytes

IRIX 6.5.30 `l1cmd brick`, `l1cmd serial all` and `l1cmd version` on an Origin 300 send deframed packets of channel `0x10`, four zero bytes, chunk code `0x3001`, one inner fragment, destination `0x0ffff003`, source `0x2ffff000`, two descriptors and the NUL-terminated command ending in a space. The inner fragment lengths are `0x2b` (`brick `), `0x30` (`serial all `) and `0x2d` (`version `). Requests: `brick`: `1000000000300101002b002b0200008100000ffff0032ffff0000200000000000000000000000a01000700000034627269636b2000`; `serial all`: `1000000000300101003000300200008100000ffff0032ffff0000200000000000000000000000a01000c0000003473657269616c20616c6c2000`; `version`: `1000000000300101002d002d0200008100000ffff0032ffff0000200000000000000000000000a0100090000003476657273696f6e2000`.

Grade: software expectation. Source: the request bytes IRIX 6.5.30 `l1cmd` builds, taken from a guest-side trace; these are guest software requests, not controller captures.

### Origin 3000 request consumers (C-brick L1 and attached I/O brick relay)

Row-by-row facts not elsewhere: `0x0001` read once per boot by the PROM on the master CPU (error leaves flags zero); early `0x0003` once per node on IP35 boards (skipped on `0x4`, `0x8`, `0xc`), a failure logs a warning with node and status and leaves class 0; `0x0004` used by the PROM when the Hub's own identity chip fails and by the diagnostic monitor; a code -104 reply makes the PROM print `no BaseIO, using random value` on a brick with no base I/O; `0x0005`: PROM version warning below 1.12.5, reboot rule, ioctl EIO as in the operator-tools entry of the IRIX client page; PIMM and DIMM EEPROM as in the DIMM numbering entry of the mbus public hardware page; `0x000a` is sent by the PROM I/O interface set-up on every C-brick: first integer 0 means a 400 MHz link, else 600; the PROM folds the I/O brick letter first (`&` to `N`, `0` to `V`, `4` and `A` to `I`, `7 8 9 Q` to `=`, `E` to `#`, `Y` to `X`); folded `I N X` expect 400 and folded `# % = P V` expect 600; any other folded letter prints `Unexpected I/O brick type: 0x%x. Raw io moduleid= 0x%x`; a mismatch prints a warning ending `Found link to I/O module %M set to %dMhz. Expected %dMhz`; the comparison is skipped on an `0x8` board; a 400 answer sets bits 27:26 (`i_d_avail_sel`) of the node's II register `IIO_ILCSR` to 3. `0x100a`/`0x100c` replies not needed; `0x1007` event subchannel; the boot thread's three `0x1009` and two display writes are guarded by a board word `0x4` or class 3 (not sent on a healthy C-brick boot). Relay of attached-I/O requests by a C-brick's L1: `0x0003` (I/O brick's own rack, bay and letter; the kernel's brick naming of the IRIX client page; `#` is treated as `=` when the node has base I/O; the XBridge attach accepts only upper-case `# % & 0 4 7 8 = A I N P Q X Y` and prints `%s: Unknown bricktype: 0x%x` for any other and `%s: bricktype was unknown by L1 (ret val = 0x%x)` on an error); `0x0006` code `0x400` for the logic-board record and the Ethernet field; `0x0008` goes to the attached L1 on a C-brick. `0x000c`: the PROM enters crossbar arbitration only when the widget at the node's crosstalk widget-0 window reports part number `0xd000` or `0xd100` (XXBow, PXBow; OpenBSD `xbowdevs`); an XBridge (`0xd002`), Bridge or PIC at widget 0 never reaches it; inside it, only on a class-0 brick whose board word is not `0x4` or `0x8` and whose I/O brick is not an N-brick; it sends to `0x4ffff006`; reply four pairs, `&` read as `N` and `6` as `C`; only the first two module ids' class decides whether crossbar port `0xa` or `0xb` is master; failure prints a line ending `failed. rv= %d` and abandons arbitration; a PCI-expansion board prints its own master line then continues; IRIX never sends it. Router L1 reach: the kernel does not reach a router L1 through a C-brick; a controller context made for a router programs a 16550 inside the router chip by NUMAlink vector reads and writes at router register offsets `0x240` to `0x268`, eight bytes apart in the Hub UART's register order, 57,600 baud, and sends `0x0003`, `0x000e`, `0x0004` (router identity) and `0x0006` code `0x200` (board label); an event from an unknown router is verified by `0x0003` at the concrete address and kept only for `R`; a router with no record at component 1 makes the PROM print `Error on EEPROM vector read (vec=0x0)`."

Grade: software expectation. Source: kernel, PROM 6.210, `pcibr.o`, `rad_dd.o`, `l1cmd`, `numastatd`, `flashsc`; Linux v2.5.40 `hubio.h` lines 86 and 1155.

### Query routing for C-brick and I-brick

Destination types: 0 L1, 1 L2, 2 L3, 3 attached C-brick, 4 attached I/O brick, with rack, bay and task fields (Linux `ksys/l1.h` 24 to 28; OpenBSD `l1.h` 26 to 30). On a C-brick, type 4 reaches the I-brick L1 when an I-brick is cabled; with none cabled the request gets the router error reply. Whether a type-4 request reaches the I-brick unchanged or the C-brick rewrites it is unknown. An I-brick's `0x0009` reports the partition of its attached C-brick (it acquires it; what it reads over the link is unknown). `0x000c` returns four pairs for ports 1 to 4 and `0x000d` two pairs for ports 5 and 10, each a rack-and-bay integer and a type character.

Grade: established (layout); inferred (reach). Source: as stated.

### Request-code conflict: public header versus firmware for 0x2000 and 0x2001

The public SN1 header (Linux v2.6.0 `ksys/l1.h` lines 79 to 82) names `0x2000` as 'request a full system reset' and `0x2001` as 'power up pci slot or bus'; the L1 1.44.0 firmware serves `0x2001` as the `reset` command's action and sends `0x2000` down its unknown-request path (minus 101 unless a board hook is installed). Codes `0x2005` and `0x2006` are named by no public header. IRIX 6.5.30 sends `0x2001` for reset (see G30).

Grade: established for the firmware; unknown for what a Cx-brick L1 serves. Source: header lines; firmware reading.

### Guest-side symptoms of refused `0x000a` and `0x0005`

No L1 reply carries minus 112: the firmware's codes are 0, minus 1, and minus 100 to minus 108 except minus 103, which it never sends. IRIX makes minus 112 itself: its link-speed and firmware-revision readers test the parser result for negative and return minus 112 in place of the code (about two dozen other request wrappers in the same object do the same). The link-speed reader returns 400 for a first integer of 0 and 600 for any other. The PROM prints the reader's result as the speed, so a refused or malformed reply prints `WARNING. Found link to I/O module 001i16 set to -112Mhz. Expected 400Mhz` (module id example); the kernel prints `ALERT: Unable to obtain version of L1 firmware on brick 001cNN, errno = -112.` once per node board; `numastatd` prints its version request name and `I/O error`. The symptom does not show which negative code the L1 sent. A Cx-brick L1's answer to `0x000a` is inferred: code 0, two integers, first 0 (400 MHz) for the attached I-brick (the PROM expects 400 for I-brick letters); the firmware's compute letters, including both Cx candidates `C` and `6`, take the first integer from the requesting port's link state or a forced setting.

Grade: software expectation (the -112 construction); inferred (Cx reply). Source: IRIX 6.5.30 kernel objects; PROM 6.210;.

### L1 packet tolerance and `l1dbg promreq` log line

`l1dbg promreq on` followed by a local `0x0003` makes `log` show `L1REQ: 00041205 - 0003` for rack 1, bay 1 (source word `0x00041205` includes the subchannel field); a command-interpreter request adds no line. A request to task 5 with the node powered off answers a minus-1 reply carrying `WARNING: power on 001c01 appears off!` (rack 1, bay 1). A local request to task 5 with one integer argument `0x41` produces a two-byte request-type frame on the data register, header `0x00` (subchannel 0 from the destination's bits 9:5) then `0x41`, and no reply; a request to task 5 with no argument echoes whatever byte the stale field holds; a request to task 15 is served; requests to tasks 0, 1, 4 and 25 and above get no reply.

Grade: established (firmware). Source: 1.44.0 firmware reading as in the protocol-parity text.

