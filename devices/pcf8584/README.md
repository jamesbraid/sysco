# PCF8584 I2C controller on the module bus

Each Hub reaches the module system controller (MSC, also called ELSC) through a PCF8584
I2C-bus controller on the management bus. The bus layout is in
[origin2000-module-management.md](../../platforms/ip27/module-management.md); this page covers the chip.
Bit values and field codes are in [devices/pcf8584/registers.toml](registers.toml), with the generated
reference at [devices/pcf8584/registers.md](registers.md).

Also searched as PCF8584, S0 (data), S0' (own address), S1 (control and status), S2 (clock) and S3 (interrupt vector), PCD8584, "the I2C chip on the junk bus", the system-controller arbitration, the token or
signal bytes the controller broadcasts (0xe0 to 0xef, "signal1" and "signal2"), the message-waiting flag, and
the status byte 0x88/0x89 that the PROM polls.

Unless a line says otherwise, the chip facts below are **inferred**: they are read from the Philips
PCF8584 product specification (21 Oct 1997, tables 2 to 5 and section 6). How the Hub driver programs the
chip, and the arbitration protocol the controller runs on the bus, are **established** from IRIX source (6.5.7
PROM and kernel I2C drivers, and the controller's own firmware source) and are in the sections
"Hub driver" and "Bus arbitration" below.

## Register selection

The data register is not one register. Four selections share one address on the Hub, chosen by the
serial-interface enable bit (ESO) with the register-select bits ES1 and ES2.

| ESO | ES1 | ES2 | Selected register |
|---|---|---|---|
| 0 | 0 | 0 | Own address |
| 0 | 1 | 0 | Clock control |
| 0 | 0 | 1 | Interrupt vector |
| 1 | 0 | 0 | Data |
| 1 | 0 | 1 | Interrupt vector |

ES2 still selects once ESO is set, as long as ES1 is clear. A model that treats "ESO set" as "data
register" gets the interrupt-vector case wrong. With ESO and ES1 both set the chip is in its
long-distance (4-wire) mode, where only the data and control registers are addressable (table 6).
(An earlier version of this table said ES1 stops selecting once ESO is set; the specification's
table 5 lists ESO set only with ES1 clear.)

The Hub driver selects only own address, clock control and data; it never writes or reads the interrupt-vector
register (established, IRIX 6.5.7 Hub driver). The clock register is always programmed to `0x1c`: 12 MHz main
clock, 90 kHz SCL.

The control bits used with this table are PIN at `0x80`, ESO at `0x40` and ES1 at `0x20`
(inferred). ES2 is the next bit down, `0x10` (table 4 bit order: PIN, ESO, ES1, ES2, ENI, STA, STO, ACK).

## Own address and transaction addresses

The own-address register holds the seven-bit address. The specification (section 6.4) says the
data register S0 and the own-address register S0' are offset by one bit: programming S0' with
`0x55` makes `0xaa` the recognised slave address. Writing an unshifted value puts the node on the
bus one bit off. The Linux `i2c-algo-pcf` driver's own-address comment was not read.

## Clock control

The clock-control register packs two fields.

- Main oscillator: `0x00` for 3 MHz, `0x10` for 4.43 MHz, `0x14` for 6 MHz, `0x18` for 8 MHz and
  `0x1c` for 12 MHz.
- SCL bus speed: `0x00` for 90 kHz, `0x01` for 45 kHz, `0x02` for 11 kHz and `0x03` for 1.5 kHz.

The Origin 2000 owner's guide is said to describe the management link as 100 kbit/s, with 90 kHz the
nearest setting the chip offers. The guide's text could not be reached in this pass, so the 100 kbit/s
figure is unverified, and it is a family-level statement, not a check against the Origin 200.

## Bus liveness probe

**Established** from the disassembly of the IRIX 6.5.30 IP27 PROM payload (SHA-256
`c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, the bytes from offset `0x1000` to
`0xdedd0` of the `ip27prom` image; offsets below are within that payload), the early probe that asks
whether anything is on the bus (`0x5847c`: sample the data register's low byte, re-read until it differs
or the deadline passes; returns 1 on a change, 0 on timeout):

- The probe reads the data register only. It never reads control or status and never checks
  bus-not-busy.
- It samples the low byte once, then re-reads until the byte differs from that first sample.
- The deadline is 5,000,000 units of the Hub counter after scaling it by 8/10 (payload offsets
  `0x5ad4c` to `0x5ad7c`; probe at `0x5847c`, called at `0x58da8` with the deadline). What a unit
  lasts in time is not established.
- The caller discards the failure return. A controller that never answers therefore delays that
  processor for the whole deadline and nothing more. So an Origin 200 or 2000 node does not need the
  module controller to answer before its PROM proceeds: without one the PROM takes the module number
  from its own backup and asks for the DIP switches at a prompt (established; see
  [module management](../../platforms/ip27/module-management.md)). An IP35 node (Origin 3000) has no
  such bus; it talks to its L1 over a UART, the L1 has no retry, and the node waits for a missing reply
  (inferred; [node link](../../software/firmware/l1/node-link-receive-path.md)).
- The address is the table value `0x9200000001a20000` (present in the payload's data at offset
  `0xdd7e8`; the probe reads it through the global pointer, and the table slot was not matched to
  that offset) plus `NASID << 32`, for the data register. The routine at `0x58520`, which
  initialises the chip, writes the control register eight bytes higher. No Hub-local alias was
  found in the payload and none is claimed.

The probe's address is built from the Hub's explicit-node window, with the NASID the executing processor
currently reports (software expectation, 6.5.30 PROM disassembly). Before node numbering every Hub reports NASID zero, so
a processor in a second module computes the same numeric address as one in the first. Which Hub the fabric
serves for a duplicate initial NASID is not known; would be settled by a capture of the real fabric during
start-up. Once a Hub reports its real NASID the address changes, so a retained NASID-zero address would name the
first module's chip. The probe's first data read is at payload offset `0x584b0` and its repeat at `0x584ec`; the deadline check
calls the Hub time-conversion routine, whose body lies within `0x5ad4c` to `0x5ad7c`.

Consequence: a data register that returns a fixed value tells the probe that nothing is on the bus.
Any implementation of the controller has to keep the data register changing when the real
controller would send bytes.

## Interrupt output

The chip has an interrupt output, enabled by the ENI control bit. The Hub's slot-identity and
micro-controller status register carries an I2C interrupt bit, named in the public Linux and
OpenBSD headers for that register; the bit is bit 3 ([Board wiring](#board-wiring)).

The Hub driver defines the ENI bit but never sets it in any control write, so it never uses the interrupt:
every wait is a poll of the PIN flag (established, IRIX 6.5.7 Hub driver). Per the specification, with ENI set
the INT output goes active (low) each time PIN goes low, that is after every byte and on BER (section 6.8.2.1;
inferred). Whether any other guest enables ENI is not known; would be settled by reading each guest's driver
for writes of bit `0x08` to the control register.

## Hub driver

**Established** (IRIX 6.5.7 I2C driver, which the PROM and the kernel share).

- Register access. The driver uses 64-bit loads and stores to the Hub's micro-controller register 0 window:
  the data register (S0, or own address or clock or vector, whichever is selected) at the base, and the
  control/status register (S1) at base plus 8. Only the low byte means anything; the driver masks reads to
  8 bits. The window is the Hub's explicit-address offset `0x220000` (`MD_UREG0_0`), so the reads in the PROM
  listings are doubleword loads, not byte reads.
- Reset and bring-up, in order: write PIN to S1 (reset); write `0x7f` into the own-address register; select
  the clock register (PIN with ES1) and write 12 MHz main clock with 90 kHz SCL (`0x1c`); select own address
  again and read it back, which must return `0x7f` or bring-up fails with "initialization error"; write PIN to the control register a second time (redundant, because own address is still selected, but a write-for-write replay sees it); write the real
  own address (7-bit `0x09` plus the node's slot minus one, so `0x09` to `0x0c`; the controller's firmware calls the
  slot-1 node `0x12` in 8-bit form); finally write PIN with ESO, which leaves the data register selected.
- The chip is never used as a slave. The driver describes the result as a "monitor mode": every address byte
  that crosses the bus lands in the data register, which is how the arbitration signals below are observed.
- After every transfer the driver sends a repeated start to the invalid 7-bit address `0x7f` (address byte
  `0xfe`). Nobody answers (a NAK is expected). The point is to leave a fixed, harmless byte in every Hub's data
  register, so a stale data byte cannot be mistaken for a signal. The controller does the same after its own
  transfers.
- Status bits the driver tests: PIN `0x80` (clear = a byte finished), BER `0x10`, LRB `0x08`, AAS `0x04`, LAB
  `0x02`, and BNB `0x01` ("bus not busy", set = idle). A transfer is refused with "unexpected chip state" if BER,
  AAS or LAB is set at entry. An idle bus with no pending event therefore reads `0x89` when the last received
  bit was a one (`0x88` means the bus is busy).
- Address and error numbers the driver uses: the controller is 7-bit `0x08`; the controller's NVRAM is `0x50`
  (the top three address bits ride in the low three bits of the I2C address); the "UST" register is `0x20`.
  I2C error codes: init -1, unexpected state -2, NAK -3, arbitration timeout -4, bus-busy timeout -5, address
  send timeout -6, data send -7, address receive -8, data receive -9, no message waiting -10, controller
  disabled for access -11.

## Bus arbitration

**Established** (IRIX 6.5.7 host I2C driver `i2c_arb`, `i2c_probe`, and the controller's firmware source for
the Origin 200 and Origin 2000 module controller). The module controller is the only bus master that does not
need to arbitrate. It hands out "time slices" by sending one address byte per processor code in turn, and a
Hub may start a transfer only while it sees its own code.

What the controller sends. A token is an I2C start with the address byte `0xe0` plus a processor code, then
a stop. The code is `2 * (slot - 1) + cpu`, with the slot 1 to 4 and cpu 0 or 1 of the Hub's processor
number register. The controller cycles through `MAX_CPU_CNT` codes: **8** (codes 0 to 7) on the Origin 2000
module controller, and **5** on the Origin 200 controller (codes 0 to 3 for two nodes of two CPUs, plus code 4,
byte `0xe4`, for the second tower's controller; see below). It sends tokens from its periodic tick, one per call, only
when the bus is idle, its own I2C slave side is idle, nobody has been granted the bus, and tokens are enabled.
Tokens are enabled all the time except during a console command from its own serial port, a power-down
sequence, and a few controller-internal sequences. The chip leaves the last address byte in each Hub's data
register, so the byte stays visible until the next bus traffic.

Message-waiting. The controller adds `0x08` (bit 3) to a code when something is waiting for that code. Two
conditions raise it:

1. Interrupt text pending. When the controller posts a warning or alarm it pulses its panic-interrupt output
   toward the Hubs, sets all eight code bits in an interrupt mask and keeps the interrupt pending for one
   second. Each code's token carries bit 3 until that code issues `get`, which reads the text and clears that
   code's mask bit.
2. Console input pending. The controller has bytes from its serial console waiting. Bit 3 is raised on the code
   chosen by `sel` (a processor name `1a` to `4b`, meaning code `2 * (n - 1) + (0 for a, 1 for b)`), or, in the
   default auto mode, on the code of the last processor that sent `acp` console output. Before any
   processor has sent `acp` the "last" code is -1, so no code is flagged.

So the message-waiting gate follows the processor that owns the console (the last `acp` sender in auto mode),
not code 0 specifically. It is not tied to one slot.

**Is a response pending for a code, and has it been fetched? (established, Origin 200 and 2000 controller firmware
source and IRIX 6.5.7 host driver.)** Only two kinds of data can be pending for a processor code, and both are
read with `get`. Every other request (`ver`, `tas`, `pwr`, `nic`, `acp` and the rest) has no pending state: the
reply is read in the same combined transfer that sent the request, so a request is either answered in that exchange or
has failed (checksum, timeout or error code in the [host request set](../../formats/elsc_host/README.md#reply-grammar)).
For code 2 (slot 2, processor A) the two kinds are:

- *Interrupt text.* Pending while the controller's interrupt flag is set (it lasts one second after a warning or
  alarm) and bit 2 of the interrupt mask is still set. The token carries bit 3 for code 2 while that holds. `get`
  from code 2 writes the first text byte and clears bit 2 of the mask, which is the controller's record that this code
  has fetched it; the flag as a whole lapses after the second whether or not every code fetched.
- *Console input.* Pending while bytes wait in the controller's console queue and code 2 is the selected or
  last-`acp` code. A `get` that finds no interrupt text starts sending the queue instead; the token keeps bit 3
  until the queue is empty.

So "pending for code 2 and not fetched" means: code 2's token carries bit 3 and code 2's `get` has not run since it
was raised. A processor that never sees bit 3 on its code makes the driver drop the `get` with error -10 ("no message
waiting") before any bus traffic. Whether a particular frozen emulator run was in that state is a property of that
run, not of the firmware; a dump of the model's console queue, interrupt mask and token code at the wedge settles it.

What the Hub does (`i2c_arb`). The routine takes the two byte values `0xe0 + code` (first form) and that plus 8
(second form). It has three wait loops, all sharing the caller's time budget:

1. Wait until the bus is idle (BNB set) and the data register holds neither of its two values. This skips a
   token already in progress, because the caller may have missed the start of its slice.
2. Wait for the bus to be idle and the data register to equal either of its two values.
3. Hold: the idle bus and the same value must persist for 250 microseconds. If either changes the routine starts
   again at loop 2.

On success the return value is bit 3 of the matched byte: 1 if the controller has a message for this code, 0 if
not. Transfers that only collect a message (`get`) are abandoned with "no message waiting" when the result is 0,
which is why a controller that never raises bit 3 makes the host retry `get` forever. The transfer must start
immediately after the routine returns: the controller holds off other work while the bus is busy, so a
transfer may last as long as it needs, and a slice missed by a late start is lost. Both token forms satisfy a send
or receive; the second form only matters to callers that test the returned flag.

Budget and failure. The PROM allows 1,000,000 microseconds for an exchange (`ELSC_TIMEOUT`), the kernel
10,000,000. A timeout is error -4. In a 12-processor four-I/O configuration a node in a slot above 4 does
not try at all (error -11). The early-boot probe (`i2c_probe`) reads the data register and succeeds when the
value changes within `ELSC_TOKEN_TIMEOUT` of the PROM; a controller that is silent or stuck on a constant byte
fails it. The caller ignores the failure. During the exchange the data register value is therefore a continuous
rotation of the codes, not a fixed number.

Consequences for a model of the controller: it must broadcast every code in rotation whether or not a
processor exists for it (it cannot know); a Hub whose slot field decodes to an invalid slot computes
code -2 and waits for `0xde` and `0xe6`, which the controller never sends; and bit 3 must be raised
for the console owner, not just when the console queue is non-empty.

Unknown: the interval between tokens in time; the controller firmware's tick is not given in the source in
microseconds, and the Hub needs only the 250 microsecond hold.

## Timing and ordering

Order of the two registers in a START (established, IRIX 6.5.7 Hub driver). A first START writes the address and
direction byte to the data register, then the control register with STA. A repeated START, both the direction
change inside a combined transfer and the closing invalid-address step, writes the control register with STA
first and the address after it. The chip sees only register writes, so the discriminator is whether a transfer
is already active: a STA write with no transfer active uses the address already in the data register; a STA
write during an active transfer waits for the next data write. Both orders occur in every combined transfer.

Arbitration wait (established for the logic from the 6.5.7 driver, and for the counter conversion from the
6.5.30 PROM disassembly, where the loop reads the control register for bus-not-busy and the data register for
the token):

- The wait leaves when the bus is idle and the same token value has been visible for more than 250 counter units,
  measured as `floor(8 * raw / 10)` on the Hub's real-time counter, so the test is `converted_now > converted_start
  + 250`. A start residue matters: a raw advance of 314 ticks is always enough.
- Physical duration is unknown, because the counter's tick rate is not established. The firmware treats the
  converted unit as a microsecond (an assumption, inferred); public Linux's IP27 timer hard-codes the same 0.8
  ratio and says it does not know the clock, so it is not independent support.
- The 250 limit is the consumer's check that a sampled address stays visible. It is not a dwell time the
  controller publishes, and it does not need an absent or zero gap between two grants.
- The caller's deadline is separate from the 250 limit. On expiry the wait returns its error and the caller
  retries from the liveness phase.
- Before the liveness phase the routine reads a flag word and a failure counter and returns a distinct error at
  once if the flag is set and the counter is five or more. Its meaning is not established, and it has not been
  seen to fire; would be settled by finding a writer of that flag in the controller or host driver.

Controller schedule, Origin 200 (inferred from the retained 6.5.7 controller source; no 6.5.30 controller image
has been recovered): a one-millisecond periodic interrupt attempts one address-only grant. The counter covers
processor codes 0 to 3 and a fifth position for the second tower's controller, so an idle bus rotates every five
milliseconds. A busy bus or a controller-owned transfer skips the tick without advancing. The counter advances
before an eligible attempt and restarts from zero after the controller's five-second recovery reinitialisation.
On a free tick a pending controller transfer goes first, then a pending serial command, then the grant. The Hub
polls without delay; each processor's own one-millisecond position must stay stable past the hold, and its four
other positions give the gap in which its own token is absent. Valid Origin 200 pairs:

| Module | Local processor | Code | Pair |
|---|---:|---:|---|
| 1 (master) | 0 | 0 | `0xe0` / `0xe8` |
| 1 (master) | 1 | 1 | `0xe1` / `0xe9` |
| 2 (slave) | 0 | 2 | `0xe2` / `0xea` |
| 2 (slave) | 1 | 3 | `0xe3` / `0xeb` |

The encoding is bounded at eight codes: bit 3 is the message-waiting flag, so the code must fit three bits or one
processor's flagged byte would equal another's plain byte. Four node slots of two processors give eight codes,
and the one configuration with more slots forbids the extra slots from using the controller. The Hub computes the
token pair from its own slot and processor registers, so every caller of the wait sees the same pair (the 6.5.30
binary and the 6.5.7 source agree once the compiler's folding of the slot subtraction into a constant is
allowed for).

Origin 2000 grant byte (established, controller source and 6.5.7 driver): the raw byte `0xe0` to `0xe7`, or
`0xe8` to `0xef` with a message waiting, is the address and direction phase of a transaction. The controller
loads it, requests START, waits for the nine address and acknowledge clocks, then requests STOP with no data
byte. These are unmatched addresses, not a general call, even though a source comment says otherwise. The Hub
side has a nonzero own address and still needs the last unmatched grant address readable from the data register
while the bus is free (see the open point under [Errata](#errata-and-driver-workarounds)).

## Reset values

Philips product specification, sections 6.4, 6.6 and 6.10 (inferred: no shipped image reads the chip before writing it):

- A low pulse on the RESET input, with the clock running, clears every S1 status flag except PIN and BB, which read one. The own-address register S0' and the interrupt-vector register S3 read `0x00`. The chip starts in the 80XX bus mode, and the control bits are clear, so S0' is the register selected (the page's own selection table). The chip resets only while its clock runs, which includes power-up (Philips application note AN96040, section 5).
- S0' of zero makes the chip a passive bus monitor (specification section 6.12.3), so a freshly reset chip is in monitor mode until software writes an own address.
- The specification gives no reset value for the data register S0 or the clock register S2. Unknown: those two values; would be settled by a register read straight after reset on real silicon, which no image or document here has.
- Writing PIN to S1 clears the status bits only (section 6.8.1.1). It is the software reset the Hub driver uses and does not claim to touch S0', S2 or S3.
- The Hub driver depends on no reset value: its first write is PIN, and the one value it reads back is the placeholder own address it wrote itself (established, [Hub driver](#hub-driver)).
- Unknown: whether the Hub drives the chip's RESET input, and when; would be settled by the module's schematic or a probe of the line.

## Access width and byte order

- Every chip register is eight bits, so the chip has no byte-order question. The Hub reaches it with 64-bit loads and stores in a window of 64-bit registers and uses only the low byte (established, [Hub driver](#hub-driver)).
- Unknown: which lane of the Hub's 64-bit register feeds the chip's eight-bit data bus; would be settled by the Hub's micro-controller register definition or the board netlist. The driver's masking to the low byte fixes only what software sees.
- A read of the data register S0 is not free: the Philips specification (PDF pages 9, 17 and 20) says the first read after a receive-direction address is a dummy read of the address byte, which software discards, and that this read starts receipt of the first data byte (inferred). The Hub driver does exactly that: it reads and discards the data register after the address phase of every receive, then reads one byte per completed transfer (established, IRIX 6.5.7 Hub driver). A model that splits one 64-bit guest read into two chip reads would run the pipeline twice and drop a byte; the Hub's access is one read per register (inferred).

## Error behaviour

Chip side (specification section 6.8.2 and AN96040 sections 6.4 and 7.2; inferred):

- BER is set by a misplaced START or STOP. It forces PIN active and reads BB as free.
- LAB is set when another master wins arbitration. The chip releases the bus and becomes a slave receiver. PIN is not raised at the loss; it rises when the winning master's byte has finished at its acknowledge clock. If the winner addressed this chip or sent a general call, AAS is set (AD0 for a general call).
- LRB holds the last received bit while AAS is clear, so a NAK from the target shows as LRB set after the address byte.
- To end a lost transfer, read S1 then S0, or read S1, write PIN to S1 and set ESO again. In both cases the chip no longer tracks the bus, so software should wait longer than the longest message before it tries again (AN96040 section 7.2).

Hub driver side: every transfer is refused with the "unexpected chip state" code if BER, AAS or LAB is set at entry or at any status poll, a NAK after the address ends the transfer with the NAK code, each wait has its own timeout code, and every exit path writes the stop condition (PIN, ESO and STO). The codes are in [Hub driver](#hub-driver). Established, IRIX 6.5.7 Hub driver.

## Revision differences

- The Hub driver's header names Philips documents for both the PCD8584 and the PCF8584, two parts a letter apart, while its first line says it drives the PCF8584 (inferred that a PCF8584 is fitted). The specification used here is the PCF8584 one of 21 October 1997, which supersedes the 19 March 1997 issue. Its only comparison is with the older MAB8400 interface (section 6.11), which lacks the clock prescaler, the ES1 and ES2 register selects and the BER flag.
- Unknown: what differs between the PCF8584 and the PCD8584; would be settled by the Philips PCD8584 data sheet, which no document held here covers.
- Unknown: the date code or mask of the chips fitted on any Origin module; would be settled by a board photograph of the chip marking or a parts list.
- Unknown: whether the Origin 200 and Origin 2000 module controllers use the same chip. Both run the same driver (established), which is evidence of the same register behaviour, not of the same part.

## Errata and driver workarounds

Vendor notes (AN96040; inferred, none checked against these machines):

- The chip flags bus busy only after it has seen a START. A chip initialised in the middle of a transfer, or inserted live, reads the bus as free.
- In slave mode there is a window, from the last-byte read or write until PIN is serviced, in which a START is missed.
- In a multi-master system a node that powers up late misses ongoing traffic and can break it; the specification (section 6.9) says to delay initialisation by the longest message.

Workarounds the driver applies (established, IRIX 6.5.7 Hub driver):

- It ends every transfer with a repeated START to the unused address `0x7f`, whose NAK is ignored, so that a known harmless byte is left in every Hub's data register ([Hub driver](#hub-driver)).
- It writes a placeholder own address and reads it back as its liveness check, then writes the real address.
- For a receive it clears ACK (writes ESO without ACK) before reading the second-last byte, so that the last byte is NAKed.
- It waits for an arbitration token before it starts any transfer ([Bus arbitration](#bus-arbitration)).

Open point: the specification promises passive capture of every address on the bus only when the own address is zero. The Hub driver sets a nonzero own address and still relies on the last unmatched address byte, a token, staying readable in the data register while the bus is free (software expectation; since real modules boot, the chip must do so, but no document says it). Unknown: whether a nonzero-address chip copies an unmatched address into the read buffer and whether it keeps it through STOP; would be settled by a register-and-bus capture of a real module, or a Philips note on the case.

## Board wiring

- The chip sits in the Hub's micro-controller register 0 window at Hub offset `0x220000` (data) and `0x220008` (control and status). Public Linux names the window "uController/UART 0 register" and uses it as the I2C register (`hubmd.h`, `addrs.h`; inferred for this board).
- Processor address for a given NASID: `0x9200000001a20000 + (NASID << 32)` for data, eight bytes higher for control (established, [liveness probe](#bus-liveness-probe)). Hub-local alias `0x9200000001220000`, by the same address arithmetic; no image uses it.
- Bus addresses: Hub chips take `0x09` plus the node slot minus one; the module controller answers at `0x08`; its configuration store answers at `0x50` to `0x57` ([Hub driver](#hub-driver), [configuration store](../elsc_nvram/README.md)).
- Interrupt: the chip's INT output reaches bit 3 of the Hub's slot-identity and micro-controller status register at `0x220048` (public Linux `hubmd.h`, name `MSU_I2CINTR`; software expectation). Which Hub interrupt that sets, and whether the line is wired on every module type, is unknown; would be settled by the Hub register manual or the board netlist.
- Unknown: pull-up values, the other devices on the module bus (temperature and fan parts that IRIX driver comments mention) and the chip's clock input. The PROM programs the clock register for 12 MHz, which is the board's clock if the program is right (inferred); would be settled by a board photograph or schematic.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Register selection](#register-selection) |
| reset values | [Reset values](#reset-values) |
| bring-up sequence | [Hub driver](#hub-driver) |
| interrupts | [Interrupt output](#interrupt-output) |
| DMA and descriptor formats | Not applicable: the chip is a parallel-bus slave with no bus master or descriptors; every byte moves through the data register |
| byte order | [Access width and byte order](#access-width-and-byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Hub driver](#hub-driver) |
| pixel formats and arithmetic | Not applicable: the chip handles no pixel data |
| algorithms | [Bus arbitration](#bus-arbitration) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Used by

- [ELSC host request set](../../formats/elsc_host/README.md), the requests sent after arbitration
- [Multi-node console and master election](../../formats/msc_multinode/README.md)
- [Origin 2000 module management](../../platforms/ip27/module-management.md)
