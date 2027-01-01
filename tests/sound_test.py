# SPDX-License-Identifier: GPL-3.0-only
"""Three things to be heard. 1: preset 14 (arpeggio and slicer) has no click where a step is cut. 2: an Otamatone's narrow vibrato comes back in LONG. 3: PUMP for LOOP 1 alone pushes that and
nothing else. After tools/build.sh --host: python3 tests/sound_test.py"""
import array, math, os, random, struct, subprocess, wave
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(R, 'build', 'sim', 'sound')
os.makedirs(D, exist_ok=True)
SR = 44100
def run(a):
    name, script = a
    open(os.path.join(D, name + '.txt'), 'w').write('usb unplug\nmaster 4096\nwait 1500\n' + script)
    p = subprocess.run([os.path.join(R, 'app/build/host/tadpole_host'), name + '.txt', '.'], cwd=D, env={**os.environ, 'FM1B_FLASH': '', 'TADPOLE_EMPTY': '1'}, capture_output=True, text=True)
    return [name + ': ' + l for l in (p.stdout + p.stderr).split('\n') if 'FAIL' in l] + ([name] if p.returncode else [])
def sound(f):                            # its left side, -1 .. 1
    w = wave.open(os.path.join(D, f)); ch, sw = w.getnchannels(), w.getsampwidth(); raw = w.readframes(w.getnframes())
    return [int.from_bytes(raw[i:i + sw], 'little', signed=True) / 2 ** (8 * sw - 1) for i in range(0, len(raw), ch * sw)]
DEPTH, RATE = .3, 5.5
ph = lp = 0.0; out = []; random.seed(1)
for i in range(SR * 4):
    t = i / SR; on = .1 < t < 3.7
    ph = (ph + 440 * 2 ** ((60 + DEPTH * math.sin(2 * math.pi * RATE * t) * min(1, max(0, t - .5) * 3) - 69) / 12) / SR) % 1
    lp += (((.7 if ph < .3 else -.3) * .45 if on else 0) - lp) * .5
    out.append(int(32767 * (lp + random.uniform(-.0006, .0006))))
w = wave.open(os.path.join(D, 'in.wav'), 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(b''.join(struct.pack('<hh', v, v) for v in out)); w.close()
# a sustained tone of yours over a beat that is silent, with PUMP 100 for YOU or for LOOP 1
PUMP = 'wait 3000\nturn PRESET 16\ntap SEQ\nturn K1 5\nturn K2 -99 30\ntap SEQ\npress EDIT\nwait 100\nturn K1 99 20\nturn K4 %d\nrelease EDIT\nwait 800\nexpect Mh %d\ntap PLAY\nkey 5 down\nwait 1000\nwav pump%d.wav\nwait 3000\nwavstop\n'
bad = []
with ThreadPoolExecutor(2) as ex: bad += sum(ex.map(run, [
    ('modem', 'turn PRESET 13 200\nwait 100\nexpect preset 14\nwav modem.wav\nkey 3 down\nwait 6000\nkey 3 up\nwait 300\nwavstop\n'),
    ('long', 'usbh plug Toy_Card card\nwait 5000\nturn PRESET 16\nwait 100\nexpect preset 17\ntap SEQ\nturn SELECT 3\nexpect tt 3\ntap REC\nwait 2500\nexpect te 1\nusb_play in.wav\nwait 4000\nusb_play off\nwait 200\ntap REC\nwait 300\ntap PLAY\nwait 500\ntap PLAY\nwav back.wav\nwait 5000\nwavstop\n'),
    ('pump_you', PUMP % (3, 3, 3)), ('pump_loop', PUMP % (1, 1, 1))]), [])
# 1: a click is a spike by itself: as loud as a note, and over within 36 ms (a note here is 80 ms)
x = sound('modem.wav')[:SR * 59 // 10]; k = 529; level = [max(map(abs, x[i:i + k])) for i in range(SR // 10 // k * k, len(x) - k, k)]; loud = [v > .1 for v in level]; runs = []; n = 0
loud = [v or 0 < i < len(loud) - 1 and loud[i - 1] and loud[i + 1] for i, v in enumerate(loud)]     # (a gap of one is none)
for i, v in enumerate(loud + [False]):
    if v: n += 1
    elif n: runs.append((i - n, n)); n = 0
notes, clicks = sum(n > 4 for _, n in runs), sum(n <= 3 and a > 0 and a + n < len(level) and max(level[a - 1], level[a + n]) < .04 for a, n in runs)        # (by itself: it is quiet on both sides; not a soft note's top, nor one the clip cuts)
print('preset 14: %d notes, %d clicks' % (notes, clicks))
if clicks or notes < 20: bad.append('preset 14 clicks')
# 2: the pitch, by how alike the sound is a period later
x = sound('back.wav'); got = []
for at in range(0, len(x) - 1000, 441):
    a = x[at:at + 400:2]; p = sum(v * v for v in a)
    if p < .002: continue
    q = [sum((u - v) ** 2 for u, v in zip(a, x[at + l:at + l + 400:2])) for l in range(120, 220)]; j = min(range(1, 99), key=lambda j: q[j])
    f = .5 * (q[j - 1] - q[j + 1]) / (q[j - 1] - 2 * q[j] + q[j + 1]) if q[j] < .4 * p and q[j - 1] - 2 * q[j] + q[j + 1] > 0 else None
    if f is not None: got.append((at / SR, 69 + 12 * math.log2(SR / (120 + j + f) / 440)))
t0 = got[0][0]; mid = [m for t, m in got if t0 + 1.2 < t < t0 + 3.2]; mean = sum(mid) / len(mid); wide = math.sqrt(2 * sum((m - mean) ** 2 for m in mid) / len(mid))
turns = sum((a - mean) * (b - mean) < 0 for a, b in zip(mid, mid[1:])) / 2 / 2.0
print('a vibrato in LONG: played %.2f semitones each way, %.1f a second; comes back %.2f, %.1f a second' % (DEPTH, RATE, wide, turns))
if not .2 < wide < .45 or abs(turns - RATE) > 1: bad.append('the vibrato in LONG')
# 3: how far the tone goes down
def dip(f): x = sound(f); l = sorted(max(map(abs, x[i:i + 882])) for i in range(0, len(x) - 882, 882)); return l[len(l) // 50] / l[-1]
you, other = dip('pump3.wav'), dip('pump1.wav')
print('PUMP: you go down to %.2f when it pushes YOU, %.2f when LOOP 1' % (you, other))
if you > .5 or other < .9: bad.append('whom PUMP pushes')
for b in bad: print('FAIL', b)
if bad: raise SystemExit(1)
print('sounds: all passed')
