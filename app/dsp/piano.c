/* SPDX-License-Identifier: GPL-3.0-only */
/* What a hammer strikes: PIANO, strings (piano.h), and TOY PIANO, steel rods. */
typedef struct { float ph[7], inc[7], a[7], da[7], ix[3], dix[3], nz, dnz; svf_t f[3]; svfc_t c[3]; float g[3]; int32_t blow; } hit_t;
static inline float wrapped(float p) { p -= (float)(int32_t)p; if (p < 0) p += 1; return p < 1 ? p : 0; }     /* (a hair below 0, and 1 is what it rounds to) */
/* a number for each key, always the same, -1 .. 1: no two of them are alike */
static float key_odd(float note, uint32_t salt)
{
    uint32_t s = ((uint32_t)(int32_t)(note + 0.5f) + salt * 131u) * 2654435761u;
    s ^= s >> 15;
    noise(&s);
    return noise(&s);
}
static void hit_to(hit_t *q, int32_t k, float a, float dn, int32_t first)
{
    if (a < 1e-5f) a = 0;                /* (gone: and no numbers too small to count with) */
    if (first) q->a[k] = a;
    q->da[k] = a > 0 || q->a[k] > 1e-6f ? (a - q->a[k]) * dn : 0;
    if (a <= 0 && q->da[k] == 0) q->a[k] = 0;
}
static void thump(hit_t *q, float f0, float g0, float f1, float g1, float f2, float g2)
{
    svf_set(&q->c[0], f0, 2.5f); svf_set(&q->c[1], f1, 2); svf_set(&q->c[2], f2, 1);
    q->g[0] = g0; q->g[1] = g1; q->g[2] = g2;
}
/* the piano: three pairs, one sine that shakes another (piano.h), the first of them two strings. Their phases are whole numbers, 2^28 to a turn: they come round by themselves. The
 * two strings are counted as one that swells and leans as the two of them would. A pair that has died away is not counted, nor the hammer's noise once it is over */
#define PTURN 268435456.0f
typedef struct { uint32_t ph[6]; int32_t inc[6], blow; float a[3], da[3], ix[3], dix[3], apart, nz, dnz; svf_t f[3]; svfc_t c[3]; float g[3]; } piano_t;
_Static_assert(sizeof(piano_t) <= sizeof(hit_t), "in the same memory");
static inline float sinq(uint32_t p) { const uint32_t i = p >> 18 & (SIN_N - 1); return sin_t[i] + (sin_t[i + 1] - sin_t[i]) * ((float)(int32_t)(p & 0x3ffffu) * (1.0f / 262144)); }
static void piano_block(piano_t *q, float t, int32_t first, float note, float hz, float hammer, float ring, float dn)
{
    const float at = fm_clampf((note - 33) * (1.0f / 9), 0, PN - 1.001f), v = -1.7f + 3.7f * hammer, up = fm_exp2f(3.2f * (ring - 0.5f)) * (note > 96 ? fm_exp2f((96 - note) * 0.08f) : 1);
    const int32_t z = (int32_t)at;
    const float u = at - (float)z, b = PSTRETCH[z] * fm_exp2f(u * fm_log2f(PSTRETCH[z + 1] / PSTRETCH[z]));
    float p[15], w[6], left, tf, ts, g, two, one, beat = 0.32f + 0.10f * key_odd(note, 4);
    int32_t k;
    for (k = 0; k < 15; k++) p[k] = PIANO[z][k] + (PIANO[z + 1][k] - PIANO[z][k]) * u;
    left = (1 - p[14]) * fm_expf(-t / (fm_expf(p[13]) * up)) + p[14];
    tf = fm_expf(p[8]) * up; ts = fm_expf(p[9]) * up;
    w[0] = hz * fm_sqrtf(1 + b); w[1] = 2 * hz * fm_sqrtf(1 + 4 * b); w[2] = 7 * hz * fm_sqrtf(1 + 49 * b);
    w[3] = w[1] - w[0];
    w[4] = 3 * hz * fm_sqrtf(1 + 9 * b) - w[1];
    w[5] = (10 * hz * fm_sqrtf(1 + 100 * b) - 4 * hz * fm_sqrtf(1 + 16 * b)) * (1.0f / 6);
    if (first) { q->apart = 0; for (k = 0; k < 6; k++) q->ph[k] = 0; for (k = 0; k < 3; k++) q->f[k].a = q->f[k].b = 0; }
    /* the second string, a hair sharp: how far ahead it is, and what the two make together */
    g = (0.25f + 0.0011f * hz * (1 + 0.4f * key_odd(note, 5))) / TOY_SR;
    one = sin1(q->apart + 0.25f + 0.5f * g / dn);
    two = beat * (beat + (1 - beat) * one) / (1 - 2 * beat * (1 - beat) * (1 - one));
    q->apart = wrapped(q->apart + g / dn);
    one = fm_sqrtf(1 - 2 * beat * (1 - beat) * (1 - sin1(q->apart + 0.25f)));
    for (k = 0; k < 6; k++) q->inc[k] = (int32_t)(fm_minf(w[k] * (1.0f / TOY_SR) + (k ? 0 : two * g), 0.999f) * PTURN);
    for (k = 0; k < 3; k++) {
        const float s = k ? fm_expf(p[10 + k]) : 1;
        float a = w[k] < 0.4f * TOY_SR ? fm_expf(p[k] + (k ? 0.22f * key_odd(note, (uint32_t)k) : 0) + (k == 2 ? p[7] * v : 0)) * ((1 - p[10]) * fm_expf(-t / (tf * s)) + p[10] * fm_expf(-t / (ts * s))) : 0;
        const float i = fm_minf(fm_expf(p[3 + k] + (0.10f + p[6]) * v + 0.12f * key_odd(note, 6u + (uint32_t)k)) * left, 2.2f);
        if (!k) a *= one;
        if (a < 3e-5f) a = 0;
        if (first) { q->a[k] = a; q->ix[k] = i; }
        q->da[k] = (a - q->a[k]) * dn;
        if (a <= 0 && q->a[k] < 1e-6f) q->a[k] = q->da[k] = 0;
        q->dix[k] = (i - q->ix[k]) * dn;
    }
    g = fm_expf(0.55f * v) * fm_expf(-t * 38);
    if (first) q->nz = 0.6f * g;
    q->dnz = (g - q->nz) * dn; q->blow = t < 0.35f;
    if (first) {
        svf_set(&q->c[0], 95, 2.5f); svf_set(&q->c[1], 260 + 0.25f * hz, 2); svf_set(&q->c[2], 1100 + 0.8f * hz, 1);
        q->g[0] = 0.55f; q->g[1] = 0.20f + 0.10f * (note - 33) * (1.0f / 63); q->g[2] = 0.035f + 0.02f * hammer;
    }
}
/* a block of it, into x */
static void piano_play(piano_t *q, float *x, uint32_t n, uint32_t *seed)
{
    const float s28 = PTURN;
    float a, ix, da, dix;
    uint32_t i, m, c, dm, dc;
    int32_t k;
    for (i = 0; i < n; i++) x[i] = 0;
    for (k = 0; k < 3; k++) {
        if (q->a[k] == 0 && q->da[k] == 0) continue;
        a = q->a[k]; da = q->da[k]; ix = q->ix[k]; dix = q->dix[k]; c = q->ph[k]; dc = (uint32_t)q->inc[k];
        m = q->ph[3 + k]; dm = (uint32_t)q->inc[3 + k];
        for (i = 0; i < n; i++) { c += dc; m += dm; a += da; ix += dix; x[i] += a * sinq(c + (uint32_t)(int32_t)(ix * s28 * sinq(m))); }
        q->a[k] = a; q->ix[k] = ix; q->ph[k] = c; q->ph[3 + k] = m;
    }
    if (q->blow) for (i = 0; i < n; i++) {
        float w;
        q->nz += q->dnz;
        w = noise(seed) * q->nz;
        for (k = 0; k < 3; k++) x[i] += q->g[k] * svf_bp(&q->f[k], &q->c[k], w);
    }
    for (i = 0; i < n; i++) x[i] *= 0.62f;
}
/* rods held at one end: their own notes are 1, 6.27, 17.5 times as high; the box adds the 2nd and the 3rd. No two are quite in tune */
static void rods_block(hit_t *q, float t, int32_t first, float note, float hz, float hammer, float dn)
{
    static const float R[6] = {1, 2, 3.01f, 6.27f, 17.55f, 1}, D[6] = {1, 0.55f, 0.32f, 0.24f, 0.05f, 1.25f};
    const float life = 0.60f * fm_exp2f(-(note - 72) * (1.0f / 20)), hard = fm_exp2f(2.4f * (hammer - 0.5f));
    const float off = 0.10f * key_odd(note, 11), f = hz * fm_exp2f(off * (1.0f / 12));
    const float A[6] = {0.80f, 0.26f + 0.12f * key_odd(note, 12), 0.14f * hard, (0.30f + 0.12f * key_odd(note, 13)) * hard, 0.12f * hard * hard, 0.30f};
    int32_t k;
    for (k = 0; k < 6; k++) {
        const float w = f * R[k] * (k == 3 ? 1 + 0.02f * key_odd(note, 14) : 1) + (k == 5 ? 1.6f + 0.8f * key_odd(note, 15) : 0);
        q->inc[k] = fm_minf(w * (1.0f / TOY_SR), 0.999f);        /* (a very high note's are not heard, but still count) */
        if (first) q->ph[k] = 0;
        hit_to(q, k, w < 16000 ? A[k] * fm_expf(-t / (life * D[k])) : 0, dn, first);
    }
    if (first) for (k = 0; k < 3; k++) q->f[k].a = q->f[k].b = 0;
    { const float g = hard * fm_expf(-t * 95); if (first) q->nz = g; q->dnz = (g - q->nz) * dn; q->blow = t < 0.15f; }
    if (first) thump(q, 420, 0.5f, 1150, 0.55f, 3300, 0.22f);                    /* a plastic hammer, a wooden box */
}
static inline float rods_at(hit_t *q, float n)
{
    float y = 0;
    int32_t k;
    for (k = 0; k < 6; k++) { q->ph[k] += q->inc[k]; if (q->ph[k] >= 1) q->ph[k] -= 1; q->a[k] += q->da[k]; y += q->a[k] * sinp(q->ph[k]); }
    if (q->blow) {
        q->nz += q->dnz;
        n *= q->nz;
        for (k = 0; k < 3; k++) y += q->g[k] * svf_bp(&q->f[k], &q->c[k], n);
    }
    return 0.70f * y;
}
/* TOY PIANO's K2, BATTERY: full, a fresh one; lower, a drained one, as in an old toy synth. One for all its notes: every note pulls the voltage
 * down, chords more, and it creeps up again in the pauses. With it go the pitch, the chip's speed (its samples a second), how loud it can be, and near 0 it now and then gives up for a moment */
#define DRAINED 0.75f                    /* how empty it is at 0: 1 is all but dead */
typedef struct { float load, low, bend, wob, off, dip, rate, keep, held, at, gate, d1, d2; } bat_t;
static void battery(bat_t *B, uint32_t *seed, float full, float load, float bt)
{
    const float d = DRAINED * (1 - full), d2 = d * d;
    float down;
    B->low = d;
    if (full >= 0.999f) B->gate = 1;
    B->load += (load - B->load) * fm_minf(1, bt / (load > B->load ? 0.10f : 0.45f));
    if (B->load < 1e-9f) B->load = 0;
    B->wob += (noise(seed) - B->wob) * 0.035f;
    if (B->off > 0) B->off -= bt;                                              /* it has given up; how long yet */
    else if (d > 0.68f && load > 0.05f && rnd01(seed) < bt * 5.5f * (d - 0.68f) * (0.6f + B->load)) B->off = 0.05f + 0.17f * rnd01(seed);
    B->dip += ((B->off > 0 ? 1 : 0) - B->dip) * fm_minf(1, bt / (B->off > 0 ? 0.045f : 0.09f));
    down = 0.25f * d + 0.75f * d2 + 3.6f * d2 * B->load + 5.0f * B->dip;
    B->bend = -down + 1.6f * d2 * B->wob;
    B->rate = fm_minf(1, (24000.0f * fm_exp2f(-2.3f * d - 0.6f * d * B->load - B->dip)) / TOY_SR);
}
/* HISS: how much of its grit is heard, 1 all of it. The grit is what the few steps and the slow chip add to the sound; without it the sound is as dull and squashed */
#ifndef HISS
#define HISS 0.25f
#endif
static void battery_out(bat_t *B, float *mix, uint32_t n)
{
    const float d = B->low, up = 1 + 0.35f * d, wet = fm_minf(1, 2 * d), top = 1.10f - 0.65f * d, steps = 48.0f * fm_exp2f(-3.0f * d), g = 1 - 0.93f * B->dip, dg = (g - B->gate) / (float)n;
    const float in = 1 + 0.5f * d, lean = 0.35f * d, dc = sat(lean), dull = pole_hz(0.42f * B->rate * TOY_SR);
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float x = top * (sat(mix[i] * in / top + lean) - dc);              /* too little voltage: flat tops, more on one side */
        B->d1 += (x - B->d1) * dull; B->d2 += (B->d1 - B->d2) * dull;       /* as dull as the chip, but with no grit */
        B->at += B->rate;
        if (B->at >= 1) {
            const float q = x * steps * 2;
            B->at -= 1;
            B->held = (float)(int32_t)(q + (q < 0 ? -0.5f : 0.5f)) / (steps * 2);
        }
        B->keep += (B->held - B->keep) * 0.55f;
        B->gate += dg;
        mix[i] = (mix[i] + (up * (B->d2 + (B->keep - B->d2) * HISS) - mix[i]) * wet) * B->gate;
    }
    if (fm_fabsf(B->keep) < 1e-9f) B->keep = 0;                                /* (no numbers too small to count with) */
    if (fm_fabsf(B->d1) < 1e-9f) B->d1 = 0;
    if (fm_fabsf(B->d2) < 1e-9f) B->d2 = 0;
}
