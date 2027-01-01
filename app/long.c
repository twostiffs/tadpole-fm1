/* SPDX-License-Identifier: GPL-3.0-only */
/* LONG: the third recording, under the two loops. All you play for some minutes, on the keys or the Otamatone, and what you turn meanwhile, just as it was: a list of what happens and when
 * (dsp/toy.h TAKE_*). It has room for so many things, not so many minutes. It begins with the longest loop, and is as long as a whole number of its rounds, so that they go on together.
 * It plays through your own voices, so while it does the keys, MIDI's notes and the Otamatone say nothing. One is kept in each slot, beside its loops (jams.c). */
#define LONG_MAGIC 0x314C4154u           /* "TAL1" */
enum { LONG_T = TOY_LOOPS };             /* among the loops: the one after them */
static uint8_t hard_;                    /* the key that is pressed now (MIDI's) was struck hard */
#define EAR_LAG 40u                      /* ms a note of the Otamatone's was there before it is heard here; and so long it must stay */
#define EAR_SURE 50u
#define EAR_GAP 20u                      /* so long a silence is one */
static struct {
    struct { int32_t key, i, at; } down[FINGERS];            /* the notes that sound: key, + 1; which of the things; since */
    int32_t from, last;                  /* the sixteenth since PLAY it began at; when the last thing was, in TAKE_TICKs */
    int32_t top, way;                    /* a vibrato: how far it went, and which way, 1 or -1 */
    uint32_t top_at, turn_at;            /* when it was there; when it last turned */
    int32_t pitch, still, begins;        /* the Otamatone's as it is written, and where it stays; begins: it plays from that sixteenth on, 0: it does not wait */
    uint32_t still_at, wrote_at, seen, turned[MOVE_N];
    uint8_t full, fresh;                 /* fresh: just recorded, and not heard yet */
} lg;
static int32_t long_ms(int32_t len) { return (int32_t)((float)len * 15000.0f / (float)tempo_now()); }
static int32_t long_q(void)              /* the loop with the longest round; -1: there is none */
{
    int32_t q, b = -1;
    for (q = 0; q < TOY_LOOPS; q++) if (has_loop(q) && (b < 0 || (float)steps(q) * PACE[sq.pace[q]].pace > (float)steps(b) * PACE[sq.pace[b]].pace)) b = q;
    return b;
}
static uint32_t long_made;               /* another LONG each time (jams.c loops_mark) */
static void long_none(void) { long_made++; memset(&lng, 0, sizeof lng); memset(&lg, 0, sizeof lg); ctl.take_n = 0; }
static int32_t long_at(uint32_t ago)     /* so many ms ago, in TAKE_TICKs since it began */
{
    float t;
    toy_status(&st);
    if (st.drum_n < 0) return 0;
    t = (float)(st.drum_n - lg.from) + st.clock - (float)(int32_t)st.clock - (float)ago * (float)tempo_now() * (1 / 15000.0f);
    return t < 0 ? 0 : (int32_t)(t * TAKE_TICK + 0.5f);
}
static int32_t long_put(int32_t what, uint32_t low, int32_t at)                  /* which one it is; -1: it is full */
{
    int32_t gap;
    if (at < lg.last) at = lg.last;
    for (gap = at - lg.last; lng.n < LONG_N - 1 && gap > TAKE_GAP; gap -= TAKE_GAP) lng.ev[lng.n++] = TAKE(0, TAKE_GAP, TAKE_REST);
    if (lng.n >= LONG_N - 1) lg.full = 1;                    /* (one is left, for what still sounds then) */
    if (lng.n >= LONG_N || gap > TAKE_GAP) return -1;
    lng.ev[lng.n] = TAKE(what, gap, low);
    lg.last = at;
    return lng.n++;
}
static void long_up(int32_t key, int32_t at)
{
    int32_t k;
    for (k = 0; k < FINGERS; k++) if (lg.down[k].key == key + 1) {
        lng.ev[lg.down[k].i] = (lng.ev[lg.down[k].i] & ~8191u) | take_len_of(at - lg.down[k].at);
        lg.down[k].key = 0;
    }
}
static void long_down(int32_t note, int32_t key, int32_t at)
{
    int32_t k, i;
    long_up(key, at);
    for (k = 0; k < FINGERS && lg.down[k].key; k++) {}
    if (hard_ && lng.p.sound == S_ACID && k < FINGERS) (void)long_put(0, TAKE_REST | TAKE_HARD, at);
    if (k == FINGERS || (i = long_put(clamp(note, 2, 127), 8191u, at)) < 0) return;
    lg.down[k].key = key + 1; lg.down[k].i = i; lg.down[k].at = at;
}
static float round_at(int32_t q);
static void knobs_now(int32_t *v);
static void long_begin(void)             /* now: what was there is gone */
{
    long_none();
    toy_status(&st);
    lg.from = st.drum_n < 0 || rec.arm == 2 ? 0 : st.drum_n - (int32_t)round_at(LONG_T);
    lng.magic = LONG_MAGIC;
    preset_get(&lng.p); lng.share = fx_share;
    lng.vol = mx.vol[TR_YOU]; lng.pan = mx.pan[TR_YOU]; lng.wet = mx.wet[TR_YOU];
}
static void long_tick(uint32_t now)      /* while it records: the Otamatone's pitch where it goes, and the knobs */
{
    const float h = st.heard;
    int32_t v[MOVE_N], k;
    {   /* the sound is as you leave it, but for what goes into the list */
        preset_t p;
        preset_get(&p);
        if (p.sound == lng.p.sound) { p.v[0] = lng.p.v[0]; p.v[1] = lng.p.v[1]; p.cut = lng.p.cut; p.reso = lng.p.reso; lng.p = p; lng.share = fx_share; }
    }
    if (h > 0) {
        const int32_t p = clamp((int32_t)((h + 12.0f * (float)set.octave) * 32 + 0.5f), 1, 4095), s = p > lg.still ? p - lg.still : lg.still - p;
        int32_t d = p > lg.pitch ? p - lg.pitch : lg.pitch - p;
        lg.seen = now;
        if (s > 3) { lg.still = p; lg.still_at = now; }
        /* where a vibrato turns, as it was there */
        if (!lg.pitch) { lg.top = p; lg.top_at = now; lg.way = 1; lg.turn_at = now - 1000u; }
        else if ((p - lg.top) * lg.way >= 0) { lg.top = p; lg.top_at = now; }
        else if ((lg.top - p) * lg.way >= 5) {
            const int32_t far = lg.top > lg.pitch ? lg.top - lg.pitch : lg.pitch - lg.top;
            if (far > 3 && lg.top_at - lg.wrote_at >= 30u) { (void)long_put(0, (uint32_t)lg.top, long_at(now - lg.top_at + EAR_LAG)); lg.pitch = lg.top; lg.wrote_at = lg.top_at; lg.turn_at = now; }
            lg.way = -lg.way; lg.top = p; lg.top_at = now;
            d = p > lg.pitch ? p - lg.pitch : lg.pitch - p;
        }
        /* as a slide goes, near a half tone at a time; and where it comes to rest */
        if (!lg.pitch || (now - lg.wrote_at >= 45u && (d > (now - lg.turn_at < 220u ? 40 : 14) || (d > 3 && now - lg.still_at >= 80u)))) { (void)long_put(0, (uint32_t)p, long_at(EAR_LAG)); lg.pitch = p; lg.wrote_at = now; }
    } else if (lg.pitch && now - lg.seen > EAR_GAP) { (void)long_put(0, 0, long_at(now - lg.seen)); lg.pitch = 0; }
    knobs_now(v);
    for (k = 0; k < MOVE_N; k++) if (v[k] != rec.knob[k] && now - lg.turned[k] >= 60u) { (void)long_put((int32_t)TAKE_KNOB, (uint32_t)(k << 10 | v[k]), long_at(0)); rec.knob[k] = v[k]; lg.turned[k] = now; }
}
static float round_len(int32_t q);
static void long_end(void)               /* it is over: as many rounds as it has begun (a hair into the next is none) */
{
    const int32_t at = long_at(0), len = (int32_t)round_len(LONG_T);
    int32_t k, any = 0;
    for (k = 0; k < FINGERS; k++) if (lg.down[k].key) long_up(lg.down[k].key - 1, at);
    if (lg.pitch) (void)long_put(0, 0, at);
    for (k = 0; k < lng.n; k++) any |= take_what(lng.ev[k]) > 1 || (!take_what(lng.ev[k]) && (lng.ev[k] & 4095u));
    if (!any) { long_none(); return; }
    k = (at / TAKE_TICK - 2 + len - 1) / len;
    lng.len = len * (k < 1 ? 1 : k);
    lng.on = lg.fresh = 1; long_made++;
}
static void hold_set(int on);
static void long_go(int on, int32_t from)                    /* it plays from that sixteenth on; or not any more: it is you again */
{
    lg.begins = 0;
    if (on) { hold_set(0); lg.fresh = 0; }
    if (!on && lng_now) put_new |= 1;
    ctl.take = lng.ev; ctl.take_n = lng.n; ctl.take_len = lng.len; ctl.take_from = from;
    lng_now = on != 0;
    seq_out();
    ways_fit();
    apply();
}
static int long_has(void) { return lng.n && !(rec.on && rec.to == LONG_T); }
static int32_t long_left(void) { return LONG_N - lng.n; }
static int32_t long_minutes(void)        /* how long that is, in seconds: at the pace so far, once there has been some; else at three things a second */
{
    const int32_t s = long_ms((lg.last + TAKE_TICK - 1) / TAKE_TICK) / 1000;
    return lng.n < 24 || s < 10 ? long_left() / 3 : (int32_t)((float)long_left() * (float)s / (float)lng.n);
}
/* a key while it plays */
static void long_warn(void) { ui.lock_until = plat_ms() + 1500u; speak("KEYS ARE OFF WHILE LONG PLAYS. PLAY: STOP"); }
static void rec_end(void);
static void long_switch(int on)          /* K1 on its row. While they play: it comes in with the longest loop */
{
    if (!long_has()) { app_say("NOTHING THERE YET", ""); return; }
    lng.on = on != 0;
    speak(on ? "ON" : "OFF");
    lg.begins = 0;
    if (!on) { if (lng_now) long_go(0, 0); return; }
    toy_status(&st);
    if (!sq.on || lng_now || st.drum_n < 0) return;
    rec_end();
    lg.begins = st.drum_n + (int32_t)(round_len(LONG_T) - round_at(LONG_T) + 0.5f);
    if (lg.begins < 1) lg.begins = 1;
}
static void long_wait(void) { if (lg.begins && !rec.on && !rec.arm && lng.on && sq.on && st.drum_n >= lg.begins) long_go(1, lg.begins); }
