# SPDX-License-Identifier: GPL-3.0-only
"""Slides in a loop: a made-up Otamatone slides, with a vibrato and a fall, into a sound card; it goes into a loop, FREE and SYNCED; then the loop sounds by itself, and the pitch of that is measured
against what was played. A slot keeps it. After tools/build.sh --host: python3 tests/slide_test.py"""
import math, os, random, struct, subprocess, wave
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(R, 'build', 'sim', 'slide')
os.makedirs(D, exist_ok=True)
HOST = os.path.join(R, 'app', 'build', 'host', 'tadpole_host')
SR = 44100

def way(t):                              # the pitch, t seconds in; None: silent
    if t < .5: return 60
    if t < .9: return 60 + 7 * (t - .5) / .4
    if t < 1.7: return 67 + .4 * math.sin(2 * math.pi * 5 * (t - .9))
    if t < 1.9: return 67 - 5 * (t - 1.7) / .2
    if t < 2.3: return 62
    if t < 2.5: return None
    if t < 2.8: return 64 + 2 * (t - 2.5) / .3        # (a scoop that never rests)
    if t < 3.1: return 66 - 6 * (t - 2.8) / .3
    return None
random.seed(1); ph = lp = 0.0; out = []
for i in range(int(SR * 3.4)):
    m = way(i / SR)
    ph = (ph + 440 * 2 ** (((m or 60) - 69) / 12) / SR) % 1
    lp += (((.7 if ph < .3 else -.3) * .45 if m else 0) - lp) * .5
    out.append(int(32767 * (lp + random.uniform(-.0006, .0006))))
w = wave.open(os.path.join(D, 'slide.wav'), 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
w.writeframes(b''.join(struct.pack('<hh', v, v) for v in out)); w.close()

def run(name, script, flash=''):
    open(os.path.join(D, name + '.txt'), 'w').write(script)
    p = subprocess.run([HOST, name + '.txt', '.'], cwd=D, env={**os.environ, 'FM1B_FLASH': flash}, capture_output=True, text=True)
    if p.returncode: raise SystemExit(p.stdout + p.stderr)
    return p.stdout

def pitch(name):                         # [(s, MIDI)], as it was played: by how alike it is so many samples later
    w = wave.open(os.path.join(D, name)); sr, ch, sw = w.getframerate(), w.getnchannels(), w.getsampwidth(); raw = w.readframes(w.getnframes())
    x = [int.from_bytes(raw[i:i + sw], 'little', signed=True) / 2 ** (8 * sw - 1) for i in range(0, len(raw), ch * sw)]
    got = []
    for at in range(0, len(x) - 1000, 441):
        a = x[at:at + 340:2]; e = sum(v * v for v in a)
        if e < .002: got.append((at / sr, None)); continue
        d = [sum((p - q) ** 2 for p, q in zip(a, x[at + l:at + l + 340:2])) for l in range(90, 300)]
        k = next((i for i in range(1, len(d) - 1) if d[i] < .12 * e and d[i] <= d[i - 1] and d[i] <= d[i + 1]), None)
        if k is None: continue
        y0, y1, y2 = d[k - 1:k + 2]; f = .5 * (y0 - y2) / (y0 - 2 * y1 + y2) if y0 - 2 * y1 + y2 > 0 else 0
        got.append((at / sr, 69 + 12 * math.log2(sr / (90 + k + f) / 440)))
    return got

def off(got):                            # how far from what was played, once they are laid side by side: (typical, at most but for a twentieth), semitones
    best = (9, 9, 0)
    for ms in range(0, 7000, 10):
        d = sorted(abs(m - way(t - ms / 1000)) for t, m in got if m and 0 <= t - ms / 1000 < 3.1 and way(t - ms / 1000))
        if len(d) > 150 and d[len(d) // 2] < best[0]: best = (d[len(d) // 2], d[len(d) * 19 // 20], ms)
    return best
START = '''usb unplug
master 4096
wait 1500
usbh plug Toy_Card card
wait 5000
turn PRESET 16
wait 100
expect preset 17
press PLAY
spin K1 -32
expect bpm 88
release PLAY
tap SEQ
turn SELECT 1
turn K1 1
wait 40
expect tn 32
'''
for free in 1, 0:
    run('rec', START + ('turn K4 1\nwait 40\nexpect tg 1\n' if free else 'expect tg 0\n') + '''tap REC
wait 3400
usb_play slide.wav
wait 3500
usb_play off
wait 3400
expect te 0
wav loop.wav
wait 9000
wavstop
tap PLAY
wait 300
tap SAVE
tap SAVE
wait 3000
flash_dump slot.bin
''')
    mid, most, at = off(pitch('loop.wav'))
    print(f'a slide in a loop, {"FREE" if free else "SYNCED"}: {mid:.2f} semitones off, but for a twentieth {most:.2f}')
    assert mid < .12 and most < (.5 if free else .8), 'the slides are not there'
    run('load', '''usb unplug
master 4096
wait 6000
tap SEQ
tap SEQ
tap SAVE
tap SAVE
wait 300
tap PLAY
wait 300
wav loaded.wav
wait 9000
wavstop
''', 'slot.bin')
    mid, most, at = off(pitch('loaded.wav'))
    print(f'  and out of a slot: {mid:.2f}, {most:.2f}')
    assert mid < .12 and most < .8, 'a slot loses them'
    d = open(os.path.join(D, 'slot.bin'), 'rb').read()
    size = [struct.unpack_from('<I', d, at + 12)[0] for at in range(0, len(d) - 32, 256) if struct.unpack_from('<IH', d, at) == (0x30583058, 3)]
    assert 3756 in size, size
