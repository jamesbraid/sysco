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

The data register is not one register. Four selections share one address on the Hub (chip pin A0 low),
chosen by the serial-interface enable bit (ESO) with the register-select bits ES1 and ES2. The three bits
are written in the control register S1, which is the other register in the Hub window: base plus 8, chip pin
A0 high, reachable whatever the three bits hold. The Hub driver writes them there before each access to the
register at the base address.

| ESO | ES1 | ES2 | Selected register at A0 low |
|---|---|---|---|
| 0 | 0 | 0 | Own address |
| 0 | 1 | 0 | Clock control |
| 0 | 0 | 1 | Interrupt vector |
| 0 | 1 | 1 | Not defined (unknown) |
| 1 | 0 | 0 | Data |
| 1 | 0 | 1 | Interrupt vector |
| 1 | 1 | 0 or 1 | Data (long-distance mode) |

ES2 still selects once ESO is set, as long as ES1 is clear. A model that treats "ESO set" as "data
register" gets the interrupt-vector case wrong. With ESO and ES1 both set the chip is in its
long-distance (4-wire) mode, where only the data and control registers are addressable and ES2 is ignored
(table 6), so data stays selected; the IRIX driver's own comment treats ES1 as a don't-care and would select the
vector register for ES1 and ES2 both set, which table 6 contradicts. The comment matches the PCD8584
specification's table 5, where ES1 is a don't-care for A0 low (see [Revision differences](#revision-differences)). This
page follows the PCF8584 specification (inferred; the Hub driver never sets ES1 together with ESO or touches ES2, so the
case does not arise from it).
The specification's table 5 has no row for ESO clear with ES1 and ES2 both set. Unknown: which register that
selects, or whether it selects none; would be settled by writing `0x30` to S1 on a real chip and reading back
values previously written to the clock and interrupt-vector registers.

The Hub driver selects only own address, clock control and data; it never writes or reads the interrupt-vector
register (established, IRIX 6.5.7 Hub driver). The clock register is always programmed to `0x1c`: 12 MHz main
clock, 90 kHz SCL.

The control bits used with this table are PIN at `0x80`, ESO at `0x40` and ES1 at `0x20`: the values are the Hub driver's
constants (established, IRIX 6.5.7), and what the chip does with each is the specification's (inferred). ES2 is the next bit
down, `0x10` (table 4 bit order: PIN, ESO, ES1, ES2, ENI, STA, STO, ACK).

## Own address and transaction addresses

The own-address register holds the seven-bit address, right-justified: software writes the seven-bit value
(for example `0x09`) and the chip puts it on the wire shifted left by one with the direction bit clear
(`0x12`). The specification (section 6.4) says the data register S0 and the own-address register S0' are offset
by one bit: programming S0' with `0x55` makes `0xaa` the recognised slave address (inferred). The data
register takes the eight-bit form, with the direction bit. The Linux `i2c-algo-pcf` driver says the same: the
effective address is the own-address value shifted left by one (established). Writing the eight-bit
form to S0' would put the node on the bus one bit off. The Hub driver writes the seven-bit form (see
[Hub driver details](#hub-driver-details)).

## Clock control

The clock-control register packs two fields.

- Main oscillator: `0x00` for 3 MHz, `0x10` for 4.43 MHz, `0x14` for 6 MHz, `0x18` for 8 MHz and
  `0x1c` for 12 MHz.
- SCL bus speed: `0x00` for 90 kHz, `0x01` for 45 kHz, `0x02` for 11 kHz and `0x03` for 1.5 kHz.

The Origin 2000 deskside and rackmount owner's guides (007-3453-002 and 007-3456-003, the module system
controller's feature list) describe a 100-Kbps bidirectional path between the controller, the midplane and the Hub I/O
space of each node board, which they call the I2C interface. That is consistent with the 90 kHz setting being the nearest
the chip offers (established, manual statement; these are Origin 2000 manuals, so it is a family-level
statement, not a check against the Origin 200).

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
  `0x5ad4c` to `0x5ad7c`; probe at `0x5847c`, called at `0x58da8` with the deadline). The PROM treats the
  scaled unit as a microsecond, so the deadline is 5 seconds, the longest the PROM expects a controller to take
  to start sending tokens after a reset; one counter tick is 800 ns (established; see
  [Timing and ordering](#timing-and-ordering)). The same deadline is the one used by the early-boot probe
  under "Budget and failure"; there is only one.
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
currently reports (established, 6.5.30 PROM disassembly). Before node numbering every Hub reports NASID zero, so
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
the INT output goes active (low) each time PIN goes low, that is after every byte, on BER and on a STOP seen as a slave receiver (section 6.8.2.1, page 12;
established). INT is a level that follows PIN, not a pulse: it stays asserted until software sets PIN again, by
reading S0 (receiver), writing S0 (transmitter), writing PIN to S1 or setting STA, and clearing ENI releases it
too (the application note AN96040, section 3.2.2, shows INT released at the end of the data write; inferred). Whether any other guest enables ENI is not known; would be settled by reading each guest's driver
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
  again and read it back, which must return `0x7f` or bring-up fails with "initialization error"; write PIN to the control register again (own address is still the selected register, so this only clears the status flags a second time; the driver gives no reason, so a defensive re-select is inferred); write the real
  own address (7-bit `0x09` plus the node's slot minus one, so `0x09` to `0x0c`; the controller's firmware calls the
  slot-1 node `0x12` in 8-bit form); finally write PIN with ESO, which leaves the data register selected.
- The chip is never used as a slave. The driver describes the result as a "monitor mode": every address byte
  that crosses the bus lands in the data register, which is how the arbitration signals below are observed.
- After a transfer that completed its data phase the driver sends a repeated start to the invalid 7-bit address `0x7f` (error and early exits skip it; see "Hub driver details" below) (address byte
  `0xfe`). Nobody answers (a NAK is expected). The point is to leave a fixed, harmless byte in every Hub's data
  register, so a stale data byte cannot be mistaken for a signal. The controller does the same after its own
  transfers.
- Status bits the driver tests: PIN `0x80` (clear = a byte finished), BER `0x10`, LRB `0x08`, AAS `0x04`, LAB
  `0x02`, and BNB `0x01` ("bus not busy", set = idle; the specification calls this bit BB, section 6.8.2.7). A transfer is refused with "unexpected chip state" if BER,
  AAS or LAB is set at entry. An idle bus with no pending event therefore reads `0x89` when the last received
  bit was a one (`0x88` means the bus is busy).
- Address and error numbers the driver uses: the controller is 7-bit `0x08`; the controller's NVRAM is `0x50`
  (the top three address bits ride in the low three bits of the I2C address); the "UST" device is `0x20`, a one-byte register the host driver can write or read as a single byte. Its address
(eight-bit form `0x40`) matches the part the Origin 2000 controller writes at start-up on one midplane type to
program the midplane's UST clock, so it is a clock-control byte (inferred from the address match; what the
acronym stands for is not stated, unknown).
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
number register. The controller cycles through a build-time number of codes: **8** (codes 0 to 7) in the default
build, which is the Origin 2000 module controller, and **5** in the build option the source selects for the
Origin 200 (codes 0 to 3 for two nodes of two CPUs, plus code 4, byte `0xe4`, which the master controller sends
for the second tower's controller; no Hub uses it, see below). That is established for the source; that the
shipped Origin 200 controller was built with the option is inferred, since no production controller image has
been recovered. The controller sends tokens from its periodic tick, one per call, only
when the bus is idle, its own I2C slave side is idle, nobody has been granted the bus, tokens are enabled, and no
console command from its own serial port is running. Token enable has no other off state in the source: only the
Origin 2000 build's power-down sequence clears it, and the Origin 200 build never does. Module power-up sets it,
as do reset, NMI and an I2C wait timeout while module power is on (established, controller source). The chip leaves the last address byte in
each Hub's data register, so the byte stays visible until the next bus traffic.

Message-waiting. The controller adds `0x08` (bit 3) to a code when something is waiting for that code. Two
conditions raise it:

1. Interrupt text pending. When the controller posts a warning or alarm it pulses its panic-interrupt output
   toward the Hubs, sets all eight code bits in an interrupt mask and keeps the interrupt pending for one
   second. Each code's token carries bit 3 until that code issues `get`, which reads the text and clears that
   code's mask bit, or the one-second flag lapses, whichever comes first.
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

Budget and failure. The PROM allows 1,000,000 microseconds for an exchange, the kernel
10,000,000. A timeout is error -4. In a 12-processor four-I/O configuration a node in a slot above 4 does
not try at all (error -11). The early-boot probe (`i2c_probe`) reads the data register and succeeds when the
value changes within its 5-second deadline ([Bus liveness probe](#bus-liveness-probe)); a controller that is
silent or stuck on a constant byte fails it. The caller ignores the failure. During the exchange the data register value is therefore a continuous
rotation of the codes, not a fixed number.

Consequences for a model of the controller: it must broadcast every code in rotation whether or not a
processor exists for it (it cannot know); a Hub whose slot field decodes to an invalid slot computes
code -2 and waits for `0xde` and `0xe6`, which the controller never sends; and bit 3 must be raised
for the console owner, not just when the console queue is non-empty.

The interval between tokens is one controller tick, 1 ms, on an idle bus, so a rotation takes 8 ms on the
Origin 2000 and 5 ms on the Origin 200 option (established). The source's timer comment says the tick
is 1 ms and its timeouts count 1000 ticks to the second; the period registers it loads hold 2000 timer counts
(the comment's own value disagrees), so the tick is 1 ms only if the controller's timer runs at 2 MHz. The
oscillator is not in the source; would be settled by timing the tokens on a real controller. The Hub needs only the 250 microsecond hold.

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
- One counter tick is 800 ns, 1.25 MHz, so the converted unit is a microsecond and the 250 unit hold is 250
  microseconds (established as IRIX's constant only; the counter's silicon rate is unknown). The IRIX kernel and PROM both convert with the same 0.8 factor, IRIX's
  Hub configuration constant for the counter is 1.25 MHz (800 ns cycle time), and the kernel panics at
  start-up if the PROM's recorded counter frequency is anything else. That is the software's belief, not a
  measurement of the silicon: public Linux's IP27 timer hard-codes the same 0.8 ratio and calls it a hack
  because it does not know the clock, so it is not independent support. Would be settled by reading the counter
  across a known wall-clock interval on a real Hub.
- The 250 limit is the consumer's check that a sampled address stays visible. It is not a dwell time the
  controller publishes, and it does not need an absent or zero gap between two grants.
- The caller's deadline is separate from the 250 limit. On expiry the wait returns its error and the caller
  retries from the liveness phase.
- Before its first wait the routine asks whether this node may talk to the controller at all. In the 6.5.30 PROM
  payload that check (`0x5ea8`, called from the arbitration routine at `0x397b4`) reads bit 0 of the flags word
  in the Hub's local configuration block (physical `0x100000a8`), and only when it is set compares the node's slot
  number with 5: a slot of 5 or more returns error -11 at once. The "counter" is the slot number, not a failure
  count. The flag is the twelve-processor four-I/O configuration flag, so on every other configuration the check
  passes and never fires (established, disassembly; the flag's identity is from the 6.5.7 source, established). See [Hub driver details](#hub-driver-details).

Controller schedule, Origin 200 (established for the retained 6.5.7 controller source built with its five-code
option; that the shipped controller used it is inferred, since no 6.5.30 controller image has been recovered): a
one-millisecond periodic interrupt attempts one address-only grant. The counter covers
processor codes 0 to 3 and a fifth position for the second tower's controller, so an idle bus rotates every five
milliseconds. Only the master controller of a two-tower system sends grants; the slave controller never does.
It instead waits for the plain code-4 byte `0xe4`, keeps seeing it for a short hold (its source comment says half
a millisecond) before taking the bus to talk to the master controller, and gives up if the byte does not come
round within a bounded wait (the comment says 100 ms). A busy bus or a controller-owned transfer skips the tick without advancing. The counter advances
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
| 2 (slave) controller | none | 4 | `0xe4` / `0xec` |

Code 4 is the slave controller's own grant, not a Hub's. No Hub computes it, and the slave controller waits only
for the plain byte; the `0xec` form is sent while an interrupt message is pending but the slave does not act on it.

Bus timing at the 90 kHz setting (Philips specification, section 12; inferred): the SCL frequency is at
most 100 kHz and the chip must give bus free time of at least 4.7 microseconds, SCL low of at least 4.7, SCL
high of at least 4.0, START set-up of at least 4.7, START hold of at least 4.0, STOP set-up of at least 4.0, data
set-up of at least 250 ns, data hold of at least 0, and SCL low to data valid of at most 3.4. At 90 kHz the
period is 11.1 microseconds. The specification gives no duty cycle or typical value, so an even split of
5.56 microseconds low and 5.56 high is inferred that meets every minimum; the real edge placement is
unknown, and would be settled by an SDA and SCL capture of a real chip at the `0x1c` clock setting.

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
- The PCF8584 specification gives no reset value for the data register S0 or the clock register S2. The PCD8584 specification (March 1990 preliminary) says the clock register resets to the 12 MHz setting; that may carry over to the PCF8584, but its sheet does not say so (inferred at best). Unknown: the S0 and S2 values of the part fitted; would be settled by a register read straight after reset on real silicon, which no image or document here has.
- Writing PIN to S1 sets PIN and clears the other status flags, STS, BER, LRB/AD0, AAS and LAB (section 6.8.1.1 says "all status bits"). BB follows the bus rather than being cleared: the Linux driver expects an idle chip to read PIN and BB both set straight after a PIN write (inferred; the specification does not name BB either way). It is the software reset the Hub driver uses and does not claim to touch S0', S2 or S3.
- The Hub driver depends on no reset value: its first write is PIN, and the one value it reads back is the placeholder own address it wrote itself (established, [Hub driver](#hub-driver)).
- Unknown: whether the Hub drives the chip's RESET input, and when; would be settled by the module's schematic or a probe of the line.

## Access width and byte order

- Every chip register is eight bits, so the chip has no byte-order question. The Hub reaches it with 64-bit loads and stores in a window of 64-bit registers and uses only the low byte (established, [Hub driver](#hub-driver)).
- Software sees the chip's byte in bits 7 to 0 of the 64-bit value, the least significant byte (established: the driver and the PROM keep only that byte; the public Linux register list gives no bit layout for the window). Which Hub pins the chip's eight data lines are wired to is not stated; would be settled by the Hub's micro-controller register definition or the board netlist. The window holds eight 64-bit registers at an eight-byte stride and the chip's pin A0 follows the first address bit above the byte, so only the first two are used (inferred from the driver's offsets of zero and eight).
- A read of the data register S0 is not free: the Philips specification (PDF pages 9, 17 and 20) says the first read after a receive-direction address is a dummy read of the address byte, which software discards, and that this read starts receipt of the first data byte (inferred). The Hub driver does exactly that: it reads and discards the data register after the address phase of every receive, then reads one byte per completed transfer (established, IRIX 6.5.7 Hub driver). A model that splits one 64-bit guest read into two chip reads would run the pipeline twice and drop a byte; the Hub's access is one read per register (inferred).

## Error behaviour

Chip side (specification section 6.8.2 and AN96040 sections 6.4 and 7.2; inferred):

- BER is set by a misplaced START or STOP. It forces PIN active and reads BB as free. A valid repeated START from the active master is not a misplaced START and does not set BER.
- As an addressed slave, PIN becomes active only after all nine clocks of the byte, including the acknowledge clock. A receiver's data moves into the read buffer during that acknowledge phase. The addressed receiver then holds the next SCL low phase until software reads S0, and an addressed transmitter holds it until software writes S0. Each chip owns its own hold, so servicing one chip does not release another chip's hold (inferred, specification sections 6.5 and 6.8).
- LAB is set when another master wins arbitration. The chip releases the bus and becomes a slave receiver. PIN is not raised at the loss; it rises when the winning master's byte has finished at its acknowledge clock. If the winner addressed this chip or sent a general call, AAS is set, and AD0 is set as well for a general call (Philips sections 6.8.2.4 and 6.8.2.5, page 12; established).
- LRB holds the last received bit while AAS is clear, so a NAK from the target shows as LRB set after the address byte.
- To end a lost transfer, read S1 then S0, or read S1, write PIN to S1 and set ESO again. In both cases the chip no longer tracks the bus, so software should wait longer than the longest message before it tries again (AN96040 section 7.2).

Hub driver side: every transfer is refused with the "unexpected chip state" code if BER, AAS or LAB is set at entry or at any status poll, a NAK after the address ends the transfer with the NAK code, each wait has its own timeout code, and every exit path writes the stop condition (PIN, ESO and STO). The codes are in [Hub driver](#hub-driver). Established, IRIX 6.5.7 Hub driver.

## Revision differences

- The Hub driver's header names Philips documents for both the PCD8584 and the PCF8584, two parts a letter apart, while its first line says it drives the PCF8584 (inferred that a PCF8584 is fitted). The specification used here is the PCF8584 one of 21 October 1997, which supersedes the 19 March 1997 issue. Its only comparison is with the older MAB8400 interface (section 6.11), which lacks the clock prescaler, the ES1 and ES2 register selects and the BER flag.
- The PCD8584 is the earlier part. Its Philips specification (March 1990, preliminary) differs from the PCF8584 one above in four ways (established, both read). The temperature range is -20 to +70 C against -40 to +85 C. With ESO set and A0 low, ES1 is a don't-care for the register choice, so ES1 and ES2 both set select the interrupt vector; the PCF8584 sheet makes ES1 set a 4-wire long-distance mode with data selected whatever ES2 holds. Reset leaves PIN set and clears every other S1 flag, where the PCF8584 also sets BB. The PCD8584 sheet requires the first access after reset to be a write to the own-address register, to fix the 80XX or 68000 bus mode; the PCF8584 sheet detects the mode automatically. The clock-register encodings, the SCL choices and the control bit order are the same. The Hub driver's comment citing a PCD8584 document fits its ES1 don't-care wording. A Dutch "PCD8584 to PCF8584" update note exists but is not held in readable form; it may list further changes (unknown).
- Unknown: the date code or mask of the chips fitted on any Origin module; would be settled by a board photograph of the chip marking or a parts list.
- Unknown: whether the Origin 200 and Origin 2000 module controllers use the same chip. Both run the same driver (established), which is evidence of the same register behaviour, not of the same part.
- Capture provenance rule: boot logs from the Origin 3000 family print the revision of its hub ASIC, Bedrock, a different design from the Hub on this page that reaches its controller over a serial link instead of this bus ([node link](../../software/firmware/l1/node-link-receive-path.md)), not a later revision of the Hub. A phrase in such a log that names where the firmware obtained a quantity is not evidence of how an Origin 200 or Origin 2000 obtains it, because the quantity may be sourced differently as well as printed differently. Use a capture from a machine with this Hub, or none. Grade: Established as a rule of evidence (the part is a different ASIC); what any particular log shows is not graded here.

## Errata and driver workarounds

Vendor notes (AN96040; inferred, none checked against these machines):

- The chip flags bus busy only after it has seen a START. A chip initialised in the middle of a transfer, or inserted live, reads the bus as free.
- In slave mode there is a window, from the last-byte read or write until PIN is serviced, in which a START is missed.
- In a multi-master system a node that powers up late misses ongoing traffic and can break it; the specification (section 6.9) says to delay initialisation by the longest message.

Workarounds the driver applies (established, IRIX 6.5.7 Hub driver):

- It ends every transfer that completed its data phase with a repeated START to the unused address `0x7f`, whose NAK is ignored, so that a known harmless byte is left in every Hub's data register ([Hub driver](#hub-driver)).
- It writes a placeholder own address and reads it back as its liveness check, then writes the real address.
- For a receive it clears ACK (writes ESO without ACK) before reading the second-last byte, so that the last byte is NAKed.
- It waits for an arbitration token before it starts any transfer ([Bus arbitration](#bus-arbitration)).

Open point: the specification promises passive capture of every address on the bus only when the own address is zero. The Hub driver sets a nonzero own address and still relies on the last unmatched address byte, a token, staying readable in the data register while the bus is free (established; since real modules boot, the chip must do so, but no document says it). Unknown: whether a nonzero-address chip copies an unmatched address into the read buffer and whether it keeps it through STOP; would be settled by a register-and-bus capture of a real module, or a Philips note on the case.

## Board wiring

- The chip sits in the Hub's micro-controller register 0 window at Hub offset `0x220000` (data) and `0x220008` (control and status). Public Linux names the window "uController/UART 0 register" and uses it as the I2C register (`hubmd.h`, `addrs.h`; inferred for this board).
- Processor address for a given NASID: `0x9200000001a20000 + (NASID << 32)` for data, eight bytes higher for control (established, [liveness probe](#bus-liveness-probe)). That is the node's I/O base, plus the 16 MiB small window of the Hub register widget (`0x1000000`), plus `0x800000` that the remote-register address macro adds, plus the window offset `0x220000` (established, IRIX 6.5.7 address headers, read). The Hub-local alias `0x9200000001220000` is the same registers through the alias window of the Hub register widget on node 0, which has no `0x800000` term, so the two differ by exactly that term; it is valid only from the node itself, and no image uses it.
- Bus addresses, all as 7-bit values: Hub chips take `0x09` plus the node slot minus one; the module controller answers at `0x08`; its configuration store answers at `0x50` to `0x57`. The wire byte is the 7-bit value shifted left by one with the direction bit in bit 0, so the controller's own 8-bit form of its store, `0xa0` or-ed with the page value (`0xae` for page 7), is 7-bit `0x57`, and the slot 1 Hub's 8-bit form `0x12` is 7-bit `0x09` ([Hub driver](#hub-driver), [configuration store](../elsc_nvram/README.md)).
- Interrupt: the chip's INT output reaches bit 3 of the Hub's slot-identity and micro-controller status register at `0x220048` (the register and bit are established from public Linux `hubmd.h`, name `MSU_I2CINTR`; that INT drives this bit is inferred from the name alone). Which Hub interrupt that sets, and whether the line is wired on every module type, is unknown; would be settled by the Hub register manual or the board netlist.
- Unknown: pull-up values, the other devices on the module bus (temperature and fan parts that IRIX driver comments mention) and the chip's clock input. The PROM programs the clock register for 12 MHz, which is the board's clock if the program is right (inferred); would be settled by a board photograph or schematic.

## Hub driver details

Further readings of the IRIX 6.5.7 PROM I2C driver and the module controller's own master routines, and of the IRIX 6.5.30 PROM payload, that the sections above summarise. Control-register constants: PIN `0x80`, ESO `0x40`, ES1 `0x20`, ES2 `0x10`, ENI `0x08`, STA `0x04`, STO `0x02`, ACK `0x01`.

**Own-address convention.** The Hub driver writes the placeholder `0x7f` and its real own address (`0x09` plus slot minus one) to the own-address register in seven-bit form, not shifted, while every transaction address it puts in the data register is in eight-bit form, shifted left by one with the direction bit in bit 0; the two conventions sit a few lines apart and are both right, because the chip shifts the own-address register left by one onto the wire. The public Linux PCF8584 algorithm driver states the same, beside the same write-then-read-back initialisation step: the effective address is the register value shifted left by one. A node stored shifted would sit at the wrong bus address.

Grade: Established for the driver convention (whole routine read); the Linux statement is a corroboration, established. Source: IRIX 6.5.7 PROM I2C driver; Linux `drivers/i2c/algos/i2c-algo-pcf.c`; Philips PCF8584 spec 21 Oct 1997 section 6.4.

**Access conditions the driver documents.** With ESO clear the control register S1 is write-only (A0 high selects it); with ESO set it reads back status and writes control. With A0 low: ESO set and ES2 clear selects the data register S0, whatever ES1 holds; ESO set and ES2 set selects the interrupt-vector register S3; ESO clear selects own address (ES1=0, ES2=0), clock (ES1=1, ES2=0) or interrupt vector (ES1=0, ES2=1). The driver's own comment writes ES1 as a don't-care in both ESO-set rows.

The chip differs in two places. With ESO set and ES1 set the chip is in long-distance mode and selects data whatever ES2 holds ([Register selection](#register-selection)). And S1 is not write-only with ESO clear: the specification's note to table 5 says ENI, STA, STO and ACK can be read for test purposes, and the Linux driver's detection step relies on a read of S1 with ESO clear returning PIN and ES1 as last written. So a read of S1 with ESO clear returns the control bits last written, with bit 7 the live PIN flag (inferred; the ES1 read-back is established).

Grade: Established (as what the driver's authors state); the chip facts are in Philips tables 5 and 6. Source: IRIX 6.5.7 PROM I2C driver header comment (access-conditions table); Philips PCF8584 spec 21 Oct 1997, tables 5 and 6; Linux `drivers/i2c/algos/i2c-algo-pcf.c`.

**Remaining control-register bit values.** ENI `0x08` (interrupt output enable), STA `0x04` (start), STO `0x02` (stop), ACK `0x01` (send acknowledges as master receiver), alongside PIN `0x80`, ESO `0x40`, ES1 `0x20`, ES2 `0x10`. Status register: STS `0x20` stop detected (slave receive), BER `0x10`, LRB/AD0 `0x08` (one bit with two meanings: last received bit while AAS is clear, and the general-call flag AD0 while AAS is set), AAS `0x04`, LAB `0x02`, BNB `0x01`; PIN reads at `0x80`. The driver also defines the clock values it uses as 12 MHz main clock plus 90 kHz SCL.

Grade: Established (names and values defined by the driver; chip meaning from the Philips spec). Source: IRIX 6.5.7 PROM I2C driver constants.

**Exact control writes of a transaction.** First START: write the target address (7-bit, shifted left, direction in bit 0) to the data register, then write control `PIN|ESO|STA|ACK` = `0xc5`. Direction-change repeated START and the closing invalid-address step: write control `ESO|STA|ACK` = `0x45` first (PIN deliberately absent), then the address byte. Closing STOP: control `PIN|ESO|STO` = `0xc2`. The invalid address is 7-bit `0x7f`, put on the wire as `0xfe` (write direction). The stop write also ends every error exit, except the earliest ones (arbitration failure, no-message return, bad chip state at entry), which return without any stop.

Grade: Established (routines read in full). Source: IRIX 6.5.7 PROM I2C driver, transmit, receive and combined routines; the closing step also appears byte for byte in the module controller's own I2C master routine (control `0x45` then data `0xfe`).

**The closing invalid-address step is not on every path.** Only a transaction that completed its data phase performs the repeated START to `0xfe` before its STOP. Arbitration failure, "no message waiting", a bad entry state (BER, AAS or LAB set), an address NAK, a bus error and any timeout leave through the stop path (or, for the earliest three, without even a stop) and skip the invalid-address step. After the step is NAKed, the driver writes `PIN|ESO|STO`.

Grade: Established. Source: IRIX 6.5.7 PROM I2C driver transmit, receive and combined routines; the 6.5.30 PROM payload's write routine (`0x3958c`) follows the same exits.

**Receive mechanics not on the page.** (i) For a one-byte read the driver clears ACK (writes ESO alone) before the dummy read, so the single byte is NAKed; for longer reads it does so when the loop index is the second-last byte. (ii) When the caller says the length is embedded, the driver reads byte 0 and replaces its own byte limit with byte 0 plus a fixed adjustment (the caller's constant), unclamped. The ELSC reply path passes 2, so the limit becomes the length byte plus two. (iii) The firmware's own comment names the discarded dummy read "the slave address": the stale content of the chip's own register after the address phase, not a byte the responder sent. The Philips specification attaches the transfer of the first real byte to the read of the data register, not to the START (a remark under the register description, a footnote to the master-receiver figure, and a bus-sequence diagram), so a responder needs no throwaway byte ahead of its packet.

Grade: Established for (i) and (ii); (iii) established for the driver comment, the spec's statement is a vendor-manual fact (grade as read). Source: IRIX 6.5.7 PROM I2C driver receive and combined routines (`len_max == 1` test, `i == len_max - 2` test, `len_max = buf[0] + emblen`); Philips PCF8584 spec 21 Oct 1997 (section 6.8, master receiver figure).

**Grants are not consumed; what protects the rendezvous.** The granted processor's transfer is protected only by the wire observation. After the 250-unit hold succeeds the transaction routine samples status once and refuses on BER, AAS or LAB, but does not test BB, and does not re-read status between loading the address and writing the START command. The controller gets no acknowledgement that a processor accepted a grant, and START does not consume anything. The two processors of one Hub share a Hub-local software lock (a blocking lock held across the whole exchange); no lock spans Hubs. A processor cannot reuse a stale grant because its next wait must first see its own value disappear while the bus is free. One processor transfer is one uninterrupted busy interval: the first START makes every PCF8584 report the bus busy; the direction-change and invalid-address repeated STARTs keep the bus busy; the final STOP frees it. The controller's source requires repeated START there so it cannot mistake a direction change for a free bus and publish a token mid-transfer. The next grant can only start on a later periodic tick that sees the final free state.

Grade: Established. Source: IRIX 6.5.7 PROM I2C driver (`i2c_arb` and the three transfer routines); IRIX 6.5.7 module controller firmware source (I2C master routines); IRIX 6.5.7 PROM ELSC driver (Hub lock around each exchange); Philips PCF8584 spec 6.8.1 to 6.8.2 and Figure 8.

**Duplicate slot identity makes every node compute the same code.** If every Hub reports the same slot-identity field, every first processor computes the same code and every second processor the same code plus one, so all Hubs pass the hold on the same grant and issue STARTs into an occupied bus; the closing repeated-START then fails with LAB or BER for the later starters. The Hub-local lock serialises two processors on one Hub but nothing serialises four Hubs. Each Hub must report its own slot for the scheme to work.

Grade: Inferred (consequence of established pieces). Source: Derived from IRIX 6.5.7 PROM I2C driver and ELSC driver (lock scope) with the raw slot decode table in [module-management.md](../../platforms/ip27/module-management.md#slot-decode).

No bus-free validation and no firmware fallback exist for duplicate slot identities in the sources read: the PROM and ELSC driver code contains no later check that would repair duplicate identities, and no cross-node lock beyond the per-Hub one. Whether the controller firmware or the silicon catches the collision is unknown.

Grade: Unknown (absence in the sources read, not a proof of absence). Would be settled by a read of the remaining module-controller firmware paths for a duplicate-identity check, or a capture of four Hubs reporting one slot. Source: IRIX 6.5.7 PROM I2C driver and ELSC driver, as above.

**START written while the bus is busy: silicon behaviour unknown.** The Philips specification defines BB=0 as bus busy, says access is then impossible, and shows the master flowcharts waiting for a free bus before requesting the first START. Its control-table row for STA=1, STO=0 in slave-receiver mode says "transmit START and address" but does not say what happens when the host writes it while BB=0; the status descriptions say setting STA sets PIN, but not whether the request is retained, ignored or emitted, nor whether it yields BER or LAB. AN96040 discusses missed START detection, the blind interval, and bus status; its power-up example warns that a late controller may disturb a transfer by starting its own, but that controller reports not-busy, so it does not settle this. AN10148 (later PCA9564) explicitly gives a retained master-in-waiting request; that is not evidence for the PCF8584. The Hub driver's own checks (stock PROM tests BB before its initial START, then writes the START a short time later) make this reachable.

Grade: Unknown. Would be settled by a logic-analyser capture: a second master holds the bus between START and STOP after the PCF8584 has seen it free; host writes the address and START while BB reads busy; record SDA/SCL and PIN, BB, BER, LAB before, during and after, with the part marking and date code. Source: Philips PCF8584 spec Rev 4.0 21 Oct 1997, pages 11 to 13 and 16 to 17, sections 6.8 and 6.9, Figures 5 and 6; AN96040 pages 13 to 15, sections 6.1 to 6.4 and 7.1 to 7.2; AN10148 Rev 1.0 22 Nov 2004 page 9.

**STOP written while a byte is on the wire: silicon behaviour unknown.** The 6.5.30 PROM's I2C write routine reads the Hub real-time counter once on entry and measures the grant wait and every byte against that one deadline. When the deadline passes while PIN still reads inactive it writes `PIN|ESO|STO` (`0xc2`) at once and returns an error, so the last data byte it wrote may still be on the wire. The address loop writes `0xc2` on its timeout in the same way. The Philips table 7 gives STA=0, STO=1 in master-transmitter or master-receiver mode as "transmit STOP" and names no byte boundary; nothing published says whether a STOP written mid-byte is generated at once, after the byte, or ignored. Software relies on a transfer ending after this write.

Grade: Established for the PROM's behaviour (disassembly); unknown for silicon. Would be settled by capturing SDA and SCL when `0xc2` is written during START, the address byte and a data byte, reading PIN, BB, BER, LAB before and after. Source: IRIX 6.5.30 IP27 PROM payload (`c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`), write routine at payload offset `0x3958c` (virtual `0xc00000001fc3958c`), address loop `0x39648` to `0x396b0`; Philips spec page 11 table 7.

**Run-time address mapping of payload offsets.** PROM payload offsets in this repository map to the run-time virtual address `0xc00000001fc00000` plus the offset (so the early probe's data loads at offsets `0x584b0` and `0x584ec` are `0xc00000001fc584b0` and `0xc00000001fc584ec`; the Hub-counter conversion stop at `0x5ad68`; the arbitration wait region `0x397c0` to `0x39824`, which also appears at its uncached alias `0xbfc397c0` to `0xbfc39824`). In the arbitration wait, the loads of status and data were checked against the addresses they issue: status loads reach the control/status address, data loads reach the data address, and the status bit tested is bit 0 (bus not busy). The wait compares the data byte with two values and leaves by one of two exits.

Grade: Established (disassembly with access trace); the mapping rule is established. Source: IRIX 6.5.30 IP27 PROM payload as above; disassembly checked against register accesses.

**Hub time-conversion facts.** The firmware's time helper reads a Hub register, shifts left by three and divides by ten (a multiply by 0.8). A processor stopped inside it during the probe shows the explicit-node data address `0x9200000001a20000` (NASID zero) in its saved register. Public Linux's IP27 timer hard-codes the same 800-unit ratio, calls it a hack that "needs figuring out dynamically", says it works across Hub clocks of 360, 380, 390 and 400 MHz and asks which clock feeds the counter, so it records a non-answer and is not independent support for 1.25 MHz. The 1.25 MHz figure comes from IRIX itself: its Hub configuration constant for the counter is 1.25 MHz (800 ns cycle time) and its kernel panics at start-up when the PROM's recorded counter frequency differs. So the scaled unit is a microsecond by IRIX's own definition.

Grade: Established for the conversion; established for the 800 ns tick (IRIX's constant, not a hardware measurement). Source: 6.5.30 PROM disassembly; Linux `arch/mips/kernel` IP27 timer source (public).

**Hub lock via interrupt-pending-modify register.** The PROM's per-Hub two-processor lock (taken and released around every ELSC I2C exchange, which is why stores to Hub processor-interface offset `0x90` appear next to polls of the PCF8584 pair at `0x220000`/`0x220008`) uses three interrupt-pending levels reserved for the PROM: levels 116, 115 and 114 (the second pending register is addressed by adding 64 to the level number; the source names them as the PROM-reserved levels 52 (processor A wants the lock), 51 (processor B wants it) and 50 (favour B), and levels 49 and 48 as the barrier bits). Offset `0x90` is the processor-interface interrupt-pending-modify register: a value with bit 8 set (`0x100 | level`) sets that pending level; a bare level (bit 8 clear) clears it. The bytes `0x74`, `0x73`, `0x72` stored there are clears of levels 116, 115, 114, not characters, and nothing on the I2C path reads them. The pending state itself is read through the two processor-interface pending registers `PI_INT_PEND0` and `PI_INT_PEND1` at `0x98` and `0xa0` (public Linux and SN0 `hubpi.h`; established). `0x90` and the PCF8584 pair at `0x220000` are reached through the same Hub register window, in the processor-interface and memory-directory blocks respectively, so no crosstalk access and no I2C transfer is involved in the `0x90` store. Processor 0 uses level 116 and processor 1 level 115 (selected by the processor-number register). In the kernel's build of the same driver the lock bracket compiles to nothing and the arbitration processor code is fixed at 0, so the kernel waits on `0xe0` or `0xe8`; the PROM's build does both the lock and the slot-derived code. Which binary emits which in the shipped 6.5.30 pair is not fully settled.

Grade: Established for the register encoding and the lock levels in the 6.5.7 source; the 116/115/114 numbers (52+64=116, 51+64=115, 50+64=114) were checked against the source constants; which 6.5.30 binary emits which: unknown. Source: IRIX 6.5.7 PROM hub lock source and `sys/SN/intr.h` (IP27_INTR_0 = 52 down to IP27_INTR_7 = 45, reserved for PROM use); IRIX 6.5.7 `hubpi.h`; public Linux `intr.h`/`hubpi.h`; 6.5.30 disassembly (immediates 116, 115, 114 stored to `0x90`).

**Hub-side slot-identity register fields.** The register at Hub offset `0x220048` (public name `MD_SLOTID_USTAT`) holds, in the public Linux header: bits 2 to 0 slot identity, which is all the Origin 2000 decode uses; bit 3 the I2C interrupt; bit 4 flash PROM ready; bits 5, 6 and 7 network sync, core clock and core clock test. For single-node systems with no module controller (the Origin 200 family) the public header also names bit 7 as the slot bit, and the IRIX slot decode turns it into slot 2 when clear and slot 1 when set. No master-module bit exists in either header, so none is claimed here: whether an Origin 200 tower is master or slave comes from the controller's switch byte, not from this register ([module management](../../platforms/ip27/module-management.md)).

Grade: Established. Source: public Linux `hubmd.h`; IRIX 6.5.7 libkl slot code.

**Slot check in the 12-processor four-I/O configuration.** One Hub configuration flag (bit 0 of the configuration flags word, which the PROM prints as the "12P4I" choice) marks a single module with six node slots and twelve processors. This is not the Origin 200, and no source read names the product; unknown, would be settled by an SGI manual naming a twelve-processor, four-I/O module. When the flag is set, a node in a slot above 4 does not talk to the controller at all (error -11, "no ELSC") and the check precedes any bus traffic; it is the one way the arbitration routine fails without bus activity. Slots 5 and 6 are shut out because their codes would be 8 to 11, which do not fit the three code bits and would collide with another processor's message-waiting byte.

Grade: Established for the 6.5.7 source; observed in the 6.5.30 PROM payload (`0x5ea8`, flag read at `0x5ebc`, slot compared with 5 at `0x5ee0`). Source: IRIX 6.5.7 PROM I2C driver `i2c_arb` and its node check.


**Grant scheduler rules.** The module controller grants access by sending one address-only I2C transaction per eligible one-millisecond service tick: it loads one raw byte, requests START, waits for the address and acknowledgement clocks, requests STOP and sends no data byte. Ordinary grants are `0xe0` to `0xe7`; bit 3 announces a pending controller message (`0xe8` to `0xef`). The byte is an otherwise unmatched address, not data after general-call address zero; its low bit stays the I2C direction bit. No module endpoint acknowledges it, so the normal result is an address NAK then STOP.

The processor counter resets to the value just before processor code zero, advances modulo the build's code count (eight by default, five in the Origin 200 option) before each eligible attempt (so code zero is published first), and publishes at most one grant per tick. A later transmission failure does not roll the code back. A successful attempt reloads the five-second recovery counter. Publication is eligible only when the controller has not granted the bus to its own pending transaction, its addressed-slave state is idle, the PCF8584 reports the bus free, and publication is enabled with no higher-priority serial-console command owning the protocol path. On an otherwise free tick a pending controller transfer has first priority and a pending serial command second; neither handoff is allowed while a controller-originated interrupt is pending (the requests stay pending and an eligible processor grant can still be published). A successful handoff skips publication without advancing the code. A busy or slave-active tick does not advance the code, so a guest may hold the bus across an ordinary or repeated-START transaction as long as it needs. STOP itself does not trigger publication. There is no explicit zero-valued gap transaction, no repeated presentation within a slot, and no ten-millisecond slot hold. Established (public IRIX 6.5.7 controller firmware source: I2C core, sequence and main loops). In the controller's non-standalone build the source selects processor code zero; the standalone (PROM) build computes twice the zero-based slot index plus the live Hub processor-number value, so the mapping is the standalone firmware's convention.

**Message indication per code and recovery counter.** The message flag is recomputed for each code published. It is set for a pending controller interrupt whose destination mask contains that processor, and stays for that processor until it fetches the message or the global pending state lapses after about one second. Otherwise it is set for queued alternate-console input assigned to that processor; automatic input selection follows the processor that most recently sent console output to the controller. Input-selection mode and the most recent output sender are separate state; the input response encodes the selection mode, not necessarily the processor whose grant announces input. An ordinary unconsumed command response does not itself create the flag. The recovery counter decrements on bus-busy, slave-active, already-controller-granted and failed-publication ticks. A successful handoff, an active serial command or disabled publication leaves it unchanged. At five seconds the controller reinitialises its PCF8584 and protocol queues and resets the processor counter; an already enabled publication state remains enabled, so the next eligible tick publishes code zero. Established (same source).

**Publication across power and reset.** A successful module power-up initialises the interface after releasing reset and then enables publication. Power-down disables publication before module reset and power sequencing. Controller-executed reset and NMI do not clear an enabled publication latch before their 100-millisecond pulses; the blocking delay uses the same periodic interrupt that services publication, so grant attempts continue during each pulse. Both paths then reinitialise I2C, which resets the processor counter while preserving the enable latch, and enable publication explicitly when module power is on. The retained source selects eight processor codes by default and five in its Origin 200 option; its optional fault-reporting tables hold positions for four nodes and two routers, which supports the four-node module but does not identify the build in a production controller. Established for the source; which build a production controller used is unknown, and would be settled by a recovered controller image.

**Stuck bus after an acknowledged response byte.** Inferred: reinitialising the PCF8584 releases the controller's own bus drive. The Philips PCF8584 specification (21 October 1997, section 6.8.1.2) says clearing ESO disables the serial I2C-bus I/O, and a reinitialised interface starts from that state, so the controller stops driving SDA and stops holding SCL, including a data bit it was sending as a slave transmitter. The node PROM's read loop (PROM 6.156, payload SHA-256 `c2c69bf33c375b43ec7ac511fab41ddf595be1b6838ae717e58a9a1273437fdd`, loop at payload virtual addresses `0x1fc39aa8` to `0x1fc39ba8`) branches on its deadline to `0x1fc39a38`, which writes `PIN | ESO | STO` (`0xc2`). After an acknowledged byte the controller is already sending the next one; an ASCII byte's first bit is zero, so SDA stays low, the STOP cannot form and the bus stays busy, and the recovery reinitialisation is the only release found (established for the PROM loop). Unknown: whether the controller firmware also gives up a stalled response on a timeout of its own; would be settled by holding the module bus busy with an acknowledged controller read followed by a node STOP and recording SDA and SCL across the five-second recovery.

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

## Cold read

Last read at ee043a3f60b5 on 2026-12-24: 5 gaps fixed, 9 hardware-only, 8 model approximations listed below.

- Reset of the clock register S2 and data register S0: the model resets both to 0; the page leaves them unknown.
- ESO clear with ES1 and ES2 both set: the model selects the clock register; the page leaves the selection unknown.
- INT output: the model leaves it unconnected rather than driving Hub bit 3 at `0x220048`; the page leaves the wiring unknown.
- Unmatched address with a nonzero own address: the model copies an unmatched `0xe0` to `0xef` address into the data register and keeps it through STOP; the page leaves this unknown.
- STOP written with a byte on the wire: the model defers the STOP to the byte's end; the page leaves silicon behaviour unknown.
- START written while the bus is busy: the model keeps the request as waiting; the page leaves it unknown.
- SCL edge placement: the model splits each period evenly (5556 ns low and high); the page infers the split and leaves the real edges unknown.
- General call: the model does not set AAS for a general call, but the page and Philips sections 6.8.2.4 and 6.8.2.5 say it does. Model fix, not a page gap.
