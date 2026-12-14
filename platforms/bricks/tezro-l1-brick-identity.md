# Tezro L1 brick identity

Which brick-type character the L1 firmware gives a Tezro, and what the published
software says about the Tezro product lines. The character table and the
firmware's own names are in [l1/personalities.md](../../software/firmware/l1/personalities.md); the
2U server and workstation device tables are in
[l1/ip53-eeprom-record-tables-1.44.0.md](../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md).

Grades follow [l1-board-contract.md](../../devices/l1_board/README.md) section 1.

## Product mapping

- Established, from the firmware. The character `9` is the workstation profile:
  its identity record is `WS_INT_53` and its display name is `Chimera WS`. The
  type-9 initialiser stores the required first letter `P` of the system serial.
  See [l1/ip53-eeprom-record-tables-1.44.0.md](../../software/firmware/l1/ip53-eeprom-record-tables-1.44.0.md).
- Established, from the firmware. The character `Q` has the display name
  `Rackmount WS`. See [l1/personalities.md](../../software/firmware/l1/personalities.md).
- Software expectation, second-hand. A public Linux IP35 machine-identification patch
  (series patch 35, Message-ID `d4ea8cf57059fa4544c7be577c6a8033d65ced9a.1790857966.git.kaloz@kernel.org`)
  reads the local L1 brick type and, per a retained copy of the message that another
  source cites and this page has not re-read, names `9` as a Tezro deskside system (the
  patch's wording; the firmware and the product have no such name), `Q` as a Tezro
  rackmount system, and `7` as Origin 350 or Onyx 350 depending on the graphics inventory. The same series' later numbering (patches 35/38 of version 1, 41/53 of version 2) also names `8` "SGI Onyx 350", for the graphics blade, and names `7` "SGI Origin 350", or "SGI Onyx 350" when a node has a graphics-class board; that last rule is a naming heuristic for a 2U boot module with graphics elsewhere.
  The list archive refused this page's own fetch, so the wording is not re-read here. It is a published driver's expectation, not a reset
  specification and not a revision-matched L1 measurement. Unknown: whether a physical Tezro L1 returns `9`
  or `Q`; would be settled by a retained reply to general request `0x0003` from a Tezro
  with its board revision recorded.
- Software expectation. The shipped host diagnostic executable `olenet` (from patch
  SG0007114, SHA-256 `b247134e2acf3bbd95a4d1480c9a7601be3890af080cf811c467edfcefb3f23d`),
  read statically, recognises a deskside and a rack workstation category separately and
  distinguishes both from a server category. That corroborates category separation in
  software; it supplies no L1 reply and no runtime diagnostic result.

The character decides the board code. The firmware chooses it from the board's
identification records and a stored setting, as
[l1/personalities.md](../../software/firmware/l1/personalities.md) describes, and that reading does not
include a graphics inventory. A graphics-dependent name for `7`, which the patch is
reported to have, therefore has no firmware reading behind it here.

## Rack Tezro boards

The one retained rack Tezro L1 record does not show an IP53 node board. See
[serial-number-requests.md](../../software/firmware/l1/serial-number-requests.md). The `Q` mapping above
says nothing about which node boards a rack Tezro carries.

## Firmware revision

- Established, from the image: patch SG0007149 carries an L1 whose version is
  1.48.1 ([firmware-versions.md](../../references/firmware-versions.md)). Its release note
  (`README.patch.7149`) covers IRIX 6.5.24 to 6.5.30 and does not mention Tezro or assign
  that image to a product (re-read).
- Inferred, from the Tezro captures this repository cites: none of them, in
  [serial-number-requests.md](../../software/firmware/l1/serial-number-requests.md), records an L1
  revision. No public Tezro record here supports 1.48.1 or any other value.
- Unknown: which L1 image a Tezro was shipped or fitted with. The 1.48.1 image
  is the newest L1 in the patch, not a measured Tezro value. The public forum
  thread that names L1 1.48.1 for Tezro flashing does so from a post, not an
  image ([controllers.md](../../software/firmware/controllers.md)). Routes tried: the patch release
  note, that thread, and the serial and part captures. What would settle it: an
  L1 version reply (general request `0x0005`, the firmware-revision request)
  from a Tezro with its board and firmware identity recorded, or a flash image
  from a release aimed at Tezro.

## Unknown

- The reply a Tezro L1 gives to general request `0x0003`, the brick-type request.
  No reply from a Tezro L1 with a recorded board revision is in the sources this
  repository cites. What would settle it: a retained reply from a Tezro whose
  board revision is recorded, showing the character returned.
- Whether the Linux names match a Tezro's firmware character. Settling this needs
  the same retained reply; the patch text is carried above second-hand.

## Further readings from the Origin 300 node-side reading

### IP53 `brick` command output and text format

The 1.48.1 `brick` text formatter labels types `0x37`, `0x39`, `0x51` 'Chimera Server', 'Chimera WS' and 'Rackmount WS' and was not found to label `0x38` (other packages not checked); the console print routine of the 1.44.0 images does name `8` 'Chimera Blade' ([l1/personalities.md](../../software/firmware/l1/personalities.md)). No published image has been shown to label `0x38` in the IRouter `brick` reply (inferred from the readings above), so a model that answers `l1cmd brick` for a graphics module has nothing to send; a revision-identified capture of that reply would settle it. A local `brick` (and `brick `) command returns the text `rack: %03d, slot: %02d, partition: <partition>, type: <type> [<flash>MB flash], serial:<serial>, source: <source>` followed by two newlines and a NUL. Partition 0 prints `none`, 1 to 254 decimal, larger `?`; an absent serial prints `(null)`; flash selector 1 or 2 prints `1` or `2`, other values `?`; source selector 1 or 2 prints `EEPROM` or `NVRAM`, other values `OTHER`. Example reply for type `0x39`, rack/slot 1/1, partition none: `rack: 001, slot: 01, partition: none, type: Chimera WS [?MB flash], serial:(null), source: OTHER`; 99 text bytes including the NUL, an inner fragment of `0x87` bytes (20-byte header, two eight-byte descriptors, 99 text bytes) returned in two serial chunks of 77 and 22 text bytes.

Grade: established for the formatter in the image; the fitted flash/source values unknown. Source: 1.48.1 image reading; a public rack discussion for the printed fields.
