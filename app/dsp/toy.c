/* SPDX-License-Identifier: GPL-3.0-only */
/* TADPOLE's engine. The ear follows the pitch of the one note at the input, slides and all; the mouth sings that note
 * with one of sixteen voices. The keys sing too. */
#ifdef __PI32V2__                       /* (the FM-1: a corner of its memory outside .bss) */
#define TOY_SPARE __attribute__((section(".spare")))
#define TOY_POOL __attribute__((section(".pool")))
#else
#define TOY_SPARE
#define TOY_POOL
#endif
#include "toy.h"
#include "dsp_util.h"
#include "scales.h"
#if defined(__PI32V2__) || defined(PLAT_HOST) || defined(TOY_CORES)
#include "plat.h"
#else                                    /* (the engine by itself, in its tests: one core) */
static int plat_cpu2_on(void) { return 0; }
static int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
static int plat_cpu2_wait(void) { return 0; }
static uint32_t plat_core(void) { return 0; }
static uint32_t plat_ticks24(void) { return 0; }
#endif

/* ------------------------------------------------------------------ the ear --- */
#define HN 2048                          /* the input lately, at the full rate */
#define DN 512                           /* and at a quarter of it */
#define W4 160                           /* the coarse search: a window, the shortest and longest period (11 kHz) */
#define T4MIN 4
#define T4MAX 184                        /* 60 Hz */
#define WF 512
static float hist[HN] TOY_SPARE, dec[DN], lp1, lp2, lp3, hp, hp_b;
static uint32_t hw, dw, dph;
static float in_env, floor_lv = 0.002f, last_note, ear_note;
static int32_t ear_on, lost, doubt;
static float per, per_was;               /* the period found last, and the one before that; 0: none */
static int32_t looks;

static float fine(int32_t lag, float most)                   /* how unlike itself the input is, so many samples later; it stops counting once that is more than `most` */
{
    float d = 0;
    uint32_t i = (hw - 1) & (HN - 1), k = (hw - 1 - (uint32_t)lag) & (HN - 1);
    int32_t left = WF / 2;
    while (left > 0) {                   /* sixteen at a time, or up to where one of the two goes round */
        int32_t n = left < 16 ? left : 16;
        const int32_t a_ = (int32_t)(i >> 1) + 1, b_ = (int32_t)(k >> 1) + 1;
        const float *a = &hist[i], *b = &hist[k];
        if (a_ < n) n = a_;
        if (b_ < n) n = b_;
        i = (i - 2u * (uint32_t)n) & (HN - 1); k = (k - 2u * (uint32_t)n) & (HN - 1); left -= n;
        do { const float x = *a - *b; d += x * x; a -= 2; b -= 2; } while (--n);
        if (d > most) return d;
    }
    return d;
}
static float period_near(int32_t t0, int32_t r, float *how)    /* the best period within r of t0, between samples too */
{
    int32_t t, lo = t0 - r < 8 ? 8 : t0 - r, hi = t0 + r > 760 ? 760 : t0 + r, b = lo;
    float best = 1e9f, y0, y2, den;
    for (t = lo; t <= hi; t++) {
        const float d = fine(t, best);
        if (d < best) { best = d; b = t; }
    }
    *how = best;
    y0 = fine(b - 1, 1e9f); y2 = fine(b + 1, 1e9f);
    den = y0 - 2 * best + y2;
    return (float)b + (den > 1e-9f ? fm_clampf(0.5f * (y0 - y2) / den, -0.5f, 0.5f) : 0.0f);
}
/* the period of the input now, in samples; 0 no note. YIN at a quarter rate, then a close look at the full one */
static float listen(void)
{
    static float w[W4 + T4MAX + 2];
    const int32_t n = W4 + T4MAX + 2;
    float run = 0, prev = 9, e = 0, best = 9, how, p, q;
    int32_t i, t, j, bt = 0, k;
    for (j = 1; j <= WF; j += 2) { const float a = hist[(hw - (uint32_t)j) & (HN - 1)]; e += a * a; }
    if (ear_on && per > 0 && per_was > 0 && (++looks & 7)) {                     /* a note that goes on: near where it was, or was on its way to; that is a third of the work. Now and then, and whenever it is not clearly there, all of it */
        const int32_t t0 = (int32_t)(2 * per - per_was + 0.5f);
        p = period_near(t0, 5, &how);
        if (how < 0.04f * e && fm_fabsf(p - (float)t0) < 4.5f && p > 24) goto found;
    }
    for (i = 0; i < n; i++) w[i] = dec[(dw - 1u - (uint32_t)i) & (DN - 1)];      /* the newest first */
    for (t = 1; t <= T4MAX; t++) {
        float d = 0, dn;
        for (j = 0; j < W4; j += 2) { const float a = w[j] - w[j + t]; d += a * a; }
        run += d;
        dn = d * (float)t / (run + 1e-12f);
        if (t >= T4MIN) {
            if (prev < 0.2f && dn >= prev) { bt = t - 1; best = prev; break; }   /* the first deep dip's floor */
            if (dn < best) { best = dn; bt = t; }
        }
        prev = dn;
    }
    if (!bt || best > 0.32f) return 0;
    p = period_near(bt * 4, 5, &how);
    if (how > 0.5f * e) return 0;
found:
    for (k = 3; k >= 2; k--) {           /* a high note's dip can fall between the quarter rate's samples: is it shorter? */
        if (p / (float)k < 14.0f) continue;
        q = period_near((int32_t)(p / (float)k + 0.5f), 2, &how);
        if (how < 0.10f * e) return q;
    }
    return p;
}
static void hear(const int32_t *in, uint32_t n)
{
    uint32_t i;
    float peak = 0, p, note, thr;
    for (i = 0; i < n; i++) {
        float x = in ? ((float)in[2 * i] + (float)in[2 * i + 1]) * (0.5f / 8388608.0f) : 0.0f, a;
        hp += (x - hp) * 0.0085f; x -= hp;                                       /* 60 Hz */
        hp_b += (x - hp_b) * 0.0085f; x -= hp_b;
        hist[hw++ & (HN - 1)] = x;
        a = fm_fabsf(x);
        if (a > peak) peak = a;
        lp1 += (x - lp1) * 0.3f; lp2 += (lp1 - lp2) * 0.3f; lp3 += (lp2 - lp3) * 0.3f;
        if ((++dph & 3u) == 0) dec[dw++ & (DN - 1)] = lp3;
    }
    in_env = peak > in_env ? peak : in_env + (peak - in_env) * 0.5f;             /* gone in some 15 ms */
    /* the floor: what is there when nobody plays (a card's hiss, a hum). It falls fast and rises slowly */
    floor_lv += (in_env - floor_lv) * (in_env < floor_lv ? 0.05f : ear_on ? 0.0002f : 0.004f);
    floor_lv = fm_clampf(floor_lv, 0.0008f, 0.05f);
    thr = floor_lv * 4.0f;
    if (in_env < (ear_on ? thr * 0.5f : thr)) { ear_on = 0; lost = 0; per = 0; return; }
    p = listen();
    per_was = per; per = p;
    if (p <= 0) {
        if (ear_on && ++lost > 14) ear_on = 0;                                   /* 80 ms of no note */
        return;
    }
    lost = 0;
    note = 69.0f + 12.0f * fm_log2f(TOY_SR / (p * 440.0f));
    if (ear_on ? fm_fabsf(note - ear_note) > 7.0f : 1) {                         /* a leap, or a first note: heard twice */
        if (!doubt || fm_fabsf(note - last_note) > 1.0f) { doubt = 1; last_note = note; return; }
    }
    doubt = 0;
    ear_note = last_note = note;
    ear_on = 1;
}

/* --------------------------------------------------------------- the voices --- */
#define NF 5
#define LEVEL 0.56f                       /* of it all: 5 dB down, so that nothing has to be bent */
typedef struct { float att, rel, gain, dry; float q[NF], g[NF]; } sound_t;       /* ms; VOICE's resonances (in turn + and -: no holes between them) */
static const sound_t SND[S_N] = {
    /* SAX */ {4, 70, 0.42f, 1, {0}, {0}},                        /* (SAX STRINGS BRASS: real ones, real.c) */
    /* STRINGS */ {5, 130, 0.42f, 1, {0}, {0}},
    /* PAN FLUTE */ {8, 90, 0.60f, 1, {0}, {0}},
    /* VOICE */ {60, 160, 1.9f, 0.03f, {7, 9, 12, 12, 12}, {1.0f, -0.70f, 0.42f, -0.34f, 0.14f}},
    /* PLUCK */ {1, 260, 0.95f, 1, {0}, {0}},
    /* CHIP */ {1, 30, 0.78f, 1, {0}, {0}},
    /* SAW */ {3, 60, 0.80f, 1, {0}, {0}},
    /* BRASS */ {5, 80, 0.42f, 1, {0}, {0}},
    /* ORGAN */ {2, 22, 0.80f, 1, {0}, {0}},
    /* BELL */ {1, 600, 0.85f, 1, {0}, {0}},
    /* SINE */ {6, 45, 0.62f, 1, {0}, {0}},
    /* SQUARE */ {3, 35, 0.60f, 1, {0}, {0}},
    /* PIANO */ {0.7f, 75, 1.10f, 1, {0}, {0}},
    /* TOY PIANO */ {0.3f, 160, 0.80f, 1, {0}, {0}},
    /* GROWLER */ {4, 60, 0.9f, 1, {0}, {0}},
    /* ACID */ {2.5f, 10, 0.90f, 1, {0}, {0}},
};
typedef struct {
    int32_t on, vowel, fell, mute, ear;  /* sounding; what it sings; its attack is over; left out for now (thin_out); it follows a pitch that was played (the Otamatone's has its own vibrato) */
    uint32_t age, id;                    /* id: the note it sings for (kept) */
    float dec;                           /* the decay: 1 .. the sustain */
    float vol, vol_to;                   /* a held note's own loudness, now and where it goes */
    float note, want, env, ph, ph2, t, off;   /* the pitch now and where it goes (MIDI); seconds since it began, since it ended */
    float inc, drift, nz, nz2, t1, t2, lad[2], w1, w2, ph3, late, even, gr, gr_to, gr_wait, gr_note, vib, sung, x[5], am[5];     /* w1, w2: the settings a block ago; even: what keeps VOICE as loud all the time; gr: GROWL now, gr_to: where it goes, gr_wait: s till it turns, gr_note: the note it came for; vib: STRINGS' VIBRATO, in turns, sung: s since it could begin */
    svf_t f[NF];
} voice_t;
enum { V_LEAD, V_KEYS, V_MORE = V_KEYS + 4, NV = V_MORE + 4 };                   /* from V_MORE on: only while no loop plays (keys_most) */
#define NVL (NV + TOY_LANES)       /* after those of the keys: the loops' */
static voice_t vo[NVL];
static uint32_t ev_r;
#define UNITS (3u << 4 | 3u << 10 | 3u << 16)
/* the organ's ROTOR, a horn that turns, one for all its notes: where it is, how fast, how much of it; what it does to the pitch
 * (semitones), and to the treble and the rest, at a block's ends */
typedef struct { float at, hz, deep, bend, hi0, hi1, lo0, lo1; } rot_t;
#define BOW_MOST 0.8f                   /* STRINGS: how hard BOW presses at full */
static float duck, out_env;
static float b1, b2;                     /* they as set, smoothly */
static float mods[1 + TOY_LOOPS][T_N];                                           /* what the LFOs add: to yours, to the loops' */
static toy_status_t ST;
#include "fx.c"
#include "real.c"
#include "piano.h"
#include "piano.c"
#include "growler.c"
/* you, and each loop: what one of them needs to sound, so that two of them can be made at the same time, one on each core. What nobody else writes is here; the
 * voices too are each one's own. room: where a turn of a wave is worked out, the core's */
typedef struct {
    int32_t snd;
    uint32_t nseed, ages, words;
    float s1, s2;                        /* the voice's settings now */
    const float *mod;
    struct { float a, kd, s, r; } ENV;   /* the envelope's settings, for this block */
    rot_t rot;
    bat_t bat;
    turn_t *room;
    float fenv, push, lev, sweep, peak;  /* the filter's envelope, 1: open; ACID: how much of an accent there still is, how loud this note is; what they do to the cutoff and the peak */
    int32_t rise;                        /* it is in its attack */
    int32_t hard;                        /* this note has an accent */
    uint32_t acc;                        /* ACID: the steps that have one, ^ ACCENTS (toy.h) */
    int32_t at, turned;                  /* the next note's: the step of its loop, -1: by the clock; it is struck hard, or (a loop's) its accent is turned round */
    float gate[256];                     /* its slicer's: what to multiply with, for this block */
} eng_t;
static eng_t eng[1 + TOY_LOOPS] = {{.snd = -1, .at = -1, .nseed = 0x1234567u, .mod = mods[0]}, {.snd = -1, .at = -1, .nseed = 0x2345679u, .mod = mods[1]}, {.snd = -1, .at = -1, .nseed = 0x3456789u, .mod = mods[2]}};
static bow_t bow[NVL];
static hit_t hit[NVL];
static uint8_t hit_of[NVL];              /* whose: S_PIANO (a piano_t), or S_TOYPIANO */
static growl_t growl[NVL];
static float at;                         /* the tempo's beats, 0 .. 48 (every length goes into it), as this block ends */

static void opens(eng_t *E)              /* a note is struck, not slid to: the filter's envelope begins again */
{
    E->rise = 1; E->hard = 0;
    if (E->snd == S_ACID) {
        const int32_t s = E->at >= 0 ? E->at : ST.clock >= 0 ? (int32_t)(ST.clock + 0.3f) : (int32_t)E->ages, by = (int32_t)((E->acc ^ ACCENTS) >> (s & 15) & 1);
        E->hard = E->turned ? E->at < 0 || !by : by;
        E->lev = E->hard ? 1 + 0.75f * E->s2 : 1 - 0.22f * E->s2;
        if (E->hard) E->push = fm_minf(1.5f, 0.5f * E->push + E->s2);            /* (one soon after another opens it further) */
    }
    E->at = -1; E->turned = 0;
}
static void leans(eng_t *E)              /* ACID: slid to, and hard */
{
    E->at = -1; E->turned = 1;
    opens(E);
}
/* the filter's envelope, a value a block, one for all the notes: up to 1 within the attack, down to the sustain; let go, it falls no faster than the notes themselves do */
static void sweeps(eng_t *E, float a, float d, float s, float by, float rel, int32_t held, uint32_t n)
{
    const float bt = 1000.0f * (float)n / TOY_SR;
    if (E->rise && held) { E->fenv = a < bt ? 1 : E->fenv + bt / a; if (E->fenv >= 1) { E->fenv = 1; E->rise = 0; } }
    E->sweep = -by * (1 - E->fenv); E->peak = 0;
    if (E->snd == S_ACID) { E->sweep += 0.16f * E->push; E->peak = 0.12f * E->push; }
    if (!E->rise || !held) { const float to = held ? s : 0; E->fenv = to + (E->fenv - to) * fm_expf(-bt / (E->hard ? fm_minf(d, 130) + 1 : (held ? d : fm_maxf(d, rel)) + 5)); }
    E->push = E->push < 1e-4f ? 0 : E->push * fm_expf(-bt / 90);
}
static void begin(eng_t *E, voice_t *v, float note)
{
    opens(E);
    if (v->env < 0.02f) v->note = note;
    if (!v->on) { if (E->snd >= 0 && real_of(E->snd)) bow_begin(real_of(E->snd), &bow[v - vo], note, noise(&E->nseed)); v->t = 0; v->fell = 0; v->vowel = (int32_t)(E->words++ & 3u); }
    v->on = 1;
    v->want = note;
    v->age = E->ages++;
}
/* it is to go on at another pitch. What is struck is struck again (struck: where it was): each note of the scale, or a new one now and then */
static void slid(const eng_t *E, const way_t *w, voice_t *v, float to, float *struck)
{
    if ((E->snd == S_PLUCK || E->snd == S_BELL || E->snd == S_PIANO || E->snd == S_TOYPIANO) && fm_fabsf(to - *struck) > (!w->snap ? 2.5f : w->pull > 0.985f ? 0.3f : 0.8f)) {
        v->t = 0; v->fell = 0; v->note = *struck = to;
    }
    v->want = to;
}
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
/* the singer's mouth: where its resonances are, at this moment */
static void mouth(const eng_t *E, const voice_t *v, float hz, svfc_t *f)
{
    static const float VOW[4][4] = {{760, 1180, 2650, 3500}, {480, 860, 2550, 3450}, {560, 1850, 2650, 3600}, {370, 950, 2400, 3400}};   /* ah oh eh oo */
    const float size = fm_exp2f(0.45f - 0.9f * E->s2);                              /* SIZE: small and squeaky .. a giant */
    float w[NF];
    int32_t j;
    {                                    /* VOWEL: 0 "la", "lo", "le", "loo" in turn; then oo oh ah eh ee */
        static const float ELL[4] = {340, 1250, 2700, 3400};
        const float a = fm_clampf(v->t * 14.0f - 0.5f, 0, 1);
        static const float LINE[5][4] = {{370, 950, 2400, 3400}, {480, 860, 2550, 3450}, {760, 1180, 2650, 3500}, {560, 1850, 2650, 3600}, {300, 2300, 3000, 3700}};
        const float at = fm_clampf(E->s1 - 0.08f, 0, 0.92f) * (4 / 0.92f);
        const int32_t i = at >= 3.99f ? 3 : (int32_t)at;
        for (j = 0; j < 4; j++) w[j] = mixf(ELL[j], E->s1 < 0.03f ? VOW[v->vowel][j] : mixf(LINE[i][j], LINE[i + 1][j], at - (float)i), a);
        w[4] = 4400;
    }
    for (j = 0; j < NF; j++) w[j] = fm_minf(w[j] * size, 9000);
    if (w[0] < hz) w[0] = hz;            /* (a singer opens up for the high notes: the first resonance goes with them) */
    if (w[1] < w[0] * 1.25f) w[1] = w[0] * 1.25f;
    for (j = 0; j < NF; j++) svf_set(&f[j], w[j], SND[E->snd].q[j]);
}
/* PAN FLUTE's tone: two sines, a turn and two turns of the note, both shaken by the first (FM). At six pitches, soft and loud: how much of the second, how
 * far each is shaken, how loud; in 32nds (the shaking in 128ths of a turn). Set so that its harmonics are as strong as a real flute's */
static const uint8_t PIPE_AT[6] = {60, 66, 72, 78, 86, 94};
static const int8_t PIPE[6][2][4] = {{{-9, -4, -52, 34}, {-11, -35, -70, 47}},
    {{-7, 13, -68, 32}, {-9, -60, -77, 31}},
    {{-11, 5, -27, 38}, {-12, -17, -45, 40}},
    {{-8, 1, -9, 33}, {-2, -17, -33, 38}},
    {{-7, 3, -10, 34}, {-7, 1, -27, 35}},
    {{-2, 4, -3, 33}, {11, -12, -9, 34}}};
static void pipe_block(voice_t *v, float note, float loud, int first, float dn, uint32_t *seed)          /* v->x[0 .. 3]: those, am: their steps */
{
    int32_t z = 0, j;
    float t, in;
    while (z < 4 && note >= (float)PIPE_AT[z + 1]) z++;
    t = fm_clampf((note - (float)PIPE_AT[z]) / (float)(PIPE_AT[z + 1] - PIPE_AT[z]), 0, 1);
    v->even += (noise(seed) - v->even) * 0.25f;                                  /* (a breath is never steady) */
    in = 1 - 0.7f * fm_expf(-v->t * 16.0f);                                       /* (the overtones come a little after the tone) */
    for (j = 0; j < 4; j++) {
        const float a = (float)PIPE[z][0][j] + (float)(PIPE[z][1][j] - PIPE[z][0][j]) * loud, b = (float)PIPE[z + 1][0][j] + (float)(PIPE[z + 1][1][j] - PIPE[z + 1][0][j]) * loud;
        const float to = (a + (b - a) * t) * (j == 1 || j == 2 ? (1 / 128.0f) * in * (1 + 0.35f * v->even) : (1 / 32.0f) * (j == 3 ? 1 - 0.6f * fm_expf(-v->t * 18.0f) : 1) * (1 + 0.12f * v->even));
        if (first) v->x[j] = to;
        v->am[j] = (to - v->x[j]) * dn;
    }
}
static float TUNE;                       /* semitones, all of it */
static void sing(eng_t *E, voice_t *v, float *mix, uint32_t n)
{
    const int32_t snd = E->snd;
    const float s1 = E->s1, s2 = E->s2;
    const rot_t rot = E->rot;
    uint32_t nseed = E->nseed;
    const sound_t *s = &SND[snd];
    const float bt = (float)n / TOY_SR, dn = 1.0f / (float)n;
    const real_t *const real = real_of(snd);
    const float loud = fm_clampf(s1 * 1.6f, 0, 1);                               /* the bow, the breath: soft .. loud */
    const float ka = 1.0f - fm_expf(-1000.0f / ((s->att + E->ENV.a + (real || snd == S_PANFLUTE ? (snd == S_STRINGS ? 110 : snd == S_BRASS ? 20 : 45) * (1 - loud) : 0)) * TOY_SR)), kr = 1.0f - fm_expf(-1000.0f / ((s->rel + E->ENV.r) * TOY_SR));
    const float k = v->on ? ka : kr, to = v->on ? 1.0f : 0.0f;
    float note, inc, dinc, env = v->env, ph = v->ph, ph2 = v->ph2, hz, kt = 1, kn = 0.2f, lg = 0, breath = 0, gj[NF], early;
    float vol, dvol, dec, ddec, top = 0, dw1, dw2, two, mute = 0, ping = 0, wind = 1, spread = 0, edge = 0, warm = 0, steps = 1, rate = 0, fold = 0, index = 0, gw = 0, dgw = 0, sway = 0;
    float xi[5] = {0}, da[5] = {0}, click;
    svfc_t own[NF];
    uint32_t i;
    int32_t j;
    const float dec0 = v->dec;
    if (!v->on && env < 0.002f) { v->env = v->dec = 0; v->inc = 0; for (j = 0; j < NF; j++) v->f[j].a = v->f[j].b = 0; return; }
    if (v->mute && v->vol < 0.02f) { v->t += bt; if (!v->on) v->env = 0; return; }           /* (nor is it counted) */
    if (v->on) {                         /* up again for a new note; and down to the sustain when it is there */
        if (!v->fell) { v->dec += (1 - v->dec) * (env < 0.02f ? 1 : 0.8f); if (env > 0.9f && v->dec > 0.95f) v->fell = 1; }
        else v->dec += (E->ENV.s - v->dec) * E->ENV.kd;
    }
    ddec = (v->dec - (env < 0.02f ? v->dec : dec0)) * dn;
    dec = v->dec - ddec * (float)n;
    dvol = v->mute ? -0.7f * v->vol * dn : (v->vol_to - v->vol) * 0.2f * dn;     /* (within some 30 ms) */
    vol = env < 0.002f ? v->vol = v->mute ? 0 : v->vol_to : v->vol;
    if (env < 0.002f) dvol = 0;
    switch (snd) {                       /* the two settings */
    case S_SAX: wind = s1 < 0.5f ? 2 * s1 : 1 + 40 * (s1 - 0.5f) * (s1 - 0.5f); gw = 0.75f * s2; break;                      /* BREATH, GROWL */
    case S_STRINGS: wind = s1 < 0.5f ? 1.6f * s1 : 0.8f + 4.8f * (s1 - 0.5f) * (s1 - 0.5f); break;                      /* BOW, VIBRATO */
    case S_PANFLUTE: wind = 0.4f + s1; break;                                                                         /* BREATH, OVERBLOW */
    case S_BRASS: wind = s1 < 0.5f ? 2 * s1 : 1 + 20 * (s1 - 0.5f) * (s1 - 0.5f); mute = s2; edge = (0.25f + 0.75f * s1) * (1 - 0.8f * fm_expf(-v->t * 11.0f)); break;     /* BLOW, MUTE: it opens up as it is blown */
    case S_ORGAN: warm = 0.8f + 1.6f * s1 * s1; ping = 0.45f * (1 - s1) * fm_expf(-v->t * 13.0f); break;               /* DRAWBARS, ROTOR (rotor) */
    case S_SAW: spread = 0.012f * s1 * s1; break;                              /* SPREAD, SYNC (SQUARE: WIDTH, SUB; SINE: FOLD, FM) */
    case S_CHIP: steps = fm_exp2f(7 * s1); rate = 1500.0f * fm_exp2f(3.9f * s2); break;                                /* BITS 1 .. 8, RATE 1.5 .. 22 kHz */
    default: break;                      /* VOICE: VOWEL, SIZE (mouth) */
    }
    /* no vibrato of its own: the Otamatone has one, and it is followed */
    v->note += (v->want - v->note) * (snd == S_ACID ? 1 - fm_expf(-bt / 0.024f) : 0.6f);                                       /* (a new pitch each block: rounded off) */
    v->drift += (noise(&nseed) - v->drift) * 0.03f;                              /* nothing real is ever quite steady */
    note = v->note + TUNE + v->drift * (snd == S_PLUCK || snd == S_BELL ? 0.01f : snd == S_PIANO || snd == S_TOYPIANO ? 0.004f : snd == S_CHIP || snd == S_ORGAN || snd == S_ACID ? 0 : snd == S_SAW || snd == S_GROWLER ? 0.05f : real || snd == S_PANFLUTE ? 0.06f : 0.16f);
    early = fm_expf(-v->t * 22.0f);      /* 1 as the note begins, gone in a tenth of a second */
    if (snd == S_SAX) note -= 0.35f * early;                                      /* it leans into the note */
    if (snd == S_VOICE) note -= 0.5f * early;
    if (snd == S_ORGAN) note += rot.bend;
    if (snd == S_STRINGS) {              /* VIBRATO: not at once, but as the note settles; never quite even. The Otamatone has its own: that is followed */
        float in;
        if (v->t <= 0) { v->sung = 0; v->vib = 0.5f + 0.1f * noise(&nseed); }
        if (!v->ear) v->sung += bt;
        in = fm_clampf((v->sung - 0.28f) * 1.7f, 0, 1);
        v->vib += (5.0f + 0.9f * s2 + 0.9f * v->drift) * bt; if (v->vib >= 1) v->vib -= 1;
        sway = in * in * (3 - 2 * in) * (0.06f + 0.34f * s2) * fm_minf(1, 8 * s2) * (1 + 0.8f * v->drift) * sin1(v->vib);
        note += sway;
    }
    note = fm_clampf(note, 24, 108);
    if (snd == S_GROWLER) note = fm_maxf(note - 12, 24);
    if (snd == S_TOYPIANO) note = fm_maxf(note + E->bat.bend, 24);
    hz = mtof(note);
    if (gw > 0) {                        /* GROWL: it swells in as a note begins, or is slid to, and goes; on a long one it comes back now and then */
        float to;
        if (v->t <= 0) { if (env < 0.02f) v->gr = v->nz = v->t1 = 0; v->gr_to = 1; v->gr_wait = 0.5f + 0.2f * s2; v->gr_note = v->want; }
        else if (fm_fabsf(v->want - v->gr_note) > 0.8f) { v->gr_to = 1; v->gr_wait = 0.38f; v->gr_note = v->want; }
        else if ((v->gr_wait -= bt) <= 0) {
            const float r = 0.5f + 0.5f * noise(&nseed), r2 = 0.5f + 0.5f * noise(&nseed);
            if (v->gr_to > 0) { v->gr_to = 0; v->gr_wait = (0.7f + 1.5f * r) * (2.1f - 1.3f * s2); }
            else { v->gr_to = 0.65f + 0.35f * r; v->gr_wait = 0.25f + 0.45f * r2; }
        }
        v->gr += (v->gr_to - v->gr) * (1 - fm_expf(-bt / (v->gr_to > v->gr ? 0.16f : 0.34f)));
        v->nz2 += (noise(&nseed) - v->nz2) * 0.3f;                               /* (the hum is never quite as strong: that is the rough of it) */
        to = 0.72f * gw * v->gr * fm_clampf(1 + 0.8f * v->nz2, 0.5f, 1.5f);
        dgw = (to - v->nz) * dn;
    }
    if (real) bow_block(E->room, real, &bow[v - vo], v->note + TUNE, hz, loud, mute, edge, bt, sway);
    if (snd == S_PLUCK) {
        bow_t *b = &bow[v - vo];
        pluck_block(E->room, b, v->t, hz, s1, s2);
        if (v->t <= 0 && env < 0.02f) for (j = 0; j <= VT; j++) b->tab[b->now ^ 1][j] = b->tab[b->now][j];      /* (a fresh one: at once) */
    }
    int32_t fresh_hit = 0;
    if (snd == S_PIANO || snd == S_TOYPIANO) {               /* (they have the same memory: changed from one to the other while it sounds, it begins anew) */
        fresh_hit = (v->t <= 0 && env < 0.02f) || hit_of[v - vo] != snd;
        hit_of[v - vo] = (uint8_t)snd;
    }
    if (snd == S_PIANO) piano_block((piano_t *)&hit[v - vo], v->t, fresh_hit, note, hz, s1, s2, dn);
    if (snd == S_GROWLER) growler_block(&growl[v - vo], v->t, v->t <= 0 && env < 0.02f, hz, s1, s2, dn);
    if (snd == S_TOYPIANO) rods_block(&hit[v - vo], v->t, fresh_hit, v->want, hz, s1, dn);
    if (snd == S_ORGAN) { organ_block(E->room, &bow[v - vo], hz, s1, v->t <= 0 && env < 0.02f); lg = pole_hz(700); }
    if (snd == S_BELL) {                 /* K1 WOOD .. METAL, K2 RING: a bar's own notes; and in metal a second one beside it, that beats with it */
        static const float RW[4] = {1, 3.93f, 9.2f, 14.0f}, RM[4] = {1, 2.76f, 5.40f, 8.93f}, AW[4] = {1, 0.32f, 0.12f, 0}, AM[4] = {0.8f, 0.50f, 0.36f, 0.20f}, TW[4] = {1, 0.16f, 0.06f, 0.05f}, TM[4] = {1, 0.55f, 0.30f, 0.16f};
        const float life = 0.14f * fm_exp2f(5 * s2) * fm_exp2f(0.4f * fm_log2f(330.0f / hz));
        for (j = 0; j < 5; j++) {
            const int32_t q = j < 4 ? j : 0;
            const float f0 = hz * mixf(RW[q], RM[q], s1) + (j == 4 ? 1.5f + 4 * s1 : 0), a = (j < 4 ? mixf(AW[q], AM[q], s1) : 0.7f * s1) * (f0 < 15000 ? 1 : 0) * fm_exp2f(-1.44f * v->t / (life * mixf(TW[q], TM[q], s1)));
            xi[j] = fm_minf(f0 / TOY_SR, 0.999f);
            if (v->t <= 0 && env < 0.02f) { v->am[j] = a; v->x[j] = 0; }
            da[j] = a < 1e-6f && v->am[j] < 1e-6f ? (v->am[j] = 0) : (a - v->am[j]) * dn;          /* (gone: no numbers too small to count with) */
        }
    }
    if (snd == S_PANFLUTE) { pipe_block(v, v->note + TUNE, loud, v->t <= 0 && env < 0.02f, dn, &nseed); svf_set(&own[0], fm_minf(hz, 12000), 14); svf_set(&own[1], fm_minf(3 * hz, 14000), 10); }
    click = v->t > 0 ? 0 : snd == S_ORGAN ? 0.10f + 0.16f * s1 : 0.35f * s1 * s1;
    inc = hz / TOY_SR;
    if (v->inc <= 0 || env < 0.001f) v->inc = inc;
    dinc = (inc - v->inc) * dn;
    two = fm_minf(1, s1 * 5);            /* (SAW, SPREAD at 0: one oscillator. Two in step could cancel) */
    if (snd == S_VOICE) mouth(E, v, hz, own);
    for (j = 0; j < NF; j++) gj[j] = s->q[j] > 0 ? s->g[j] / s->q[j] : 0;        /* (a resonance is as loud as it is narrow) */
    switch (snd) {                       /* kt: the source's treble; breath: its wind */
    case S_VOICE: kt = pole_hz(1300 + 1.8f * hz); breath = 0.03f + 0.10f * early; kn = 0.5f; break;
    case S_SINE: fold = s1; index = 0.55f * s2 * s2 * (0.45f + 0.55f * fm_expf(-v->t * 4.0f)) * fm_minf(1, 1500 / hz); break;
    case S_SQUARE: lg = pole_hz(fm_clampf(6500 + hz * 4, 150, 15000)); break;
    case S_SAW: lg = pole_hz(fm_clampf(9500 + hz * 5, 150, 16000)); break;           /* (a little round; the filter is on K3) */
    default: break;
    }
    inc = v->inc;
    if (v->t <= 0) { v->w1 = s1; v->w2 = snd == S_ACID ? E->lev : s2; if (snd != S_PANFLUTE) v->even = 0.6f; }
    dw1 = (s1 - v->w1) * dn; dw2 = ((snd == S_ACID ? E->lev : s2) - v->w2) * dn;
    if (snd == S_PIANO) {                /* (a whole block of each pair at a time) */
        float x[256];
        piano_play((piano_t *)&hit[v - vo], x, n, &nseed);
        for (i = 0; i < n; i++) { env += (to - env) * k; dec += ddec; vol += dvol; mix[i] += x[i] * env * dec * vol * s->gain; }
        inc += dinc * (float)n;
    } else for (i = 0; i < n; i++) {
        float x, y, w = 0;
        inc += dinc;
        ph += inc; if (ph >= 1.0f) ph -= 1.0f;
        env += (to - env) * k;
        if (breath > 0) { v->nz += (noise(&nseed) - v->nz) * kn; v->nz2 += (v->nz - v->nz2) * 0.06f; w = (v->nz - v->nz2) * breath; }
        switch (snd) {
        case S_PLUCK: {
            bow_t *b = &bow[v - vo];
            const float a = bow_turn(b->tab[b->now ^ 1], ph), c = bow_turn(b->tab[b->now], ph);
            y = a + (c - a) * (float)(i + 1) * dn;
            if (click > 0) y += click * noise(&nseed) * (1 - (float)i * dn);     /* the finger, or a plectrum */
            break;
        }
        case S_PIANO: y = 0; break;      /* (above) */
        case S_GROWLER: y = growler_at(&growl[v - vo]); break;
        case S_TOYPIANO: y = rods_at(&hit[v - vo], noise(&nseed)); break;
        case S_BELL:
            y = 0;
            for (j = 0; j < 5; j++) { v->x[j] += xi[j]; if (v->x[j] >= 1.0f) v->x[j] -= 1.0f; v->am[j] += da[j]; y += v->am[j] * sinp(v->x[j]); }
            y *= 0.62f;
            break;
        case S_ORGAN: {                  /* its table is two turns long (the 16' bar is an octave below); the contacts' click and a ping as it starts; a valve; the ROTOR */
            bow_t *b = &bow[v - vo];
            const float u = (float)(i + 1) * dn;
            ph2 += 0.5f * inc; if (ph2 >= 1.0f) ph2 -= 1.0f;
            { const float a = bow_turn(b->tab[b->now ^ 1], ph2), c = bow_turn(b->tab[b->now], ph2); x = a + (c - a) * u; }
            if (ping > 0.001f) x += ping * sin1(3 * ph);
            if (click > 0) x += click * noise(&nseed) * (1 - (float)i * dn);
            x = sat(x * warm) * (1.15f - 0.35f * s1);
            v->lad[0] += (x - v->lad[0]) * lg;
            y = v->lad[0] * (rot.lo0 + (rot.lo1 - rot.lo0) * u) + (x - v->lad[0]) * (rot.hi0 + (rot.hi1 - rot.hi0) * u);
            break;
        }
        case S_SINE: {                   /* FOLD: the wave is bent back on itself, again and again; FM: another sine, three times as fast, shakes it */
            float p = ph, q = 3 * ph;
            if (index > 0) { p += index * sin1(q); p -= (float)(int32_t)p; if (p < 0) p += 1; }
            y = sinp(p);
            if (fold > 0) { const float m = fm_minf(1, 5 * fold); y = y * (1 - m) + m * sin1(y * (0.25f + 1.1f * fold)); }
            break;
        }
        case S_SQUARE: {                 /* WIDTH; SUB: another, an octave below */
            const float wd = 0.5f - 0.40f * v->w1;
            float q = ph + wd;
            v->w1 += dw1; v->w2 += dw2;
            if (q >= 1.0f) q -= 1.0f;
            x = (saw(ph, inc) - saw(q, inc)) * (1.1f + 1.4f * v->w1 * v->w1);
            ph2 += 0.5f * inc; if (ph2 >= 1.0f) ph2 -= 1.0f;
            q = ph2 + 0.5f; if (q >= 1.0f) q -= 1.0f;
            if (v->w2 > 0) x = (x + 1.2f * v->w2 * (saw(ph2, 0.5f * inc) - saw(q, 0.5f * inc))) * (1 - 0.4f * v->w2);
            for (j = 0; j < 2; j++) { v->lad[j] += (x - v->lad[j]) * lg; x = v->lad[j]; }
            y = 0.62f * x;
            break;
        }
        case S_ACID: {                   /* K1 from saw to square; its loudness is the accent's */
            float q = ph + 0.5f;
            if (q >= 1.0f) q -= 1.0f;
            v->w1 += dw1; v->w2 += dw2;
            y = (saw(ph, inc) - v->w1 * saw(q, inc)) * (1 - 0.35f * v->w1) * v->w2;
            break;
        }
        case S_CHIP:                     /* an old game's sound chip: a thin pulse and a triangle, played in so few BITS, so many times a second (RATE), */
            v->x[0] += rate * (1.0f / TOY_SR);                                   /* its fading too: nothing is smoothed */
            if (v->x[0] >= 1.0f) {
                const float tri = ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
                v->x[0] -= 1.0f;
                x = ((ph < 0.25f ? 0.75f : -0.25f) * 0.75f + tri * 0.45f) * env; /* (no softening of its edges: they are meant to grate) */
                v->late = steps < 1.5f ? (x > 0.04f ? 0.32f : x < -0.04f ? -0.32f : 0) : (float)(int32_t)(x * steps + (x < 0 ? -0.5f : 0.5f)) / steps;
            }
            y = env > 0.0005f ? 1.6f * v->late / env : 0;
            break;
        case S_SAW: {                    /* SPREAD: four more beside it, on both sides. SYNC: the first runs faster, up to 3.6 times, and is started anew each turn */
            const float si = inc * (1 + 2.6f * v->w2);
            float now = 0, was = 0, at;  /* what rounds the corners: on this sample, on the one before (it comes a sample late) */
            v->w1 += dw1; v->w2 += dw2;
            v->ph3 += si;
            if (ph < inc) {              /* a new turn began, m samples ago */
                const float m = ph / inc;
                at = v->ph3 - m * si;
                if (at >= 1.0f) { const float d = m + (at - 1.0f) / si; if (d < 1) { was -= d * d; now += (1 - d) * (1 - d); } at -= 1.0f; }
                at = fm_clampf(at, 0, 1);
                was -= at * m * m; now += at * (1 - m) * (1 - m);
                v->ph3 = m * si;
            } else if (v->ph3 >= 1.0f) {
                const float d = (v->ph3 -= 1.0f) / si;
                was -= d * d; now += (1 - d) * (1 - d);
            }
            x = v->late + was;
            v->late = 2 * v->ph3 - 1 + now;
            x *= 1.45f - 0.55f * two;
            if (two > 0) {
                static const float DT[4] = {1, -1.07f, 0.46f, -0.52f};
                float w4 = 0;
                for (j = 0; j < 4; j++) { v->x[j] += inc * (1 + spread * DT[j]); if (v->x[j] >= 1.0f) v->x[j] -= 1.0f; w4 += saw(v->x[j], inc); }
                x += 0.62f * two * w4;
            }
            x *= 0.60f;
            for (j = 0; j < 2; j++) { v->lad[j] += (x - v->lad[j]) * lg; x = v->lad[j]; }
            y = 0.95f * x;
            break;
        }
        case S_PANFLUTE: {               /* the air across a pipe: as much of it as tone, and all of it as it starts; OVERBLOW: a twelfth up */
            const float nn = noise(&nseed), o = s2, m = sinp(ph);
            float t3 = 3 * ph, p2;
            for (j = 0; j < 4; j++) v->x[j] += v->am[j];
            p2 = 2 * ph;
            y = 1.27f * v->x[3] * (sin1(ph + v->x[1] * m) + v->x[0] * sin1(p2 + v->x[2] * m));
            t3 -= (float)(int32_t)t3;
            y = y * (1 - 0.85f * o) + 0.5f * o * sinp(t3);
            y = y * (0.95f - 0.35f * s1) + (svf_bp(&v->f[0], &own[0], nn) * (1 - 0.7f * o) + svf_bp(&v->f[1], &own[1], nn) * (0.25f + 0.5f * o)) * (0.02f + 0.22f * s1 * s1 + 0.24f * early) + nn * (0.01f + 0.05f * s1 + 0.09f * early);
            break;
        }
        case S_SAX: case S_STRINGS: case S_BRASS: {                           /* one block's turn of the wave into the next's */
            bow_t *b = &bow[v - vo];
            const float a = bow_turn(b->tab[b->now ^ 1], ph), c = bow_turn(b->tab[b->now], ph);
            y = a + (c - a) * (float)(i + 1) * dn;
            if (snd == S_STRINGS) { const float h = bow_hiss(b, &nseed); y += bow_noise(real, b, &h) * wind; } else y += bow_noise(real, b, 0) * wind;
            if (gw > 0) {                /* GROWL: the player hums into it, an octave below, so that all it adds is in tune */
                const float q = fm_minf(1, 5 * (v->nz += dgw)), was = y;
                ph2 += 0.5f * inc; if (ph2 >= 1.0f) ph2 -= 1.0f;
                y = sat(y * (0.45f + 0.5f * v->nz) * (1.0f + v->nz * sinp(ph2))) * (2.25f - 0.6f * v->nz);
                v->t1 += ((y - was) * q - v->t1) * 0.2f; y = was + v->t1;      /* (only the lower part of what it adds: the top of the sound stays clean) */
            }
            break;
        }
        default:
            x = saw(ph, inc);
            x += w * (0.3f + ph);
            v->t1 += (x - v->t1) * kt;
            x = v->t1;
            v->t2 += (x - v->t2) * fm_minf(1, kt * 1.8f); x = v->t2;
            y = x * s->dry;
            for (j = 0; j < NF; j++) y += gj[j] * svf_bp(&v->f[j], &own[j], x);
            y *= 1.6f * v->even;             /* (a note that falls on a resonance is no louder than the others) */
            if (fm_fabsf(y) > top) top = fm_fabsf(y);
            break;
        }
        dec += ddec; vol += dvol;
        mix[i] += y * env * dec * vol * s->gain;
    }
    v->w1 = s1; v->w2 = snd == S_ACID ? E->lev : s2;
    if (top > 0) v->even += (fm_clampf(0.5f * v->even / top, 0.1f, 1) - v->even) * 0.12f;
    v->vol = vol;
    v->inc = inc; v->ph = ph; v->ph2 = ph2; v->env = env;
    v->t += bt;
    v->off = v->on ? 0 : v->off + bt;
    E->nseed = nseed;
}

/* the organ's ROTOR: 0 it stands still; then slow (0.8 a second) .. fast (7). It takes a while to get there, as a heavy thing does */
static void rotor(eng_t *E, uint32_t n)
{
    const float bt = (float)n / TOY_SR, hz = 0.8f * fm_exp2f(3.13f * E->s2);
    float a;
    E->rot.hz += (hz - E->rot.hz) * fm_minf(1, 2.2f * bt);
    E->rot.deep += (fm_minf(1, 6 * E->s2) - E->rot.deep) * 0.05f;
    E->rot.at += E->rot.hz * bt;
    if (E->rot.at >= 1) E->rot.at -= 1;
    a = sin1(E->rot.at + 0.25f);
    E->rot.hi0 = E->rot.hi1; E->rot.lo0 = E->rot.lo1;
    E->rot.hi1 = 1 + 0.55f * E->rot.deep * a; E->rot.lo1 = 1 + 0.22f * E->rot.deep * a;
    E->rot.bend = 0.24f * E->rot.deep * sin1(E->rot.at) * fm_minf(1, 0.25f + 0.12f * E->rot.hz);
}

/* where the steps are, `sb` beats each: every other one begins late (no swing for triplets: they are one) */
static float swung(const toy_ctl_t *c, float beats, float sb)
{
    const float p = beats / sb, d = fm_clampf(c->swing, 0, 0.5f), two = 2.0f * (float)((int32_t)(p * 0.5f)), u = p - two;
    if (d <= 0 || (sb != 1.0f && sb != 0.5f && sb != 0.25f && sb != 0.125f)) return p;
    return two + (u < 1 + d ? u / (1 + d) : 1 + (u - 1 - d) / (1 - d));
}
/* ---------------------------------------------------------------- the notes --- */
/* the note of the scale nearest `note`. pull 1: only that, and it stays until another is clearly nearer (*was: the last one,
 * 0 none); less: what lies between two is drawn to them, so a slide is still one */
static float snapped(const way_t *c, float note, float pull, float *was)
{
    const scale_t *q = &SCALE[(uint32_t)c->scale < (uint32_t)NSCALE ? c->scale : 0];
    const float base = (float)c->root + 12.0f * (float)((int32_t)((note - (float)c->root) / 12.0f));
    float below = base - 24, above = base + 24, t, p;
    int32_t o, k;
    for (o = -1; o <= 1; o++) for (k = 0; k < q->n; k++) {
        const float a = base + 12.0f * (float)o + q->at[k];
        if (a <= note && a > below) below = a;
        if (a > note && a < above) above = a;
    }
    t = (note - below) / (above - below);
    if (pull > 0.985f) {
        float to = t < 0.5f ? below : above;
        if (was) {
            if (*was > 0 && (*was == below || *was == above) && fm_fabsf(note - *was) < 0.62f * (above - below)) to = *was;
            *was = to;
        }
        return to;
    }
    p = 1.0f / (1.0f - pull);
    t = t < 0.5f ? 0.5f * fm_exp2f(p * fm_log2f(2 * t + 1e-6f)) : 1 - 0.5f * fm_exp2f(p * fm_log2f(2 - 2 * t + 1e-6f));
    return below + (above - below) * t;
}
/* what is to sound, but for the ear's note: keys that are down, and what HOLD keeps */
#define NSRC 8
typedef struct { float note; int32_t key, down, held; uint32_t id; } src_t;
static src_t kept[NSRC];
static int32_t nsrc, arping;
static uint32_t ids, hold_was;
static float ear_was, wait_note;         /* the scale's note the ear was at; the note HOLD took from the ear: */
static int32_t waits;                    /* the ear says nothing until that one is let go, or slides away */
static int32_t held_voice(const voice_t *v) { int32_t i; for (i = 0; i < nsrc; i++) if (kept[i].id == v->id) return kept[i].held; return 0; }
static int32_t keys_most = NV;           /* the voices before that one are the keys': eight notes, or four while a loop has notes to play */
static voice_t *take(void)               /* a voice for a key: a free one, else the oldest; one that is held last of all */
{
    voice_t *b = &vo[V_KEYS];
    int32_t i;
    for (i = V_KEYS + 1; i < keys_most; i++) {
        const int32_t a = !vo[i].on ? 0 : held_voice(&vo[i]) ? 2 : 1, q = !b->on ? 0 : held_voice(b) ? 2 : 1;
        if (a < q || (a == q && vo[i].age < b->age)) b = &vo[i];
    }
    return b;
}
static void sound_src(const src_t *q)
{
    voice_t *v = eng[0].snd == S_ACID ? &vo[V_KEYS] : take();
    if (eng[0].snd == S_ACID && v->on) { v->id = q->id; v->want = q->note; if (eng[0].turned) leans(&eng[0]); return; }      /* (one voice: it slides there) */
    v->on = 0; v->id = q->id;
    v->note = q->note;
    v->vol_to = 1;
    begin(&eng[0], v, q->note);
}
/* a held note as it is to sound: its octave, its loudness */
static void held_set(const toy_ctl_t *c)
{
    int32_t i, k;
    for (k = V_KEYS; k < NV; k++) if (vo[k].on) for (i = 0; i < nsrc; i++) if (kept[i].id == vo[k].id) {
        vo[k].want = kept[i].note + (kept[i].held ? c->held_up : 0);
        vo[k].vol_to = kept[i].held ? c->held_level : 1;
    }
}
static void drop(int32_t i)
{
    int32_t k;
    const uint32_t id = kept[i].id;
    for (nsrc--; i < nsrc; i++) kept[i] = kept[i + 1];
    if (!arping) for (k = V_KEYS; k < NV; k++) if (vo[k].on && vo[k].id == id) {
        if (eng[0].snd == S_ACID && nsrc) { vo[k].id = kept[nsrc - 1].id; vo[k].want = kept[nsrc - 1].note; }          /* (back to the one still down) */
        else vo[k].on = 0;
    }
}
static src_t *add(float note, int32_t key)
{
    int32_t i;
    for (i = 0; i < nsrc; i++) if (key >= 0 && kept[i].key == key) { drop(i); break; }       /* (again: afresh) */
    if (nsrc == NSRC) { for (i = 0; i < NSRC - 1 && kept[i].held; i++) {} drop(i); }
    kept[nsrc].note = note; kept[nsrc].key = key; kept[nsrc].down = key >= 0; kept[nsrc].held = 0; kept[nsrc].id = ++ids;
    return &kept[nsrc++];
}
static void keys(const toy_ctl_t *c)
{
    const uint32_t w = *(volatile const uint32_t *)&c->ev_w;
    int32_t i;
    if (w - ev_r > TOY_EV) ev_r = w - TOY_EV;
    while (ev_r != w) {
        const uint32_t e = c->ev[ev_r++ % TOY_EV];
        const int32_t key = (int32_t)(e & 127u);
        if (e & 256u) {
            const src_t *q = add(c->snap ? snapped(&c->way, (float)key, 1, 0) : (float)key, key);
            eng[0].turned = !arping && (e & 512u);
            if (!arping) sound_src(q);
        } else for (i = 0; i < nsrc; i++) if (kept[i].key == key) { kept[i].down = 0; if (!kept[i].held) drop(i); break; }
    }
}
/* LONG (toy.h TAKE_*): it plays by your voices, its notes among the keys that are down (from TAKE_KEY on), its pitch as if the Otamatone sang it */
#define TAKE_KEY 128
static struct { int32_t on, i, next, pos, moved, hard; float v[MOVE_N], to, ear, was; struct { int32_t key, till; } end[NSRC]; } tk;       /* i: the next thing, and when; moved, v: the knobs it has turned; to, ear: where its pitch goes, and is; end: when its notes do */
static float knob_of(const toy_ctl_t *c, int32_t k) { return tk.on && (tk.moved >> k & 1) ? tk.v[k] : k == MOVE_V1 ? c->v1 : k == MOVE_V2 ? c->v2 : k == MOVE_CUT ? c->cut : c->reso; }
static void take_none(void)              /* nothing sounds, not yours either */
{
    int32_t k;
    while (nsrc) { kept[nsrc - 1].held = 0; drop(nsrc - 1); }
    for (k = 0; k < NV; k++) vo[k].on = 0;
    for (k = 0; k < NSRC; k++) tk.end[k].key = 0;
    tk.to = tk.ear = tk.was = 0;
}
static struct { uint32_t run; int32_t last, step, d, late, begun, count; float part; } cl = {.step = -1};          /* the clock of all that plays (drums.c) */
static int32_t take_play(const toy_ctl_t *c)                 /* 1: it does; its pitch is tk.ear */
{
    const uint32_t *const e = c->take;
    const int32_t on = *(volatile const uint32_t *)&c->take_on && e && c->take_n > 0 && c->take_len > 0 && cl.step >= 0 && cl.count >= c->take_from;
    int32_t p, k, j;
    if (on != tk.on) { take_none(); tk.on = on; tk.pos = 0x7FFFFFFF; }
    ST.take_at = -1;
    if (!on) return 0;
    p = (int32_t)(((float)((cl.count - c->take_from) % c->take_len) + cl.part) * TAKE_TICK);
    if (cl.begun || p < tk.pos - 2 * TAKE_TICK) { take_none(); tk.i = 0; tk.next = take_gap(e[0]); tk.moved = tk.hard = 0; }      /* from its beginning (a beat heard may move it back a little: then it waits) */
    tk.pos = p;
    for (k = 0; k < NSRC; k++) if (tk.end[k].key && tk.end[k].till <= p) {
        for (j = 0; j < nsrc; j++) if (kept[j].key == tk.end[k].key) { drop(j); break; }
        tk.end[k].key = 0;
    }
    while (tk.i < c->take_n && tk.next <= p) {
        const uint32_t v = e[tk.i];
        const int32_t what = take_what(v), low = (int32_t)(v & 8191u);
        if (what > (int32_t)TAKE_KNOB) {
            const src_t *const q = add(c->snap ? snapped(&c->way, (float)what, 1, 0) : (float)what, TAKE_KEY + what);
            eng[0].turned = !arping && tk.hard; tk.hard = 0;
            if (!arping) sound_src(q);
            for (k = j = 0; k < NSRC; k++) { if (tk.end[k].key == TAKE_KEY + what) { j = k; break; } if (tk.end[k].till * (tk.end[k].key != 0) < tk.end[j].till * (tk.end[j].key != 0)) j = k; }
            tk.end[j].key = TAKE_KEY + what; tk.end[j].till = tk.next + take_ticks(v);
        } else if (what) { k = low >> 10 & 3; tk.v[k] = (float)(low & 127) * 0.01f; tk.moved |= 1 << k; }
        else if ((uint32_t)low & TAKE_REST) tk.hard = (int32_t)((uint32_t)low & TAKE_HARD);
        else { tk.to = (float)low * (1 / 32.0f); if (!low || tk.ear <= 0) tk.ear = tk.to; }
        if (++tk.i < c->take_n) tk.next += take_gap(e[tk.i]);
    }
    if (tk.i < c->take_n && tk.ear > 0 && !take_what(e[tk.i]) && !(e[tk.i] & TAKE_REST)) {        /* it is on its way to the next place: there as it is due (a vibrato, a slide), set out a tenth of a second before at most */
        const float next = (float)(e[tk.i] & 4095u) * (1 / 32.0f), ms = c->beat_len * (1000.0f / (4 * TAKE_TICK * TOY_SR)), left = (float)(tk.next - p) * ms;
        if (next > 0 && fm_fabsf(next - tk.to) < 1.5f && left < 100) { tk.ear += (next - tk.ear) * fm_minf(1, 9 / (left + 9)); ST.take_at = tk.i; return 1; }
    }
    tk.ear = fm_fabsf(tk.to - tk.ear) > 1.5f ? tk.to : tk.ear + (tk.to - tk.ear) * 0.25f;
    ST.take_at = tk.i;
    return 1;
}
static void hold_notes(const toy_ctl_t *c, float lead)       /* lead: the ear's note, 0 none */
{
    const uint32_t on = tk.on ? 0 : *(volatile const uint32_t *)&c->hold;
    int32_t i;
    if (on != hold_was) {
        hold_was = on;
        if (on) {
            if (lead > 0) {
                src_t *q = add(lead, -1);
                if (!arping) {           /* the voice itself moves over: nothing is heard of it */
                    voice_t *v = take();
                    *v = vo[V_LEAD]; bow[v - vo] = bow[V_LEAD];
                    v->want = lead; v->id = q->id; v->age = eng[0].ages++;
                    vo[V_LEAD].on = 0; vo[V_LEAD].env = 0;
                }
                waits = 1; wait_note = ear_note;
            }
            for (i = 0; i < nsrc; i++) kept[i].held = 1;
        } else for (i = nsrc - 1; i >= 0; i--) { kept[i].held = 0; if (!kept[i].down) drop(i); }
    }
    if (!arping) { held_set(c); vo[V_LEAD].vol_to = 1; }     /* (an arp takes that voice too, for a note of its own) */
    ST.held = 0;
    for (i = 0; i < nsrc; i++) ST.held += kept[i].held;
}
/* the arp's chords on one note, in semitones; the first: what the scale has on it */
#define CHORD_MOST 5
static const struct { uint8_t n, at[CHORD_MOST]; } CHORD[CHORD_N] = {{3, {0}}, {1, {0}}, {2, {0, 7}}, {3, {0, 4, 7}}, {3, {0, 3, 7}}, {4, {0, 4, 7, 10}}, {4, {0, 2, 7, 11}},
    {4, {0, 4, 7, 11}}, {4, {0, 3, 7, 10}}, {5, {0, 4, 7, 10, 14}}, {5, {0, 4, 7, 11, 14}}, {5, {0, 3, 7, 10, 14}}, {3, {0, 5, 7}}, {3, {0, 3, 6}}};
int32_t toy_arp_notes(int32_t chord, int32_t oct) { return CHORD[chord].n * oct + (chord == CHORD_OCTAVE); }     /* (an octave alone: its other end too) */
int32_t toy_arp_turn(int32_t way, int32_t all)
{
    if (all < 2) return 1;
    return way == ARP_UPDOWN || way == ARP_PEDAL ? 2 * all - 2 : way == ARP_TWICE ? 2 * all : way == ARP_ROLL ? 3 * (all > 3 ? all - 2 : all) : all;
}
int32_t toy_arp_at(int32_t way, int32_t all, int32_t pos)
{
    const int32_t k = pos % toy_arp_turn(way, all), h = (k + 1) / 2;
    if (all < 2) return 0;
    switch (way) {
    case ARP_DOWN: return all - 1 - k;
    case ARP_UPDOWN: return k < all ? k : 2 * all - 2 - k;
    case ARP_PEDAL: return k & 1 ? 1 + k / 2 : 0;                                /* back to the lowest between all others */
    case ARP_INSIDE: return (all - 1) / 2 + (k & 1 ? h : -h);                    /* from the middle, one above, one below, outwards */
    case ARP_TWICE: return k / 2;
    case ARP_ROLL: return (k / 3 + k % 3) % all;                                 /* three upwards, each three from a note higher (of two or three notes: around again) */
    default: return k;
    }
}
/* the arpeggiator: one note, and it plays the chord chosen on it; several, and it plays those. A note a step of the
 * tempo, but the first at once. Each in a voice of its own, so one can ring on into the next */
static int hushed(const eng_t *E, const way_t *w, int32_t now);
typedef struct { int32_t pos, last, cur; float since; } arp_t;                   /* how many notes it has played; since: steps since the last one began */
static void arp_play(eng_t *E, const toy_ctl_t *c, const way_t *w, arp_t *A, float *note, int32_t m, float vol, voice_t *own, int32_t nown, uint32_t n)      /* note[m]: those that are held (room for CHORD_MOST at least) */
{
    const float sb = fm_clampf(w->arp_beats, 0.125f, 1), p = swung(c, at, sb);
    const int32_t now = (int32_t)p, crossed = now != A->last;
    float seq[(NSRC + 1) * 3 + 1], t;
    int32_t i, j, all, k, wide = 0;
    voice_t *v;
    A->last = now;
    A->since += (float)n / (fm_maxf(c->beat_len, 5000) * sb);
    if (!m) { if (A->pos) for (i = 0; i < nown; i++) own[i].on = 0; A->pos = 0; return; }
    if (A->since >= w->arp_gate && w->arp_gate < 0.99f) own[A->cur].on = 0;
    if (A->pos && !(crossed && A->since > 0.4f)) return;
    for (i = 1; i < m; i++) for (j = i; j > 0 && note[j] < note[j - 1]; j--) { t = note[j]; note[j] = note[j - 1]; note[j - 1] = t; }
    for (i = j = 1; i < m; i++) if (note[i] - note[j - 1] > 0.3f) note[j++] = note[i];
    m = j;
    all = 0;
    if (m == 1 && w->arp_chord != CHORD_SCALE) {                                 /* on a scale: its notes are drawn there too */
        const int32_t h = (uint32_t)w->arp_chord < (uint32_t)CHORD_N ? w->arp_chord : CHORD_MAJOR;
        m = CHORD[h].n;
        for (k = 1; k < m; k++) note[k] = w->snap ? snapped(w, note[0] + (float)CHORD[h].at[k], 1, 0) : note[0] + (float)CHORD[h].at[k];
        all = h == CHORD_OCTAVE;
        wide = CHORD[h].at[m - 1] > 12;
    } else if (m == 1) {                 /* a third and a fifth, or what the scale has instead */
        const scale_t *q = &SCALE[(uint32_t)w->scale < (uint32_t)NSCALE ? w->scale : 0];
        const float base = snapped(w, note[0], 1, 0) - (float)w->root;
        float third = 4, fifth = 7, bt = 9, bf = 9;
        for (k = 0; k < q->n; k++) {
            float x = q->at[k] - base, d;
            while (x < 0) x += 12;
            while (x >= 12) x -= 12;
            if (x > 2.3f && x < 5.3f && (d = fm_fabsf(x - 3.6f)) < bt) { bt = d; third = x; }
            if (x > 5.6f && x < 8.7f && (d = fm_fabsf(x - 7)) < bf) { bf = d; fifth = x; }
        }
        note[1] = note[0] + third; note[2] = note[0] + fifth;
        m = 3;
    }
    all += m * (w->arp_oct < 1 ? 1 : w->arp_oct > 3 ? 3 : w->arp_oct);
    for (i = 0; i < all; i++) {          /* all its notes, over the octaves; a ninth lies above the next octave's first: put in its place */
        t = note[i % m] + 12.0f * (float)(i / m);
        for (j = i; wide && j > 0 && seq[j - 1] > t; j--) seq[j] = seq[j - 1];
        seq[j] = t;
    }
    k = w->arp == ARP_RANDOM ? (int32_t)(rnd01(&E->nseed) * 0.9999f * (float)all) : toy_arp_at(w->arp, all, A->pos);
    A->pos = A->pos < 1000000 ? A->pos + 1 : 2;
    A->since = crossed ? p - (float)now : 0;
    if (E->snd == S_ACID) nown = 1;
    own[A->cur].on = 0;
    if (hushed(E, w, now)) return;    /* (its step is one the slicer shuts: begun all the same, a click of it came through) */
    A->cur = (A->cur + 1) % nown;
    v = &own[A->cur];
    v->on = 0;
    v->note = seq[k];
    v->vol_to = vol;
    begin(E, v, v->note);
}
static void arpeggio(const toy_ctl_t *c, float lead, uint32_t n)                 /* yours */
{
    static arp_t A;
    float note[NSRC + 1 + CHORD_MOST], vol = lead > 0 ? 1 : c->held_level;
    int32_t i, m = 0;
    for (i = 0; i < nsrc; i++) { note[m++] = kept[i].note + (kept[i].held ? c->held_up : 0); if (!kept[i].held) vol = 1; }
    if (lead > 0) note[m++] = lead;
    arp_play(&eng[0], c, &c->way, &A, note, m, vol, vo, V_MORE, n);
    ST.arp = A.pos;
}

/* the filter: four poles, 60 Hz up to open, and a peak that comes with RESO. Set four times a block, for an LFO's sake */
typedef struct { float cut, res, cut0, res0, la, lb; svf_t a, b; int32_t on; } filter_t;           /* on: it was not open, the block before */
static void lowpass(const eng_t *E, const way_t *w, filter_t *F, float to_cut, float to_res, float *x, uint32_t n)
{
    float *const keeps[6] = {&F->a.a, &F->a.b, &F->b.a, &F->b.b, &F->la, &F->lb};
    svfc_t ca, cb;
    float g, f, q, cut1, res1;
    uint32_t i, k;
    int32_t j, moved = 0, was = F->on;
    for (j = 0; j < 6; j++) if (fm_fabsf(*keeps[j]) < 1e-12f) *keeps[j] = 0;
    F->cut += (to_cut - F->cut) * 0.15f;
    F->res += (to_res - F->res) * 0.15f;
    cut1 = fm_clampf(F->cut + E->mod[T_CUT] + E->sweep, 0, 1); res1 = fm_clampf(F->res + E->mod[T_RESO] + E->peak, 0, 1);
    for (j = 0; j < TOY_LFO; j++) moved |= (w->lfo[j].to == T_CUT || w->lfo[j].to == T_RESO) && w->lfo[j].depth > 0;
    F->on = moved || E->sweep != 0 || cut1 <= 0.995f || res1 >= 0.005f;
    if (!F->on && !was) { F->a.a = F->a.b = F->b.a = F->b.b = F->la = F->lb = 0; F->cut0 = cut1; F->res0 = res1; return; }     /* open: as if it were not there */
    for (k = 0; k < 4; k++) {
        f = F->cut0 + (cut1 - F->cut0) * 0.25f * (float)(k + 1); q = F->res0 + (res1 - F->res0) * 0.25f * (float)(k + 1);
        svf_set(&ca, fm_minf(60.0f * fm_exp2f(8.2f * f), 17500), 0.6f);
        svf_set(&cb, fm_minf(60.0f * fm_exp2f(8.2f * f), 17500), 0.75f * fm_exp2f(4.2f * q));
        g = 1.0f / (1.0f + 1.2f * q);                                            /* (the peak adds: a little less of all) */
        for (i = k * n / 4; i < (k + 1) * n / 4; i++) {
            const float dry = x[i];
            float y;
            (void)svf_bp(&F->a, &ca, x[i] * g);
            /* the low-pass is what the second integrator holds */
            y = 0.5f * (F->a.b + F->la);
            F->la = F->a.b;
            (void)svf_bp(&F->b, &cb, y);
            x[i] = 0.5f * (F->b.b + F->lb);
            F->lb = F->b.b;
            if (was != F->on) { const float u = (float)(i + 1) / (float)n; x[i] += (dry - x[i]) * (was ? u : 1 - u); }                /* (from the one to the other: over the block, so nothing jumps) */
        }
    }
    F->cut0 = cut1; F->res0 = res1;
}
/* never too loud, and clean: what is under `top` passes as it is, a louder block is turned down before it is heard (it is here
 * already), and slowly up again */
static void hold(float *l, float *r_, uint32_t n, float top, float *g)
{
    const float g0 = *g, dn = 1.0f / (float)n;
    float pk = 0, to;
    uint32_t i;
    for (i = 0; i < n; i++) { const float p = fm_fabsf(l[i]), q = fm_fabsf(r_[i]); if (p > pk) pk = p; if (q > pk) pk = q; }
    to = pk > top ? top / pk : 1.0f;
    if (to > g0) to = g0 + (to - g0) * 0.02f;
    *g = to;
    if (to >= 0.9999f && g0 >= 0.9999f) return;
    for (i = 0; i < n; i++) {            /* (down within the first quarter of the block) */
        const float u = to < g0 ? fm_minf(1, 4.0f * (float)(i + 1) * dn) : (float)(i + 1) * dn, q = g0 + (to - g0) * u;
        l[i] *= q;
        if (r_ != l) r_[i] *= q;
    }
}
static inline float bend(float x)        /* as it is up to 0.8; beyond, bent towards 1 (only a sudden start gets there) */
{
    const float a = fm_fabsf(x), y = a <= 0.8f ? a : 1.0f - 0.04f / (a - 0.6f);
    return x < 0 ? -y : y;
}
static int32_t anew;                     /* Start: the first beat of all */
/* you, and the loops: where the LFOs and the slicer of each are, and which units it sounds through */
typedef struct {
    float turn[TOY_LFO], held[TOY_LFO][3], out[TOY_LFO];     /* held: chance's, the last one first */
    uint32_t notes;                      /* (for HUMAN: so many had begun) */
    float amount, edge, g, beats0, post, after0, after1;     /* the slicer's; post: it slices after the effects, 0 .. 1; at a block's ends */
    int32_t idx, last, len0;
    uint32_t via;
    float up;                            /* from other units to others: out and in again within two blocks */
} side_t;
static side_t side[1 + TOY_LOOPS] = {{.g = 1, .up = 1}, {.g = 1, .up = 1, .via = TOY_PAST}, {.g = 1, .up = 1, .via = TOY_PAST}};
static const way_t *way_of(const toy_ctl_t *c, int32_t k) { return k ? &c->loop_way[k - 1] : &c->way; }
/* the LFOs, two each: a value a block. `beats`: they turn with the tempo, in step with its beats */
static void lfos_of(const way_t *w, side_t *s, uint32_t notes, float *add, uint32_t n)
{
    static uint32_t seed = 77777u;
    const int another = notes != s->notes;
    int32_t j;
    s->notes = notes;
    for (j = 0; j < T_N; j++) add[j] = 0;
    for (j = 0; j < TOY_LFO; j++) {
        const lfo_t *q = &w->lfo[j];
        const float was = s->turn[j];
        float t, y;
        if (q->beats > 0) { t = at / q->beats; t -= (float)(int32_t)t; }
        else { t = was + q->hz * (float)n / TOY_SR; if (t >= 1) t -= (float)(int32_t)t; }
        s->turn[j] = t;
        if (q->wave == W_HUMAN) { if (another) s->held[j][0] = 0.5f * (noise(&seed) + noise(&seed)); }             /* (mostly a little) */
        else if (t < was - 0.5f) { s->held[j][2] = s->held[j][1]; s->held[j][1] = s->held[j][0]; s->held[j][0] = noise(&seed); }
        y = q->wave == W_TRI ? (t < 0.25f ? 4 * t : t < 0.75f ? 2 - 4 * t : 4 * t - 4) : q->wave == W_UP ? 2 * t - 1 : q->wave == W_DOWN ? 1 - 2 * t :
            q->wave == W_SQUARE ? (t < 0.5f ? 1.0f : -1.0f) : q->wave == W_RANDOM || q->wave == W_HUMAN ? s->held[j][0] :
            q->wave == W_DRIFT ? fm_clampf(1.3f * (0.5f * (1 - t) * (1 - t) * s->held[j][2] + (0.5f + t * (1 - t)) * s->held[j][1] + 0.5f * t * t * s->held[j][0]), -1, 1) : sin1(t);      /* (a curve drawn by three of them: it has no corners) */
        s->out[j] += (y - s->out[j]) * 0.6f;                                     /* (a jump takes 10 ms: no click) */
        if (q->to > T_NONE && q->to < T_N) add[q->to] += 0.5f * s->out[j] * q->depth;
    }
}
static int alike(const lfo_t *a, const lfo_t *b) { return a->to == b->to && a->wave == b->wave && a->beats == b->beats && a->hz == b->hz; }
static void lfos(const toy_ctl_t *c, uint32_t via, uint32_t n)
{
    static uint32_t seen;
    const uint32_t b = *(volatile const uint32_t *)&c->beat;
    int32_t j, k;
    at += (float)n / fm_maxf(c->beat_len, 5000);
    if (b != seen) {
        const float off = at - (float)(int32_t)(at + 0.5f);
        anew = (b & 3u) == BEAT_FIRST;
        at = (b & 3u) == BEAT_FIRST ? 0 : at - off * ((b & 3u) == BEAT_HERE ? 1.0f : 0.25f);
        seen = b;
    }
    while (at >= 48) at -= 48;
    if (at < 0) at += 48;
    ST.beat = at - (float)(int32_t)at;
    lfos_of(&c->way, &side[0], eng[0].ages, mods[0], n);
    for (j = 0; j < TOY_LFO; j++) { ST.lfo[j] = side[0].out[j]; ST.turn[j] = side[0].turn[j]; }
    for (k = 1; k <= TOY_LOOPS; k++) {
        lfos_of(&c->loop_way[k - 1], &side[k], eng[k].ages, mods[k], n);
        /* through the same units as you: its LFOs turn as yours, so that nothing jumps when you go on to others */
        if ((via >> (2 * k) & 3u) == (via & 3u)) for (j = 0; j < TOY_LFO; j++) if (alike(&c->way.lfo[j], &c->loop_way[k - 1].lfo[j])) {
            side_t *const from = side[0].via == (via & 3u) ? &side[0] : &side[k], *const to = from == &side[0] ? &side[k] : &side[0];
            to->turn[j] = from->turn[j]; to->held[j][0] = from->held[j][0]; to->held[j][1] = from->held[j][1]; to->held[j][2] = from->held[j][2]; to->out[j] = from->out[j];
        }
    }
}

/* the slicer: 16 steps that let the sound through or not. A step that differs from
 * the one before goes there from its first moment on: at once (HARD), or over the whole of it (SOFT); alike ones are one long one */
static int32_t slicer(eng_t *E, const toy_ctl_t *c, const way_t *w, side_t *s, uint32_t n)             /* 0: nothing to do */
{
    const int32_t len = w->seq_len < 1 ? 1 : w->seq_len > 16 ? 16 : w->seq_len;
    const float sb = fm_clampf(w->seq_beats, 0.125f, 1), db = (float)n / fm_maxf(c->beat_len, 5000);
    const int32_t all = (int32_t)(48.0f / sb + 0.5f);
    const uint32_t steps = w->seq;
    float p, dp, a, e, k, lo, g = s->g;
    int32_t now, d, i, idx = s->idx, last = s->last;
    p = swung(c, at < db ? at - db + 48 : at - db, sb);      /* where this block begins (a beat heard may have moved it), and how fast it goes */
    dp = swung(c, at, sb) - p;
    if (dp < 0) dp += (float)all;
    dp /= (float)n;
    now = (int32_t)p;
    p -= (float)now;
    if (now >= all) now -= all;
    d = now - last;
    if (d > all / 2) d -= all;
    if (d < -all / 2) d += all;
    if (len != s->len0 || sb != s->beats0) idx = now % len;                      /* (as if it had always been so) */
    else idx = ((idx + d) % len + len) % len;
    if (anew) idx = now > all / 2 ? len - 1 : 0;             /* (the block may begin a hair before the beat) */
    last = now; s->len0 = len; s->beats0 = sb;
    if (s == side) ST.step = idx;
    s->idx = idx; s->last = last;
    s->amount += (w->seq_amount - s->amount) * 0.12f;
    if (s->amount < 0.002f && w->seq_amount <= 0) s->amount = 0;
    s->edge += (w->seq_edge - s->edge) * 0.12f;
    a = s->amount > 0 ? fm_clampf(s->amount + E->mod[T_SEQ], 0, 1) : 0;
    e = 1 - fm_clampf(s->edge + E->mod[T_SEQ + 1], 0, 1);
    if (a <= 0 && g > 0.9999f) { s->g = 1; return 0; }
    k = 1.0f / fm_maxf(e * e, 0.001f);
    lo = 1 - a;
    for (i = 0; i < (int32_t)n; i++) {
        const float was = steps >> (idx ? idx - 1 : len - 1) & 1u ? 1.0f : lo, to = steps >> idx & 1u ? 1.0f : lo;
        float u = p * k;
        u = u >= 1 ? 1 : u * u * (3 - 2 * u);
        g += (was + (to - was) * u - g) * 0.02f;                                 /* (never faster than some 1 ms: no click, whatever is turned) */
        E->gate[i] = g;
        p += dp;
        if (p >= 1) { p -= 1; if (++idx >= len) idx = 0; if (++last >= all) last = 0; }
    }
    s->g = g; s->idx = idx; s->last = last;
    return 1;
}
/* it slices before the effects, or after; from one to the other within a few blocks. What is left for after them: after0, after1 */
/* a note of the arp's, as long as a step of the slicer's at most, would begin in one that is silent */
static int hushed(const eng_t *E, const way_t *w, int32_t now)
{
    const side_t *const s = &side[E - eng];
    const int32_t len = w->seq_len < 1 ? 1 : w->seq_len > 16 ? 16 : w->seq_len;
    int32_t idx = s->idx;
    if (w->seq_after || w->arp_beats != w->seq_beats || s->beats0 != fm_clampf(w->seq_beats, 0.125f, 1) || s->len0 != len || s->amount < 0.98f || w->seq_amount < 0.98f || E->mod[T_SEQ] != 0) return 0;
    if (anew) idx = 0;
    else if (now % (int32_t)(48.0f / s->beats0 + 0.5f) != s->last) idx = (idx + 1) % len;
    return !(w->seq >> idx & 1u);
}
static void sliced(const toy_ctl_t *c, int32_t which, float *x, uint32_t n)
{
    eng_t *const E = &eng[which];
    side_t *const s = &side[which];
    const way_t *const w = way_of(c, which);
    const int32_t j = slicer(E, c, w, s, n);
    const int past = side[which].via == TOY_PAST;
    const float p0 = past ? 0 : s->post, dn = 1.0f / (float)n;
    uint32_t i;
    s->post = past ? 0 : w->seq_after ? fm_minf(1, s->post + 0.2f) : fm_maxf(0, s->post - 0.2f);
    s->after0 = j ? p0 : 0; s->after1 = j ? s->post : 0;
    if (j) for (i = 0; i < n; i++) { const float q = p0 + (s->post - p0) * (float)(i + 1) * dn; x[i] *= E->gate[i] + (1 - E->gate[i]) * q; }
}

/* too much to do: what is missed least is left out, more and more of it, until there is time again. What dies away anyway; the loops' largest chords; and
 * last some of yours. It goes by how long the blocks take as a rule, not by a single long one; and it gives back soon: a step a time, later if it came too soon.
 * A step that would leave out nothing as it is now is passed over */
static int32_t thin, loops_n1;           /* loops_n1: how many of the loops' voices are the second one's */
enum { THIN_FAINT = 1, THIN_GONE, THIN_KEYS_7, THIN_KEYS_6, THIN_KEYS_5, THIN_LOOPS_3, THIN_LOOPS_2, THIN_KEYS_4, THIN_LOOPS_1, THIN_KEYS_3, THIN_KEYS_2 };
static const uint8_t THIN_TO[THIN_KEYS_2 + 1] = {[THIN_KEYS_7] = 7, [THIN_KEYS_6] = 6, [THIN_KEYS_5] = 5, [THIN_LOOPS_3] = 3 + 16, [THIN_LOOPS_2] = 2 + 16, [THIN_KEYS_4] = 4, [THIN_LOOPS_1] = 1 + 16, [THIN_KEYS_3] = 3, [THIN_KEYS_2] = 2};     /* so many of yours; + 16: of each loop */
static int32_t thin_most(int32_t of, int32_t loop, int32_t most) { int32_t k; for (k = 1; k <= of; k++) if (THIN_TO[k] && THIN_TO[k] >> 4 == loop && (THIN_TO[k] & 15) < most) most = THIN_TO[k] & 15; return most; }
static int32_t thin_does(int32_t k)
{
    const int32_t most = THIN_TO[k] & 15, loop = THIN_TO[k] >> 4;
    int32_t j, n[2] = {0, 0};
    if (!most) return 1;
    for (j = 0; j < NV; j++) n[0] += vo[j].on != 0;
    if (loop) for (j = n[0] = 0; j < TOY_LANES; j++) n[j >= TOY_LANES - loops_n1] += vo[NV + j].on != 0;
    return n[0] > most || n[1] > most;
}
#define THIN_AT 0.88f
#define THIN_FAST 0.96f
#define THIN_BACK 0.80f
static int32_t thin_up(int32_t k) { do k++; while (k < THIN_KEYS_2 && !thin_does(k)); return k; }
void toy_took(float part)
{
    static int32_t since = 1000, calm, wait = 86;            /* blocks: since it was more; how long there has been time; how long that must be (0.5 s) */
    static float rule;
    rule += (fm_minf(part, 1.5f) - rule) * (part > rule ? 0.4f : 0.2f);
    since = since < 100000 ? since + 1 : since;
    calm = rule < THIN_BACK ? calm + 1 : 0;
    if (rule > THIN_AT && thin < THIN_KEYS_2 && since >= 4) {
        if (since > 4 && since < 2 * wait) wait = wait < 688 ? 2 * wait : 688;                     /* (it had come back too soon: later next time) */
        thin = thin_up(thin);
        if (rule > THIN_FAST && thin < THIN_KEYS_2) thin = thin_up(thin);
        since = calm = 0;
    } else if (thin && calm > wait) { do thin--; while (thin && !thin_does(thin)); calm = 0; since = 5; }
    else if (!thin && calm > 2000) wait = 86;
    ST.thin = thin;
}
static void thin_out(voice_t *v, int32_t of, int32_t most)   /* no more than so many of them that are held: the newest */
{
    int32_t i, k;
    for (i = 0; i < of; i++) {
        int32_t newer = 0;
        if (v[i].on) for (k = 0; k < of; k++) newer += v[k].on && v[k].age > v[i].age;
        v[i].mute = v[i].on ? newer >= most : thin >= THIN_GONE || (thin && v[i].env * v[i].vol < 0.3f);
    }
}

#ifdef TADPOLE_PAGE
page_t toy_page = {.begun = -1};
static void page_log(int32_t i, int32_t who, int32_t note, float hard, int32_t on)
{
    const int32_t h = (int32_t)(fm_clampf(hard, 0, 1) * 127 + 0.5f);
    if (toy_page.n < (int32_t)(sizeof toy_page.log / sizeof toy_page.log[0])) toy_page.log[toy_page.n++] = (struck_t){toy_page.at + i, (uint8_t)who, (uint8_t)note, (uint8_t)(h < 1 ? 1 : h), (uint8_t)on};
}
static int page_hears(int32_t who) { return !toy_page.only || (toy_page.only >> who & 1u); }
static void page_notes(uint32_t n)       /* after each block: the notes the voices have begun and ended in it. A pitch that goes on to another note and stays there begins that one */
{
    static struct { uint32_t age; int32_t note, stays; float at; } is[NVL];
    int32_t j;
    for (j = 0; j < NVL; j++) {
        const voice_t *const v = &vo[j];
        const int32_t who = j < NV ? 0 : j - NV >= TOY_LANES - loops_n1 ? 2 : 1, q = (int32_t)(v->note + 0.5f);
        const float hard = v->vol_to * (eng[who].snd == S_ACID && eng[who].hard ? 1 : 0.8f);
        if (is[j].note && (!v->on || v->age != is[j].age) && !(v->on && v->ear && j == V_LEAD)) { page_log(0, who, is[j].note, 0, 0); is[j].note = 0; }
        if (!v->on) continue;
        if (!is[j].note) { if (q > 0 && q < 128) { page_log(0, who, q, hard, 1); is[j].note = q; } is[j].stays = 0; }
        else {
            is[j].stays = fm_fabsf(v->note - is[j].at) < 0.15f && fm_fabsf(v->note - (float)is[j].note) > 0.6f ? is[j].stays + 1 : 0;
            if (is[j].stays > 5) { page_log(0, who, is[j].note, 0, 0); page_log(0, who, q, hard, 1); is[j].note = q; is[j].stays = 0; }
        }
        is[j].age = v->age; is[j].at = v->note;
    }
    if (cl.begun) toy_page.begun = toy_page.at + (int32_t)n - cl.late;
    if (cl.step < 0) toy_page.begun = -1;
    toy_page.at += (int32_t)n;
}
#endif
#include "drums.c"
#include "loop.c"
void toy_init(int16_t *mem)
{
    uint32_t i;
    for (i = 0; i < TOY_ROOM * TOY_NINTH; i++) mem[i] = 0;
    fx_all = mem;
    sin_init();
    real_init();
    for (i = 0; i < 3 * TOY_FX; i++) fxu[i / TOY_FX][i % TOY_FX].seed = 0x9E3779B9u * (i + 1);
}

/* what you play, in three steps: what all its voices go by; the voices, some of them maybe on the other core (P_MORE); and what is done with the sum */
static eng_t eng_more = {.at = -1, .nseed = 0x456789Au};               /* the later voices': as yours, with a chance of its own */
static int32_t you_begin(const toy_ctl_t *c, uint32_t n)     /* 1: some of the later voices sound */
{
    eng_t *const E = &eng[0];
    const int32_t snd = E->snd;
    int32_t j, more = 0;
    if (snd == S_ORGAN) rotor(E, n);
    if (snd == S_TOYPIANO) {
        float load = 0;
        for (j = 0; j < NV; j++) load += vo[j].env > 0.01f ? fm_expf(-1.6f * vo[j].t) : 0;
        battery(&E->bat, &E->nseed, E->s2, fm_minf(1, 0.4f * load), (float)n / TOY_SR);
    }
    if (vo[V_LEAD].on) vo[V_LEAD].age = E->ages;                /* (what the Otamatone sings: never the oldest) */
    thin_out(vo, NV, thin_most(thin, 0, keys_most));
    for (j = V_MORE; j < NV; j++) more |= vo[j].on || vo[j].env > 0;
    if (more) {
        eng_t *const M = &eng_more;
        M->snd = snd; M->words = E->words; M->s1 = E->s1; M->s2 = E->s2; M->mod = E->mod; M->ENV = E->ENV; M->rot = E->rot; M->bat = E->bat;
    }
    (void)c;
    return more;
}
static void you_sing(eng_t *E, int32_t from, int32_t to, float *mix, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) mix[i] = 0;
    for (; from < to; from++) sing(E, &vo[from], mix, n);
}
static void you_end(const toy_ctl_t *c, int32_t change, float *mix, uint32_t n)
{
    eng_t *const E = &eng[0];
    const int32_t snd = E->snd;
    static filter_t F = {.cut = 1, .cut0 = 1};
    static float g = 1;
    static float vol = 1;
    const float duck0 = duck, dn = 1.0f / (float)n, v0 = vol;
    float peak = 0;
    uint32_t i;
    int32_t j, held = 0;
    if (snd == S_TOYPIANO && E->s2 < 0.999f) battery_out(&E->bat, mix, n);
    duck = change ? 0.0f : 1.0f;         /* a new sound: a breath of silence, no click */
    vol += (c->you_level - vol) * 0.2f;
    if (fm_fabsf(c->you_level - vol) < 1e-4f) vol = c->you_level;
    for (i = 0; i < n; i++) mix[i] *= (duck0 + (duck - duck0) * (float)(i + 1) * dn) * 0.5f * (v0 + (vol - v0) * (float)(i + 1) * dn);
    for (i = 0; i < n; i++) if (fm_fabsf(mix[i]) > peak) peak = fm_fabsf(mix[i]);
    if (peak < 1e-9f) for (i = 0; i < n; i++) mix[i] = 0;                        /* (a struck note, held long after it died away: numbers so small are slow to count with) */
    for (j = 0; j < NV; j++) held |= vo[j].on;
    sweeps(E, c->fen_a, c->fen_d, c->fen_s, c->fen_by, SND[snd].rel + c->env_r, held, n);
    lowpass(E, &c->way, &F, knob_of(c, MOVE_CUT), knob_of(c, MOVE_RESO), mix, n);
    hold(mix, mix, n, 1.1f, &g);         /* (a chord: the effects' memory has room for so much) */
}
/* three sets of units, each through its three in order; w: how they are set, 0: nobody wants them. 0: they are silent */
static struct { uint32_t order, chord; float duck, share, up, g; int32_t idle; } sets[3] = {
#define SET {.order = TOY_PLACE(1, 0, 1) | TOY_PLACE(2, 0, 2), .share = 1, .up = 1, .g = 1}
    SET, SET, SET};
static int32_t set_play(int32_t which, const way_t *w, const float *add, int32_t fed, float *L, float *R, uint32_t n)
{
    __typeof__(&sets[0]) s = &sets[which];
    fx_t *const X = fxu[which];
    const uint32_t route = w ? *(volatile const uint32_t *)&w->route : s->order & UNITS;         /* A new order: out and in again within two blocks, no click */
    const int32_t moved = ((route ^ s->order) & UNITS) != 0;
    const float o0 = s->duck, up0 = s->up, dn = 1.0f / (float)n;
    uint32_t fxs[TOY_FX] = {0}, i;
    int32_t j, still = 1;
    float top = 0, reso_hz[4];
    for (j = 0; j < TOY_FX; j++) fxs[(route >> (6 * j + 4) & 3u) % TOY_FX] = route >> (6 * j) & 15u;
    for (j = 0; j < TOY_FX; j++) { if (fxs[j] >= FX_N) fxs[j] = FX_NONE; still &= X[j].fx_now == (int32_t)fxs[j] && !X[j].fclr; }
    s->idle = fed ? 0 : s->idle + 1;
    if (still && !fed && (!w || s->up <= 0)) return 0;
    {
        int32_t goes = 0;
        uint32_t ch;
        for (j = 0; j < TOY_FX; j++) goes |= X[j].fx_now == FX_RESO && fxs[j] != FX_RESO;
        if (!goes) s->chord = w ? *(volatile const uint32_t *)&w->chord : 0;                 /* (a RESONATOR on its way out keeps its strings) */
        ch = s->chord;
        for (j = 0; j < 4; j++) { const uint32_t q = ch >> (5 * j) & 31u; reso_hz[j] = q ? mtof((float)(q + 52u) + TUNE) : 0; }
    }
    s->share += ((w ? w->mix : 0) - s->share) * 0.12f;
    if (s->share < 0.0005f && (!w || w->mix <= 0)) s->share = 0;
    for (j = 0; j < TOY_FX; j++) {
        const uint32_t u = (s->order >> (6 * j + 4) & 3u) % TOY_FX;
        fx_block(&X[u], (int32_t)fxs[u], (int32_t)((route >> (18 + 4 * u) & 15u) + 3 * u) % TOY_ROOM, s->share, w ? w->amount[u] : 0, w ? w->p1[u] : 0, w ? w->p2[u] : 0, &add[T_FX + 3 * u], reso_hz, L, R, n);
    }
    s->duck = moved ? 0.0f : 1.0f;
    if (moved) s->order = route;
    /* nothing has gone in for two seconds and it has all but died away: to sleep (a tape hisses on) */
    for (i = 0; i < n; i++) if (fm_fabsf(L[i]) > top) top = fm_fabsf(L[i]);
    s->up = fed ? fm_minf(1, s->up + 0.25f) : s->idle > 350 && top < 0.004f ? fm_maxf(0, s->up - 0.01f) : s->up;
    if (moved || o0 < 1.0f || up0 < 1 || s->up < 1)
        for (i = 0; i < n; i++) { const float u = (float)(i + 1) * dn, q = (o0 + (s->duck - o0) * u) * (up0 + (s->up - up0) * u); L[i] *= q; R[i] *= q; }
    return 1;
}

/* the mixer: one track, as it comes from its effects, l and r (they may be the same), to where it is to be heard; and some of it into send. Those that share a set of units are one here (ways.c sees to it that they want the same) */
typedef struct { float l, r, w; } strip_t;
enum { STRIP_SET = 1 + TOY_LOOPS, STRIP_DRUMS = STRIP_SET + 3 };
static strip_t strips[STRIP_DRUMS + 1];                /* less than all of each side; and how much into the reverb: of those past the units, of the three sets, of the drums */
static void nearer(float *v, float to) { *v += (to - *v) * 0.2f; if (fm_fabsf(to - *v) < 1e-3f) *v = to; }
static int32_t strip(const toy_ctl_t *c, int32_t which, int32_t track, float level, const float *l, const float *r, float *L, float *R, float *send, uint32_t n)      /* added to L and R, or in place; track -1: only what dies away, as it was. 1: some went into send */
{
    strip_t *const m = &strips[which];
    const float dn = 1.0f / (float)n, half = 0.5f * level;
    float l0 = m->l, r0 = m->r, w0 = m->w, dl, dr, dw;
    const int same = L == l;
    uint32_t i;
    if (track >= 0) {
        const float p = fm_clampf(c->pan[track], -1, 1);
        nearer(&m->l, p > 0 ? p : 0); nearer(&m->r, p < 0 ? -p : 0); nearer(&m->w, c->wet[track]);
    }
    dl = (m->l - l0) * dn; dr = (m->r - r0) * dn; dw = (m->w - w0) * dn;
    if (w0 != 0 || dw != 0) for (i = 0; i < n; i++) send[i] += (l[i] + r[i]) * half * (w0 + dw * (float)(i + 1));
    if (l0 != 0 || r0 != 0 || dl != 0 || dr != 0) for (i = 0; i < n; i++) {
        const float u = (float)(i + 1), a = l[i] * (1 - l0 - dl * u), b = r[i] * (1 - r0 - dr * u);
        L[i] = same ? a : L[i] + a; R[i] = same ? b : R[i] + b;
    } else if (!same) for (i = 0; i < n; i++) { L[i] += l[i]; R[i] += r[i]; }
    return w0 != 0 || dw != 0;
}

/* The work, in eight pieces: what the drums play, what you play (its later voices by themselves), each loop; then each set of units. No piece writes what another one reads (tests/cores_test.c), so
 * they are shared out between the chip's two cores, by how long each took lately. First what is played, and what goes through the units after that; the drums whenever
 * it suits. It sounds the same whoever does what, and with one core. */
enum { P_DRUMS, P_YOU, P_LOOP, P_MORE = P_LOOP + TOY_LOOPS, P_SET, P_N = P_SET + 3 };
#define PLAYED ((1u << P_SET) - (1u << P_YOU))
static float more_[256];                 /* P_MORE's */
static float you_[256], mixL[256], mixR[256];             /* you by yourself (split), both sides in one; all of it, or all the others */
static float part_[1 + TOY_LOOPS][256] TOY_POOL, setL[3][256], beatL[256], beatR[256];                 /* a set's right side: where one of those was, once they are mixed */
static turn_t rooms[2] TOY_POOL;
static struct { float at, g, deep, was; } pump = {1, 1, 0, 1};     /* was: g as the block before began */
static struct { const toy_ctl_t *c; const int32_t *in; uint32_t n; int32_t change, late, more, by[3], fed[1 + TOY_LOOPS], into[3], heard[3], cost[P_N]; } now_;
/* what you play: the ear, the keys, the arp. Which voices sound, and what each sings. 1: the later ones too */
static int32_t you_notes(const toy_ctl_t *c, const int32_t *in, uint32_t n)
{
    eng_t *const E = &eng[0];
    float lead;
    int32_t j;
    const int32_t take = take_play(c);
    if (take) { ear_on = 0; in_env = 0; ev_r = *(volatile const uint32_t *)&c->ev_w; } else hear(in, n);      /* (you say nothing meanwhile) */
    if ((c->arp != ARP_OFF) != arping) {                                         /* what sounded goes; without the arp the notes that are there sound themselves */
        for (j = 0; j < NV; j++) vo[j].on = 0;
        arping = c->arp != ARP_OFF;
        ST.arp = 0;
        if (!arping) for (j = 0; j < nsrc; j++) sound_src(&kept[j]);
    }
    keys(c);
    if (!ear_on) { waits = 0; ear_was = 0; }
    else if (waits && fm_fabsf(ear_note - wait_note) > 1.5f) waits = 0;
    if (take) lead = tk.ear <= 0 ? 0 : c->snap ? snapped(&c->way, tk.ear, c->pull, &tk.was) : tk.ear;
    else lead = !ear_on || waits ? 0 : (c->snap ? snapped(&c->way, ear_note, c->pull, &ear_was) : ear_note) + 12.0f * (float)c->octave;
    hold_notes(c, lead);
    if (waits) lead = 0;
    if (arping) arpeggio(c, lead, n);
    else if (lead > 0) {
        static float struck;
        if (!vo[V_LEAD].on) { begin(E, &vo[V_LEAD], lead); struck = lead; }
        slid(E, &c->way, &vo[V_LEAD], lead, &struck);
    } else vo[V_LEAD].on = 0;
    vo[V_LEAD].ear = !arping && lead > 0;
    return you_begin(c, n);
}
static void piece(uint32_t which, turn_t *room)
{
    const toy_ctl_t *const c = now_.c;
    const uint32_t n = now_.n;
    static const float none[3];
    const int32_t k = (int32_t)which - P_YOU, j = (int32_t)which - P_SET;
    uint32_t i;
    if (which == P_DRUMS) {
        const uint32_t has = *(volatile const uint32_t *)&c->room_at;             /* (sends: the others' are those of the block before, so that nobody waits for them) */
        for (i = 0; i < n; i++) beatL[i] = beatR[i] = 0;
        drums(c, beatL, beatR, n);
#ifdef TADPOLE_PAGE
        if (!page_hears(3)) for (i = 0; i < n; i++) beatL[i] = beatR[i] = 0;
#endif
        strip(c, STRIP_DRUMS, 1 + TOY_LOOPS, 1, beatL, beatR, beatL, beatR, sends, n);
        fx_block(&fxd, has ? FX_ROOM : FX_NONE, has ? (int32_t)has - 1 : 0, 1, 1, c->room_size, 0, none, 0, beatL, beatR, n);
        for (i = 0; i < 256; i++) sends[i] = 0;
    } else if (which == P_MORE) {
        eng_more.room = room;
        you_sing(&eng_more, V_MORE, NV, more_, n);
    } else if (which < P_SET) {
        eng[k].room = room;
        if (!k) {
            if (now_.late) (void)you_notes(c, now_.in, n);
            you_sing(&eng[0], 0, V_MORE, part_[0], n); now_.fed[0] = 1;
            if (now_.more) return;       /* (the rest when both are done) */
            you_end(c, now_.change, part_[0], n);
        }
        else if (!(now_.fed[k] = loop_play(c, k - 1, part_[k], n))) for (i = 0; i < n; i++) part_[k][i] = 0;
        sliced(c, k, part_[k], n);
#ifdef TADPOLE_PAGE
        if (!page_hears(k)) for (i = 0; i < n; i++) part_[k][i] = 0;
#endif
    } else now_.heard[j] = set_play(j, now_.by[j] < 0 ? 0 : way_of(c, now_.by[j]), mods[now_.by[j] < 0 ? 0 : now_.by[j]], now_.into[j], setL[j], part_[j], n);
}
static void pieces(uint32_t which)       /* on either core */
{
    turn_t *const room = &rooms[plat_core() & 1u];
    uint32_t i;
    for (i = 0; i < P_N; i++) if (which >> i & 1u) {
        const uint32_t t0 = plat_ticks24();
        piece(i, room);
        now_.cost[i] += ((int32_t)(plat_ticks24() - t0) - now_.cost[i]) / 4;
    }
}
static int32_t shared(uint32_t all, uint32_t *away)          /* what the other core is to do, so that it is done soonest; how long that takes */
{
    uint32_t m = all, i;
    int32_t best = 0x7FFFFFFF;
    do {
        int32_t t[2] = {0, 0};
        for (i = 0; i < P_N; i++) if (all >> i & 1u) t[m >> i & 1u] += now_.cost[i];
        if (t[0] < t[1]) t[0] = t[1];
        if (t[0] < best) { best = t[0]; *away = m; }
        m = (m - 1u) & all;
    } while (m != all);
    return best;
}
static void both(uint32_t all, uint32_t away)
{
    if (!away || !plat_cpu2_on() || !plat_cpu2_run(pieces, away)) { pieces(all); return; }
    pieces(all & ~away);
    if (plat_cpu2_wait()) pieces(away);  /* (it gave up: from now on one core does it all) */
}
/* one unit is about to become another effect: then it looks at where the others are, and the sets go one after the other */
static int32_t fx_moves(const fx_t *X, uint32_t want, int32_t ninth) { return want != (uint32_t)X->fx_now || (X->room && ninth != X->ninth); }
static int32_t sets_move(const toy_ctl_t *c)
{
    const uint32_t has = *(volatile const uint32_t *)&c->room_at;
    int32_t j, u, moves = fx_moves(&fxd, has ? FX_ROOM : FX_NONE, has ? (int32_t)has - 1 : 0);
    for (j = 0; j < 3; j++) {
        const uint32_t route = now_.by[j] < 0 ? sets[j].order & UNITS : *(volatile const uint32_t *)&way_of(c, now_.by[j])->route;
        for (u = 0; u < TOY_FX; u++) {
            uint32_t fx = FX_NONE;
            int32_t q;
            for (q = 0; q < TOY_FX; q++) if ((route >> (6 * q + 4) & 3u) % TOY_FX == (uint32_t)u) fx = route >> (6 * q) & 15u;
            moves |= fx_moves(&fxu[j][u], fx >= FX_N ? FX_NONE : fx, (int32_t)((route >> (18 + 4 * u) & 15u) + 3 * (uint32_t)u) % TOY_ROOM);
        }
    }
    return moves;
}

void toy_process(const toy_ctl_t *c, const int32_t *in, int32_t *out, uint32_t n)
{
    float *const L = mixL, *const R = mixR;
    const uint32_t alone = *(volatile const uint32_t *)&c->split;
    eng_t *const E = &eng[0];
    const uint32_t via = *(volatile const uint32_t *)&c->via ^ TOY_VIA_0;
    const float dn = 1.0f / (float)n;
    const int32_t change = E->snd != c->sound;
    float peak = 0;
    uint32_t i;
    int32_t j, k;
    uint32_t away0 = 0, away1 = 0, sent = 0;
    if (n > 256) return;
    if (E->snd < 0) E->snd = c->sound;
    lfos(c, via, n);
    if (!change) {                       /* (the last block of the one before: as it was) */
        b1 += (knob_of(c, MOVE_V1) - b1) * 0.12f; b2 += (knob_of(c, MOVE_V2) - b2) * 0.12f; }
    E->s1 = fm_clampf(b1 + E->mod[T_V1], 0, 1); E->s2 = fm_clampf(b2 + E->mod[T_V2], 0, 1);
    if (E->snd == S_STRINGS) E->s1 *= BOW_MOST;
    E->acc = c->acc;
    TUNE = c->tune;
    E->ENV.a = c->env_a; E->ENV.r = c->env_r; E->ENV.s = 1 - c->env_s;
    E->ENV.kd = 1.0f - fm_expf(-1000.0f * (float)n / ((c->env_d + 5) * TOY_SR));
    keys_most = NV;
    loops_n1 = c->loop ? c->loop[1].n : 0;
    if (c->play && c->loop) for (j = 0; j < TOY_LOOPS; j++) if (c->loop[j].n && !c->loop[j].gone) keys_most = V_MORE;
    clock16(c, n);
    now_.c = c; now_.n = n; now_.change = change; now_.in = in;
    now_.late = keys_most == V_MORE;     /* (then your later voices are silent, and the ear need not be done before all else, but beside it) */
    for (j = V_MORE; j < NV; j++) now_.late &= !vo[j].on && vo[j].env <= 0;
    now_.more = now_.late ? 0 : you_notes(c, in, n);
    for (k = 0; k < TOY_LOOPS; k++) loop_lanes(c, &loops[k], k);
    for (k = 0; k < (int32_t)TOY_PAST; k++) {    /* who goes through each set of units; it goes by the first of them (you before the loops) */
        now_.by[k] = -1;
        for (j = TOY_LOOPS; j >= 0; j--) if ((via >> (2 * j) & 3u) == (uint32_t)k) now_.by[k] = j;
    }
    {
        const uint32_t units = ((1u << P_N) - 1u) & ~(PLAYED | 1u), played = now_.more ? PLAYED : PLAYED & ~(1u << P_MORE);
        const int32_t apart = !sets_move(c);
        uint32_t a0, a1;
        int32_t first = shared(played | 1u, &away0) + (apart ? shared(units, &away1) : 0), late = 0;               /* the drums with what is played, or with the units? */
        if (apart && shared(played, &a0) + shared(units | 1u, &a1) < first) { late = 1; away0 = a0; away1 = a1; }
        both(played | (late ? 0 : 1u), away0);
        if (now_.more) {
            for (i = 0; i < n; i++) part_[0][i] += more_[i];
            you_end(c, change, part_[0], n);
            sliced(c, 0, part_[0], n);
#ifdef TADPOLE_PAGE
            if (!page_hears(0)) for (i = 0; i < n; i++) part_[0][i] = 0;
#endif
        }
        for (i = 0; i < n; i++) L[i] = R[i] = you_[i] = setL[0][i] = setL[1][i] = setL[2][i] = 0;
        for (k = 0; k < 3; k++) now_.into[k] = 0;
        if (c->pump_on && (pump.g < 0.9999f || pump.was < 0.9999f)) {             /* PUMP for one alone: before its effects, as it may share them; a block late, as the drums may come last */
            float *const x = part_[c->pump_on % (1 + TOY_LOOPS)];
            for (i = 0; i < n; i++) x[i] *= pump.was + (pump.g - pump.was) * (float)(i + 1) * dn;
        }
        for (j = 0; j <= TOY_LOOPS; j++) {       /* into their sets, or past them. From one to another: out and in again within two blocks */
            side_t *const s = &side[j];
            const uint32_t to = via >> (2 * j) & 3u;
            const float u0 = s->up;
            float *const x = part_[j], *const l = s->via < TOY_PAST ? setL[s->via] : 0;
            if (l) now_.into[s->via] += 1 + (now_.fed[j] ? 16 : 0);
            s->up = to == s->via ? 1 : 0;
            if (l) for (i = 0; i < n; i++) l[i] += x[i] * (u0 + (s->up - u0) * (float)(i + 1) * dn);
            else {                       /* (past them nothing slices any more: its gate has room for what it sends) */
                float *const gate = eng[j].gate;
                for (i = 0; i < n; i++) { x[i] *= u0 + (s->up - u0) * (float)(i + 1) * dn; gate[i] = 0; }
                sent |= (uint32_t)strip(c, j, j, LEVEL, x, x, alone && !j ? you_ : L, alone && !j ? you_ : R, gate, n) << j;
            }
            if (s->up <= 0) s->via = to;
        }
        for (k = 0; k < 3; k++) {
            if ((now_.into[k] & 15) > 1) hold(setL[k], setL[k], n, 1.1f, &sets[k].g); else sets[k].g = 1;
            now_.into[k] = now_.into[k] > 15;
            for (i = 0; i < n; i++) part_[k][i] = setL[k][i];
        }
        both(units | (late ? 1u : 0), away1);
    }
    for (j = 0; j <= TOY_LOOPS; j++) if (sent >> j & 1u) for (i = 0; i < n; i++) sends[i] += eng[j].gate[i];
    for (k = 0; k < 3; k++) if (now_.heard[k] || now_.into[k]) {
        const side_t *const s = now_.by[k] < 0 ? 0 : &side[now_.by[k]];
        float *const l = setL[k], *const r = part_[k];
        const float *const gate = s ? eng[now_.by[k]].gate : 0;
        if (s && (s->after0 > 0 || s->after1 > 0)) for (i = 0; i < n; i++) {
            const float q = 1 - (1 - gate[i]) * (s->after0 + (s->after1 - s->after0) * (float)(i + 1) * dn);
            l[i] *= q; r[i] *= q;
        }
        strip(c, STRIP_SET + k, now_.by[k], LEVEL, l, r, alone && !now_.by[k] ? you_ : L, alone && !now_.by[k] ? you_ : R, sends, n);
    }
    anew = 0;
    {   /* PUMP: each kick pushes you and the loops (or one of them) down, as fast as ATTACK has it, and they come up again within RELEASE */
        const float up = 1 / (c->pump_r * fm_maxf(c->beat_len, 5000)), to_g = c->pump_a > 0 ? fm_minf(0.012f, 3 / (c->pump_a * TOY_SR)) : 0.012f;
        pump.was = pump.g;
        pump.deep += (c->pump - pump.deep) * 0.2f;
        if (c->pump > 0 || pump.g < 0.9999f) for (i = 0; i < n; i++) {
            float u;
            if ((int32_t)i == kicked) pump.at = -c->pump_a * TOY_SR * up;
            u = pump.at >= 1 ? 0 : pump.at <= 0 ? 1 : 1 - pump.at * pump.at * (3 - 2 * pump.at);
            pump.at += up;
            pump.g += (1 - 0.95f * pump.deep * u - pump.g) * to_g;               /* (within some 2 ms at the least: no click) */
            if (!c->pump_on) { L[i] *= pump.g; R[i] *= pump.g; you_[i] *= pump.g; }
        } else { pump.g = 1; pump.at = 1; }
    }
    for (i = 0; i < n; i++) { L[i] = L[i] * LEVEL + beatL[i]; R[i] = R[i] * LEVEL + beatR[i]; }
    clicks(c, L, R, n);
    { static float g = 1; hold(L, R, n, 0.8f, &g); }
    if (alone) { static float g = 1; for (i = 0; i < n; i++) you_[i] *= 0.5f * LEVEL; hold(you_, you_, n, 0.8f, &g); }
    for (i = 0; i < n; i++) {
        const float l = bend(alone ? you_[i] : L[i]), r = bend(alone ? you_[i] : R[i]), a = fm_fabsf(l);
        if (a > peak) peak = a;
        out[2 * i] = (int32_t)(l * 7800000.0f);
        out[2 * i + 1] = (int32_t)(r * 7800000.0f);
    }
    if (change) {
        E->snd = c->sound;
        b1 = c->v1; b2 = c->v2;
        if (E->snd == S_ACID && !arping) {                   /* (one voice from now on) */
            for (j = V_KEYS; j < NV; j++) if (j > V_KEYS || !nsrc) vo[j].on = 0;
            if (nsrc) { vo[V_KEYS].id = kept[nsrc - 1].id; vo[V_KEYS].want = kept[nsrc - 1].note; vo[V_KEYS].on = 1; }
        }
        E->push = E->fenv = 0; E->lev = 1;
        for (j = 0; j < NV; j++) {
            for (i = 0; i < NF; i++) vo[j].f[i].a = vo[j].f[i].b = 0;
            vo[j].lad[0] = vo[j].lad[1] = vo[j].late = vo[j].ph3 = 0;
            for (i = 0; i < 5; i++) { vo[j].am[i] = 0; vo[j].x[i] = 0.21f * (float)i; }
            vo[j].t = vo[j].t1 = vo[j].t2 = 0;
            bow[j].at = bow[j].nz_at = 0;    /* (the next instrument's wave is made anew) */
            if (real_of(E->snd)) bow_begin(real_of(E->snd), &bow[j], vo[j].note, noise(&E->nseed));
        }
    }
    out_env = peak > out_env ? peak : out_env + (peak - out_env) * 0.12f;
    ST.in_level = in_env;
    ST.level = out_env * (1 / LEVEL);
    ST.heard = ear_on ? ear_note : 0;
    ST.note = 0;
    for (j = NV - 1; j >= 0; j--) if (vo[j].on) ST.note = vo[j].note;
    ST.singing = ST.note > 0;
#ifdef TADPOLE_PAGE
    page_notes(n);
#endif
}
void toy_rest(int32_t *out, float g, float dg, int32_t add, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float l, r;
        g += dg;
        l = bend(mixL[i]) * 7800000.0f * g; r = bend(mixR[i]) * 7800000.0f * g;
        if (add) { l = fm_clampf(l + (float)out[2 * i], -8380000, 8380000); r = fm_clampf(r + (float)out[2 * i + 1], -8380000, 8380000); }
        out[2 * i] = (int32_t)l; out[2 * i + 1] = (int32_t)r;
    }
}
void toy_status(toy_status_t *s) { *s = ST; }
