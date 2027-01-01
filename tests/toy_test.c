/* SPDX-License-Identifier: GPL-3.0-only */
/* The engine on the PC: a made-up Otamatone (a buzzy pulse that slides) in, what the ear makes of it out. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "toy.c"
#define N 256
static int16_t eb[TOY_FX * TOY_MEM];
static int fails;
static double ph;
static uint32_t ns = 1;
static void src(int32_t *in, double hz, double amp, double hiss, int shape, int left_only)
{
    for (int i = 0; i < N; i++) {
        double x;
        ph += hz / TOY_SR; ph -= floor(ph);
        x = shape == 0 ? (ph < 0.3 ? 0.7 : -0.3) : shape == 1 ? 2 * ph - 1 : shape == 2 ? sin(2 * M_PI * ph) : (ph < 0.5 ? 1 : -1);
        x = x * amp + hiss * noise(&ns);
        if (x > 1) x = 1; if (x < -1) x = -1;
        in[2 * i] = (int32_t)(x * 8388607); in[2 * i + 1] = left_only ? 0 : in[2 * i];
    }
}
/* the work in parts, side by side: `toy_test PART` does one of them, without it all */
#define PARTS 13
static int part = -1;
static int on(int p) { return part < 0 || part == p; }
static void check(const char *w, int ok) { if (!ok) { printf("FAIL %s\n", w); fails++; } }
static float P1(int fx, float x) { return fx == FX_DELAY || fx == FX_TAPE || fx == FX_TREM ? toy_time((int)(x * (TOY_TIMES - 1))) : x; }
static void one(toy_ctl_t *c, int fx, float a, float b) { c->route = TOY_PLACE(0, fx, 0) | TOY_PLACE(1, 0, 1) | TOY_PLACE(2, 0, 2); c->amount[0] = a; c->p1[0] = P1(fx, b); c->p2[0] = .5f; }
int main(int argc, char **argv)
{
    static toy_ctl_t c; static int32_t in[2 * N], out[2 * N]; toy_status_t s;
    static const char *SH[] = {"pulse", "saw", "sine", "square"};
    if (argc > 1 && ((part = atoi(argv[1])) < 0 || part >= PARTS)) return 2;
    toy_init(eb);
    c.mix = 1; c.held_level = c.you_level = 1; c.v1 = 0.5f; c.cut = 1; c.beat_len = TOY_SR / 2; one(&c, 0, .5f, .5f); c.chord = 8 | 12 << 5 | 15 << 10 | 20 << 15;
    if (on(0)) for (int sh = 0; sh < 4; sh++) {
        double worst = 0; int late = 0, bad = 0, nn = 0;
        for (double m = 36; m <= 95; m += 1.37) {
            double hz = 440 * pow(2, (m - 69) / 12); int first = -1;
            for (int b = 0; b < 40; b++) { src(in, 0, 0, 0.0005, sh, 0); toy_process(&c, in, out, N); }
            toy_status(&s); check("quiet when released", !s.heard);
            for (int b = 0; b < 60; b++) {
                src(in, hz, 0.3, 0.0005, sh, m > 60); toy_process(&c, in, out, N); toy_status(&s);
                if (s.heard) { double e = fabs(s.heard - m); if (first < 0) first = b; if (b > first + 3) { nn++; if (e > 0.25) { if (!bad) printf("  %s %.2f heard %.2f\n", SH[sh], m, s.heard); bad++; } else if (e > worst) worst = e; } }
            }
            if (first < 0) { printf("FAIL %s: %.1f never heard\n", SH[sh], m); fails++; } else if (first > late) late = first;
        }
        printf("%-6s MIDI 36..95: worst error %.1f cents, first heard within %.0f ms, wrong %d of %d\n", SH[sh], worst * 100, (late + 1) * 5.8, bad, nn);
        check("pitch", bad == 0);
        check("in time", late <= 10);
    }
    if (on(0)) {   /* a two-octave slide in a second: how far behind? */
        double worst = 0;
        for (int b = 0; b < 40; b++) { src(in, 0, 0, 0, 0, 0); toy_process(&c, in, out, N); }
        for (int b = 0; b < 172; b++) { double m = 50 + 24.0 * b / 172; src(in, 440 * pow(2, (m - 69) / 12), .3, .0005, 0, 0); toy_process(&c, in, out, N); toy_status(&s); if (b > 10) { double e = s.heard ? fabs(s.heard - m) : 99; if (e > worst) worst = e; } }
        printf("slide, 24 semitones a second: at most %.2f semitones behind\n", worst);
        check("slide", worst < 0.7);
    }
    if (on(0)) {   /* a card's hiss, loud and soft, and mains hum: no notes */
        int h = 0;
        for (int k = 0; k < 3; k++) for (int b = 0; b < 700; b++) { src(in, 50, k == 2 ? 0.006 : 0, k == 0 ? 0.002 : k == 1 ? 0.02 : 0.001, 2, 0); toy_process(&c, in, out, N); toy_status(&s); h += s.heard > 0; }
        printf("noise and hum: %d blocks of 2100 took for a note\n", h);
        check("noise", h < 20);
    }
    static const char *SN[] = {"SAX", "STRINGS", "PAN FLUTE", "VOICE", "PLUCK", "CHIP", "SAW", "BRASS", "ORGAN", "BELL", "SINE", "SQUARE", "PIANO", "TOY PIANO", "GROWLER", "ACID"};
    static const char *FN[] = {"NONE", "DELAY", "TAPE", "LOFI", "REVERB", "GRAIN", "DRIVE", "BACK", "TREMOLO", "CHORUS", "RESONATOR", "CASSETTE", "GALAXY", "FUZZ"};
    if (on(0)) for (int k = 0; k < S_N; k++) {      /* every sound: loud enough, never broken, in tune, silent after */
        double e = 0, pk = 0, tail = 0; int cnt = 0;
        c.sound = k; one(&c, 0, 0, .5f); c.v2 = (k >= S_VOICE && k != S_ORGAN && k < S_BRASS) ? .5f : 0;
        for (int b = 0; b < 700; b++) {
            src(in, b < 300 ? 180 + b : 0, b < 300 ? .5 : 0, .0005, 0, 0);
            if (b == 100) for (int q = 0; q < 6; q++) c.ev[c.ev_w++ % TOY_EV] = (60 + 4 * q) | 256;
            if (b == 200) for (int q = 0; q < 6; q++) c.ev[c.ev_w++ % TOY_EV] = 60 + 4 * q;
            toy_process(&c, in, out, N);
            for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; if (!(fabs(x) <= 1)) { check("range", 0); return 1; } if (b > 30 && b < 95) { e += x * x; cnt++; } if (b < 95 && fabs(x) > pk) pk = fabs(x); if (b > 660) tail += fabs(x); }
        }
        printf("%-7s rms %.1f dB, peak %.2f, tail %.5f\n", SN[k], 10 * log10(e / cnt), pk, tail);
        check("loud", 10 * log10(e / cnt) > -25 && 10 * log10(e / cnt) < -14); check("ends", tail < 0.5);
    }
    if (on(1)) for (int k = 0; k < FX_N; k++) {     /* every effect: 12 s flat out, then it must die away; and it must do something */
        double e = 0, d = 0, tail = 0, pk = 0, jump = 0, last = 0; int cnt = 0;
        c.sound = S_STRINGS; c.v2 = 0; one(&c, k, 1, .5f);
        for (int b = 0; b < 5500; b++) {
            int on = b < 2100 && (b % 90) < 70;
            src(in, on ? 260 + 40 * (b / 90 % 5) : 0, on ? .5 : 0, .0005, 0, 0);
            toy_process(&c, in, out, N);
            for (int i = 0; i < N; i++) {
                double l = out[2 * i] / 8388608.0, r = out[2 * i + 1] / 8388608.0;
                if (!(fabs(l) <= 1 && fabs(r) <= 1)) { check("range", 0); return 1; }
                if (b > 200 && b < 2100) { e += l * l; cnt++; if (fabs(l) > pk) pk = fabs(l); d += l; }
                if (b > 5300) tail += l * l;
                if (b < 20 && fabs(l - last) > jump) jump = fabs(l - last);
                last = l;
            }
        }
        printf("%-8s rms %.1f dB, peak %.2f, dc %.4f, 18 s later %.0f dB\n", FN[k], 10 * log10(e / cnt), pk, d / cnt, 10 * log10(tail / (199 * N) + 1e-12));
        check("loud", 10 * log10(e / cnt) > -27); check("dc", fabs(d / cnt) < 0.02); check("dies away", 10 * log10(tail / (199 * N) + 1e-12) < -58);
        check("no click", jump < 0.35);
    }
    if (on(2) || on(3)) {   /* every setting at both ends and turned quickly between: never broken, never silent, never stuck */
        int worst = 0; double wl = 0;
        if (on(2)) for (int k = 0; k < S_N; k++) for (int q = 0; q < 5; q++) {
            double e = 0;
            c.sound = k; one(&c, 0, 0, .5f); c.v1 = q & 1; c.v2 = q >> 1 & 1;
            for (int b = 0; b < 400; b++) {
                if (q == 4) c.v1 = (b / 5) & 1, c.v2 = (b / 7) & 1;
                src(in, b < 200 ? 150 + 2 * b : 0, b < 200 ? .5 : 0, .0005, 0, 0); toy_process(&c, in, out, N);
                for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; if (!(fabs(x) <= 1)) { check("range", 0); return 1; } if (b > 30 && b < 200) e += x * x; }
            }
            e = 10 * log10(e / (169 * N)); if (e < wl) wl = e, worst = k * 10 + q;
            if (e < -29) { printf("%s, settings %d: %.1f dB\n", SN[k], q, e); check("a setting silences it", 0); }
        }
        if (on(2)) printf("voices, settings at their ends: the quietest %.1f dB (%s)\n", wl, SN[worst / 10]);
        c.sound = S_STRINGS; c.v1 = .5f; c.v2 = 0;
        for (int k = 1; k < FX_N; k++) for (int q = 0; q < 3; q++) {
            double t = 0;
            if (!on(2 + (k & 1))) continue;
            one(&c, k, 1, .5f);
            for (int b = 0; b < 5200; b++) {
                { const float v = q == 2 ? (b < 1000 ? (b / 40) & 1 : .5) : q; c.p1[0] = P1(k, v); c.p2[0] = q == 2 ? (b / 70) & 1 : q; }
                src(in, b < 1000 ? 330 : 0, b < 1000 ? .5 : 0, 0, 0, 0); toy_process(&c, in, out, N);
                for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; if (!(fabs(x) <= 1)) { check("range", 0); return 1; } if (b > 5000) t += x * x; }
            }
            t = 10 * log10(t / (199 * N) + 1e-12);
            if (t > (q != 1 ? -55 : k == FX_DELAY || k == FX_GALAXY ? -30 : k == FX_TAPE ? -40 : -55)) {      /* (REPEATS or LENGTH full: they go on for long, but they do fade) */ printf("%s, setting %d: still %.0f dB after 23 s\n", FN[k], q, t); check("a setting makes it ring on", 0); }
        }
    }
    if (on(11)) {   /* GALAXY, LENGTH and SIZE full: a minute and a half, but it ends, in nothing at all */
        double e[3] = {0}, z = 0;
        c.sound = S_STRINGS; c.v1 = .5f; c.v2 = 0; one(&c, FX_GALAXY, 1, 1); c.p2[0] = 1;
        for (int b = 0; b < 21500; b++) { src(in, b < 1000 ? 330 : 0, b < 1000 ? .5 : 0, 0, 0, 0); toy_process(&c, in, out, N);
            for (int i = 0; i < 2 * N; i++) { double x = out[i] / 8388608.0; if (!(fabs(x) <= 1)) { check("range", 0); return 1; } if (b > 900 && b <= 1000) e[0] += x * x; if (b > 6000 && b <= 6100) e[1] += x * x; if (b > 16000 && b <= 16100) e[2] += x * x; if (b > 21300) z += x * x; } }
        for (int q = 0; q < 3; q++) e[q] = 10 * log10(e[q] / (200 * N) + 1e-15);
        printf("GALAXY at its longest: %.0f dB, 29 s later %.0f, 87 s later %.0f, at last %.0f\n", e[0], e[1], e[2], 10 * log10(z / (398 * N) + 1e-15));
        check("GALAXY fades", e[1] < e[0] - 15 && e[2] < e[1] - 20 && 10 * log10(z / (398 * N) + 1e-15) < -85);
    }
    if (on(11)) {   /* OVERDRIVE: about as loud however hard it is driven; AMOUNT from none of it to all of it */
        static const int S[] = {S_SAX, S_ORGAN, S_SAW, S_SQUARE};
        double lo = 99, hi = -99, dry = 0;
        c.v1 = .5f; c.v2 = 0;
        for (int k = 0; k < 4; k++) for (int q = -1; q < 5; q++) { double e = 0; c.sound = S[k]; one(&c, q < 0 ? 0 : FX_DRIVE, 1, .5f); c.p2[0] = q * .25f;
            for (int b = 0; b < 300; b++) toy_process(&c, 0, out, N);
            c.ev[c.ev_w++ % TOY_EV] = 57 | 256; c.ev[c.ev_w++ % TOY_EV] = 61 | 256; c.ev[c.ev_w++ % TOY_EV] = 64 | 256;
            for (int b = 0; b < 200; b++) { toy_process(&c, 0, out, N); if (b > 60) for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; e += x * x; } }
            c.ev[c.ev_w++ % TOY_EV] = 57; c.ev[c.ev_w++ % TOY_EV] = 61; c.ev[c.ev_w++ % TOY_EV] = 64;
            e = 10 * log10(e / (139 * N)); if (q < 0) { dry = e; continue; } e -= dry; if (e < lo) lo = e; if (e > hi) hi = e; }
        printf("OVERDRIVE, a chord, GAIN 0 .. 100: %.1f .. %.1f dB of the dry sound\n", lo, hi);
        check("GAIN keeps the loudness", lo > -2.5 && hi < 5);
    }
    if (on(11)) {   /* FUZZ: about as loud as the dry sound at any GAIN; and a hissing tape before it doesn't keep it roaring */
        static const int S[] = {S_SAX, S_STRINGS, S_ORGAN, S_SAW, S_GROWLER};
        double lo = 99, hi = -99, dry = 0, end = 0;
        c.v1 = .5f; c.v2 = 0;
        for (int k = 0; k < 5; k++) for (int q = -1; q < 5; q++) { double e = 0; c.sound = S[k]; one(&c, q < 0 ? 0 : FX_FUZZ, 1, .3f); c.p2[0] = q * .25f;
            for (int b = 0; b < 300; b++) toy_process(&c, 0, out, N);
            c.ev[c.ev_w++ % TOY_EV] = 57 | 256; c.ev[c.ev_w++ % TOY_EV] = 61 | 256; c.ev[c.ev_w++ % TOY_EV] = 64 | 256;
            for (int b = 0; b < 200; b++) { toy_process(&c, 0, out, N); if (b > 60) for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; e += x * x; } }
            c.ev[c.ev_w++ % TOY_EV] = 57; c.ev[c.ev_w++ % TOY_EV] = 61; c.ev[c.ev_w++ % TOY_EV] = 64;
            e = 10 * log10(e / (139 * N)); if (q < 0) { dry = e; continue; } e -= dry; if (e < lo) lo = e; if (e > hi) hi = e; }
        c.route = TOY_PLACE(0, FX_TAPE, 0) | TOY_PLACE(1, FX_FUZZ, 1) | TOY_PLACE(2, 0, 2); c.amount[0] = c.amount[1] = 1; c.p1[0] = 16000; c.p2[0] = .5f; c.p1[1] = 0; c.p2[1] = 1;
        c.ev[c.ev_w++ % TOY_EV] = 57 | 256; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N); c.ev[c.ev_w++ % TOY_EV] = 57;
        for (int b = 0; b < 4300; b++) { toy_process(&c, 0, out, N); if (b > 4100) for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.0; end += x * x; } }
        end = 10 * log10(end / (199 * N) + 1e-15);
        printf("FUZZ, a chord, GAIN 0 .. 100: %.1f .. %.1f dB of the dry sound; after a tape, 25 s later %.0f dB\n", lo, hi, end);
        check("FUZZ keeps the loudness", lo > -4 && hi < 5); check("FUZZ falls silent", end < -70);
    }
    if (on(11)) {   /* SELECT at 0: dry, whatever an LFO does to an effect's AMOUNT; half way: half of it; and back again */
        enum { LONG = 240 * 2 * N };
        float *keep = mmap(0, 2 * LONG * sizeof *keep, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        double off = -999; int worst = 0;
        toy_init(eb); c.sound = S_SINE; c.v1 = c.v2 = 0;
        for (int fx = 1; fx < FX_N; fx++) {
            double wet[3];
            for (int m = 0; m < 3; m++) {
                double d = 0, e = 0;
                for (int pass = 0; pass < 2; pass++) {   /* each from the same beginning, in a process of its own: what is random is the same then */
                    int st = 0; pid_t kid = fork();
                    if (!kid) {
                        one(&c, pass ? fx : 0, .4f, .5f); c.p2[0] = .6f; c.mix = m * .5f; c.lfo[0] = (lfo_t){T_FX, W_SQUARE, 1, 0, 3};
                        for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
                        c.ev[c.ev_w++ % TOY_EV] = 60 | 256;
                        for (int b = 0; b < 240; b++) { toy_process(&c, 0, out, N); for (int i = 0; i < 2 * N; i++) keep[pass * LONG + b * 2 * N + i] = out[i] / 8388608.0f; }
                        _exit(0);
                    }
                    if (kid < 0 || waitpid(kid, &st, 0) != kid || st) check("a process of its own", 0);
                }
                for (int i = 0; i < LONG; i++) { double x = keep[LONG + i] - keep[i]; d += x * x; e += keep[i] * keep[i]; }
                wet[m] = 10 * log10(d / e + 1e-15);
            }
            if (wet[0] > off) { off = wet[0]; worst = fx; }
            if (!(wet[1] > -40 && wet[1] < wet[2] + .5)) { printf("  %s: %.0f %.0f %.0f dB\n", FN[fx], wet[0], wet[1], wet[2]); check("SELECT half way is less of the effect", 0); }
        }
        printf("SELECT at 0, an LFO on an effect's AMOUNT: at most %.0f dB of the effect (%s)\n", off, FN[worst]); check("SELECT at 0 is dry", off < -100);
    }
    if (on(11)) {   /* struck, held for half a minute: nothing left of it, in no unit a number too small to count with */
        static const int S[] = {S_PLUCK, S_BELL, S_PIANO, S_TOYPIANO};
        for (int k = 0; k < 4; k++) { c.sound = S[k]; c.v1 = c.v2 = .3f; c.cut = .8f; c.route = TOY_PLACE(0, FX_LOFI, 0) | TOY_PLACE(1, FX_REVERB, 1) | TOY_PLACE(2, FX_CASS, 2); for (int q = 0; q < 3; q++) c.amount[q] = .5f, c.p1[q] = c.p2[q] = .3f;
            for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
            c.ev[c.ev_w++ % TOY_EV] = 60 | 256; for (int b = 0; b < 5200; b++) toy_process(&c, 0, out, N);
            int tiny = 0; for (int u = 0; u < 2; u++) for (int q = 0; q < 8; q++) tiny += fpclassify(fxu[0][u].fl[q]) == FP_SUBNORMAL, tiny += fpclassify(fxu[0][u].fz[q]) == FP_SUBNORMAL, tiny += fpclassify(fxu[0][u].rlp[q]) == FP_SUBNORMAL;
            if (tiny) printf("%s: %d too small\n", SN[S[k]], tiny);
            check("no numbers too small", !tiny); c.ev[c.ev_w++ % TOY_EV] = 60; }
        c.cut = 1; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
    }
    if (on(7)) {   /* times: whole beats, longer and longer, and they fit the memory; the filter: open is nothing, closed is dull, any peak is safe */
        float last = 0; double hi[3] = {0}, all[3] = {0};
        for (int t = 0; t < TOY_TIMES; t++) { float s = toy_time(t); check("times", s >= last && s < 32290); last = s; }
        one(&c, 0, 0, .5f); c.sound = S_SAW; c.v1 = c.v2 = .5f;
        for (int q = 0; q < 3; q++) {
            float p = 0;
            c.cut = q == 1 ? .5f : 1; c.reso = q == 2 ? 1 : 0;
            for (int b = 0; b < 700; b++) {
                if (q == 2) c.cut = .5 + .5 * sin(b * .03);
                src(in, 220, .5, 0, 0, 0); toy_process(&c, in, out, N);
                for (int i = 0; i < N; i++) { float x = out[2 * i] / 8388608.f; if (!(fabs(x) <= 1)) { check("filter range", 0); return 1; } if (b > 100) { all[q] += x * x; hi[q] += (x - p) * (x - p); } p = x; }
            }
        }
        printf("filter: brightness open %.4f, half %.4f; swept at full peak %.1f dB\n", hi[0] / all[0], hi[1] / all[1], 10 * log10(all[2] / (599 * N)));
        check("filter dulls", hi[1] / all[1] < .6 * hi[0] / all[0]);
        c.cut = 1; c.reso = 0;
    }
    if (on(4) || on(5) || on(6)) {   /* three at once, any of them, moved about while they sound */
        double loud = -200, late = -200; uint32_t rs;
        #define RN(n) ((rs = rs * 1664525u + 1013904223u) >> 16) % (n)
        for (int q = 0; q < 60; q++) {
            int f[3], u[3] = {0, 1, 2}; double t = 0, e = 0;
            if (!on(4 + q % 3)) continue;
            rs = 5 + 7919u * (uint32_t)q;
            for (int k = 0; k < 3; k++) f[k] = 1 + RN(FX_N - 1), c.amount[k] = .5 + .5 * (RN(100)) / 99., c.p1[k] = P1(f[k], (RN(100)) / 99.), c.p2[k] = (RN(100)) / 99.;
            if (q < FX_N - 1) f[0] = f[1] = f[2] = q + 1, c.amount[0] = c.amount[1] = c.amount[2] = 1;       /* the same one three times, full */
            c.sound = q % S_N;
            for (int b = 0; b < 6500; b++) {
                if (b < 900 && b % 40 == 0) { int i = RN(3), k = RN(3), z = u[i]; u[i] = u[k]; u[k] = z; }
                c.route = TOY_PLACE(0, f[u[0]], u[0]) | TOY_PLACE(1, f[u[1]], u[1]) | TOY_PLACE(2, f[u[2]], u[2]);
                src(in, b < 900 ? 250 + b % 200 : 0, b < 900 ? .5 : 0, 0, 0, 0); toy_process(&c, in, out, N);
                for (int i = 0; i < 2 * N; i++) { double x = out[i] / 8388608.0; if (!(fabs(x) <= 1)) { check("range", 0); return 1; } if (b > 100 && b < 900) e += x * x; if (b > 6300) t += x * x; }
            }
            e = 10 * log10(e / (799 * 2 * N)); t = 10 * log10(t / (199 * 2 * N) + 1e-12);
            if (e < (f[0] == FX_TREM && f[1] == FX_TREM && f[2] == FX_TREM ? -41 : -35)) { printf("  stack %d %d %d: only %.0f dB\n", f[0], f[1], f[2], e); check("a stack silences it", 0); }
            if (t > late) late = t; if (e > loud) loud = e;
        }
        printf("%s stacks of three, moved about: the loudest %.1f dB, 32 s later at most %.0f dB\n", part < 0 ? "60" : "20 of the 60", loud, late);
        check("a stack rings on", late < -40);
    }
    if (on(7)) {   /* clean: a sine comes out as a sine, one or three at once, and the last stage never bends it */
        for (int nn = 1; nn <= 3; nn += 2) {
            static double w[8192]; double all = 0, in3 = 0; int k0 = 0;
            c.sound = S_SINE; c.v1 = c.v2 = 0; one(&c, 0, 0, .5f);
            for (int b = 0; b < 300; b++) toy_process(&c, 0, out, N);
            for (int q = 0; q < nn; q++) c.ev[c.ev_w++ % TOY_EV] = (57 + 12 * q) | 256;
            for (int b = 0; b < 132; b++) { toy_process(&c, 0, out, N); if (b >= 100) for (int i = 0; i < N; i++) w[k0++] = out[2 * i] / 8388608.0 * (0.5 - 0.5 * cos(2 * M_PI * k0 / 8192.0)); }
            for (int q = 0; q < nn; q++) c.ev[c.ev_w++ % TOY_EV] = 57 + 12 * q;
            for (int k = 8; k < 4000; k++) { double re = 0, im = 0, hz = k * TOY_SR / 8192; int near = 0;
                for (int i = 0; i < 8192; i++) { re += w[i] * cos(2 * M_PI * k * i / 8192); im += w[i] * sin(2 * M_PI * k * i / 8192); }
                for (int q = 0; q < nn; q++) near |= fabs(hz - 220 * (1 << q)) < 35;
                all += re * re + im * im; if (!near) in3 += re * re + im * im; }
            printf("%d sine(s): what does not belong %.0f dB\n", nn, 10 * log10(in3 / all)); check("clean", in3 / all < 3.2e-5);
        }
    }
    if (on(7)) {   /* the LFOs: every target, wave and speed: in range, no harm; synced ones in step with the beats; nothing left when off */
        double q0 = 0;
        for (int to = 0; to < T_N; to++) for (int w = 0; w < W_N; w++) {
            c.sound = (to + w) % S_N; c.v1 = c.v2 = .5f; c.cut = .6f; c.reso = .8f;
            c.route = TOY_PLACE(0, 1 + (to + w) % (FX_N - 1), 0) | TOY_PLACE(1, 1 + (to + w + 3) % (FX_N - 1), 1) | TOY_PLACE(2, 1 + (to + w + 6) % (FX_N - 1), 2);
            for (int k = 0; k < 3; k++) { int fx = c.route >> (6 * k) & 15; c.amount[k] = .5f; c.p1[k] = P1(fx, .5f); c.p2[k] = .5f; }
            c.lfo[0] = (lfo_t){to, w, 1, w & 1 ? .25f : 0, 20}; c.lfo[1] = (lfo_t){to, W_SQUARE, 1, 0, 7};
            for (int b = 0; b < 260; b++) { src(in, 300, .5, .0005, 0, 0); toy_process(&c, in, out, N);
                for (int i = 0; i < 2 * N; i++) { double x = out[i] / 8388608.0; if (!(fabs(x) <= .95)) { printf("to %d wave %d: %f\n", to, w, x); check("LFO range", 0); return 1; } q0 = fmax(q0, fabs(x)); } }
        }
        printf("LFOs on everything: peak %.2f\n", q0);
        memset(c.lfo, 0, sizeof c.lfo); c.lfo[0] = (lfo_t){T_CUT, W_UP, 1, 4, 0}; c.beat = 1u << 2 | BEAT_FIRST;
        double worst = 0;
        for (int b = 0; b < 3000; b++) {     /* a clock 1 % off what was measured: still in step */
            double beat = b * N / (TOY_SR / 2 * 1.01), want = beat / 4 - floor(beat / 4), d;
            if (b && floor(beat) != floor((b - 1) * N / (TOY_SR / 2 * 1.01))) c.beat = ((c.beat >> 2) + 1) << 2 | BEAT_NEAR;
            toy_process(&c, 0, out, N); toy_status(&s); d = fabs(s.turn[0] - want); if (d > .5) d = 1 - d; if (b > 10 && d > worst) worst = d;
        }
        printf("LFO in step within %.3f of a bar\n", worst); check("in step", worst < .02);
        memset(c.lfo, 0, sizeof c.lfo); c.cut = 1; c.reso = 0;
    }
    if (on(7)) {   /* the slicer: on time, as deep as asked, no click when hard, a swell when soft, any number of steps; off: nothing */
        static float lv[1100000]; static const int LEN[] = {16, 7, 5, 1}; static const float SB[] = {.25f, 1 / 3.f, .125f, .5f};
        int nb = 4000;
        c.sound = S_SINE; c.v1 = c.v2 = 0; one(&c, 0, 0, .5f); c.beat_len = TOY_SR / 2; c.octave = 0;
        c.ev[c.ev_w++ % TOY_EV] = 76 | 256;
        for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        for (int q = 0; q < 4; q++) for (int af = 0; af < 2; af++) {
            uint32_t pat = q == 3 ? 1 : 0x6D6B; double late = 0, jump = 0, last = 0, deep = 0, open = 0; int no = 0, nd = 0; long i0 = 0;
            c.seq = pat; c.seq_len = LEN[q]; c.seq_beats = SB[q]; c.seq_amount = 1; c.seq_edge = 1; c.seq_after = af;
            for (int b = 0; b < 40; b++) toy_process(&c, 0, out, N);
            c.beat = ((c.beat >> 2) + 1) << 2 | BEAT_FIRST;
            for (int b = 0; b < nb; b++) {   /* (more than 48 beats: over the seam) */
                toy_process(&c, 0, out, N);
                for (int i = 0; i < N; i++, i0++) { double x = out[2 * i] / 8388608.0; lv[i0] = x; if (i0 && fabs(x - last) > jump) jump = fabs(x - last); last = x; }
            }
            for (long i = 8000; i < i0 - 200; i++) {
                double st = (i + N) / (TOY_SR / 2) / SB[q], f = st - floor(st); long k = (long)floor(st); int on = pat >> (k % LEN[q]) & 1;
                if (f < .3 || f > .9) continue;                                  /* (a block's grace) */
                if (on) { open += lv[i] * lv[i]; no++; } else { deep += lv[i] * lv[i]; nd++; }
            }
            open = 10 * log10(open / (no + 1) + 1e-12); deep = 10 * log10(deep / (nd + 1) + 1e-12); (void)late;
            printf("slicer, %2d steps of %.3f, %s: open %.1f dB, shut %.0f dB, steepest %.3f\n", LEN[q], SB[q], af ? "after" : "before", open, nd ? deep : -120., jump);
            check("slicer open", open > -21); check("slicer shut", !nd || deep < -60); check("slicer clicks", jump < .025);
        }
        {   /* half as deep, soft: never shut, never a jump */
            double lo = 9, hi = 0, w = 0; c.seq = 0x5555; c.seq_len = 16; c.seq_beats = .5f; c.seq_amount = .5f; c.seq_edge = 0; c.seq_after = 0;
            for (int b = 0; b < 600; b++) { toy_process(&c, 0, out, N); w = 0; for (int i = 0; i < N; i++) w += pow(out[2 * i] / 8388608.0, 2); w = sqrt(w / N); if (b > 100) { lo = fmin(lo, w); hi = fmax(hi, w); } }
            printf("slicer, soft and half: %.2f of the loudest at the least\n", lo / hi); check("slicer half", lo / hi > .45 && lo / hi < .56);
        }
        c.seq_amount = 0; c.ev[c.ev_w++ % TOY_EV] = 76;
    }
    if (on(7)) {   /* the scales: in order, within the octave; every note goes to one of them, a wobble between two does not flicker */
        for (int k = 0; k < NSCALE; k++) for (int q = 0; q < SCALE[k].n; q++) check("scale", SCALE[k].at[q] >= (q ? SCALE[k].at[q - 1] + .4f : 0) && SCALE[k].at[q] < 12);
        for (c.scale = 0; c.scale < NSCALE; c.scale++) for (c.root = 0; c.root < 12; c.root++) {
            float was = 0, last = 0, soft = 0; int moves = 0;
            for (float x = 24; x < 100; x += .037f) {
                float y = snapped(&c.way, x, 1, 0), z = snapped(&c.way, x, .6f, 0), rel = fmodf(y - c.root + 1200, 12); int in = 0;
                for (int q = 0; q < SCALE[c.scale].n; q++) in |= fabsf(rel - SCALE[c.scale].at[q]) < .01f;
                check("in the scale", in); check("near", fabsf(x - y) <= 2.6f);
                check("soft goes up with it", z >= soft - .001f); check("soft has no steps", x < 24.1f || z - soft < .3f); soft = z;
            }
            for (int q = 0; q < 200; q++) { float y = snapped(&c.way, 60.5f + .1f * sinf(q), 1, &was); if (q && y != last) moves++; last = y; }
            check("no flicker", moves <= 1);
        }
    }
    if (on(7)) {   /* the ear, snapped: a slide is steps of JAPAN on D */
        int seen = 0, bad = 0; float last = 0; memset(&c.ev_w, 0, 0);
        c.sound = S_SINE; c.v1 = c.v2 = 0; c.snap = 1; c.pull = 1; c.root = 2; for (c.scale = 0; strcmp(SCALE[c.scale].name, "JAPAN"); c.scale++) {}
        for (int b = 0; b < 700; b++) { src(in, 440 * pow(2, (50 + b * .035 - 69) / 12), .5, .0005, 0, 0); toy_process(&c, in, out, N); toy_status(&s);
            if (b > 40 && s.note > 0) { float t = vo[V_LEAD].want, rel = fmodf(t - 2 + 120, 12); int ok = 0; for (int q = 0; q < 5; q++) ok |= fabsf(rel - SCALE[c.scale].at[q]) < .01f; bad += !ok; if (t != last) seen++; last = t; } }
        printf("a slide over two octaves in JAPAN: %d notes, %d wrong\n", seen, bad); check("snapped slide", !bad && seen >= 9 && seen <= 12);
        /* HOLD: what sounds goes on when the Otamatone stops; another plays over it; let go: silence */
        for (int b = 0; b < 60; b++) { src(in, 300, .5, .0005, 0, 0); toy_process(&c, in, out, N); }
        double j0 = 0, l = out[2 * N - 2] / 8388608.; c.hold = 1;
        for (int b = 0; b < 200; b++) { src(in, b < 40 ? 300 : b > 120 ? 600 : 0, b < 40 || b > 120 ? .5 : 0, .0005, 0, 0); toy_process(&c, in, out, N); toy_status(&s);
            if (b < 100) for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.; j0 = fmax(j0, fabs(x - l)); l = x; }
            if (b == 110) { check("held", s.held == 1 && s.level > .1f && !vo[V_LEAD].on); }
            if (b == 199) check("over it", s.held == 1 && vo[V_LEAD].on); }
        printf("hold: steepest %.3f\n", j0); check("hold clicks", j0 < .03);
        c.hold = 0; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
        toy_status(&s); check("let go", !s.held && s.level < .001f && !s.singing);
        /* keys held: off again only with HOLD */
        c.ev[c.ev_w++ % TOY_EV] = 62 | 256; c.ev[c.ev_w++ % TOY_EV] = 69 | 256; toy_process(&c, 0, out, N); c.hold = 1; toy_process(&c, 0, out, N);
        c.ev[c.ev_w++ % TOY_EV] = 62; c.ev[c.ev_w++ % TOY_EV] = 69; for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        toy_status(&s); check("keys held", s.held == 2 && s.level > .1f);
        for (int q = 0; q < 6; q++) { c.ev[c.ev_w++ % TOY_EV] = (72 + q) | 256; toy_process(&c, 0, out, N); c.ev[c.ev_w++ % TOY_EV] = 72 + q; toy_process(&c, 0, out, N); }
        toy_status(&s); { int k = 0; for (int q = V_KEYS; q < NV; q++) k += vo[q].on; check("keys over held ones", s.held == 2 && k == 2); }
        c.hold = 0; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
        toy_status(&s); check("keys let go", !s.held && s.level < .001f);
    }
    if (on(10)) {   /* the arp: a note a step, the chord of the scale, silence after */
        static const int WANT[ARP_N][8] = {{0}, {60, 64, 67, 72, 76, 79, 60, 64}, {79, 76, 72, 67, 64, 60, 79, 76}, {60, 64, 67, 72, 76, 79, 76, 72}, {60, 64, 60, 67, 60, 72, 60, 76}, {0},
            {67, 72, 64, 76, 60, 79, 67, 72}, {60, 60, 64, 64, 67, 67, 72, 72}, {60, 64, 67, 64, 67, 72, 67, 72}};
        c.snap = 0; c.scale = 1; c.root = 0; c.arp_oct = 2; c.arp_beats = .25f; c.arp_gate = .5f; c.beat_len = TOY_SR / 2;
        for (c.arp = 1; c.arp < ARP_N; c.arp++) {
            int k = 0, was = 0, bad = 0; double first = 0, lastt = 0;
            for (int b = 0; b < 300; b++) toy_process(&c, 0, out, N);
            c.ev[c.ev_w++ % TOY_EV] = 60 | 256;
            for (int b = 0; b < 400; b++) { toy_process(&c, 0, out, N); toy_status(&s);
                if (s.arp != was) { int on = 0; float nt = 0; for (int q = 0; q < NV; q++) if (vo[q].on) on++, nt = vo[q].want; if (on != 1) bad++; if (k < 8 && c.arp != ARP_RANDOM && fabsf(nt - WANT[c.arp][k]) > .01f) bad++; if (nt < 60 || nt > 79) bad++; if (k == 1) first = b; lastt = b; k++; was = s.arp; } }
            printf("arp %d: %d notes, one every %.1f ms, %d wrong\n", c.arp, k, (lastt - first) / (k - 2) * N / TOY_SR * 1000, bad);
            check("arp", !bad && k >= 17 && k <= 20 && fabs((lastt - first) / (k - 2) * N / TOY_SR - .125) < .002);
            c.ev[c.ev_w++ % TOY_EV] = 60; for (int b = 0; b < 260; b++) toy_process(&c, 0, out, N); toy_status(&s); check("arp stops", !s.arp && s.level < .001f);
        }
        {   /* the chords, on one note: each its own notes, up through 1, 2 and 3 octaves and around again; snapped, all are the scale's */
            static const struct { int n, at[5]; } C[CHORD_N] = {{3, {0, 4, 7}}, {1, {0}}, {2, {0, 7}}, {3, {0, 4, 7}}, {3, {0, 3, 7}}, {4, {0, 4, 7, 10}}, {4, {0, 2, 7, 11}},
                {4, {0, 4, 7, 11}}, {4, {0, 3, 7, 10}}, {5, {0, 4, 7, 10, 14}}, {5, {0, 4, 7, 11, 14}}, {5, {0, 3, 7, 10, 14}}, {3, {0, 5, 7}}, {3, {0, 3, 6}}};
            c.arp = ARP_UP; c.scale = 1; c.root = 0;
            for (c.arp_chord = 0; c.arp_chord < CHORD_N; c.arp_chord++) for (c.arp_oct = 1; c.arp_oct <= 3; c.arp_oct++) for (c.snap = 0; c.snap < 2; c.snap++) {
                const int n = toy_arp_notes(c.arp_chord, c.arp_oct); int k = 0, was = 0, bad = n != C[c.arp_chord].n * c.arp_oct + (c.arp_chord == CHORD_OCTAVE);
                float w[16], low = 0;            /* from the lowest up, whatever the chord: a ninth among the next octave's */
                for (int q = 0; q < n; q++) w[q] = 60 + C[c.arp_chord].at[q % C[c.arp_chord].n] + 12 * (q / C[c.arp_chord].n);
                for (int q = 1; q < n; q++) for (int z = q; z && w[z] < w[z - 1]; z--) { float t = w[z]; w[z] = w[z - 1]; w[z - 1] = t; }
                c.ev[c.ev_w++ % TOY_EV] = 60 | 256;
                for (int b = 0; b < 330; b++) { toy_process(&c, 0, out, N); toy_status(&s); if (s.arp == was) continue; was = s.arp;
                    for (int q = 0; q < NV; q++) if (vo[q].on) { if (c.snap ? fabsf(snapped(&c.way, vo[q].want, 1, 0) - vo[q].want) > .01f || fabsf(vo[q].want - w[k % n]) > 1.01f : fabsf(vo[q].want - w[k % n]) > .01f) bad++; if (k % n && vo[q].want < low) bad++; low = vo[q].want; }
                    k++; }
                if (bad) printf("chord %d, %d octaves, snap %d: %d wrong of %d\n", c.arp_chord, c.arp_oct, c.snap, bad, k);
                check("the arp's chord", !bad && k >= 14);
                c.ev[c.ev_w++ % TOY_EV] = 60; for (int b = 0; b < 60; b++) toy_process(&c, 0, out, N);
            }
            /* the patterns, of any number of notes: only notes there are, every one of them, and around again */
            for (int way = ARP_UP; way < ARP_N; way++) for (int all = 1; all <= 27; all++) { int turn = toy_arp_turn(way, all); uint32_t seen = 0;
                for (int q = 0; q < 2 * turn; q++) { int h = toy_arp_at(way, all, q); check("a note there is", h >= 0 && h < all && h == toy_arp_at(way, all, q + turn)); seen |= 1u << h; }
                check("every note", seen == (1u << all) - 1); }
            /* two keys: those, whatever the chord */
            c.arp_chord = CHORD_DOM7; c.arp_oct = 1; c.snap = 0; c.ev[c.ev_w++ % TOY_EV] = 60 | 256; c.ev[c.ev_w++ % TOY_EV] = 65 | 256; int seen[2] = {0}, other = 0;
            for (int b = 0; b < 200; b++) { toy_process(&c, 0, out, N); if (b > 30) for (int q = 0; q < NV; q++) if (vo[q].on) { if (vo[q].want == 60) seen[0]++; else if (vo[q].want == 65) seen[1]++; else other++; } }
            check("the arp plays the keys", seen[0] && seen[1] && !other); c.ev[c.ev_w++ % TOY_EV] = 60; c.ev[c.ev_w++ % TOY_EV] = 65; for (int b = 0; b < 60; b++) toy_process(&c, 0, out, N);
            {   /* held, and HOLD's volume low: every note of it as quiet, whichever voice it has */
                float lo = 9, hi = 0; int was = 0, n = 0; c.arp_chord = CHORD_MAJOR; c.held_level = .1f; c.ev[c.ev_w++ % TOY_EV] = 60 | 256; for (int b = 0; b < 20; b++) toy_process(&c, 0, out, N);
                c.hold = 1; toy_process(&c, 0, out, N); c.ev[c.ev_w++ % TOY_EV] = 60; for (int b = 0; b < 40; b++) toy_process(&c, 0, out, N);
                for (int b = 0; b < 600; b++) { toy_process(&c, 0, out, N); toy_status(&s); n += s.arp != was; was = s.arp;
                    for (int q = 0; q < NV; q++) if (vo[q].on) lo = fminf(lo, vo[q].vol_to), hi = fmaxf(hi, vo[q].vol_to); }
                printf("the arp held at 10 %%: %d notes, from %.2f to %.2f\n", n, lo, hi); check("held, all of the arp as quiet", n > 20 && hi < .11f && lo > .09f);
                c.hold = 0; c.held_level = 1; for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
            }
            c.arp_chord = CHORD_SCALE;
        }
        /* every scale, every root: its chord is in it; the ear drives it too; held under it */
        c.arp = ARP_UP; c.arp_oct = 1; c.snap = 1;
        for (c.scale = 0; c.scale < NSCALE; c.scale++) for (int nn = 60; nn < 72; nn += 5) { c.root = nn % 12; c.ev[c.ev_w++ % TOY_EV] = (nn + 2) | 256; int was = 0;
            for (int b = 0; b < 70; b++) { toy_process(&c, 0, out, N); toy_status(&s); if (s.arp != was) { was = s.arp; for (int q = 0; q < NV; q++) if (vo[q].on) { float y = snapped(&c.way, vo[q].want, 1, 0); if (fabsf(y - vo[q].want) > .01f) { printf("%s: %f\n", SCALE[c.scale].name, vo[q].want); check("chord in scale", 0); } } } }
            c.ev[c.ev_w++ % TOY_EV] = nn + 2; toy_process(&c, 0, out, N); }
        for (int b = 0; b < 100; b++) { src(in, 300, .5, .0005, 0, 0); toy_process(&c, in, out, N); if (b == 60) c.hold = 1; }
        for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        toy_status(&s); check("arp goes on held", s.held == 1 && s.arp >= 8); c.hold = 0;
        for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        toy_status(&s); check("arp let go", !s.held && !s.arp);
        c.arp = 0; c.snap = 0; c.scale = 0;
    }
    if (on(7)) {   /* the envelope */
        double e[5]; int at[5] = {4, 40, 160, 340, 420};
        c.sound = S_SINE; c.env_a = 300; c.env_d = 200; c.env_s = .7f; c.env_r = 500;
        c.ev[c.ev_w++ % TOY_EV] = 69 | 256;
        for (int b = 0, q = 0; b < 430; b++) { double w = 0; if (b == 400) c.ev[c.ev_w++ % TOY_EV] = 69; toy_process(&c, 0, out, N); for (int i = 0; i < N; i++) w = fmax(w, fabs(out[2 * i] / 8388608.)); if (q < 5 && b == at[q]) e[q++] = w; }
        printf("envelope: %.3f %.3f %.3f | sustain %.3f | after 0.12 s of release %.3f\n", e[0], e[1], e[2], e[3], e[4]);
        check("attack", e[0] < .03 && e[1] > .06); check("sustain", e[3] / .16 > .25 && e[3] / .16 < .36); check("release", e[4] > .6 * e[3] && e[4] < .95 * e[3]);
        c.env_a = c.env_d = c.env_s = c.env_r = 0; for (int b = 0; b < 300; b++) toy_process(&c, 0, out, N);
    }
    if (on(7)) {   /* swing: the slicer's and the arp's second steps are late, the first ones on the beat; triplets are left alone */
        for (int sw = 0; sw <= 2; sw++) {
            double t0 = -1, t1 = -1, t2 = -1; int was = 0, lastn = 0; c.swing = sw * .25f; c.arp = ARP_UP; c.arp_beats = .5f; c.arp_gate = .3f; c.seq_len = 16; c.seq_beats = .5f; c.seq_amount = 0;
            c.beat = ((c.beat >> 2) + 1) << 2 | BEAT_FIRST; toy_process(&c, 0, out, N); c.ev[c.ev_w++ % TOY_EV] = 60 | 256;
            for (int b = 1; b < 620; b++) { toy_process(&c, 0, out, N); toy_status(&s); double beat = b * N / (TOY_SR / 2);
                if (s.arp != was && beat > 3.9) { if (t0 < 0 && fabs(beat - floor(beat + .5)) < .1) t0 = beat; else if (t0 >= 0 && t1 < 0) t1 = beat; else if (t1 >= 0 && t2 < 0) t2 = beat; } was = s.arp;
                if (s.step != lastn && beat <= 4) lastn = s.step;
                if (s.step != lastn && beat > 4) { double f = beat - floor(beat); check("slicer swings", s.step & 1 ? fabs(f - (.5 + .5 * c.swing)) < .03 : f < .03 || f > .97); lastn = s.step; } }
            printf("swing %.2f: %.3f then %.3f of a beat\n", c.swing, t1 - t0, t2 - t1); check("swing", fabs(t1 - t0 - .5 * (1 + c.swing)) < .03 && fabs(t2 - t0 - 1) < .03);
            c.ev[c.ev_w++ % TOY_EV] = 60; for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        }
        c.swing = 0; c.arp = 0; c.arp_beats = 0;
    }
    if (on(7)) {   /* a held note: its loudness and octave; the tuning */
        double w[3] = {0}, z[3] = {0}, tu[3] = {0, .5, -7}; c.sound = S_SINE; c.v1 = c.v2 = 0;
        for (int q = 0; q < 3; q++) { double x = 0, l = 0; c.held_level = q ? .5f : 1; c.held_up = q == 2 ? 12 : 0;
            if (!q) { c.ev[c.ev_w++ % TOY_EV] = 57 | 256; toy_process(&c, 0, out, N); c.hold = 1; toy_process(&c, 0, out, N); c.ev[c.ev_w++ % TOY_EV] = 57; }
            for (int b = 0; b < 200; b++) { toy_process(&c, 0, out, N); if (b >= 100) for (int i = 0; i < N; i++) { x = out[2 * i] / 8388608.; w[q] += x * x; z[q] += x >= 0 && l < 0; l = x; } } }
        printf("held: %.2f and %.2f as loud; %.0f, %.0f, %.0f Hz\n", sqrt(w[1] / w[0]), sqrt(w[2] / w[0]), z[0] / (100 * N / TOY_SR), z[1] / (100 * N / TOY_SR), z[2] / (100 * N / TOY_SR));
        check("held level", fabs(sqrt(w[1] / w[0]) - .5) < .02); check("held octave", fabs(z[2] / z[1] - 2) < .03);
        c.hold = 0; c.held_level = 1; c.held_up = 0; for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
        c.ev[c.ev_w++ % TOY_EV] = 69 | 256;
        for (int q = 0; q < 3; q++) { double n0 = 0, l = 0; c.tune = tu[q]; for (int b = 0; b < 900; b++) { toy_process(&c, 0, out, N); if (b >= 100) for (int i = 0; i < N; i++) { double x = out[2 * i]; n0 += x >= 0 && l < 0; l = x; } }
            double hz = n0 / (800 * N / TOY_SR); printf("tuned %+.1f: %.1f Hz\n", tu[q], hz); check("tune", fabs(12 * log2(hz / 440) - tu[q]) < .03); }
        c.tune = 0; c.ev[c.ev_w++ % TOY_EV] = 69; for (int b = 0; b < 100; b++) toy_process(&c, 0, out, N);
    }
    if (on(7)) {   /* PLUCK and BELL: a slide strikes the scale's notes, and then they die away, though the Otamatone is still held */
        for (int q = 0; q < 2; q++) {
            int hits = 0, bad = 0; double e0 = 0, e1 = 0, jump = 0, l = 0; float lt = 9;
            c.sound = q ? S_BELL : S_PLUCK; c.v1 = .6f; c.v2 = .4f; c.snap = 1; c.pull = 1; c.root = 2; c.scale = 14;
            for (int b = 0; b < 120; b++) toy_process(&c, 0, out, N);
            for (int b = 0; b < 900; b++) {
                double e = 0; src(in, 440 * pow(2, (50 + fmin(b, 400) * .06 - 69) / 12), .5, .0005, 0, 0); toy_process(&c, in, out, N);
                if (vo[V_LEAD].on) { if (vo[V_LEAD].t < lt) hits++; lt = vo[V_LEAD].t; if (vo[V_LEAD].t < .02 && fabsf(vo[V_LEAD].want - snapped(&c.way, vo[V_LEAD].want, 1, 0)) > .01f) bad++; }
                for (int i = 0; i < N; i++) { double x = out[2 * i] / 8388608.; e += x * x; if (b > 20 && fabs(x - l) > jump) jump = fabs(x - l); l = x; }
                if (b >= 300 && b < 400) e0 += e; if (b >= 800) e1 += e;
            }
            printf("%s: a slide strikes %d notes, %d wrong; steepest %.3f; held on, %.0f dB\n", SN[c.sound], hits, bad, jump, 10 * log10(e1 / e0 + 1e-12));
            check("strikes", hits >= 9 && hits <= 13 && !bad); check("dies away", e1 < .01 * e0); check("strike clicks", jump < .2);
        }
        c.snap = 0; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
    }
    if (on(8)) {   /* a long note stays as loud: nothing swells as the held part goes round, nor with STRINGS' VIBRATO */
        static const struct { int sound; float v2; const char *n; } W[] = {{S_SAX, 0, "SAX"}, {S_BRASS, 0, "BRASS"}, {S_STRINGS, 0, "STRINGS"}, {S_STRINGS, .5f, "STRINGS, VIBRATO 50"}, {S_STRINGS, 1, "STRINGS, VIBRATO 100"}};
        c.lfo[0].to = c.lfo[1].to = T_NONE; c.cut = 1; c.reso = 0; one(&c, 0, 0, .5f);
        for (int q = 0; q < 8; q++) {      /* (STRINGS with BOW at 100, then at 30) */
            const int w_ = q < 5 ? q : q - 3; double most = 0; int at = 0;
            c.sound = W[w_].sound; c.v2 = W[w_].v2; c.v1 = q < 5 ? 1 : .3f;
            for (int nt = 55; nt <= 91; nt += 3) {
                double w = 0, lo = 1e9, hi = 0;             /* (0.1 s at a time) */
                for (int b = 0; b < 120; b++) toy_process(&c, 0, out, N);
                c.ev[c.ev_w++ % TOY_EV] = nt | 256;
                for (int b = 0; b < 800; b++) {
                    toy_process(&c, 0, out, N);
                    if (b >= 200) { for (int i = 0; i < N; i++) w += pow(out[2 * i] / 8388608., 2); if (b % 17 == 16) { if (b > 220) { lo = fmin(lo, w); hi = fmax(hi, w); } w = 0; } }
                }
                c.ev[c.ev_w++ % TOY_EV] = nt;
                if (10 * log10(hi / lo) > most) most = 10 * log10(hi / lo), at = nt;
            }
            printf("%s, long notes: %.1f dB between the loudest and the softest moment, at most (MIDI %d)\n", W[w_].n, most, at);
            check("a long note swells", most < (W[w_].sound == S_STRINGS ? 3 : 2));
        }
        for (int b = 0; b < 120; b++) toy_process(&c, 0, out, N);
    }
    if (on(9)) {   /* the breath's noise under a long note: the start's scrape once only, no knock in what goes round, no click at its seam */
        static const int K[] = {S_SAX, S_BRASS}; static int8_t none[16384]; static float y[441180];
        for (int q = 0; q < 2; q++) for (int z = 0; z < 3; z++) {
            real_t r = *real_of(K[q]); bow_t b = {0}; const int first = (int)((r.nna + 2) / .4998), n = 441180, W = 1470; double lv[300], med, top = 0, step = 0, seam = 0; int k = 0;
            b.noise = z; for (int i = 0; i < n; i++) y[i] = bow_noise(&r, &b, 0);
            for (int i = first; i + W <= n; i += W) { double e = 0; for (int j = 0; j < W; j++) e += y[i + j] * y[i + j]; lv[k++] = sqrt(e / W); }
            for (int i = 1; i < k; i++) for (int j = i; j && lv[j] < lv[j - 1]; j--) { double t = lv[j]; lv[j] = lv[j - 1]; lv[j - 1] = t; }
            med = lv[k / 2]; top = lv[k - 1] / med;
            for (int i = 0; i < r.nnh - 1; i++) step = fmax(step, abs(r.nh[i + 1] - r.nh[i]));
            seam = abs(r.nh[0] - r.nh[r.nnh - 1]);
            r.nh = none; b = (bow_t){0}; b.noise = z; double again = 0;
            for (int i = 0; i < n; i++) { const float x = fabsf(bow_noise(&r, &b, 0)); if (i > first) again = fmax(again, x); }
            if (!z) printf("%s, 10 s of its noise: the loudest 33 ms %.2f of the usual, the seam %.2f of the largest step\n", SN[K[q]], top, seam / step);
            check("the start comes again", again == 0); check("a knock in the noise", top < 2); check("the noise's seam", seam <= step);
        }
    }
    if (on(9)) {   /* STRINGS' bow noise is made: the start's scrape once, then even, and never the same again */
        static float y[441180]; const real_t *r = real_of(S_STRINGS); bow_t b = {0}; uint32_t seed = 5; const int first = (int)((r->nna + 2) / .4998), n = 441180, W = 1470; double lv[300], lo = 1e9, hi = 0, all = 0, same = 0; int k = 0;
        for (int i = 0; i < n; i++) { const float h = bow_hiss(&b, &seed); y[i] = bow_noise(r, &b, &h); }
        for (int i = first; i + W <= n; i += W) { double e = 0; for (int j = 0; j < W; j++) e += y[i + j] * y[i + j]; lv[k++] = sqrt(e / W); all += e; }
        for (int i = 0; i < k; i++) lo = fmin(lo, lv[i]), hi = fmax(hi, lv[i]);
        all /= (double)k * W;
        for (int lag = 4410; lag < 88200; lag += 7) { double e = 0; for (int i = first; i < first + 88200; i += 5) e += y[i] * y[i + lag]; same = fmax(same, fabs(e / 17640 / all)); }
        printf("STRINGS, 10 s of its noise: 33 ms from %.2f to %.2f of the usual; at most %.2f like itself later\n", lo / sqrt(all), hi / sqrt(all), same);
        check("the bow's noise is even", hi < 1.6 * sqrt(all) && lo > .5 * sqrt(all)); check("the bow's noise comes again", same < .1);
    }
    if (on(9)) {   /* STRINGS' VIBRATO: none at 0, then wider and wider, not until the note has settled; the Otamatone's own is followed, with none added */
        double wide[4] = {0}, early[4] = {0};
        c.sound = S_STRINGS; c.v1 = .6f; one(&c, 0, 0, .5f);
        for (int q = 0; q < 4; q++) {      /* (its pitch: how far the wave gets in a block) */
            float lo = 9, hi = 0, l0 = 9, h0 = 0; c.v2 = q == 3 ? 1 : q * .5f; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
            if (q < 3) c.ev[c.ev_w++ % TOY_EV] = 69 | 256;
            for (int b = 0; b < 500; b++) { if (q == 3) src(in, 440, .5, .0005, 0, 0); toy_process(&c, q == 3 ? in : 0, out, N); const float f = vo[q == 3 ? V_LEAD : V_KEYS].inc; int at = V_KEYS; for (int z = V_KEYS; q < 3 && z < NV; z++) if (vo[z].on) at = z;
                const float g = q == 3 ? f : vo[at].inc; if (b > 10 && b < 35) { l0 = fminf(l0, g); h0 = fmaxf(h0, g); } if (b > 150) { lo = fminf(lo, g); hi = fmaxf(hi, g); } }
            wide[q] = 1200 * log2(hi / lo); early[q] = 1200 * log2(h0 / l0); c.ev[c.ev_w++ % TOY_EV] = 69;
        }
        printf("VIBRATO 0, 50, 100: %.0f, %.0f, %.0f cents from top to bottom, %.0f, %.0f, %.0f in the first moment; at 100 on the Otamatone %.0f\n", wide[0], wide[1], wide[2], early[0], early[1], early[2], wide[3]);
        check("VIBRATO 0", wide[0] < 12); check("VIBRATO 50", wide[1] > 30 && wide[1] < 70); check("VIBRATO 100", wide[2] > 60 && wide[2] < 110); check("it waits", early[2] < 15); check("the Otamatone's own", wide[3] < 12);
        for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
    }
    if (on(9)) {   /* GROWL: it comes as a note begins and goes, comes back now and then, and as the note slides; 0 is clean; and it is in tune: what it adds lies on the note's own harmonics and those of the octave below */
        static double w[32768], cs[32768]; const int M = 32768;
        for (int i = 0; i < M; i++) cs[i] = cos(2 * M_PI * i / M);
        for (int q = 0; q < 2; q++) for (int nt = 45; nt <= 69; nt += 12) {
            double all = 0, off = 0, sub = 0, half = 440 * pow(2, (nt - 69) / 12.) / 2; int k = 0;
            c.sound = S_SAX; c.v1 = .5f; c.v2 = q; one(&c, 0, 0, .5f); c.ev[c.ev_w++ % TOY_EV] = nt | 256;
            for (int b = 0; b < 30 + M / N; b++) { toy_process(&c, 0, out, N); if (b >= 30) for (int i = 0; i < N; i++, k++) w[k] = out[2 * i] / 8388608. * (.5 - .5 * cs[k]); }
            c.ev[c.ev_w++ % TOY_EV] = nt; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
            for (k = 40; k < 2200; k++) { double re = 0, im = 0, hz = k * TOY_SR / M, d = fabs(hz / half - floor(hz / half + .5)) * half;
                for (int i = 0; i < M; i++) { re += w[i] * cs[(long)k * i % M]; im += w[i] * cs[((long)k * i + M / 4) % M]; }
                re = re * re + im * im; all += re; if (d > 5) off += re; else if ((int)(hz / half + .5) & 1) sub += re; }
            printf("GROWL %d, MIDI %d: out of tune %.0f dB, the octave below %.0f dB\n", q * 100, nt, 10 * log10(off / all), 10 * log10(sub / all)); check("the octave below", q ? sub > .002 * all : sub < .0005 * all); check("GROWL out of tune", 10 * log10(off / all) < -13);
        }
        for (int q = 1; q < 3; q++) {
            int back = 0, was = 0, at = 0, on_ = 0; float top = 0, end = 9, slid = 0; c.v2 = q * .5f; c.ev[c.ev_w++ % TOY_EV] = 57 | 256;
            for (int b = 0; b < 3500; b++) { toy_process(&c, 0, out, N); if (!b) for (int z = V_KEYS; z < NV; z++) if (vo[z].on) at = z; const float g = vo[at].gr; if (b < 170) top = fmaxf(top, g); if (b >= 100 && b < 320) end = fminf(end, g);
                if (g > .4f && !was) { was = 1; if (b > 170) back++; } if (g < .2f) was = 0; if (b > 170) on_ += g > .3f; }
            c.ev[c.ev_w++ % TOY_EV] = 57; for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
            for (int b = 0; b < 700; b++) { src(in, 440 * pow(2, ((b < 600 ? 57 : fmin(57 + (b - 600) * .2, 64)) - 69) / 12.), .5, .0005, 0, 0); if (b == 599) vo[V_LEAD].gr = vo[V_LEAD].gr_to = 0, vo[V_LEAD].gr_wait = 9; toy_process(&c, in, out, N); if (b > 600) slid = fmaxf(slid, vo[V_LEAD].gr); }
            for (int b = 0; b < 200; b++) toy_process(&c, 0, out, N);
            printf("GROWL %d: comes to %.2f, goes to %.2f, back %d times in 20 s, there %.0f %% of the time; on a slide %.2f\n", q * 50, top, end, back, on_ / 33.3, slid);
            check("GROWL comes", top > .7f); check("GROWL goes", end < .25f); check("GROWL comes back", back >= 4 && back <= 20 && on_ < 2000); check("GROWL on a slide", slid > .5f);
        }
    }
    if (on(9)) {   /* v0.0.25: eight keys at once while no loop plays, five voices while one does; the four clicks; a note held through a whole round */
        static toy_ctl_t z; static loop_t P[2]; static lane_t ln[TOY_LANES]; static float w[44100 * 3];
        static const int NT[8] = {48, 52, 55, 59, 62, 65, 69, 72};
        z = c; z.sound = S_SINE; one(&z, 0, 0, .5f); z.v1 = z.v2 = 0; z.cut = 1; z.loop = P; z.lane = ln; z.beat_len = 22050; z.env_a = z.env_r = 0; z.env_s = 0; z.env_d = 50; z.drums = 0; z.pull = 1;
        for (int j = 0; j < 2; j++) { P[j].gone = 1; P[j].len = 16; z.loop_pace[j] = 1; z.loop_level[j] = 1; z.loop_way[j].mix = 1; z.loop_as[j] = (heard_t){.cut = 1, .env_d = 50, .sound = S_SINE}; }
        for (int q = 0; q < 2; q++) {
            int heard = 0;
            for (int b = 0; b < 300; b++) toy_process(&z, 0, out, N);
            if (q) { P[0].gone = 0; P[0].n = 1; z.play++; z.loop_level[0] = 0; }
            for (int k = 0; k < 8; k++) { z.ev[z.ev_w++ % TOY_EV] = NT[k] | 256; toy_process(&z, 0, out, N); }
            for (int b = 0; b < 40; b++) toy_process(&z, 0, out, N);
            for (int b = 0; b < 170; b++) { toy_process(&z, 0, out, N); for (int i = 0; i < N; i++) w[b * N + i] = out[2 * i] / 8388608.f; }
            for (int k = 0; k < 8; k++) { double re = 0, im = 0, hz = 440 * pow(2, (NT[k] - 69) / 12.); for (int i = 0; i < 170 * N; i++) { const double h = .5 - .5 * cos(6.28318530718 * i / (170 * N)); re += h * w[i] * cos(6.28318530718 * hz * i / TOY_SR); im += h * w[i] * sin(6.28318530718 * hz * i / TOY_SR); } heard += sqrt(re * re + im * im) / (170 * N) > .002; }
            printf("eight keys, %s: %d sound\n", q ? "a loop plays" : "no loop", heard); check("eight keys", heard == (q ? 4 : 8));
            for (int k = 0; k < 8; k++) z.ev[z.ev_w++ % TOY_EV] = NT[k];
        }
        z.play++; P[0].gone = 1; P[0].n = 0;
        for (int b = 0; b < 300; b++) toy_process(&z, 0, out, N);
        for (int q = 0; q < 2; q++) {        /* the clicks: standing; and till the loop's next beginning */
            int n = 0, first = -1, last = 0; double was = 0;
            if (!q) { z.play = 0; toy_process(&z, 0, out, N); z.beat += 4; z.beat = (z.beat & ~3u) | BEAT_HERE; z.count = ((z.count >> 2) + 1) << 2 | COUNT_NOW; }
            else { z.play = 77; z.beat = (z.beat + 4) & ~3u; z.beat |= BEAT_FIRST; for (int b = 0; b < 100; b++) toy_process(&z, 0, out, N); z.count_at = 32; z.count = ((z.count >> 2) + 1) << 2 | COUNT_TILL; }
            for (int b = 0; b < 86 * 6; b++) { double e = 0; toy_process(&z, 0, out, N); for (int i = 0; i < N; i++) e = fmax(e, fabs(out[2 * i] / 8388608.)); if (e > .2 && was < .1) { n++; if (first < 0) first = b; last = b; } was = e; }
            printf("clicks, %s: %d, the first after %.2f s, the last after %.2f\n", q ? "they play" : "they stand", n, first * N / TOY_SR, last * N / TOY_SR);
            check("four clicks", n == 4); check("a beat apart", fabs((last - first) * N / TOY_SR - 1.5) < .02); check("and when", q ? fabs(first * N / TOY_SR + 100 * N / TOY_SR - 2) < .02 : first == 0);
        }
        for (int q = 0; q < 2; q++) {        /* a note from the first step past the last: no new start where the round begins */
            double low = 9, high = 0;
            for (int i = 0; i < 16; i++) { ln[0].cell[i] = i ? 1 : 60; ln[0].stop[i] = 0; ln[0].late[i] = 0; }
            ln[0].stop[15] = q ? TO_NEXT : 0;
            P[0].n = 1; P[0].gone = 0; z.loop_level[0] = 1; z.play++; z.count = 0; z.beat = (z.beat + 4) & ~3u; z.beat |= BEAT_FIRST;
            for (int b = 0; b < 172 * 5; b++) { double e = 0; toy_process(&z, 0, out, N); for (int i = 0; i < N; i++) e = fmax(e, fabs(out[2 * i] / 8388608.)); if (b > 60) { low = fmin(low, e); high = fmax(high, e); } }
            printf("a note through the whole round, %s: %.3f .. %.3f\n", q ? "for ever" : "ends", low, high); check("goes on", q ? low > .8 * high : low < .75 * high);
        }
    }
    if (on(9)) {   /* v0.0.27: the Otamatone's pitch in a loop: one long note that slides up and down, with a vibrato, goes into the next without a new start; the one after is played anew. Measured in what it sounds */
        static toy_ctl_t z; static loop_t P[2]; static lane_t ln[TOY_LANES]; static uint16_t line[TOY_LOOPS * TOY_LINE];
        #define WAY(x) ((x) < 4 ? 60 + (x) * .5 : (x) < 8 ? 62 + 5 * ((x) - 4) / 4 : (x) < 12 ? 67 + .5 * sin(((x) - 8) * 4.5) : 55)
        for (int snd = 0; snd < 2; snd++) for (int snap = 0; snap < 2; snap++) {
            double worst = 0, low = 9; int nn = 0, zc = 0; double x0 = 0, was = 0, at = 0; const int all = 16;
            memset(P, 0, sizeof P); memset(ln, 0, sizeof ln); memset(line, 0, sizeof line);
            z = c; z.sound = S_SINE; one(&z, 0, 0, .5f); z.v1 = z.v2 = 0; z.cut = 1; z.loop = P; z.lane = ln; z.line = line; z.beat_len = 22050; z.env_a = z.env_r = 0; z.env_s = 0; z.env_d = 50; z.drums = 0; z.pull = 1; z.play = 9; z.beat = 4 | BEAT_FIRST;
            for (int j = 0; j < 2; j++) { P[j].len = 16; z.loop_pace[j] = 1; z.loop_level[j] = 1; z.loop_way[j].mix = 1; z.loop_way[j].pull = 1; z.loop_as[j] = (heard_t){.cut = 1, .env_d = 50, .sound = snd ? S_SAW : S_SINE}; }
            z.loop_way[0].snap = snap; P[1].gone = 1; P[0].n = 1;
            for (int i = 0; i < 14; i++) ln[0].cell[i] = i == 0 ? 60 : i == 5 ? 67 : i == 12 ? 55 : 1;
            ln[0].stop[4] = ln[0].stop[11] = TO_NEXT;
            for (int i = 0; i < 56; i++) line[i] = (uint16_t)(LINE_OF(0) | (i == 0 || i == 48 ? LINE_ANEW : 0) | (uint32_t)(WAY(i * .25) * 32 + .5));
            for (int b = 0; b < 700; b++) {
                double e = 0;
                toy_process(&z, 0, out, N); toy_status(&s);
                for (int i = 0; i < N; i++) {
                    const double x = out[2 * i] / 8388608., t = b * (double)N + i;
                    e = fmax(e, fabs(x));
                    if (was < 0 && x >= 0) { const double now = t - x / (x - was); if (now - x0 > 700) { if (zc > 2) {
                        const double m = 69 + 12 * log2(TOY_SR * (zc + 1) / (now - x0) / 440), mid = fmod(((now + x0) / 2 - 1.5 * N) / (22050 / 4.), all), d = fabs(m - WAY(mid)); if (((mid > 1 && mid < 11.5) || (mid > 12.6 && mid < 13.4)) && !snd) { nn++; if (!snap && d > worst) worst = d; if (snap) { const double u = m - floor(m + .5); if (fabs(u) < .06) at++; } } } x0 = now; zc = 0; } else zc++; }
                    was = x;
                }
                if (s.loop_at[0] > 1 && s.loop_at[0] < 11.5 && b > 100) low = fmin(low, e);
            }
            printf("a slide in a loop, %s%s: at most %.2f semitones off (%d looks), softest %.3f\n", snd ? "SAW" : "SINE", snap ? ", on a scale" : "", worst, nn, low);
            check("the pitch goes its way", snd || (nn > 60 && (snap ? at > .6 * nn : worst < .22))); check("in one breath", low > .15);
        }
    }
    if (on(10)) {  /* v0.0.25: MY BEAT. A copy of each beat sounds just as that; hits in a step, a length of its own, NUDGE, WHEN and CHANCE, struck by hand */
        static toy_ctl_t z; static own_t o; static float w[2][44100 * 9]; float at[64];
        z = c; z.loop = 0; z.lane = 0; one(&z, 0, 0, .5f); z.drum_level = 1; z.own = &o; z.you_level = 0; z.count = 0; z.swing = 0; z.beat_len = 24576;
        #define RUN(q, blocks) for (int b = 0; b < (blocks); b++) { toy_process(&z, 0, out, N); for (int i = 0; i < N; i++) w[q][b * N + i] = out[2 * i] / 8388608.f; }
        #define QUIET z.play = 0; z.drums = 0; for (int b = 0; b < 900; b++) toy_process(&z, 0, out, N);
        /* where it is struck: much louder than all of the 5 ms before */
        #define HITS(blocks) ({ int n_ = 0; for (int i = 220; i < (blocks) * N && n_ < 64; i++) if (fabsf(w[0][i]) > .1f) { float m_ = 0; for (int k = i - 220; k < i - 20; k++) m_ = fmaxf(m_, fabsf(w[0][k])); if (fabsf(w[0][i]) > 1.7f * m_) { at[n_++] = i; i += 500; } } n_; })
        for (int d = 1; d < DRUM_OWN; d++) {
            double e[2] = {0, 0}, f[2] = {0, 0};
            for (int q = 0; q < 2; q++) {
                QUIET; toy_own_from(&o, d); check("a copy is right", toy_own_ok(&o));
                z.drums = q ? DRUM_OWN : d; z.beat = (z.beat + 4) & ~3u; z.beat |= BEAT_FIRST; z.play = 1000 + 2 * d + q; RUN(q, 1500);
                for (int i = 1; i < 1500 * N; i++) { e[q] += w[q][i] * w[q][i]; f[q] += (w[q][i] - w[q][i - 1]) * (w[q][i] - w[q][i - 1]); }
            }
            check("a copy sounds the same", fabs(10 * log10(e[1] / e[0])) < .2 && fabs(10 * log10(f[1] / f[0])) < .3);
            if (d < 3) printf("a copy of beat %d: %.2f dB, %.2f dB of its treble\n", d, 10 * log10(e[1] / e[0]), 10 * log10(f[1] / f[0]));
        }
        static uint32_t runs = 5000;
        #define FRESH(j) memset(&o, 0, sizeof o); toy_own_from(&o, 0); QUIET; z.drums = DRUM_OWN; z.beat = (z.beat + 4) & ~3u; z.beat |= BEAT_FIRST; z.play = ++runs;
        {   /* a knock (the rim of BEATS' DNB: short) */
            const int P = 4, step = 6144; int n;
            for (int hits = 1; hits <= 4; hits++) {
                FRESH(P); o.sound[P] = DRUM_TECHNO; own_set(o.hit[P], 4, 3); own_set(o.hits[P], 4, hits - 1); o.sound[P] = DRUM_CLICK;
                RUN(0, 300); n = HITS(300);
                printf("%d hits: %d heard, the first at %.0f, the next %.0f on\n", hits, n, at[0], n > 1 ? at[1] - at[0] : 0);
                check("so many hits", n == hits && fabs(at[0] - 4 * step) < 1000 && (n < 2 || fabs(at[1] - at[0] - step / hits) < 520));
            }
            FRESH(P); o.sound[P] = DRUM_CLICK; own_set(o.hit[P], 0, 3); o.len[P] = 7; RUN(0, 900); n = HITS(900);
            printf("seven steps round: %d hits, %.0f apart\n", n, at[1] - at[0]); check("a length of its own", n == 900 * N / (7 * step) + 1 && fabs(at[3] - at[0] - 21 * step) < 520);
            for (int q = 0; q < 3; q++) {                                           /* NUDGE: before its step, on it, after it; always as far, and as loud */
                const int to = (q - 1) * OWN_NUDGE; double far = 0, loud = 0, soft = 9; int lost = 0;
                FRESH(P); o.sound[P] = DRUM_CLICK; for (int i = 0; i < 64; i += 2) { own_set(o.hit[P], i, 3); own_fine(&o, P, i, WHEN_ALL, to); } RUN(0, 1400);
                for (int k = 1; k < 1400 * N / (2 * step) - 1; k++) {
                    const double due = 2. * step * k + step * to / 16.; int i, a = (int)due - 1500; double m = 0;
                    for (i = a; i < a + 3500 && fabsf(w[0][i]) < .1f; i++) {}
                    if (i == a + 3500) lost++; else far = fmax(far, fabs(i - 256 - due));
                    for (int e = i; e < i + 400; e++) m = fmax(m, fabs(w[0][e]));
                    loud = fmax(loud, m); soft = fmin(soft, m);
                }
                printf("NUDGE %d: %d lost, up to %.1f ms off, %.2f .. %.2f loud\n", to, lost, far * 1000 / TOY_SR, soft, loud);
                check("NUDGE", !lost && far < 130 && soft > .9 * loud);
            }
            for (int q = 0; q < WHEN_N; q++) {                                      /* WHEN: with four steps round, the first struck in rounds 0 .. 7. Moved early as well */
                static const uint8_t DUE[WHEN_N] = {0xFF, 1, 0x55, 0xAA, 0x11, 0x22, 0x44, 0x88};
                for (int early = 0; early < 2; early++) {
                    int got = 0;
                    FRESH(P); o.sound[P] = DRUM_CLICK; o.len[P] = 4; own_set(o.hit[P], 0, 3); own_fine(&o, P, 0, q, early ? -4 : 0); RUN(0, 33 * step / N); n = HITS(33 * step / N - 1);
                    for (int k = 0; k < n; k++) got |= 1 << (int)((at[k] + 2 * step) / (4. * step));
                    if (got % 256 != DUE[q]) printf("WHEN %d: rounds %x\n", q, got);
                    check("WHEN", got % 256 == DUE[q]);
                }
            }
            for (int q = 0; q < CHANCE_N; q++) {                                    /* CHANCE: how many of 16 a bar, in 40 bars of four PLAYs; not the same ones each round */
                int n_all = 0, same = 0, of = 0, each[16] = {0}; uint32_t was = 0;
                for (int r = 0; r < 4; r++) {
                    FRESH(P); o.sound[P] = DRUM_CLICK; o.len[P] = 16; z.beat_len = 6144; for (int i = 0; i < 16; i++) { own_set(o.hit[P], i, 3); own_set(o.chance[P], i, q); }
                    for (int bar = 0; bar < 10; bar++) {
                        uint32_t now = 0;
                        for (int i = 0; i < 16; i++) { float m = 0; for (int b = 0; b < 6; b++) { toy_process(&z, 0, out, N); for (int k = 0; k < N; k++) m = fmaxf(m, fabsf(out[2 * k] / 8388608.f)); } if (m > .1f) { now |= 1u << i; n_all++; each[i]++; } }
                        if (bar) { same += __builtin_popcount(~(now ^ was) & 0xFFFF); of += 16; }
                        was = now;
                    }
                }
                int low = 99, high = 0; for (int i = 0; i < 16; i++) { low = each[i] < low ? each[i] : low; high = each[i] > high ? each[i] : high; }
                printf("CHANCE %d %%: %.0f %% heard, a step from %d to %d of 40, %.0f %% as in the round before\n", 100 - 25 * q, n_all / 6.4, low, high, 100. * same / of);
                check("CHANCE", q ? fabs(n_all / 640. - 1 + .25 * q) < .06 && same < .8 * of && low > 2 && high < 40 : n_all == 640);
            }
            z.beat_len = 24576;
            for (int j = 0; j < 6; j++) for (int t = 0; t < 3; t++) {               /* by hand, standing; and in tune */
                double e = 0; int zc = 0;
                FRESH(j); z.play = 0; o.tune[j] = (uint8_t)(12 * t); toy_process(&z, 0, out, N); z.strike = ((z.strike >> 10) + 1) << 10 | TOY_STRIKE(j, 3, 1, 0, 0); RUN(0, 60);
                for (int i = 1; i < 60 * N; i++) { e = fmax(e, fabs(w[0][i])); zc += (w[0][i] > 0) != (w[0][i - 1] > 0); }
                if (e < .02) printf("drum %d, tune %d: %.3f\n", j, 12 * t, e);
                check("struck", e > .02 && e < 1);
            }
            {   /* by hand, standing, as the step has it: soft ones, rolls */
                double e[4]; int k;
                for (k = 1; k < 4; k++) { FRESH(P); o.sound[P] = DRUM_CLICK; z.play = 0; toy_process(&z, 0, out, N); z.strike = ((z.strike >> 10) + 1) << 10 | TOY_STRIKE(P, k, 1, 0, 0); RUN(0, 40); e[k] = 0; for (int i = 0; i < 40 * N; i++) e[k] = fmax(e[k], fabs(w[0][i])); }
                printf("by hand, soft to hard: %.2f %.2f %.2f\n", e[1], e[2], e[3]); check("soft by hand", e[1] < .7 * e[2] && e[2] < .85 * e[3]);
                for (k = 1; k < 5; k++) { FRESH(P); o.sound[P] = DRUM_CLICK; z.play = 0; toy_process(&z, 0, out, N); z.strike = ((z.strike >> 10) + 1) << 10 | TOY_STRIKE(P, 3, k, 0, 0); RUN(0, 60); n = 1 + HITS(60); if (n != k) printf("a roll of %d by hand: %d\n", k, n); check("a roll by hand", n == k); }
            }
            for (int q = 0; q < 2; q++) {                                           /* rolls by hand, each drum of each kit, at 116 a minute: three in a step flow into each other, three SLOW ones over two steps stand further apart */
                double least = 99, sum = 0; int cnt = 0;
                for (int j = 0; j < 6; j++) for (int k = 1; k < DRUM_OWN; k++) {
                    const int gap = (int)(TOY_SR * 60 / 116. / 12) * (q + 1); double dip = 99, top[3], low[2];
                    FRESH(j); o.sound[j] = (uint8_t)k; z.play = 0; z.beat_len = (float)(TOY_SR * 60 / 116.); toy_process(&z, 0, out, N); z.strike = ((z.strike >> 10) + 1) << 10 | TOY_STRIKE(j, 3, 3, 0, q); RUN(0, 80);
                    #define LOUD(from, n_) ({ const int f_ = (from); double s_ = 0; for (int k_ = f_; k_ < f_ + (n_); k_++) s_ += w[0][k_] * w[0][k_]; sqrt(s_ / (n_)); })
                    for (int h = 0; h < 3; h++) { top[h] = 0; for (int i = h * gap; i < h * gap + gap / 2; i += 100) top[h] = fmax(top[h], LOUD(i, 400)); }
                    for (int h = 0; h < 2; h++) low[h] = LOUD((h + 1) * gap - 420, 400);
                    for (int h = 0; h < 2; h++) dip = fmin(dip, 20 * log10(fmin(top[h], top[h + 1]) / (low[h] + 1e-6)));
                    least = fmin(least, dip); sum += dip; cnt++;
                }
                printf("three hits %s: %.0f dB between them, at the least %.0f\n", q ? "SLOW" : "in a step", sum / cnt, least);
                check("a roll is heard", sum / cnt > (q ? 9 : 5) && least > -1);
            }
            for (int hits = 3; hits < 5; hits++) for (int cut = 0; cut < 2; cut++) {        /* SLOW: over two steps; a hit on the second of them cuts it off */
                FRESH(P); z.beat_len = 24576; o.sound[P] = DRUM_CLICK; own_set(o.hit[P], 4, 3); own_roll_set(&o, P, 4, hits, 0, 1); if (cut) own_set(o.hit[P], 5, 3); RUN(0, 300); n = HITS(300);
                printf("%d SLOW%s: %d heard, %.0f apart\n", hits, cut ? ", and one on its second step" : "", n, n > 1 ? at[1] - at[0] : 0);
                check("a slow roll", n == (cut ? (hits + 1) / 2 + 1 : hits) && fabs(at[0] - 4 * step) < 1000 && fabs(at[1] - at[0] - 2. * step / hits) < 520);
            }
            {   /* a drum's late hit, and the next step's early one: both are heard */
                FRESH(P); o.sound[P] = DRUM_CLICK; own_set(o.hit[P], 4, 3); own_set(o.hit[P], 5, 3); own_fine(&o, P, 4, WHEN_ALL, 8); own_fine(&o, P, 5, WHEN_ALL, -4); RUN(0, 300); n = HITS(300);
                printf("late, and the next one early: %d heard, %.0f apart\n", n, n > 1 ? at[1] - at[0] : 0); check("late and early", n == 2 && fabs(at[1] - at[0] - .25 * step) < 400);
            }
            {   /* one from v0.0.27 reads the same: a shape on a step with one hit is no slow roll */
                own_t q; int32_t h, w_; memset(&q, 0, sizeof q); q.on = 1; own_set(q.shape[P], 3, 2); own_set(q.hits[P], 5, 2); own_set(q.shape[P], 5, 1); q.fine[P][7] = (uint8_t)(3 | 9 << 4);
                toy_own_new(&q); check("an old roll", !own_roll(&q, P, 3, &h, &w_) && h == 1 && !own_roll(&q, P, 5, &h, &w_) && h == 3 && w_ == 1 && own_nudge(&q, P, 7) == -7 && own_when(&q, P, 7) == 3);
                for (int hits = 1; hits < 5; hits++) for (int way = 0; way < 3; way++) for (int slow = 0; slow < (hits > 2) + 1; slow++) { own_roll_set(&q, P, 9, hits, way, slow); check("a roll is kept", own_roll(&q, P, 9, &h, &w_) == slow && h == hits && (w_ == way || hits == 1)); }
                for (int to = -15; to < 16; to++) { own_fine(&q, P, 9, 5, to); check("a nudge is kept", own_nudge(&q, P, 9) == to && own_when(&q, P, 9) == 5); }
            }
            z.beat_len = 24576;
        }
        z.drums = 0;
    }
    if (on(12)) {   /* the filter's envelope, ACID, PUMP, SPLIT and LONG */
        static toy_ctl_t z; static float w[4][700 * N];
        static own_t o;
        #define RESET() do { toy_init(eb); memset(&z, 0, sizeof z); z.mix = 1; z.held_level = z.you_level = z.drum_level = 1; z.v1 = .5f; z.cut = 1; z.beat_len = 24576; z.sound = S_SAW; z.own = &o; \
            z.route = TOY_PLACE(0, 0, 0) | TOY_PLACE(1, 0, 1) | TOY_PLACE(2, 0, 2); for (int b_ = 0; b_ < 200; b_++) { if (b_ < 128) z.ev[z.ev_w++ % TOY_EV] = (uint32_t)b_; toy_process(&z, 0, out, N); } } while (0)
        #define GO(from, n_) do { for (int b_ = (from); b_ < (from) + (n_); b_++) { toy_process(&z, 0, out, N); for (int i_ = 0; i_ < N; i_++) { w[0][b_ * N + i_] = out[2 * i_] / 8388608.f; w[1][b_ * N + i_] = out[2 * i_ + 1] / 8388608.f; } } } while (0)
        #define KEY(n_, on_) z.ev[z.ev_w++ % TOY_EV] = (uint32_t)(n_) | ((on_) ? 256u : 0u)
        #define RMS(c_, b_, n_) ({ double e_ = 0; for (int i_ = (b_) * N; i_ < ((b_) + (n_)) * N; i_++) e_ += w[c_][i_] * w[c_][i_]; sqrt(e_ / ((n_) * N)); })
        #define BRIGHT(b_, n_) ({ double e_ = 0; for (int i_ = (b_) * N + 1; i_ < ((b_) + (n_)) * N; i_++) { const double d_ = w[0][i_] - w[0][i_ - 1]; e_ += d_ * d_; } sqrt(e_ / ((n_) * N)) / (RMS(0, b_, n_) + 1e-9); })
        #define HEIGHT(b_, n_) ({ int best_ = 0; double most_ = -9; for (int lag_ = 60; lag_ < 900; lag_++) { double e_ = 0, a_ = 0; for (int i_ = (b_) * N; i_ < ((b_) + (n_)) * N - 900; i_++) { e_ += w[0][i_] * w[0][i_ + lag_]; a_ += w[0][i_] * w[0][i_]; } e_ /= a_; if (e_ > most_ + .02) { most_ = e_; best_ = lag_; } } 69 + 12 * log2(TOY_SR / best_ / 440); })
        {   /* it opens up to the cutoff from so far below it, and a new note opens it again; off, it is not there at all */
            double b[4];
            RESET(); z.cut = .9f; z.fen_by = .8f; z.fen_d = 150; KEY(48, 1); GO(0, 200); b[0] = BRIGHT(1, 3); b[1] = BRIGHT(150, 20); KEY(55, 1); GO(200, 100); b[2] = BRIGHT(202, 3); b[3] = BRIGHT(280, 15);
            printf("filter envelope: as bright as %.3f, later %.3f; a new note %.3f, later %.3f\n", b[0], b[1], b[2], b[3]); check("the filter's envelope", b[0] > 1.5 * b[1] && b[2] > 1.4 * b[3]);
            RESET(); z.cut = .9f; z.fen_by = .8f; z.fen_a = 400; z.fen_s = 1; z.fen_d = 100; KEY(48, 1); GO(0, 200); b[0] = BRIGHT(2, 3); b[1] = BRIGHT(150, 20); printf("slowly: %.3f, later %.3f\n", b[0], b[1]); check("its attack", b[1] > 1.5 * b[0]);
            for (int q = 0; q < 2; q++) { RESET(); z.cut = .6f; if (q) { z.fen_a = 99; z.fen_d = 300; z.fen_s = .4f; } KEY(48, 1); GO(0, 100); b[q] = BRIGHT(2, 3); b[2 + q] = BRIGHT(50, 40); }
            printf("off: %.3f and %.3f, %.3f and %.3f\n", b[0], b[1], b[2], b[3]); check("off: nothing of it", fabs(b[1] / b[0] - 1) < .1 && fabs(b[3] / b[2] - 1) < .1);
        }
        {   /* ACID: one voice; with a key down it slides to the next, and back as that is let go */
            double h[4];
            RESET(); z.sound = S_ACID; z.v1 = 0; z.v2 = .5f; KEY(45, 1); GO(0, 80); h[0] = HEIGHT(40, 30); KEY(52, 1); GO(80, 80); h[1] = HEIGHT(120, 30); h[3] = RMS(0, 81, 4) / RMS(0, 74, 4); KEY(52, 0); GO(160, 80); h[2] = HEIGHT(200, 30); KEY(45, 0); GO(240, 200);
            printf("ACID: %.1f, then %.1f, back at %.1f; %.2f as loud over the slide; silent after: %.5f\n", h[0], h[1], h[2], h[3], RMS(0, 420, 20));
            check("it slides, and back", fabs(h[1] - h[0] - 7) < .4 && fabs(h[2] - h[0]) < .3 && h[3] > .5 && h[3] < 2 && RMS(0, 420, 20) < 1e-4);
            for (int q = 0; q < 2; q++) for (int v = 0; v < 2; v++) { RESET(); z.sound = S_ACID; z.v1 = q; z.v2 = v; z.cut = .5f; z.reso = 1; z.fen_by = 1; z.fen_d = 200; for (int k = 0; k < 20; k++) { KEY(36 + 5 * k % 40, 1); GO(30 * k % 600, 15); KEY(36 + 5 * k % 40, 0); GO(30 * k % 600 + 15, 15); } for (int i = 0; i < 600 * N; i++) if (!(fabsf(w[0][i]) <= 1)) { check("ACID in range", 0); break; } }
        }
        {   /* ACID's accents: by the step, yours and a loop's; a hard note has one anywhere, also slid to; in a loop, and in LONG */
            static loop_t lp[TOY_LOOPS]; static lane_t la[TOY_LANES]; uint32_t got = 0, e[3]; int q;
            #define STEP24 24
            for (q = 0; q < 2; q++) {
                memset(lp, 0, sizeof lp); memset(la, 0, sizeof la); lp[0].len = 16; lp[0].n = 1; lp[1].gone = 1; for (int i = 0; i < 16; i++) { la[0].cell[i] = (uint8_t)(40 + i % 3); la[0].stop[i] = 128; }
                la[0].cell[1] |= CELL_TURNED; la[0].cell[3] |= CELL_TURNED;      /* (2 has one, 4 has none) */
                la[0].stop[7] = la[0].stop[8] = la[0].stop[10] = TO_NEXT; la[0].cell[9] |= CELL_TURNED;                 /* 9, 10 and 12 are slid to: 10 hard */
                RESET(); z.sound = S_SINE; z.loop = lp; z.lane = la; z.drums = 0; z.via = 0; for (int k = 0; k < 2; k++) { z.loop_pace[k] = 1; z.loop_level[k] = 1; z.loop_as[k] = (heard_t){.v2 = .6f, .cut = 1, .env_d = 50, .sound = S_ACID}; }
                if (q) z.loop_way[0].acc = 0xFFFF ^ ACCENTS;                     /* (its preset has them all) */
                GO(0, 20); z.play++; z.beat = BEAT_FIRST | ((z.beat >> 2) + 1) << 2; got = 0;
                for (float push = 0, b = 0; b < 16 * STEP24 - 8; b++) { GO(0, 1); if (ST.loop_at[0] >= 0 && eng[1].push > push + .05f) got |= 1u << (int)ST.loop_at[0]; push = eng[1].push; }
                printf("a loop's accents: %04x\n", got); check("a loop's accents, by its steps", got == (q ? 0xFFFFu & ~(2u | 8u | 0x100u | 0x800u) : ((ACCENTS ^ 2u ^ 8u) | 0x200u)));
            }
            /* yours, standing (the steps are counted), and hard */
            for (q = 0; q < 3; q++) { RESET(); z.sound = S_ACID; z.v2 = .6f; z.acc = ACCENTS; GO(0, 4); z.ev[z.ev_w++ % TOY_EV] = 40 | 256 | (q ? 512 : 0); GO(0, 2); e[q] = eng[0].hard; if (q == 2) { KEY(45, 1); GO(0, 2); check("slid to, softly: as it was", eng[0].turned == 0); eng[0].push = 0; z.ev[z.ev_w++ % TOY_EV] = 47 | 768; GO(0, 1); check("slid to, hard", eng[0].push > .3f && eng[0].hard); } KEY(40, 0); KEY(45, 0); KEY(47, 0); GO(0, 20); z.ev[z.ev_w++ % TOY_EV] = 41 | 256; GO(0, 2); check("the next one is not", !eng[0].hard); KEY(41, 0); GO(0, 20); }
            check("a hard note has an accent, a soft one has not", !e[0] && e[1] && e[2]);
            {   /* LONG: a soft one, a hard one */
                static uint32_t ev[4]; ev[0] = TAKE(40, 0, 32); ev[1] = TAKE(0, 64, TAKE_REST | TAKE_HARD); ev[2] = TAKE(43, 0, 32); ev[3] = TAKE(45, 64, 32);
                RESET(); z.sound = S_ACID; z.v2 = .6f; z.acc = ACCENTS; z.take = ev; z.take_n = 4; z.take_len = 16; z.take_on = 1; z.play++; z.beat = BEAT_FIRST | ((z.beat >> 2) + 1) << 2; got = 0;
                for (int b = 0; b < 6 * STEP24; b++) { GO(0, 1); if (vo[V_KEYS].on && eng[0].hard) got |= 1u << (int)ST.clock; }
                printf("LONG's accents: %x\n", got); check("LONG's hard note", got == 4u);
            }
            z.loop = 0; z.lane = 0;
        }
        {   /* PUMP: down on each kick, and up again within the beat; the drums are not touched */
            RESET(); z.sound = S_STRINGS; z.pump = .8f; z.drums = DRUM_OWN; memset(&o, 0, sizeof o); toy_own_from(&o, DRUM_OFF); o.sound[0] = DRUM_TECHNO; o.vol[0] = 0; for (int i = 0; i < 64; i += 4) own_set(o.hit[0], i, 3);
            KEY(60, 1); GO(0, 300); z.play = 1; z.beat = BEAT_FIRST | 1 << 2; GO(300, 384);
            double low = 9, high = 0; for (int b = 396; b < 680; b += 2) { low = fmin(low, RMS(0, b, 2)); high = fmax(high, RMS(0, b, 2)); }
            printf("PUMP 80: %.3f down to %.3f, without a kick %.3f\n", high, low, RMS(0, 250, 40)); check("PUMP", low < .5 * high && high > .6 * RMS(0, 250, 40));
        }
        {   /* SPLIT: you in the one, all else in the other */
            static int32_t rest[2 * N]; double e[2] = {0}, alone = 0;
            for (int q = 0; q < 3; q++) {
                RESET(); z.split = 1; z.drums = DRUM_ROCK; z.beat = BEAT_FIRST | 1 << 2; if (q != 1) KEY(60, 1); if (q != 0) z.play = 1;
                e[0] = e[1] = 0; for (int b = 0; b < 300; b++) { toy_process(&z, 0, out, N); toy_rest(rest, 1, 0, 0, N); for (int i = 0; i < N; i++) { e[0] += pow(out[2 * i] / 8388608., 2); e[1] += pow(rest[2 * i] / 8388608., 2); } }
                printf("SPLIT, %s: you %.1f, the rest %.1f\n", q == 0 ? "a key" : q == 1 ? "the drums" : "both", e[0], e[1]);
                check("SPLIT", q == 0 ? e[0] > 1 && e[1] < .001 : q == 1 ? e[0] < .001 && e[1] > 1 : e[0] > 1 && e[1] > 1); if (q == 1) alone = e[1]; if (q == 2) check("the rest is as it was", fabs(e[1] - alone) < .15 * alone);
            }
        }
        {   /* LONG: its notes, round and round; the keys say nothing meanwhile; then they do */
            const uint32_t T[5] = {TAKE(60, 0, take_len_of(3 * TAKE_TICK)), TAKE(67, 8 * TAKE_TICK, take_len_of(3 * TAKE_TICK)), TAKE(1, 2 * TAKE_TICK, MOVE_CUT << 10 | 40), TAKE(0, 2 * TAKE_TICK, 50 * 32), TAKE(0, 2 * TAKE_TICK, 0)};
            double h[3], q_[3]; toy_status_t t_;
            RESET(); z.sound = S_SAW; z.v1 = 0; z.take = T; z.take_n = 5; z.take_len = 16; z.take_on = 1; KEY(40, 1); z.play = 1; z.drums = 0; z.beat = BEAT_FIRST | 1 << 2; GO(0, 690);     /* (a sixteenth is 24 blocks) */
            h[0] = HEIGHT(30, 30); q_[0] = RMS(0, 130, 40); h[1] = HEIGHT(24 * 8 + 30, 30); h[2] = HEIGHT(24 * 12 + 12, 20); q_[1] = RMS(0, 24 * 15, 20); q_[2] = HEIGHT(24 * 16 + 30, 30);
            toy_status(&t_);
            printf("LONG: %.1f, silence %.4f, %.1f, the Otamatone's %.1f, silence %.4f, and again %.1f; at %d\n", h[0], q_[0], h[1], h[2], q_[1], q_[2], t_.take_at);
            check("LONG", fabs(h[0] - 60) < .3 && q_[0] < .003 && fabs(h[1] - 67) < .3 && fabs(h[2] - 50) < .4 && q_[1] < .01 && fabs(q_[2] - 60) < .3);
            z.take_on = 0; z.play = 0; GO(0, 60); KEY(52, 1); GO(60, 60); printf("then a key: %.1f\n", HEIGHT(80, 30)); check("the keys are back", fabs(HEIGHT(80, 30) - 52) < .3);
        }
    }
    if (fails) printf("%d FAILED\n", fails);
    else if (part < 0) printf("engine: all passed\n");
    return fails != 0;
}
