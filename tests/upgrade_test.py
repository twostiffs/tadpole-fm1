# SPDX-License-Identifier: GPL-3.0-only
"""From an earlier version to this one, in the simulator: v0.0.23 (tests/came_0123.hex), v0.0.24 (came_0124) and v0.0.27 (came_0127; v0.0.25 and v0.0.26 kept the same). The 17 built-in presets
stand first and are always this version's; all that is yours comes after them, in its order, with its name, and has the filter's envelope as it begins: at rest. With more than 47 of yours the last
built-in ones make room and come back as you delete. Older versions' settings are not read: it begins as new. python3 tests/upgrade_test.py, after tools/build.sh --host"""
import os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.dont_write_bytecode = True
from mkflash import came, flash, grown, record, tables, values
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
O = os.path.join(R, 'build', 'sim', 'upgrade')
os.makedirs(O, exist_ok=True)
SZ, HEAD, AT, NAMES, NEW = 56, 150, 0xFC000, 0xDE000, 17
CAME20, CAME23, CAME24, CAME27 = came('came_0120'), came('came_0123'), came('came_0124'), came('came_0127')
first, FIRSTN = ([bytes.fromhex(d) for d, _ in tables()['now']], [n for _, n in tables()['now']])
assert len(first) == len(set(first)) == len(set(FIRSTN)) == NEW and all(FIRSTN) and all(len(b) == SZ for b in first)
assert [k for k in range(NEW) if grown(CAME27[k]) not in first] == [1, 2], 'only what were 2 and 3 are others since v0.0.27'
WAS = [12, 13, 14, 15, 2, 1, 6, 7, 8, 9, 10, 11, 4, 0, 3, 5, 16]       # where v0.1.1's 1 .. 17 stand now: the order is another since v0.1.2
CAME11, N11 = [first[k] for k in WAS], [FIRSTN[k] for k in WAS]
assert N11[:5] == ['NIGHT BUS RAVE', 'ANGRY MODEM', 'ESCALATOR RIOT', 'PIGEON AIRPORT', 'BEAR UPSTAIRS']

def image(name, rec, nms=None):
    p = os.path.join(O, name + '.bin')
    open(p, 'wb').write(flash([(0, AT, rec), (2, NAMES, nms)]))
    return p
def after(name, img):                    # what the new version makes of it, once it has been saved (a tempo is tapped, so that there is something to save)
    out, sc = os.path.join(O, name + '-new.bin'), os.path.join(O, name + '.txt')
    open(sc, 'w').write(f'usb unplug\nwait 2500\npress PLAY\ntap REC\nwait 700\ntap REC\nrelease PLAY\nwait 5000\nshot {name}.png\nflash_dump {out}\n')
    r = subprocess.run([os.path.join(R, 'app/build/host/tadpole_host'), sc, O], stdin=subprocess.DEVNULL, env={**os.environ, 'FM1B_FLASH': img}, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    d = open(out, 'rb').read()
    return [d[a + 256:a + 256 + struct.unpack_from('<I', d, a + 12)[0]] for a in (AT, NAMES)]
def called(r): return [r[260 + 14 * k:274 + 14 * k].rstrip(b'\0').decode() for k in range(64)]
def parts(rec):
    n = struct.unpack_from('<i', rec, 36)[0]
    return n, struct.unpack_from('<i', rec, 16)[0], [rec[HEAD + k * SZ:HEAD + (k + 1) * SZ] for k in range(n)]
def names(rec, r, what, yours):           # each built-in one has its name, yours have theirs
    assert r[:4] == b'1NAT' and len(r) == 4 + 64 * 18, what
    n = parts(rec)[0]; b = NEW - rec[-2]
    want = FIRSTN[:b] + yours
    assert called(r) == want + [''] * (64 - n), (what, called(r), want)
def named(pre, called_):                  # a names record
    def mark(p):
        h = 2166136261
        for v in p: h = (h ^ v) * 16777619 & 0xFFFFFFFF
        return h
    return struct.pack('<I', 0x54414E31) + b''.join(struct.pack('<I', mark(p)) for p in pre) + bytes(4 * (64 - len(pre))) + b''.join(c.encode().ljust(14, b'\0') for c in called_) + bytes(14 * (64 - len(pre)))
def differ(a, b): return [(k, a[k], b[k]) for k in range(min(len(a), len(b))) if a[k] != b[k]][:12]
def turn(b): return bytes([b[0], b[1], (b[2] + 92) % 101]) + b[3:]
def mine(k): b = bytearray(CAME20[k % 16]); b[2] = (b[2] + 7 + k) % 101; b[19] = 40 + k % 60; return bytes(b)
def knobs(b, v): b = bytearray(b); b[37] = v; return bytes(b)
own = [knobs(mine(0), 0x50), knobs(mine(1), 0xD6)] + [mine(k) for k in range(2, 6)] + [CAME23[5]]
nm = ['A', 'B', '', 'D', 'E', 'TOYS R LOST', 'MY CARPET']
N23, N27 = FIRSTN[:1] + ['LASER LAUNDRY'] + FIRSTN[2:15] + ['TOYS R LOST'] + FIRSTN[16:], FIRSTN[:1] + ['LASER LAUNDRY'] + FIRSTN[2:]
bad = []
def case(what, kind, pre, pren, yours, yn, at, live=None, theme=0, fewer=0):  # pre: the built-in ones as they came
    try:
        rec, nms = after(what, image(what, record(pre + yours, at, live, kind, theme, fewer), named(pre + yours, pren + yn)))
        b = min(NEW, 64 - len(yours)); now_ = first[:b] + [grown(p) for p in yours]
        to = at if at < len(pre) else at - len(pre) + b
        to = min(to, b - 1) if at < len(pre) else to
        want = bytearray(record(now_, to, live or now_[to], theme=theme, fewer=NEW - b))
        for p in [(pre + yours)[at], live or now_[to]]: want[64 + 2 * p[0]:66 + 2 * p[0]] = p[2:4]           # (every instrument keeps its settings)
        want[56:60] = rec[56:60]                                                     # (the tempo, tapped here)
        assert rec == bytes(want), (what, len(rec), len(want), differ(rec, want))
        names(rec, nms, what, yn)
    except AssertionError as e: bad.append(f'{what}: {e}'[:500])
C = [(f'v{v}at{at}', k, c, n, own, nm, at) for v, k, c, n in ((23, 11, CAME23, N23), (24, 11, CAME24, N27), (27, 12, CAME27, N27)) for at in (0, 1, 2, 4, 5, 15, 16, 17, 18, 23)]
C += [(f'v27_{th}', 12, CAME27, N27, own, nm, 18, None, th) for th in (0, 2, 3)] + [('v27live', 12, CAME27, N27, own, nm, 18, turn(own[1])), ('v27live1', 12, CAME27, N27, own, nm, 1, turn(CAME27[1]))]
some = [mine(i) for i in range(64)]
C += [(f'v27full{k}_{at}', 12, CAME27[:min(17, 64 - k)], N27[:min(17, 64 - k)], some[:k], ['X%d' % i if i % 5 else '' for i in range(k)], at, None, 3, 17 - min(17, 64 - k)) for k in (46, 47, 48, 62, 64) for at in (0, 63 if k > 46 else 62)]
C += [(f'v011_{at}', 13, CAME11, N11, own, nm, at) for at in (0, 1, 5, 16, 17, 18, 20)]
C += [(f'v28_{th}', 13, first, FIRSTN, own, nm, 18, None, th) for th in (0, 3)]
with ThreadPoolExecutor(4) as ex: list(ex.map(lambda a: case(*a), C))
assert not bad, '\n'.join(bad[:8]) + f'\n{len(bad)} of {len(C)}'
rec, nms = after('empty', image('empty', b'\1')); assert parts(rec) == (NEW, 0, first)
rec, nms = after('v22', image('v22', record(CAME27 + own, 3, kind=10))); assert parts(rec) == (NEW, 0, first), 'too old: as new'
# one damaged number in one preset: only that part of it is as new, all else in it and all the others stay, with their names; and in what plays: the preset as it was saved
gown = [grown(p) for p in own]; pre = first + gown
def broken(a):
    what, at, off, v, want = a
    r = bytearray(record(pre, 18)); r[HEAD + at * SZ + off] = v
    rec, nms = after('broken' + what, image('broken' + what, bytes(r), named(pre, FIRSTN + nm)))
    b = bytearray(pre[at]); b[want[0]:want[0] + len(want[1])] = want[1]
    p = list(pre); p[at] = bytes(b)
    assert parts(rec)[:2] == (NEW + 7, 18) and parts(rec)[2] == p, (what, differ(parts(rec)[2][at], p[at])); names(rec, nms, what, nm)
SEQ0, MORE0 = bytes([0x55, 0x55, 100, 80, 2, 16, 0, 0]), bytes([0, 40, 100, 0, 1, 3, 1, 60, 1, 0, 100, 0, 100, 43, 0, 40, 0, 0])
B = [('sound', 19, 0, 200, (0, [10])), ('octave', 19, 1, 9, (1, [2])), ('fx', 20, 4, 99, (4, bytes(4))), ('fx3', 20, 13, 255, (12, bytes(4))), ('chord', 21, 18, 255, (16, [136, 61, 10])),
     ('cut', 21, 19, 101, (19, [100])), ('lfo', 19, 26, 77, (26, [0, 50, 2, 0])), ('seq', 22, 35, 0, (30, SEQ0)), ('more', 23, 46, 99, (38, MORE0)), ('last', 23, 51, 255, (38, MORE0)), ('fen', 23, 53, 101, (38, MORE0)), ('builtin', 4, 0, 255, (0, [first[4][0]]))]
with ThreadPoolExecutor(4) as ex: list(ex.map(broken, B))
for what, off, v in ('live', 105, 255), ('sound', 4, 99), ('voices', 64 + 2 * 8, 222):
    r = bytearray(record(pre, 18, turn(gown[1]))); r[off] = v
    rec, nms = after('play' + what, image('play' + what, bytes(r), named(pre, FIRSTN + nm)))
    assert parts(rec) == (NEW + 7, 18, pre), what; names(rec, nms, what, nm)
    p = turn(gown[1]) if what == 'voices' else gown[1]
    assert rec[4:8] == bytes([p[0], 0, 0, 0]) and rec[104:116] == p[4:16] and max(rec[64:104]) <= 100, what
# the power went after the settings were kept and before the names were: each name is still at its preset
a = first + gown[:3] + [grown(mine(9))]
rec, nms = after('whole', image('whole', record(a, 0), named(a, FIRSTN + ['ONE', 'TWO', 'W' * 14, 'FOUR'])))
want = called(nms)[:NEW + 4]; assert want[NEW + 2] == 'W' * 14
def cut(what, o):
    r = bytearray(rec); struct.pack_into('<i', r, 36, NEW + len(o)); r[HEAD + NEW * SZ:HEAD + SZ * (NEW + len(o))] = b''.join(o)
    got = called(after(what, image(what, bytes(r), nms))[1]); assert got[:NEW] == FIRSTN; return got[NEW:NEW + len(o)]
o = a[NEW:]
assert cut('same', o) == want[NEW:]
assert cut('cut_deleted', o[:1] + o[2:]) == [want[NEW], want[NEW + 2], want[NEW + 3]]
assert cut('cut_changed', o[:2] + [grown(mine(13))] + o[3:]) == want[NEW:], 'changed, its name is still its'
assert cut('cut_new', o + [grown(mine(17))]) == want[NEW:] + ['']
assert cut('two_alike', o[:2] + [o[1]] + o[3:]) == want[NEW:]
print('upgrade: all passed')
