"""generated from devices/gigachannel_status/registers.toml by defs-gen - do not edit, change the source
SPDX-License-Identifier: BSD-3-Clause
defs-gen 5
input sha256 c283424be83c4c826873bca39af802cfd433004b7945c9cd22aa1ba9259c8bcb
GIGAchannel cabinet system-controller status word, as IRIX and the BASEIO PROM read it"""

UNIT = 'gigachannel_status'
REGISTERS = {}
WORDS = {'STATUS': {'width': 16, 'grade': 'inferred'}, 'XBOW_ID': {'width': 32, 'grade': 'inferred'}}
FIELDS = {'STATUS': {'redundant_supply': (6, 6), 'manufacturing_mode': (5, 5), 'redundancy_lost': (4, 4), 'event_3': (3, 3), 'event_2': (2, 2), 'event_1': (1, 1), 'blower_failure': (0, 0)}, 'XBOW_ID': {'revision': (31, 28), 'part': (27, 12), 'manufacturer': (11, 1), 'always_one': (0, 0)}}
ENUMS = {}
FIELD_ENUM = {}
CONSTANTS = {'STATUS_OFFSET': {'value': 14680064, 'count': 1, 'stride': 1}, 'WIDGET0_ID_OFFSET': {'value': 3758096388, 'count': 1, 'stride': 1}, 'XBOW_PART_KERNEL': {'value': 0, 'count': 1, 'stride': 1}, 'XBOW_PART_PROM': {'value': 53248, 'count': 1, 'stride': 1}}
TESTS = []


def decode(name, value):
    """Field name -> value for a register or word."""
    return {f: (value >> lo) & ((1 << (hi - lo + 1)) - 1) for f, (hi, lo) in FIELDS[name].items()}


def encode(name, **fields):
    v = 0
    for f, x in fields.items():
        hi, lo = FIELDS[name][f]
        if x >> (hi - lo + 1):
            raise ValueError('%s.%s: %d does not fit' % (name, f, x))
        v |= x << lo
    return v


def describe(name, value):
    """decode, with enum labels where the field has an enum."""
    out = {}
    for f, x in decode(name, value).items():
        e = ENUMS.get(FIELD_ENUM.get('%s.%s' % (name, f)))
        out[f] = e.get(x, x) if e else x
    return out


def selftest():
    for name, value, expect in TESTS:
        got = decode(name, value)
        for f, want in expect.items():
            assert got[f] == want, (name, hex(value), f, got[f], want)
    return len(TESTS)


if __name__ == '__main__':
    print('%s: %d vectors ok' % (UNIT, selftest()))
