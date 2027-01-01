/* SPDX-License-Identifier: GPL-3.0-only */
/* The editor's hands (tools/presets): TADPOLE built for the browser, its whole sound, played from the page. app/app.c takes this in with -DTADPOLE_PAGE
 * (make_page.py), so none of it is in the firmware. The page keeps a slot's bytes as the FM-1 has them (app/jams.c jam_t); here they become what plays, checked
 * as the FM-1 checks them: what is heard in the page is what is sent */
#pragma push_macro("__attribute__")      /* (fm1-base's simulator does without them till its end) */
#undef __attribute__
#define EDX __attribute__((used, visibility("default")))
static union { jam_t jam; preset_t preset; heard_t heard; long_t take; uint8_t b[sizeof(long_t)]; } ed;     /* what goes in and comes out */
EDX uint8_t *ed_buf(void) { return ed.b; }
/* a slot with nothing in it */
EDX int32_t ed_none(void) { memset(jam.head.name, 0, NAME_LEN); memset(&ed, 0, sizeof ed); jam_out(&ed.jam); ed.jam.own.on = 0; return (int32_t)JAM_PLAIN; }
/* n bytes of a slot: they play, and play on if they did. 1: done; 2: but the loops' effects do not all have room; 0: no slot this version takes */
EDX int32_t ed_jam(int32_t n)
{
    static const preset_t NO_ONE;
    plan_t q;
    if (n < (int32_t)JAM_OLD || n > (int32_t)sizeof ed.jam) return 0;
    memset(ed.b + n, 0, sizeof ed.b - (uint32_t)n);
    if (!jam_ok(&ed.jam)) return 0;
    jam_in(&ed.jam);
    put_new |= 1; ways_fit(); apply();
    return plan_with(&NO_ONE, 0, &q, 1) ? 2 : 1;
}
/* and its LONG, n bytes (0: none). It plays from the next round on, if they play. 1: done; 0: none this version takes */
EDX int32_t ed_long(int32_t n)
{
    const uint32_t head = (uint32_t)(sizeof lng - sizeof lng.ev);
    const int was = lng_now;
    long_none();
    if (n >= (int32_t)head && n <= (int32_t)sizeof lng) {
        memcpy(&lng, &ed.take, (uint32_t)n);
        if (n != (int32_t)head + 4 * lng.n || !long_ok()) long_none();
    }
    if (was) long_go(0, 0);
    if (sq.on && lng.n && lng.on) long_switch(1);
    put_new |= 1; ways_fit(); apply();
    return !n || lng.n;
}
/* the exports: one track by itself (a bit each: LONG, loop 1, loop 2, the drums; 0: all), and what was struck (dsp/toy.h page_t) */
EDX void ed_only(uint32_t who) { toy_page.only = who; }
EDX page_t *ed_page(void) { return &toy_page; }
/* you play the preset in there. 1: done; 2: without an effect, as there is no room for it beside the loops'; 0: no preset */
EDX int32_t ed_you(void)
{
    const preset_t p = ed.preset;
    if (!preset_ok(&p)) return 0;
    preset_put(&p); put_new |= 1; ways_fit(); apply();
    return plan.out ? 2 : 1;
}
/* the preset in there, as a loop keeps the sound of it (jam_loop_t's first bytes) */
EDX int32_t ed_heard(void)
{
    const preset_t p = ed.preset;
    preset_t was;
    if (!preset_ok(&p)) return 0;
    preset_get(&was);
    preset_put(&p); apply();
    ed.heard = (heard_t){.v1 = ctl.v1, .v2 = ctl.v2, .cut = ctl.cut, .reso = ctl.reso, .env_a = ctl.env_a, .env_d = ctl.env_d, .env_s = ctl.env_s, .env_r = ctl.env_r, .fen_a = ctl.fen_a, .fen_d = ctl.fen_d, .fen_s = ctl.fen_s, .fen_by = ctl.fen_by, .sound = ctl.sound};
    preset_put(&was); apply();
    return (int32_t)sizeof ed.heard;
}
/* MY BEAT as a copy of that beat; DRUM_OFF: an empty one */
EDX int32_t ed_own(int32_t drums) { toy_own_from((own_t *)(void *)ed.b, drums); return (int32_t)sizeof(own_t); }
/* the loop it comes with (the emulator's page) */
EDX void ed_first(void) { loop_first(); }
EDX void ed_play(int32_t on) { seq_run(on); }
EDX void ed_key(int32_t note, int32_t on) { note_ev(note, on); }
EDX void ed_strike(int32_t j, int32_t hard, int32_t hits, int32_t shape, int32_t slow) { static uint32_t n; ctl.strike = ++n << 10 | TOY_STRIKE(j, hard, hits, shape, slow); }
/* where they are: 0, 1 the loops' steps; 2 sixteenths since PLAY. -1: they stand */
EDX float ed_at(int32_t which) { toy_status_t s; toy_status(&s); return which < 2 ? s.loop_at[which] : (float)s.drum_n; }
EDX int32_t ed_thin(void) { toy_status_t s; toy_status(&s); return s.thin; }
#pragma pop_macro("__attribute__")
