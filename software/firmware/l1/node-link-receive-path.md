# L1 1.44.0 C-brick: the node-link receive path and why a frame is rejected

What the C-brick L1 (package 0, `Base 1MB`, 1.44.0 of the IRIX 6.5.30 `l1.bin`) accepts on its node link (software port 6, channel 3 of the quad UART, 8N1 at 57,600 baud nominal, client class 3), how it checks a frame, what each logged PPP error means and which byte errors give which length pattern. Written for a launch that logs `SCC 0 PPP error (len=9..113): PPP:bad FCS (checksum)` 25 times and `short read/frame` once. Ratings follow [AGENTS.md](../../../AGENTS.md): established, observed, software expectation, inferred, approximation, unknown. Codes on this page: **E** established, **I** inferred, **U** unknown. The framing constants for the peer and node links are also in [rs422-router.md](rs422-router.md) and [node-link-sn1-vs-sn2.md](node-link-sn1-vs-sn2.md); this note adds the receive state machine, which those do not give.

## Short answers

- **What is the node-to-L1 link protocol?** UART port 6 (channel 3 of the quad UART), 8N1 at 57,600 baud nominal. Frames are delimited by `0x7e`, with `0x7d` escaping (next byte xor `0x20`); the first byte after the flag is the L1 link header (class in bits 7:5, index in bits 4:0); a 16-bit check follows the body. Established; section 1.
- **How does the L1 validate the check?** CRC-16 in the PPP form: reflected polynomial `0x8408`, initial value `0xffff`, no byte swap, covering every unescaped byte between the flags including the header and the two check bytes; the sender sends the complement, low byte first, and the receiver accepts when the running value ends at `0xf0b8`. Length limits: at least 3 bytes between the flags, at most 256 body bytes plus the 2 check bytes. Established.
- **Which side sends first, and what is the first PROM request?** The node sends first; the L1 sends nothing unsolicited after the node is released. The PROM asks `0x0001` (debug switches), `0x0003` (rack, bay, type) and the others listed in section 4; their order is a PROM property. Replies are plain frames of the same format, the L1 never resends, and a node that gets no reply waits. Established for the L1 side; the PROM's own timeout is not in the L1 image.

## 1. The frame the L1 accepts (E)

The receiver is the read engine at `0xffe628e4` to `0xffe62d92` (check helper `0xffe6252c`, error reporter `0xffe62604`; the frame sender is `0xffe626fc`), set up for the node link at `0xffe346ce` to `0xffe34706` by `0xffe62678` with a 256-byte receive buffer, a 256-byte transmit buffer, both optional escape flags zero, no buffer offset and no growth.

- **Flag.** `0x7e` delimits frames. A frame is the bytes between two flags. Consecutive flags (empty frames) are ignored without an error. There is no address byte, no control byte and no protocol field: the first byte after the flag is the L1 link header (class in bits 7:5, index in bits 4:0, see [node-link-sn1-vs-sn2.md](node-link-sn1-vs-sn2.md) section 3). A real-PPP `ff 03` prefix would be passed on as data and fail later, not at the check below.
- **Escape.** `0x7d` marks the next byte, which is exclusive-ored with `0x20` (`0xffe62b9e` to `0xffe62ba8`). Any byte can follow, the receiver does not test which. Nothing else is special on the node link: `0x0d` is data because the context flag at `+0x24` is zero (with it set, `0x0d` is rejected as a control character, error -1704), and `0x11`/`0x13` are data (the transmit flag at `+0x20` is zero and the receiver has no test for them).
- **FCS.** FCS-16 as in PPP: table-driven (table at `0xffe62d94`), reflected polynomial `0x8408`, initial value `0xffff`, no byte swapping of the data. It covers **every unescaped byte between the flags, including the header byte, up to and including the two FCS bytes**. The sender transmits the complement of the running value, low byte first. The receiver runs the same routine over the body and the last two bytes and compares the result with the constant `0xf0b8` (`0xffe62ab4`); it does not recompute and compare the two bytes separately. E.
- **Length limits.** The receive buffer is 256 bytes (the size passed at set-up). A frame needs at least 3 unescaped bytes between the flags. A longer frame than the buffer plus two bytes held back for the FCS ends in an overflow error and the rest of it is discarded up to the next flag. So the largest accepted frame is 258 bytes including the FCS (256 body). E for the rule, I that the capacity is the set-up size.

## 2. What each error is (E)

The reporter passes the code, the frame buffer, the **byte count excluding the two FCS bytes** and the running totals to the node link's callback (`0xffe3606c`), which prints `SCC %d PPP error (len=%d): %s` with that count. The codes are -1700 and up, in the order of the string table at `0xffe5c600`:

| Code | Printed text | Raised when |
|---:|---|---|
| -1700 | `bad FCS (checksum)` | a closing flag ends a frame of 3 or more bytes, there is no pending escape, and the check of section 1 does not give `0xf0b8` |
| -1701 | `read buffer overflow` | more than 256 body bytes plus 2 held-back bytes arrive before a flag |
| -1702 | `short read/frame` | a closing flag ends a frame of **1 or 2 bytes** (empty frames are ignored) |
| -1703 | `escape sequence in read stream` | a closing flag arrives straight after `0x7d` |
| -1704 | `control sequence in read stream` | `0x0d` arrives with the context flag set (not the case on the node link) |
| -1705 | `read stream not in ...` (text cut short in the table) | a byte other than a flag arrives while no frame is open; logged once per run of such bytes |
| -1706 | (buffer growth failed) | not used on the node link |

After a bad frame the receiver re-arms at once: the next flag opens a new frame, so a loss of synchronisation costs one frame, not more. A repeat of the same code is not printed unless the debug switch is on (`0xffe36098` to `0xffe360b0`: the last code is remembered). E for the codes and conditions; the exact text of -1705 was not read.

The log therefore says: 25 frames closed by flags with 3 or more bytes and failed the FCS; one closed with 1 or 2 bytes; **none** ended in a bare escape, overflowed, or arrived outside a frame, which means the stream was in step with the flags throughout.

## 3. Reading the lengths (I, from the rules above)

The printed length is the frame body without its two FCS bytes. A request frame is 8 bytes of header plus its arguments (an integer 5 bytes, a string its length plus 2), so a request with no arguments prints 8 and the PROM's `0x0006` read (four integers) prints 28. A console-output frame (class 2) has a one-byte header and no destination, so it prints 1 plus its text length. The sample lengths 9 to 113 therefore fit the PROM's console-text frames (a line of text of 8 to 112 characters) at least as well as requests, since 9 is not a legal request length (8 plus an argument is at least 13).

| What happened to the bytes | Length printed | Error |
|---|---|---|
| A byte lost (UART overrun, model drops it) | sender's length minus 1 for each byte lost | bad FCS |
| A byte duplicated or inserted | plus 1 each | bad FCS |
| A byte changed (bit error, wrong value from the model) | unchanged | bad FCS |
| Closing flag lost: two frames merge | the sum of both bodies (two frames' headers and FCS inside the data) | bad FCS |
| An extra flag inserted: one frame splits | two frames, the first shorter than the original, the second the remainder; one of them lands in 1 or 2 bytes only when the split is within two bytes of an end | bad FCS, and `short read/frame` for a 1 or 2 byte piece |
| A data `0x7e` sent unstuffed | splits as above | bad FCS |
| A data `0x7d` sent unstuffed | the next byte is xor-ed, length one shorter (the `0x7d` is consumed) | bad FCS; or -1703 if a flag follows at once |
| The sender's FCS wrong (other init, not complemented, bytes swapped, FCS over a different range) | every frame is exactly its legitimate length | bad FCS on every frame, none ever accepted |
| `0x7e` flags doubled or dropped between frames | unchanged | none (empty frames are ignored); a dropped one merges two frames |

Which one the evidence shows cannot be settled from the L1 log alone. Two checks separate them: (a) if every logged length equals a legitimate frame length (8 plus arguments, or 1 plus text) and **no frame ever passes**, the bytes are intact and the sender's or the receiver's FCS differs; (b) if the lengths are scattered below the legitimate ones, bytes are being lost, which is what a byte-stream delivered faster than the L1's UART interrupt drains it does (the 16C654-class channel has a 64-byte FIFO, [quad-uart-and-serial-links.md](quad-uart-and-serial-links.md)) and which a single `short read/frame` among 25 failures also suits (a loss of a flag or a few bytes at the end of a frame). A valid frame that the L1 rejects for another reason does not appear as an FCS error: the FCS is checked before the header is looked at. The sender is the PROM's own frame writer, which uses the same algorithm (init `0xffff`, reflected `0x8408`, complemented, low byte first; [node-link-sn1-vs-sn2.md](node-link-sn1-vs-sn2.md) section 2), so a wrong FCS from the PROM is unlikely and corruption in the delivery to the L1's UART is the first suspect (I).

## 4. Who sends first, and what the L1 sends in the first seconds

- **The node sends first.** The L1 has no unsolicited transmit on the node link after the release in anything read: the node-link writer sends replies to requests and the console characters of the selected console subchannel. No L1-originated frame tied to the release was found. I (an absence in the routines read, not a search of every task).
- **What the node sends.** The IP35 PROM's requests (`0x0001` debug switches, `0x0003` rack, bay and type, `0x0004` brick serial, `0x0006` board EEPROM, `0x0008` system serial, `0x0009` partition, `0x000a`, `0x000e` and the display, partition and event requests) and console output as class 2 frames ([node-link-sn1-vs-sn2.md](node-link-sn1-vs-sn2.md) section 5). The order in which it sends them is a PROM property, not in the L1 image.
- **A node that gets no reply** waits: the L1 has no retry or resend, the PROM's own timeouts are not in the L1 image. A PROM that prints nothing and loops after its first requests went unanswered is consistent with waiting for the L1's reply to `0x0001` or `0x0003`, but that is a PROM-side question (I).

## 5. Does the L1 write anything to the node at the release? (E)

- **Over the link:** nothing. The release wrapper resets the L1's own UART ports (`0xffe36a04`, `0xffe52a30`) **before** the release hook, while the node is still held, so the node-link receive state is clean when the node starts. It writes no frame.
- **Through Bedrock registers:** none; the L1 has no access path to Bedrock registers ([cbrick-power-up-after-scan.md](cbrick-power-up-after-scan.md)).
- **Through expanders:** only the reset group, the `BEDROCK CNTL 2` strap bits 7:3 (bit 3 always, bit 4 from setting 41, bit 5 from setting 40, bit 7 from setting 42 or the module record, [power-reset-cbrick.md](power-reset-cbrick.md) section 6) and the processor-module bits. What the straps select at the Bedrock is unknown.
- **EEPROM and I2C:** the power-up path writes no EEPROM: the node EEPROM and the PIMM EEPROMs are only read ([cbrick-mbus-registration.md](cbrick-mbus-registration.md)).
- **NASID, partition, module number, console selection:** the L1 holds rack, bay (settings 1 and 2), brick type and partition (setting 14) and supplies them **only as the replies to the PROM's requests** (`0x0003`, `0x0009` and `0x000b`). Nothing sets a node number in hardware. So "node N and its peer both carry number 0" is not something the L1 sets: the PROM derives the number after it has read rack and bay, which an unanswered `0x0003` leaves unset (I). Console selection is the L1's own `select` state and is only used to route characters.

## 6. The PROM's side: every CPU is a client, and one claim bit guards the UART (IP35 PROM 6.210)

Read in the listing of IP35 PROM 6.210 (IRIX 6.5.30 media; addresses are PROM offsets, the image loads at `0x1fc00000`). Answers what guards the UART and whether the request path is built for every CPU.

- **The channel is per CPU, so the design allows every CPU to be a client (established for the structure).** The routine that opens a request channel (`0x640f4`) makes the L1 subchannel `16 + CPU index` and stores the destination address in it; the receiver keeps one 128-byte ring per subchannel and sorts every frame it reads into the ring of the subchannel in its header (`0xded0`, check residue `0xf0b8`). So the L1's reply to CPU `n` (header `0x20 | (16 + n)`, that is `0x30 + n`) is meant to be picked up by whichever CPU is polling the UART and handed to CPU `n`'s ring. Nothing in these routines tests for a node's lead CPU. Which callers run on which CPUs was not traced, so whether a real boot has every CPU send, or only each node's lead CPU, is **unknown**; it would be settled by tracing the callers of the request routines (`0x63d38`) back to their lead-CPU tests.
- **The THR and RBR routines take no lock (established).** The direct UART byte routines, `0xce68` (receive: reads the line status at +0x28, data ready is bit 0, errors bits 2 and 3, then reads the data register) and `0xced4` (transmit: polls line-status bit 5 every 10 microseconds for up to 50 ms, then writes the data register), contain no atomic operation and call nothing that locks; the routed variants for a remote node (`0xccec`, `0xcd80`) are the same shape. Their callers do the guarding.
- **The guard is a one-bit resource claim, taken by the frame sender and by the receive poll (established for the primitive, inferred for the extent held).** Both call the claim routine `0x5fef0` with resource number 16 (call sites `0xe954`, `0xebe4`, `0xedf8`) and the release routine `0x5fd98` with the same number (`0xe964`, `0xebd4`, `0xebf4`, `0xede8`). The claim (`0x33598`, with no time limit when called this way) waits until bit 16 of a node-local 64-bit word at offset `0x01790010` is clear, then sets it; the release clears the bit. Each test-and-set of that word is itself made under a node lock, `0x066f8` to take and `0x066dc` to drop: the take reads the node's local-block scratch register 3 through its read-alias (offset `0x01608058`; the shipped SN1 header names it `LB_SCRATCH_REG3_RZ`) and proceeds when the value read is zero, polling again otherwise; if 10 seconds pass it forces the lock free by writing zero to the register itself (`LB_SCRATCH_REG3`, `0x01608018`); the drop writes zero there. The word at `0x01790010` is the memory-directory performance counter 0 in the same header, used here as a bitmap of claimed resources; that reuse is inferred from the code, not stated anywhere.
- **What a model must do (inferred from the above).** Reads of the scratch-3 read-alias return zero when no CPU holds the node lock and the claim word bit 16 starts clear; if either reads nonzero from the start every CPU spins in the claim with no time limit, and one that is stuck on the lock register recovers only after 10 seconds. The read-alias's own side effect (does a read that returns zero set the register) is not stated in the header: **Unknown**, would be settled by the Bedrock register specification for the local-block scratch aliases, or a counter that shows the register nonzero after a zero read.

## What the retained sources cannot settle

- Which of the failure patterns in section 3 the real log shows: the lengths of each failed frame against the PROM's frames are needed, and a byte dump of one failed frame.
- Whether the L1's UART interrupt keeps up with a burst: the ColdFire clock and the FIFO trigger level programmed for the node channel were not read for this note.
- The exact PROM request order and the PROM's own timeouts (PROM-side readings).
- What the `BEDROCK CNTL 2` straps select.

## Further readings from the Origin 300 node-side reading

### Receive tolerance table (firmware)

bytes before any flag: the first is logged once as `PPP:read stream not in frame`, the rest discarded to the next flag; doubled flags restart silently; a frame of 1 or 2 bytes is dropped, logged once as `PPP:short read/frame`; a bad check on a frame of 3 bytes or more is logged as `PPP:bad FCS (checksum)` and the closing flag is taken as the opening flag of the next frame, so the next frame is not lost (the last two bytes are the check sequence, so a three-byte frame whose check passes is delivered as a one-byte payload); escape then flag drops the frame (`PPP:escape sequence in read stream`) and resynchronises at that flag; escape then escape re-arms the escape (not an error); escape outside a frame is ignored; payload over 256 bytes holds two extra bytes, a third is `PPP:read buffer overflow` and bytes are discarded to the next flag; carriage return is data in PPP mode (in raw mode it ends the read, `PPP:control sequence in read stream`). Log lines are `SCC-<n> read error (PPP) <text>` and `SCC <n> PPP error (len=<l>): <text>`, once per distinct consecutive error; `l1dbg pppdump on` adds `PPP data`, `PPP FCS` and `PPP RAW` dumps. No error produces a frame on the link.

Grade: established. Source: firmware 1.44.0 package 1.
