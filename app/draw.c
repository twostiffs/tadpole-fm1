/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen: the tadpole, the pages, the boxes, the start-up. */
/* --------------------------------------------------------------- drawing --- */
static struct { float t, open, bob, blink, wag, calm, hop, wave, lv, spin, need; uint32_t last, was, seed; int32_t intro; } an;      /* intro: how far the start-up is, one moment for all of a picture; -1: over; lv: how loud, for METER's lamp and INK's ring; need: METER's needle; spin: the ring turns */
static float near_to(float a, float b, float k) { return a + (b - a) * k; }
static float rnd(void) { an.seed = an.seed * 1664525u + 1013904223u; return (float)(an.seed >> 16) * (1.0f / 65536.0f); }

#include "themes.c"
static void text_mid(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text(x - text_w(f, s) / 2, y - pby, f, s, c); }

/* one face for all. The three waves have their wave for a mouth */
static void tadpole(float x, float y, float r)
{
    int32_t i;
    const int who = set.sound;
    const float line = 4.5f;
    body(x, y, r);
    for (i = -1; i <= 1; i += 2) {
        const float cx = x + r * .40f * (float)i, cy = y - r * .16f;
        if (an.blink > 0 || an.calm > 25) stick(cx - r * .12f, cy, cx + r * .12f, cy, line + .5f, EYES);
        else disc(cx, cy, r * .125f, INK, 1);
    }
    y += r * .40f;                       /* (the mouth: well under the eyes, however loud) */
    if (who == S_SINE || who == S_SQUARE || who == S_SAW || who == S_CHIP || who == S_ACID) {
        const float h = 3 + 5 * an.open, w = r * .38f;
        float ax = x - w, ay = y, bx, by;
        for (i = 1; i <= 16; i++) {
            const float u = (float)i / 8.0f + an.wave, q = u - (float)(int32_t)u;                /* two turns of it */
            bx = x - w + 2 * w * (float)i / 16.0f;
            by = y - h * (who == S_SINE ? fm_sinf(q * FM_TWO_PI) : who == S_SQUARE ? (q < .5f ? .8f : -.8f) : who == S_CHIP ? .6f * (float)(int32_t)(4 * q) - .9f : who == S_ACID ? .9f - 1.8f * q : 1.8f * q - .9f);
            if (i == 1 && an.wave > 0) { ax = bx; ay = by; continue; }
            if (who != S_SINE && fm_fabsf(by - ay) > h) { stick(ax, ay, ax, by, line, EYES); ay = by; }
            stick(ax, ay, bx, by, line, EYES);
            ax = bx; ay = by;
        }
    } else if (an.open < .06f)
        for (i = 0; i < 5; i++) {        /* a smile */
            const float q = -1 + (float)i * .4f, z = q + .4f;
            stick(x + r * .19f * q, y + r * .10f * (1 - q * q), x + r * .19f * z, y + r * .10f * (1 - z * z), line, EYES);
        }
    else oval(x, y + r * .06f, r * (.11f + .06f * an.open), r * (.05f + .13f * an.open), MOUTH);
}
static void anim(uint32_t now)
{
    float dt = fm_minf((float)(now - an.last) * 0.001f, 0.15f), to;
    an.last = now;
    an.t += dt;
    if (st.singing || ui.keys || now < ui.show_until) an.calm = 0; else an.calm += dt;
    to = st.singing ? fm_clampf(st.level * 1.6f, .25f, 1) : 0;
    an.open = near_to(an.open, to, to > an.open ? .6f : .35f);
    to = st.singing ? fm_clampf((st.note - 64) * -.9f, -14, 14) : 0;             /* up it goes with the note */
    an.bob = near_to(an.bob, to, .3f);
    an.wag += dt * (st.singing ? 13.0f : an.calm > 25 ? 1.2f : 3.5f);
    if (an.wag > FM_TWO_PI) an.wag -= FM_TWO_PI;
    if (an.blink > 0) an.blink -= dt;
    else if (rnd() < dt * .3f) an.blink = .13f;
    if ((uint32_t)set.sound != an.was) { an.was = (uint32_t)set.sound; an.hop = 1; }
    an.hop = fm_maxf(0, an.hop - dt * 3.2f);
    an.lv = near_to(an.lv, an.open, .5f);
    an.need = near_to(an.need, st.singing ? .15f + .8f * an.open + .05f * fm_sinf(an.t * 11) : 0, .3f);
    an.spin += dt * (st.singing ? 3.5f : .5f);
    if (an.spin > FM_TWO_PI / .12f) an.spin -= FM_TWO_PI / .12f;
    look_now();
}
/* LONG: how much room is left. As time, about: by how fast it has been filled so far */
static void time_left(char *t)
{
    const int32_t s = long_minutes();
    if (s >= 90) { number(t, "", (s + 30) / 60); text_cat(t, " MIN"); } else { number(t, "", s < 10 ? s : s / 10 * 10); text_cat(t, " SEC"); }
}
static int long_low(void) { return long_left() < LONG_N / 10; }
static int long_rec(void) { return rec.on && rec.to == LONG_T; }
static void long_label(void)             /* on the main screen, in the label's place, while it records */
{
    const int32_t w = 38 * long_left() / LONG_N;
    char t[12];
    pill(54, 7, 132, 25, PAPER);
    if (plat_ms() >> 8 & 3u) disc(69, 19.5f, 5.5f, REC_RED, 1);
    cv_rect(81, 13 - pby, 42, 13, INK); cv_rect(83, 15 - pby, 38, 9, PAPER);
    cv_rect(83, 15 - pby, w < 2 ? 2 : w, 9, long_low() ? REC_RED : INK);
    time_left(t);
    text_mid(152, 11, &FONT_B, t, INK);
}
/* the one label: the loop REC goes to, or what is missing. draw 0: only how wide it is, 0 there is none */
static int32_t label(uint32_t now, int draw)
{
    const int32_t q = rec_at();
    const char *s = q < 0 ? "LOOPS FULL" : ROW_N[1 + q];
    const int ota = set.out != OUT_FM1;
    uint16_t c = look.theme == TH_COMIC ? RGB(24, 122, 72) : ROW1, ink = ROW1T;
    int32_t w;
    if (long_rec() && now >= ui.say_until) { if (draw) long_label(); return 132; }
    if (now < ui.say_until) s = ui.say, c = PAPER, ink = INK;
    else if (ota && ui.card && !plat_usb_card_out()) s = "CARD HAS NO SPEAKER", c = PAPER, ink = INK;
    else if (ui.input_done && !ui.card && !st.singing && !ui.live && plat_usb_host_state() != USBH_OFF && (ota || now - ui.alone < 8000u))   /* (then you know) */
        s = ui.bad == 2 ? "NO MIC: 4-POLE PLUG?" : ui.bad ? "TRY ANOTHER CARD" : "PLUG IN SOUND CARD", c = PAPER, ink = INK;
    w = text_w(&FONT_B, s) + 24;
    if (draw) { pill(120 - w / 2, 8, w, 24, c); text_mid(120, 13, &FONT_B, s, ink); }
    return w;
}
static void bar_in(int32_t x, int32_t y, int32_t w, int32_t v, int hot, uint16_t bed, uint16_t fill)      /* v 0 .. 100; hot: it is in hand */
{
    const int32_t h = hot ? 14 : 10;
    if (hot) y -= 2;
    if (look.theme == TH_INK) { hand_cut(x - 2, y - 2, w + 4, h + 4, INK, 0); bed = SHEET; fill = INK; }         /* (so that both its ends are seen) */
    pill(x, y, w, h, bed);
    bar_fill(x, y, w, h, (float)(w * v) * 0.01f, fill);
}
static void bar(int32_t x, int32_t y, int32_t w, int32_t v, int hot) { bar_in(x, y, w, v, hot, BED, FILL); }
static void on_line(int32_t bit);
static void env_dots(int32_t at);
static int32_t knob_at(int32_t to);
static void arrows_at(int32_t x)         /* under a knob that chooses */
{
    pt_t a[3];
    a[0].x = x - 10; a[1].x = a[2].x = x - 4; a[0].y = 208; a[1].y = 202; a[2].y = 214; poly(a, 3, TXT, 1);
    a[0].x = x + 10; a[1].x = a[2].x = x + 4; poly(a, 3, TXT, 1);
}
static void arrows(void) { arrows_at(31); }                                      /* K1 */
/* EDIT's two choices, the one it is at marked */
static void two_pages(int32_t at)        /* FX has two: which this is */
{
    ring_draw(210, 17, 3.6f, 1.6f, TXT, 1); ring_draw(222, 17, 3.6f, 1.6f, TXT, 1);
    disc(210 + 12 * (float)at, 17, 4.2f, TXT, 1);
}
static void edit_line(int free)
{
    cv_text(32, 221 - pby, &FONT_B, "EDIT:", TXT);
    pill(free ? 146 : 73, 219, free ? 54 : 70, 19, ROW1);
    text_mid(108, 221, &FONT_B, "SYNCED", free ? TXT : ROW1T);
    text_mid(173, 221, &FONT_B, "FREE", free ? ROW1T : TXT);
}
/* the slicer: its steps as posts, as high as they are loud; a dot under the one it is at; the knobs */
static void seq_page(uint32_t now)
{
    static const char *const K[4] = {"PATTERN", "AMOUNT", "SPEED", "EDGE"};
    const slicer_t *q = &set.seq;
    const uint32_t s = seq_steps();
    const int on = slicing();
    const uint16_t post = on ? TXT : blend(GROUND, TXT, 90);                     /* (OFF: pale) */
    char t[28];
    int32_t k;
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : on ? "SLICER" : "SLICER: OFF", TXT);
    if (now >= ui.say_until) two_pages(1);
    for (k = 0; k < 16; k++) {
        const int32_t x = 9 + k * 14, h = k >= q->len ? 3 : s >> k & 1u ? 88 : 3 + 85 * (100 - q->amount) / 100;
        if (k < q->len) cv_rect(x, 38 - pby, 12, 88, BED);
        cv_rect(x, 126 - h - pby, 12, h, k >= q->len ? BED : post);
        if (k % 4 == 0) cv_rect(x, 129 - pby, 12, 2, TXT);
    }
    if (on) disc(15 + 14 * (float)st.step, 138, 4.5f, TXT, 1);
    t[0] = 0;
    text_cat(t, seq_pat() < 0 ? "YOUR OWN" : PAT[seq_pat()].n); text_cat(t, ", "); text_cat(t, STEP[q->rate].n);
    text_mid(120, 146, &FONT_B, on ? t : "TURN K1: ON", TXT);
    number(t, "SELECT: ", q->len); text_cat(t, q->len > 1 ? " STEPS" : " STEP");
    text_mid(120, 162, &FONT_B, t, TXT);
    for (k = 0; k < 4; k++) {
        text_mid(31 + k * 59, 180, &FONT_B, K[k], TXT);
        if (k) bar(6 + k * 59, 203, 50, k == 1 ? q->amount : k == 2 ? q->rate * 100 / (NSTEP - 1) : q->edge, ui.hot == k);
    }
    arrows();
    cv_text(16, 221 - pby, &FONT_B, "EDIT:", TXT);
    pill(q->after ? 146 : 55, 219, q->after ? 80 : 84, 19, ROW1);
    text_mid(97, 221, &FONT_B, "BEFORE FX", q->after ? TXT : ROW1T);
    text_mid(186, 221, &FONT_B, "AFTER FX", q->after ? ROW1T : TXT);
}
/* the envelope: its shape, and the knobs */
static void env_page(uint32_t now)
{
    const uint8_t *q = set.more.env;
    const float top = 48, low = 150, s = low - (low - top) * (float)q[2] * 0.01f, x1 = 14 + 2 + 0.55f * (float)q[0], x2 = x1 + 4 + 0.45f * (float)q[1], x3 = 172, x4 = x3 + 3 + 0.5f * (float)q[3];
    int32_t k, i;
    float x, y;
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : set.more.on & ON_ENV ? "AMP ENVELOPE" : "AMP ENVELOPE: OFF", TXT);
    if (now >= ui.say_until) env_dots(0);
    cv_rect(12, 152 - pby, 216, 2, TXT);
    stick(14, low, x1, top, 4, TXT);
    x = x1; y = top;
    for (i = 1; i <= 6; i++) {           /* (it falls fast, then slowly) */
        const float u = (float)i / 6, b = x1 + (x2 - x1) * u, c = s + (top - s) * (1 - u) * (1 - u);
        stick(x, y, b, c, 4, TXT); x = b; y = c;
    }
    stick(x, y, x3, s, 4, TXT);
    x = x3; y = s;
    for (i = 1; i <= 6; i++) {
        const float u = (float)i / 6, b = x3 + (x4 - x3) * u, c = low + (s - low) * (1 - u) * (1 - u);
        stick(x, y, b, c, 4, TXT); x = b; y = c;
    }
    for (k = 0; k < 4; k++) { text_mid(31 + k * 59, 180, &FONT_B, ENV_N[k], TXT); bar(6 + k * 59, 203, 50, q[k], ui.hot == k); }
    on_line(ON_ENV);
}
/* ACID's accents: the sixteenths of a bar, the accented ones higher, by as much as ACCENT says */
static void env_dots(int32_t at)
{
    int32_t k;
    if (set.sound != S_ACID) { two_pages(at); return; }
    for (k = 0; k < 3; k++) ring_draw(198 + 12 * (float)k, 17, 3.6f, 1.6f, TXT, 1);
    disc(198 + 12 * (float)at, 17, 4.2f, TXT, 1);
}
static void acc_page(uint32_t now)
{
    const uint32_t steps = acid_get(&set.more);
    int32_t k;
    text_mid(now < ui.say_until ? 120 : 110, 10, &FONT_B, now < ui.say_until ? ui.say : "ACCENTS", TXT);
    if (now >= ui.say_until) env_dots(2);
    for (k = 0; k < 16; k++) {
        const int32_t x = 9 + k * 14, a = steps >> k & 1u, h = 34 + (a ? 58 * set.v[S_ACID][1] / 100 : 0);
        cv_rect(x, 38 - pby, 12, 92, BED);
        cv_rect(x, 130 - h - pby, 12, h, a ? TXT : blend(BED, TXT, 90));
        if (k % 4 == 0) cv_rect(x, 133 - pby, 12, 2, TXT);
    }
    if (st.clock >= 0) disc(15 + 14 * (float)((int32_t)st.clock & 15), 142, 4.5f, TXT, 1);
    text_mid(120, 152, &FONT_B, "WHITE KEYS: ON, OFF", TXT);
    for (k = 0; k < 4; k++) {
        const int32_t to = k > 1 ? knob_to(k) : 0;
        text_mid(31 + k * 59, 180, &FONT_B, to ? (to - T_FX) % 3 ? FSET[set.pl[(to - T_FX) / 3].fx].n[(to - T_FX) % 3 - 1] : "AMOUNT" : k == 2 ? "CUTOFF" : k == 3 ? "RESO" : VSET[S_ACID].n[k], TXT);
        bar(6 + k * 59, 203, 50, to ? knob_at(to) : k == 2 ? set.cut : k == 3 ? set.reso : set.v[S_ACID][k], ui.hot == k);
    }
}
/* the filter's envelope: where the cutoff is, all the way; the dashes: CUTOFF as it is set, which it opens up to */
static float fen_y(float e) { return 150 - 1.02f * fm_maxf(0, (float)set.cut - (float)set.more.fen[3] * (1 - e)); }
static void fen_page(uint32_t now)
{
    const uint8_t *const q = set.more.fen;
    const float s = (float)q[2] * 0.01f, x1 = 16 + 0.55f * (float)q[0], x2 = x1 + 4 + 0.45f * (float)q[1], x3 = 172, x4 = x3 + 3 + 0.5f * (float)q[1];
    int32_t k, i;
    float x = 14, y = fen_y(0);
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : set.more.on & ON_FEN ? "FILTER ENVELOPE" : "FILTER ENV: OFF", TXT);
    if (now >= ui.say_until) env_dots(1);
    cv_rect(12, 152 - pby, 216, 2, TXT);
    for (i = 0; i < 18; i++) cv_rect(12 + 12 * i, (int32_t)fen_y(1) - !q[3] - pby, 6, 2, TXT);
    cv_text(228 - text_w(&FONT_B, "CUTOFF"), (int32_t)fen_y(1) - 18 - pby, &FONT_B, "CUTOFF", TXT);
    for (k = 0; k < 3; k++) {            /* up, down to SUSTAIN, and down again when the keys are let go */
        const float a = k == 0 ? 14 : k == 1 ? x1 : x3, w = k == 0 ? x1 - 14 : k == 1 ? x2 - x1 : x4 - x3;
        for (i = 1; i <= 8; i++) {
            const float u = (float)i / 8, v = (1 - u) * (1 - u), b = a + w * u, c = fen_y(k == 0 ? u : k == 1 ? s + (1 - s) * v : s * v);
            stick(x, y, b, c, 4, TXT); x = b; y = c;
        }
        if (k) { stick(x, y, k == 1 ? x3 : 226, y, 4, TXT); x = x3; }
    }
    for (k = 0; k < 4; k++) { text_mid(31 + k * 59, 180, &FONT_B, FEN_N[k], TXT); bar(6 + k * 59, 203, 50, q[k], ui.hot == k); }
    on_line(ON_FEN);
}
/* the arp: its notes as dots, the one that sounds bigger */
static void arp_page(uint32_t now)
{
    const more_t *q = &set.more;
    const int32_t way = arp_way(q), all = toy_arp_notes(arp_chord(q), q->oct), n = toy_arp_turn(way, all);
    const float gap = n > 1 ? fm_minf(20, 200.0f / (float)(n - 1)) : 0;
    char t[40];
    int32_t k;
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : q->on & ON_ARP ? "ARPEGGIO" : "ARPEGGIO: OFF", TXT);
    pill(30, 34, 180, 32, q->on & ON_ARP ? ROW1 : ROW0);
    t[0] = 0;
    if (!arp_chord(q)) { text_cat(t, "SCALE: "); (void)scale_text(t + 7); }      /* (which one: EDIT held, on the main screen) */
    text_mid(120, 43, &FONT_B, !(q->on & ON_ARP) ? "TURN K1: ON" : arp_chord(q) ? CHORD_TXT[arp_chord(q)] : t, q->on & ON_ARP ? ROW1T : ROW0T);
    for (k = 0; k < n; k++) {
        const int32_t h = way == ARP_RANDOM ? (k * (all % 5 ? 5 : 7) + 3) % all : toy_arp_at(way, all, k);
        const int at = st.arp && (st.arp - 1) % n == k;
        disc(120 + ((float)k - (float)(n - 1) * .5f) * gap, 132 - 52 * (float)h / (float)(all - 1), at ? fm_minf(7, .5f * gap + 1) : fm_minf(4, .4f * gap), q->on & ON_ARP ? TXT : blend(GROUND, TXT, 90), 1);
    }
    text_mid(120, 144, &FONT_B, ARP_NAME[way], TXT);
    t[0] = 0;
    text_cat(t, ARPS[q->rate].n); text_cat(t, q->oct == 1 ? ", 1 OCTAVE" : q->oct == 2 ? ", 2 OCTAVES" : ", 3 OCTAVES");
    text_mid(120, 160, &FONT_B, t, TXT);
    for (k = 0; k < 4; k++) {
        text_mid(31 + k * 59, 180, &FONT_B, ARP_K[k], TXT);
        if (k > 1) bar(6 + k * 59, 203, 50, k == 2 ? q->rate * 100 / (NARPS - 1) : (q->oct - 1) * 50, ui.hot == k);
    }
    arrows(); arrows_at(90);
    on_line(ON_ARP);
}
/* the simple sequencer: the beat and the two loops; below them the one in hand: a line for each drum; or the notes, high above low, and under them the
 * knobs that were turned */
static uint32_t load_now(uint32_t now)   /* how hard the chip works: the most in the last second or so, in per cent */
{
    static uint32_t load, at;
    if (now - at > 1000u) {
#ifdef PLAT_HOST
        load = (uint32_t)test_load;
#else
        load = rend_pk * 100u / BLOCK_TICKS;
#endif
        rend_pk = 0; at = now;
    }
    return load > 999u ? 999u : load;
}
static void rec_marks(uint32_t now)      /* over any page: a dot while it records; before that the beats till then, large */
{
    const int32_t n = count_in(now);
    int32_t k;
    char s[12];
    if (rec.on && (now >> 8 & 3u)) disc(20, ui.page == PG_HOME ? 40 : 16, 6, REC_RED, 1);
    if (st.thin) {                       /* too much to do: some notes are left out for now (dsp/toy.c thin_out) */
        const int32_t y = ui.page == PG_HOME ? 34 : 10;
        for (k = 0; k < 3; k++) cv_rect(214 + 6 * k, y + 4 * k - pby, 4, 12 - 4 * k, look.theme == TH_COMIC ? RGB(226, 42, 42) : TXT);
    }
    if (!n || n > 4) return;
    sheet_box(60, 62, 120, 88);          /* (it ends above the preset's name) */
    text_mid(120, 73, &FONT_B, "REC IN", INK);
    number(s, "", n);
    text_mid(120, 90, &FONT_L, s, INK);
    text_mid(120, 126, &FONT_B, ROW_N[1 + rec.to], INK);
}
static void shouted(uint32_t now)        /* what was just done, for a moment (app_shout) */
{
    char a[32];
    const felucca_font_t *F = &FONT_L;
    int32_t i, k, w;
    if (now >= ui.shout_until) return;
    for (i = 0; ui.say[i]; i++) a[i] = ui.say[i];
    a[i] = 0;
    k = ui.shout_at < i ? ui.shout_at : 0;
    if (text_w(&FONT_L, &a[k]) > 196) F = &FONT_B;
    w = text_w(F, &a[k]) + 36;
    if (k) { a[k - 1] = 0; if (text_w(&FONT_B, a) + 36 > w) w = text_w(&FONT_B, a) + 36; }
    if (w < 120) w = 120;
    sheet_box(120 - w / 2, 70, w, 80);   /* (it ends above the preset's name) */
    if (k) text_mid(120, 82, &FONT_B, a, INK);
    text_mid(120, (k ? 103 : 94) + (F == &FONT_B ? 8 : 0), F, &a[k], INK);
}
/* the mixer: the drums, the loops and you side by side; each its pan, its volume, and how much of it goes into the reverb they share */
static void mixer_page(uint32_t now)
{
    const char *const N[4] = {"DRUMS", "LOOP 1", "LOOP 2", lng_now ? "LONG" : "YOU"};
    static const char *const K[4] = {"PAN", "VOLUME", "SIZE", "REVERB"};
    const int32_t t = sq.strip, v = *pan_of(t);
    char s[12] = "CENTER";
    int32_t i;
    text_mid(120, 9, &FONT_B, now < ui.say_until ? ui.say : "MIXER", TXT);
    two_pages(1);
    for (i = 0; i < TR_N; i++) {
        const int32_t x = 7 + 58 * i, m = x + 25;
        const uint16_t c = i == t ? ROW1 : ROW0, ink = i == t ? ROW1T : ROW0T;
        const int32_t top = 84, tall = 58, y = top + tall - tall * *vol_of(i) / 100, pan = *pan_of(i);
        sheet_box(x, 30, 50, 138);
        cv_rect(x + 2, 32 - pby, 46, 134, c);
        text_mid(m, 37, &FONT_B, N[i], ink);
        /* where it is, from left to right */
        cv_rect(m - 18, 66 - pby, 36, 2, ink); cv_rect(m - 1, 62 - pby, 2, 10, ink);
        disc((float)m + 0.17f * (float)pan, 67, 6, ink, 1); disc((float)m + 0.17f * (float)pan, 67, 3.5f, c, 1);
        /* how loud */
        cv_rect(m - 2, top - pby, 4, tall, blend(c, ink, 90)); cv_rect(m - 2, y - pby, 4, top + tall - y, ink);
        pill(m - 13, y - 5, 26, 11, ink);
        /* how much of the reverb */
        cv_rect(m - 18, 155 - pby, 36, 5, blend(c, ink, 90)); cv_rect(m - 18, 155 - pby, 36 * *wet_of(i) / 100, 5, ink);
    }
    for (i = 0; i < 4; i++) text_mid(31 + i * 59, 179, &FONT_B, K[i], TXT);
    if (v) number(s, v < 0 ? "L " : "R ", v < 0 ? -v : v);
    text_mid(31, 200, &FONT_B, s, TXT);
    bar(65, 202, 50, *vol_of(t), ui.hot == 1);
    bar(124, 202, 50, mx.size, ui.hot == 2);
    bar(183, 202, 50, *wet_of(t), ui.hot == 3);
    { char p[24]; number(p, "HOLD EDIT: PUMP ", mx.pump); text_mid(120, 221, &FONT_B, p, TXT); }
}
static void padlock(int32_t x, int32_t y, uint16_t c, uint16_t hole)
{
    disc((float)x, (float)y, 9, c, 1); disc((float)x, (float)y, 5, hole, 1);
    cv_rect(x - 12, y + 1 - pby, 24, 17, c);
    disc((float)x, (float)y + 8, 3, hole, 1); cv_rect(x - 1, y + 8 - pby, 3, 7, hole);
}
static void lock_box(uint32_t now)       /* LONG plays, and a key was pressed */
{
    if (now >= ui.lock_until || !lng_now) return;
    sheet_box(18, 46, 204, 100);
    padlock(120, 63, INK, PAPER);
    text_mid(120, 86, &FONT_B, "KEYS ARE OFF", INK);
    text_mid(120, 102, &FONT_B, "WHILE LONG PLAYS", INK);
    text_mid(120, 124, &FONT_B, "PLAY: STOP", INK);
}
/* LONG's notes from tick a to b, high above low. The list has only how long after one another they are, so it is read from the beginning */
static void long_notes(float a, float b, int32_t x0, int32_t w, int32_t top, int32_t low)
{
    const float by = (float)w / (b - a);
    int32_t i, t = 0, lo = 127, hi = 0;
    for (i = 0; i < lng.n; i++) { const uint32_t v = lng.ev[i]; const int32_t q = take_what(v), n = q > 1 ? q : !q && (v & 4095u) && !(v & TAKE_REST) ? (int32_t)((v & 4095u) + 16) / 32 : 0; if (n) { if (n < lo) lo = n; if (n > hi) hi = n; } }
    for (i = 0; i < lng.n; i++) {
        const uint32_t v = lng.ev[i];
        const int32_t q = take_what(v), ear = !q && (v & 4095u) && !(v & TAKE_REST), n = q > 1 ? q : (int32_t)((v & 4095u) + 16) / 32;
        int32_t len, x, e;
        t += take_gap(v);
        if (q < 2 && !ear) continue;
        len = q > 1 ? v % 8192u == 8191u && long_rec() ? 48 : take_ticks(v) : i + 1 < lng.n ? take_gap(lng.ev[i + 1]) : 16;
        if ((float)(t + len) < a || (float)t >= b) continue;
        x = (int32_t)(((float)t - a) * by); e = (int32_t)(((float)(t + len) - a) * by);
        x = x < 0 ? 0 : x; e = e > w ? w : e;
        cv_rect(x0 + x, low - 4 - (hi > lo ? (low - 4 - top) * (n - lo) / (hi - lo) : (low - top) / 2) - pby, e - x < 2 ? 2 : e - x, 4, TXT);
    }
}
static void long_page(void)              /* its part of the SEQ page */
{
    enum { X = 24, W = 192 };
    const int recs = long_rec(), is = long_has();
    char t[24];
    int32_t i, s;
    if (is) {
        const float all = (float)(lng.len * TAKE_TICK);
        long_notes(0, all, X, W, 122, 158);
        cv_rect(X, 162 - pby, W, 1, TXT);
        if (lng_now && st.drum_n >= 0) { const int32_t at = X + W * ((st.drum_n - ctl.take_from) % lng.len) / lng.len; cv_rect(at, 120 - pby, 2, 42, TXT); disc((float)at + 1, 162, 4, TXT, 1); }
        text_mid(48, 179, &FONT_B, "LONG", TXT); text_mid(120, 179, &FONT_B, "VOLUME", TXT); text_mid(192, 179, &FONT_B, "LENGTH", TXT);
        pill(lng.on ? 50 : 14, 198, lng.on ? 28 : 34, 19, ROW1);              /* (OFF is to the left, as K1 turns) */
        text_mid(31, 200, &FONT_B, "OFF", lng.on ? TXT : ROW1T); text_mid(64, 200, &FONT_B, "ON", lng.on ? ROW1T : TXT);
        bar(95, 202, 50, lng.vol, ui.hot == 1);
        s = long_ms(lng.len) / 1000;
        number(t, "", s / 60); { char z[8]; number(z, s % 60 < 10 ? ":0" : ":", s % 60); text_cat(t, z); }
        text_mid(192, 200, &FONT_B, t, TXT);
        text_mid(120, 221, &FONT_B, lng_now ? "KEYS ARE OFF: LONG PLAYS" : !lng.on ? "YOU CAN PLAY" : lg.begins ? "IT COMES IN WITH THE LOOP" : "PLAY: HEAR IT", TXT);
        return;
    }
    if (recs) {                          /* the last bars go by */
        const float at = (float)long_at(0);
        long_notes(at - 128 * TAKE_TICK * (168 / 192.0f), at, X, 168, 122, 158);
        cv_rect(X + 170, 120 - pby, 2, 40, TXT);
    } else text_mid(120, 130, &FONT_B, "PRESS REC AND JAM", TXT);
    time_left(t); text_cat(t, " LEFT");
    text_mid(120, 166, &FONT_B, t, TXT);
    sheet_box(X, 188, W, 20);
    cv_rect(X + 4, 192 - pby, (W - 8) * long_left() / LONG_N, 12, recs && long_low() ? REC_RED : ROW1);
    for (i = 1; i < 5; i++) cv_rect(X + 4 + (W - 8) * i / 5 - 1, 192 - pby, 2, 12, PAPER);
    text_mid(120, 219, &FONT_B, recs ? "REC: STOP" : "SEQ AGAIN: MIXER", TXT);
}
static void looper_page(uint32_t now)
{
    enum { X = 24, W = 192, TOP = 118, LOW = 172 };
    static const char *const K[2][3] = {{"BEAT", "VOLUME", "TEMPO"}, {"STEPS", "VOLUME", "SPEED"}};
    const int32_t t = sq.sel, q = t - 1;
    int32_t i, k;
    char s[28];
    two_pages(0);
    number(s, synced() ? "MIDI " : "", tempo_now()); text_cat(s, " BPM");
    text_mid(120, 9, &FONT_B, now < ui.say_until ? ui.say : s, TXT);
    for (i = 0; i <= TOY_LOOPS + 1; i++) {
        const int32_t y = 28 + i * 22;
        const uint16_t ink = i == t ? ROW1T : ROW0T;
        const int beat = sq.on && (i > TOY_LOOPS ? lng_now && st.singing : i ? st.loop_on[i - 1] != 0 : on_beat()), off = i > TOY_LOOPS ? !long_has() || !lng.on : i ? !has_loop(i - 1) : !sq.drums;
        pill(8, y, 224, 20, i == t ? ROW1 : ROW0);
        cv_text(34, y + 3 - pby, &FONT_B, ROW_N[i], ink);
        cv_text(218 - text_w(&FONT_B, seq_plays(i)), y + 3 - pby, &FONT_B, seq_plays(i), ink);
        if (i > TOY_LOOPS && long_rec()) disc(22, (float)y + 10, 5.5f, REC_RED, 1);
        else if (!off) disc(22, (float)y + 10, beat ? 5.5f : 2.5f, ink, 1);
    }
    if (t > TOY_LOOPS) { long_page(); return; }
    if (!t) {
        if (!sq.drums) text_mid(120, 132, &FONT_B, "ONLY YOU AND THE LOOPS", TXT);
        else for (k = 0; k < 6; k++) for (i = 0; i < TOY_STEPS; i++) {
            const int32_t l = dm_len(k), h = beat_level(k, l ? own_step(&own, k, i) : i);
            if (h) cv_rect(X + 3 * i, 161 - 9 * k - pby, 2, 1 + 2 * h, TXT);
        }
        for (i = 0; i < 4; i++) cv_rect(X + 48 * i, LOW - pby, 46, 1, TXT);
        if (sq.drums && st.drum_at >= 0) cv_rect(X + (int32_t)(3 * st.drum_at), TOP - pby, 2, LOW - TOP, TXT);
    } else {
        const loop_t *p = &sq.loop[q];
        const int32_t all = steps(q), w = W / all, low = p->moved ? 152 : 165, tall = low - TOP - 5;
        int32_t lo = 127, hi = 0, len, on = has_loop(q);
        for (k = 0; k < p->n; k++) for (i = 0; i < all; i++) { const int32_t v = lane(q, k)->cell[i] & 127; if (v > 1) { if (v < lo) lo = v; if (v > hi) hi = v; } }
        for (k = 0; k < p->n; k++) {
            const lane_t *const p = lane(q, k);
            int32_t v = 0;
            for (i = all - 1; i > 0 && p->cell[i] == 1; i--) {}
            if (p->cell[all - 1]) v = p->cell[i] & 127; /* (one that goes on from the loop's end) */
            for (i = 0; i < all; i += len) {
                if (p->cell[i] != 1) v = p->cell[i] & 127;
                for (len = 1; i + len < all && p->cell[i + len] == 1; len++) {}
                if (v > 1) {             /* (played free: just where it is) */
                    const int32_t a = p->cell[i] > 1 ? w * p->late[i] / 256 : 0, z = p->stop[i + len - 1], e = z == TO_NEXT || !z ? w - 1 : w * z / 256;
                    cv_rect(X + w * i + a, low - 5 - (hi > lo ? tall * (v - lo) / (hi - lo) : tall / 2) - pby, clamp(w * (len - 1) + e - a, 2, W), 5, TXT);
                }
            }
        }
        if (p->moved) for (i = 0; i < all; i++) for (k = 0; k < MOVE_N; k++) if (p->move[k][i] <= 100) cv_rect(X + w * i, 168 - 11 * p->move[k][i] / 100 - pby, w > 3 ? 4 : 3, 2, TXT);
        if (!on) text_mid(120, 132, &FONT_B, rec.on ? "PLAY SOMETHING" : "PRESS REC AND PLAY", TXT);
        for (i = 0; i < all / 16; i++) cv_rect(X + 16 * w * i, LOW - pby, 16 * w - 2, 1, TXT);
        if (st.loop_at[q] >= 0 && (on || rec.on)) {          /* (an empty one has none; while it records: above and below the words) */
            const int32_t x = X + (int32_t)((float)w * st.loop_at[q]);
            if (on) cv_rect(x, TOP - pby, 2, LOW - TOP, TXT);
            else { cv_rect(x, TOP - pby, 2, 18, TXT); cv_rect(x, 152 - pby, 2, LOW - 152, TXT); }
        }
    }
    for (i = 0; i < 3; i++) text_mid(31 + i * 59, 179, &FONT_B, K[t > 0][i], TXT);
    bar(65, 202, 50, mx.vol[t], ui.hot == 1);
    if (!t) { arrows(); bar(124, 202, 50, (clamp(tempo_now(), TEMPO_MIN, TEMPO_MAX) - TEMPO_MIN) * 100 / (TEMPO_MAX - TEMPO_MIN), ui.hot == 2); text_mid(208, 179, &FONT_B, "REVERB", TXT); bar(183, 202, 50, mx.wet[0], ui.hot == 3); }
    else { text_mid(149, 200, &FONT_B, PACE[sq.pace[q]].n, TXT); number(s, "", steps(q)); text_mid(31, 200, &FONT_B, s, TXT); text_mid(208, 179, &FONT_B, "TIMING", TXT); text_mid(208, 200, &FONT_B, sq.free[q] ? "FREE" : "SYNCED", TXT); }
    if (rec.on && rec.to < TOY_LOOPS) {
        const int32_t n = (int32_t)((round_len(rec.to) - round_at(rec.to)) / 16 + 0.999f);
        number(s, "", n < 1 ? 1 : n); text_cat(s, n > 1 ? " BARS LEFT" : " BAR LEFT");
        text_mid(120, 221, &FONT_B, s, TXT);
    }
    else if (!t || !has_loop(q)) text_mid(120, 221, &FONT_B, t ? "SEQ AGAIN: MIXER" : "EDIT: DRUM MACHINE", TXT);
    else {
        cv_text(32, 221 - pby, &FONT_B, "EDIT:", TXT);
        pill(kept[q].dry ? 152 : 70, 219, kept[q].dry ? 60 : 76, 19, ROW1);
        text_mid(108, 221, &FONT_B, "WITH FX", kept[q].dry ? TXT : ROW1T); text_mid(182, 221, &FONT_B, "NO FX", kept[q].dry ? ROW1T : TXT);
    }
}
/* the drum machine: six drums, 16 steps, the drum in hand larger. A hit is as high as it is loud; split into several, as many pieces, the first at the bottom, as wide as each is loud. With a CHANCE it is paler, with a NUDGE a little to
 * the side, and one that waits for its turn (WHEN) has a dot. In TADPOLE a
 * colour for each drum on a dark plate; METER: warm lamps in the cabinet, the one in hand in the instrument's colour; SUMI: ink on paper, the one in hand in the seal's red */
static void drum_step(int32_t x, int32_t y, int32_t h, int32_t j, int32_t i, uint16_t off, uint16_t on, uint16_t plate, uint16_t dot)
{
    const int32_t v = beat_level(j, i), mine = v && sq.drums == DRUM_OWN;
    int32_t n = 1, way = 0;
    const int32_t slow = mine ? own_roll(&own, j, i, &n, &way) : 0, when = mine ? own_when(&own, j, i) : 0, late = mine ? own_nudge(&own, j, i) : 0, tall = v == 3 ? h : v == 2 ? h * 3 / 4 : h / 2;
    int32_t k;
    if (v < 3 || n > 1 || late) rounded(x, y, 10, h, 2, off);
    if (!v) return;
    if (mine && own_get(own.chance[j], i)) on = blend(off, on, 200 - 40 * own_get(own.chance[j], i));
    x += late ? late / 5 + (late > 0 ? 1 : -1) : 0;
    if (slow) cv_rect(x + 8, y + h - 2 - pby, 8, 2, on);      /* (it goes on through the next one) */
    if (n == 1) rounded(x, y + h - tall, 10, tall, 2, on);
    else for (k = 0; k < n; k++) {
        const int32_t a = y + h - tall * k / n, b = y + h - tall * (k + 1) / n + (k < n - 1), u = way == SHAPE_FALLING ? n - 1 - k : k, w = way ? 4 + 6 * u / (n - 1) : 10;
        cv_rect(x + (10 - w) / 2, b - pby, w, a - b, on);
    }
    if (when) { cv_rect(x + 2, y + 2 - pby, 6, 6, plate); cv_rect(x + 3, y + 3 - pby, 4, 4, dot); }
}
static void drum_page(uint32_t now)
{
    static const uint16_t C[TOY_DRUMS] = {RGB(255, 84, 70), RGB(255, 156, 40), RGB(255, 220, 70), RGB(110, 214, 110), RGB(80, 176, 255), RGB(204, 130, 255)};
    static const char *const K[4] = {"BAR", "VOLUME", "SOUND", "TUNE"};
    const int32_t th = look.theme, holding = dm_holding(), mine = sq.drums == DRUM_OWN;
    const uint16_t plate = th == TH_INK ? CREAM : th == TH_METER ? RGB(24, 17, 15) : RGB(26, 20, 32);
    int32_t i, k, y = 28;
    char s[36];
    if (holding) {
        s[0] = 0; text_cat(s, DRUM_ROW[dm.row]);
        for (i = 0; s[i]; i++) {}
        number(s + i, " ", dm.held); text_cat(s, "   SELECT: NUDGE ");
        for (i = 0; s[i]; i++) {}
        signed_number(s + i, mine ? own_nudge(&own, dm.row, dm_cell(dm.row, dm.held - 1)) : 0);
    }
    text_mid(120, 5, &FONT_B, holding ? s : now < ui.say_until ? ui.say : BEAT[sq.drums].n, TXT);
    if (th == TH_INK) { hand_cut(3, 22, 234, 183, INK, 0); hand_cut(5, 24, 230, 179, plate, 0); }
    else { if (th == TH_METER) rounded(1, 20, 238, 187, 8, PAPER); rounded(3, 22, 234, 183, 6, plate); }
    for (k = 0; k < TOY_DRUMS; k++) {
        const int32_t h = k == dm.row ? 45 : 23, all = dm_len(k) ? dm_len(k) : 16, at = dm_at(k);
        const uint16_t c = th == TH_COMIC ? C[k] : th == TH_METER ? k == dm.row ? ROW1 : RGB(232, 176, 104) : k == dm.row ? ALARM : INK, name = th == TH_METER && k != dm.row ? CREAM : c;
        if (k == dm.row) { if (th == TH_INK) hand_cut(7, y, 33, h, c, 0); else rounded(6, y, 34, h, 4, c); }
        text_mid(23, y + h / 2 - 7, &FONT_XS, DRUM_ROW[k], k == dm.row ? plate : name);
        for (i = 0; i < all; i++) {
            const int is = i == at;
            drum_step(42 + 12 * i + i / 4, y, h, k, dm_cell(k, i), blend(plate, c, th == TH_INK ? is ? 90 : 34 : is ? 130 : 60),
                      !is ? c : th == TH_INK ? blend(c, plate, 110) : blend(c, RGB(255, 255, 255), 170), plate, th == TH_INK ? INK : RGB(255, 255, 255));
        }
        if (k == dm.row && dm.held) {    /* round the one that is held */
            const int32_t x = 42 + 12 * (dm.held - 1) + (dm.held - 1) / 4 - 2;
            const uint16_t f = th == TH_INK ? INK : RGB(255, 255, 255);
            cv_rect(x, y - 2 - pby, 14, 1, f); cv_rect(x, y + h + 1 - pby, 14, 1, f); cv_rect(x, y - 2 - pby, 1, h + 4, f); cv_rect(x + 13, y - 2 - pby, 1, h + 4, f);
        }
        y += h + 3;
    }
    if (holding) {
        const int32_t c = dm_cell(dm.row, dm.held - 1);
        int32_t way = 0;
        const int32_t h = mine ? dm_roll(dm.row, c, &way) : 0;
        const char *const V[4] = {HITS[h].s, SHAPE_TXT[way], CHANCE_TXT[mine ? own_get(own.chance[dm.row], c) : 0], WHEN_TXT[mine ? own_when(&own, dm.row, c) : 0]};
        static const char *const N[4] = {"HITS", "SHAPE", "CHANCE", "WHEN"};
        sheet_box(4, 206, 232, 32);
        for (i = 0; i < 4; i++) { text_mid(30 + 57 * i, 208, &FONT_XS, N[i], INK); text_mid(30 + 57 * i, 221, &FONT_B, V[i], INK); }
        return;
    }
    for (i = 0; i < 4; i++) text_mid(31 + i * 59, 207, &FONT_XS, K[i], TXT);
    number(s, "", dm.bar + 1); text_cat(s, " OF 4");
    text_mid(31, 221, &FONT_B, s, TXT);
    bar(65, 224, 50, mine ? own.vol[dm.row] : OWN_VOL, ui.hot == 1);
    {
        const int32_t b = mine ? own.sound[dm.row] : sq.drums ? sq.drums : DRUM_MOTORIK;
        const char *const n = b == DRUM_DNB ? "DNB" : BEAT[b].n;       /* (there is no more room) */
        const felucca_font_t *const F = text_w(&FONT_B, n) > 56 ? &FONT_XS : &FONT_B;
        text_mid(149, F == &FONT_B ? 221 : 222, F, n, TXT);
    }
    bar(183, 224, 50, mine ? own.tune[dm.row] * 100 / (2 * OWN_TUNE) : 50, ui.hot == 3);
}
/* what a held button does more: its box, over any page */
static void box_frame(const char *title) { sheet_box(12, 40, 216, 164); text_mid(120, 52, &FONT_B, title, INK); }
static void box_bar(int32_t x, int32_t y, int32_t w, int32_t v, int hot) { bar_in(x, y, w, v, hot, WELL, FILL); }
static void box_two(const char *a, const char *av, int32_t ab, const char *b, const char *bv, int32_t bb)       /* K1's and K2's: a name, a value, a bar */
{
    text_mid(70, 82, &FONT_B, a, INK); text_mid(170, 82, &FONT_B, b, INK);
    text_mid(70, 102, &FONT_B, av, INK); text_mid(170, 102, &FONT_B, bv, INK);
    box_bar(28, 132, 84, ab, ui.hot == 0); box_bar(128, 132, 84, bb, ui.hot == 1);
    text_mid(70, 150, &FONT_B, "K1", INK); text_mid(170, 150, &FONT_B, "K2", INK);
}
static void box(uint32_t now)
{
    const more_t *q = &set.more;
    const int32_t b = ui.down - 1;
    char t[32], w[12];
    if (b == B_FX) {                     /* what K3 and K4 turn on the main screen; and what is switched as it is let go */
        const int slicer = ui.page == PG_SEQ, ready = now - ui.down_at >= FLIP_MS;
        int32_t k, any = slicer;
        box_frame("MAIN SCREEN KNOBS");
        for (k = 0; k < 2; k++) {
            const int32_t y = 76 + 32 * k;
            const uint16_t ink = ui.hot == 2 + k ? ROW1T : ROW0T;
            pill(22, y, 196, 27, ui.hot == 2 + k ? ROW1 : ROW0);
            cv_text(32, y + 6 - pby, &FONT_B, k ? "K4" : "K3", ink);
            cv_text(208 - text_w(&FONT_B, knob_name(2 + k, t)), y + 6 - pby, &FONT_B, knob_name(2 + k, t), ink);
        }
        for (k = 0; k < TOY_FX; k++) any |= set.pl[k].fx != FX_NONE;
        text_mid(120, 147, &FONT_B, any ? "TURN K3 OR K4 TO CHOOSE" : "NO EFFECTS YET", INK);
        if (!any) return;
        t[0] = 0;
        text_cat(t, ui.used ? "LET GO: DONE" : ready ? "LET GO: " : "KEEP HOLDING: ");
        if (!ui.used) { text_cat(t, slicer ? "SLICER " : "EFFECTS "); text_cat(t, set.more.on & (slicer ? ON_SEQ : ON_FX) ? "OFF" : "ON"); }
        text_mid(120, 172, &FONT_B, t, INK);
    } else if (b == B_EDIT && ui.page == PG_DRM) {
        const int32_t l = dm_len(dm.row);
        box_frame(DRUM_ROW[dm.row]);
        static const char *const N[2] = {"K1: COPY BAR", "K2: LENGTH"};
        int32_t k;
        for (k = 0; k < 2; k++) {
            const char *const v = !k ? COPY_TXT[dm.copy] : l ? t : "SAME";
            if (l) { number(t, "", l); text_cat(t, l > 1 ? " STEPS" : " STEP"); }
            cv_text(26, 86 + 32 * k - pby, &FONT_B, N[k], INK);
            pill(130, 80 + 32 * k, 88, 24, ui.hot == k ? ROW1 : ROW0);
            text_mid(174, 86 + 32 * k, &FONT_B, v, ui.hot == k ? ROW1T : ROW0T);
        }
        text_mid(120, 151, &FONT_B, "A WHITE KEY: LENGTH", INK);
        text_mid(120, 173, &FONT_B, dm.copy ? "LET GO: TO ALL BARS" : "TAP EDIT: BACK", INK);
    } else if (b == B_EDIT && ui.page == PG_MIX) {
        box_frame("PUMP");
        {
            static const char *const N[4] = {"AMOUNT", "ATTACK", "RELEASE", "PUSHES"};
            const uint8_t v[3] = {mx.pump, mx.pa, mx.pr};
            int32_t k;
            for (k = 0; k < 4; k++) {
                const int32_t x = 70 + 100 * (k & 1), y = 72 + 54 * (k >> 1);
                text_mid(x, y, &FONT_B, N[k], INK);
                if (k < 3) { number(t, "", v[k]); text_mid(x, y + 15, &FONT_B, t, INK); box_bar(x - 42, y + 34, 84, v[k], ui.hot == k); }
                else { pill(x - 42, y + 18, 84, 24, ui.hot == k ? ROW1 : ROW0); text_mid(x, y + 24, &FONT_B, PUMP_ON[mx.pon], ui.hot == k ? ROW1T : ROW0T); }
            }
            text_mid(120, 183, &FONT_B, "ON EACH KICK", INK);
        }
    } else if (b == B_EDIT) {
        box_frame("SCALE");
        text_mid(120, 72, &FONT_L, SCALE[q->scale].name, INK);
        text_mid(100, 112, &FONT_B, "ROOT", INK); pill(126, 106, 34, 24, ROW1); text_mid(143, 111, &FONT_B, KEY_N[q->root], ROW1T);
        text_mid(62, 139, &FONT_B, "SNAP", INK);
        box_bar(92, 142, 112, q->pull, ui.hot == 1);
        text_mid(120, 162, &FONT_B, "K1: SCALE    K2: SNAP", INK);
        text_mid(120, 180, &FONT_B, "A KEY: ROOT", INK);
    } else if (b == B_PLAY) {
        box_frame("TEMPO");
        if (on_beat()) disc(206, 60, 6, INK, 1);
        number(t, synced() ? "MIDI " : "", tempo_now()); text_cat(t, synced() ? "" : " BPM");
        number(w, "", set.swing); text_cat(w, " %");
        box_two("TEMPO", t, (clamp(tempo_now(), TEMPO_MIN, TEMPO_MAX) - TEMPO_MIN) * 100 / (TEMPO_MAX - TEMPO_MIN), "SWING", w, set.swing);
        text_mid(120, 178, &FONT_B, synced() ? "IT FOLLOWS THE MIDI CLOCK" : "OR TAP REC IN TIME", INK);
    } else if (b == B_REC) {
        int32_t i;
        char s[24];
        if (rec.pick == LONG_T) { s[0] = 0; text_cat(s, "REC: SOME MINUTES"); } else { number(s, "REC: ", most(rec.pick)); text_cat(s, " NOTES AT ONCE"); }
        box_frame(s);
        for (i = 0; i <= LONG_T; i++) {
            const int32_t y = 72 + 24 * i, on = i == rec.pick;
            pill(24, y, 192, 22, on ? ROW1 : ROW0);
            cv_text(36, y + 4 - pby, &FONT_B, ROW_N[1 + i], on ? ROW1T : ROW0T);
            cv_text(204 - text_w(&FONT_B, seq_plays(1 + i)), y + 4 - pby, &FONT_B, seq_plays(1 + i), on ? ROW1T : ROW0T);
        }
        text_mid(120, 147, &FONT_B, "SELECT: WHICH", INK);
        text_mid(120, 165, &FONT_B, !rec.next && !rec.mine && !row_mine() ? "TAP REC: RECORD" : rec.pick == LONG_T ? long_has() ? "LONG IS TAKEN" : "NEXT REC GOES THERE" : begun(rec.pick) && ctl.loop_as[rec.pick].sound != set.sound ? "NEXT REC REPLACES IT" : "NEXT REC GOES THERE", INK);
        if (rec.pick == LONG_T ? long_has() : has_loop(rec.pick)) text_mid(120, 183, &FONT_B, "EDIT: EMPTY IT", INK);
    } else if (b == B_SEL) {
        box_frame("HOLD");
        number(t, "", set.hvol); text_cat(t, " %");
        signed_number(w, set.hoct - 2);
        box_two("VOLUME", t, set.hvol, "OCTAVE", w, set.hoct * 25);
        t[0] = 0;
        if (st.held) { number(t, "", st.held); text_cat(t, st.held > 1 ? " NOTES HELD" : " NOTE HELD"); } else text_cat(t, "NOTHING HELD");
        text_mid(120, 178, &FONT_B, t, INK);
    } else {
        box_frame("TUNING");
        signed_number(t, set.tune - 50); text_cat(t, " CENT");
        signed_number(w, set.trans - 12);
        box_two("FINE TUNE", t, set.tune, "TRANSPOSE", w, set.trans * 100 / 24);
        signed_number(w, set.octave);
        t[0] = 0; text_cat(t, "OCTAVE "); text_cat(t, w); text_cat(t, "  (TAP TO CHANGE)");
        text_mid(120, 178, &FONT_B, t, INK);
    }
}
static void undo_box(uint32_t now)       /* HOME held: in a moment the changes are gone */
{
    box_frame("KEEP HOLDING");
    text_mid(120, 88, &FONT_L, "UNDO", INK);
    text_mid(120, 124, &FONT_B, "YOUR CHANGES", INK);
    box_bar(40, 160, 160, clamp((int32_t)(now - ui.home_at) - 300, 0, 900) / 9, 1);
}
/* a page's button held, or a page with nothing for EDIT: what a longer hold does, and how it is */
static void on_line(int32_t bit)
{
    const int on = (set.more.on & bit) != 0;
    const char *s = bit == ON_LFO ? "HOLD LFO:" : bit == ON_ENV || bit == ON_FEN ? "HOLD ENV:" : "HOLD ARP:";
    cv_text(100 - text_w(&FONT_B, s), 221 - pby, &FONT_B, s, TXT);
    pill(on ? 152 : 108, 219, on ? 38 : 44, 19, ROW1);
    text_mid(130, 221, &FONT_B, "OFF", on ? TXT : ROW1T);
    text_mid(171, 221, &FONT_B, "ON", on ? ROW1T : TXT);
}
static float wave_at(int32_t w, float t)
{
    static const int8_t R[4] = {40, -70, 90, -20}, H[7] = {10, -25, 45, 5, -40, 30, -10};
    return w == W_TRI ? (t < 0.25f ? 4 * t : t < 0.75f ? 2 - 4 * t : 4 * t - 4) : w == W_UP ? 2 * t - 1 : w == W_DOWN ? 1 - 2 * t :
           w == W_SQUARE ? (t < 0.5f ? 1.0f : -1.0f) : w == W_RANDOM ? R[(int32_t)(t * 3.999f)] * 0.01f : w == W_HUMAN ? H[(int32_t)(t * 6.999f)] * 0.01f :
           w == W_DRIFT ? 0.55f * fm_sinf(t * FM_TWO_PI) + 0.4f * fm_sinf(2.3f * t * FM_TWO_PI + 1) : fm_sinf(t * FM_TWO_PI);
}
/* the two LFOs: what each moves; the wave of the one in hand, and a dot where it is; the knobs */
static void lfo_page(uint32_t now)
{
    static const char *const K[4] = {"TARGET", "AMOUNT", "SPEED", "SHAPE"};
    const mover_t *m = &set.lfo[set.lsel];
    const int32_t w = m->wave & 7, f = m->wave & LFO_FREE;
    char t[28], b[16];
    int32_t k;
    float y, was = 0;
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : set.more.on & ON_LFO ? "LFO" : "LFO: OFF", TXT);
    for (k = 0; k < TOY_LFO; k++) {
        const int on = k == set.lsel;
        const int32_t y0 = 34 + k * 38;
        const char *n = moves(set.lfo[k].to) || !on ? to_name(set.lfo[k].to, t) : "K1: PICK A TARGET";
        pill(8, y0, 224, 32, on ? ROW1 : ROW0);
        cv_text(22, y0 + 9 - pby, &FONT_B, k ? "2" : "1", on ? ROW1T : ROW0T);
        text_mid(128, y0 + 9, &FONT_B, n, on ? ROW1T : ROW0T);
    }
    for (k = 0; k <= 28; k++) {          /* (a random one: some steps, for the picture) */
        const float x = 20 + 4.0f * (float)k;
        y = 143 - 20 * wave_at(w, k == 28 ? 0.9999f : (float)k / 28);
        if (k) stick(x - 4, was, x, y, 3, TXT);
        was = y;
    }
    disc(w == W_HUMAN ? 76 : 20 + 112 * st.turn[set.lsel], 143 - 20 * st.lfo[set.lsel], 6, TXT, 1);
    text_mid(188, 113, &FONT_B, WAVE_N[w], TXT);
    if (w == W_HUMAN) { text_mid(188, 129, &FONT_B, "EACH NOTE", TXT); text_mid(188, 145, &FONT_B, "ANOTHER", TXT); }
    else if (f) {
        const int32_t c = (int32_t)(free_hz(m->rate) * 100 + 0.5f), d = c >= 1000 ? 1 : c >= 100 ? 10 : 1;
        number(b, "", c / 100);
        if (c < 1000) { char z[8]; number(z, c < 100 && c < 10 ? ".0" : ".", c % 100 / d); text_cat(b, z); }
        text_mid(188, 129, &FONT_B, b, TXT);
        text_mid(188, 145, &FONT_B, "HZ", TXT);
    } else {
        text_mid(188, 129, &FONT_B, TURN[m->rate].n, TXT);
        text_mid(188, 145, &FONT_B, TURN[m->rate].kind, TXT);
    }
    for (k = 0; k < 4; k++) {
        if (k == 2 && w == W_HUMAN) continue;                /* (it goes by the notes) */
        text_mid(31 + k * 59, 180, &FONT_B, K[k], TXT);
        if (k) bar(6 + k * 59, 203, 50, k == 1 ? m->depth : k == 2 ? f ? m->rate : m->rate * 100 / (NTURN - 1) : w * 100 / (W_N - 1), ui.hot == k);
    }
    arrows();
    if (ui.peek || w == W_HUMAN) on_line(ON_LFO); else edit_line(f != 0);
}
/* which LFOs move one of these targets now, a bit each */
static uint32_t lfos_at(int32_t to, int32_t n)
{
    uint32_t k, m = 0;
    for (k = 0; k < TOY_LFO; k++) if (ctl.lfo[k].to >= to && ctl.lfo[k].to < to + n && ctl.lfo[k].depth > 0) m |= 1u << k;
    return m;
}
static void wavelet(float x, float y, float w, float h, float line, uint16_t c)        /* one turn of a sine, w wide, h up and down, about x, y */
{
    int32_t i;
    for (i = 0; i < 8; i++) {
        const float u = (float)i / 8, v = u + 0.125f;
        stick(x + w * (u - .5f), y - h * fm_sinf(u * FM_TWO_PI), x + w * (v - .5f), y - h * fm_sinf(v * FM_TWO_PI), line, c);
    }
}
static void badge(float x, float y)      /* an LFO moves this: a small wave in a disc */
{
    disc(x, y, 8, ROW1, 1);
    wavelet(x, y, 10.5f, 3.2f, 1.7f, ROW1T);
}
#define MARK_W(who) ((who) == 3u ? 36 : 28)
static void lfo_mark(int32_t x, int32_t y, uint32_t who, uint16_t bed, uint16_t ink)   /* a wave and the LFOs' numbers, from x, y */
{
    pill(x, y, MARK_W(who), 15, bed);
    wavelet((float)x + 10.5f, (float)y + 7.5f, 11, 3.2f, 1.7f, ink);
    cv_text(x + 18, y + 1 - pby, &FONT_XS, who == 3u ? "1 2" : who == 2u ? "2" : "1", ink);
}
static void icon(int32_t fx, float x, float y);
/* the effects: three places, the sound falls through them from the top; the four knobs below */
static void fx_page(uint32_t now)
{
    const place_t *p = &set.pl[set.sel];
    int32_t k;
    pt_t t[3];
    if (reso_here()) {                   /* its strings by name; the keys change them */
        char c[28] = "KEYS: ";
        uint32_t i, at = 6;
        for (i = 0; i < 4u; i++) {
            const uint32_t q = set.chord >> (5 * i) & 31u;
            const char *s = KEY_N[(q + 4u) % 12u];
            if (!q) continue;
            while (*s) c[at++] = *s++;
            c[at++] = ' ';
        }
        c[at] = 0;
        text_mid(120, 10, &FONT_B, set.chord ? c : "PRESS SOME KEYS", TXT);
    } else text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : set.more.on & ON_FX ? "EFFECTS" : "EFFECTS: OFF", TXT);
    if (now >= ui.say_until && !reso_here()) two_pages(0);
    for (k = 0; k < TOY_FX; k++) {
        const int32_t y = 36 + k * 44;
        const int on = k == set.sel;
        const int tried = on && trying(), none = tried || (plan.out >> k & 1);     /* there is no room for it */
        const int32_t fx = tried ? ui.tried : set.pl[k].fx;
        pill(30, y, 180, 32, on ? ROW1 : ROW0);
        if (none) {
            text_mid(120, y + 2, &FONT_B, FX_NAME[fx], on ? ROW1T : ROW0T);
            text_mid(120, y + 16, &FONT_B, "NO ROOM", on ? ROW1T : ROW0T);
        } else text_mid(120, y + 9, &FONT_B, fx ? FX_NAME[fx] : on ? "K1: PICK AN EFFECT" : "- - -", on ? ROW1T : ROW0T);
        if (fx && !none) icon(set.pl[k].fx, 46, (float)y + (look.theme == TH_METER ? 14.5f : 16));     /* (the main screen's, so that you learn them here) */
        {
            const uint32_t who = lfos_at(T_FX + 3 * k, 3);
            if (who) lfo_mark(205 - MARK_W(who), y + 9, who, on ? ROW0 : ROW1, on ? ROW0T : ROW1T);
        }
        if (k < TOY_FX - 1) {
            t[0].x = 113; t[1].x = 127; t[2].x = 120; t[0].y = t[1].y = (float)y + 35; t[2].y = (float)y + 42;
            poly(t, 3, TXT, 1);
        }
    }
    for (k = 0; k < 4; k++) {
        const char *s = !k ? "EFFECT" : !p->fx ? "" : k == 1 ? "AMOUNT" : FSET[p->fx].n[k - 2];
        const uint32_t who = k ? lfos_at(T_FX + 3 * set.sel + k - 1, 1) : 0;
        if (who) lfo_mark(31 + k * 59 - MARK_W(who) / 2, 163, who, ROW1, ROW1T);
        text_mid(31 + k * 59, 180, &FONT_B, s, TXT);
        if (k && p->fx) bar(6 + k * 59, 203, 50, k == 1 ? p->amount : is_time(p->fx, k - 2) ? p->p[0] * 100 / (TOY_TIMES - 1) : p->p[k - 2], ui.hot == k);
    }
    {   /* their memory: what the loops have, from below, and what you have; the rest is free */
        int32_t loops, yours;
        room_used(&loops, &yours);
        for (k = 0; k < TOY_ROOM; k++) {
            const int32_t y = 145 - 13 * k;
            if (k < loops) cv_rect(224, y - pby, 7, 11, TXT);
            else if (k < loops + yours) cv_rect(224, y + 3 - pby, 7, 5, TXT);
            else cv_rect(226, y + 4 - pby, 3, 3, TXT);
        }
    }
    arrows();
    if (is_time(p->fx, 0)) edit_line(is_free(set.sel));
    else text_mid(120, 221, &FONT_B, "FX AGAIN: SLICER", TXT);
    if (now < ui.time_until && is_time(p->fx, 0)) {           /* the time in hand, in beats */
        const int32_t v = time_of(p);
        char b[20];
        sheet_box(24, 32, 192, 128);
        if (!is_free(set.sel)) {
            text_mid(120, 52, &FONT_L, DIV[div_of(v)].n, INK);
            text_mid(120, 90, &FONT_B, DIV[div_of(v)].kind, INK);
            number(b, synced() ? "MIDI " : "", tempo_now());
            text_cat(b, " BPM");
            text_mid(120, 126, &FONT_B, b, INK);
        } else {
            number(b, "", (int32_t)(toy_time(v) * (1000.0f / TOY_SR) + 0.5f));
            text_cat(b, " MS");
            text_mid(120, 68, &FONT_L, b, INK);
            text_mid(120, 112, &FONT_B, "FREE", INK);
        }
    }
}
enum { IC_LFO = FX_N, IC_SEQ, IC_ARP, IC_HOLD };             /* icon()'s, after the effects' */
static int32_t fx_places(uint8_t *at)                        /* the places whose effects are on, in order */
{
    int32_t i, n = 0;
    if (set.more.on & ON_FX) for (i = 0; i < TOY_FX; i++) if (set.pl[i].fx != FX_NONE && !(plan.out >> i & 1)) at[n++] = (uint8_t)i;
    return n;
}
/* the loops' slots (jams.c): all of them as dots, the one in hand, and what is in it, or is to go in */
static void jams_page(void)
{
    static const char *const N[3] = {"SAVE", "LOAD", "DELETE"};
    const int32_t does = jam.does, k = jam.at, saves = does == JAM_SAVE, is = jam.used >> k & 1;
    const uint16_t c = does == JAM_DELETE ? ALARM : ROW1, ct = does == JAM_DELETE ? ALARMT : ROW1T;
    int32_t i;
    char t[40];
    for (i = 0; i < 3; i++) {
        if (i == does) pill(6 + i * 77, 8, 74, 26, c);
        text_mid(43 + i * 77, 14, &FONT_B, N[i], i == does ? ct : TXT);
    }
    for (i = 0; i < NJAM; i++) {
        const float x = 36 + 24.0f * (float)(i % 8), y = 53 + 22.0f * (float)(i / 8);
        if (i == k) { disc(x, y, 11.5f, c, 1); disc(x, y, 9, ROW0, 1); }
        disc(x, y, i == k ? 6.5f : 7, i == k ? c : TXT, 1);
        if (!(jam.used >> i & 1)) disc(x, y, i == k ? 4.5f : 5, ROW0, 1);
    }
    pill(8, 94, 224, 34, ROW0);
    number(t, "", k + 1); cv_text(20, 98 - pby, &FONT_L, t, ROW0T);
    jam_name(t, k);
    text_mid(140, 104, &FONT_B, is ? t : "EMPTY", ROW0T);
    t[0] = 0;
    for (i = 0; i < TOY_LOOPS; i++) {
        const int32_t snd = !saves ? jam.head.sound[i] : has_loop(i) ? ctl.loop_as[i].sound : 255;
        if (snd != 255) { if (t[0]) text_cat(t, " + "); text_cat(t, SOUND_N[snd]); }
    }
    if (saves ? long_has() : jam.lng) text_cat(t, t[0] ? " + LONG" : "LONG");
    text_mid(120, 140, &FONT_B, t[0] ? t : "NO LOOPS", TXT);
    number(t, "  ", saves ? tempo_now() : jam.head.tempo);
    { char u[40]; u[0] = 0; text_cat(u, BEAT[saves ? sq.drums : jam.head.drums].n); text_cat(u, t); text_mid(120, 158, &FONT_B, u, TXT); }
    text_mid(120, 178, &FONT_B, saves ? (is ? "REPLACES WHAT IS THERE" : "") : does == JAM_DELETE ? "GONE FOR GOOD" : sq.on ? "COMES IN WHEN THE LOOP ENDS" : "", TXT);
    text_mid(120, 199, &FONT_B, jam.used ? "SELECT: WHAT    K1: WHICH" : "K1: WHICH", TXT);
    text_mid(120, 218, &FONT_B, "SAVE: YES    HOME: NO", TXT);
}
static void save_page(void)
{
    static const char *const N[3] = {"REPLACE", "NEW", "DELETE"};
    const int32_t does = save_does();
    const uint16_t c = does == 2 ? ALARM : does ? ROW1 : ROW0, ct = does == 2 ? ALARMT : does ? ROW1T : ROW0T;
    int32_t i;
    char t[16];
    const char *who;
    for (i = 0; i < 3; i++) {
        if (i == does) pill(6 + i * 77, 10, 74, 26, c);
        text_mid(43 + i * 77, 16, &FONT_B, N[i], i == does ? ct : TXT);
    }
    if (does == 3) {                     /* 64, and what plays is a built-in one */
        text_mid(120, 76, &FONT_L, "NO ROOM", TXT);
        text_mid(120, 124, &FONT_B, "REPLACE OR DELETE", TXT); text_mid(120, 142, &FONT_B, "ONE OF YOURS", TXT);
        text_mid(120, 199, &FONT_B, "SELECT: WHAT    K1: WHICH", TXT); text_mid(120, 218, &FONT_B, "HOME: BACK", TXT);
        return;
    }
    medal(120, 84, 34, c);
    number(t, does == 1 ? "+" : "", ui.target + 1);
    text_mid(120, 69, &FONT_L, t, ct);
    who = does == 1 ? "NEW PRESET" : does == 0 && ui.target == set.preset ? "THIS PRESET" : names.name[ui.target][0] ? name_of(ui.target) : SOUND_N[set.pre[ui.target].sound];
    text_mid(120, 130, &FONT_B, who, TXT);
    if (does == 2) text_mid(120, 160, &FONT_B, ui.target == set.preset ? "IT PLAYS NOW" : "GONE FOR GOOD", TXT);
    else {
        uint8_t what[TOY_FX + 3];        /* what goes into it */
        const uint32_t used = in_use();
        int32_t n = fx_places(what);
        for (i = 0; i < n; i++) what[i] = set.pl[what[i]].fx;
        if (used >> B_LFO & 1u) what[n++] = IC_LFO;
        if ((set.more.on & ON_SEQ) && set.seq.amount) what[n++] = IC_SEQ;
        if (used >> B_ARP & 1u) what[n++] = IC_ARP;
        for (i = 0; i < n; i++) icon(what[i], 120 + ((float)i - (float)(n - 1) * .5f) * 38, 170);
    }
    text_mid(120, 199, &FONT_B, does == 1 ? (set.npre > locked() ? "SELECT: REPLACE OR DELETE" : "1 TO 17 STAY AS THEY ARE") : "SELECT: WHAT    K1: WHICH", TXT);
    text_mid(120, 218, &FONT_B, "SAVE: YES    HOME: NO", TXT);
}
/* RESET asks first: SAVE has to be held */
static void reset_page(uint32_t now)
{
    const int32_t done = ui.save_down ? clamp((int32_t)(now - ui.save_down) * 100 / RESET_MS, 0, 100) : 0;
    text_mid(120, 26, &FONT_L, "RESET?", TXT);
    pill(12, 74, 216, 34, ALARM);
    text_mid(120, 84, &FONT_B, "ERASES PRESETS AND LOOPS", ALARMT);
    text_mid(120, 118, &FONT_B, "AND ALL SETTINGS", TXT);
    text_mid(120, 152, &FONT_B, "HOLD SAVE: YES", TXT);
    pill(40, 176, 160, 14, BED);
    bar_fill(40, 176, 160, 14, 1.6f * (float)done, FILL);
    text_mid(120, 206, &FONT_B, "HOME: NO", TXT);
}
static void set_page(uint32_t now)
{
    static const char *const NAME[NROW] = {"SOUND OUT", "THEME", "MIDI SYNC", "BUTTON LIGHT", "DISPLAY OFF", "RESET"};
    char c[48];
    int32_t k;
    text_mid(120, 10, &FONT_B, now < ui.say_until ? ui.say : "SETTINGS", TXT);
    for (k = 0; k < NROW; k++) {
        const int32_t y = 30 + k * 24;
        const int on = k == ui.row;
        const char *v = row_value(k);
        pill(8, y, 224, 22, on ? ROW1 : ROW0);
        cv_text(24, y + 4 - pby, &FONT_B, NAME[k], on ? ROW1T : ROW0T);
        cv_text(216 - text_w(&FONT_B, v), y + 4 - pby, &FONT_B, v, on ? ROW1T : ROW0T);
    }
    if (ui.row == ROW_SYNC && clock_live()) { number(c, clk.port == PORT_USB ? "CLOCK FROM USB: " : "CLOCK FROM MIDI IN: ", clock_bpm()); text_cat(c, " BPM"); }
    if (ui.row == ROW_OUT && set.out != OUT_FM1 && plat_usb_card_out()) {     /* does it reach the sound card: seconds of sound sent, times it ran dry; what it said to its mute and its volume */
        uint32_t sent, dry;
        char d[16];
        const int said = plat_usb_card_info(&sent, &dry);
        number(c, "SENT ", (int32_t)(sent / 1000u % 1000u)); text_cat(c, " S"); number(d, "  DRY ", (int32_t)(dry % 1000u)); text_cat(c, d);
        text_cat(c, said & 2 ? "  MUTE NO" : said & 1 ? "  MUTE OK" : ""); text_cat(c, said & 8 ? "  VOL NO" : said & 4 ? "  VOL OK" : "");
        text_mid(120, 180, &FONT_B, c, TXT);
    } else text_mid(120, 180, &FONT_B, ui.row == ROW_RESET ? "ALL AS IT CAME. IT ASKS FIRST" : ui.row == ROW_DARK ? "AFTER SO LONG WITHOUT PLAYING" :
             ui.row == ROW_OUT && set.out == OUT_SPLIT ? "YOU THERE, ALL ELSE HERE" : ui.row == ROW_LIGHT ? "THE BUTTONS THAT ARE NOT ON" : ui.row != ROW_SYNC ? "SELECT: ROW    K1: CHANGE" : clock_live() ? c : "MIDI CLOCK: NONE", TXT);
    {   /* and for the curious: how hard the chip works (the most in the last second or so); OVER: it had to pause the sound */
        const uint32_t load = load_now(now);
        char t[24];
        cv_text(12, 208 - pby, &FONT_N, &VERSION_TEXT[8], TXT);                  /* (without TADPOLE) */
        if (overloads || !plat_cpu2_on()) text_mid(187, 197, &FONT_XS, !overloads ? "1 CORE" : plat_cpu2_on() ? "OVER" : "OVER, 1 CORE", TXT);
        number(t, "LOAD ", (int32_t)(load > 999u ? 999u : load)); text_cat(t, "%");
        cv_text(228 - text_w(&FONT_N, t), 208 - pby, &FONT_N, t, TXT);
    }
}
/* an effect as a little picture in a round badge, about x, y */
static void icon(int32_t fx, float x, float y)
{
    const uint16_t c = ROW0T;
    float a, h;
    int32_t i;
    if (y + 22 < (float)pby || y - 18 > (float)(pby + BAND)) return;
    medal(x, y, 16, ROW0);
    switch (fx) {
    case FX_DELAY:                       /* the same again, and again */
        for (i = 0; i < 3; i++) disc(x - 6.5f + 7.5f * (float)i, y, 4.4f - 1.3f * (float)i, c, 1);
        break;
    case FX_TAPE:                        /* two reels and the tape */
        for (i = -1; i <= 1; i += 2) { ring_draw(x + 5.5f * (float)i, y - 1.5f, 3.6f, 2.2f, c, 1); }
        stick(x - 9, y + 5.5f, x + 9, y + 5.5f, 2.2f, c);
        break;
    case FX_LOFI: {                      /* REVERB's rings, in squares of two, and a little torn across the middle: a bad picture of them */
        int32_t j;
        for (j = -6; j < 6; j++) for (i = -6; i < 6; i++) {
            const float dx = (float)i + .5f, dy = (float)j + .5f, q = dx * dx + dy * dy;
            if (q < 1 || (q > 6 && q < 11) || (q > 24 && q < 35)) cv_rect((int32_t)x + 2 * i + (q < 1 ? 0 : j < 0 ? -1 : 1), (int32_t)y + 2 * j - pby, 2, 2, c);
        }
        break;
    }
    case FX_REVERB:                      /* rings that spread */
        disc(x, y, 2.4f, c, 1); ring_draw(x, y, 6.2f, 1.9f, c, 1); ring_draw(x, y, 11, 1.7f, c, .6f);
        break;
    case FX_GRAIN:                       /* grains */
        disc(x - 6, y - 4, 2.6f, c, 1); disc(x + 1, y - 7, 1.7f, c, 1); disc(x + 6.5f, y - 2, 2.9f, c, 1); disc(x - 2, y + 1, 2, c, 1);
        disc(x - 7, y + 5, 1.7f, c, 1); disc(x + 2.5f, y + 6.5f, 2.6f, c, 1);
        break;
    case FX_DRIVE:                       /* a flash */
        stick(x + 3, y - 9, x - 4, y + 1, 3, c); stick(x - 4, y + 1, x + 4, y - 1, 3, c); stick(x + 4, y - 1, x - 3, y + 9, 3, c);
        break;
    case FX_BACK:                        /* back */
        for (i = 0; i < 2; i++) { a = x - 7 + 8 * (float)i; stick(a + 5, y - 6, a, y, 2.8f, c); stick(a, y, a + 5, y + 6, 2.8f, c); }
        break;
    case FX_TREM:                        /* louder, softer */
        for (i = 0; i < 5; i++) { h = i == 2 ? 8.0f : i & 1 ? 5.0f : 2.0f; a = x - 9 + 4.5f * (float)i; stick(a, y - h, a, y + h, 2.4f, c); }
        break;
    case FX_CHORUS:                      /* two waves */
        for (h = -4; h < 5; h += 8) for (i = 0; i < 6; i++) {
            a = -9 + 3 * (float)i;
            stick(x + a, y + h + 2.6f * fm_sinf((a + 9) * .52f), x + a + 3, y + h + 2.6f * fm_sinf((a + 12) * .52f), 2.2f, c);
        }
        break;
    case FX_CASS:                        /* a cassette */
        cv_rect((int32_t)x - 11, (int32_t)y - 7 - pby, 22, 15, c);
        disc(x - 5, y - 1, 3, ROW0, 1); disc(x + 5, y - 1, 3, ROW0, 1); cv_rect((int32_t)x - 5, (int32_t)y + 5 - pby, 10, 3, ROW0);
        break;
    case FX_GALAXY:                      /* a galaxy: two arms round a bright middle */
        disc(x, y, 3.2f, c, 1);
        for (i = 0; i < 12; i++) { a = .42f * (float)(i % 6) + (i < 6 ? .3f : 3.4416f); h = 4.6f + 1.25f * (float)(i % 6); disc(x + h * fm_cosf(a), y + .8f * h * fm_sinf(a), 2.3f - .26f * (float)(i % 6), c, 1); }
        break;
    case FX_FUZZ:                        /* a wave with its tops cut flat */
        for (i = 0; i < 2; i++) { a = x - 9 + 9 * (float)i; stick(a, y + 5, a, y - 5, 2.6f, c); stick(a, y - 5, a + 4.5f, y - 5, 2.6f, c); stick(a + 4.5f, y - 5, a + 4.5f, y + 5, 2.6f, c); stick(a + 4.5f, y + 5, a + 9, y + 5, 2.6f, c); }
        break;
    case IC_LFO:                         /* an LFO: a wave */
        wavelet(x, y, 20, 6, 2.6f, c);
        break;
    case IC_SEQ:                         /* the slicer: posts */
        for (i = 0; i < 4; i++) if (i != 2) cv_rect((int32_t)x - 9 + 5 * i, (int32_t)y - 7 - pby, 3, 14, c);
        cv_rect((int32_t)x + 1, (int32_t)y + 5 - pby, 3, 2, c);
        break;
    case IC_ARP:                         /* the arp: notes going up */
        for (i = 0; i < 4; i++) disc(x - 8 + 5.3f * (float)i, y + 6 - 4 * (float)i, 2.5f, c, 1);
        break;
    case IC_HOLD:                        /* a held note: the sign for it in a score, a bow over a dot */
        for (i = 0; i < 8; i++) { a = .3927f * (float)i; h = a + .3927f; stick(x - 9 * fm_cosf(a), y + 4 - 9 * fm_sinf(a), x - 9 * fm_cosf(h), y + 4 - 9 * fm_sinf(h), 2.8f, c); }
        disc(x, y + 3, 2.6f, c, 1);
        break;
    default:                             /* the RESONATOR's strings */
        stick(x - 9, y - 8, x + 9, y - 8, 2.2f, c); stick(x - 9, y + 8, x + 9, y + 8, 2.2f, c);
        for (i = 0; i < 4; i++) stick(x - 6 + 4 * (float)i, y - 7, x - 6 + 4 * (float)i, y + 7, 1.6f, c);
        break;
    }
}
/* what the right side shows, from the top: 1 the arp, 2 the slicer, 4 held notes, 8 the beat and the loop play */
static uint32_t right_side(void)
{
    const uint32_t m = in_use();
    return (m >> B_ARP & 1u) | (uint32_t)slicing() << 1 | (st.held ? 4u : 0u);
}
static void block(int32_t x, int32_t y, int32_t w, int32_t h, float r, uint16_t c)     /* a box with round corners */
{
    const int32_t q = (int32_t)r;
    int32_t i;
    for (i = 0; i < 4; i++) disc((float)(i & 1 ? x + w : x) + (i & 1 ? -r : r), (float)(i & 2 ? y + h : y) + (i & 2 ? -r : r), r, c, 1);
    cv_rect(x + q, y - pby, w - 2 * q, h, c);
    cv_rect(x, y + q - pby, w, h - 2 * q, c);
}
/* the battery, top left: three bars, none when it is empty; on external power too: the FM-1 has a light of its own for charging */
static void battery(void)
{
    const uint16_t c = TXT, in = PAPER;
    int32_t i;
    if (ui.batt == BATT_NONE) return;
    block(12, 14, 24, 14, 4, c);
    block(14, 16, 20, 10, 2, in);
    block(37, 18, 3, 6, 1, c);
    for (i = 0; i < ui.batt - BATT_EMPTY; i++) cv_rect(16 + 6 * i, 18 - pby, 4, 6, c);
}
/* the effects that are on, in order from the top, down the left side; the arp, the slicer and hold down the right; the battery; and
 * where one of them keeps time, the tempo and a dot on the beat */
static void home_info(uint32_t now)
{
    const uint32_t right = right_side();
    uint8_t what[TOY_FX + 1];
    int32_t i, n = fx_places(what);
    char t[8];
    for (i = 0; i < n; i++) {
        const float y = 98 + ((float)i - (float)(n - 1) * .5f) * 42;
        icon(set.pl[what[i]].fx, 24, y);
        if (lfos_at(T_FX + 3 * what[i], 3)) {                /* an LFO moves it: a wave at its corner */
            disc(37, y + 11, 9.5f, GROUND, 1);
            badge(37, y + 11);
        }
    }
    n = 0;
    if (right & 1u) what[n++] = IC_ARP;
    if (right & 2u) what[n++] = IC_SEQ;
    if (right & 4u) what[n++] = IC_HOLD;
    for (i = 0; i < n; i++) icon(what[i], 216, 98 + ((float)i - (float)(n - 1) * .5f) * 42);
    n = label(now, 0);
    if (n < (look.theme == TH_COMIC ? 150 : 156)) battery();              /* (a longer one needs its place) */
    number(t, "", tempo_now());
    if ((follows() || sq.on) && 120 + n / 2 + 8 < 234 - text_w(&FONT_B, t)) {                /* (and the longest the tempo's too; 8: its edge and shadow) */
        cv_text(234 - text_w(&FONT_B, t), 13 - pby, &FONT_B, t, TXT);
        if (on_beat()) disc(224, 33, 3.5f, TXT, 1);
    }
}
/* the instrument's name in the middle, and after it the badge while an LFO moves one of its settings or the filter */
static void sound_name(int32_t y)
{
    const char *s = SOUND_N[set.sound];
    const int32_t w = text_w(&FONT_L, s);
    big_name(120 - w / 2, y, s);
    if (lfos_at(T_V1, T_FX - T_V1)) badge((float)(120 + w / 2 + (look.theme == TH_COMIC ? 18 : 13)), (float)y + 15);
}
/* the preset's name, large; under it its number and the instrument, and the badge while an LFO moves one of its settings or the filter */
static void preset_name(void)
{
    char t[16], n[8];
    const char *s = name_of(set.preset), *who = SOUND_N[set.sound];
    const felucca_font_t *f;
    int32_t w, x, pw;
    number(n, "", set.preset + 1);
    if (!*s) { number(t, "PRESET ", set.preset + 1); s = t; }
    f = text_w(&FONT_M, s) <= 230 ? &FONT_M : &FONT_B;            /* (FONT_M: Barlow Bold, 28 pixels) */
    w = text_w(f, s);
    big_name_in(120 - w / 2, f == &FONT_M ? 163 : 171, f, s);
    pw = s == t ? -8 : text_w(&FONT_B, n) + 14;          /* (PRESET 17 has said its number) */
    w = pw + 8 + text_w(&FONT_B, who);
    x = 120 - w / 2;
    if (pw > 0) { pill(x, 201, pw, 19, ROW1); text_mid(x + pw / 2, 203, &FONT_B, n, ROW1T); }
    cv_text(x + pw + 8, 203 - pby, &FONT_B, who, TXT);
    if (lfos_at(T_V1, T_FX - T_V1)) badge((float)(x + w + 14), 210.5f);
}
static int32_t knob_at(int32_t to)       /* how far the setting stands, 0 .. 100 */
{
    const place_t *p = &set.pl[(to - T_FX) / 3];
    const int32_t w = (to - T_FX) % 3;
    return !w ? p->amount : is_time(p->fx, w - 1) ? p->p[0] * 100 / (TOY_TIMES - 1) : p->p[w - 1];
}
static int undoing(uint32_t now) { return ui.home_at && ui.page == PG_HOME && ui.differs && now - ui.home_at >= 300u; }
static void draw_page(uint32_t band, uint32_t now)
{
    const float x0 = 116, hop = an.hop * (1 - an.hop) * 4 * 10;
    int32_t i;
    pby = (int32_t)band * BAND;
    cv_begin(240, BAND, GROUND);
    if (ui.page != PG_HOME) behind();
    switch (ui.page) {
    case PG_FX: fx_page(now); return;
    case PG_SAVE: if (ui.jams) jams_page(); else save_page(); return;
    case PG_RESET: reset_page(now); return;
    case PG_LFO: lfo_page(now); return;
    case PG_SEQ: seq_page(now); return;
    case PG_TRK: looper_page(now); return;
    case PG_MIX: mixer_page(now); return;
    case PG_DRM: drum_page(now); return;
    case PG_ENV: env_page(now); return;
    case PG_FEN: fen_page(now); return;
    case PG_ACC: acc_page(now); return;
    case PG_ARP: arp_page(now); return;
    case PG_SET: set_page(now); return;
    default: break;
    }
    scene(x0);
    if (look.theme == TH_COMIC) tadpole(x0, 98 + an.bob * .7f - hop, 46);
    home_info(now);
    if (boxed() || undoing(now)) return;
    (void)label(now, 1);
    if (now < ui.show_until) {           /* the pair of knobs in use: names and bars */
        const int32_t flt = ui.show;
        const int32_t to[2] = {flt ? knob_to(2) : 0, flt ? knob_to(3) : 0};
        int32_t at[2];
        for (i = 0; i < 2; i++) at[i] = to[i] ? (to[i] - T_FX) / 3 : -1;
        if (!flt) sound_name(156);
        else if (at[0] == at[1]) { const char *const both = at[0] < 0 ? "FILTER" : FX_NAME[set.pl[at[0]].fx]; big_name(120 - text_w(&FONT_L, both) / 2, 156, both); }
        else for (i = 0; i < 2; i++) {   /* each of its own: the name over its knob, filled while that is turned */
            const int in = ui.hot == i || now - ui.turned[i] < 500u;
            pill(14 + 112 * i, 164, 100, 22, in ? ROW1 : ROW0);
            text_mid(64 + 112 * i, 168, &FONT_B, at[i] < 0 ? "FILTER" : FX_NAME[set.pl[at[i]].fx], in ? ROW1T : ROW0T);
        }
        for (i = 0; i < 2; i++) {
            const int32_t one = !flt && !VSET[set.sound].n[1][0], x = one ? 70 : i ? 126 : 14, v = to[i] ? knob_at(to[i]) : flt ? i ? set.reso : set.cut : set.v[set.sound][i];
            const char *s = to[i] ? (to[i] - T_FX) % 3 ? FSET[set.pl[(to[i] - T_FX) / 3].fx].n[(to[i] - T_FX) % 3 - 1] : "AMOUNT" : flt ? i ? "RESONANCE" : "CUTOFF" : VSET[set.sound].n[i];
            if (one && i) break;
            if (!flt && !i && set.sound == S_VOICE && v < 3) s = "LA LO LE";      /* (VOWEL at 0: a new one each note) */
            text_mid(x + 50, 194, &FONT_B, s, TXT);
            bar(x, 216, 100, v, ui.hot == i || (flt && now - ui.turned[i] < 500u));
        }
        return;
    }
    preset_name();
    if (((set.more.snap & 1) || set.trans != 12)) {
        char q[36] = "", w[8];
        if ((set.more.snap & 1)) (void)scale_text(q);
        if (set.trans != 12) { signed_number(w, set.trans - 12); text_cat(q, (set.more.snap & 1) ? "  " : "TRANSPOSED "); text_cat(q, w); }
        text_mid(120, 222, &FONT_B, q, TXT);
    }
}

/* ------------------------------------------------------------ start-up --- */
/* two seconds: far away it sleeps, wakes, races at the screen, bumps into it, and there it is, in its theme's own world. t: ms since it began */
#define INTRO_MS 2000
static uint16_t first_ground(int32_t theme) { return theme == TH_INK ? SHEET : theme == TH_METER ? WOOD : SUN; }
static void intro_page(int32_t t)
{
    static const uint8_t DIR[12] = {3, 17, 23, 38, 47, 60, 71, 83, 96, 104, 117, 124};         /* the streaks' ways, in 128ths of a turn */
    const float far = 9;
    const uint16_t ground = first_ground(look.theme), streak = look.theme == TH_INK ? blend(SHEET, BLACK, 70) : RGB(255, 226, 140);
    const int shut = t < 400 || (t >= 1560 && t < 1660);
    float r = far, x = 120, y = 97, u, line, eye;
    int32_t i;
    cv_begin(240, BAND, ground);
    if (t >= 1160) {                     /* its world comes up behind it */
        const int32_t up = t < 1480 ? (1480 - t) * (1480 - t) / 1024 : 0;
        if (look.theme == TH_INK) hills(up);
        else if (look.theme == TH_METER) grille();
        else { rays(120, 98, blend(ground, CREAM, 90)); halftone(196, 4.2f, blend(ground, CREAM, 150)); }
    }
    if (t >= 400 && t < 520) { u = (float)(t - 400) / 120; y -= 24 * u * (1 - u); }              /* it starts */
    if (t >= 520) {                      /* nearer, ever faster */
        u = fm_minf((float)(t - 520) / 520, 1);
        r = far * fm_exp2f(fm_log2f(124 / far) * u * (0.35f + 0.65f * u));
        y = 97 + 20 * u;
        if (t < 1040) {
            x += 5 * (1 - u) * fm_sinf((float)t * 0.045f);
            for (i = 0; i < 12; i++) {   /* what it races past */
                const float a = (float)DIR[i] * (FM_TWO_PI / 128), q = (float)((t * 2 + i * 377) % 640) / 640, d = 26 + 150 * q * q, n = 5 + 30 * q;
                stick(120 + d * fm_cosf(a), 105 + d * fm_sinf(a), 120 + (d + n) * fm_cosf(a), 105 + (d + n) * fm_sinf(a), 1.5f + 3.5f * q, streak);
            }
        }
    }
    if (t >= 1160) {                     /* back to its place, a little too far, and there */
        u = fm_minf((float)(t - 1160) / 320, 1);
        r = 46 + 78 * (1 - u) * (1 - u) * fm_cosf(u * 4.2f);
        y = 98 + 19 * (1 - u) * (1 - u);
    }
    body(x, y, r);
    line = fm_maxf(r * .10f, 1.5f); eye = fm_maxf(r * .125f, 1.4f);
    for (i = -1; i <= 1; i += 2) {
        const float cx = x + r * .40f * (float)i, cy = y - r * .16f;
        if (shut) stick(cx - eye, cy, cx + eye, cy, line, EYES); else disc(cx, cy, eye, EYES, 1);
    }
    if (t >= 440 && t < 1160) oval(x, y + r * .42f, fm_maxf(r * .15f, 1.4f), fm_maxf(r * .21f, 1.8f), MOUTH);
    else if (t >= 1160) for (i = 0; i < 5; i++) {
        const float q = -1 + (float)i * .4f, z = q + .4f;
        stick(x + r * .19f * q, y + r * (.40f + .10f * (1 - q * q)), x + r * .19f * z, y + r * (.40f + .10f * (1 - z * z)), line, EYES);
    }
    if (t < 400) {                       /* z, z, Z */
        if (t >= 60) cv_text(136, 78 - pby, &FONT_XS, "Z", TXT);
        if (t >= 150) cv_text(147, 64 - pby, &FONT_B, "Z", TXT);
        if (t >= 240) cv_text(160, 40 - pby, &FONT_L, "Z", TXT);
    }
    if (t >= 1380) {
        const int32_t w = text_w(&FONT_L, "TADPOLE");
        big_name(120 - w / 2, t < 1440 ? 176 : t < 1500 ? 170 : 173, "TADPOLE");
        if (look.theme == TH_INK && t >= 1600) seal(120 + w / 2 + 10, 182);
    }
}
/* the screen as the power comes on, before anything else is ready: its colour only, so that the picture begins without a flash. (The very
 * first time after v0.0.19 its themes' numbers are still there: that once it may be another colour) */
void app_splash(void)
{
    int32_t head[7], theme;                  /* (settings_t: theme is the 7th) */
    uint32_t b;
    theme = plat_store_head(OBJ_SETTINGS, head, sizeof head) == (int)sizeof head && head[0] == (int32_t)SET_MAGIC && head[6] > 0 && THEME_OK(head[6]) ? head[6] : TH_COMIC;
    for (b = 0; b < 3u; b++) { cv_begin(240, BAND, first_ground(theme)); cv_blit(0, (int32_t)b * BAND); }
}
