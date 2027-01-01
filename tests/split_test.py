# SPDX-License-Identifier: GPL-3.0-only
"""SOUND OUT: SPLIT, in the simulator: you are heard from the sound card alone, the drums and the loops from the FM-1 alone; with no card all is from the FM-1. After tools/build.sh --host: python3 tests/split_test.py"""
import array, os, subprocess, wave
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(R, 'build', 'sim', 'split')
os.makedirs(D, exist_ok=True)
T = '''usb unplug
master 4096
wait 1500
%s
wait 5000
expect z 1
turn PRESET -1
tap GLO
turn SELECT -9 60
turn K1 %d
expect out %d
tap GLO
tap SEQ
turn K1 1
tap SEQ
tap SEQ
wait 300
%s
wait 200
wav %s
%s
wait 2500
wavstop
'''
def level(x):                            # of each piece of 50 ms
    n = 2 * 2205
    return [(sum(v * v for v in x[a:a + n:5]) / (n / 5)) ** .5 for a in range(0, len(x) - n, n)]
def run(name, card, out, before, keys):
    s = T % ('usbh plug Toy_Card card' if card else 'wait 10', out, out, before, name + '.wav', keys)
    open(os.path.join(D, name + '.txt'), 'w').write(s)
    c = os.path.join(D, name + '.raw')
    if os.path.exists(c): os.remove(c)
    p = subprocess.run([os.path.join(R, 'app/build/host/tadpole_host'), name + '.txt', '.'], cwd=D, env={**os.environ, 'FM1B_FLASH': '', 'FM1_CARD': c}, capture_output=True, text=True)
    assert p.returncode == 0, p.stdout
    w = wave.open(os.path.join(D, name + '.wav')); b = w.readframes(w.getnframes()); k = w.getsampwidth()
    here = level([int.from_bytes(b[i:i + k], 'little', signed=True) / 2 ** (8 * k - 1) for i in range(0, len(b), k)])
    raw = array.array('i'); there = [0.0]
    if os.path.exists(c): raw.frombytes(open(c, 'rb').read()); n = len(here) * 4410; there = level([v / 2 ** 23 for v in raw[-n:]])
    return max(here), max(there), sum(here) / len(here), sum(there) / len(there)
K, P = 'key 5 down', 'tap PLAY'
a = {n: run(n, *x) for n, x in dict(you=(1, 2, '', K), drums=(1, 2, P, ''), both=(1, 2, P, K), no_card=(0, 2, P, K), no_card_you=(0, 2, '', K), ota=(1, 1, P, K), fm1=(1, 0, P, K)).items()}
for n, v in a.items(): print('%-12s FM-1 %.4f  the card %.4f' % (n, v[2], v[3]))
assert a['you'][0] < 1e-3 < .01 < a['you'][1], 'you: from the card alone'
assert a['drums'][1] < 1e-3 < .01 < a['drums'][0], 'the drums: from the FM-1 alone'
assert abs(a['both'][2] / a['drums'][2] - 1) < .2 and abs(a['both'][3] / a['you'][3] - 1) < .2, 'both: each where it is'
assert a['no_card'][2] > a['drums'][2] and a['no_card_you'][0] > .01, 'no card: all of it here'
assert a['ota'][0] < 1e-3 and a['ota'][3] > .01 and a['fm1'][2] > .01 and a['fm1'][1] < 1e-3, 'the other two as ever'
print('SPLIT: all passed')
