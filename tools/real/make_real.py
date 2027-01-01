#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The data of the measured instruments (app/dsp/real_NAME.h) from real recordings, all CC0, by Versilian Studios:
  violin, trombone          VSCO 2 Community Edition, github.com/sgossner/VSCO-2-CE at 440300901dfe9275fd84e0b7763af1f8443ae62e
  sax             a tenor, from the VCSL, github.com/sgossner/VCSL at c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e
    python3 tools/real/make_real.py violin|sax|trombone VSCO-2-CE VCSL        (the two libraries' folders)
For each pitch, played loud and soft: how strong each harmonic is, every 10 ms, for the start of the note and 1.28 s of
it held (the trombone: 0.64 s; made to loop), the player's vibrato taken out of it: an Otamatone has its own. And what is left when the harmonics
are taken away, the bow on the string or the breath: three starts, and some of it held (the violin's: only the starts, for its held noise is made: bow_hiss in real.c)."""
import sys, os
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly, firwin, fftconvolve
NAME, VSCO, VCSL = sys.argv[1:4]
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), f'../../app/dsp/real_{NAME}.h')
V = VSCO + '/Strings/Solo Violin/Arco Vib/LLVln_ArcoVib_%s_%s.wav'
B = VSCO + '/Brass/Tenor Trombone/sus/tenortbn_sus_%s_v%d_1.wav'
T = VCSL + '/Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato/BrettTenor_NV_Main_%s_vl%d_rr1.wav'
# pitch (MIDI), the loud recording, the soft one; the most harmonics; the notes whose starts are kept; whose held noise
SET = {
    'violin': ([(m, V % (n, 'f'), V % (n, 'p')) for n, m in (('G3', 55), ('A3', 57), ('C4', 60), ('E4', 64), ('G4', 67), ('A4', 69),
               ('C5', 72), ('E5', 76), ('G5', 79), ('A5', 81), ('C6', 84), ('E6', 88), ('G6', 91), ('A6', 93), ('C7', 96))], 56, (57, 69, 81), 69),
    'sax': ([(m, T % (n, 3), T % (n, 2)) for n, m in (('G#1', 44), ('C2', 48), ('E2', 52), ('G#2', 56), ('C3', 60), ('E3', 64),
             ('G#3', 68), ('C4', 72), ('E4', 76), ('G#4', 80), ('C5', 84), ('E5', 88))], 84, (52, 64, 76), 64),
    'trombone': ([(m, B % (n, 3), B % (n, 2)) for n, m in (('A#1', 46), ('F2', 53), ('C3', 60), ('F3', 65))], 56, (46, 53, 65), 60),
}
B_LOOP = {'trombone': 64}
NOTES, CAP, STARTS, HELD = SET[NAME]
# how the held part is kept (real.c): 0 every frame; 1 every other, a line between them (a sax is that steady: 44 dB under the
# note is what it costs); 2 the ones between too, as corrections of 4 bits (a violin flickers faster)
KEEP = {'sax': 1, 'violin': 2}.get(NAME, 0)
FIX = np.array([-40, -24, -15, -10, -6, -4, -2, -1, 0, 1, 2, 4, 7, 12, 20, 34])         # as real.c's
SR, HOP = 44100, 441
ATT, LOOP, XF = 32, B_LOOP.get(NAME, 128), 24            # frames
def load(path):
    sr, x = wavfile.read(path)
    x = x.astype(float) / (32768 if x.dtype == np.int16 else 2 ** 31)
    if x.ndim > 1: x = x[:, np.argmax((x ** 2).sum(0))]
    return resample_poly(x, 147, 160) if sr == 48000 else x
def lowpass(z, cut):
    n = int(SR / cut * 3.3) | 1
    return fftconvolve(z, firwin(n, cut, fs=SR), 'same')
def analyse(x, f, nh, upto):
    """phase of the fundamental as it really ran, then each harmonic's complex strength against it"""
    x = x[:int(upto * SR)]
    t = np.arange(len(x)) / SR
    num = np.zeros(len(x)); den = np.zeros(len(x)) + 1e-12
    for h in range(1, min(nh, 5) + 1):
        z = lowpass(x * np.exp(-2j * np.pi * f * h * t), min(f * .42, 25 * h + 25))
        d = np.angle(z[1:] * np.conj(z[:-1])) * SR / (2 * np.pi) / h
        w = np.abs(z[1:]) ** 2
        num[1:] += lowpass(d * w, 30); den[1:] += np.maximum(lowpass(w, 30), 0)
    dev = np.clip(num / den, -f * .06, f * .06)
    ph = 2 * np.pi * np.cumsum(f + dev) / SR
    A = [2 * lowpass(x * np.exp(-1j * h * ph), min(f * .45, 60)) for h in range(1, nh + 1)]
    res = x - sum(np.real(a * np.exp(1j * h * ph)) for h, a in enumerate(A, 1))
    return np.abs(np.array(A)), dev, res
def onset(x):
    n = 220
    e = np.sqrt(np.convolve(x ** 2, np.ones(n) / n, 'same'))
    return max(0, int(np.argmax(e > .12 * np.percentile(e, 90))) - 200)
def rms(a): return np.sqrt((a ** 2).sum(0) / 2)
def looped(a, start):
    """LOOP frames from start whose end runs into their beginning"""
    b = a[..., start:start + LOOP + XF].copy()
    w = np.arange(XF) / XF
    b[..., LOOP - 0:LOOP + XF] = b[..., LOOP:LOOP + XF]
    out = b[..., :LOOP].copy()
    out[..., :XF] = out[..., :XF] * w + b[..., LOOP:LOOP + XF] * (1 - w)
    return out
def steady(a):
    """the held part with its vibrato gone: each harmonic swells and fades with it, 3.5 to 9 times a second, and twice that"""
    L = np.log(np.maximum(a, 1e-6))
    F = np.fft.rfft(L, axis=1)
    hz = np.fft.rfftfreq(a.shape[1], HOP / SR)
    F[:, (hz > 3.2) & (hz < 9)] = 0
    F[:, (hz >= 9) & (hz < 15)] *= .35
    return np.exp(np.fft.irfft(F, a.shape[1], axis=1))
def even(a, keep=.4):
    """the violin's held part, that goes round and round: as loud all the way, and its harmonics' slow drift made less, or it is
    heard as a swelling every 1.28 s"""
    F = np.fft.rfft(np.log(np.maximum(a, 1e-6)), axis=1)
    hz = np.fft.rfftfreq(a.shape[1], HOP / SR)
    F[:, (hz > 0) & (hz < 3.2)] *= keep
    b = np.exp(np.fft.irfft(F, a.shape[1], axis=1))
    return b * np.sqrt((a ** 2).sum(0).mean()) / np.sqrt((b ** 2).sum(0))
def best_loop(a, dev, lo, hi):
    """where to begin: steady, and alike at both ends, the vibrato too"""
    r = rms(a); L = 20 * np.log10(a + 1e-7)
    c = []
    for s in range(lo, hi):
        k = np.arange(XF)
        c.append((np.abs(L[:6, s + k] - L[:6, s + k + LOOP]).mean() + 25 * np.abs(dev[s + k] - dev[s + k + LOOP]).mean()
                  + 40 * r[s:s + LOOP + XF].std() / r[s:s + LOOP + XF].mean(), s))
    return min(c)[1]
tables, info = [], []
noise_att, noise_hold = [], None
for m, *files in NOTES:
    f = 440 * 2 ** ((m - 69) / 12)
    nh = int(min(CAP, 11500 / f))
    out = {}
    for dyn, path in zip('fp', files):
        x = load(path)
        x = x[onset(x):]
        A, dev, res = analyse(x, f, nh, 6.5)
        a = A[:, ::HOP]; cents = 1200 * np.log2(1 + dev[::HOP] / f)
        T = a.shape[1]
        s = best_loop(a, cents / 100, 45 if dyn == 'f' else 150, max(152, min(T - LOOP - XF - 5, 420)))
        base = np.median(cents[s:s + LOOP])
        lv = np.median(rms(a)[s:s + LOOP])
        out[dyn] = steady(looped(a, s) / lv)
        if NAME == 'violin': out[dyn] = even(out[dyn])         # (v0.0.15's was made from v0.0.14's data, not from the recordings anew)
        if dyn == 'f':
            j = np.arange(8) / 8                               # the start runs into the held part
            at = a[:, :ATT] / lv
            at = np.minimum(at, 1.6 * np.maximum(at, 1e-9) / np.maximum(1, rms(at)))
            at[:, ATT - 8:] = at[:, ATT - 8:] * (1 - j) + out['f'][:, :1] * j
            out['a'] = at
            if m in STARTS: noise_att.append(res[:int((.12 if LOOP < 128 else .18) * SR)] / lv)
            if m == HELD: noise_hold = res[s * HOP:s * HOP + int((.5 if LOOP < 128 else .8) * SR)] / lv
            nl = 20 * np.log10(np.sqrt((res[s * HOP:(s + LOOP) * HOP] ** 2).mean()) / lv)
        info.append((m, dyn, s, base, np.ptp(cents[s:s + LOOP]) / 2))
    F = np.concatenate([out['a'], out['f']], 1)
    q = lambda v: np.clip(np.round((20 * np.log10(v + 1e-9) + 72) * 3), 0, 255).astype(np.uint8)
    tables.append((m, nh, q(F), q(out['p'])))
    print(f'{m} {f:7.1f} Hz {nh:2d} harmonics; loud from {info[-2][2] / 100:.2f} s, tuned {info[-2][3]:+.0f} c, vibrato +-{info[-2][4]:.0f} c;'
          f' soft from {info[-1][2] / 100:.2f} s, +-{info[-1][4]:.0f} c; bow noise {nl:.0f} dB')
def pcm(x, peak):
    y = resample_poly(x, 1, 2)
    return np.clip(np.round(y / peak * 127), -127, 127).astype(int)
k = int(.12 * SR); w = np.arange(k) / k
h = noise_hold.copy(); L = len(h) - k; h[:k] = h[:k] * np.sqrt(w) + h[L:] * np.sqrt(1 - w); h = h[:L]
for a in noise_att: a[-1500:] *= np.linspace(1, 0, 1500)
pa = max(np.abs(resample_poly(a, 1, 2)).max() for a in noise_att); ph = np.abs(resample_poly(h, 1, 2)).max()
ATN = [pcm(a, pa) for a in noise_att]; HN = pcm(h, ph)
def held(A):
    """a held part (harmonics, frames) as the bytes kept"""
    A = A.T.astype(int); K = LOOP // 2
    if not KEEP: return list(A.reshape(-1))
    if KEEP == 1:                                           # the best points for the lines between them
        a = np.where(A > 0, 10 ** ((A / 3 - 72) / 20), 0); M = np.zeros((LOOP, K))
        for i in range(LOOP): M[i, i // 2] += 1 - i % 2 / 2; M[i, (i // 2 + 1) % K] += i % 2 / 2
        c = np.maximum(np.linalg.lstsq(M, a, rcond=None)[0], 0)
        return list(np.clip(np.round((20 * np.log10(c + 1e-9) + 72) * 3), 0, 255).astype(int).reshape(-1))
    E = A[::2]; mid = (E + np.roll(E, -1, 0) + 1) >> 1
    # (heard as strengths, so the nearest as a strength; what is too weak to count comes out right enough)
    got = np.clip(mid[..., None] + FIX, 0, 255); c = np.argmin(np.abs(10.0 ** (got / 60) - 10.0 ** (A[1::2] / 60)[..., None]), -1)
    if c.shape[1] & 1: c = np.concatenate([c, np.zeros((K, 1), int)], 1)
    return list(E.reshape(-1)) + list((c[:, ::2] | c[:, 1::2] << 4).reshape(-1))
def arr(name, v, ty):
    v = [int(i) for i in v]
    return f'static const {ty} {NAME}_{name}[{len(v)}] = {{\n' + '\n'.join(','.join(map(str, v[i:i + 40])) + ',' for i in range(0, len(v), 40)) + '\n};\n'
with open(OUT, 'w') as o:
    o.write('/* SPDX-License-Identifier: GPL-3.0-only. Made by tools/real/make_real.py from recordings by Versilian Studios (CC0): do not edit. */\n')
    offf = offp = 0; z = []; ff = []; pp = []
    for m, nh, A, P in tables:
        z.append(f'{{{m}, {nh}, {offf}, {offp}}}')
        ff += list(A[:, :ATT].T.reshape(-1)) + held(A[:, ATT:]); pp += held(P); offf = len(ff); offp = len(pp)
    o.write(f'static const zone_t {NAME}_z[{len(z)}] = {{' + ', '.join(z) + '};\n')
    o.write(arr('f', ff, 'uint8_t') + arr('p', pp, 'uint8_t'))
    made = NAME == 'violin'
    o.write(arr('na', np.concatenate(ATN), 'int8_t') + ('' if made else arr('nh', HN, 'int8_t')))
    b = [(STARTS[0] + STARTS[1]) / 2, (STARTS[1] + STARTS[2]) / 2]
    o.write(f'static const real_t REAL_{NAME.upper()} = {{{NAME}_z, {NAME}_f, {NAME}_p, {NAME}_na, {0 if made else NAME + "_nh"}, {len(z)}, {LOOP}, {len(ATN[0])}, {0 if made else len(HN)}, '
            f'{pa / 127:.6f}f, {0 if made else f"{ph / 127:.6f}f"}, {b[0]}f, {b[1]}f, {KEEP}}};\n')
size = len(ff) + len(pp) + sum(map(len, ATN)) + (0 if made else len(HN))
print(f'{size / 1024:.0f} KB; noise gains {pa:.3f} {ph:.3f}')
