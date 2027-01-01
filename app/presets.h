/* SPDX-License-Identifier: GPL-3.0-only */
/* The 17 built-in presets, always the first (names.c settle): instrument, octave, its settings, three effects (which, how much, its own two), the resonator's keys, the
 * filter, FREE times, the LFOs, the slicer and the rest (preset_t). First the friendly ones, to play at once (1 .. 6), then the far-off (7 .. 12), and last those that
 * play by themselves, with an arpeggio or the slicer (13 .. 16): every effect is in one of them at least, and every instrument but SQUARE; in each but 3 an LFO moves an effect.
 * Then 17, where nothing is on: to begin a sound from. No scale is on. */
#define KEYS4(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 5 | (uint32_t)(c) << 10 | (uint32_t)(d) << 15)      /* keys + 1 */
#define CHORD0 KEYS4(8, 12, 15, 20)       /* C E G C */
#define CH3(c) {(uint8_t)(c), (uint8_t)((c) >> 8), (uint8_t)((c) >> 16)}
#define LFO0 {{T_NONE, 50, 4, W_SINE}, {T_NONE, 50, 2, W_SINE}}
#define SEQ0 {0x55, 0x55, 100, 80, 2, 16, 0, 0}
#define ENV0 {0, 40, 100, 0}
#define ARP(way, chord) ARP_WORD(ARP_##way, CHORD_##chord)
#define NO_ARP ARP(UP, MAJOR), 3, 1, 60
#define NO_SNAP 1, 0, 100, 0
#define ON_ALL (ON_FX | ON_LFO | ON_ENV | ON_FEN)
#define FEN0 {0, 40, 0, 0}
#define SLAP 28                          /* a TIME, FREE: 110 ms */
#define AMOUNT_OF(k) (T_FX + 3 * (k))    /* an LFO's target: the effect in place k, 0 .. 2: how much; its K3; its K4 */
#define K3_OF(k) (T_FX + 3 * (k) + 1)
#define K4_OF(k) (T_FX + 3 * (k) + 2)
static const preset_t FIRST[NPRE] = {
    /* 1 a sax from the little radio by the sink; the tape in it drifts */
    {S_SAX, 2, {58, 40}, {{FX_CASS, 58, {34, 100}}}, {0}, 100, 0, 0, {{K3_OF(0), 50, 0, W_SINE}, {AMOUNT_OF(0), 30, 1, W_SINE}}, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 2 a horn under water: hold a chord. It opens and closes as slowly as breath, and the space round it comes and goes in a time of its own */
    {S_BRASS, 2, {52, 34}, {{FX_TAPE, 34, {210, 52}}, {FX_GALAXY, 48, {58, 40}}}, {0}, 66, 10, 0, {{T_CUT, 46, 9, W_SINE | LFO_FREE}, {AMOUNT_OF(1), 56, 4, W_SINE | LFO_FREE}}, SEQ0, {{36, 40, 100, 52}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 3 a bass that mumbles through the ceiling; almost dry, with a hint of a small room and of one echo close behind (FREE, 110 ms) */
    {S_GROWLER, 2, {46, 30}, {{FX_TAPE, 4, {SLAP, 10}}, {FX_REVERB, 4, {8, 34}}}, {0}, 100, 0, 1, {{T_V2, 62, 2, W_SINE}, {T_NONE, 50, 2, W_SINE}}, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 4 a very small orchestra. A little of it runs backwards */
    {S_STRINGS, 2, {84, 30}, {{FX_BACK, 22, {40, 40}}, {FX_DELAY, 22, {164, 30}}}, {0}, 100, 0, 0, {{AMOUNT_OF(0), 30, 1, W_SINE}, {T_V1, 40, 0, W_SINE}}, SEQ0, {{0, 40, 100, 22}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 5 a home organ, recorded by an uncle in 1984; it wobbles more the longer you listen */
    {S_ORGAN, 2, {40, 45}, {{FX_CASS, 62, {52, 50}}, {FX_REVERB, 24, {45, 45}}}, {0}, 100, 0, 0, {{K3_OF(0), 60, 0, W_SINE}, {T_V2, 50, 1, W_SINE}}, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 6 a toy piano on a tired battery: in 16 seconds slowly down to 48 and back up to 88, with no jumps. Its tremolo changes speed as slowly */
    {S_TOYPIANO, 2, {68, 68}, {{FX_DRIVE, 32, {68, 12}}, {FX_TREM, 36, {SPEED(T8(120)), 30}}, {FX_DELAY, 26, {127, 34}}}, {0}, 100, 0, 0, {{T_V2, 40, 4, W_SINE | LFO_FREE}, {K3_OF(1), 70, 4, W_SINE | LFO_FREE}}, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 7 a muffled string on a cassette left in the sun; long, slow echoes */
    {S_PLUCK, 2, {54, 52}, {{FX_CASS, 50, {46, 28}}, {FX_DELAY, 54, {210, 50}}}, {0}, 92, 4, 0, {{K3_OF(0), 56, 0, W_SINE}, {K4_OF(1), 50, 1, W_SINE}}, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 8 a siren far off, that never quite arrives: hold one note. Its colour turns slowly from round to glassy and back, the tape bends it as it goes by */
    {S_SINE, 2, {24, 40}, {{FX_TAPE, 46, {210, 44}}, {FX_LOFI, 36, {40, 66}}}, {0}, 84, 0, 0, {{T_V2, 66, 12, W_SINE | LFO_FREE}, {AMOUNT_OF(0), 58, 5, W_SINE | LFO_FREE}}, SEQ0, {{38, 40, 100, 50}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 9 a sax that rises like something large; the space round it grows, and bends it */
    {S_SAX, 2, {42, 14}, {{FX_CHORUS, 38, {24, 55}}, {FX_GALAXY, 70, {78, 72}}}, {0}, 80, 0, 0, {{K3_OF(1), 36, 5, W_SINE | LFO_FREE}, {T_CUT, 30, 3, W_SINE | LFO_FREE}}, SEQ0, {{44, 40, 100, 72}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 10 a choir in small pieces, very high up */
    {S_VOICE, 2, {52, 78}, {{FX_GRAIN, 36, {82, 30}}, {FX_GALAXY, 62, {90, 60}}}, {0}, 86, 0, 0, {{AMOUNT_OF(0), 62, 8, W_SINE | LFO_FREE}, {T_V1, 46, 4, W_SINE | LFO_FREE}}, SEQ0, {{50, 40, 100, 72}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 11 a soft piano, and a lot of nothing after it */
    {S_PIANO, 2, {28, 84}, {{FX_TREM, 26, {SPEED(T4(120)), 12}}, {FX_GALAXY, 56, {68, 66}}}, {0}, 90, 0, 0, {{AMOUNT_OF(1), 44, 4, W_SINE | LFO_FREE}, {AMOUNT_OF(0), 50, 7, W_SINE | LFO_FREE}}, SEQ0, {{0, 40, 100, 62}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 12 a flute at night; open strings (C, G and D) answer from the wood */
    {S_PANFLUTE, 2, {60, 20}, {{FX_RESO, 40, {86, 44}}, {FX_REVERB, 54, {90, 45}}}, CH3(KEYS4(8, 15, 22, 0)), 90, 0, 0, {{AMOUNT_OF(0), 64, 8, W_SINE | LFO_FREE}, {K4_OF(1), 52, 5, W_SINE | LFO_FREE}}, SEQ0, {{30, 40, 100, 52}, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
    /* 13 hold one note. A bass that rolls in sixteenths, the filter opening over four bars; the echoes swell and go */
    {S_SAW, 1, {52, 18}, {{FX_DRIVE, 100, {60, 34}}, {FX_DELAY, 40, {164, 46}}, {FX_REVERB, 26, {45, 48}}}, {0}, 50, 58, 0, {{T_CUT, 52, 0, W_TRI}, {AMOUNT_OF(1), 66, 1, W_SINE}}, {0xDD, 0xDD, 45, 80, 2, 16, 0, 0}, {{0, 42, 50, 12}, ARP(PEDAL, OCTAVE), 3, 2, 70, NO_SNAP, 100, ON_ALL | ON_ARP | ON_SEQ, FEN0}},
    /* 14 an old acid box: hold one note, or play from key to key. Each other sixteenth is the lowest note, the same again every beat, with two rests in the bar; the filter snaps open on each note and the whole line opens and closes slowly */
    {S_ACID, 1, {0, 85}, {{FX_DRIVE, 62, {60, 40}}, {FX_DELAY, 20, {164, 34}}, {FX_REVERB, 10, {22, 40}}}, {0}, 66, 76, 0, {{T_CUT, 28, 0, W_TRI}, {AMOUNT_OF(1), 40, 1, W_SINE}}, {0xBF, 0xBF, 100, 80, 2, 16, 0, 0}, {{0, 40, 100, 0}, ARP(PEDAL, MINOR), 3, 1, 66, NO_SNAP, 100, ON_ALL | ON_ARP | ON_SEQ, {0, 40, 12, 44}}},
    /* 15 a game on an old television, and the one who jumps in it: hold one note */
    {S_CHIP, 2, {58, 92}, {{FX_DELAY, 30, {127, 26}}}, {0}, 100, 0, 0, {{AMOUNT_OF(0), 40, 1, W_SINE}, {T_NONE, 50, 2, W_SINE}}, {0xDB, 0xB6, 100, 90, 2, 16, 0, 0}, {ENV0, ARP(UP, MAJOR), 5, 1, 90, NO_SNAP, 100, ON_ALL | ON_ARP | ON_SEQ, FEN0}},
    /* 16 short metal bells, all in a hurry: hold one note. The echoes pile up and thin out */
    {S_BELL, 2, {80, 24}, {{FX_DELAY, 44, {164, 46}}, {FX_REVERB, 36, {60, 58}}}, {0}, 100, 0, 0, {{AMOUNT_OF(0), 70, 1, W_SINE}, {T_V1, 58, 0, W_TRI}}, SEQ0, {ENV0, ARP(INSIDE, MIN9), 3, 1, 70, NO_SNAP, 100, ON_ALL | ON_ARP, FEN0}},
    /* 17 nothing at all: a plain sine */
    {S_SINE, 2, {0, 0}, {{FX_NONE, 0, {0, 0}}}, {0}, 100, 0, 0, LFO0, SEQ0, {ENV0, NO_ARP, NO_SNAP, 100, ON_ALL, FEN0}},
};
