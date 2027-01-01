/* SPDX-License-Identifier: GPL-3.0-only */
/* The drum machine: a beat of your own, MY BEAT. EDIT on the SEQ page, the drums chosen, goes there and back.
 * The white keys are the 16 steps of the bar in sight: a tap on an empty one is a loud hit, then soft, then none. Held: K1 HITS, so many in that one step (or, SLOW, in two), K2 SHAPE: which way they go, K3 CHANCE: how
 * often it comes, K4 WHEN: in which rounds, SELECT NUDGE: a little early or late. While they stand you hear what you set.
 * The first six black keys strike a drum, and choose it; SELECT chooses too. K1 which BAR, K2 the drum's VOLUME, K3 its SOUND, out of any beat, K4 its TUNE.
 * EDIT held: a box. K1 COPY this bar to all four, this drum's or all of them, K2 (or a white key) a LENGTH of its own for the drum.
 * The beats that are built in stay as they are: the first change makes a copy of the one that plays. There is one MY BEAT; it is saved in a slot together with the loops (jams.c) */
static own_t own;
static struct { uint8_t row, bar, held, turned, fresh, copy; uint32_t at, asked, hand; } dm;        /* held: the step whose key is down, + 1 (the last of them); since then; turned: a knob was, meanwhile; fresh: the hit was made by this very press; copy: chosen in EDIT's box, COPY_*; asked: REPLACE MY BEAT? */
static uint32_t dm_down;                 /* the steps whose keys are down, a bit each */
static const char *const DRUM_ROW[TOY_DRUMS] = {"KICK", "SNARE", "HAT", "OPEN", "PERC", "CRASH"}, *const SHAPE_TXT[SHAPE_N] = {"EVEN", "RISING", "FALLING"},
    *const CHANCE_TXT[CHANCE_N] = {"100 %", "75 %", "50 %", "25 %"}, *const WHEN_TXT[WHEN_N] = {"ALWAYS", "FIRST", "1 OF 2", "2 OF 2", "1 OF 4", "2 OF 4", "3 OF 4", "4 OF 4"};
enum { COPY_NO, COPY_THIS, COPY_ALL, COPY_N };
static const char *const COPY_TXT[COPY_N] = {"NO", "THIS DRUM", "ALL DRUMS"};
/* the beats as K1 goes through them: none, yours if there is one, and those built in */
static int32_t beats(void) { return DRUM_OWN + (own.on != 0); }
static int32_t beat_place(void) { return !sq.drums ? 0 : sq.drums == DRUM_OWN ? 1 : sq.drums + (own.on != 0); }
static uint8_t beat_which(int32_t i) { return (uint8_t)(!i ? DRUM_OFF : !own.on ? i : i == 1 ? DRUM_OWN : i - 1); }
static int32_t beat_level(int32_t j, int32_t i)              /* what drum j does at step i of the 64: 0 .. 3 */
{
    int32_t h;
    if (sq.drums == DRUM_OWN) return own_get(own.hit[j], i);
    h = toy_beat(sq.drums, j, i);
    return h > 80 ? 3 : h > 50 ? 2 : h > 0;
}
static int32_t dm_len(int32_t j) { return sq.drums == DRUM_OWN ? own.len[j] & 31 : 0; }        /* 0: as the others */
static int32_t dm_cell(int32_t j, int32_t i) { return 16 * (dm_len(j) ? own.len[j] >> 5 : dm.bar) + i; }            /* the step i in sight is that one of the 64 */
static void dm_struck(uint32_t how) { __asm__ volatile("" ::: "memory"); *(volatile uint32_t *)&ctl.strike = ((ctl.strike >> 10) + 1u) << 10 | how; }
static void dm_strike(int32_t j) { dm_struck(TOY_STRIKE(j, 3, 1, 0, 0)); }
static const struct { uint8_t n, slow; const char *s; } HITS[6] = {{1, 0, "1"}, {2, 0, "2"}, {3, 0, "3"}, {4, 0, "4"}, {3, 1, "3 SLOW"}, {4, 1, "4 SLOW"}};     /* as K1 turns */
static int32_t dm_roll(int32_t j, int32_t i, int32_t *shape)                     /* which of them that step has */
{
    int32_t n;
    return own_roll(&own, j, i, &n, shape) ? 1 + n : n - 1;
}
static void dm_hear(int32_t i)           /* they stand: that step of the drum in hand, as it is */
{
    const int32_t h = own_get(own.hit[dm.row], i);
    int32_t n, way;
    const int32_t slow = own_roll(&own, dm.row, i, &n, &way);
    if (!sq.on && h) dm_struck(TOY_STRIKE(dm.row, h, n, way, slow));
}
/* it is to be changed: is it yours? Another beat plays: a copy of it is, from now on. There is a MY BEAT already: once more, and it goes */
static int dm_yours(uint32_t wait)       /* (a knob gives many clicks: it must rest first) */
{
    const uint32_t now = plat_ms();
    if (sq.drums == DRUM_OWN) return 1;
    if (own.on) {
        const uint32_t since = now - dm.asked;
        if (!dm.asked || since > 3000u || since < wait) {
            dm.asked = now | 1u;
            app_shout("REPLACE MY BEAT?", "AGAIN: YES"); ui.say_until = ui.shout_until = now + 2000u;
            return 0;
        }
    }
    dm.asked = 0; ui.shout_until = ui.say_until = 0;
    toy_own_from(&own, sq.drums);
    __asm__ volatile("" ::: "memory");
    sq.drums = DRUM_OWN;
    seq_out();
    speak("MY BEAT");
    return 1;
}
static void beat_none(void) { memset(&own, 0, sizeof own); memset(&dm, 0, sizeof dm); ctl.own = &own; }
static void dm_open(void) { dm.held = 0; dm_down = 0; dm.asked = 0; page_go(PG_DRM); }
static void dm_row(int32_t j) { dm.row = (uint8_t)j; ui.hot = -1; }
/* a white key: which step, 0 .. 15; a black one: 16 + which; -1: none */
static int32_t dm_which(uint32_t key)
{
    uint32_t i, white = 0;
    for (i = 0; i < 16u && WHITE[i] != key; i++) white += WHITE[i] < key;
    return i < 16u ? (int32_t)i : 16 + (int32_t)(key - white);
}
static void dm_len_set(int32_t n)        /* 1 .. 16; 17: SAME */
{
    if (!dm_yours(700)) return;
    own.len[dm.row] = (uint8_t)(n > 16 ? 0 : n | (dm_len(dm.row) ? own.len[dm.row] >> 5 : dm.bar) << 5);
    speak(n > 16 ? "SAME" : "LENGTH");
}
static void dm_key(uint32_t key, int down)
{
    const int32_t w = dm_which(key), i = dm_cell(dm.row, w), box = ui.down == B_EDIT + 1;
    if (w >= 16) {                       /* strike it, and it is the one in hand */
        if (!down || w >= 16 + TOY_DRUMS) return;
        dm_row(w - 16); dm_strike(w - 16); speak(DRUM_ROW[w - 16]);
        return;
    }
    if (down) {
        if (box) { dm_len_set(w + 1); return; }
        if (dm_len(dm.row) && w >= dm_len(dm.row)) { app_say("IT ENDS BEFORE", ""); return; }
        dm.held = 0;
        if (!beat_level(dm.row, i)) {    /* an empty one: at once, so that it is heard as it comes round */
            if (!dm_yours(150)) return;
            own_roll_set(&own, dm.row, i, 1, 0, 0); own_set(own.chance[dm.row], i, 0); own.fine[dm.row][i] = 0;
            own_set(own.hit[dm.row], i, 3);
            dm.fresh = 1;
            dm_hear(i);
            speak("LOUD");
        } else dm.fresh = 0;
        dm.held = (uint8_t)(w + 1); dm.at = plat_ms(); dm.turned = 0; dm_down |= 1u << w;
        return;
    }
    if (!(dm_down >> w & 1u)) return;
    dm_down &= ~(1u << w);
    if (dm.held != w + 1) return;        /* (another came after: it was held for nothing) */
    dm.held = 0;
    if (dm.fresh || dm.turned || plat_ms() - dm.at >= 500u || !dm_yours(150)) return;            /* (held: only looked at) */
    own_set(own.hit[dm.row], i, own_get(own.hit[dm.row], i) == 1 ? 0 : 1);
    dm_hear(i);
    speak(own_get(own.hit[dm.row], i) ? "SOFT" : "OFF");
}
static int dm_holding(void) { return dm.held && (dm.turned || plat_ms() - dm.at >= 250u); }                /* (a tap does not make the page jump) */
static void signed_number(char *t, int32_t v);
static void dm_hold_turn(int32_t k, int32_t e)               /* a step held: K1 HITS, K2 SHAPE, K3 CHANCE, K4 WHEN, SELECT (4) NUDGE */
{
    static const uint8_t MOST[4] = {5, SHAPE_N - 1, CHANCE_N - 1, WHEN_N - 1};
    const int32_t j = dm.row, i = dm_cell(j, dm.held - 1), up = e > 0 ? 1 : -1;
    int32_t way, r;
    char t[8];
    uint8_t v;
    dm.turned = 1;
    if (!dm_yours(700)) return;
    ui.hot = (int8_t)k;
    if (k < 2) {
        r = dm_roll(j, i, &way);
        v = (uint8_t)(k ? way : r);
        step(&v, up, MOST[k]);
        if (k) way = v; else r = v;
        own_roll_set(&own, j, i, HITS[r].n, way, HITS[r].slow);
    } else if (k == 2) { v = (uint8_t)own_get(own.chance[j], i); step(&v, up, MOST[2]); own_set(own.chance[j], i, v); }
    else {
        v = (uint8_t)own_when(&own, j, i);
        if (k == 3) step(&v, up, MOST[3]);
        own_fine(&own, j, i, v, clamp(own_nudge(&own, j, i) + (k == 4 ? up : 0), -OWN_NUDGE, OWN_NUDGE));
    }
    if (k < 2) dm_hear(i);
    signed_number(t, own_nudge(&own, j, i));
    speak(!k ? HITS[v].s : k == 1 ? SHAPE_TXT[v] : k == 2 ? CHANCE_TXT[v] : k == 3 ? WHEN_TXT[v] : t);
}
static void signed_number(char *t, int32_t v) { number(t, v < 0 ? "-" : v ? "+" : "", v < 0 ? -v : v); }
static void dm_knob(int32_t k, int32_t e)
{
    char t[24];
    if (dm.held) { dm_hold_turn(k, e); return; }
    ui.hot = (int8_t)k;
    if (!k) { step(&dm.bar, e > 0 ? 1 : -1, 3); speak("BAR"); return; }
    if (!dm_yours(700)) return;
    if (k == 1) { step(&own.vol[dm.row], turned(e), 100); tell("VOLUME", own.vol[dm.row], ""); speak("VOLUME"); }
    else if (k == 2) { own.sound[dm.row] = (uint8_t)(1 + along(own.sound[dm.row] - 1, DRUM_OWN - 1, e)); speak(BEAT[own.sound[dm.row]].n); }
    else {
        step(&own.tune[dm.row], e > 0 ? 1 : -1, 2 * OWN_TUNE);
        text_cat((t[0] = 0, t), "TUNE "); signed_number(t + 5, own.tune[dm.row] - OWN_TUNE);
        app_say(t, "");
    }
    if (!sq.on) dm_strike(dm.row);       /* (nothing plays: so that it is heard) */
}
static void dm_box_turn(int32_t k, int32_t e)                /* EDIT held */
{
    ui.used = 1;
    if (k > 1) return;
    ui.hot = (int8_t)k;
    if (!dm_yours(700)) return;
    if (!k) { step(&dm.copy, e > 0 ? 1 : -1, COPY_N - 1); speak(COPY_TXT[dm.copy]); }
    else { const int32_t l = dm_len(dm.row); dm_len_set(clamp((l ? l : 17) + (e > 0 ? 1 : -1), 1, 17)); }
}
static void dm_let_go(void)              /* EDIT, held, is let go: the bar in sight goes into the others. (A drum with a length of its own has but one) */
{
    const int32_t which = dm.copy;
    int32_t j, b, k;
    dm.copy = COPY_NO;
    if (which == COPY_NO || sq.drums != DRUM_OWN) return;
    if (which == COPY_THIS && dm_len(dm.row)) { app_say("IT HAS ONE BAR", ""); return; }
    for (j = 0; j < TOY_DRUMS; j++) if (!dm_len(j) && (which == COPY_ALL || j == dm.row)) for (b = 0; b < 4; b++) if (b != dm.bar) {
        uint8_t *const all[4] = {own.hit[j], own.hits[j], own.shape[j], own.chance[j]};
        for (k = 0; k < 4; k++) memcpy(all[k] + 4 * b, all[k] + 4 * dm.bar, 4);
        memcpy(own.fine[j] + 16 * b, own.fine[j] + 16 * dm.bar, 16);
    }
    app_shout("COPIED TO", "ALL BARS");
}
static int32_t dm_at(int32_t j)          /* where drum j is in what is in sight, 0 .. 15; -1: elsewhere, or they stand */
{
    const int32_t l = dm_len(j), n = st.drum_n;
    if (n < 0) return -1;
    return l ? n % l : n / 16 % 4 == dm.bar ? n % 16 : -1;
}
static uint32_t dm_lights(void)          /* the keys: the steps of the drum in hand, the one it is at the other way round; and its own black key */
{
    const int32_t l = dm_len(dm.row), at = dm_at(dm.row);
    uint32_t m = 0, k;
    for (k = 0; k < NKEYS; k++) {
        const int32_t w = dm_which(k);
        if (w == 16 + dm.row || (w < (l ? l : 16) && (beat_level(dm.row, dm_cell(dm.row, w)) != 0) != (w == at))) m |= 1u << k;
    }
    return m;
}
