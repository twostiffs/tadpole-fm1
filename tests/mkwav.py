# SPDX-License-Identifier: GPL-3.0-only
"""A made-up Otamatone on a sound card's input: a buzzy pulse that slides between notes. Twinkle, 8 times over."""
import math, random, struct, sys, wave
SR = 44100
tune = [(60, 1), (60, 1), (67, 1), (67, 1), (69, 1), (69, 1), (67, 2)]
out, ph, m = [], 0.0, 60.0
random.seed(1)
lp = 0.0
reps = int(sys.argv[2]) if len(sys.argv) > 2 else 8
for r in range(reps):
    for note, beats in tune:
        n = int(SR * .34 * beats); on = int(n * .86)
        for i in range(n):
            m += (note - m) * .0006
            ph = (ph + 440 * 2 ** ((m - 69) / 12) / SR) % 1
            x = (.7 if ph < .3 else -.3) * .45 if i < on else 0
            lp += (x - lp) * .5
            out.append(int(32767 * (lp + random.uniform(-.0006, .0006))))
w = wave.open(sys.argv[1], 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
w.writeframes(b''.join(struct.pack('<hh', v, v) for v in out)); w.close()
