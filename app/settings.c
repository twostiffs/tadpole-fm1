/* SPDX-License-Identifier: GPL-3.0-only */
/* What TADPOLE keeps: the settings, the presets, the tempo; what each may be, by name; and apply(), which hands it all to the engine. */
#define SET_MAGIC 0x54414442u            /* "TADB" */
#define NPRE 17                           /* it comes with so many; NMAX when you have added all there is room for */
#define NMAX 64
typedef struct { uint8_t fx, amount, p[2]; } place_t;         /* p: the effect's two settings, 0 .. 100; a time or a speed 0 .. 248 (toy_time) */
typedef struct { uint8_t to, depth, rate, wave; } mover_t;    /* an LFO. to: T_*; depth 0 .. 100; rate: SYNCED which of TURN, FREE 0 .. 100; wave: W_*, | LFO_FREE */
#define LFO_FREE 8
typedef struct { uint8_t lo, hi, amount, edge, rate, len, after, knobs; } slicer_t;                      /* the steps, 8 and 8; amount 0: off; edge soft 0 .. 100 hard; rate: which of STEP. knobs is none of its: what K3 (the low 4 bits) and K4 turn on the main screen, 0 the filter, else T_FX .. T_SEQ - 1 (knob_to). */
/* mix, and the bits beside snap and above on: ACID's accents (acid_get); mix was 100 to v0.0.28. env: attack, decay, sustain, release, 0 .. 100; fen: the filter's: attack, decay, sustain, and from how far below CUTOFF it comes (0: off); the arp: ARP_WORD, which of ARPS, octaves, length; the scale: which, its root, how hard, on */
typedef struct { uint8_t env[4], arp, rate, oct, gate, scale, root, pull, snap, mix, on, fen[4]; } more_t;      /* on: ON_* */
/* ACID's accents: the steps of a bar, a bit each, the first the lowest. They are kept as what is other than ACCENTS, and where there was room: so a preset from before them has those, and is as long as ever */
static uint32_t acid_get(const more_t *q) { return ACCENTS ^ ((uint32_t)(q->mix ^ 100u) | (uint32_t)(q->snap >> 1) << 8 | (uint32_t)(q->on >> 7) << 15); }
static void acid_set(more_t *q, uint32_t steps)
{
    steps ^= ACCENTS;
    q->mix = (uint8_t)((steps & 255u) ^ 100u); q->snap = (uint8_t)((q->snap & 1u) | (steps >> 8 & 127u) << 1); q->on = (uint8_t)((q->on & 127u) | (steps >> 15 & 1u) << 7);
}
enum { ON_FX = 1, ON_LFO = 2, ON_SEQ = 4, ON_ENV = 8, ON_ARP = 16, ON_FEN = 32 };           /* what a page is for, switched on (its settings stay when it is off) */
typedef struct { uint8_t sound, octave, v[2]; place_t fx[TOY_FX]; uint8_t chord[3], cut, reso, loose; mover_t lfo[TOY_LFO]; slicer_t seq; more_t more; } preset_t;      /* octave + 2; loose: a bit for each effect whose time is FREE */
#define NV_MAX 20                        /* room for so many instruments' settings, so that a new one moves nothing */
typedef struct {
    uint32_t magic;
    int32_t sound, octave, out, preset, sel, theme, rsv, loose, npre;   /* rsv: 1 (to v0.0.27 whether the main screen showed all it does); loose: a bit for each effect whose time is FREE, else it is a note of the tempo */
    int32_t cut, reso;                   /* the filter, 0 .. 100 */
    uint32_t chord;                      /* the resonator's keys (toy.h) */
    int32_t sync;                        /* SYNC_*: the tempo is the MIDI clock's */
    int32_t tempo;                       /* BPM, one for all presets */
    int32_t lsel;                        /* the LFO in hand */
    uint8_t v[NV_MAX][2];
    place_t pl[TOY_FX];                  /* the effects, in the order the sound goes */
    mover_t lfo[TOY_LFO];
    slicer_t seq;
    more_t more;
    preset_t pre[NMAX];
    /* the same for all presets */
    uint8_t light, dark;                 /* the buttons' glow; when the display goes off */
    uint8_t swing, tune, trans;          /* 0 .. 100; cents + 50; semitones + 12 */
    uint8_t hvol, hoct;                  /* HOLD's loudness 0 .. 100 and octave + 2 */
    uint8_t kind;                        /* KIND */
    uint8_t fewer;                       /* so many of the built-in presets, the last ones, are not there: yours need the room (names.c settle) */
} settings_t;
#define KIND 13                          /* v0.0.23 to v0.0.27: 11 and 12, without the filter's envelope (upgrade.c) */
enum { SYNC_NO, SYNC_AUTO, SYNC_YES };   /* AUTO: while a clock comes in */
_Static_assert(sizeof(settings_t) <= PLAT_STORE_MAX, "a record");
#define TEMPO_MIN 40
#define TEMPO_MAX 240
enum { OUT_FM1, OUT_OTA, OUT_SPLIT, OUT_N };                 /* SPLIT: you in the Otamatone, the rest in the FM-1 */
enum { TH_COMIC, TH_INK = 2, TH_METER };                     /* (shown as TADPOLE, SUMI and METER) */
static const char *const THEME_N[] = {"TADPOLE", "", "SUMI", "METER"};
static const uint8_t THEME_ORDER[] = {TH_COMIC, TH_METER, TH_INK};               /* as K1 turns */
#define NTHEME ((int32_t)(sizeof THEME_ORDER / sizeof THEME_ORDER[0]))
#define THEME_OK(t) ((t) == TH_COMIC || (t) == TH_INK || (t) == TH_METER)
static settings_t set;
static uint32_t dirty_at;                /* changed then, and not kept yet; 0: kept */
static uint8_t set_new;                  /* what is on the flash is not this (a new FM-1, an earlier version's) */
static toy_ctl_t ctl;
static uint8_t fx_share = 100;           /* SELECT: how much of all the effects is heard, 0 .. 100. As a volume knob: the same for all presets, and at 100 when the power comes on */
static volatile uint32_t out_now;        /* what the render reads */
static volatile uint8_t panicked;
static uint8_t store_held;               /* it is all going out over USB: nothing is saved meanwhile */

static const char *const SOUND_N[S_N] = {"SAX", "STRINGS", "PAN FLUTE", "VOICE", "PLUCK", "CHIP", "SAW", "BRASS", "ORGAN", "BELL", "SINE", "SQUARE", "PIANO", "TOY PIANO", "GROWLER", "ACID"};
static const uint8_t ORDER[S_N] = {S_SAX, S_BRASS, S_STRINGS, S_PANFLUTE, S_VOICE, S_ORGAN, S_PIANO, S_TOYPIANO, S_PLUCK, S_BELL, S_GROWLER, S_ACID, S_SINE, S_SQUARE, S_SAW, S_CHIP};    /* as ALGORITHM turns */
static const char *const FX_NAME[FX_N] = {"NO EFFECT", "DELAY", "TAPE DELAY", "LO-FI REVERB", "REVERB", "GRAINS", "OVERDRIVE", "BACKWARDS", "TREMOLO", "CHORUS", "RESONATOR", "CASSETTE", "GALAXY", "FUZZ"};

static const uint8_t FX_ORDER[FX_N] = {FX_NONE, FX_DELAY, FX_TAPE, FX_REVERB, FX_GALAXY, FX_BACK, FX_LOFI, FX_CHORUS, FX_TREM, FX_DRIVE, FX_FUZZ, FX_CASS, FX_GRAIN, FX_RESO};     /* as K1 turns: echoes, reverbs, movement, dirt, the odd ones */

/* the settings' names, and where they start (0 .. 100); no name: it has only one */
static const struct { const char *n[2]; uint8_t v[2]; } VSET[S_N] = {
    {{"BREATH", "GROWL"}, {50, 0}}, {{"BOW", "VIBRATO"}, {75, 50}}, {{"BREATH", "OVERBLOW"}, {50, 0}}, {{"VOWEL", "SIZE"}, {0, 50}},
    {{"TOUCH", "RING"}, {55, 55}}, {{"BITS", "RATE"}, {42, 70}}, {{"SPREAD", "SYNC"}, {65, 0}},
    {{"BLOW", "MUTE"}, {60, 0}}, {{"DRAWBARS", "ROTOR"}, {50, 60}}, {{"METAL", "RING"}, {60, 60}}, {{"FOLD", "FM"}, {0, 0}}, {{"WIDTH", "SUB"}, {0, 0}},
    {{"HAMMER", "RING"}, {50, 50}}, {{"HAMMER", "BATTERY"}, {50, 100}}, {{"BITE", "MOUTH"}, {45, 45}}, {{"SHAPE", "ACCENT"}, {0, 60}}};
#define T4(bpm) (166 + 164 - (bpm))      /* a time: a quarter at so many beats a minute, an eighth */
#define T8(bpm) (83 + 164 - (bpm))
#define SPEED(t) (TOY_TIMES - 1 - (t))
static const struct { const char *n[2]; uint8_t v[2]; } FSET[FX_N] = {
    {{"", ""}, {0, 0}}, {{"TIME", "REPEATS"}, {T4(164), 50}}, {{"TIME", "WOBBLE"}, {T4(150), 50}}, {{"CRUNCH", "SIZE"}, {50, 50}},
    {{"SIZE", "TONE"}, {50, 50}}, {{"SIZE", "PITCH"}, {50, 50}}, {{"TONE", "GAIN"}, {50, 50}}, {{"LENGTH", "SPACE"}, {90, 50}},
    {{"SPEED", "SHAPE"}, {SPEED(T8(150)), 30}}, {{"SPEED", "DEPTH"}, {50, 40}}, {{"RING", "TONE"}, {60, 50}}, {{"WOBBLE", "SPEAKER"}, {45, 35}}, {{"SIZE", "LENGTH"}, {60, 50}}, {{"FILTER", "GAIN"}, {30, 60}}};
static int is_time(int32_t fx, int32_t k) { return !k && (fx == FX_DELAY || fx == FX_TAPE || fx == FX_TREM); }
/* a setting as a time: a tremolo's SPEED runs the other way */
static int32_t time_of(const place_t *p) { return p->fx == FX_TREM ? SPEED(p->p[0]) : p->p[0]; }

/* -------------------------------------------------------------- the tempo --- */
/* A time is FREE, or (SYNCED) a note of the tempo: the one set or tapped, or with MIDI SYNC the clock's (AUTO: while one runs; YES: from the first one on). Which note comes from the same setting: up to
 * `most` it is this one, and turning the knob goes from `at` to `at` */
static const struct { float beats; const char *n, *kind; uint8_t most, at; } DIV[] = {
    {0.25f, "1/16", "NOTE", 76, 44}, {1.0f / 3.0f, "1/8", "TRIPLET", 82, 79}, {0.5f, "1/8", "NOTE", 159, 127},
    {2.0f / 3.0f, "1/4", "TRIPLET", 162, 161}, {0.75f, "1/8", "DOTTED", 165, 164}, {1.0f, "1/4", "NOTE", 248, 210}};
#define NDIV ((int32_t)(sizeof DIV / sizeof DIV[0]))
#define TICKS 48                         /* the tempo is taken over the last two beats */
static uint8_t clk_new;                  /* the tempo changed: apply it */
static struct { uint32_t at[TICKS + 1], n, last_ms, beat_ms; float beat; int port; uint8_t first; } clk;  /* beat: its length in samples; 0: none heard yet */
static uint32_t midi_when(void)          /* the message just read came in then, in 24 MHz ticks */
{
#ifdef PLAT_HOST
    return plat_ms() * 24000u;           /* (the simulator's own time) */
#else
    return plat_midi_in_t24();
#endif
}
static void beat_now(uint32_t kind) { ctl.beat = ((ctl.beat >> 2) + 1u) << 2 | kind; }
static int synced(void) { return set.sync && clk.beat > 0; }
static int clock_live(void) { return clk.beat > 0 && plat_ms() - clk.last_ms < 1000u; }
static int32_t clock_bpm(void) { return (int32_t)(TOY_SR * 60.0f / clk.beat + 0.5f); }
#ifdef TADPOLE_PAGE
#define BEAT_SR 44100.0f                 /* (the editor plays and exports at this: its beats are as long as they say) */
#else
#define BEAT_SR TOY_SR
#endif
static float beat_len(void) { return synced() ? clk.beat : BEAT_SR * 60.0f / (float)set.tempo; }      /* samples */
static int32_t tempo_now(void) { return synced() ? clock_bpm() : set.tempo; }
static int on_beat(void)                 /* the first tenth of a second of each beat, as the engine counts them (what plays, plays on it) */
{
    toy_status_t s;
    toy_status(&s);
    return (!synced() || clock_live()) && s.beat * beat_len() < 0.1f * TOY_SR;
}
static int clock_other(int port) { return port != clk.port && clk.last_ms && plat_ms() - clk.last_ms < 1000u; }    /* one is followed at a time: the first */
static void clock_tick(int port)
{
    const uint32_t now = midi_when();
    uint32_t k;
    if (clock_other(port)) return;
    if (port != clk.port) { clk.port = port; clk.n = 0; }
    if (clk.n && now - clk.at[(clk.n - 1u) % (TICKS + 1u)] > 24000u * 150u) clk.n = 0;      /* (it had stopped: count afresh) */
    clk.at[clk.n % (TICKS + 1u)] = now;
    clk.last_ms = plat_ms();
    if (clk.n % 24u == 0) { clk.beat_ms = clk.last_ms; if (set.sync) beat_now(clk.first ? BEAT_FIRST : clk.n ? BEAT_NEAR : BEAT_HERE); clk.first = 0; }
    clk.n++;
    if (clk.n >= 13u) {                  /* half a beat is enough to begin with; then as far back as it remembers */
        const uint32_t m = clk.n - 1u;
        float beat;
        k = m < TICKS ? m : TICKS;
        beat = (float)(now - clk.at[(m - k) % (TICKS + 1u)]) * (24.0f * TOY_SR / 24e6f) / (float)k;
        /* 30 .. 300 BPM; and a hair's change is only the cable's: left alone, so that nothing wavers */
        if (beat > TOY_SR * 0.2f && beat < TOY_SR * 2.0f && fm_fabsf(beat - clk.beat) > 0.004f * clk.beat) { clk.beat = beat; clk_new = 1; }
    }
}
/* which note a time is; the longest that fits the effect's memory where the tempo is slow */
static int32_t div_of(int32_t t)
{
    int32_t k = 0;
    while (k < NDIV - 1 && t > DIV[k].most) k++;
    while (k > 0 && DIV[k].beats * beat_len() > 32290.0f) k--;
    return k;
}
static int is_free(int32_t k) { return set.loose >> k & 1; }                     /* the effect in place k */
static float time_samples(int32_t k)
{
    const int32_t t = time_of(&set.pl[k]);
    return is_free(k) ? toy_time(t) : DIV[div_of(t)].beats * beat_len();
}
static uint32_t timed(const place_t *pl) { uint32_t k, m = 0; for (k = 0; k < TOY_FX; k++) if (is_time(pl[k].fx, 0)) m |= 1u << k; return m; }
/* the LFOs. SYNCED: a turn is so many beats, slow to fast; FREE: 0.05 .. 20 Hz */
static const struct { float beats; const char *n, *kind; } TURN[] = {
    {16, "4 BARS", ""}, {8, "2 BARS", ""}, {4, "1 BAR", ""}, {2, "1/2", ""}, {1, "1/4", ""}, {0.75f, "1/8", "DOTTED"},
    {2.0f / 3.0f, "1/4", "TRIPLET"}, {0.5f, "1/8", ""}, {1.0f / 3.0f, "1/8", "TRIPLET"}, {0.25f, "1/16", ""}};
#define NTURN ((int32_t)(sizeof TURN / sizeof TURN[0]))
static const char *const WAVE_N[W_N] = {"SINE", "TRIANGLE", "UP", "DOWN", "SQUARE", "RANDOM", "HUMAN", "DRIFT"};
static float free_hz(int32_t r) { return 0.05f * fm_exp2f((float)r * 0.0864386f); }
static float turn_hz(const mover_t *m) { return m->wave & LFO_FREE ? free_hz(m->rate) : TOY_SR / (TURN[m->rate].beats * beat_len()); }
/* the slicer: how long a step is */
static const struct { float beats; const char *n; } STEP[] = {{0.5f, "1/8"}, {1.0f / 3.0f, "1/8 TRIPLET"}, {0.25f, "1/16"}, {1.0f / 6.0f, "1/16 TRIPLET"}, {0.125f, "1/32"}};
#define NSTEP ((int32_t)(sizeof STEP / sizeof STEP[0]))
/* the arp's */
static const struct { float beats; const char *n; } ARPS[] = {{1, "1/4"}, {0.5f, "1/8"}, {1.0f / 3.0f, "1/8 TRIPLET"}, {0.25f, "1/16"}, {1.0f / 6.0f, "1/16 TRIPLET"}, {0.125f, "1/32"}};
#define NARPS ((int32_t)(sizeof ARPS / sizeof ARPS[0]))
static const char *const ARP_NAME[ARP_N] = {"OFF", "UP", "DOWN", "UP AND DOWN", "PEDAL", "RANDOM", "INSIDE OUT", "TWICE", "ROLL"};
static const char *const CHORD_TXT[CHORD_N] = {"SCALE", "OCTAVE", "FIFTH", "MAJOR", "MINOR", "DOM 7", "DREAMY", "MAJOR 7", "MINOR 7", "DOM 9", "MAJOR 9", "MINOR 9", "SUS 4", "DIM"};
/* as PATTERN and CHORD turn */
static const uint8_t ARP_ORDER[ARP_N - 1] = {ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_INSIDE, ARP_PEDAL, ARP_TWICE, ARP_ROLL, ARP_RANDOM};
static const uint8_t CHORD_ORDER[CHORD_N] = {CHORD_SCALE, CHORD_OCTAVE, CHORD_FIFTH, CHORD_MAJOR, CHORD_MINOR, CHORD_SUS4, CHORD_DIM, CHORD_DOM7, CHORD_MAJ7, CHORD_MIN7, CHORD_DOM9, CHORD_MAJ9, CHORD_MIN9, CHORD_DREAMY};
/* both in one byte: the pattern's lower 3 bits, the chord's 4, the pattern's 4th */
#define ARP_WORD(way, chord) (((way) & 7) | (chord) << 3 | ((way) >> 3) << 7)
static int32_t arp_way(const more_t *q) { return (q->arp & 7) | (q->arp >> 7) << 3; }
static int32_t arp_chord(const more_t *q) { return q->arp >> 3 & 15; }
static int32_t place_in(const uint8_t *order, int32_t n, int32_t now) { int32_t i = 0; while (i < n - 1 && order[i] != now) i++; return i; }
static int32_t next_in(const uint8_t *order, int32_t n, int32_t now, int32_t up)        /* the one after it, or before; around */
{
    return order[(place_in(order, n, now) + up + n) % n];
}
static const char *const KEY_N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
/* an envelope's time, in ms: short ones finely, and up to 2 s (the time to two thirds of the way) */
static float env_ms(int32_t v) { const float x = (float)v * 0.01f; return 2000.0f * x * x * x; }
/* the buttons that wait: how they glow; and after how long alone the display goes dark */
static const char *const LIGHT_N[] = {"OFF", "LOW", "MEDIUM", "HIGH", "MAX"};
#define NLIGHT ((int32_t)(sizeof LIGHT_N / sizeof LIGHT_N[0]))
static const struct { uint8_t min; const char *n; } DARK[] = {{0, "NEVER"}, {1, "1 MIN"}, {5, "5 MIN"}, {15, "15 MIN"}, {30, "30 MIN"}};
#define NDARK ((int32_t)(sizeof DARK / sizeof DARK[0]))
/* is there anything for it to move? (an effect may have gone, an instrument have one setting) */
static int moves(int32_t to)
{
    return to == T_NONE ? 0 : to == T_V2 ? VSET[set.sound].n[1][0] != 0 : to >= T_SEQ ? (set.more.on & ON_SEQ) != 0 : to >= T_FX ? set.pl[(to - T_FX) / 3].fx != FX_NONE : 1;
}
/* what K3 (k 2) or K4 (k 3) turns on the main screen: 0 the filter, or an effect's setting (T_*). One whose effect is gone: the filter again */
static int32_t knob_to(int32_t k) { const int32_t to = set.seq.knobs >> 4 * (k - 2) & 15; return to && moves(to) ? to : 0; }
static void knob_set(int32_t k, int32_t to) { set.seq.knobs = (uint8_t)((set.seq.knobs & 15 << 4 * (3 - k)) | to << 4 * (k - 2)); }
static void mover_free(mover_t *m)       /* FREE, or SYNCED again: as near as can be to the speed it had */
{
    const float want = turn_hz(m);
    float d, bd = 1e9f;
    int32_t k, best = 0;
    m->wave ^= LFO_FREE;
    for (k = 0; k < (m->wave & LFO_FREE ? 101 : NTURN); k++) {
        mover_t q = *m;
        q.rate = (uint8_t)k;
        if ((d = fm_fabsf(fm_log2f(turn_hz(&q) / want))) < bd) { bd = d; best = k; }
    }
    m->rate = (uint8_t)best;
}
static int follows(void)                 /* does an effect, or an LFO, follow the tempo */
{
    int32_t k, n = (timed(set.pl) & ~(uint32_t)set.loose) != 0 && (set.more.on & ON_FX);
    n |= (set.more.on & (ON_SEQ | ON_ARP)) != 0;
    if (set.more.on & ON_LFO) for (k = 0; k < TOY_LFO; k++) n |= moves(set.lfo[k].to) && set.lfo[k].depth && !(set.lfo[k].wave & LFO_FREE) && set.lfo[k].wave != W_HUMAN;
    return n;
}
/* the effect in hand: FREE, or SYNCED again; as near as can be to the time it had */
static void free_turn(void)
{
    place_t *p = &set.pl[set.sel];
    const int32_t k = set.sel, to_free = !is_free(k);
    const float want = time_samples(k);
    float d, bd = 1e9f;
    int32_t t, best = 0;
    if (to_free) { for (t = 0; t < TOY_TIMES; t++) if ((d = fm_fabsf(toy_time(t) - want)) < bd) { bd = d; best = t; } }
    else for (t = 0; t < NDIV; t++) if ((d = fm_fabsf(DIV[t].beats * beat_len() - want)) < bd) { bd = d; best = DIV[t].at; }
    p->p[0] = (uint8_t)(p->fx == FX_TREM ? SPEED(best) : best);
    set.loose ^= 1 << k;
}
static void voice_first(int32_t k) { set.v[k][0] = VSET[k].v[0]; set.v[k][1] = VSET[k].v[1]; }

#include "presets.h"
/* off, but ready: a quarter, half a bar */
static void lfo_first(mover_t *m) { m[0].to = m[1].to = T_NONE; m[0].depth = m[1].depth = 50; m[0].rate = 4; m[1].rate = 2; m[0].wave = m[1].wave = W_SINE; }
static void seq_first(slicer_t *q) { memset(q, 0, sizeof *q); q->lo = q->hi = 0x55; q->amount = 100; q->edge = 80; q->rate = 2; q->len = 16; }      /* off; x.x.x.x. in sixteenths */
static void more_first(more_t *q)        /* the voice's own envelope; no arp; MAJOR on C, off */
{
    memset(q, 0, sizeof *q);
    q->env[1] = 40; q->env[2] = 100; q->fen[1] = 40;
    q->arp = ARP_UP; q->rate = 3; q->oct = 1; q->gate = 60;
    q->scale = 1; q->pull = 100;
    q->mix = 100; q->on = ON_FX | ON_LFO | ON_ENV | ON_FEN;
}
static void all_first(void) { set.light = 2; set.dark = 0; set.swing = 0; set.tune = 50; set.trans = 12; set.hvol = 100; set.hoct = 2; }
static uint8_t put_new;                  /* another preset was put: it plays, whatever there is room for (ways.c ways_fit) */
static void preset_get(preset_t *p)      /* what plays now, as a preset */
{
    uint32_t k;
    memset(p, 0, sizeof *p);
    p->sound = (uint8_t)set.sound; p->octave = (uint8_t)(set.octave + 2);
    p->v[0] = set.v[set.sound][0]; p->v[1] = set.v[set.sound][1];
    for (k = 0; k < TOY_FX; k++) p->fx[k] = set.pl[k];
    p->cut = (uint8_t)set.cut; p->reso = (uint8_t)set.reso; p->loose = (uint8_t)set.loose;
    for (k = 0; k < TOY_LFO; k++) p->lfo[k] = set.lfo[k];
    p->seq = set.seq; p->more = set.more;
    for (k = 0; k < 3u; k++) p->chord[k] = (uint8_t)(set.chord >> (8 * k));
}
static void preset_put(const preset_t *p)
{
    uint32_t k;
    set.sound = p->sound; set.octave = (int32_t)p->octave - 2;
    set.v[p->sound][0] = p->v[0]; set.v[p->sound][1] = p->v[1];
    for (k = 0; k < TOY_FX; k++) set.pl[k] = p->fx[k];
    set.cut = p->cut; set.reso = p->reso; set.loose = p->loose;
    for (k = 0; k < TOY_LFO; k++) set.lfo[k] = p->lfo[k];
    set.seq = p->seq; set.more = p->more;
    set.chord = p->chord[0] | (uint32_t)p->chord[1] << 8 | (uint32_t)p->chord[2] << 16;
    set.sel = 0;
    put_new = 1;
}
static int chord_ok(uint32_t c) { uint32_t k; for (k = 0; k < 4u; k++) if ((c >> (5 * k) & 31u) > NKEYS) return 0; return !(c >> 20); }
static int place_ok(const place_t *p) { return p->fx < FX_N && p->amount <= 100 && p->p[0] <= (is_time(p->fx, 0) ? TOY_TIMES - 1 : 100) && p->p[1] <= 100; }
static int mover_ok(const mover_t *m) { return m->to < T_N && m->depth <= 100 && !(m->wave & 0xF0u) && (m->wave & 7u) < W_N && m->rate <= (m->wave & LFO_FREE ? 100 : NTURN - 1); }
static int knob_ok(int32_t to) { return !to || (to >= T_FX && to < T_SEQ); }
static int seq_ok(const slicer_t *q) { return knob_ok(q->knobs & 15) && knob_ok(q->knobs >> 4) && q->amount <= 100 && q->edge <= 100 && q->rate < NSTEP && q->len >= 1 && q->len <= 16 && q->after <= 1; }
static int more_ok(const more_t *q)
{
    int32_t k;
    for (k = 0; k < 4; k++) if (q->env[k] > 100 || q->fen[k] > 100) return 0;
    return arp_way(q) >= ARP_UP && arp_way(q) < ARP_N && arp_chord(q) < CHORD_N && !(q->on & 64) && q->rate < NARPS && q->oct >= 1 && q->oct <= 3 && q->gate >= 10 && q->gate <= 100 && q->scale < NSCALE && q->root < 12 && q->pull <= 100;
}
static int preset_ok(const preset_t *p)
{
    uint32_t k;
    if (p->sound >= S_N || p->octave > 4 || p->v[0] > 100 || p->v[1] > 100 || p->cut > 100 || p->reso > 100 || p->loose > 7) return 0;
    for (k = 0; k < TOY_FX; k++) if (!place_ok(&p->fx[k])) return 0;
    for (k = 0; k < TOY_LFO; k++) if (!mover_ok(&p->lfo[k])) return 0;
    if (!seq_ok(&p->seq) || !more_ok(&p->more)) return 0;
    return chord_ok(p->chord[0] | (uint32_t)p->chord[1] << 8 | (uint32_t)p->chord[2] << 16);
}
/* one that is not all right: what is wrong with it is put as it starts, a part at a time (its instrument and octave, the effect, the LFO, the slicer, the rest); all
 * else in it stays */
static void preset_mend(preset_t *p)
{
    uint32_t k;
    if (p->sound >= S_N) p->sound = S_SINE;
    if (p->octave > 4) p->octave = 2;
    for (k = 0; k < 2u; k++) if (p->v[k] > 100) p->v[k] = VSET[p->sound].v[k];
    if (p->cut > 100) p->cut = 100;
    if (p->reso > 100) p->reso = 0;
    p->loose &= 7;
    for (k = 0; k < TOY_FX; k++) if (!place_ok(&p->fx[k])) memset(&p->fx[k], 0, sizeof p->fx[k]);
    {
        mover_t m[TOY_LFO];
        lfo_first(m);
        for (k = 0; k < TOY_LFO; k++) if (!mover_ok(&p->lfo[k])) p->lfo[k] = m[k];
    }
    if (!seq_ok(&p->seq)) seq_first(&p->seq);
    if (!more_ok(&p->more)) more_first(&p->more);
    if (!chord_ok(p->chord[0] | (uint32_t)p->chord[1] << 8 | (uint32_t)p->chord[2] << 16)) for (k = 0; k < 3u; k++) p->chord[k] = (uint8_t)(CHORD0 >> (8 * k));
}
static int plays_ok(void)                /* what plays now */
{
    int32_t k;
    if (set.sound < 0 || set.sound >= S_N || set.octave < -2 || set.octave > 2 || set.cut < 0 || set.cut > 100 || set.reso < 0 || set.reso > 100) return 0;
    if ((set.loose & ~7) || set.sel < 0 || set.sel >= TOY_FX || !chord_ok(set.chord)) return 0;
    for (k = 0; k < TOY_FX; k++) if (!place_ok(&set.pl[k])) return 0;
    for (k = 0; k < TOY_LFO; k++) if (!mover_ok(&set.lfo[k])) return 0;
    return seq_ok(&set.seq) && more_ok(&set.more);
}
static uint8_t mended;                   /* settings_ok put a preset right: it is not as it is kept */
static int differs(void)                 /* from the preset as saved */
{
    preset_t p;
    uint32_t i;
    preset_get(&p);
    for (i = 0; i < sizeof p; i++) if (((const uint8_t *)&p)[i] != ((const uint8_t *)&set.pre[set.preset])[i]) return 1;
    return 0;
}

#include "ways.c"
static void filter_env(const more_t *q, float *a, float *d, float *s, float *by)
{
    *a = env_ms(q->fen[0]); *d = env_ms(q->fen[1]); *s = q->fen[2] * 0.01f; *by = q->on & ON_FEN ? q->fen[3] * 0.01f : 0;
}
static void apply(void)
{
    preset_t p;                          /* (yours, or LONG's: its notes are in their octave already) */
    (void)you_are(&p);
    ctl.sound = p.sound; ctl.octave = lng_now ? 0 : set.octave;
    ctl.v1 = p.v[0] * 0.01f; ctl.v2 = p.v[1] * 0.01f;
    ctl.beat_len = beat_len();
    ctl.swing = set.swing * 0.005f; ctl.tune = (float)(set.trans - 12) + (float)(set.tune - 50) * 0.01f;
    ctl.held_level = set.hvol * set.hvol * 0.0001f; ctl.held_up = 12.0f * (float)(set.hoct - 2);
    {
        const float on = p.more.on & ON_ENV ? 1 : 0;
        ctl.env_a = on * env_ms(p.more.env[0]); ctl.env_d = env_ms(p.more.env[1]); ctl.env_s = on * (1 - p.more.env[2] * 0.01f); ctl.env_r = on * env_ms(p.more.env[3]);
        filter_env(&p.more, &ctl.fen_a, &ctl.fen_d, &ctl.fen_s, &ctl.fen_by);
    }
    ways_out();
    ctl.cut = p.cut * 0.01f; ctl.reso = p.reso * 0.01f;
    out_now = (uint32_t)set.out;
    __asm__ volatile("" ::: "memory");
    *(volatile uint32_t *)&ctl.split = split && !lng_now;    /* (LONG is one of the others) */
    *(volatile uint32_t *)&ctl.take_on = lng_now;
}
static void changed(void) { ways_fit(); apply(); dirty_at = plat_ms() | 1u; }
static int32_t locked(void) { return NPRE - set.fewer; }     /* so many built-in presets there are, the first ones; those after them are yours */
/* are they some of that version, and all right? One damaged preset does not cost the others: it is mended */
static int settings_ok(void)
{
    uint32_t i;
    if (set.magic != SET_MAGIC || set.kind != KIND) return 0;
    if ((uint32_t)set.out >= OUT_N || !THEME_OK(set.theme) || (set.lsel & ~1)) return 0;
    if (set.npre < 1 || set.npre > NMAX || set.preset < 0 || set.preset >= set.npre) return 0;
    if (set.fewer > NPRE || set.npre < NPRE - set.fewer) return 0;
    if (set.sync < SYNC_NO || set.sync > SYNC_YES || set.tempo < TEMPO_MIN || set.tempo > TEMPO_MAX) return 0;
    if (set.light >= NLIGHT || set.dark >= NDARK || set.swing > 100 || set.tune > 100 || set.trans > 24 || set.hvol > 100 || set.hoct > 4) return 0;
    for (i = 0; i < (uint32_t)set.npre; i++) if (!preset_ok(&set.pre[i])) { preset_mend(&set.pre[i]); mended = 1; }
    for (i = 0; i < sizeof set.v; i++) if ((&set.v[0][0])[i] > 100) { (&set.v[0][0])[i] = 50; mended = 1; }
    if (!plays_ok()) { preset_put(&set.pre[set.preset]); mended = 1; }          /* (what plays, too: the preset as it was saved) */
    return 1;
}
