# SPDX-License-Identifier: GPL-3.0-only
"""Slots. The ones v0.0.27 kept (tests/slots_0127.hex) load: the loops, the mixer, MY BEAT and the Otamatone's slides as they were, PUMP and LONG none; the oldest ones without a mixer and those with the first
MY BEAT too. One damaged is not read. A slot keeps its LONG, and a slot written over or deleted takes it away. After tools/build.sh --host: python3 tests/slot_test.py"""
import os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.dont_write_bytecode = True
from mkflash import flash
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(R, 'build', 'sim', 'slot')
os.makedirs(D, exist_ok=True)
HOST = os.path.join(R, 'app', 'build', 'host', 'tadpole_host')
WHERE = [0xBC000 + 0x2000 * k for k in range(16)]

def run(name, script, img=''):
    open(os.path.join(D, name + '.txt'), 'w').write(script)
    p = subprocess.run([HOST, name + '.txt', '.'], cwd=D, env={**os.environ, 'FM1B_FLASH': img}, capture_output=True, text=True)
    if p.returncode: return name + ': ' + '\n'.join(l for l in (p.stdout + p.stderr).split('\n') if 'FAIL' in l)
def recs(f):
    d = open(os.path.join(D, f), 'rb').read(); got = {}
    for at in range(0, len(d) - 32, 256):
        m, o, _, seq, size, _ = struct.unpack_from('<IHHIII', d, at)
        if m == 0x30583058 and (o not in got or seq > got[o][0]): got[o] = seq, d[at + 256:at + 256 + size]
    return {o: r for o, (_, r) in got.items()}
def put(name, rec):
    open(os.path.join(D, name + '.bin'), 'wb').write(flash([(3, WHERE[0], rec)])); return name + '.bin'
plain, own, line = [bytes.fromhex(x) for x in open(os.path.join(R, 'tests', 'slots_0127.hex')).read().split('\n')[1:4]]
assert (len(plain), len(own), len(line)) == (1896, 2692, 3716)
LOAD = 'usb unplug\nmaster 4096\nwait 6000\ntap SEQ\ntap SEQ\ntap SAVE\nexpect Jd 1\nexpect Jt 1\ntap SAVE\nwait 100\n'
GOOD = LOAD + 'expect Jf 1\nexpect Mu 0\nexpect Ln 0\n'
DRUMS = 'turn SELECT -5 100\nexpect Mo 1\n'
def t_old(a):                            # (each as it was when v0.0.27 loads it)
    what, rec, rest = a
    return run(what, (GOOD + rest if rest is not None else LOAD + 'expect Jf 0\nexpect Dx 0\nexpect td 1\n'), put(what, rec))
def dmg(r, off, v): b = bytearray(r); b[off] = v; return bytes(b)
A = 1896                                 # MY BEAT begins here, in the old ones
cases = [('plain', plain, DRUMS + 'expect Mw 40\nexpect Mp 25\nexpect Ms 45\n'),
         ('nomix', plain[:1892], DRUMS + 'expect Mw 40\nexpect Mp 0\nexpect Ms 18\n'),
         ('own', own, 'expect Dx 1\nexpect td 11\n'),
         ('own_ok', dmg(own, A + 288, 9), 'expect Dx 1\nexpect td 11\n'),
         ('own_bad', dmg(own, A + 288, 77), None), ('own_bad2', dmg(own, A + 306, 0x3F), None),
         ('own_0125', dmg(own[:2212], A + 312, 80), 'expect Dx 1\nexpect td 11\nexpect Dc0 0\nexpect Dw0 0\nexpect Dm0 0\n'),
         ('line', line, ''), ('short', plain[:1000], None), ('torn', dmg(plain, 28 + 28 + 8, 255), None)]
bad = []
def need(ok, what):
    if not ok: bad.append(what)
with ThreadPoolExecutor(4) as ex: bad += [b for b in ex.map(t_old, cases) if b]
# loaded and saved again: all that is played in it is as it was, only further on
def again(a):
    what, rec = a
    e = run(what + '2', LOAD + 'tap SAVE\nturn K1 -1\nexpect Jt 1\nexpect Jd 0\ntap SAVE\nwait 3000\nflash_dump ' + what + '2_new.bin\n', put(what + '2', rec))
    if e: return e
    r = recs(what + '2_new.bin')[3]
    if r[:4] != b'TAJ2' or len(r) != len(rec) + 40: return what + ': it is %d long' % len(r)
    for q in 0, 1:                       # a loop: how it sounds; its preset; the rest
        a, b = 28 + 96 * q, 28 + 116 * q
        if r[b:b + 36] != rec[a:a + 36] or r[b + 52:b + 52 + 51] != rec[a + 36:a + 36 + 51] or r[b + 52 + 51] != rec[a + 36 + 51] | 32 or r[b + 104:b + 108] != bytes([0, 40, 0, 0]) or r[b + 108:b + 116] != rec[a + 88:a + 96]:
            return f'{what}: loop {q + 1} is another'
    if r[260:1936 - 4] != rec[220:1896 - 4] or r[1932:1934] != rec[1892:1894] or r[1934:1936] != b'\0\0': return what + ': not as it was'
    if what != 'own' and r[1936:] != rec[1896:]: return what + ': its end is another'
with ThreadPoolExecutor(3) as ex: bad += [b for b in ex.map(again, [('plain', plain), ('own', own), ('line', line)]) if b]
# LONG, in a slot: recorded over nothing (a round is 16 steps), saved, and there again after the power was gone; then the slot is written over without it, and another is deleted
REC = '''usb unplug
master 4096
wait 6000
tap SEQ
turn SELECT 3 100
tap REC
wait 2100
expect te 1
key 5 down
wait 400
key 5 up
wait 200
key 9 down
wait 700
key 9 up
wait 3000
tap REC
wait 200
expect te 0
expect Lu 1
'''
e = run('long', REC + '''expect Lo 1
tap SAVE
expect Jd 0
tap SAVE
wait 3000
expect Lu 0
flash_dump long1.bin
tap SAVE
turn K1 -1
turn PRESET 1
expect Jt 2
tap SAVE
wait 3000
flash_dump long2.bin
''')
if e: bad.append(e)
else:
    a, b = recs('long1.bin'), recs('long2.bin')
    need(a[19][:4] == b'TAL1' and len(a[19]) < 200 and a[3][1935] and 20 not in a, 'LONG is not in the slot')
    need(a[19] == b[19] and [k for k in range(len(a[19])) if a[19][k] != b[20][k] and b[20][k] != b[4][1935]] == [] and b[4][1935] not in (0, b[3][1935]), 'nor in the second')
    e = run('long_load', LOAD + 'expect Jf 1\nexpect Lo 1\nexpect Lu 0\ntap PLAY\nwait 300\nexpect Lp 1\ntap PLAY\ntap SAVE\nturn SELECT 2 100\nexpect Jd 2\nexpect Ju 3\nturn PRESET -1\nexpect Jt 1\ntap SAVE\nwait 3000\ntap HOME\ntap HOME\nreboot\nwait 4000\ntap SEQ\ntap SAVE\nexpect Ju 2\nexpect Jt 2\ntap SAVE\nwait 100\nexpect Lo 1\n', 'long2.bin')
    e and bad.append(e)
    d = bytearray(open(os.path.join(D, 'long1.bin'), 'rb').read())            # one that is another slot's (the power went between the two): not taken
    other = bytearray(a[3]); other[1935] ^= 0x55
    open(os.path.join(D, 'long_other.bin'), 'wb').write(flash([(3, WHERE[0], bytes(other)), (19, 0x9C000, a[19])]))
    e = run('long_other', LOAD + 'expect Ln 0\n', 'long_other.bin'); e and bad.append(e)
    for what, r in ('long_torn', a[19][:40]), ('long_len', a[19][:-4]), ('long_big', dmg(a[19], 4, 255)):
        open(os.path.join(D, what + '.bin'), 'wb').write(flash([(3, WHERE[0], a[3]), (19, 0x9C000, r)]))
        e = run(what, LOAD + 'expect Ln 0\n', what + '.bin'); e and bad.append(e)
assert not bad, '\n'.join(bad)
print('slots: all passed')
