/* SPDX-License-Identifier: GPL-3.0-only */
/* The keys, the buttons and the knobs, and what each does on every page; the USB port; when things are kept. */
/* -------------------------------------------------------------------- UI --- */
static struct {
    uint32_t keys, btn, show_until, home_at, time_until, turned_at, save_at, save_down, down_at, awake, woke, alone, say_until, since, input_since, pk_t, pk_last, batt_at;
    char say[32];
    uint32_t tried_until;                /* the FX page: an effect there is no room for is looked at */
    uint8_t tried;
    uint8_t card, live, input_done, bad, synced;
    uint8_t down, used;                  /* a button that does more when held: which + 1; it was used so: it is no tap */
    uint8_t peek, back, leave;                  /* a page that is there while its button is held: which button + 1; the page to go back to */
    uint8_t dark;
    uint8_t knob;                        /* the knob being turned (EN_*), + 1; turned_at: since when; */
    int8_t way;                          /* and which way */
    uint8_t batt, batt_new;              /* BATT_*: what the battery's picture shows; what it is to show, if it stays so */
    uint8_t page, differs, row;
    uint8_t from;                        /* the page SAVE was pressed on: back there */
    uint8_t jams;                        /* the SAVE page is the loops' (jams.c) */
    uint8_t wipe, flipped;               /* the SAVE page is at DELETE; a page's button, held, has switched what it is for */
    uint32_t intro;                      /* the start-up's picture since then; 0: over */
    uint8_t shout_at;                    /* the large part of it begins there */
    uint32_t lock_until;                 /* LONG plays, and a key was pressed: the padlock is shown until then (long.c) */
    uint32_t turned[2];                  /* K3 and K4 on the main screen: turned last then */
    uint32_t shout_until;                /* what is said stands in a box in the middle until then (app_shout) */
    int8_t target;                       /* the preset SAVE would write */
    uint8_t show;                        /* the two settings shown: 0 the voice's, 1 the filter's */
    int8_t hot;                          /* the one in hand, 0 1; -1 neither */
} ui;
static toy_status_t st;

static void say_it(const char *a, const char *b, uint32_t room)                  /* room: so many letters, or only b */
{
    char t[64];
    uint32_t i = 0, k;
    if (refused) return;
    for (k = 0; k < 30u && a[k]; k++) t[i++] = a[k];
    if (b[0]) t[i++] = ' ';
    for (k = 0; k < 30u && b[k]; k++) t[i++] = b[k];
    t[i] = 0;
    a = i > room && b[0] ? b : t;         /* (no room for both: what became of it) */
    for (k = 0; k < room && a[k]; k++) ui.say[k] = a[k];
    ui.say[k] = 0;
    ui.say_until = plat_ms() + 1800u; ui.shout_until = 0;
    if (ann_on()) ann_say(t, 0, ANN_NOW);
}
void app_say(const char *a, const char *b) { say_it(a, b, 23); }
static void number(char *t, const char *s, int32_t v);
static void text_cat(char *d, const char *s);
/* what is turned, and how far: where the page's name is, for a moment (a screen reader has the name already) */
static void tell(const char *name, int32_t v, const char *unit)
{
    char n[21], t[32];
    uint32_t k;
    if (refused) return;
    for (k = 0; k < 19u && name[k]; k++) n[k] = name[k];         /* (LO-FI REVERB CRUNCH 100 is the longest) */
    n[k++] = ' '; n[k] = 0;
    number(t, n, v);
    text_cat(t, unit);
    for (k = 0; k < 23u && t[k]; k++) ui.say[k] = t[k];
    ui.say[k] = 0;
    ui.say_until = plat_ms() + 1200u; ui.shout_until = 0;
}
static void app_shout(const char *a, const char *b)          /* the same, and over any page for a moment: b large (or, without one, the last word of a) */
{
    int32_t k = 0;
    if (refused) return;
    say_it(a, b, 30);
    ui.shout_until = plat_ms() + 1200u;
    if (ui.say[23]) ui.say_until = ui.shout_until;           /* (too long to stand at the top after that) */
    ui.shout_at = 0;
    for (; ui.say[k]; k++) if (ui.say[k] == ' ' && !b[0]) ui.shout_at = (uint8_t)(k + 1);
    if (b[0]) { for (k = 0; a[k]; k++) {} if (ui.say[0] == a[0] && k < 30 && ui.say[k] == ' ') ui.shout_at = (uint8_t)(k + 1); }
}
static void told(const char *name, const char *is)           /* the same, where it is a word */
{
    int32_t k = 0;
    if (refused) return;
    while (*name && k < 22) ui.say[k++] = *name++;
    if (k < 22) ui.say[k++] = ' ';
    while (*is && k < 23) ui.say[k++] = *is++;
    ui.say[k] = 0;
    ui.say_until = plat_ms() + 1200u; ui.shout_until = 0;
}
static void speak(const char *s) { if (ann_on() && !refused) ann_say(s, 0, ANN_NOW); }
static void keep_now(const char *done)   /* at once, and says so */
{
    if (store_all() == 0) app_shout(done, "");
    else app_shout("NOT", "SAVED");
}

enum { PG_HOME, PG_FX, PG_SAVE, PG_SET, PG_LFO, PG_SEQ, PG_ENV, PG_ARP, PG_RESET, PG_TRK, PG_MIX, PG_DRM, PG_FEN, PG_ACC, NPG };
enum { ROW_OUT, ROW_THEME, ROW_SYNC, ROW_LIGHT, ROW_DARK, ROW_RESET, NROW };
static void show(int32_t which, int32_t hot, uint32_t ms) { ui.show = (uint8_t)which; ui.hot = (int8_t)hot; ui.show_until = plat_ms() + ms; if (which && hot >= 0) ui.turned[hot] = plat_ms() | 1u; }
static void seq_first_of_all(void);
static int rec_lost(void);
static void page_go(int32_t p)
{
    static const char *const N[NPG] = {0, "EFFECTS", "SAVE", "SETTINGS", "LFO", "SLICER", "AMP ENVELOPE", "ARPEGGIO", "RESET. HOLD SAVE TO ERASE EVERYTHING", "SEQUENCER", "MIXER", "DRUM MACHINE", "FILTER ENVELOPE", "ACCENTS"};      /* (as PG_*) */
    ui.page = (uint8_t)p;
    ui.hot = -1;
    ui.show_until = ui.say_until = ui.shout_until = 0;
    speak(p == PG_HOME ? SOUND_N[set.sound] : N[p]);
}
/* the knobs. How long since this one gave its last click, the same way: ms */
static uint32_t knob_since(int32_t e)
{
    const uint32_t now = plat_ms(), since = ui.way == (e > 0 ? 1 : -1) ? now - ui.turned_at : 1000u;
    ui.turned_at = now; ui.way = e > 0 ? 1 : -1;
    return since;
}
static void knob_is(int32_t k) { if (ui.knob != k + 1) { ui.knob = (uint8_t)(k + 1); ui.way = 0; } }
static int32_t turned(int32_t e) { const uint32_t since = knob_since(e); return e * (since < 45u ? 8 : since < 90u ? 3 : 1); }     /* a click is one, more when it is turned fast */
/* along a list of n: it stops at both ends, so that you know where you are; turned fast it goes some at a time in a long one */
static int32_t along(int32_t i, int32_t n, int32_t e)
{
    const int32_t s = knob_since(e) < 40u ? clamp(n / 5, 1, 8) : 1;
    return clamp(i + (e > 0 ? s : -s), 0, n - 1);
}
static void sound_go(int32_t e)
{
    const int32_t to = ORDER[along(place_in(ORDER, S_N, set.sound), S_N, e)];
    show(0, -1, 1600);                   /* (its two knobs, by name, for a moment) */
    if (to == set.sound) return;         /* (the last one there is) */
    set.sound = to;
    changed();
    speak(SOUND_N[set.sound]);
}
static void text_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void number(char *t, const char *s, int32_t v)        /* "PRESET 12" */
{
    while (*s) *t++ = *s++;
    if (v > 99) { *t++ = (char)('0' + v / 100); v %= 100; *t++ = (char)('0' + v / 10); v %= 10; }
    if (v > 9) *t++ = (char)('0' + v / 10);
    *t++ = (char)('0' + v % 10);
    *t = 0;
}
/* presets left with changes that were not saved: they wait, till the power goes, for you to come back (the last four) */
static struct { preset_t p; int32_t at; } away[4];           /* at: which + 1; 0: free */
static void away_drop(int32_t k) { uint32_t i; for (i = 0; i < 4u; i++) if (away[i].at == k + 1) away[i].at = 0; }
static uint32_t in_use(void);
static void preset_go(int32_t k)         /* (the same one: as it was saved) */
{
    char t[16 + NAME_LEN];
    uint32_t i;
    int back = 0, lost;
    if (k == set.preset) away_drop(k);
    else if (differs()) {
        away_drop(set.preset);
        for (i = 3; i; i--) away[i] = away[i - 1];
        preset_get(&away[0].p);
        away[0].at = set.preset + 1;
    }
    lost = rec_lost();
    set.preset = k;
    preset_put(&set.pre[k]);
    ui.show_until = ui.say_until = 0;
    for (i = 0; i < 4u; i++) if (away[i].at == k + 1) { preset_put(&away[i].p); away[i].at = 0; back = 1; break; }
    changed();
    if (back) app_say("WITH YOUR CHANGES", "");
    else if (fx_share < 100 && (in_use() >> B_FX & 1u)) tell("EFFECTS", fx_share, " %");          /* (SELECT is turned down: so that you know) */
    number(t, "PRESET ", k + 1);
    text_cat(t, " "); text_cat(t, name_of(k));
    speak(t);
    if (lost) app_shout("NEW SOUND:", "REC OFF");
}
/* one of yours is gone: those after it move up. If it was the one that plays, the one that takes its place plays */
static void preset_delete(int32_t k)
{
    char t[16];
    uint32_t i;
    int32_t j;
    page_go(ui.from);
    if (k < locked()) return;            /* (a built-in one: never) */
    for (j = k; j < set.npre - 1; j++) { set.pre[j] = set.pre[j + 1]; memcpy(names.name[j], names.name[j + 1], NAME_LEN); }
    set.npre--;
    name_set(set.npre, "");
    names_new = 1;
    away_drop(k);
    for (i = 0; i < 4u; i++) if (away[i].at > k + 1) away[i].at--;
    if (k < set.preset) set.preset--;
    else if (k == set.preset) {
        if (set.preset >= set.npre) set.preset = set.npre - 1;
        preset_put(&set.pre[set.preset]);
        for (i = 0; i < 4u; i++) if (away[i].at == set.preset + 1) { preset_put(&away[i].p); away[i].at = 0; break; }
    }
    {   /* room for a built-in one that had none: yours stand one further on */
        const int32_t n = locked(), up = settle();
        if (up) for (i = 0; i < 4u; i++) if (away[i].at > n) away[i].at += up;
    }
    changed();
    number(t, "DELETED ", k + 1);
    keep_now(t);
}
/* what the SAVE page does: 0 replace one of yours, 1 a new one, 2 delete one of yours; 3 there is no room, and none of yours is chosen yet */
static void jams_open(void);
static void jams_press(void);
static void jams_none(void);
static void jams_turn(int32_t e);
static int32_t save_does(void) { return ui.target < 0 ? 3 : ui.wipe ? 2 : ui.target == set.npre; }
static void save_press(void)
{
    char t[16];
    if (ui.page == PG_TRK || ui.page == PG_MIX || ui.page == PG_DRM) { ui.from = ui.page; jams_open(); return; }
    if (ui.page == PG_SAVE && ui.jams) { jams_press(); return; }
    if (ui.page != PG_SAVE) { ui.jams = 0; ui.from = ui.page; ui.target = (int8_t)(set.preset >= locked() ? set.preset : set.npre < NMAX ? set.npre : -1); ui.wipe = 0; ui.save_at = ui.save_down = plat_ms() | 1u; page_go(PG_SAVE); return; }
    if (ui.target < 0) { ui.save_at = plat_ms(); return; }
    if (ui.wipe) { preset_delete(ui.target); return; }
    if (ui.target == set.npre) set.npre++;                   /* a new one */
    if (ui.target != set.preset) name_set(ui.target, "");                      /* (another sound there: the old name is not its) */
    preset_get(&set.pre[ui.target]);
    names_new = 1;
    away_drop(ui.target);
    set.preset = ui.target;
    page_go(ui.from);
    number(t, "SAVED ", ui.target + 1);
    keep_now(t);
}
/* the SAVE page: REPLACE and DELETE (if there are any of yours), NEW (if there is room) */
static void save_turn(int32_t e)
{
    if (ui.jams) { jams_turn(e); return; }
    static const char *const N[3] = {"REPLACE", "NEW", "DELETE"};
    const int32_t was = save_does();
    int32_t k = was == 3 ? (e > 0 ? 2 : 0) : clamp(was + (e > 0 ? 1 : -1), 0, 2);
    if (k == 1 && set.npre >= NMAX) k = e > 0 ? 2 : 0;
    if (k != 1 && set.npre == locked()) k = 1;               /* (none of yours) */
    ui.wipe = k == 2;
    if (k == 1) ui.target = (int8_t)set.npre;
    else if (ui.target < 0 || ui.target == set.npre) ui.target = (int8_t)(set.preset >= locked() ? set.preset : set.npre - 1);
    ui.save_at = plat_ms();
    speak(N[k]);
}
static void reset_all(void)              /* RESET: as it came, your presets and all */
{
    factory();
    seq_first_of_all();
    jams_none();
    memset(away, 0, sizeof away);
    ctl.hold = 0;
    ui.row = 0;
    changed();
    page_go(PG_HOME);
    keep_now("LIKE NEW!");
}
static void knobs_let(int32_t at)       /* another effect in that place, or none: K3 and K4 turn the filter again, if they turned it */
{
    int32_t k;
    for (k = 2; k < 4; k++) { const int32_t to = set.seq.knobs >> 4 * (k - 2) & 15; if (to && (to - T_FX) / 3 == at) knob_set(k, 0); }
}
static int trying(void) { return plat_ms() < ui.tried_until; }                   /* an effect there is no room for is in hand */
static void fx_pick(int32_t e)
{
    place_t *p = &set.pl[set.sel];
    const place_t was = *p;
    const int32_t loose = set.loose, on = set.more.on;
    const uint32_t chord = set.chord;
    const uint8_t knobs = set.seq.knobs, from = trying() ? ui.tried : p->fx, to = FX_ORDER[along(place_in(FX_ORDER, FX_N, from), FX_N, e)];
    if (to == from) { if (trying()) ui.tried_until = plat_ms() + 2500u; return; }
    p->fx = to;
    knobs_let(set.sel);
    p->amount = 50;
    p->p[0] = FSET[p->fx].v[0]; p->p[1] = FSET[p->fx].v[1];
    set.loose &= ~(1 << set.sel);
    ui.time_until = 0;
    if (p->fx == FX_RESO && !set.chord) set.chord = CHORD0;
    set.more.on |= ON_FX;                /* (it is to be heard) */
    ui.tried_until = 0;
    if (!ways_ok(0)) {                   /* no room for it: only a look, what was there plays on; K1 goes on from it */
        ui.tried = p->fx; ui.tried_until = plat_ms() + 2500u;
        *p = was; set.loose = loose; set.more.on = (uint8_t)on; set.chord = chord; set.seq.knobs = knobs;
        speak("NO ROOM");
        return;
    }
    changed();
    speak(FX_NAME[p->fx]);
}
static int reso_here(void) { return ui.page == PG_FX && set.pl[set.sel].fx == FX_RESO; }
static void chord_key(uint32_t key)      /* a string more, or one less; a fifth takes the first one's place */
{
    uint32_t n[5], c = 0, i, k = 0, had = 0;
    for (i = 0; i < 4u; i++) {
        const uint32_t q = set.chord >> (5 * i) & 31u;
        if (q == key + 1u) had = 1;
        else if (q) n[k++] = q;
    }
    if (!had) n[k++] = key + 1u;
    for (i = k > 4u ? 1u : 0u; i < k; i++) c |= n[i] << (5 * (i - (k > 4u ? 1u : 0u)));
    set.chord = c;
    changed();
}
static const char *const OUT_TXT[OUT_N] = {"FM-1", "OTAMATONE", "SPLIT"};
static void out_switch(int32_t up)
{
    set.out = (set.out + OUT_N + up) % OUT_N;
    changed();
    if (set.out != OUT_FM1 && !plat_usb_card_out()) app_say(ui.card ? "CARD HAS NO SPEAKER" : "NO SOUND CARD", "");
    else { ui.say_until = 0; speak(OUT_TXT[set.out]); }
}
static void step(uint8_t *v, int32_t e, int32_t most) { *v = (uint8_t)clamp((int32_t)*v + e, 0, most); }
static const char *row_value(int32_t k)
{
    if (k == ROW_OUT) return OUT_TXT[set.out];
    if (k == ROW_THEME) return THEME_N[set.theme];
    if (k == ROW_SYNC && set.sync == SYNC_AUTO) return "AUTO";
    if (k == ROW_RESET) return "K1";
    if (k == ROW_LIGHT) return LIGHT_N[set.light];
    if (k == ROW_DARK) return DARK[set.dark].n;
    return set.sync ? "YES" : "NO";
}
static void row_turn(int32_t e)
{
    switch (ui.row) {
    case ROW_OUT: out_switch(e > 0 ? 1 : -1); return;
    case ROW_THEME: set.theme = next_in(THEME_ORDER, NTHEME, set.theme, e > 0 ? 1 : -1); break;
    case ROW_RESET: ui.save_at = plat_ms(); ui.save_down = 0; page_go(PG_RESET); return;
    case ROW_LIGHT: step(&set.light, e > 0 ? 1 : -1, NLIGHT - 1); break;
    case ROW_DARK: step(&set.dark, e > 0 ? 1 : -1, NDARK - 1); break;
    default: set.sync = (set.sync + (e > 0 ? 1 : 2)) % 3; break;
    }
    changed();
    speak(row_value(ui.row));
}
/* PLAY held and REC tapped in time: the tempo, from the last taps (up to four gaps). A pause, or a gap unlike the others, starts afresh.
 * PLAY held and K1 turned: the tempo too, on any page */
static struct { uint32_t last, n, g[4], yours; } taps;    /* yours: the tempo was set by hand: a beat does not bring its own */
static int seq_on(void);
static void tempo_say(void)
{
    char t[24];
    number(t, synced() ? "MIDI " : "", tempo_now());
    text_cat(t, synced() || follows() || seq_on() || !timed(set.pl) ? " BPM" : " BPM (TIME IS FREE)");
    app_say(t, "");
}
static void tap(void)
{
    const uint32_t now = plat_ms(), gap = now - taps.last;
    uint32_t k, sum = 0, m;
    taps.last = now;
    if (synced()) { tempo_say(); return; }
    beat_now(BEAT_HERE);
    if (gap > 60000u / TEMPO_MIN + 100u || gap < 150u) { if (gap >= 150u) taps.n = 0; app_say("TAP AGAIN", ""); return; }
    if (taps.n && (gap * 5u > taps.g[(taps.n - 1u) & 3u] * 6u || gap * 6u < taps.g[(taps.n - 1u) & 3u] * 5u)) taps.n = 0;
    taps.g[taps.n++ & 3u] = gap;
    m = taps.n < 4u ? taps.n : 4u;
    for (k = 0; k < m; k++) sum += taps.g[k];
    taps.yours = 1;
    set.tempo = clamp((int32_t)((60000u * m + sum / 2u) / sum), TEMPO_MIN, TEMPO_MAX);
    changed();
    tempo_say();
}
static void tempo_turn(int32_t e)
{
    if (!synced()) {
        taps.yours = 1;
        set.tempo = clamp(set.tempo + turned(e), TEMPO_MIN, TEMPO_MAX);
        changed();
    }
    tempo_say();
}
static int place_turn(int32_t at, int32_t k, int32_t e)      /* the effect in place `at`: k 1 its amount, 2 and 3 its own settings. 1: it was a time */
{
    place_t *p = &set.pl[at];
    if (k < 2 || !is_time(p->fx, k - 2)) { step(k == 1 ? &p->amount : &p->p[k - 2], turned(e), 100); return 0; }
    if (!is_free(at)) {                  /* the next note, longer or shorter */
        const int32_t back = p->fx == FX_TREM, d = clamp(div_of(time_of(p)) + ((e > 0) != back ? 1 : -1), 0, NDIV - 1);
        p->p[0] = (uint8_t)(back ? SPEED(DIV[d].at) : DIV[d].at);
    } else step(&p->p[0], turned(e), TOY_TIMES - 1);
    return 1;
}
static void fx_turn(int32_t k, int32_t e)                    /* the FX page's knobs */
{
    place_t *p = &set.pl[set.sel];
    const uint32_t now = plat_ms();
    ui.hot = (int8_t)k;
    if (!k) { fx_pick(e); return; }
    ui.tried_until = 0;
    if (!p->fx) return;
    ui.time_until = place_turn(set.sel, k, e) ? now + 1600u : 0;
    changed();
    if (k == 1 || !is_time(p->fx, k - 2)) tell(k == 1 ? "AMOUNT" : FSET[p->fx].n[k - 2], k == 1 ? p->amount : p->p[k - 2], "");
    speak(k == 1 ? "AMOUNT" : FSET[p->fx].n[k - 2]);
}
/* what an LFO moves, by name */
static const char *to_name(int32_t to, char *t)
{
    static const char *const N[] = {"- - -", "", "", "CUTOFF", "RESONANCE"};
    char *d = t;
    const int fx = to >= T_FX && to < T_SEQ;
    const char *a = fx ? FX_NAME[set.pl[(to - T_FX) / 3].fx] : SOUND_N[set.sound];
    const char *b = fx ? (to - T_FX) % 3 ? FSET[set.pl[(to - T_FX) / 3].fx].n[(to - T_FX) % 3 - 1] : "AMOUNT" : VSET[set.sound].n[to == T_V2];
    if (!moves(to)) return N[0];
    if (to >= T_SEQ) return to == T_SEQ ? "SLICER AMOUNT" : "SLICER EDGE";
    if (to == T_CUT || to == T_RESO) return N[to];
    while (*a) *d++ = *a++;
    *d++ = ' ';
    while (*b) *d++ = *b++;
    *d = 0;
    return t;
}
/* K3 and K4 on the main screen: what FX's box gives them */
static const char *knob_name(int32_t k, char *t) { return knob_to(k) ? to_name(knob_to(k), t) : k == 2 ? "FILTER CUTOFF" : "FILTER RESONANCE"; }
static void knob_pick(int32_t k, int32_t e)                  /* the next thing it can turn: the filter, or a setting of an effect that is there */
{
    char t[28];
    int32_t to = knob_to(k);             /* (0: the filter, before all the others) */
    if (e > 0) { do to = to < T_FX ? T_FX : to + 1; while (to < T_SEQ && !moves(to)); if (to < T_SEQ) knob_set(k, to); }
    else if (to) { do to--; while (to >= T_FX && !moves(to)); knob_set(k, to < T_FX ? 0 : to); }
    changed();
    speak(knob_name(k, t));
}
static void knob_fx(int32_t k, int32_t to, int32_t e)        /* turned: its effect's setting */
{
    const int32_t at = (to - T_FX) / 3, which = (to - T_FX) % 3 + 1;
    const place_t *p = &set.pl[at];
    char t[36], n[8];
    show(1, k & 1, 1800);
    if (place_turn(at, which, e)) {
        changed();
        t[0] = 0;
        text_cat(t, FX_NAME[p->fx]);
        if (is_free(at)) { number(n, " ", (int32_t)(toy_time(time_of(p)) * (1000.0f / TOY_SR) + 0.5f)); text_cat(t, n); text_cat(t, " MS"); }
        else { text_cat(t, " "); text_cat(t, DIV[div_of(time_of(p))].n); text_cat(t, " "); text_cat(t, DIV[div_of(time_of(p))].kind); }
        app_say(t, "");
        return;
    }
    changed();
    tell(to_name(to, t), which == 1 ? p->amount : p->p[which - 2], "");
    speak(to_name(to, t));
}
static void lfo_turn(int32_t k, int32_t e)                   /* the LFO page's knobs */
{
    mover_t *m = &set.lfo[set.lsel];
    char t[28];
    const int32_t up = e > 0 ? 1 : -1;
    int32_t f = m->wave & LFO_FREE;
    ui.hot = (int8_t)k;
    if (!k) {                            /* the next thing there is to move */
        int32_t to = moves(m->to) ? m->to : T_NONE, was = to;
        do to += up; while (to > T_NONE && to < T_N && !moves(to));
        m->to = (uint8_t)(to < T_NONE || to >= T_N ? was : to);
        to = m->to;
        set.more.on |= ON_LFO;
        speak(to_name(to, t));
    } else if (k == 1) { step(&m->depth, turned(e), 100); tell("AMOUNT", m->depth, ""); speak("AMOUNT"); }
    else if (k == 2 && (m->wave & 7) == W_HUMAN) return;     /* (another value each note: no speed) */
    else if (k == 2) {
        step(&m->rate, f ? turned(e) : up, f ? 100 : NTURN - 1);
        if (f) tell("SPEED", m->rate, ""); else { t[0] = 0; text_cat(t, TURN[m->rate].n); text_cat(t, " "); text_cat(t, TURN[m->rate].kind); told("SPEED", t); }
        speak(f ? "SPEED" : TURN[m->rate].n);
    }
    else { m->wave = (uint8_t)(f | ((m->wave & 7) + up + W_N) % W_N); speak(WAVE_N[m->wave & 7]); }
    changed();
}
/* the slicer. Its page has the keys: the 16 white ones are its steps, the 11 black ones patterns to begin with */
static const uint8_t WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const struct { uint16_t s; const char *n; } PAT[11] = {                   /* (the first step is the lowest bit: they read from right to left) */
    {0x5555, "STRAIGHT"}, {0x4444, "OFF-BEAT"}, {0x1111, "QUARTERS"}, {0x7777, "LONG"}, {0xDDDD, "GALLOP"}, {0x5249, "DOTTED"},
    {0x4949, "PUSH"}, {0x1449, "CLAVE"}, {0x6D6D, "TRANCE"}, {0xEEEE, "PUMP"}, {0xAD6B, "BROKEN"}};
static uint32_t seq_steps(void) { return set.seq.lo | (uint32_t)set.seq.hi << 8; }
static void acc_key(uint32_t key)
{
    uint32_t i;
    for (i = 0; i < 16u; i++) if (WHITE[i] == key) { const uint32_t s = acid_get(&set.more) ^ 1u << i; acid_set(&set.more, s); changed(); speak(s >> i & 1u ? "ON" : "OFF"); }
}
static void seq_key(uint32_t key)
{
    uint32_t i, s = seq_steps(), white = 0;
    for (i = 0; i < 16u && WHITE[i] != key; i++) white += WHITE[i] < key;
    if (i < 16u) {
        s ^= 1u << i;
        if (i >= set.seq.len) { s |= 1u << i; set.seq.len = (uint8_t)(i + 1u); } /* (beyond the last: so far it goes now) */
        speak(s >> i & 1u ? "ON" : "OFF");
    } else {
        const uint32_t p = key - white;                                          /* (so many black ones are below it) */
        s = PAT[p].s;
        set.seq.len = 16;
        app_say(PAT[p].n, "");
    }
    set.seq.lo = (uint8_t)s; set.seq.hi = (uint8_t)(s >> 8);
    set.more.on |= ON_SEQ;               /* (it is to be heard) */
    if (!set.seq.amount) set.seq.amount = 100;
    changed();
}
static int32_t seq_pat(void) { int32_t i; for (i = 0; i < 11; i++) if (PAT[i].s == seq_steps()) return i; return -1; }      /* which it is; -1 one of your own */
static void seq_turn(int32_t k, int32_t e)                   /* its knobs. K1: OFF, the one of your own if there is one, then those that are ready. OFF keeps the one it had */
{
    slicer_t *q = &set.seq;
    ui.hot = (int8_t)k;
    if (!k) {
        const int32_t was = seq_pat(), p = was + (e > 0 ? 1 : -1);
        if (!(set.more.on & ON_SEQ)) {
            if (e < 0) return;
            set.more.on |= ON_SEQ;       /* (on, as it was) */
            if (!q->amount) q->amount = 100;
        } else if (p < 0) { set.more.on &= (uint8_t)~ON_SEQ; changed(); speak("OFF"); return; }
        else if (p < 11) { q->lo = (uint8_t)PAT[p].s; q->hi = (uint8_t)(PAT[p].s >> 8); }
        speak(seq_pat() < 0 ? "YOUR OWN" : PAT[seq_pat()].n);
        changed();
        return;
    }
    set.more.on |= ON_SEQ;               /* (another knob: it is to be heard) */
    if (k == 2) { step(&q->rate, e > 0 ? 1 : -1, NSTEP - 1); told("SPEED", STEP[q->rate].n); speak(STEP[q->rate].n); }
    else {
        uint8_t *const v = k == 1 ? &q->amount : &q->edge;
        step(v, turned(e), 100);
        tell(k == 1 ? "AMOUNT" : "EDGE", *v, "");
        speak(k == 1 ? "AMOUNT" : "EDGE");
    }
    changed();
}
static const char *const ENV_N[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"}, *const FEN_N[4] = {"ATTACK", "DECAY", "SUSTAIN", "AMOUNT"}, *const ARP_K[4] = {"CHORD", "PATTERN", "SPEED", "OCTAVES"};
static void arp_turn(int32_t k, int32_t e)
{
    more_t *q = &set.more;
    const int32_t up = e > 0 ? 1 : -1;
    ui.hot = (int8_t)k;
    if (!k && (q->on & ON_ARP)) {        /* K1: OFF, then the chords. OFF keeps the one it had */
        const int32_t to = along(1 + place_in(CHORD_ORDER, CHORD_N, arp_chord(q)), 1 + CHORD_N, e);
        if (to) q->arp = (uint8_t)ARP_WORD(arp_way(q), CHORD_ORDER[to - 1]); else q->on &= (uint8_t)~ON_ARP;
        changed();
        speak(to ? CHORD_TXT[arp_chord(q)] : "OFF");
        return;
    }
    if (!k && e < 0) return;
    q->on |= ON_ARP;                     /* (it is to be heard) */
    if (!k) {} else if (k == 2) step(&q->rate, up, NARPS - 1);
    else if (k == 1) q->arp = (uint8_t)ARP_WORD(ARP_ORDER[along(place_in(ARP_ORDER, ARP_N - 1, arp_way(q)), ARP_N - 1, e)], arp_chord(q));
    else { q->oct = (uint8_t)clamp(q->oct + up, 1, 3); tell("OCTAVES", q->oct, ""); }
    if (k == 2) told("SPEED", ARPS[q->rate].n);
    changed();
    speak(!k ? CHORD_TXT[arp_chord(q)] : k == 2 ? ARPS[q->rate].n : k == 1 ? ARP_NAME[arp_way(q)] : ARP_K[k]);
}
/* the scale, on the main screen: EDIT on or off; EDIT held: K1 which, K2 how hard, a key its root (any of them, and it is on) */
static const char *scale_text(char *t)
{
    t[0] = 0;
    text_cat(t, SCALE[set.more.scale].name);
    if (set.more.scale) { text_cat(t, " IN "); text_cat(t, KEY_N[set.more.root]); }
    return t;
}
#define HELD_MS 300u                     /* longer is no tap: the button's box shows */
static int editing(void) { return ui.down == B_EDIT + 1 && ui.page == PG_HOME; }
static int boxed(void) { return ui.down && (ui.used || plat_ms() - ui.down_at >= HELD_MS); }
static void scale_turn(int32_t k, int32_t e)                 /* k 2: the root is e */
{
    more_t *q = &set.more;
    char t[24];
    ui.hot = (int8_t)k;
    if (!k) q->scale = (uint8_t)along(q->scale, NSCALE, e);
    else if (k == 1) step(&q->pull, turned(e), 100);
    else q->root = (uint8_t)e;
    q->snap |= 1;
    changed();
    speak(k == 1 ? "SNAP" : scale_text(t));
}
#include "looper.c"
#include "beat.c"
#include "jams.c"
/* the knobs while a button is held: its box's */
static void box_turn(int32_t k, int32_t e)
{
    const int32_t b = ui.down - 1, up = e > 0 ? 1 : -1;
    if (b == B_FX) { ui.used = 1; if (k > 1) { ui.hot = (int8_t)k; knob_pick(k, e); } return; }
    if (b == B_EDIT && ui.page == PG_DRM) { dm_box_turn(k, e); return; }
    if (b == B_EDIT && ui.page == PG_MIX) {
        static const char *const N[4] = {"PUMP", "ATTACK", "RELEASE", ""};
        ui.used = 1; ui.hot = (int8_t)k;
        if (k == 3) mx.pon = (uint8_t)clamp(mx.pon + up, 0, 3); else step(k == 2 ? &mx.pr : k ? &mx.pa : &mx.pump, turned(e), 100);
        seq_out(); speak(k == 3 ? PUMP_ON[mx.pon] : N[k]);
        return;
    }
    if (k > 1 || b == B_REC) return;
    ui.hot = (int8_t)k;
    ui.used = 1;
    if (b == B_EDIT) { scale_turn(k, e); return; }
    if (b == B_PLAY) {
        if (!k) { tempo_turn(e); return; }
        step(&set.swing, turned(e), 100);
        speak("SWING");
    } else if (b == B_SEL) {
        if (!k) step(&set.hvol, turned(e), 100); else step(&set.hoct, up, 4);
        speak(k ? "OCTAVE" : "VOLUME");
    } else {
        if (!k) step(&set.tune, turned(e), 100); else step(&set.trans, up, 24);
        speak(k ? "TRANSPOSE" : "FINE TUNE");
    }
    changed();
}
static void env_turn(int32_t k, int32_t e)
{
    ui.hot = (int8_t)k;
    step(&set.more.env[k], turned(e), 100);
    set.more.on |= ON_ENV;
    changed();
    tell(ENV_N[k], set.more.env[k], "");
    speak(ENV_N[k]);
}
static void fen_turn(int32_t k, int32_t e)
{
    ui.hot = (int8_t)k;
    step(&set.more.fen[k], turned(e), 100);
    set.more.on |= ON_FEN;
    changed();
    tell(FEN_N[k], set.more.fen[k], "");
    speak(FEN_N[k]);
}
static void home_turn(int32_t k, int32_t e)                  /* the main screen's: the instrument's two settings, the filter's two (or what FX's box gave K3 and K4) */
{
    const uint8_t *v = set.v[set.sound];
    const char *name = k < 2 ? VSET[set.sound].n[k] : k == 2 ? "CUTOFF" : "RESONANCE";
    if (k == 1 && !name[0]) return;      /* (this one has no second setting) */
    if (k > 1 && knob_to(k)) { knob_fx(k, knob_to(k), e); return; }
    show(k >> 1, k & 1, 1800);
    if (k < 2) step(&set.v[set.sound][k], turned(e), 100);
    else if (k == 2) set.cut = clamp(set.cut + turned(e), 0, 100);
    else set.reso = clamp(set.reso + turned(e), 0, 100);
    changed();
    if (set.sound == S_CHIP && k == 0) tell(name, 1 + (v[0] * 7 + 50) / 100, "");
    else if (set.sound == S_CHIP && k == 1) tell(name, (int32_t)(1.5f * fm_exp2f(0.039f * (float)v[1]) + 0.5f), " KHZ");
    else tell(name, k < 2 ? v[k] : k == 2 ? set.cut : set.reso, "");
    speak(name);
}
static void which_turn(int32_t e)        /* the SAVE page: which preset, or which slot. After the last preset comes a new one; yours only */
{
    if (ui.jams) { jams_which(e); return; }
    {
        const int32_t a = locked(), n = set.npre + (set.npre < NMAX && !ui.wipe) - a;
        ui.target = (int8_t)(ui.target < 0 ? (e > 0 ? a : set.npre - 1) : a + along(ui.target - a, n, e));
        ui.save_at = plat_ms();
    }
}
static void knob_turn(int32_t k, int32_t e)
{
    if (ui.down) { box_turn(k, e); return; }
    if (ui.peek) ui.used = 1;
    if (ui.page == PG_SAVE) { if (!k) which_turn(e); return; }
    if (ui.page == PG_RESET) return;
    if (ui.page == PG_SET) { if (!k) row_turn(e); return; }
    if (ui.page == PG_FX) { fx_turn(k, e); return; }
    if (ui.page == PG_LFO) { lfo_turn(k, e); return; }
    if (ui.page == PG_SEQ) { seq_turn(k, e); return; }
    if (ui.page == PG_TRK) { seq_knob(k, e); return; }
    if (ui.page == PG_MIX) { mix_knob(sq.strip, k, e); return; }
    if (ui.page == PG_DRM) { dm_knob(k, e); return; }
    if (ui.page == PG_ENV) { env_turn(k, e); return; }
    if (ui.page == PG_FEN) { fen_turn(k, e); return; }
    if (ui.page == PG_ARP) { arp_turn(k, e); return; }
    home_turn(k, e);
}
static void note_ev(int32_t note, int on)    /* on: 3 struck hard */
{
    if (note < 0 || note > 127) return;
    ctl.ev[ctl.ev_w % TOY_EV] = (uint32_t)note | (uint32_t)on << 8;
    __asm__ volatile("" ::: "memory");   /* (the note before the count: the audio reads both) */
    *(volatile uint32_t *)&ctl.ev_w = ctl.ev_w + 1u;
}
#define HARD 110u                        /* so hard is an accent for ACID (a sequencer's plain notes have 100) */
static int slicing(void) { return (set.more.on & ON_SEQ) && set.seq.amount; }
static uint32_t in_use(void)             /* the buttons of the pages that do something now: half lit */
{
    const more_t *q = &set.more;
    uint32_t k, m = 0;
    if (q->on & ON_FX) for (k = 0; k < TOY_FX; k++) if (set.pl[k].fx) m |= 1u << B_FX;
    if (q->on & ON_LFO) for (k = 0; k < TOY_LFO; k++) if (moves(set.lfo[k].to) && set.lfo[k].depth) m |= 1u << B_LFO;
    if ((q->on & ON_SEQ) && set.seq.amount) m |= 1u << B_FX;
    if (seq_on()) m |= 1u << B_SEQ;
    if (((q->on & ON_ENV) && (q->env[0] || q->env[2] < 100 || q->env[3])) || ((q->on & ON_FEN) && q->fen[3])) m |= 1u << B_ENV;
    if (q->on & ON_ARP) m |= 1u << B_ARP;
    return m;
}
/* LFO, ENV or ARP held for a second: all that the page is for, off, or on again as it was. FX (the effects; on the slicer's page the slicer): as it is let go, for its
 * box is to be read first (input) */
#define FLIP_MS 1000u
static int32_t flips(int32_t page) { return page == PG_LFO ? 1 : page == PG_ENV ? 3 : page == PG_ARP ? 4 : page == PG_FEN ? 5 : -1; }
static void flip(int32_t q)
{
    static const char *const N[6] = {"EFFECTS", "LFO", "SLICER", "AMP ENVELOPE", "ARP", "FILTER ENVELOPE"}, *const NONE[6] = {"NO EFFECTS YET", "NO LFO YET", "", "NO ENVELOPE YET", "", "TURN AMOUNT FIRST"};
    more_t *m = &set.more;
    int32_t k, any = q == 2 || q == 4;
    if (!q) for (k = 0; k < TOY_FX; k++) any |= set.pl[k].fx != FX_NONE;
    if (q == 1) for (k = 0; k < TOY_LFO; k++) any |= set.lfo[k].to != T_NONE;
    if (q == 3) any = m->env[0] || m->env[2] < 100 || m->env[3];
    if (q == 5) any = m->fen[3];
    if (!any) { m->on |= (uint8_t)(1 << q); changed(); app_say(NONE[q], ""); return; }
    m->on ^= (uint8_t)(1 << q);
    if (q == 2 && !set.seq.amount) set.seq.amount = 100;
    changed();
    app_say(N[q], m->on >> q & 1 ? "ON" : "OFF");
}
/* the display goes dark: black, its light as low as is safe. Never off: the FM-1's backlight, off for half a millisecond, stays off
 * until the power has been (patches/fm1-base/0003); to v0.0.18 it was, and did not come back */
static void screen(int on) { ui.dark = !on; plat_backlight(on ? PLAT_BACKLIGHT_FULL : PLAT_BACKLIGHT_MIN); }
/* the lights, by one rule: dark does nothing here; glowing can be pressed; half lit is on, or plays, but is not the page you are on; lit is that page, or something that is on;
 * blinking waits for you, or counts */
static struct { uint32_t lit, half, glow, keys, glows; } lamp;                   /* the buttons, and the keys; PLAY's green is bit NB (LED_PLAY_GREEN) */
static int loops_unsaved(void);
static void lights(uint32_t keys, uint32_t now)
{
#define BIT(b) (1u << (b))
    static const uint8_t PB[NPG] = {B_HOME, B_FX, B_SAVE, B_GLO, B_LFO, B_FX, B_ENV, B_ARP, B_SAVE, B_SEQ, B_SEQ, B_SEQ, B_ENV, B_ENV};                 /* the button a page is of */
    const int asks = ui.page == PG_SAVE || ui.page == PG_RESET, loops = ui.page == PG_TRK || ui.page == PG_MIX || ui.page == PG_DRM, most_ = set.light == 4,     /* BUTTON LIGHT: MAX */
        time_here = ui.page == PG_FX && is_time(set.pl[set.sel].fx, 0), blink = now >> 8 & 1u, row = ui.page == PG_TRK && sq.sel && sq.sel <= TOY_LOOPS && has_loop(sq.sel - 1);
    const mover_t *const m = &set.lfo[set.lsel];
    const uint32_t green = rec.on || rec.arm ? BIT(B_PLAY) : LED_PLAY_GREEN, used = in_use();        /* (PLAY is red while it records, or counts in) */
    uint32_t k, lit = 0, glows = 0, dim, half, bright = 0;
    if (lng_now) keys = 0;               /* (they say nothing now) */
    if (st.singing) {                    /* the key of the note it sings */
        int32_t q = (int32_t)(st.note + 0.5f) - 53 - 12 * set.octave;
        while (q < 0) q += 12;
        while (q >= NKEYS) q -= 12;
        lit = BIT(q);
    }
    if (reso_here())                     /* the strings' keys, while they can be changed */
        for (k = 0; k < 4u; k++) if (set.chord >> (5 * k) & 31u) lit |= BIT((set.chord >> (5 * k) & 31u) - 1u);
    if (editing()) {                     /* the scale's notes (the nearest keys to them) */
        const scale_t *q = &SCALE[set.more.scale];
        keys = lit = 0;
        for (k = 0; k < NKEYS; k++) {
            int32_t i;
            for (i = 0; i < q->n; i++) if (((int32_t)(q->at[i] + 0.5f) + set.more.root) % 12 == (int32_t)((k + 5u) % 12u)) lit |= BIT(k);
        }
    } else if (ui.page == PG_TRK) lit |= seq_keys();
    else if (ui.page == PG_DRM) { keys = 0; lit = dm_lights(); for (k = 0; k < NKEYS; k++) if (dm_which(k) >= 16 && dm_which(k) < 16 + TOY_DRUMS) glows |= BIT(k); }
    else if (ui.page == PG_ACC) {
        const uint32_t s = acid_get(&set.more);
        keys = lit = 0;
        for (k = 0; k < 16u; k++) { if ((s ^ (st.clock >= 0 ? 1u << ((int32_t)st.clock & 15) : 0u)) >> k & 1u) lit |= BIT(WHITE[k]); else glows |= BIT(WHITE[k]); }
    }
    else if (ui.page == PG_SEQ) {        /* the steps that are on; the one it is at the other way round. OFF: they only glow */
        const int on = slicing();
        const uint32_t s = seq_steps() ^ (on ? BIT(st.step & 15) : 0u);
        uint32_t w = 0;
        keys = lit = 0;
        for (k = 0; k < 16u; k++) { w |= BIT(WHITE[k]); if (k < set.seq.len && (s >> k & 1u)) lit |= BIT(WHITE[k]); }
        glows = ~w & (BIT(NKEYS) - 1u);  /* (the black ones: patterns) */
        if (!on) { glows |= lit; lit = 0; }
    }
    if (asks) { dim = BIT(B_SAVE) | BIT(B_HOME); half = BIT(B_HOME);               /* (the way out: a glow alone is not seen) */
        if (ui.page == PG_SAVE && !ui.jams && save_does() == 3) dim = BIT(B_HOME); else if (blink) bright = BIT(B_SAVE); }
    else if (boxed()) {                  /* a button is held, and its box is there: it, and what does something with it */
        const int32_t b = ui.down - 1;
        bright = b == B_PLAY ? green : BIT(b);
        dim = b == B_PLAY ? BIT(B_REC) : b == B_REC && (rec.pick == LONG_T ? long_has() : has_loop(rec.pick)) ? BIT(B_EDIT) : 0;
        half = dim;                      /* (as a glow alone is not seen) */
        if (b != B_EDIT) glows = 0;
    } else {
        dim = BIT(B_REC) | BIT(B_SEL) | BIT(B_ENV) | BIT(B_ARP) | BIT(B_LFO) | BIT(B_SEQ) | BIT(B_FX) | BIT(B_GLO) | BIT(B_HOME) | BIT(B_SAVE) | BIT(B_OCTDN) | BIT(B_OCTUP) | green;
        if (lng_now) dim &= ~BIT(B_SEL);
        if (time_here || (ui.page == PG_LFO && (m->wave & 7) != W_HUMAN) || ui.page == PG_SEQ || ui.page == PG_HOME || (ui.page == PG_TRK && !sq.sel) || row || ui.page == PG_MIX || ui.page == PG_DRM) dim |= BIT(B_EDIT);
        bright = BIT(PB[ui.page]) | ((loops ? loops_unsaved() : ui.differs) ? BIT(B_SAVE) : 0u);
        if (st.held) bright |= BIT(B_SEL);
        if (sq.on || rec.arm) bright |= green;
        if (rec.on || (rec.arm && blink)) bright |= BIT(B_REC);
        if ((ui.page == PG_HOME && (set.more.snap & 1)) || (time_here && is_free(set.sel)) || (ui.page == PG_LFO && (m->wave & LFO_FREE)) ||
            (ui.page == PG_SEQ && set.seq.after) || (row && !kept[sq.sel - 1].dry) || (ui.page == PG_MIX && mx.pump)) bright |= dim & BIT(B_EDIT);
        half = used | (set.octave < 0 ? BIT(B_OCTDN) : set.octave > 0 ? BIT(B_OCTUP) : 0u);
        if (set.octave == 2 || set.octave == -2 || (most_ && set.octave)) bright |= half & (BIT(B_OCTDN) | BIT(B_OCTUP));     /* (one octave half lit, two lit) */
        if (rec.arm) dim &= ~BIT(B_REC);                     /* (it blinks: on and off) */
        if (most_) { bright |= used; half = dim; }           /* (the others glow as much as half lit ones: these are lit) */
    }
    lamp.lit = bright; lamp.half = half & ~bright; lamp.glow = dim & ~bright & ~half; lamp.keys = keys | lit; lamp.glows = glows & ~lamp.keys;
    plat_dim_ns(set.light == 1 ? 900u : set.light == 2 ? 1600u : set.light == 3 ? 4000u : 0u);       /* (MAX: the half light besides) */
    plat_lights(bright, keys | lit, dim, glows, set.light ? 2 : 0);
    plat_lights_mid(half & ~bright, 0);
#undef BIT
}
#define RESET_MS 2000
static void split_tick(void)             /* SPLIT, and a card that can: you need effects of your own then, as you are heard elsewhere than the loops */
{
    const uint8_t is = set.out == OUT_SPLIT && plat_usb_card_out();
    if (is == split) return;
    split = is;
    put_new |= 2;
    ways_fit();
    apply();
}
static void input(void)
{
    static int8_t key_note[NKEYS];
    uint32_t keys = plat_keys(), btn = plat_buttons(), press = btn & ~ui.btn, now = plat_ms(), k, pkt;
    int32_t e;
    int port;
    static int32_t en[NE];
    refused = 0;
    if (!ui.since) { ui.since = now | 1u; press = 0; ui.awake = now; }
    for (k = 0; k < NE; k++) {
        en[k] = plat_enc((int)k);
        if (now - ui.since < 500u) en[k] = 0;                /* (they settle as the power comes on) */
    }
    {   /* the display goes off when nobody has played or touched it for so long. What wakes it does only that; but keys play */
        int moved = btn || keys || keys != ui.keys || st.heard > 0;
        for (k = 0; k < NE; k++) moved |= en[k] != 0;
        if (moved) {
            ui.awake = now;
            if (ui.dark) { screen(1); press = 0; ui.woke = now | 1u; }
        } else if (!ui.dark && DARK[set.dark].min && now - ui.awake >= DARK[set.dark].min * 60000u) screen(0);
        if (ui.woke) {                   /* (and the turn that woke it is over when the knobs rest) */
            for (k = 0; k < NE; k++) if (en[k]) { en[k] = 0; ui.woke = now | 1u; }
            if ((int32_t)(now - ui.woke) > 300) ui.woke = 0;
        }
    }
    if (ui.intro) {                      /* a key, a button or a knob: the start-up's picture is over. A key plays, a button does only that */
        int any = press || (keys & ~ui.keys);
        for (k = 0; k < NE; k++) any |= en[k] != 0;
        if (any) { ui.intro = 0; press = 0; }
    }
    if (ui.peek) for (k = 0; k < NE; k++) if (en[k]) ui.used = 1;                /* (a page's button held and a knob turned: a look, no switch) */
    for (k = 0; k < NKEYS; k++) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit) && editing()) { key_note[k] = -1; ui.used = 1; scale_turn(2, (int32_t)((k + 5u) % 12u)); }
        else if ((keys & bit) && !(ui.keys & bit) && ui.page == PG_SEQ) { key_note[k] = -1; ui.used = 1; seq_key(k); }
        else if ((keys & bit) && !(ui.keys & bit) && ui.page == PG_ACC) { key_note[k] = -1; ui.used = 1; acc_key(k); }
        else if ((keys & bit) && !(ui.keys & bit) && ui.page == PG_DRM) { key_note[k] = -1; ui.used = 1; dm_key(k, 1); }
        else if ((keys & bit) && !(ui.keys & bit) && lng_now) { key_note[k] = -1; if (reso_here()) chord_key(k); else long_warn(); }
        else if ((keys & bit) && !(ui.keys & bit)) { key_note[k] = (int8_t)(53 + (int32_t)k + 12 * set.octave); note_ev(key_note[k], 1); rec_key(key_note[k], (int32_t)k); if (reso_here()) chord_key(k); }
        if (!(keys & bit) && (ui.keys & bit) && ui.page == PG_DRM) dm_key(k, 0);
        if (!(keys & bit) && (ui.keys & bit)) { note_ev(key_note[k], 0); rec_up((int32_t)k, now); }
    }
    split_tick();
    rec_tick(now);
    jam_tick();
    mix_tick();
    /* the buttons with a box: a tap is one thing, held they show what else they do, and the knobs do it */
    {
        static const uint8_t BOX[] = {B_EDIT, B_SEL, B_OCTDN, B_OCTUP, B_PLAY};
        const int fresh = ui.down == B_SEL + 1 && ui.hot == 9;        /* (it was this very press that took the note) */
        for (k = 0; k < sizeof BOX; k++) if ((press & (1u << BOX[k])) && !ui.down && !ui.peek && ui.page != PG_SAVE && ui.page != PG_RESET && (BOX[k] != B_EDIT || ui.page == PG_HOME || ui.page == PG_DRM || ui.page == PG_MIX)) {
            if (BOX[k] == B_SEL && lng_now) { long_warn(); press &= ~(1u << B_SEL); continue; }
            ui.down = (uint8_t)(BOX[k] + 1u); ui.down_at = now; ui.used = 0; ui.hot = -1;
            if (ui.page == PG_HOME) ui.show_until = ui.say_until = 0;
            if (BOX[k] == B_SEL && !st.held && (st.singing || st.arp)) { hold_set(1); ui.hot = 9; app_say("HOLDING", ""); }         /* (at once: the note may be gone in a moment; an arp is silent between its notes) */
            press &= ~(1u << BOX[k]);
        }
        if (press & (1u << B_REC)) {     /* PLAY held: a tap in time. Else it records; held: its box (looper.c rec_hold) */
            if (ui.down == B_PLAY + 1) { ui.used = 1; tap(); }
            else if (!ui.down && !ui.peek && ui.page != PG_SAVE && ui.page != PG_RESET) { ui.down = B_REC + 1; ui.down_at = now; ui.used = 0; ui.hot = -1; rec_hold(); }
        }
        /* FX: a tap goes to the effects, from there to the slicer, and back; held, its box: what K3 and K4 turn */
        if ((press & (1u << B_FX)) && !ui.down && !ui.peek) {
            if (ui.page != PG_SAVE && ui.page != PG_RESET) { ui.down = B_FX + 1; ui.down_at = now; ui.used = 0; ui.hot = -1; if (ui.page == PG_HOME) ui.show_until = ui.say_until = 0; }
        }
        if (ui.down == B_FX + 1) for (k = 0; k < NE; k++) if (en[k]) ui.used = 1;                /* (a knob turned: nothing is switched) */
        if (ui.down == B_REC + 1 && (press & (1u << B_EDIT))) { ui.used = 1; press &= ~(1u << B_EDIT); loop_clear(); }
        if (ui.down && !(btn & (1u << (ui.down - 1u)))) {
            const int32_t b = ui.down - 1;
            const int tapped = !boxed();
            char t[24];
            ui.down = 0;
            ui.hot = -1;
            if (b == B_REC) { if (tapped) rec_press(); else { if ((rec.mine || row_mine()) && !rec.on && !rec.arm) rec.next = rec.mine = (uint8_t)(rec.pick + 1); if (rec.next) app_shout("NEXT REC:", ROW_N[rec.next]); } }
            else if (b == B_FX) {
                if (tapped) page_go(ui.page == PG_FX ? PG_SEQ : ui.page == PG_SEQ ? PG_HOME : PG_FX);
                else if (!ui.used && now - ui.down_at >= FLIP_MS) flip(ui.page == PG_SEQ ? 2 : 0);
            } else if (b == B_EDIT && ui.page == PG_DRM) { if (tapped) page_go(PG_TRK); else dm_let_go(); }
            else if (b == B_EDIT && ui.page == PG_MIX) {}
            else if (!tapped) {}
            else if (b == B_PLAY) play_press();
            else if (b == B_EDIT) { set.more.snap ^= 1; changed(); app_say(set.more.snap & 1 ? scale_text(t) : "SNAP OFF", ""); }
            else if (b == B_SEL) {
                if (fresh) {}
                else if (st.held) { hold_set(0); app_say("LET GO", ""); }
                else { hold_set(0); app_say("PLAY A NOTE FIRST", ""); }
            } else if (b == B_OCTDN && set.octave > -2) { set.octave--; changed(); app_say("LOWER", ""); }
            else if (b == B_OCTUP && set.octave < 2) { set.octave++; changed(); app_say("HIGHER", ""); }
        }
    }
    {   /* the pages: a tap goes there, or back from there (SEQ: the sequencer, the mixer, and back); ENV: the amp's, the filter's, and back); held, it is there for so long only. While a question waits: SAVE or HOME only */
        static const uint8_t PB[][2] = {{B_ENV, PG_ENV}, {B_ARP, PG_ARP}, {B_SEQ, PG_TRK}, {B_LFO, PG_LFO}, {B_GLO, PG_SET}};
        for (k = 0; k < sizeof PB / 2; k++) if (press & (1u << PB[k][0])) {
            if (ui.down || ui.peek || ui.page == PG_SAVE || ui.page == PG_RESET) continue;
            ui.leave = ui.page == PB[k][1] || (PB[k][0] == B_SEQ && ui.page == PG_MIX) || (PB[k][0] == B_ENV && (ui.page == PG_FEN || ui.page == PG_ACC));       /* (it was there: a tap closes it, as it is let go; SEQ: the mixer first) */
            if (!ui.leave) { ui.back = ui.page; page_go(PB[k][1]); }
            ui.peek = (uint8_t)(PB[k][0] + 1u); ui.down_at = now; ui.used = ui.flipped = 0;
        }
        if (ui.peek && !ui.used && now - ui.down_at >= FLIP_MS && flips(ui.page) >= 0) { flip(flips(ui.page)); ui.used = ui.flipped = 1; }
        if (ui.peek && !(btn & (1u << (ui.peek - 1u)))) {
            ui.peek = 0;
            if (ui.leave) { if (!ui.used) { if (ui.page == PG_TRK) sq.strip = sq.sel; page_go(ui.page == PG_TRK ? PG_MIX : ui.page == PG_ENV ? PG_FEN : ui.page == PG_FEN && set.sound == S_ACID ? PG_ACC : PG_HOME); } }
            else if (ui.used || now - ui.down_at >= 500u) {
                const uint32_t said = ui.say_until;
                page_go(ui.back);
                if (ui.flipped) ui.say_until = said;         /* (what was switched is still to be read) */
            }
        }
    }
    if (ui.page == PG_RESET) {           /* SAVE held all the way: yes. HOME, or nobody: no */
        if (press & (1u << B_SAVE)) ui.save_down = now | 1u;
        if (ui.save_down) ui.save_at = now;
        if (ui.save_down && (btn & (1u << B_SAVE)) && (int32_t)(now - ui.save_down) >= RESET_MS) { ui.save_down = 0; reset_all(); }
        else if ((int32_t)(now - ui.save_at) > 10000) page_go(PG_SET);
    } else if (press & (1u << B_SAVE)) save_press();
    if (press & (1u << B_HOME)) { if (ui.page == PG_HOME) ui.home_at = now | 1u; else page_go(ui.page == PG_SAVE ? ui.from : PG_HOME); }
    if (!(btn & (1u << B_HOME))) ui.home_at = 0;
    if (ui.home_at && (now | 1u) - ui.home_at >= 1200u) {    /* held: the preset again, as it was saved */
        ui.home_at = 0;
        preset_go(set.preset);
        app_say("AS SAVED", "");
    }
    if (!(btn & (1u << B_SAVE))) ui.save_down = 0;
    if (ui.save_down && (int32_t)(now - ui.save_down) >= 700 && ui.page == PG_SAVE && !ui.jams) {      /* SAVE held: a new one, if there is room */
        ui.save_down = 0;
        ui.save_at = now;
        if (set.npre < NMAX && !ui.wipe) { ui.target = (int8_t)set.npre; speak("NEW PRESET"); }
    }
    if (ui.page == PG_SAVE && (int32_t)(now - ui.save_at) > 10000)   /* (signed: the press is a hair later than now) */
        { page_go(ui.from); if (ui.jams) app_shout("NOTHING", "DONE"); else app_shout("NOT", ui.wipe ? "DELETED" : "SAVED"); }      /* (nobody answered) */
    if ((press & (1u << B_EDIT)) && (ui.peek || ui.down == B_FX + 1)) ui.used = 1;
    if ((press & (1u << B_EDIT)) && ui.page == PG_FX && is_time(set.pl[set.sel].fx, 0)) {
        free_turn();
        ui.hot = 2;
        ui.time_until = now + 1600u;
        changed();
        speak(is_free(set.sel) ? "FREE" : "SYNCED");
    }
    if ((press & (1u << B_EDIT)) && ui.page == PG_SEQ) { set.seq.after = !set.seq.after; changed(); speak(set.seq.after ? "AFTER FX" : "BEFORE FX"); }
    if ((press & (1u << B_EDIT)) && ui.page == PG_TRK && !ui.down && !ui.peek) seq_edit();
    if ((press & (1u << B_EDIT)) && ui.page == PG_LFO) {
        mover_free(&set.lfo[set.lsel]);
        ui.hot = 2;
        changed();
        speak(set.lfo[set.lsel].wave & LFO_FREE ? "FREE" : "SYNCED");
    }
    for (k = 0; k < 4u; k++) if ((e = en[EN_K1 + k]) != 0) { knob_is(EN_K1 + (int32_t)k); knob_turn((int32_t)k, e); }
    if (en[EN_ALGO]) knob_is(EN_ALGO);
    if (en[EN_PRESET]) knob_is(EN_PRESET);
    if (en[EN_SELECT]) knob_is(EN_SELECT);
    if ((e = en[EN_ALGO]) != 0 && ui.page != PG_SAVE && ui.page != PG_RESET) sound_go(e);
    if ((e = en[EN_PRESET]) != 0 && ui.page != PG_RESET) {
        if (ui.page == PG_SAVE) which_turn(e);
        else { const int32_t to = along(set.preset, set.npre, e); if (to != set.preset) preset_go(to); }              /* (at the end: it stays as you have it) */
    }
    if ((e = en[EN_SELECT]) != 0 && ui.down == B_REC + 1) rec_pick(e);
    else if (e && ui.page == PG_SAVE) save_turn(e);
    else if (e && ui.page == PG_SET) ui.row = (uint8_t)clamp((int32_t)ui.row + (e > 0 ? 1 : -1), 0, NROW - 1);
    else if (e && ui.page == PG_FX) { ui.tried_until = 0; set.sel = clamp(set.sel + (e > 0 ? 1 : -1), 0, TOY_FX - 1); ui.hot = -1; speak(FX_NAME[set.pl[set.sel].fx]); }
    else if (e && ui.page == PG_TRK) { sq.sel = (uint8_t)clamp(sq.sel + (e > 0 ? 1 : -1), 0, 1 + LONG_T); rec.next = 0; rec.row = sq.sel; ui.hot = -1; speak(ROW_N[sq.sel]); }
    else if (e && ui.page == PG_DRM && dm.held && !ui.down) dm_hold_turn(4, e);
    else if (e && ui.page == PG_DRM) { if (ui.down) ui.used = 1; dm.held = 0; dm_row(clamp(dm.row + (e > 0 ? 1 : -1), 0, TOY_DRUMS - 1)); speak(DRUM_ROW[dm.row]); }
    else if (e && ui.page == PG_MIX) {
        sq.strip = (uint8_t)clamp(sq.strip + (e > 0 ? 1 : -1), 0, TR_N - 1);
        rec.next = 0;
        if (sq.strip != TR_YOU) sq.sel = rec.row = sq.strip;           /* (the same one on both pages) */
        ui.hot = -1; speak(sq.strip == TR_YOU ? lng_now ? "LONG" : "YOU" : ROW_N[sq.strip]);
    } else if (e && ui.page == PG_LFO) { set.lsel = e > 0; ui.hot = -1; speak(e > 0 ? "LFO 2" : "LFO 1"); }
    else if (e && ui.page == PG_SEQ) { ui.hot = -1; set.seq.len = (uint8_t)clamp(set.seq.len + e, 1, 16); changed(); speak("STEPS"); }
    else if (e && ui.page == PG_HOME && !ui.down) {          /* all the effects, more or less of them */
        step(&fx_share, turned(e), 100);
        ways_fit(); apply();             /* (nothing to keep: it is no part of the preset) */
        if (set.more.on & ON_FX) tell("EFFECTS", fx_share, " %"); else app_say("EFFECTS ARE OFF", "");
        speak("EFFECTS");
    }
    while (plat_midi_in(&pkt, &port)) {
        if (((pkt >> 8) & 0xFFu) == 0xF8u) { clock_tick(port); continue; }
        if (((pkt >> 8) & 0xFFu) == 0xFAu) { if (!clock_other(port)) { clk.n = 0; clk.first = 1; } continue; }              /* Start: the next tick is a beat */
        const uint32_t s = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (lng_now && s == 0x90u && d2) { long_warn(); ui.awake = now; if (ui.dark) screen(1); }
        else if (s == 0x90u && d2) { hard_ = d2 >= HARD; note_ev((int32_t)d1, hard_ ? 3 : 1); rec_key((int32_t)d1, 100 + (int32_t)d1); hard_ = 0; ui.awake = now; if (ui.dark) screen(1); }
        else if (s == 0x80u || s == 0x90u) { note_ev((int32_t)d1, 0); rec_up(100 + (int32_t)d1, now); }
    }
    if (clk.beat > 0 && set.sync != SYNC_YES && !clock_live()) {               /* it stopped. AUTO: its tempo stays, and is yours to change */
        if (set.sync == SYNC_AUTO) { set.tempo = clamp(clock_bpm(), TEMPO_MIN, TEMPO_MAX); }
        clk.beat = 0;
        if (set.sync == SYNC_AUTO) changed();
    }
    if (clk_new) { clk_new = 0; if (set.sync) apply(); }
    if (synced() != ui.synced) {
        char t[20];
        ui.synced = (uint8_t)synced();
        if (ui.synced) { number(t, "MIDI ", clock_bpm()); text_cat(t, " BPM"); app_say(t, ""); }
        else if (set.sync) app_say("MIDI CLOCK STOPPED", "");
    }
    ui.keys = keys;
    ui.btn = btn;
    lights(keys, now);
}
/* the port looks for the sound card by itself, but for its first 3 s it is a computer's: one on the cable, or HOME
 * held, and it stays so (this time only), so the FM-1 can always be updated */
static void port_step(uint32_t now, uint32_t btn)
{
    if (!ui.input_done) {
        if (!ui.input_since) ui.input_since = now | 1u;
        if (btn & (1u << B_HOME)) { ui.input_done = 1; app_say("COMPUTER", ""); }
        else if (now - ui.input_since >= 3000u) {
            ui.input_done = 1;
            if (plat_usb_session()) app_say("COMPUTER", "");
            else plat_usb_host(1);
        }
    }
    switch (plat_usb_host_msg()) {
    case USBH_MSG_AUDIO: ui.card = 1; ui.bad = 0; app_say("HELLO!", ""); break;
    case USBH_MSG_NOMIDI: ui.card = 0; ui.bad = 2; break;                      /* (one that leaves its microphone out while a plug of three poles is in) */
    case USBH_MSG_MIDI: case USBH_MSG_LOW: ui.card = 0; ui.bad = 1; break;
    case USBH_MSG_LOST: case USBH_MSG_OFF: case USBH_MSG_ON: ui.card = 0; ui.bad = 0; break;
    default: break;
    }
    if (ui.card || !ui.input_done) ui.alone = now;           /* since when there is no card */
    if (now - ui.pk_t >= 1000u) {        /* does the card send? */
        plat_usb_audio_stats_t s;
        plat_usb_audio_stats(&s);
        ui.live = s.out_packets != ui.pk_last;
        ui.pk_last = s.out_packets;
        ui.pk_t = now;
    }
}
/* the battery: how full, 0 empty .. 3. With a computer on the cable plat_battery says 4, and not how full: then what it was, or full */
enum { BATT_NONE, BATT_EMPTY, BATT_FULL = BATT_EMPTY + 3 };
static uint8_t battery_is(int bars)
{
    if (bars == 4) return ui.batt ? ui.batt : BATT_FULL;
    return (uint8_t)(bars < 0 ? BATT_NONE : BATT_EMPTY + bars);
}
#ifdef PLAT_HOST
static int8_t test_bars = 3;             /* (expect.c sets it) */
#define plat_battery() test_bars
#endif
static void battery_step(uint32_t now)   /* a picture stays until another has been right for a second */
{
    const uint8_t is = battery_is(plat_battery());
    if (is != ui.batt_new) { ui.batt_new = is; ui.batt_at = now; }
    if (ui.batt == BATT_NONE || now - ui.batt_at >= 1000u) ui.batt = ui.batt_new;
}
/* kept by itself: 3 s after the last change, in a quiet moment. Is there none, for a beat or a loop plays on: after KEEP_MS all the same (the
 * store erases its flash in short pieces, the sound on between them), when nothing has been touched for a moment; after twice that, whatever
 * you play. Never while it records: the notes' places are to be right */
#define KEEP_MS 20000u
static void keep(uint32_t now)
{
    static uint32_t since;               /* there has been something to keep since then; 0: nothing */
    uint32_t waited;
    if (!dirty_at) { since = 0; return; }
    if (!since) since = now | 1u;
    waited = now - since;
    if (store_held || now - dirty_at < 3000u || rec.on || count_in(now)) return;
    if ((st.singing || st.level > 0.01f) && (waited < KEEP_MS || (now - ui.awake < 700u && waited < 2u * KEEP_MS))) return;
    since = 0;
    dirty_at = 0;                        /* (should it fail: not again at once) */
    (void)store_all();
}
