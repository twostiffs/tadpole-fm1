/* SPDX-License-Identifier: GPL-3.0-only */
/* The sequencer: a beat, two loops of up to 64 steps, and you on top.
 * PLAY starts and stops them. REC, on any page: a count-in, and from the loop's beginning on (they stand: after a bar) what you play, on the keys or the Otamatone, goes into a loop, to the nearest step or just as it was, for one round;
 * and so does what you turn on the main screen, the instrument's two settings and the filter's. Then REC is off by itself, and it goes on without you. REC again adds a round.
 * REC held: a box. SELECT there: into which of them REC goes next (another sound's goes as that begins); EDIT: that one is emptied.
 * A loop keeps the sound it was begun in, whatever preset you go on to: with another one, REC begins the second loop by itself.
 * Together they have six notes at once (TOY_LANES), each as many as it needs.
 * Under them LONG, a third recording of some minutes (long.c).
 * SEQ is the page, and SEQ again the mixer: SELECT which, K1 PAN, K2 VOLUME, K3 the SIZE of the reverb they share, K4 REVERB: how much goes there; EDIT held: K1 PUMP, how far
 * each kick pushes the rest down.
 * On the first, SELECT: DRUMS (K1 the beat or none, K2 how loud, K3 the tempo, K4 their reverb) or a loop (K1 how many steps, K2 how loud, K3 its speed, K4 SYNCED to the steps or FREE; EDIT: with
 * the effects, or dry). EDIT on DRUMS: the drum machine (beat.c). Not kept: the power goes, and so do they. */
static const struct { const char *n; uint8_t bpm; } BEAT[DRUM_N] = {{"NO DRUMS", 0}, {"MOTORIK", 153}, {"ROCK", 116}, {"POP", 126}, {"SYNTHWAVE", 105}, {"TECHNO", 128}, {"DRUM N BASS", 172}, {"JUNGLE", 165}, {"AMBIENT", 70}, {"DUB", 72}, {"METRONOME", 0}, {"MY BEAT", 0}};      /* bpm: the tempo each begins at (0: any) */
/* a loop's speed against the beat's: so many sixteenths a step */
static const struct { float pace; const char *n; } PACE[] = {{8, "1/8"}, {4, "1/4"}, {2, "1/2"}, {1, "1"}, {0.5f, "2"}};
#define NPACE ((int32_t)(sizeof PACE / sizeof PACE[0]))
static const char *const ROW_N[2 + TOY_LOOPS] = {"DRUMS", "LOOP 1", "LOOP 2", "LONG"};
static struct { loop_t loop[TOY_LOOPS]; lane_t lane[TOY_LANES]; uint16_t line[TOY_LOOPS][TOY_LINE]; uint8_t pace[TOY_LOOPS], free[TOY_LOOPS]; int16_t from[TOY_LOOPS]; uint8_t drums, sel, strip; uint32_t runs, on; } sq;       /* sel: the drums, then the loops, then LONG; strip: the mixer's (TR_*) */
#define FINGERS 8
#define BY_EAR 1000                      /* the Otamatone's, among the keys; a MIDI note is 100 + it */
static struct {
    struct { int32_t note, key; float from; uint32_t since; uint8_t goes, hard; } down[FINGERS];   /* hard: MIDI's, for ACID an accent; what is played now; note 0: free; goes: it went on into this one from the one before (the Otamatone's) */
    struct { int32_t note, at, len, to, late, stop; uint32_t due; float from, till; uint8_t ear, goes, on, hard; } wait[FINGERS];         /* written when the loop is past it, so that it is not heard twice; note 0: free; to: which loop; ear: the Otamatone's, played from .. till; on: it went on into the next */
    uint32_t seen, heard_at, set_out;               /* the Otamatone's note: heard last, there since, it set out */
    float heard, from;
    int32_t knob[MOVE_N];                /* where they were */
    float pos;                           /* where the loop was, in sixteenths */
    float left, clock;                   /* counting in while they play: so many sixteenths till then; where the clock was */
    uint32_t start;                      /* they stand: they begin then */
    uint8_t mine, row;                   /* mine: where REC goes, + 1, chosen by you: it stays so until you choose another (0: not yet; rec_for finds one); row: the SEQ page's row, if it was turned to since */
    uint8_t arm, told, on, moves, pick, next, over, to;                  /* to: the loop it goes into, or LONG_T; pick: the one in hand in REC's box; next: chosen there, for the next REC, + 1, which may replace what is there; over: what is there has another sound, and goes as it begins; arm: it counts in, 1 till the loop begins again, 2 till they all begin */
} rec;
/* the keys that are down, whether it records or not: those that are when it begins are notes from its first step on */
static struct { int16_t note, key; uint8_t kept, up, hard; uint32_t at; } held[FINGERS];                 /* note 0: free. at: the last one has the highest. kept: SEL holds it; up: and its key is let go */
static void clicks_now(uint32_t how) { __asm__ volatile("" ::: "memory"); *(volatile uint32_t *)&ctl.count = ((ctl.count >> 2) + 1u) << 2 | how; }
/* the Otamatone's pitch as it is played: where in the round (as the loop's line will have it: toy.h), in 32nds of a semitone, 0: silent. It goes to the loop with the notes it is of */
static uint16_t pen[TOY_LINE];
static float pen_at, pen_note;           /* where it was last, in points; below -8: nowhere */
static int32_t ear_lane, ear_at;         /* its last note is in that lane, from that step on; -1: there is none */
static uint8_t jam_from;                 /* the slot these loops are from, or were saved in (jams.c), + 1 */
static int seq_on(void) { return sq.on != 0; }
static float loop_at(int32_t q) { toy_status_t s; toy_status(&s); return s.loop_at[q]; }
static int32_t steps(int32_t q) { return toy_steps(&sq.loop[q]); }
static lane_t *lane(int32_t q, int32_t k) { return &sq.lane[toy_lane(q, k)]; }
static int has_loop(int32_t q) { int32_t i, k; for (k = 0; k < sq.loop[q].n; k++) for (i = 0; i < steps(q); i++) if (lane(q, k)->cell[i] > 1) return 1; return 0; }
/* the loops share TOY_LANES notes at once: this one can have so many, with what the other has, or the one that is always left for it */
static int32_t most(int32_t q) { const loop_t *o = &sq.loop[!q]; return TOY_LANES - (o->gone || !o->n ? 1 : o->n); }
static void more(int32_t q)              /* one more of them */
{
    loop_t *const p = &sq.loop[q], *const o = &sq.loop[!q];
    memset(lane(q, p->n)->cell, 0, TOY_STEPS);
    if (o->gone && o->n + p->n >= TOY_LANES) o->n = (uint8_t)(TOY_LANES - 1 - p->n);       /* (emptied, and long silent) */
    __asm__ volatile("" ::: "memory");
    p->n++;
}
static int begun(int32_t q)              /* it has notes, or is about to */
{
    int32_t i;
    for (i = 0; i < FINGERS; i++) if ((rec.down[i].note && rec.to == q) || (rec.wait[i].note && rec.wait[i].to == q)) return 1;
    return has_loop(q);
}
static const char *const PUMP_ON[4] = {"ALL", "LOOP 1", "LOOP 2", "YOU"};
static float pace_of(int32_t q) { return q < TOY_LOOPS ? PACE[sq.pace[q]].pace : 1; }
static float step_ms(int32_t q) { return 15000.0f / (float)tempo_now() * pace_of(q); }
static void seq_out(void)
{
    int32_t q;
    ctl.drums = sq.drums;
    ctl.drum_level = mx.vol[0] * mx.vol[0] * 0.0001f; ctl.you_level = *vol_of(TR_YOU) * *vol_of(TR_YOU) * 0.0001f;
    for (q = 0; q < TR_N; q++) {
        const int32_t e = q ? q % TR_YOU : TOY_TRACKS - 1;   /* (the engine's order: you, the loops, the drums) */
        ctl.pan[e] = *pan_of(q) * 0.01f; ctl.wet[e] = *wet_of(q) * (q ? 0.0053f : 0.008f);      /* (more of the drums, as they are short; all of it would be too much: heard on an FM-1) */
    }
    ctl.room_size = mx.size * 0.01f; ctl.pump = mx.pump * 0.01f;
    ctl.pump_a = mx.pa * mx.pa * 0.000025f; ctl.pump_r = 0.75f * fm_exp2f(0.03f * (float)(mx.pr - 50)); ctl.pump_on = mx.pon;      /* (ATTACK to 0.25 s; RELEASE 1/4 to 2 beats) */
    for (q = 0; q < TOY_LOOPS; q++) { ctl.loop_level[q] = mx.vol[1 + q] * mx.vol[1 + q] * 0.0001f; ctl.loop_pace[q] = PACE[sq.pace[q]].pace; ctl.loop_from[q] = sq.from[q]; }
}
static void as_yours(int32_t q) { mx.pan[1 + q] = mx.pan[TR_YOU]; mx.wet[1 + q] = mx.wet[TR_YOU]; seq_out(); }
static void loop_sound(int32_t q)        /* it is to sound as you do now */
{
    heard_t *const p = &ctl.loop_as[q];
    p->v1 = ctl.v1; p->v2 = ctl.v2; p->cut = ctl.cut; p->reso = ctl.reso;
    p->env_a = ctl.env_a; p->env_d = ctl.env_d; p->env_s = ctl.env_s; p->env_r = ctl.env_r;
    p->fen_a = ctl.fen_a; p->fen_d = ctl.fen_d; p->fen_s = ctl.fen_s; p->fen_by = ctl.fen_by;
    p->sound = ctl.sound;
    kept[q].follow = 1;                  /* and through what you sound through */
    if (mx.pan[TR_YOU] || mx.wet[TR_YOU]) as_yours(q);       /* and where you are in the mixer, if you are anywhere there */
}
static void loop_none(int32_t q)
{
    int32_t k;
    sq.from[q] = 0;
    sq.loop[q].moved = 0; sq.loop[q].gone = 1;
    for (k = 0; k < sq.loop[q].n; k++) memset(lane(q, k)->cell, 0, TOY_STEPS);
    memset(sq.loop[q].move, NO_MOVE, sizeof sq.loop[q].move);
    memset(sq.line[q], 0, sizeof sq.line[q]);
}
static own_t own;
static int32_t beats(void);
static int32_t beat_place(void);
static uint8_t beat_which(int32_t i);
#include "long.c"
static void beat_none(void);
static void seq_first_of_all(void)
{
    int32_t q;
    *(volatile uint32_t *)&ctl.play = 0;
    lng_now = 0; long_none();
    memset(&sq, 0, sizeof sq); memset(&rec, 0, sizeof rec); memset(held, 0, sizeof held); clicks_now(COUNT_NONE); memset(kept, 0, sizeof kept); memset(&mx, 0, sizeof mx); mx.pr = 50; room_on = 0; jam_from = 0;
    taps.yours = 0;
    sq.drums = DRUM_MOTORIK; mx.vol[TR_DRUMS] = 80; mx.vol[TR_YOU] = 100; mx.size = 25;
    for (q = 0; q < TOY_LOOPS; q++) { mx.vol[1 + q] = 80; sq.pace[q] = 3; sq.loop[q].len = 16; loop_none(q); loop_sound(q); kept[q].follow = 0; }
    beat_none();
    ctl.loop = sq.loop; ctl.lane = sq.lane; ctl.line = sq.line[0];
    seq_out();
    apply();
}
static int loops_play(void) { return sq.on || rec.arm; }     /* or are about to */
#define READY_MS 60u                     /* so long an effect's memory takes to be wiped (dsp/fx.c) */
static uint32_t run_at;                  /* they begin then; 0: they have */
static void run_now(void)
{
    run_at = 0;
    if (sq.on && !synced()) beat_now(BEAT_FIRST);            /* (with a MIDI clock: on its beat) */
    __asm__ volatile("" ::: "memory");
    *(volatile uint32_t *)&ctl.play = sq.on;
}
static void seq_run(int on)
{
    if (on) { memset(sq.from, 0, sizeof sq.from); seq_out(); }                   /* (each from its first step, wherever in the beat it was recorded) */
    sq.on = on ? ++sq.runs : 0;
    lg.begins = 0;
    if (on ? lng.on && long_has() && !rec.arm : lng_now) long_go(on, 0);
    if (on && loops_turn()) { apply(); if (!synced()) { run_at = (plat_ms() + READY_MS) | 1u; return; } }              /* (their effects are there from the first note on) */
    run_now();
}
/* ------------------------------------------------------- recording --- */
static int32_t put(int32_t to, int32_t note, int32_t at, int32_t len, int32_t late, int32_t stop, int32_t mine)            /* mine: the lane it is to go on in, if it can; -1 none. Which one it got */
{   /* where no other is in its way; else in a lane more; there is none: where the fewest are, and those are cut short */
    loop_t *const p = &sq.loop[to];
    const int32_t all = steps(to);
    int32_t k, i, best = 0, least = 1000;
    lane_t *l;
    uint8_t *q;
    at %= all;
    len = clamp(len, 1, all - at);
    if (p->gone) p->n = 0;               /* (begun anew) */
    for (k = 0; k < p->n; k++) {
        int32_t n = 0;
        l = lane(to, k); q = l->cell;
        if ((q[at] & 127) == note && !late && !l->late[at]) { least = 0; best = k; break; }              /* (the same one again) */
        for (i = 0; i < len; i++) n += q[at + i] > 1 ? 3 : q[at + i];            /* (rather a note's end than its beginning) */
        if (n == 1 && q[at] == 1 && l->stop[at] && l->stop[at] != TO_NEXT && late - l->stop[at] > -48 && late - l->stop[at] < 64) n = 0;    /* (one ends just where this begins: it goes over into it) */
        if (n < least) { least = n; best = k; }
    }
    if (mine >= 0 && mine < p->n) {      /* one with the one before, in its lane (or in its place, if that began in the same step) */
        q = lane(to, mine)->cell;
        for (i = 1; i < len && !q[at + i]; i++) {}
        if (i == len && (q[at] <= 1 || at == ear_at)) { best = mine; least = 0; }
    }
    if (least && p->n < most(to)) { best = p->n; more(to); least = 0; }
    l = lane(to, best); q = l->cell;
    for (i = at + len; i < all && q[i] == 1; i++) q[i] = 0;
    if (at && q[at - 1] && q[at] == 1) l->stop[at - 1] = late ? TO_NEXT : 0;
    l->late[at] = (uint8_t)late;
    for (i = at; i < at + len; i++) l->stop[i] = i == at + len - 1 ? (uint8_t)stop : 0;
    for (i = 1; i < len; i++) q[at + i] = 1;
    q[at] = (uint8_t)note;
    for (i = 4 * at + (late + 63) / 64; i < 4 * (at + len); i++) if (line_whose(sq.line[to][i]) == best) sq.line[to][i] = 0;             /* (another's pitch is not its) */
    p->gone = 0;
    if (least >= 3) tell("ONLY", p->n, " AT ONCE");
    return best;
}
static float pen_of(float x, float lo, float hi)             /* the pitch there, 0: none */
{
    const int32_t i = (int32_t)(x < 0 ? 0 : x);
    const int32_t a = i < TOY_LINE && (float)i >= lo - 1 ? pen[i] : 0, b = i + 1 < TOY_LINE && (float)(i + 1) <= hi + 1 ? pen[i + 1] : 0;
    return x < lo || x > hi ? 0 : a && b ? (float)a + (float)(b - a) * (x - (float)i) : (float)(a ? a : b);
}
/* the pitch as it was played, beside the note it is of: moved as that was moved to its step (and where the next one goes on from it, drawn out or in to meet that) */
static void put_line(int32_t i, int32_t k)
{
    const __typeof__(rec.wait[0]) *const w = &rec.wait[i];
    uint16_t *const line = sq.line[w->to];
    const float to = (float)w->at + (float)w->late * (1 / 256.0f), end = (float)(w->at + w->len), from = w->from, till = fm_maxf(w->till, from + 0.01f),
        rate = w->on && !sq.free[w->to] ? (till - from) / fm_maxf(end - to, 0.25f) : 1;
    const int32_t first = (int32_t)(4 * to + 0.999f), last = 4 * (w->at + w->len);
    float v = 0;
    int32_t j;
    for (j = first; j < last && v <= 0; j++) v = pen_of(4 * from + ((float)j - 4 * to) * rate, 4 * from, 4 * till);
    if (v <= 0) return;                  /* (nothing was heard: it is the note as it is) */
    for (j = first; j < last; j++) {
        const float is = pen_of(4 * from + ((float)j - 4 * to) * rate, 4 * from, 4 * till);
        if (is > 0) v = is;              /* (else it stays where it was) */
        line[j] = (uint16_t)(LINE_OF(k) | (j == first && !w->goes ? LINE_ANEW : 0) | (uint32_t)clamp((int32_t)(v + 0.5f), 1, 0xFFF));
    }
}
static void put_wait(int32_t i)
{
    const __typeof__(rec.wait[0]) *const w = &rec.wait[i];
    const int32_t k = put(w->to, w->note, w->at, w->len, w->late, w->stop, w->goes ? ear_lane : -1);
    if (w->ear) {
        lane_t *const l = lane(w->to, k);
        put_line(i, k);
        if (w->goes && w->at && l->cell[w->at - 1]) l->stop[w->at - 1] = TO_NEXT;                /* (no breath between them) */
        ear_lane = k; ear_at = w->at;
    } else if (ctl.loop_as[w->to].sound == S_ACID) {
        lane_t *const l = lane(w->to, k);
        const int slides = w->goes && w->at && l->cell[w->at - 1];
        if (slides) l->stop[w->at - 1] = TO_NEXT;            /* (it slides there) */
        if (w->hard && (slides || !(acid_get(&kept[w->to].p.more) >> (w->at & 15) & 1u))) l->cell[w->at] |= CELL_TURNED;
        ear_lane = k; ear_at = w->at;
    }
    rec.wait[i].note = 0;
}
static uint8_t goes_on_;                 /* the note that ends now (the Otamatone's, or ACID's) goes on into the next */
static uint8_t round_over;               /* it ends as the round is over: what was held from the first step on goes on for ever */
static void note_ends(int32_t f, uint32_t now)
{
    const float ms = step_ms(rec.to), from = rec.down[f].from;
    const int32_t at = from < 0 ? 0 : (int32_t)(from + 0.5f);
    int32_t i;
    if (from >= (float)steps(rec.to) || (at >= steps(rec.to) && !sq.free[rec.to])) { rec.down[f].note = 0; return; }                   /* (the round was as good as over: never onto its beginning) */
    for (i = 0; i < FINGERS - 1 && rec.wait[i].note; i++) {}
    if (rec.wait[i].note) put_wait(i);
    rec.wait[i].note = rec.down[f].note; rec.wait[i].at = at; rec.wait[i].to = rec.to;
    rec.wait[i].len = clamp((int32_t)((float)(now - rec.down[f].since) / ms + fm_minf(0.5f, from - (float)at + 0.5f)), 1, steps(rec.to) - at);    /* (rounded; never past the step it ends nearest to) */
    rec.wait[i].late = rec.wait[i].stop = 0;
    rec.wait[i].ear = rec.down[f].key == BY_EAR; rec.wait[i].goes = rec.down[f].goes; rec.wait[i].hard = rec.down[f].hard; rec.wait[i].on = goes_on_;
    rec.wait[i].from = from; rec.wait[i].till = from + (float)(now - rec.down[f].since) / ms;
    if (sq.free[rec.to]) {               /* just as it was */
        const float a = fm_maxf(from, 0), z = fm_minf(a + fm_maxf((float)(now - rec.down[f].since) / ms, 0.1f), (float)steps(rec.to));
        const int32_t first = (int32_t)a, last = clamp((int32_t)z, first, steps(rec.to) - 1);
        rec.wait[i].at = first; rec.wait[i].len = last - first + 1;
        rec.wait[i].late = clamp((int32_t)((a - (float)first) * 256), 0, 240);
        rec.wait[i].stop = z >= (float)(last + 1) ? TO_NEXT : clamp((int32_t)((z - (float)last) * 256), last == first ? rec.wait[i].late + 8 : 1, 254);
    }
    if (round_over && from < 0.5f) { rec.wait[i].at = rec.wait[i].late = 0; rec.wait[i].len = steps(rec.to); rec.wait[i].stop = TO_NEXT; }
    rec.wait[i].due = rec.down[f].since + (uint32_t)(fm_maxf((float)at - from, 0) * ms) + 40u;
    rec.down[f].note = 0;
}
static void note_done(int32_t f, uint32_t now)
{
    int32_t j;
    /* played from one into the next: it ends where that begins, and they need but one lane */
    for (j = 0; j < FINGERS; j++) if (rec.down[j].note && rec.down[j].since - rec.down[f].since - 100u < 0x40000000u && now - rec.down[j].since < 100u) now = rec.down[j].since;
    note_ends(f, now);
}
static int mono(void) { return set.sound == S_ACID; }        /* (one voice: from key to key it slides) */
static void note_down(int32_t note, int32_t key, float from, uint32_t since);
static void note_up(int32_t key, uint32_t now)
{
    int32_t i, j, last = -1;
    if (rec.to == LONG_T) { if (rec.on) long_up(key, long_at(plat_ms() - now)); return; }
    if (mono() && rec.on && key < BY_EAR) for (i = 0; i < FINGERS; i++) if (rec.down[i].note && rec.down[i].key == key) {     /* one that is still down sounds again */
        for (j = 0; j < FINGERS; j++) if (held[j].note && held[j].key != key && held[j].key < BY_EAR && (last < 0 || held[j].at > held[last].at)) last = j;
        if (last >= 0 && loop_at(rec.to) >= 0) { note_down(held[last].note, held[last].key, loop_at(rec.to), now); return; }
    }
    for (i = 0; i < FINGERS; i++) if (rec.down[i].note && rec.down[i].key == key) note_done(i, now);
}
static uint8_t carried;                  /* which of rec.down were held as it began, a bit each */
static void note_down(int32_t note, int32_t key, float from, uint32_t since)
{
    int32_t i, slides = 0;
    if (rec.to == LONG_T) { long_down(note, key, long_at(plat_ms() - since)); return; }
    if (mono() && key < BY_EAR) {        /* the one before goes over into it */
        goes_on_ = 1;
        for (i = 0; i < FINGERS; i++) if (rec.down[i].note && rec.down[i].key < BY_EAR && rec.down[i].key != key) { note_ends(i, since); slides = 1; }
        goes_on_ = 0;
    }
    if (!slides) note_up(key, since);
    for (i = 0; i < FINGERS && rec.down[i].note; i++) {}
    if (i == FINGERS) return;
    if (!begun(rec.to)) { loop_sound(rec.to); apply(); }     /* (its first note) */
    rec.down[i].goes = (uint8_t)slides; rec.down[i].hard = hard_;
    rec.down[i].note = clamp(note, 2, 127); rec.down[i].key = key; rec.down[i].from = from; rec.down[i].since = since;
    carried &= (uint8_t)~(1u << i);
}
static void knobs_now(int32_t *v) { v[MOVE_V1] = set.v[set.sound][0]; v[MOVE_V2] = set.v[set.sound][1]; v[MOVE_CUT] = set.cut; v[MOVE_RESO] = set.reso; }
/* ------------------------------------------------------- the count-in --- */
static float round_len(int32_t q)        /* in sixteenths. LONG's: the longest loop's, or a bar */
{
    if (q == LONG_T) { q = long_q(); return q < 0 ? 16 : fm_maxf(round_len(q), 16); }
    return (float)steps(q) * PACE[sq.pace[q]].pace;
}
static float round_at(int32_t q) { const float p = st.clock - (float)(q < TOY_LOOPS ? sq.from[q] : long_q() < 0 ? 0 : sq.from[long_q()]) + (float)(2 * TOY_CLOCK); return p - round_len(q) * (float)(int32_t)(p / round_len(q)); }
static float till_rec(uint32_t now)      /* so many sixteenths */
{
    if (rec.arm == 2) return fm_maxf((float)(int32_t)(rec.start - now) * (float)tempo_now() / 15000.0f, 0);
    return fm_maxf(rec.left, 0);
}
static int32_t count_in(uint32_t now) { const float b = till_rec(now) * 0.25f; const int32_t n = (int32_t)b; return !rec.arm ? 0 : (float)n < b ? n + 1 : n < 1 ? 1 : n; }       /* the beats left */
static void hold_set(int on);
static void loop_gone(int32_t q);
static void rec_over(void)               /* what was there, with another sound, goes now; its round is the same */
{
    const int16_t from = sq.from[rec.to];
    if (!rec.over) return;
    rec.over = 0;
    loop_gone(rec.to);
    sq.from[rec.to] = from; seq_out();
}
static void rec_begin(void)
{
    const uint32_t now = plat_ms();
    int32_t i, j;
    clicks_now(COUNT_NONE);
    rec_over();
    if (rec.to == LONG_T) long_begin();
    rec.arm = 0; rec.on = 1; rec.pos = 0; rec.heard = 0; rec.moves = 0; knobs_now(rec.knob);
    carried = 0;
    memset(pen, 0, sizeof pen); pen_at = -1000; ear_lane = ear_at = -1;
    for (i = 0; i < FINGERS; i++) if (held[i].note) {
        for (j = 0; j < FINGERS && !(rec.down[j].note && rec.down[j].key == held[i].key); j++) {}
        if (j < FINGERS && rec.to != LONG_T) continue;       /* (it came a hair before, and is there) */
        hard_ = held[i].hard;
        note_down(held[i].note + (held[i].kept ? 12 * (set.hoct - 2) : 0), held[i].key, 0, now);
        hard_ = 0;
        for (j = 0; j < FINGERS; j++) if (rec.down[j].note && rec.down[j].key == held[i].key) carried |= (uint8_t)(1u << j);
    }
}
static void rec_up(int32_t key, uint32_t now)                /* a key is let go */
{
    int32_t i;
    for (i = 0; i < FINGERS; i++) if (held[i].note && held[i].key == key && held[i].kept) { held[i].up = 1; return; }
    for (i = 0; i < FINGERS; i++) {
        if (held[i].key == key) held[i].note = 0;
        if (rec.down[i].note && rec.down[i].key == key && (carried >> i & 1) && now - rec.down[i].since < 120u) rec.down[i].note = 0;       /* (just let go too late: it was meant for before) */
    }
    note_up(key, now);
}
/* SEL: what sounds is held, or let go again. A held note is a key that stays down, for what is recorded too; the Otamatone's as well */
static void hold_set(int on)
{
    const uint32_t now = plat_ms();
    int32_t i;
    ctl.hold = on != 0;
    if (on) {
        for (i = 0; i < FINGERS; i++) if (held[i].note) held[i].kept = 1;
        if (st.heard > 0) {
            for (i = 0; i < FINGERS && held[i].note; i++) {}
            if (i < FINGERS) { held[i].note = (int16_t)clamp((int32_t)(st.heard + 0.5f) + 12 * set.octave, 2, 127); held[i].key = BY_EAR + 1; held[i].kept = held[i].up = 1; held[i].hard = 0; }
        }
    } else for (i = 0; i < FINGERS; i++) if (held[i].note && held[i].kept) { held[i].kept = 0; if (held[i].up) { held[i].up = 0; rec_up(held[i].key, now); } }
}
static void arm_tick(uint32_t now)
{
    if (rec.arm == 2) { if ((int32_t)(now - rec.start) >= 0) { seq_run(1); rec_begin(); } return; }
    if (rec.arm) {
        float d = st.clock - rec.clock;
        if (d < -TOY_CLOCK / 2) d += TOY_CLOCK;
        rec.clock = st.clock; rec.left -= d;
        if (rec.left <= 0.02f && round_at(rec.to) < 0.5f * round_len(rec.to)) rec_begin();             /* (never a hair before the round) */
        else if (now >= ui.say_until || rec.told) {          /* far off: small, at the top; the last four beats are large (rec_marks) */
            if (count_in(now) > 4) { tell("REC IN", count_in(now), ""); rec.told = 1; } else if (rec.told) { ui.say_until = 0; rec.told = 0; }
        }
    }
}
static uint32_t held_n;
static void rec_key(int32_t note, int32_t key) 
{
    const uint32_t now = plat_ms();
    int32_t i;
    for (i = 0; i < FINGERS && held[i].note && held[i].key != key; i++) {}
    if (i < FINGERS) { held[i].note = (int16_t)clamp(note, 2, 127); held[i].key = (int16_t)key; held[i].kept = held[i].up = 0; held[i].hard = hard_; held[i].at = ++held_n; }
    if (rec.arm && rec.to != LONG_T) {                       /* a hair before the first step: it is meant for that */
        const float left = till_rec(now) / PACE[sq.pace[rec.to]].pace;
        if (left < 0.5f && left * step_ms(rec.to) < 150) { rec_over(); note_down(note, key, -left, now); }
    } else if (rec.on) {
        const float at = rec.to == LONG_T ? 0 : loop_at(rec.to);
        if (at >= 0) note_down(note, key, at, now);
    }
}
#define EAR_SOON 200u                    /* it sounds, but stays nowhere: after so long that is a note too */
static void pen_draw(float h)            /* where it is now: a point for each quarter of a step since the last look */
{
    const float x = (st.loop_at[rec.to] - (float)EAR_LAG / step_ms(rec.to)) * 4, note = (h + 12.0f * (float)set.octave) * 32, d = x - pen_at;
    int32_t i;
    if (d > 0 && d < 16) for (i = (int32_t)(pen_at + 65) - 64; (float)i <= x; i++) if (i >= 0 && i < TOY_LINE) pen[i] = (uint16_t)clamp((int32_t)(pen_note + (note - pen_note) * ((float)i - pen_at) / d + 0.5f), 1, 0xFFF);
    pen_at = x; pen_note = note;
}
static void ear_tick(uint32_t now)       /* the Otamatone's notes, as if they were keys */
{
    const float h = st.heard;
    int32_t i, note, was = -1;
    if (h <= 0) { if (rec.heard > 0 && now - rec.seen > EAR_GAP) { rec.heard = 0; rec.moves = 0; pen_at = -1000; note_up(BY_EAR, rec.seen); } return; }
    rec.seen = now;
    pen_draw(h);
    for (i = 0; i < FINGERS; i++) if (rec.down[i].note && rec.down[i].key == BY_EAR) was = i;
    if (rec.heard > 0 && rec.moves && was < 0 && now - rec.set_out > EAR_SOON) {}            /* (on and on: from here on it is this one, and the pitch goes its way) */
    else if (rec.heard <= 0 || fm_fabsf(h - rec.heard) > 0.25f) { /* it begins, or it moves: where it stays is a note, from where it set out */
        rec.heard = h; rec.heard_at = now;
        if (!rec.moves) {
            rec.moves = 1; rec.set_out = now - EAR_LAG; rec.from = st.loop_at[rec.to] - (float)EAR_LAG / step_ms(rec.to);       /* (below 0: it was there as the round began) */
        }
        return;
    }
    else if (!rec.moves || now - rec.heard_at < EAR_SURE) return;
    rec.moves = 0; rec.heard = h;
    note = clamp((int32_t)(h + 0.5f) + 12 * set.octave, 2, 127);
    if (was >= 0 && fm_fabsf(h + (float)(12 * set.octave) - (float)rec.down[was].note) < 0.7f) return;       /* (a vibrato is no other note) */
    goes_on_ = was >= 0;
    note_down(note, BY_EAR, rec.from, rec.set_out);
    goes_on_ = 0;
    if (was >= 0) for (i = 0; i < FINGERS; i++) if (rec.down[i].note && rec.down[i].key == BY_EAR) rec.down[i].goes = 1;
}
static void knobs_tick(void)             /* what is turned goes in where it is turned; before that, the round begins as it was */
{
    loop_t *const q = &sq.loop[rec.to];
    const int32_t at = (int32_t)st.loop_at[rec.to] % steps(rec.to);
    int32_t v[MOVE_N], k;
    knobs_now(v);
    if (!begun(rec.to)) { memcpy(rec.knob, v, sizeof v); return; }               /* (the first note takes them as they are) */
    for (k = 0; k < MOVE_N; k++) if (v[k] != rec.knob[k]) {
        if (!(q->moved >> k & 1) && at) q->move[k][0] = (uint8_t)rec.knob[k];
        q->move[k][at] = (uint8_t)v[k];
        __asm__ volatile("" ::: "memory");
        q->moved |= (uint8_t)(1 << k);
        rec.knob[k] = v[k];
    }
}
static void rec_end(void)                /* what is still held ends here */
{
    const uint32_t now = plat_ms();
    int32_t i;
    if (!rec.on && !rec.arm) return;
    if (rec.on && rec.to == LONG_T) long_end();
    for (i = 0; i < FINGERS; i++) if (rec.down[i].note) note_done(i, now);
    clicks_now(COUNT_NONE);
    rec.arm = rec.over = 0; rec.heard = 0; rec.moves = 0; rec.on = 0;
}
static int rec_lost(void)                /* another preset: what is being recorded keeps the one before */
{
    if (rec.on && rec.to == LONG_T) { rec_end(); return 1; }
    if (rec.to == LONG_T || !kept[rec.to].follow) return 0;
    rec_end();
    kept[rec.to].follow = 0;
    return 1;
}
static void loops_need(void)             /* which of them need their effects: those that have notes, and are not dry */
{
    int32_t q, any = 0;
    for (q = 0; q < TOY_LOOPS; q++) {
        const int is = begun(q);
        uint8_t on;
        while (ctl.loop_way[q].arp && !sq.loop[q].gone && sq.loop[q].n < TOY_LANES / 2 && sq.loop[q].n < most(q)) more(q);        /* (an arp's notes ring on into each other) */
        if ((!rec.on && !rec.arm) || !is) kept[q].follow = 0;
        on = is && !kept[q].dry && has_fx(&kept[q].p, kept[q].share);
        any |= on != kept[q].on;
        kept[q].on = on;
        if (on && kept[q].follow && !same_mix(1 + q, TR_YOU)) {                  /* elsewhere than you, so it needs effects of its own: no room, and it is where you are */
            preset_get(&kept[q].p); kept[q].share = fx_share;
            if (!ways_ok(1)) {
                any = 1;
                if (!split) as_yours(q);
                else { kept[q].dry = 1; kept[q].on = 0; app_shout("NO ROOM FOR ITS", "EFFECTS"); }                   /* (it cannot share yours: you are in the Otamatone, it is here) */
            }
        }
    }
    if (any) apply();
}
static void rec_tick(uint32_t now)
{
    static int played;
    int32_t i;
    if (run_at && (int32_t)(now - run_at) >= 0) run_now();
    if (loops_play() != played) { played = !played; (void)loops_turn(); apply(); }                     /* (the memory is theirs, or yours) */
    for (i = 0; i < FINGERS; i++) if (rec.wait[i].note && (int32_t)(now - rec.wait[i].due) >= 0) put_wait(i);
    loops_need();
    if (lg.begins) { toy_status(&st); long_wait(); }
    if (!rec.on && !rec.arm) return;
    if (rec.to == LONG_T) {
        toy_status(&st);
        arm_tick(now);
        if (!rec.on) return;
        if (set.sound != lng.p.sound) { rec_end(); app_shout("NEW SOUND:", "REC OFF"); return; }
        if (st.clock >= 0) long_tick(now);
        if (lg.full) { rec_end(); app_shout("LONG IS FULL:", "ALL KEPT"); long_switch(1); }
        return;
    }
    if (begun(rec.to) && !rec.over && set.sound != ctl.loop_as[rec.to].sound) { rec_end(); app_shout("NEW SOUND:", "REC OFF"); return; }            /* (a loop has one) */
    toy_status(&st);
    arm_tick(now);
    if (rec.on && st.clock >= 0) {       /* the round is over */
        const float was = rec.pos;
        rec.pos = round_at(rec.to);
        if (rec.pos < was - 0.5f) { round_over = 1; rec_end(); round_over = 0; app_shout("REC DONE:", "JAM"); return; }
    }
    if (rec.on && st.loop_at[rec.to] >= 0) { ear_tick(now); knobs_tick(); }
}
static void rec_flush(void)              /* nothing is left waiting: before what they mean changes */
{
    const uint32_t now = plat_ms();
    int32_t i;
    for (i = 0; i < FINGERS; i++) if (rec.down[i].note) note_done(i, now);
    for (i = 0; i < FINGERS; i++) if (rec.wait[i].note) put_wait(i);
}
/* the loop REC is for: the one in hand on its page; else one with your instrument and your effects, or an empty one, or one with your instrument.
 * -1: both are taken by others */
static int32_t rec_for(void)
{
    preset_t you;
    int32_t q;
    preset_get(&you);
    if (ui.page == PG_TRK && sq.sel == 1 + LONG_T) return LONG_T;
    if ((ui.page == PG_TRK || (ui.page == PG_MIX && sq.strip == sq.sel)) && sq.sel && sq.sel <= TOY_LOOPS && (!begun(sq.sel - 1) || ctl.loop_as[sq.sel - 1].sound == set.sound)) return sq.sel - 1;
    for (q = 0; q < TOY_LOOPS; q++) if (begun(q) && ctl.loop_as[q].sound == set.sound && same_kind(&kept[q].p, &you)) return q;
    for (q = 0; q < TOY_LOOPS; q++) if (!begun(q)) return q;
    for (q = 0; q < TOY_LOOPS; q++) if (ctl.loop_as[q].sound == set.sound) return q;
    return -1;
}
static void loop_gone(int32_t q)         /* emptied, and silent at once */
{
    const int32_t set_ = plan.via[1 + q], other = plan.via[2 - q];
    int32_t i, k;
    for (i = 0; i < FINGERS; i++) { if (rec.wait[i].to == q) rec.wait[i].note = 0; if (rec.to == q) rec.down[i].note = 0; }
    loop_none(q); seq_out();
    kept[q].on = kept[q].follow = 0;
    if (!begun(!q)) jam_from = 0;        /* (what comes now is another) */
    if (set_ < (int32_t)TOY_PAST && set_ == plan.via[0] && set_ != other) {      /* its echoes are in your effects: you get new ones */
        for (k = 0; k == set_ || k == other; k++) {}
        plan.via[0] = (uint8_t)k;
        memset(plan.room[k], 0, sizeof plan.room[k]);
    }
    apply();
}
/* REC while they play: from the loop's next beginning that leaves time for the four clicks */
static void rec_wait(int32_t q)
{
    const int is = q == LONG_T || begun(q);
    const float len = is ? round_len(q) : fm_minf(round_len(q), TOY_STEPS);            /* (nothing there yet: it need not wait longer than for the beat's own beginning, however slow it is) */
    const float at = is ? round_at(q) : st.clock - len * (float)(int32_t)(st.clock / len);
    rec.left = len - at;
    while (rec.left < 15.5f) rec.left += len;
    rec.clock = st.clock;
    ctl.count_at = (int32_t)(st.clock + rec.left + 0.5f) % TOY_CLOCK;
    if (!is) { sq.from[q] = (int16_t)ctl.count_at; seq_out(); }
    rec.arm = 1; rec.told = 0;
    clicks_now(COUNT_TILL);
}
static void rec_go(int32_t q)
{
    rec.to = (uint8_t)q; sq.sel = (uint8_t)(1 + q); ui.hot = -1;
    app_say("REC", ROW_N[1 + q]);
    toy_status(&st);
    if (!sq.on || st.clock < 0) {        /* a bar to get ready, and they all begin */
        const uint32_t now = plat_ms();
        if (q < TOY_LOOPS) sq.from[q] = 0;
        seq_out();
        if (!synced()) beat_now(BEAT_HERE);
        {   /* (with a MIDI clock: on its beats. One just gone by is the first, else the next) */
            const uint32_t late = synced() && now - clk.beat_ms > 60u;
            rec.start = (synced() ? clk.beat_ms : now) + (240000u + (late ? 60000u : 0u)) / (uint32_t)tempo_now();
            clicks_now(late ? COUNT_BEAT : COUNT_NOW);
        }
        rec.arm = 2;
        return;
    }
    rec_wait(q);
}
/* the row (or strip) in front of you, if you turned to it */
static int row_mine(void) { return rec.row && ((ui.page == PG_TRK && sq.sel == rec.row) || (ui.page == PG_MIX && sq.strip == rec.row)); }
/* where REC goes, or what it does now goes: the label on the main screen; -1: nowhere, both loops have other sounds */
static int32_t rec_at(void) { return rec.on || rec.arm ? rec.to : rec.next ? rec.next - 1 : rec.mine ? rec.mine - 1 : rec_for(); }
static void rec_press(void)
{
    int32_t q;
    if (rec.on || rec.arm) {
        const int was = rec.on;
        rec_end();
        if (was && rec.to == LONG_T && sq.on && long_has()) { long_switch(1); app_shout("LONG PLAYS:", "NEXT ROUND"); }      /* (by itself) */
        else app_shout(was ? "REC OFF:" : "REC", was ? "JAM" : "OFF");
        return;
    }
    if (lng_now) { long_warn(); return; }
    if (row_mine()) rec.mine = rec.row;
    q = rec.next ? rec.next - 1 : rec.mine ? rec.mine - 1 : rec_for();
    if (q == LONG_T && long_has()) { app_shout("LONG TAKEN:", "HOLD REC + EDIT"); return; }                /* (never over it) */
    if (!rec.next && rec.mine && q != LONG_T && begun(q) && ctl.loop_as[q].sound != set.sound) { app_shout(q ? "LOOP 2 TAKEN:" : "LOOP 1 TAKEN:", "HOLD REC + EDIT"); return; }          /* (nor over this, unless you say so there) */
    rec.next = 0; lg.begins = 0;
    if (q < 0) { app_shout("FULL:", "HOLD REC"); return; }                   /* (and neither sounds as you do) */
    if (lng.on && q != LONG_T) { lng.on = 0; rec_go(q); app_say("LONG IS OFF", ""); } else rec_go(q);              /* (else it would play, and you could not) */
    rec.over = q != LONG_T && begun(q) && ctl.loop_as[q].sound != set.sound;
}
/* REC held: a box. The loop in hand there */
static void rec_hold(void) { const int32_t q = rec_for(); rec.pick = (uint8_t)(rec.next ? rec.next - 1 : rec.on || rec.arm ? rec.to : row_mine() ? rec.row - 1 : rec.mine ? rec.mine - 1 : sq.sel ? sq.sel - 1 : q < 0 ? 0 : q); }
static void rec_pick(int32_t e)          /* the next REC goes there, whatever it has */
{
    rec.pick = (uint8_t)clamp(rec.pick + (e > 0 ? 1 : -1), 0, LONG_T); rec.mine = rec.next = (uint8_t)(rec.pick + 1); rec.row = 0; ui.used = 1;
    if (!rec.on && !rec.arm) sq.sel = rec.next;
    speak(ROW_N[rec.next]);
}
static void loop_clear(void)             /* EDIT in REC's box */
{
    const int32_t q = rec.pick;
    if (rec.to == q) rec_end();
    if (q == LONG_T) { if (lng_now) long_go(0, 0); long_none(); } else { if (jam_from) sq.loop[q].len = 16; loop_gone(q); }      /* (a slot's length goes with it; your own stays) */
    app_shout(ROW_N[1 + q], "EMPTY");
}
static void play_press(void)
{
    rec_end(); rec_flush();
    seq_run(!sq.on);
    app_say(sq.on ? "PLAY" : "STOP", "");
}
/* ------------------------------------------------------- the page --- */
static const char *seq_plays(int32_t t) { return t == 1 + LONG_T ? long_has() ? SOUND_N[lng.p.sound] : rec.to == LONG_T && rec.on ? "RECORDING" : "EMPTY" : !t ? BEAT[sq.drums].n : has_loop(t - 1) ? SOUND_N[ctl.loop_as[t - 1].sound] : "EMPTY"; }
static int goes_on(const lane_t *l, int32_t all) { int32_t i; for (i = 1; i < all && l->cell[i] == 1; i++) {} return i == all && l->cell[0] > 1 && l->stop[all - 1] == TO_NEXT; }      /* (one note without an end) */
static void len_turn(int32_t q, int32_t up)                  /* 16, 32 or 64 steps. Twice as long: if there is nothing there yet, it goes on as it began */
{
    loop_t *const p = &sq.loop[q];
    const int32_t was = steps(q);
    int32_t k, i, any = 0;
    char t[16];
    rec_flush();
    if (up > 0 && was < TOY_STEPS) {
        for (k = 0; k < p->n; k++) for (i = was; i < 2 * was; i++) any |= lane(q, k)->cell[i] > 1;
        if (!any) {
            for (k = 0; k < p->n; k++) { lane_t *const l = lane(q, k); const int on = goes_on(l, was); memcpy(l->cell + was, l->cell, (uint32_t)was); memcpy(l->late + was, l->late, (uint32_t)was); memcpy(l->stop + was, l->stop, (uint32_t)was); if (on) l->cell[was] = 1; }
            for (k = 0; k < MOVE_N; k++) memcpy(p->move[k] + was, p->move[k], (uint32_t)was);
            memcpy(sq.line[q] + 4 * was, sq.line[q], 8u * (uint32_t)was);
        }
    }
    if (up < 0 && was > 16) for (k = 0; k < p->n; k++) if (goes_on(lane(q, k), was)) lane(q, k)->stop[was / 2 - 1] = TO_NEXT;
    p->len = (uint8_t)clamp(up > 0 ? was * 2 : was / 2, 16, TOY_STEPS);
    if (rec.arm == 1 && rec.to == q) rec_wait(q);
    number(t, "", steps(q)); text_cat(t, " STEPS");
    app_say(t, "");
}
static uint8_t room_need(void) { int32_t t, any = sq.drums && mx.wet[TR_DRUMS]; for (t = 1; t < TR_N; t++) any |= *wet_of(t); return any != 0; }
static void drums_room(void)             /* the mixer's reverb has a piece of the effects' memory, while anything goes there */
{
    const uint8_t was = room_on;
    room_on = room_need();
    if (room_on == was) return;
    if (room_on && !ways_ok(1)) { room_on = 0; mx.wet[TR_DRUMS] = 0; app_shout("NO ROOM FOR", "REVERB"); refused = 1; }
    apply();
}
/* the mixer's knobs: K1 PAN, K2 VOLUME, K3 the reverb's SIZE, K4 REVERB: how much goes there. What there is no room for stays as it was */
static void mix_knob(int32_t t, int32_t k, int32_t e)
{
    static uint32_t mid;                 /* a pan stays in the middle for a moment, however fast it is turned */
    const __typeof__(mx) was = mx;
    const uint8_t was_wet = lng.wet;
    const int8_t was_pan = lng.pan;
    const uint8_t on = room_on;
    ui.hot = (int8_t)k;
    if (k == 1) { step(vol_of(t), turned(e), 100); tell("VOLUME", *vol_of(t), ""); speak("VOLUME"); }
    else if (k == 2) { step(&mx.size, turned(e), 100); tell("REVERB SIZE", mx.size, ""); speak("SIZE"); }
    else {
        if (k) { step(wet_of(t), turned(e), 100); tell("REVERB", *wet_of(t), ""); speak("REVERB"); }
        else {
            const int32_t t_ = t, p = *pan_of(t), to = clamp(p + turned(e), -100, 100);
            if (!p && mid && (int32_t)(plat_ms() - mid) < 250) return;
            mid = 0;
            *pan_of(t) = (int8_t)((p < 0) != (to < 0) && p && to ? 0 : to);
            if (p && !*pan_of(t)) mid = plat_ms() | 1u;
            { char t[8]; const int32_t v = *pan_of(t_); number(t, v < 0 ? "L " : "R ", v < 0 ? -v : v); told("PAN", v ? t : "CENTER"); }
            speak("PAN");
        }
        room_on = room_need();
        mx_turned = plat_ms() | 1u;
        if (t != TR_DRUMS || room_on != on) {
            if (!ways_ok(1)) {
                mx = was; room_on = on; lng.wet = was_wet; lng.pan = was_pan;
                app_shout("NO ROOM FOR", k ? "REVERB" : "ITS OWN PAN"); refused = 1;
                return;
            }
            apply();
        }
    }
    seq_out();
}
static void mix_tick(void) { if (mx_turned && (int32_t)(plat_ms() - mx_turned) > 800) { mx_turned = 0; apply(); } }
static void seq_knob(int32_t k, int32_t e)
{
    const int32_t up = e > 0 ? 1 : -1, q = sq.sel - 1;
    ui.hot = (int8_t)k;
    if (q == LONG_T) {                   /* K1: on or off; K2 how loud */
        if (!k) long_switch(up > 0);
        else if (k == 1 && long_has()) { step(&lng.vol, turned(e), 100); tell("VOLUME", lng.vol, ""); speak("VOLUME"); seq_out(); }
        return;
    }
    if (k == 1 || (k == 3 && q < 0)) { mix_knob(sq.sel, k, e); return; }
    if (q < 0) {
        if (k) { tempo_turn(e); return; }
        sq.drums = beat_which(along(beat_place(), beats(), e));
        /* it brings its tempo, until you have set one, or there is a loop: then that stays */
        if (BEAT[sq.drums].bpm && !taps.yours && !synced() && !begun(0) && !begun(1)) { set.tempo = BEAT[sq.drums].bpm; changed(); }
        drums_room();
        speak(seq_plays(0));
    } else if (k == 2) {
        rec_flush();
        step(&sq.pace[q], up, NPACE - 1);
        if (rec.arm == 1 && rec.to == q) { seq_out(); toy_status(&st); rec_wait(q); }
        speak(PACE[sq.pace[q]].n);
    } else if (!k) len_turn(q, up);
    else { sq.free[q] = up > 0; app_say(sq.free[q] ? "REC: AS YOU PLAY" : "REC: ON THE STEPS", ""); }
    seq_out();
}
static void dm_open(void);
static void seq_edit(void)
{
    if (!sq.sel) { dm_open(); return; }
    if (sq.sel > TOY_LOOPS || !begun(sq.sel - 1)) return;
    {
        const int32_t q = sq.sel - 1;
        kept[q].dry = !kept[q].dry;
        kept[q].on = begun(q) && !kept[q].dry && has_fx(&kept[q].p, kept[q].share);
        if (kept[q].on && !ways_ok(1)) { kept[q].dry = 1; kept[q].on = 0; app_shout("NO ROOM FOR ITS", "EFFECTS"); return; }
        apply();
    }
    speak(kept[sq.sel - 1].dry ? "NO EFFECTS" : "WITH EFFECTS");
}
static uint32_t seq_keys(void)           /* the keys the loop in hand plays now */
{
    const int32_t q = sq.sel - 1;
    uint32_t m = 0;
    int32_t k, i, n;
    if (q < 0 || q >= TOY_LOOPS || st.loop_at[q] < 0) return 0;
    for (k = 0; k < TOY_LANES; k++) if (st.loop_on[q] >> k & 1) {
        const uint8_t *p = lane(q, k)->cell;
        i = (int32_t)st.loop_at[q] % steps(q);
        for (n = 0; n < steps(q) && p[i] == 1; n++) i = i ? i - 1 : steps(q) - 1;
        i = (p[i] & 127) - 53 - 12 * set.octave;
        if (i >= 0 && i < NKEYS) m |= 1u << i;
    }
    return m;
}
