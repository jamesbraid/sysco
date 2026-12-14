# l1_link_framing

Constants of the PPP-style frame that the ColdFire L1 uses on its node link (the Bedrock UART) and on its RS-422 peer links, and the Bedrock-side register block the node link reaches. The frame bytes and the receive check value are shared by both links. The context values (body offset, growth limit, escape list) belong to the peer link and the node port's setup. Offsets of the node-side register block are from the node base in the Hub special space. Grades: the byte values and context numbers are read from the L1 image's frame and link set-up code. The meaning given to each one is an inference unless the item says otherwise.

Source: IRIX 6.5.30 l1.bin (L1 1.44.0, Origin 300 range) frame sender, peer-link set-up and node-port set-up.

The values are in [format.toml](format.toml), each graded and sourced, and the generated reference page is [format.md](format.md).

## Used by

- [Chunked request frames on the processor link (L1 side)](../../software/firmware/l1/chunked-request-frames.md)
- [Origin 300 L1 1.44.0: the four-channel UART and the serial link settings](../../software/firmware/l1/quad-uart-and-serial-links.md)
- [Origin 300 L1 router and serial-link reading](../../software/firmware/l1/rs422-router.md)

## Further readings from the Origin 300 node-side reading

### Worked request and reply frames (examples of the framing)

PPP check sequence, initial value `0xffff`, polynomial `0x8408` reflected, complemented, low byte first; each below verified): 
- Request `0x000e` on subchannel 16 with count byte: `7e 10 0f ff f0 06 00 0e 00 f9 72 7e`; without count byte: `7e 10 0f ff f0 06 00 0e e6 b9 7e` (header `0x10` = request type, subchannel 16; destination `0x0ffff006`; code `0x000e`; count `00`).
- Success reply with one integer 0 (the shape of `0x000e` at position 0): `7e 30 00 00 00 00 01 00 00 00 00 00 30 98 7e`: header `0x30` (response, subchannel 16), reply code `00 00 00 00`, count `01`, integer tag `00` and value `00 00 00 00`, check `30 98`; position 2: `7e 30 00 00 00 00 01 00 00 00 00 02 22 bb 7e`.
- `0x000e` with two integer arguments: `7e 10 0f ff f0 06 00 0e 02 00 00 00 00 01 00 00 00 00 02 33 52 7e`; with one text argument `x`: `7e 10 0f ff f0 06 00 0e 01 01 78 00 f1 6d 7e` (text tag `01`, bytes, NUL).
- `0x1002` with integer `0x40`: `7e 10 0f ff f0 06 10 02 01 00 00 00 00 40 4b ce 7e`; with integer 4: `7e 10 0f ff f0 06 10 02 01 00 00 00 00 04 6b ca 7e`; with the text `x`: `7e 10 0f ff f0 06 10 02 01 01 78 00 71 58 7e`.
- Minus 105 reply (ten bytes): `7e 30 ff ff ff 97 00 71 92 7e` (code `ff ff ff 97` is minus 105, no count byte).
- Ten-byte fieldless success reply, display request and similar: code `00 00 00 00`, no count byte (header `0x30`).
Behaviour these examples carry: the firmware answers `0x000e` identically with or without the count byte; with two integers or a text argument it answers the same success reply (it never answers minus 100 or minus 105 to `0x000e`); `0x1002` ors its argument into the seven-bit port field (position in bits 6:5, subchannel in bits 4:0) and keeps the position bits already set, so an argument of 32 or more lands in the position bits (argument `0x40` from position 0 gives position 2, as the `0x000e` reply then shows; argument 4 then leaves position 2; from position 0 argument 4 leaves `0x000e` at 0); a `0x1002` with a text argument answers minus 105 and leaves the field unchanged; a `0x1002` without its argument answers minus 100 and leaves it unchanged."

Grade: software expectation; the check values verified. Source: the examples are computed from the framing rules and the request catalogue, not captured; the behaviours rest on the 1.44.0 firmware reading.
