/* SPDX-License-Identifier: GPL-3.0-only */
/* The measured instruments: a violin, a tenor sax and a trombone, all real (tools/real/make_real.py), sung at any pitch.
 * Each block the harmonics' strengths are read off the recordings, between the two pitches nearest and between soft and
 * loud, and one turn of the wave is made from them; it is played at the pitch wanted, so a slide has no steps and no
 * chipmunks. The bow's or the breath's own noise is played on top as it was recorded, never shifted (but for the bow's held noise: bow_hiss).
 * Strengths: 72 dB of range in thirds of a decibel; a frame (10 ms) after another, REAL_ATT of the start, `loop` held.
 * keep: 0 every held frame is there; 1 every other, a line between them; 2 the ones between as corrections of 4 bits, after them. */
#define REAL_ATT 32
typedef struct { uint8_t note, n; uint32_t f, p; } zone_t;
typedef struct { const zone_t *z; const uint8_t *f, *p; const int8_t *na, *nh; int32_t nz, loop, nna, nnh; float ga, gh, b0, b1; int32_t keep; } real_t;
#include "real_violin.h"
#include "real_sax.h"
#include "real_trombone.h"
static const real_t *real_of(int32_t k) { return k == S_SAX ? &REAL_SAX : k == S_STRINGS ? &REAL_VIOLIN : k == S_BRASS ? &REAL_TROMBONE : 0; }
#define VT 256
typedef struct { float tab[2][VT + 1], at, nz_at, rate, hiss[6], hiss_at; int32_t now, noise; } bow_t;     /* two turns: the last block's, this one's; hiss: STRINGS' bow noise, the last six of it */
static float vdb[256], lg2[101];
typedef struct { float vre[VT], vim[VT]; } turn_t;                  /* where a turn is worked out: one for each core */
static void real_init(void)
{
    int32_t i;
    for (i = 1; i <= 100; i++) lg2[i] = fm_log2f((float)i);
    for (i = 0; i < 256; i++) vdb[i] = i ? fm_exp2f(((float)i * (1.0f / 3.0f) - 72.0f) * 0.16609640f) : 0;
}
/* a turn of the wave from its harmonics: vre[h] the strength of the sine h, 1 .. VT / 2 - 1. An inverse FFT, in place, of half the length: the wave is real, so its even
 * points go in the real half and its odd ones in the imaginary; out: they stand so in vre and vim */
#define HT (VT / 2)
static void turn_make(float *vre, float *vim)
{
    uint32_t i, j = 0, k, len;
    vre[0] = vim[0] = 0;
    for (k = 1; k <= HT / 2; k++) {      /* (k and HT - k from the same two strengths) */
        const uint32_t m = HT - k, at = k * (SIN_N / VT);
        const float a = vre[k], b = vre[m], s = 0.5f * (a + b), d = 0.5f * (a - b), c = s * sin_t[at + SIN_N / 4], w = s * sin_t[at];
        vre[k] = c; vim[k] = w - d;
        vre[m] = -c; vim[m] = w + d;
    }
    for (i = 1; i < HT; i++) {
        uint32_t bit = HT >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { float t = vre[i]; vre[i] = vre[j]; vre[j] = t; t = vim[i]; vim[i] = vim[j]; vim[j] = t; }
    }
    for (len = 2; len <= HT; len <<= 1) {
        const uint32_t h = len >> 1, st = SIN_N / len;
        for (k = 0; k < h; k++) {
            const float wi = sin_t[k * st], wr = sin_t[k * st + SIN_N / 4];
            for (i = k; i < HT; i += len) {
                const float r = vre[i + h] * wr - vim[i + h] * wi, m = vre[i + h] * wi + vim[i + h] * wr;
                vre[i + h] = vre[i] - r; vim[i + h] = vim[i] - m;
                vre[i] += r; vim[i] += m;
            }
        }
    }
}
static void bow_begin(const real_t *q, bow_t *b, float note, float odd)
{
    b->at = 0;
    b->nz_at = 0;
    b->rate = 1 + 0.06f * odd;           /* (no two notes quite alike) */
    b->noise = note < q->b0 ? 0 : note < q->b1 ? 1 : 2;
}
/* vre: the harmonics' strengths; b's next turn of the wave from them */
static void turn_out(turn_t *W, bow_t *b, float hz)
{
    float *const vre = W->vre, *const vim = W->vim;
    float *out;
    int32_t h;
    for (h = 1; h <= 100; h++) {
        const float w = (float)h * (FM_PI / VT);
        if ((float)h * hz > 15500.0f) vre[h] = 0;
        vre[h] *= 1 + w * w * (1.0f / 3.0f);                                     /* (what reading between points takes away) */
    }
    turn_make(vre, vim);
    b->now ^= 1;
    out = b->tab[b->now];
    for (h = 0; h < HT; h++) { out[2 * h] = vre[h]; out[2 * h + 1] = vim[h]; }
    out[VT] = out[0];
}
static int32_t bow_zone(const real_t *q, float note, float *t)
{
    int32_t z = 0;
    while (z < q->nz - 2 && note >= (float)q->z[z + 1].note) z++;
    *t = fm_clampf((note - (float)q->z[z].note) / (float)(q->z[z + 1].note - q->z[z].note), 0, 1);
    return z;
}
/* the harmonics' strengths, a held frame of `from` */
static void bow_held(const real_t *q, const uint8_t *from, int32_t n, int32_t i, float *o)
{
    static const int8_t FIX[16] = {-40, -24, -15, -10, -6, -4, -2, -1, 0, 1, 2, 4, 7, 12, 20, 34};
    const int32_t half = q->loop / 2;
    const uint8_t *a = from + (q->keep ? i / 2 : i) * n, *b = from + (i / 2 + 1 < half ? i / 2 + 1 : 0) * n;
    int32_t h;
    if (!q->keep || !(i & 1)) for (h = 0; h < n; h++) o[h] = vdb[a[h]];
    else if (q->keep == 1) for (h = 0; h < n; h++) o[h] = 0.5f * (vdb[a[h]] + vdb[b[h]]);
    else {
        const uint8_t *c = from + half * n + i / 2 * ((n + 1) / 2);
        for (h = 0; h < n; h++) {
            const int32_t v = ((a[h] + b[h] + 1) >> 1) + FIX[c[h >> 1] >> (4 * (h & 1)) & 15];
            o[h] = vdb[v < 0 ? 0 : v > 255 ? 255 : v];
        }
    }
}
static void bow_frame(const real_t *q, const uint8_t *from, int32_t n, int32_t i, float *o)          /* the start's, then a held one */
{
    int32_t h;
    if (i >= REAL_ATT) bow_held(q, from + REAL_ATT * n, n, i - REAL_ATT, o);
    else for (h = 0; h < n; h++) o[h] = vdb[from[i * n + h]];
}
static void bow_block(turn_t *W, const real_t *q, bow_t *b, float note, float hz, float loud, float mute, float edge, float bt, float sway)    /* the next turn of the string */
{
    float *const vre = W->vre, *const vim = W->vim;
    float t;
    const int32_t z = bow_zone(q, note, &t), i0 = (int32_t)b->at, i1 = i0 + 1 < REAL_ATT + q->loop ? i0 + 1 : REAL_ATT;
    const float f = b->at - (float)i0;
    const int32_t p0 = i0 < REAL_ATT ? 0 : i0 - REAL_ATT, p1 = i1 < REAL_ATT ? 0 : i1 - REAL_ATT;
    int32_t h, k;
    for (h = 0; h < VT; h++) vre[h] = vim[h] = 0;
    for (k = 0; k < 2; k++) {
        const int32_t n = q->z[z + k].n;
        const float g = k ? t : 1 - t;
        int32_t m;
        for (m = 0; m < 2; m++) {        /* the two frames it is between, each soft and loud (vim: room for that, before the turn is made) */
            const float w = (m ? f : 1 - f) * g, wl = w * loud, ws = w - wl;
            bow_frame(q, &q->f[q->z[z + k].f], n, m ? i1 : i0, vim); bow_held(q, &q->p[q->z[z + k].p], n, m ? p1 : p0, vim + 100);
            for (h = 0; h < n; h++) vre[h + 1] += vim[h] * wl + vim[100 + h] * ws;
        }
    }
    for (h = 0; h < 200; h++) vim[h] = 0;
    if (note > (float)q->z[q->nz - 1].note) {                                    /* above what was recorded: purer, as they are up there */
        const float fall = fm_exp2f(((float)q->z[q->nz - 1].note - note) * 0.022f);
        float g = 1;
        for (h = 2; h <= 100; h++) vre[h] *= g *= fall;
    }
    if (mute > 0)                        /* a mute in the bell: only what is near 1,700 Hz gets out well */
        for (h = 1; h <= 100; h++) if (vre[h] > 0) {
            const float o = 1.5f * fm_log2f((float)h * hz * (1.0f / 1700.0f));
            vre[h] *= 1 + mute * (0.10f + 2.4f * fm_expf(-o * o) - 1);
        }
    if (edge > 0) {                      /* brassier: more of what is high, as loud as before */
        float e0 = 1e-9f, e1 = 1e-9f, q2;
        for (h = 1; h <= 100; h++) { e0 += vre[h] * vre[h]; vre[h] *= fm_exp2f(edge * lg2[h]); e1 += vre[h] * vre[h]; }
        q2 = fm_sqrtf(e0 / e1);
        for (h = 1; h <= 100; h++) vre[h] *= q2;
    }
    if (sway != 0)                       /* the body of the violin rings at its own pitches: as the vibrato moves, each harmonic comes and goes */
        for (h = 2; h <= 60; h++) if (vre[h] > 0) {
            const float q = (float)h * hz * (1.0f / 520.0f);
            vre[h] *= 1 + 0.42f * (sin1(q) - sin1(q * (1 - 0.0578f * sway)));
        }
    turn_out(W, b, hz);
    b->at += bt * 100.0f * b->rate;
    while (b->at >= (float)(REAL_ATT + q->loop)) b->at -= (float)q->loop;
}
static inline float bow_turn(const float *tab, float ph)
{
    const float x = ph * VT;
    const int32_t i = (int32_t)x;
    return tab[i] + (tab[i + 1] - tab[i]) * (x - (float)i);
}
/* the bow on the string, the breath: the start's scrape as it was recorded, then what goes on; hiss: that, when it is made (bow_hiss) */
static inline float bow_noise(const real_t *q, bow_t *b, const float *hiss)
{
    const float x = b->nz_at;
    const int32_t i = (int32_t)x;
    const float f = x - (float)i;
    float y;
    b->nz_at += 0.49980f;                                                        /* (22,050 Hz played at 44,118) */
    if (i < q->nna - 1) {
        const int8_t *p = &q->na[b->noise * q->nna + i];
        y = ((float)p[0] + (float)(p[1] - p[0]) * f) * q->ga;
        if (i > q->nna - 750) {                                                   /* the start fades as the rest comes in */
            const int32_t j = i - (q->nna - 750);
            y += (hiss ? *hiss : (float)q->nh[j] * q->gh) * (float)j * (1.0f / 750.0f);
        }
        return y;
    } else {
        const int32_t j = i - (q->nna - 750);
        if (hiss) { b->nz_at -= 0.4998f; return *hiss; }                         /* (it stays where it is) */
        const int32_t k = j < q->nnh ? j : j - q->nnh, l = k + 1 < q->nnh ? k + 1 : 0;      /* its end runs into its beginning */
        if (i >= q->nna + q->nnh) b->nz_at -= (float)q->nnh;                     /* (once round, and never back into the start) */
        return ((float)q->nh[k] + (float)(q->nh[l] - q->nh[k]) * f) * q->gh;
    }
}
/* the bow's own noise as it goes on: made, not recorded, so nothing in it comes round again. Shaped like a real one's (six poles) */
static inline float bow_hiss(bow_t *b, uint32_t *seed)
{
    static const float A[6] = {0.9562f, -0.8523f, 0.6074f, -0.2322f, 0.3262f, -0.0885f};
    b->hiss_at += 0.4998f;
    if (b->hiss_at >= 1) {
        float y = 0.0386f * noise(seed);
        int32_t j;
        b->hiss_at -= 1;
        for (j = 0; j < 6; j++) y += A[j] * b->hiss[j];
        for (j = 5; j > 0; j--) b->hiss[j] = b->hiss[j - 1];
        b->hiss[0] = y;
    }
    return b->hiss[1] + (b->hiss[0] - b->hiss[1]) * b->hiss_at;
}
/* a plucked string, t seconds after: each harmonic as the finger's place and hardness left it, the high ones gone first */
static void pluck_block(turn_t *W, bow_t *b, float t, float hz, float sharp, float ring)
{
    float *const vre = W->vre, *const vim = W->vim;
    const float at = 0.22f - 0.12f * sharp, k = 2.1f - 1.25f * sharp, life = 0.13f * fm_exp2f(5 * ring) * fm_exp2f(0.35f * fm_log2f(330.0f / hz)), dull = 0.05f - 0.042f * sharp;
    float e = 1e-9f;
    int32_t h;
    for (h = 0; h < VT; h++) vre[h] = vim[h] = 0;
    for (h = 1; h <= 60 && (float)h * hz < 15000.0f; h++) {
        const float a = sin1((float)h * at * 0.5f) * fm_exp2f(-k * lg2[h]);
        e += a * a;
        vre[h] = a * fm_exp2f(-1.44f * t / life * (1 + dull * (float)(h * h - 1)));
        if (fm_fabsf(vre[h]) < 1e-7f) vre[h] = 0;            /* (gone: no numbers too small to count with) */
    }
    e = 0.55f / fm_sqrtf(e);
    for (h = 1; h <= 60; h++) vre[h] *= e;
    turn_out(W, b, hz);
}
/* an electric organ: nine drawbars, sines of 16' 8' 5 1/3' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1', all of them turns of the 16' one, so one table has
 * them. `bars`: mellow .. a jazz trio's .. all pulled out. It is made anew only when something has moved (b->noise: both tables are alike) */
static void organ_block(turn_t *W, bow_t *b, float hz, float bars, int first)
{
    float *const vre = W->vre, *const vim = W->vim;
    static const uint8_t H[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16};
    static const float REG[4][9] = {{0.30f, 1, 0, 0.12f, 0, 0, 0, 0, 0}, {0.80f, 1, 0.80f, 0.25f, 0, 0, 0, 0, 0}, {0.90f, 1, 0.75f, 0.75f, 0.35f, 0.40f, 0.10f, 0.12f, 0.40f}, {1, 1, 0.9f, 1, 0.9f, 1, 0.75f, 0.75f, 1}};
    const float at = fm_clampf(bars, 0, 1) * 3;
    const int32_t r = at >= 2.99f ? 2 : (int32_t)at;
    float e = 1e-9f;
    int32_t h;
    if (!first && fm_fabsf(bars - b->at) < 0.001f && fm_fabsf(hz - b->nz_at) < 0.04f * hz) {
        if (!b->noise) { b->now ^= 1; for (h = 0; h <= VT; h++) b->tab[b->now][h] = b->tab[b->now ^ 1][h]; b->noise = 1; }
        return;
    }
    b->at = bars; b->nz_at = hz; b->noise = 0;
    for (h = 0; h < VT; h++) vre[h] = vim[h] = 0;
    for (h = 0; h < 9; h++) {
        const float a = REG[r][h] + (REG[r + 1][h] - REG[r][h]) * (at - (float)r);
        int32_t k = H[h];
        while (k > 4 && (float)k * hz > 12000.0f) k >>= 1;                       /* (too high: an octave down, as in the real ones) */
        vre[k] += a;
        e += a * a;
    }
    e = 0.62f / fm_sqrtf(e);
    for (h = 1; h <= 16; h++) vre[h] *= e;
    turn_out(W, b, hz * 0.5f);
    if (first) { for (h = 0; h <= VT; h++) b->tab[b->now ^ 1][h] = b->tab[b->now][h]; b->noise = 1; }
}
