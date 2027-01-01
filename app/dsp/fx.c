/* SPDX-License-Identifier: GPL-3.0-only */
/* The thirteen effects. Three sets of three units, each unit any effect, in the piece of the memory it is given; toy.c sends the sound through them in the
 * order asked. L, R: a block, changed in place. a: how much, 0 .. 1; b and c: the effect's own two settings. */
#define NG 7
typedef struct { float at, step, u, du, l, r; } grain_t;
static grain_t bags[4][NG];              /* (each that needs one has two ninths of the memory at least: there are no more than four) */
typedef struct {
    uint32_t seed;
    int16_t *fm;
    int32_t ninth, room;                 /* its piece of the memory begins there, and is so large */
    uint32_t fw, fclr;                   /* where it writes; how much of the memory is still to be cleared */
    int32_t fx_now;
    float fa, fb, fc_, ba, bb, bc, lfo1, lfo2, fl[8], fz[8];
    uint32_t ri[8], ra, rb;              /* the room's lines */
    float rlp[8], rg[8];
    grain_t *gr;                         /* GRAINS' and LO-FI REVERB's: a bag of them */
    float gr_wait;
} fx_t;
static fx_t fxu[3][TOY_FX], fxd;         /* fxd: the mixer's reverb */
static float sends[256];                 /* what goes into that */
static int16_t *fx_all;                  /* the memory */
static int32_t fx_bagged(const grain_t *b) { int32_t i; for (i = 0; i < 3 * TOY_FX; i++) if (fxu[i / TOY_FX][i % TOY_FX].gr == b) return 1; return 0; }
#define fseed (X->seed)
#define fm (X->fm)
#define fw (X->fw)
#define fclr (X->fclr)
#define fx_now (X->fx_now)
#define fa (X->fa)
#define fb (X->fb)
#define c (X->fc_)
#define lfo1 (X->lfo1)
#define lfo2 (X->lfo2)
#define fl (X->fl)
#define fz (X->fz)
#define ri (X->ri)
#define ra (X->ra)
#define rb (X->rb)
#define rlp (X->rlp)
#define rg (X->rg)
#define gr (X->gr)
#define gr_wait (X->gr_wait)

static inline int16_t s16(float x) { x *= 16000.0f; return (int16_t)(x > 32000.0f ? 32000.0f : x < -32000.0f ? -32000.0f : x); }
#define F16 (1.0f / 16000.0f)
#define RING 32768u
static inline float ring_at(const fx_t *X, const int16_t *m, float back)      /* so many samples ago, between them too; back >= 1 */
{
    const int32_t i = (int32_t)back;
    const float f = back - (float)i, a = m[(fw - (uint32_t)i) & (RING - 1u)], b = m[(fw - (uint32_t)i - 1u) & (RING - 1u)];
    return (a + (b - a) * f) * F16;
}
static inline float near_at(const fx_t *X, const int16_t *m, float back)      /* the same, in a ring of 1024 */
{
    const int32_t i = (int32_t)back;
    const float f = back - (float)i, a = m[(fw - (uint32_t)i) & 1023u], b = m[(fw - (uint32_t)i - 1u) & 1023u];
    return (a + (b - a) * f) * F16;
}

/* a room: two diffusers, then eight lines that feed each other */
static const uint16_t RL[8] = {1361, 1511, 1747, 1907, 2081, 2213, 2297, 2339};
#define ROOM_MEM 16416                   /* 960 and all of those */
static void room_set(fx_t *X, float seconds, float rate, uint32_t half)
{
    int32_t i;
    for (i = 0; i < 8; i++) rg[i] = fm_exp2f(-9.966f * (float)(RL[i] >> half) / (seconds * rate));
}
static inline void room(fx_t *X, float x, float damp, uint32_t half, float *l, float *r)
{
    int16_t *m = fm;
    float s = 0, v[8], y, z;
    int32_t i;
    y = m[ra] * F16; z = x - 0.62f * y; m[ra] = s16(z); x = y + 0.62f * z;
    if (++ra >= 347) ra = 0;
    y = m[347 + rb] * F16; z = x - 0.62f * y; m[347 + rb] = s16(z); x = y + 0.62f * z;
    if (++rb >= 613) rb = 0;
    m += 960;
    for (i = 0; i < 8; i++) {
        rlp[i] += (m[ri[i]] * F16 - rlp[i]) * damp;
        v[i] = rlp[i] * rg[i];
        s += v[i];
        m += RL[i];
    }
    s *= 0.25f;
    m = fm + 960;
    for (i = 0; i < 8; i++) {
        m[ri[i]] = s16(x * 0.5f + v[i] - s);
        if (++ri[i] >= (uint32_t)(RL[i] >> half)) ri[i] = 0;
        m += RL[i];
    }
    *l = v[0] - v[2] + v[4] + v[6];
    *r = v[1] + v[3] - v[5] + v[7];
}

/* a galaxy, at half the rate, so that the memory lasts twice as long: four diffusers (2048 each), then eight long lines (4096 each)
 * with a diffuser in each (1024): every time round there are more echoes, and closer together, until it is a cloud */
static const uint16_t GD[4] = {557, 887, 1361, 1931}, GL[8] = {2011, 2311, 2633, 2879, 3109, 3391, 3637, 3911},
                      GA[8] = {347, 431, 521, 601, 683, 769, 859, 947};
#define G16 (1.0f / 64000.0f)            /* (finer steps than the others: it goes round for a minute) */
static inline int16_t g16(float x, uint32_t dust)      /* dust: 0 .. 1023, of a step */
{
    x = x * 64000.0f;
    x = x > 32000.0f ? 32000.0f : x < -32000.0f ? -32000.0f : x;
    return dust ? (int16_t)((int32_t)(x + 32768.0f + (float)dust * (1.0f / 1024)) - 32768) : (int16_t)x;
}
#define GALAXY_AP (4 * 2048)
#define GALAXY_LINE (GALAXY_AP + 8 * 1024)   /* .. 49152 */

/* two diodes across the sound, hard but with a little knee; and its integral (it is the mean of the curve between two samples that is
 * wanted, not the curve at each: that takes most of the false tones away) */
static inline float diodes(float x) { const float q = x * x; return x > 1.25f ? 1.0f : x < -1.25f ? -1.0f : x * (1 - 0.08192f * q * q); }
static inline float diodes_sum(float x)
{
    const float q = x * x;
    if (q > 1.5625f) return fm_fabsf(x) - 0.5208333f;
    return q * (0.5f - 0.0136533f * q * q);
}

/* and x, held between lo and hi: its integral, for the same reason */
static inline float held_sum(float x, float lo, float hi) { const float h = x > hi ? hi : x < lo ? lo : x; return h * (x - 0.5f * h); }

static int32_t fx_taken(const fx_t *X, int32_t ninth, int32_t room)              /* another still sounds there */
{
    int32_t i;
    for (i = 0; i <= 3 * TOY_FX; i++) {
        const fx_t *Y = i < 3 * TOY_FX ? &fxu[i / TOY_FX][i % TOY_FX] : &fxd;
        if (Y != X && Y->room && room && ninth < Y->ninth + Y->room && Y->ninth < ninth + room) return 1;
    }
    return 0;
}
/* one unit, one block. ninth: where its memory is. share: of all effects, how much; mod: what the LFOs add to a, b and c */
static void fx_block(fx_t *X, int32_t want, int32_t ninth, float share, float amount, float own, float more, const float *mod, const float *reso_hz, float *L, float *R, uint32_t n)
{
    const int timed = want == FX_DELAY || want == FX_TAPE || want == FX_TREM;
    const float a0 = fa, bt = 1.0f / TOY_SR;
    float a, da, wet, b, b0, db, k1, k2, g1, gm;
    uint32_t i;
    int32_t j;
    for (i = 0; i < 8; i++) {            /* what has died away is gone: numbers too small are slow to count with */
        if (fm_fabsf(fl[i]) < 1e-12f) fl[i] = 0;
        if (fm_fabsf(fz[i]) < 1e-12f) fz[i] = 0;
        if (fm_fabsf(rlp[i]) < 1e-12f) rlp[i] = 0;
    }
    /* (as an effect is changed its settings can come a block before it: never out of its range) */
    own = timed ? fm_clampf(own, 300, 32290) : fm_clampf(own, 0, 1);
    more = fm_clampf(more, 0, 1);
    if (want != fx_now || (X->room && ninth != X->ninth)) {  /* the old one fades out, then its memory is wiped a piece at a time */
        fa = X->ba = 0;
        if (a0 < 0.001f) {
            const int32_t room_ = toy_room(want), wait = ninth + room_ > TOY_ROOM || fx_taken(X, ninth, room_);
            fx_now = wait ? FX_NONE : want; X->room = wait ? 0 : room_; X->ninth = ninth; fm = fx_all + ninth * TOY_NINTH;
            fb = X->bb = own; c = X->bc = more; fclr = (uint32_t)X->room * TOY_NINTH; fw = 0; ra = rb = 0; gr_wait = 0;
            for (i = 0; i < 8; i++) ri[i] = 0, rlp[i] = rg[i] = fl[i] = fz[i] = 0;
            gr = 0;
            if (fx_now == FX_GRAIN || fx_now == FX_LOFI) {
                for (j = 0; j < 4 && fx_bagged(bags[j]); j++) {}
                gr = bags[j & 3];
                for (i = 0; i < NG; i++) gr[i].du = 0;
            }
        }
    } else if (fclr) {
        const uint32_t k = fclr > 7000 ? 7000 : fclr;
        for (i = 0; i < k; i++) fm[fclr - 1u - i] = 0;
        fclr -= k;
    } else {                             /* ba, bb, bc: as set, smoothly; and the LFOs on top of that */
        X->ba += (amount - X->ba) * 0.12f;
        if (X->ba < 0.0005f && amount <= 0) X->ba = 0;
        fa = share * fm_clampf(X->ba + mod[0], 0, 1);
    }
    b0 = b = fb;
    if (want == fx_now) {
        X->bb += (own - X->bb) * 0.05f; X->bc += (more - X->bc) * 0.05f;
        fb = !timed ? fm_clampf(X->bb + mod[1], 0, 1) : mod[1] == 0 ? X->bb :    /* a speed: an octave either way; a time: up to a sixth */
             fm_clampf(want == FX_TREM ? X->bb * fm_exp2f(-2 * mod[1]) : X->bb * (1 + mod[1] * fm_fabsf(mod[1]) * 0.6f), 300, 32290);
        c = fm_clampf(X->bc + mod[2], 0, 1);
    }                                    /* (a time glides, as a tape's would) */
    db = (fb - b0) / (float)n;
    if (fclr || fx_now == FX_NONE) return;
    da = (fa - a0) / (float)n;
    a = a0;
#define LFO(p, hz) do { p += (hz) * bt; if (p >= 1.0f) p -= 1.0f; } while (0)
    switch (fx_now) {
    case FX_DELAY:                       /* clean. TIME, REPEATS */
        k1 = 0.88f * c;
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            const float d = ring_at(X, fm, b), e = ring_at(X, fm, 0.5f * b);
            a += da; b += db; fw++;
            fm[fw & (RING - 1u)] = s16(x0 + d * k1);
            L[i] = dl + 0.85f * d * a * 0.8f; R[i] = dr + (0.6f * d + 0.35f * e) * a * 0.8f;
        }
        break;
    case FX_TAPE:                        /* a tape loop: it dulls and thickens with each pass, and hisses a little; TIME, WOBBLE */
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float d, x;
            a += da; b += db; LFO(lfo1, 0.7f); LFO(lfo2, 6.3f); fw++;
            d = ring_at(X, fm, b + 4 * c * c * (95 * sinp(lfo1) + 9 * sinp(lfo2)));
            fl[0] += (d - fl[0]) * 0.30f; fl[1] += (fl[0] - fl[1]) * 0.42f;      /* the head: no treble */
            fl[2] += (fl[1] - fl[2]) * 0.018f; d = fl[1] - fl[2];                /* nor bass */
            x = x0 + d * (0.25f + 0.65f * a) + 0.0012f * noise(&fseed) * a;
            fm[fw & (RING - 1u)] = s16(sat(x * 1.5f) * 0.72f);
            L[i] = dl * (1 - 0.15f * a) + d * a * 1.05f; R[i] = dr * (1 - 0.15f * a) + d * a * 1.05f;
        }
        break;
    case FX_LOFI: {                      /* a cheap old room: 14.7 kHz, a worn motor. CRUNCH, SIZE */
        int16_t *m = fm + ROOM_MEM;
        room_set(X, 0.4f + 7.0f * c * c, TOY_SR / 3.0f, 1);
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);
            a += da; b += db; LFO(lfo1, 1.1f);
            fl[0] += (x0 - fl[0]) * 0.35f; fl[1] += (fl[0] - fl[1]) * 0.35f;
            if (++fz[7] >= 3) {
                float l, r;
                fz[7] = 0;
                room(X, fl[1], 0.42f, 1, &l, &r);
                {   /* cut into grains: soft ones, and among them, more with CRUNCH, short ones held in coarse steps; under them the room itself, so it stays clear */
                    float gl = 0, g_r = 0;
                    fw++; m[(fw & 16383u) * 2] = s16(l); m[(fw & 16383u) * 2 + 1] = s16(r);
                    if (--gr_wait <= 0) {
                        const int rough = rnd01(&fseed) < 0.04f + 0.22f * b;
                        const float base = rough ? 90 + 110 * b : 130 + 230 * b, len = base * (0.6f + 0.8f * rnd01(&fseed));
                        gr_wait = base * (0.26f + 0.08f * b) * (0.7f + 0.6f * rnd01(&fseed));
                        for (j = 0; j < NG && gr[j].du > 0; j++) {}
                        if (j < NG) {
                            const float g = (rough ? 0.6f : 1.0f) * (1 - (0.3f + 0.3f * b) * rnd01(&fseed)), p = rnd01(&fseed);
                            gr[j].step = rough ? (float)(2 + (int32_t)(b * 2.4f * rnd01(&fseed))) : 1;
                            gr[j].at = (float)(int32_t)(1 + rnd01(&fseed) * 500);
                            gr[j].u = 0; gr[j].du = 1 / len; gr[j].l = g * (0.3f + 0.7f * p); gr[j].r = g * (1 - 0.7f * p);
                        }
                    }
                    for (j = 0; j < NG; j++) if (gr[j].du > 0) {
                        const uint32_t h = (uint32_t)gr[j].step, at = (fw - (uint32_t)gr[j].at) / h * h & 16383u;
                        float w = gr[j].u * (1 - gr[j].u) * 4;
                        gl += m[at * 2] * F16 * w * gr[j].l; g_r += m[at * 2 + 1] * F16 * w * gr[j].r;
                        gr[j].u += gr[j].du; if (gr[j].u >= 1) gr[j].du = 0;
                    }
                    fz[2] += (gl - fz[2]) * 0.05f; fz[3] += (g_r - fz[3]) * 0.05f;       /* (less of the lows: 115 Hz) */
                    fl[4] += (gl - fl[4]) * 0.52f; fl[5] += (g_r - fl[5]) * 0.52f;           /* no hard edges */
                    fz[0] = 0.68f * l + 0.48f * (fl[4] - 0.6f * fz[2]); fz[1] = 0.68f * r + 0.48f * (fl[5] - 0.6f * fz[3]);
                }
            }
            fl[2] += (fz[0] - fl[2]) * 0.5f; fl[3] += (fz[1] - fl[3]) * 0.5f;
            wet = a * (0.45f + 0.55f * a) * (0.95f + 0.09f * sinp(lfo1));           /* AMOUNT: from a hint of it; what you play stays as it is */
            L[i] = dl * (1 - 0.12f * a) + sat(fl[2] * 1.3f) * wet; R[i] = dr * (1 - 0.12f * a) + sat(fl[3] * 1.3f) * wet;
        }
        break;
    }
    case FX_REVERB:                      /* a smooth hall. SIZE, TONE */
        room_set(X, 0.5f + 7.5f * fb * fb, TOY_SR, 0);
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float l, r;
            a += da;
            room(X, x0, 0.2f + 0.7f * c, 0, &l, &r);
            L[i] = dl * (1 - 0.35f * a) + l * a * 0.85f; R[i] = dr * (1 - 0.35f * a) + r * a * 0.85f;
        }
        break;
    case FX_ROOM: {                      /* a plain room for all that the mixer sends there; L, R: it is added to them. SIZE. The bass drum stays dry and tight (the lows are kept out), and nothing hisses */
        room_set(X, 0.4f + 3.6f * fb, TOY_SR, 0);
        k1 = 1.6f * (fb > 0.25f ? fm_sqrtf(1.3f / (0.4f + 3.6f * fb)) : 1);       /* (a longer one is not to be a louder one) */
        for (i = 0; i < n; i++) {
            const float x0 = sends[i];
            float l, r;
            a += da;
            fl[0] += (x0 - fl[0]) * 0.022f; fl[1] += (x0 - fl[0] - fl[1]) * 0.022f;                    /* 150 Hz, twice */
            room(X, x0 - fl[0] - fl[1], 0.42f, 0, &l, &r);
            L[i] += l * a * k1; R[i] += r * a * k1;
        }
        break;
    }
    case FX_GRAIN:                       /* little pieces of the last 0.7 s. SIZE of them; PITCH: how many are moved, an octave up or down, or backwards */
        k1 = 0.4f + 1.2f * fb;
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float l = 0, r = 0;
            a += da; fw++;
            fm[fw & (RING - 1u)] = s16(x0 + 0.35f * a * fl[0]);
            if (--gr_wait <= 0) {
                static const float ST[8] = {1, 2, 1, 0.5f, -1, 2, 1.5f, 1};
                gr_wait = (900 + 2200 * rnd01(&fseed)) * k1;
                for (j = 0; j < NG && gr[j].du > 0; j++) {}
                if (j < NG) {
                    const float len = (3000 + 5500 * rnd01(&fseed)) * k1, p = rnd01(&fseed), st = rnd01(&fseed) < 2 * c ? ST[(fseed >> 20) & 7u] : 1.0f;
                    gr[j].step = 1.0f - st;                                      /* how fast it falls behind */
                    gr[j].at = 40 + (st > 1 ? len * (st - 1) : 0) + rnd01(&fseed) * fm_minf(13000, 32000 - 2 * len);
                    gr[j].u = 0; gr[j].du = 1.0f / len;
                    gr[j].l = 0.35f + 0.5f * p; gr[j].r = 0.85f - 0.5f * p;
                }
            }
            for (j = 0; j < NG; j++) if (gr[j].du > 0) {
                const float w = gr[j].u * (1 - gr[j].u) * 4, y = ring_at(X, fm, gr[j].at) * w * w;
                l += y * gr[j].l; r += y * gr[j].r;
                gr[j].at += gr[j].step; gr[j].u += gr[j].du;
                if (gr[j].u >= 1) gr[j].du = 0;
            }
            fl[0] += ((l + r) * 0.4f - fl[0]) * 0.4f;
            L[i] = dl * (1 - 0.6f * a) + l * a * 1.1f; R[i] = dr * (1 - 0.6f * a) + r * a * 1.1f;
        }
        break;
    case FX_DRIVE:                       /* a valve amp: lopsided, so even harmonics too; twice the rate, for less dirt. TONE, GAIN: how hard it is driven */
        k1 = 0.12f + 0.6f * fb; k2 = 0.2f + 0.7f * fb;
        g1 = 1.5f + 22.0f * c * c; if (fl[5] <= 0) fl[5] = g1;
        { const float low = fm_maxf(0, 1 - c * (1 / 0.45f)); gm = (0.62f - 0.14f * c) * (1 + 0.9f * low * fm_sqrtf(low)); }        /* (as loud however hard it is driven, as near as can be) */
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float g, x, y0, y1, y;
            a += da;
            g = fl[5] += (g1 - fl[5]) * 0.004f;
            fl[4] += (x0 - fl[4]) * 0.02f;                                    /* (less bass in: it stays tight) */
            x = (x0 - fl[4] * 0.6f) * g;
            y0 = sat(0.5f * (x + fl[0]) + 0.25f); y1 = sat(x + 0.25f);
            fl[0] = x;
            y = 0.5f * (y0 + y1);
            fl[1] += (y - fl[1]) * 0.003f; y -= fl[1];
            fl[2] += (y - fl[2]) * k1; fl[3] += (fl[2] - fl[3]) * k2;      /* the cabinet */
            { const float o = fl[3] * a * gm; L[i] = dl * (1 - a) + o; R[i] = dr * (1 - a) + o; }
        }
        break;
    case FX_BACK: {                      /* what you played turned round: it swells up out of nothing, in a hall. LENGTH, SPACE: the hall */
        const float W = 4000 + 12000 * fb;
        int16_t *m = fm + ROOM_MEM;
        room_set(X, 1.6f + 1.8f * fa, TOY_SR, 0);
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float y = 0, l, r;
            a += da; fw++;
            m[fw & (RING - 1u)] = s16(x0);
            lfo1 += 1.0f / W; if (lfo1 >= 1.0f) lfo1 -= 1.0f;
            for (j = 0; j < 2; j++) {
                float u = lfo1 + 0.5f * (float)j, w;
                if (u >= 1.0f) u -= 1.0f;
                w = u < 0.88f ? u * (1 / 0.88f) : (1 - u) * (1 / 0.12f);
                y += ring_at(X, m, 2 + 2 * W * u) * w * w;
            }
            room(X, y, 0.5f, 0, &l, &r);
            L[i] = dl * (1 - 0.65f * a) + (y * 0.55f + l * 1.5f * c) * a; R[i] = dr * (1 - 0.65f * a) + (y * 0.55f + r * 1.5f * c) * a;
        }
        break;
    }
    case FX_TREM:                        /* an old amp's lamp: quick to light, slower to dim. SPEED, SHAPE: soft .. chopped */
        k1 = TOY_SR / fb; k2 = 1 + 14 * c * c;
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i];
            float s;
            a += da; LFO(lfo1, k1);
            s = fm_clampf(0.5f + 0.5f * k2 * sinp(lfo1), 0, 1);
            fl[0] += (s - fl[0]) * (s > fl[0] ? 0.004f : 0.0016f) * k2;
            s = 1.0f + 0.15f * a - a * 1.12f * (1 - fl[0]);
            L[i] = dl * s; R[i] = dr * s;
        }
        break;
    case FX_RESO: {                      /* four strings, tuned on the keys: they ring along with what is near them. RING, TONE */
        float g[4], in[4], to[4];
        const float t60 = 0.25f * fm_exp2f(5 * fb), soft = 0.2f + 0.8f * c;
        for (j = 0; j < 4; j++) {
            const float hz = reso_hz[j];
            to[j] = hz > 0 ? TOY_SR / hz - (1 / soft - 1) : 0;                            /* (less what the string's own dullness delays) */
            g[j] = hz > 0 ? fm_exp2f(-9.966f / (hz * t60)) : 0;
            in[j] = hz > 0 ? 0.55f * fm_sqrtf(1 - g[j]) : 0;
            if (fz[j] <= 0) fz[j] = to[j];
        }
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);
            float o[4], l, r, q;
            a += da; fw++;
            for (j = 0; j < 4; j++) {
                int16_t *m = fm + 1024 * j;
                if (to[j] <= 0) { o[j] = 0; m[fw & 1023u] = 0; continue; }
                fz[j] += (to[j] - fz[j]) * 0.0008f;                              /* (a new note slides there) */
                {
                    const int32_t k = (int32_t)fz[j];
                    const float f = fz[j] - (float)k, p = m[(fw - (uint32_t)k) & 1023u], s = m[(fw - (uint32_t)k - 1u) & 1023u];
                    fl[j] += ((p + (s - p) * f) * F16 - fl[j]) * soft;
                }
                o[j] = fl[j];
                m[fw & 1023u] = s16(x0 * in[j] + o[j] * g[j]);
            }
            l = o[0] + 0.45f * o[1] + 0.8f * o[2] + 0.3f * o[3]; r = 0.3f * o[0] + 0.8f * o[1] + 0.45f * o[2] + o[3];
            q = fm_fabsf(l) + fm_fabsf(r);
            fl[4] += (q - fl[4]) * (q > fl[4] ? 0.01f : 0.0003f);                /* a hand on them when all ring at once */
            q = 3.2f * a / (1 + 2.2f * fl[4]);
            L[i] = dl * (1 - 0.55f * a) + l * q; R[i] = dr * (1 - 0.55f * a) + r * q;
        }
        break;
    }
    case FX_CASS: {                      /* all of it on a worn cassette in an old player: dull and squashed, holes in the tape, and the works to be heard. WOBBLE, SPEAKER: a good one .. a toy's */
        const float deep = 130 * fb * fb, q0 = fm_minf(1, a0 * 5), dq = (fm_minf(1, fa * 5) - q0) / (float)n;
        const float heavy = want == fx_now ? fa : a0;        /* (as it goes it fades, and is otherwise as it was) */
        const float top = 0.62f - 0.34f * heavy, low = 0.004f + 0.062f * c * c, high = 0.8f - 0.52f * c, box = 0.6f * c, mono = 0.5f * c, over = fm_maxf(0, (c - 0.7f) * (1 / 0.3f)), tiny = over * over;
        float q = q0, pk = 0, run, works;
        for (i = 0; i < n; i++) { const float x = fm_fabsf(L[i]) + fm_fabsf(R[i]); if (x > pk) pk = x; }
        /* the motor: it runs while there is something to play, and dies away some seconds after. (To v0.0.25 with a clunk of the key each time: it was taken for a fault, a crackle now and then) */
        if (pk > 0.004f) fz[0] = 1; else fz[0] = fz[0] > 0.0011f ? fz[0] - 0.0011f : 0;
        run = fm_minf(1, 8 * fz[0]);
        if (--gr_wait <= 0) { gr_wait = 30 + 60 * rnd01(&fseed); fz[1] = noise(&fseed); }                       /* the motor drifts to somewhere else */
        if (--rlp[6] <= 0) {             /* a thin spot in the tape, 25 .. 130 ms, or what is between two: 1 .. 7 s, but now and then two come close together */
            if (fz[2] > 0 || fa < 0.05f) { fz[2] = 0; rlp[6] = rnd01(&fseed) < 0.1f ? 10 + 16 * rnd01(&fseed) : (350 + 800 * rnd01(&fseed)) * (1.4f - 0.7f * fa); }
            else { fz[2] = (0.35f + 0.4f * rnd01(&fseed)) * (0.55f + 0.45f * fa); rlp[6] = 4 + 18 * rnd01(&fseed) * rnd01(&fseed); }
        }
        works = (0.5f + 0.5f * heavy) * 0.032f;
        k1 = 1 + 2.2f * heavy + 3 * heavy * heavy; k2 = (0.98f + 0.12f * heavy + 0.75f * heavy * heavy + 0.6f * c) / k1;      /* (AMOUNT: more and more grit) */
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i];
            const float was = lfo2;
            float back, f, h, l, r, m;
            int16_t *t;
            uint32_t p;
            int32_t w;
            q += dq; LFO(lfo1, 1.4f * (1 + 0.45f * fz[3])); LFO(lfo2, 5.7f); fw++;      /* an uneven wow, and a flutter on top */
            fz[3] += (fz[1] - fz[3]) * 0.00006f; fz[4] += (fz[2] - fz[4]) * 0.002f; fz[5] += (deep - fz[5]) * 0.0005f;
            t = fm + 2 * (fw & 1023u);
            t[0] = s16(sat(dl * k1)); t[1] = s16(sat(dr * k1));
            back = 2 + fz[5] * (1.75f + sinp(lfo1) + 0.45f * fz[3] + 0.19f * (1 + 0.6f * fz[3]) * sinp(lfo2));
            w = (int32_t)back; f = back - (float)w; p = fw - (uint32_t)w;
            t = fm + 2 * (p & 1023u); l = t[0]; r = t[1];
            t = fm + 2 * ((p - 1u) & 1023u); l = (l + (t[0] - l) * f) * F16; r = (r + (t[1] - r) * f) * F16;
            /* the works. What is low, made every eighth sample and a line drawn between: a whirr that comes and goes with the reels */
            if (!(i & 7u)) {
                rlp[2] += 0.55f * rlp[3]; rlp[3] += 0.55f * (noise(&fseed) * run * (0.06f + 0.028f * sinp(lfo1)) - rlp[2] - 0.45f * rlp[3]);      /* 490 Hz */
                fz[6] = (rlp[3] - rlp[7]) * 0.125f;
            }
            rlp[7] += fz[6];
            /* a wheel that ticks, every other tooth harder: 2.3 kHz */
            if (lfo2 < was) { fz[7] = 1 - fz[7]; rlp[1] += (0.05f + 0.07f * fz[7] + 0.04f * noise(&fseed)) * run; }
            rlp[0] += 0.33f * rlp[1]; rlp[1] -= 0.33f * (rlp[0] + 0.22f * rlp[1]);
            h = (rlp[7] + rlp[1]) * works;
            f = 1 - fz[4];
            l *= f; r *= f;
            f = top * (1 - 0.6f * fz[4]);
            fl[0] += (l - fl[0]) * f; fl[1] += (r - fl[1]) * f;                  /* the head */
            m = (fl[0] - fl[1]) * mono; l = fl[0] - m; r = fl[1] + m;
            fl[2] += (l - fl[2]) * low; fl[3] += (r - fl[3]) * low; l -= fl[2]; r -= fl[3];                         /* the speaker: no bass, */
            fl[4] += (l - fl[4]) * high; fl[5] += (r - fl[5]) * high;            /* little treble, */
            m = 0.5f * (fl[4] + fl[5]);
            fl[6] += 0.16f * fl[7]; fl[7] += 0.16f * (m - fl[6] - 0.55f * fl[7]);                                   /* and a box that honks, 1.1 kHz */
            m = fl[7] * box;
            l = (fl[4] + m) * k2; r = (fl[5] + m) * k2;
            if (tiny > 0) {              /* the last third of SPEAKER: a cone the size of a coin. Next to nothing below 900 Hz, and it rattles when pushed */
                m = 0.5f * (l + r);
                rg[0] += (m - rg[0]) * 0.13f; m -= rg[0]; rg[1] += (m - rg[1]) * 0.13f; m -= rg[1];
                m = sat(6.5f * m + 0.2f) - 0.197f; rg[4] += (m - rg[4]) * 0.003f; m -= rg[4]; rg[2] += (m - rg[2]) * 0.33f; rg[3] += (rg[2] - rg[3]) * 0.4f;
                m = 0.7f * rg[3]; l += (m - l) * tiny; r += (m - r) * tiny;
            }
            l += h; r += h;              /* (the works are in the room, not on the tape) */
            L[i] = dl + (l - dl) * q; R[i] = dr + (r - dr) * q;
        }
        break;
    }
    case FX_GALAXY: {                    /* huge: it opens slowly and hardly ends. SIZE: how far apart, how slowly; LENGTH: 2 .. 64 s */
        const float over = fm_maxf(0, (fb - 0.75f) * 4), vast = over * over,       /* the last quarter of SIZE: slower to open, wider, deeper, and what is played stands further off */
            size = 0.2f + 0.8f * fb + 0.03f * vast, k = 0.35f + 0.37f * fb + 0.08f * vast, kl = 0.55f + 0.15f * vast, floor_ = 0.02f - 0.011f * vast,
            near_ = 0.4f + 0.25f * vast, mid = 0.5f * (1 + 0.25f * vast), side = 0.5f * (1 + 0.4f * vast), hn = 2.0f / (float)n;
        const float t60 = 2 * fm_exp2f(5 * c) * (1 + 0.6f * vast * (1 - c));      /* (its longest is long enough) */
        float dd[8], g0, gi;
        const uint32_t dust = fl[7] > 0.0015f ? 1023u : 0;      /* rounded by chance, so the end of it stays smooth; and at last to nothing */
        LFO(lfo1, 0.11f * (float)n); LFO(lfo2, 0.23f * (float)n);
        for (j = 0; j < 8; j++) {        /* each line drifts a little, by itself; SIZE moves them no faster than a semitone's worth */
            float p = (j & 1 ? lfo1 : lfo2) + 0.125f * (float)j, to;
            if (p >= 1.0f) p -= 1.0f;
            to = (float)GL[j] * size + (9 + 20 * vast) * sinp(p);
            if (fz[j] <= 0) fz[j] = to;
            dd[j] = fm_clampf((to - fz[j]) * hn, -0.06f, 0.06f);
            rg[j] = fm_exp2f(-9.966f * (fz[j] + (float)GA[j]) / (t60 * (TOY_SR * 0.5f)));
            if (fm_fabsf(rlp[j]) < 1e-9f) rlp[j] = 0;
        }
        g0 = fm_sqrtf(fm_sqrtf(1 - rg[4] * rg[4]));      /* (long: less of each moment goes in, as more of them are in there) */
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i];
            a += da;
            fl[0] += (0.5f * (dl + dr) - fl[0]) * 0.6f;
            ra ^= 1u;
            if (ra) {
                int16_t *m = fm;
                float x, y, z, s = 0, v[8];
                fw++; noise(&fseed);
                fl[1] += (fl[0] - fl[1]) * floor_;       /* (no rumble: 70 Hz, 30 at the largest) */
                gi = 0.6f * g0 / (1 + 6 * fl[7]);     /* a full one takes in less: it never bursts */
                x = (fl[0] - fl[1]) * gi;
                for (j = 0; j < 4; j++) {
                    y = m[(fw - GD[j]) & 2047u] * G16; z = x - k * y; m[fw & 2047u] = g16(z, (fseed >> (9 + j)) & dust); x = y + k * z;
                    m += 2048;
                }
                for (j = 0; j < 8; j++) {
                    const int16_t *d = fm + GALAXY_LINE + 4096 * j;
                    const int32_t q = (int32_t)(fz[j] += dd[j]);
                    const float f = fz[j] - (float)q, p = d[(fw - (uint32_t)q) & 4095u], o = d[(fw - (uint32_t)q - 1u) & 4095u];
                    rlp[j] += ((p + (o - p) * f) * G16 - rlp[j]) * 0.78f;
                    y = m[(fw - GA[j]) & 1023u] * G16; z = rlp[j] - kl * y; m[fw & 1023u] = g16(z, (fseed >> (13 + j)) & dust);
                    v[j] = (y + kl * z) * rg[j];
                    s += v[j];
                    m += 1024;
                }
                s *= 0.25f;
                for (j = 0; j < 8; j++) { m[fw & 4095u] = g16((j & 1 ? -x : x) * 0.5f + v[j] - s, (fseed >> (6 + j)) & dust); m += 4096; }
                fl[2] = fl[4]; fl[3] = fl[5];
                x = 2.4f * (v[0] - v[2] + v[4] + v[6]); y = 2.4f * (v[1] + v[3] - v[5] + v[7]);
                z = 0.42f * (fm_fabsf(x) + fm_fabsf(y));
                s = (x + y) * mid; x = (x - y) * side; fl[4] = s + x; fl[5] = s - x;
                fl[7] += (z - fl[7]) * 0.0004f;
                L[i] = dl * (1 - near_ * a) + 0.5f * (fl[2] + fl[4]) * a; R[i] = dr * (1 - near_ * a) + 0.5f * (fl[3] + fl[5]) * a;
            } else { L[i] = dl * (1 - near_ * a) + fl[4] * a; R[i] = dr * (1 - near_ * a) + fl[5] * a; }
        }
        break;
    }
    case FX_FUZZ: {                      /* a hard distortion after the best known pedal with a slow op-amp: the more GAIN, the less treble it keeps up with,
                                          * then two diodes cut it flat. In volts and at twice the rate. FILTER: up is darker, as on the pedal; GAIN */
        const float rd = 100 * fm_exp2f(10 * c), slow = 1.1e6f / (1 + rd * (1 / 43.36f));                      /* the pedal's 100 k; what the op-amp has left */
        const float kf = 1 - fm_expf(-FM_TWO_PI * fm_minf(16000, 32000 * fm_exp2f(-6.07f * fb)) * bt);
        const float kh = 1 - fm_expf(-FM_TWO_PI * 1539 * bt), kl = 1 - fm_expf(-FM_TWO_PI * 60 * bt);
        const float ks = slow > 80000 ? 1 : 1 - fm_expf(-FM_PI * slow * bt), dg = 1.0f / (float)n;
        float pk = 0, gate, gd;
        for (i = 0; i < n; i++) { const float x = fm_fabsf(L[i] + R[i]); if (x > pk) pk = x; }
        fz[0] = pk > fz[0] ? pk : fz[0] + (pk - fz[0]) * 0.09f;                  /* so much gain that hiss alone would roar, and that a note stays as loud until */
        gate = fm_clampf((0.5f * fz[0] - 0.002f) / (0.01f + 0.032f * c), 0, 1);  /* it is all but gone: so it sinks with the note's last part, and is silent when nothing plays */
        gm = (0.48f - 0.1f * c) * gate * gate;                                   /* (about as loud however hard it is driven) */
        if (fz[4] <= 0) fz[4] = rd;
        gd = (gm - fz[5]) * dg; g1 = (rd - fz[4]) * dg;
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float to, mid, y = 0.5f * fz[6];
            a += da; fz[4] += g1; fz[5] += gd;
            fl[0] += (x0 - fl[0]) * kh; fl[1] += (x0 - fl[1]) * kl;
            to = x0 + fz[4] * ((x0 - fl[0]) * (1 / 47.0f) + (x0 - fl[1]) * (1 / 560.0f));                      /* what it should put out .. */
            mid = 0.5f * (to + fl[2]);
            for (j = 0; j < 2; j++) {    /* .. and does */
                const float was = fl[3], u0 = ((j ? mid : fl[2]) - was) * ks, u1 = ((j ? to : mid) - was) * ks, du = u1 - u0;
                const float lo = fm_maxf(-3.4f, -4.2f - was), hi = fm_minf(3.4f, 4.2f - was);                    /* 0.3 V a us at most, and it has 9 V */
                const float v = fl[3] = was + (fm_fabsf(du) < 0.05f ? fm_clampf(0.5f * (u0 + u1), lo, hi) : (held_sum(u1, lo, hi) - held_sum(u0, lo, hi)) / du);
                const float p = was * (1 / 0.6f), q = v * (1 / 0.6f), d = q - p;
                const float e = fm_fabsf(d) < 0.02f ? diodes(0.5f * (p + q)) : (diodes_sum(q) - diodes_sum(p)) / d;
                y += j ? 0.5f * e : e; fz[6] = e;
            }
            fl[2] = to;
            fl[4] += (0.5f * y - fl[4]) * kf;
            fl[5] += (fl[4] - fl[5]) * 0.002f;
            { const float o = (fl[4] - fl[5]) * fz[5] * a; L[i] = dl * (1 - a) + o; R[i] = dr * (1 - a) + o; }
        }
        break;
    }
    default:                             /* CHORUS: a bucket brigade, two of them, swimming apart. SPEED, DEPTH */
        k1 = fm_exp2f(4 * fb - 2);
        for (i = 0; i < n; i++) {
            const float dl = L[i], dr = R[i], x0 = 0.5f * (dl + dr);                /* as it comes; its middle goes in */
            float p, l, r;
            a += da; LFO(lfo1, 0.55f * k1); LFO(lfo2, 0.83f * k1); fw++;
            fl[0] += (x0 - fl[0]) * 0.65f;
            fm[fw & (1023u)] = s16(fl[0]);
            p = lfo1 + 0.33f; if (p >= 1) p -= 1;
            l = near_at(X, fm, 420 + 200 * c * sinp(lfo1) + 40 * sinp(lfo2));
            r = near_at(X, fm, 560 + 200 * c * sinp(p) - 40 * sinp(lfo2));
            fl[1] += (l - fl[1]) * 0.6f; fl[2] += (r - fl[2]) * 0.6f;
            L[i] = dl * (1 - 0.25f * a) + (0.75f * fl[1] + 0.2f * fl[2]) * a; R[i] = dr * (1 - 0.25f * a) + (0.75f * fl[2] + 0.2f * fl[1]) * a;
        }
        break;
    }
#undef LFO
}

#undef fseed
#undef fm
#undef fw
#undef fclr
#undef fx_now
#undef fa
#undef fb
#undef c
#undef lfo1
#undef lfo2
#undef fl
#undef fz
#undef ri
#undef ra
#undef rb
#undef rlp
#undef rg
#undef gr
#undef gr_wait
