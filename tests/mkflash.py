# SPDX-License-Identifier: GPL-3.0-only
"""An FM-1's memory with a fixed set of presets (tests/came_0120.hex) as this version keeps them, for the tests of pages and buttons that
count on what is in which preset: they are 18 to 33, after the built-in ones, so a new set of those leaves them alone. A tests/*.txt whose first line is `# presets: 0120`
starts with it (run_sim.sh). python3 tests/mkflash.py FILE [full]"""
import os, struct, sys, zlib
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(R, 'tools', 'presets'))
from make_page import tables, values
ROOM, AT = 20, 0xFC000
FEN, ON_FEN = bytes([0, 40, 0, 0]), 32                          # the filter's envelope as it begins: presets to v0.0.27 (52 bytes) have none

def grown(p): return p if len(p) == 56 else p[:51] + bytes([p[51] | ON_FEN]) + FEN      # one from v0.0.27 or before, as this version has it

def record(pre, at=0, live=None, kind=None, theme=0, fewer=0):   # the settings, with preset `at` playing (or `live`); kind 11, 12: as v0.0.23 to v0.0.27 kept them
    kind = kind or values()['kind']
    if kind > 12: pre = [grown(p) for p in pre]; live = live and grown(live)
    size = 56 if kind > 12 else 52
    p = live or pre[at]
    v = bytearray(values()['starts']).ljust(2 * ROOM, b'\0')
    v[2 * p[0]:2 * p[0] + 2] = p[2:4]
    chord = p[16] | p[17] << 8 | p[18] << 16
    head = struct.pack('<IiiiiiiiiiiiIiii', 0x54414442, p[0], p[1] - 2, 0, at, 0, theme, 1, p[21], len(pre), p[19], p[20], chord, 1, 120, 0)
    body = head + bytes(v) + p[4:16] + p[22:30] + p[30:38] + p[38:size]
    return body + b''.join(pre) + b'\0' * (size * (64 - len(pre))) + bytes([2, 0, 0, 50, 12, 100, 2, kind, fewer, 0])

def flash(objects):                                              # (object, address, bytes) ...
    d = bytearray(b'\xff' * 0x100000)
    for obj, at, r in objects:
        if r is None: continue
        h = struct.pack('<IHHIII', 0x30583058, obj, 0, 1, len(r), zlib.crc32(r)) + b'\xff' * 8
        d[at:at + 32] = h + struct.pack('<I', zlib.crc32(h))
        d[at + 256:at + 256 + len(r)] = r
    return bytes(d)

def came(name): return [bytes.fromhex(l) for l in open(os.path.join(R, 'tests', name + '.hex')) if l[0] != '#']

if __name__ == '__main__':               # FILE [full]: with 62 presets of yours, and room for two built-in ones (tests/full.txt)
    now, yours = [bytes.fromhex(d) for d, _ in tables()['now']], came('came_0120')
    if sys.argv[2:] == ['full']: r = record(now[:2] + [bytes([b[0], b[1], k]) + b[3:] for k in range(62) for b in [yours[k % 16]]], 1, fewer=15)
    else: r = record(now + yours, 17)
    open(sys.argv[1], 'wb').write(flash([(0, AT, r)]))
