/* SPDX-License-Identifier: GPL-3.0-only */
/* TADPOLE's engine: portable C. The main loop writes toy_ctl_t, the audio interrupt runs toy_process and writes
 * toy_status_t. Every field is one aligned word, so neither side needs a lock. */
#pragma once
#include <stdint.h>
#define TOY_SR 44117.647f
#define AU_SR TOY_SR                     /* (dsp_util.h's name for it) */
#define TOY_FX 3                         /* effects at once, one after another */
#define TOY_ROOM 9                       /* their memory, in ninths: how many an effect needs, toy_room */
#define TOY_NINTH 16416                  /* samples */
#define TOY_MEM (TOY_ROOM / 3 * TOY_NINTH)           /* a third of it: the largest effect */
#define TOY_EV 16
#define TOY_LFO 2
/* what an LFO can move: nothing; the voice's two settings; the filter's; then each unit's three; the slicer's AMOUNT and EDGE */
enum { T_NONE, T_V1, T_V2, T_CUT, T_RESO, T_FX, T_SEQ = T_FX + 3 * TOY_FX, T_N = T_SEQ + 2 };
enum { W_SINE, W_TRI, W_UP, W_DOWN, W_SQUARE, W_RANDOM, W_HUMAN, W_DRIFT, W_N };      /* HUMAN: another value for each note; DRIFT: it wanders */
/* a beat was heard: near one now (a clock's, a little at a time); on one now (a tap); the first of all (Start) */
enum { BEAT_NEAR, BEAT_HERE, BEAT_FIRST };
/* four clicks, a beat apart: none (any more); now the first; the first on the next beat; on the last four beats before count_at */
enum { COUNT_NONE, COUNT_NOW, COUNT_BEAT, COUNT_TILL };
enum { ARP_OFF, ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_PEDAL, ARP_RANDOM, ARP_INSIDE, ARP_TWICE, ARP_ROLL, ARP_N };      /* (presets keep these numbers, and the chords': new ones at the end, up to 16 of each) */
enum { CHORD_SCALE, CHORD_OCTAVE, CHORD_FIFTH, CHORD_MAJOR, CHORD_MINOR, CHORD_DOM7, CHORD_DREAMY,
       CHORD_MAJ7, CHORD_MIN7, CHORD_DOM9, CHORD_MAJ9, CHORD_MIN9, CHORD_SUS4, CHORD_DIM, CHORD_N };      /* what the arp plays on one note; SCALE: a third and a fifth of the scale */
/* a loop, step by step, one note after another in each of its lanes: 0 a rest, 1 the note goes on, else a note begins; and the knobs that were turned meanwhile (MOVE_*):
 * 0 .. 100 from that step on, NO_MOVE: as it was */
#define TOY_LOOPS 2
#define TOY_TRACKS (TOY_LOOPS + 2)      /* what the mixer has: you, the loops, the drums */
#define TOY_STEPS 64
#define TOY_LANES 6                      /* notes at once, both loops' together: the first takes them from the first on, the second from the last on, as many as each needs */
#define TOY_CLOCK 512                    /* sixteenths, and all that goes round is where it was: 64 steps at an eighth of the speed */
#define NO_MOVE 255
enum { MOVE_V1, MOVE_V2, MOVE_CUT, MOVE_RESO, MOVE_N };
/* late: how far into its step a note begins, in 256ths. stop: how far into its last step it ends; 0 just before the next one, TO_NEXT: it sounds until then */
#define TO_NEXT 255
/* above a note in cell, ACID only: its accent is the other way round than its step says (CELL_TURNED); one that is slid to has none by itself */
#define CELL_TURNED 0x80u
typedef struct { uint8_t cell[TOY_STEPS], late[TOY_STEPS], stop[TOY_STEPS]; } lane_t;
typedef struct { uint8_t len, moved, gone, n, move[MOVE_N][TOY_STEPS]; } loop_t;                     /* n: how many lanes it has; len: 16, 32 or 64 steps; moved: which knobs, a bit each; gone: emptied, nothing of it is to be heard */
/* the Otamatone's own pitch, slides and all, beside a loop's notes: one line for each loop, four points a step. In each: the pitch in 32nds of a semitone; above that
 * whether a note is played anew there (LINE_ANEW; not: it goes on from the one before); and in the upper three bits which lane's note it is, + 1; 0: nobody's */
#define TOY_LINE (4 * TOY_STEPS)
#define LINE_ANEW 0x1000u
#define LINE_OF(k) ((uint32_t)((k) + 1) << 13)
static inline int32_t line_whose(uint32_t v) { return (int32_t)(v >> 13) - 1; }
static inline float line_note(uint32_t v) { return (float)(v & 0xFFFu) * (1 / 32.0f); }
static inline int32_t toy_lane(int32_t loop, int32_t k) { return loop ? TOY_LANES - 1 - k : k; }      /* where its lane k is */
static inline int32_t toy_steps(const loop_t *p) { return p->len == 16 || p->len == 32 ? p->len : TOY_STEPS; }
typedef struct { float v1, v2, cut, reso, env_a, env_d, env_s, env_r; int32_t sound; float fen_a, fen_d, fen_s, fen_by; } heard_t;      /* the sound a loop was played in (as in toy_ctl_t) */
typedef struct { int32_t to, wave; float depth, beats, hz; } lfo_t;              /* depth 0 .. 1; beats: a turn's length, or 0: hz turns a second */
enum { S_SAX, S_STRINGS, S_PANFLUTE, S_VOICE, S_PLUCK, S_CHIP, S_SAW, S_BRASS, S_ORGAN, S_BELL, S_SINE, S_SQUARE, S_PIANO, S_TOYPIANO, S_GROWLER, S_ACID, S_N };   /* (presets keep these numbers: new ones at the end) */
enum { FX_NONE, FX_DELAY, FX_TAPE, FX_LOFI, FX_REVERB, FX_GRAIN, FX_DRIVE, FX_BACK, FX_TREM, FX_CHORUS, FX_RESO, FX_CASS, FX_GALAXY, FX_FUZZ, FX_N };   /* (and these) */
#define FX_ROOM FX_N                    /* the mixer's reverb, in no preset */
/* the way the sound goes: three places, 6 bits each from the first: which effect (4), and in which of the three units it
 * lives (2). A unit keeps its echoes when it moves. One word, so the audio never sees half a change */
#define TOY_PLACE(k, fx, unit) (((uint32_t)(fx) | (uint32_t)(unit) << 4) << (6 * (k)))
/* and above those, 4 bits each: which ninth of the memory a unit's begins at, counted on from 3 * unit (so 0: each has a third) */
#define TOY_AT(unit, ninth) ((uint32_t)(((ninth) + TOY_ROOM - 3 * (unit)) % TOY_ROOM) << (18 + 4 * (unit)))
static inline int32_t toy_room(int32_t fx)                   /* how many ninths an effect needs */
{
    static const uint8_t N[FX_N + 1] = {[FX_DELAY] = 2, [FX_TAPE] = 2, [FX_LOFI] = 3, [FX_REVERB] = 1, [FX_GRAIN] = 2, [FX_BACK] = 3, [FX_CHORUS] = 1, [FX_RESO] = 1, [FX_CASS] = 1, [FX_GALAXY] = 3, [FX_ROOM] = 1};
    return fx > 0 && fx <= FX_ROOM ? N[fx] : 0;
}
/* MY BEAT: a beat of your own (the drum machine). Four bars of 16 steps for each of the six drums, 2 bits a step, the first the lowest: how hard (0 not at all, o, x, X as in
 * drums.c); how many hits it is split into, 1 .. 4, less one; which way those go (SHAPE_*); how often it comes (CHANCE_*). And a byte a step: when it does (WHEN_*), 3 bits, and in
 * the upper 5 how far it is moved, -15 .. 15 sixteenths of a step (own_nudge). A roll (own_roll): 2 .. 4 hits in the step, or 3 or 4 SLOW ones, over two steps. (v0.0.25's ended after slow: all that came since is 0 there) */
#define TOY_DRUMS 6
enum { SHAPE_EVEN, SHAPE_RISING, SHAPE_FALLING, SHAPE_N };
enum { CHANCE_ALL, CHANCE_75, CHANCE_50, CHANCE_25, CHANCE_N };
enum { WHEN_ALL, WHEN_FIRST, WHEN_1OF2, WHEN_2OF2, WHEN_1OF4, WHEN_2OF4, WHEN_3OF4, WHEN_4OF4, WHEN_N };         /* the first round after PLAY only; or one of two, of four. A round: the drum's four bars, or the length of its own */
#define OWN_NUDGE 15
#define OWN_VOL 80                       /* as loud as in the beat its sound is from */
#define OWN_TUNE 12                      /* and as high: semitones, 0 .. 24 */
typedef struct {
    uint8_t hit[TOY_DRUMS][TOY_STEPS / 4], hits[TOY_DRUMS][TOY_STEPS / 4], shape[TOY_DRUMS][TOY_STEPS / 4];
    uint8_t sound[TOY_DRUMS];            /* the beat (DRUM_*) each drum's sound is from */
    uint8_t vol[TOY_DRUMS], tune[TOY_DRUMS];
    uint8_t len[TOY_DRUMS];              /* 0: four bars, as the beat; else so many steps, 1 .. 16, round and round, of the bar in the three bits above (<< 5) */
    uint8_t was;                         /* (v0.0.25's HUMANIZE; not used) */
    uint8_t from, on, slow;              /* the beat it was made from; there is one; its rolls are as own_roll has them (0: v0.0.27's or before, toy_own_new) */
    uint8_t chance[TOY_DRUMS][TOY_STEPS / 4], fine[TOY_DRUMS][TOY_STEPS];
} own_t;
#define OWN_0125 316                     /* so long it was in v0.0.25 */
static inline int32_t own_get(const uint8_t *q, int32_t i) { return q[i >> 2] >> (2 * (i & 3)) & 3; }
static inline void own_set(uint8_t *q, int32_t i, int32_t v) { q[i >> 2] = (uint8_t)((q[i >> 2] & ~(3 << (2 * (i & 3)))) | v << (2 * (i & 3))); }
static inline int32_t own_when(const own_t *o, int32_t j, int32_t i) { return o->fine[j][i] & 7; }
/* the nudge: the upper four bits as they are (as to v0.0.27: -7 .. 7), and 8 further the same way with the bit below them */
static inline int32_t own_nudge(const own_t *o, int32_t j, int32_t i) { const int32_t f = o->fine[j][i], q = (int8_t)f >> 4; return f & 8 ? q < 0 ? q - 8 : q + 8 : q; }
static inline void own_fine(own_t *o, int32_t j, int32_t i, int32_t when, int32_t nudge)
{
    const int32_t far = nudge > 7 || nudge < -8;
    o->fine[j][i] = (uint8_t)(when | far << 3 | ((far ? nudge > 0 ? nudge - 8 : nudge + 8 : nudge) & 15) << 4);
}
/* how a step is split up: hits 1 .. 4, which way they go (SHAPE_*). Returns 1: SLOW, over two steps (3 or 4 of them). In the 16 values the two times 2 bits have:
 * fast ones as they are, one hit at 0; slow ones where a shape stands that means nothing there */
static inline int32_t own_roll(const own_t *o, int32_t j, int32_t i, int32_t *hits, int32_t *shape)
{
    const int32_t h = own_get(o->hits[j], i), s = own_get(o->shape[j], i);
    *hits = h + 1; *shape = h ? s : 0;
    if (!o->slow || (h ? s < 3 : !s)) { if (*shape > 2) *shape = 0; return 0; }
    *hits = h ? 4 : 3; *shape = (h ? h : s) - 1;
    return 1;
}
static inline void own_roll_set(own_t *o, int32_t j, int32_t i, int32_t hits, int32_t shape, int32_t slow)
{
    own_set(o->hits[j], i, slow ? hits > 3 ? 1 + shape : 0 : hits - 1);
    own_set(o->shape[j], i, slow ? hits > 3 ? 3 : 1 + shape : hits > 1 ? shape : 0);
}
static inline int32_t own_step(const own_t *o, int32_t j, int32_t n) { const int32_t l = o->len[j] & 31; return l ? 16 * (o->len[j] >> 5) + n % l : n % TOY_STEPS; }     /* the step drum j is at, n sixteenths after PLAY */
int toy_own_ok(const own_t *o);
void toy_own_new(own_t *o);              /* one from v0.0.27 or before: its rolls as own_roll has them */
void toy_own_from(own_t *o, int32_t drums);                  /* a copy of that beat; DRUM_OFF: an empty one */
/* what a sound is played with: the arp and the scale, the slicer, the LFOs, the effects. You have one, and each loop */
#define TOY_WAY \
    uint32_t route; \
    float amount[TOY_FX];                /* each unit's: how much, 0 .. 1 */ \
    float mix;                           /* of all of them, 0 .. 1, whatever the LFOs add to the amounts; 0: dry */ \
    float p1[TOY_FX], p2[TOY_FX];        /* and its effect's own two settings (fx.c), 0 .. 1; a delay's TIME, a tremolo's SPEED: samples */ \
    uint32_t chord;                      /* the resonator's strings: up to four, 5 bits each, a key + 1 (key 0 is F3), 0 none */ \
    lfo_t lfo[TOY_LFO]; \
    uint32_t seq;                        /* the slicer's steps: a bit each, the first the lowest */ \
    int32_t seq_len, seq_after;          /* how many of them, 1 .. 16; it slices after the effects, not before */ \
    float seq_beats, seq_amount, seq_edge;                   /* a step's length; how deep, 0 .. 1 (0: off); soft 0 .. hard 1 */ \
    int32_t arp, arp_oct, arp_chord;     /* ARP_*; over how many octaves; CHORD_* */ \
    float arp_beats, arp_gate;           /* a note's step, and how much of it sounds, 0 .. 1 */ \
    int32_t snap, scale, root;           /* to the notes of SCALE[scale] (scales.h) on root (0 is C) */ \
    float pull;                          /* how hard: 1 only they sound; less: slides are drawn to them */ \
    uint32_t acc;                        /* ACID: the steps of a bar that have the accent, a bit each, the first the lowest; ^ ACCENTS, so 0: as it comes */
typedef struct { TOY_WAY } way_t;
#define ACCENTS 0x2449u                  /* the steps 1, 4, 7, 11, 14 */
/* There are three sets of units. Who sounds through which: 2 bits each, you and then the loops; TOY_PAST: through none. Some may share one: it goes
 * by the first loop's way among them, else by yours */
#define TOY_PAST 3u
#define TOY_VIA(you, one, two) (((uint32_t)(you) | (uint32_t)(one) << 2 | (uint32_t)(two) << 4) ^ TOY_VIA_0)
#define TOY_VIA_0 0x3Cu                  /* (so 0: you through the first, the loops through none) */
typedef struct {
    int32_t sound, octave;
    float v1, v2;                        /* the voice's two settings, 0 .. 1 (toy.c sing) */
    union { struct { TOY_WAY }; way_t way; };                /* yours */
    float cut, reso;                     /* a low-pass before the effects, 0 .. 1; cut 1: open */
    float env_a, env_d, env_s, env_r;    /* ms the attack and the release are longer than the voice's own; the decay's; how far it falls, 0 .. 1 */
    float fen_a, fen_d, fen_s, fen_by;   /* the filter's envelope: ms, ms, 0 .. 1, and from how far below the cutoff it comes, 0 .. 1 (0: off) */
    float pump, pump_a, pump_r;          /* how far each kick pushes you and the loops down, 0 .. 1; within so many s; up again within so many beats */
    int32_t pump_on;                     /* whom: 0 all, 1 and 2 a loop, 3 you */
    uint32_t split;                      /* you by yourself: toy_process gives only that, toy_rest all the others */
    float swing;                         /* of the slicer and the arp: every other step so late, in steps, 0 .. 0.5 */
    float tune;                          /* all of it, so many semitones up */
    float held_level, held_up;           /* what HOLD keeps: how loud, 0 .. 1, and so many semitones up */
    uint32_t hold;                       /* 1: what sounds now goes on, until 0 */
    float beat_len;                      /* samples */
    uint32_t beat;                       /* BEAT_* | how many so far << 2 */
    uint32_t ev_w, ev[TOY_EV];           /* the keys: note | on << 8 | struck hard (ACID: an accent) << 9 */
    /* the sequencer: a beat, and two loops that keep the sounds they were played in */
    uint32_t play;                       /* counts up with each start; 0: silent */
    uint32_t count;                      /* clicks before a recording: COUNT_* | how many so far << 2 */
    int32_t count_at;                    /* COUNT_TILL: the sixteenth it begins at */
    int32_t drums;                       /* DRUM_* */
    const own_t *own;                    /* DRUM_OWN's */
    uint32_t strike;                     /* a drum struck now, by hand: TOY_STRIKE | how many so far << 10 */
    float drum_level, loop_level[TOY_LOOPS];     /* 0 .. 1 */
    /* the mixer, after the effects: you, the loops, and last the drums */
    float you_level;                     /* 0 .. 1 */
    float pan[TOY_TRACKS], wet[TOY_TRACKS];                  /* -1 left .. 1 right; into the one reverb they share, 0 .. 1 */
    float room_size;                     /* that one's, 0 .. 1 */
    uint32_t room_at;                    /* the ninth of the memory it has, + 1; 0: none */
    const loop_t *loop;                  /* both */
    const lane_t *lane;                  /* all TOY_LANES */
    const uint16_t *line;                /* TOY_LINE for the first, and as many for the second; 0: none */
    float loop_pace[TOY_LOOPS];                   /* a step of it, in sixteenths: 8 an eighth of the speed .. 0.5 twice */
    int32_t loop_from[TOY_LOOPS];        /* the sixteenth (toy_status_t's clock) it began at */
    heard_t loop_as[TOY_LOOPS];
    way_t loop_way[TOY_LOOPS];
    uint32_t via;                        /* TOY_VIA */
    /* LONG: what you played for some minutes, played by your own voices again (TAKE_*). While it plays, the keys and the Otamatone say nothing */
    const uint32_t *take;
    int32_t take_n, take_len, take_from; /* so many of them; it begins again after so many sixteenths; the sixteenth since PLAY it began at */
    uint32_t take_on;
} toy_ctl_t;
/* one thing that happens in LONG: how long after the one before, 12 bits, in 32nds of a sixteenth; and in the upper 7 bits what: a key's note, with its length in the lower 13 (TAKE_LONG);
 * 1: a knob (MOVE_* << 10 | 0 .. 100); 0: the Otamatone's pitch from here on, in 32nds of a semitone (0: silent), or TAKE_REST: nothing but time;
 * with TAKE_HARD: and the note after it was struck hard (ACID) */
#define TAKE_TICK 32
#define TAKE_GAP 4095
#define TAKE_REST 4096u
#define TAKE_HARD 1u
#define TAKE_KNOB 1u
#define TAKE(what, gap, low) ((uint32_t)(what) << 25 | (uint32_t)(gap) << 13 | (uint32_t)(low))
static inline int32_t take_what(uint32_t v) { return (int32_t)(v >> 25); }
static inline int32_t take_gap(uint32_t v) { return (int32_t)(v >> 13 & 4095u); }
static inline int32_t take_ticks(uint32_t v) { const int32_t l = (int32_t)(v & 4095u); return v & 4096u ? 16 * l : l; }                 /* a note's length */
static inline uint32_t take_len_of(int32_t t) { return t < 1 ? 1u : t < 4096 ? (uint32_t)t : t < 65520 ? 4096u | (uint32_t)(t / 16) : 8191u; }
#define TOY_STRIKE(which, hard, hits, shape, slow) ((uint32_t)(which) | (uint32_t)(hard) << 3 | (uint32_t)((hits) - 1) << 5 | (uint32_t)(shape) << 7 | (uint32_t)(slow) << 9)    /* hard, hits, shape, slow: as in a step of MY BEAT */
enum { DRUM_OFF, DRUM_MOTORIK, DRUM_ROCK, DRUM_POP, DRUM_SYNTH, DRUM_TECHNO, DRUM_DNB, DRUM_JUNGLE, DRUM_AMBIENT, DRUM_DUB, DRUM_CLICK, DRUM_OWN, DRUM_N };        /* (slots keep these numbers) */
typedef struct {
    float in_level, level, note;         /* the input's and the output's loudness; the note sounding (MIDI), 0 none */
    float heard;                         /* the pitch heard at the input now (MIDI), 0 none */
    int32_t singing;
    int32_t step;                        /* the slicer's, 0 .. */
    int32_t held, arp;                   /* how many notes HOLD keeps; how many the arp has played, 0: silent */
    float lfo[TOY_LFO], turn[TOY_LFO];   /* where the LFOs are, -1 .. 1; and in their turns, 0 .. 1 */
    float beat;                          /* where in the beat of the tempo it is, 0 .. 1 */
    float clock;                         /* sixteenths since they began, 0 .. TOY_CLOCK; -1: they stand */
    int32_t drum_n;                      /* sixteenths since PLAY, for ever on; -1: they stand */
    float drum_at, loop_at[TOY_LOOPS];   /* the sixteenth the beat is at, 0 .. 64; the loops' steps; -1: they stand */
    int32_t loop_on[TOY_LOOPS];          /* their notes that sound, a bit each */
    int32_t take_at;                     /* how many of LONG's things have been; -1: it does not play */
    int32_t thin;                        /* there was too much to do: how much is left out, 0: nothing (toy_took) */
} toy_status_t;
int32_t toy_beat(int32_t drums, int32_t which, int32_t step);                    /* how hard a beat strikes there, 0 .. 100 */
/* a time, 0 .. TOY_TIMES - 1, from short to long: always a whole number of beats a minute. A sixteenth at 164 .. 82 BPM, then
 * an eighth, then a quarter: 0.09 .. 0.73 s */
#define TOY_TIMES 249
#define TOY_BPM(t) (164 - (t) % 83)
#define TOY_NOTE(t) ((t) / 83)           /* 0 a sixteenth, 1 an eighth, 2 a quarter */
static inline float toy_time(int32_t t) { return TOY_SR * 15.0f * (float)(1 << TOY_NOTE(t)) / (float)TOY_BPM(t); }
void toy_init(int16_t *mem);             /* TOY_ROOM * TOY_NINTH samples */
void toy_process(const toy_ctl_t *c, const int32_t *in, int32_t *out, uint32_t n);   /* 24-bit stereo; in may be 0 */
void toy_rest(int32_t *out, float g, float dg, int32_t add, uint32_t n);              /* after it, with split: all but you, so loud (g, and dg more each sample); add: to what is there */
void toy_took(float part);               /* after each block, by the audio too: how much of its time that took, 0 .. 1 */
void toy_status(toy_status_t *s);
#ifdef TADPOLE_PAGE                      /* for the editor's exports (tools/presets/web_edit.c) */
typedef struct { int32_t at; uint8_t who, note, hard, on; } struck_t;            /* a note (on 1, off 0), or a drum: the sample it was at; who: 0 you or LONG, 1 and 2 the loops, 3 the drums (note: which) */
typedef struct { int32_t at, begun; uint32_t only; int32_t n; struck_t log[256]; } page_t;      /* so many samples so far; where PLAY began, -1 not yet; only: these are heard, a bit each as who (0: all); what was struck since n was made 0 */
extern page_t toy_page;
#endif
int32_t toy_arp_notes(int32_t chord, int32_t oct);                               /* how many notes the arp has, on one note */
int32_t toy_arp_turn(int32_t way, int32_t all);                                  /* so many steps, and the pattern begins again */
int32_t toy_arp_at(int32_t way, int32_t all, int32_t pos);                       /* which of the notes, from the lowest, is that step's (RANDOM: any) */
