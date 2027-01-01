/* SPDX-License-Identifier: GPL-3.0-only
 * The start-up of the USB port after KOI's app.c (ephemeralwaves) and murmur's (GPL-3.0-only). */
/* TADPOLE: a toy voice box on the M-VAVE FM-1. An Otamatone comes in through a USB sound card; it is sung back.
 *
 *   ALGORITHM  the instrument       K1 K2  its two settings       PRESET  one of the presets
 *   SAVE       keep this as a preset: PRESET chooses which of yours, or a new one after the last (SAVE held goes straight there; the first 17 are built in and stay);
 *              SAVE again does it, HOME does not. SELECT (or K1) there: replace, a new one, or delete one
 *   K3 K4      a low-pass filter and its peak, or what FX held gave them           SELECT  how much of all the effects, in every preset
 *   FX         the effects' page: three places, one after another. SELECT a place, K1 which effect, K2 how much, K3 K4 its own
 *              two settings. FX again: back. A RESONATOR's strings are tuned on the keys there, up to four; a key again takes it away
 *   GLO        the settings: SELECT a row, K1 changes it: where it plays, the theme, what the main screen shows, the MIDI sync, the lights;
 *              RESET, the last one: all as it came, once SAVE has been held
 *   EDIT       on the FX and LFO pages: a time SYNCED (a note of the tempo), or FREE
 *   EDIT       on the main screen: the notes snap to a scale, or not; held: K1 which scale, K2 how hard, a key its root
 *   PLAY SEQ REC  a beat and a loop to play over (looper.c); PLAY held: K1 the tempo, K2 the swing, REC tapped in time the tempo
 *   EDIT       on the SEQ page, the drums chosen: the drum machine (beat.c)
 *   SEL        holds what sounds, till it is pressed again
 *   ENV        the envelope: K1 attack, K2 decay, K3 sustain, K4 release. ENV again: the filter's; and again, with ACID: its accents, a white key for each of the bar's 16 steps
 *   ARP        the arpeggio: K1 the chord it plays on one note, K2 its pattern, K3 speed, K4 octaves
 *   FX held    a box: K3 and K4 choose what they turn on the main screen, the filter or a setting of the effects that are on
 *   FX LFO ENV ARP  held for a second: what that page is for, off, or on again (FX: as it is let go, if no knob was turned)
 *   FX again   the slicer: the 16 white keys are its steps, the black ones patterns; K1 a pattern, K2 how deep, K3 how fast, K4 soft .. hard,
 *              SELECT how many steps; EDIT before the effects or after
 *   LFO        the two LFOs: SELECT which, K1 what it moves, K2 how much, K3 how fast, K4 its wave
 *   OCT- OCT+  lower, higher         keys  sing too
 *   HOME       held: the preset again, as it was saved. What you play is kept by itself, saved or not.
 *   HOME held at power-on, or a computer on the cable: the port stays a computer's (for updates) */
#include "fastmath.h"
#include "dsp/toy.h"
#include "dsp/scales.h"
#include "shapes_band.h"
#include "shapes.c"

uint8_t fx_mem[2 * TOY_ROOM * TOY_NINTH] __attribute__((aligned(4))) PLAT_POOL;       /* the effects' memory, 288 KiB; lent to a restore over USB (APP_BACKUP_BUF), silent meanwhile */

#define VERSION_TEXT "TADPOLE V0.1.2"
#include "settings.c"
#include "upgrade.c"
#include "names.c"

/* all as it comes; RESET too */
static void factory(void)
{
    int32_t i;
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC;
    set.kind = KIND;
    for (i = 0; i < S_N; i++) voice_first(i);
    for (i = 0; i < NPRE; i++) set.pre[i] = FIRST[i];
    set.npre = NPRE;
    set.rsv = 1;
    set.sync = SYNC_AUTO;
    set.tempo = 120;
    all_first();
    fx_share = 100;
    set.dark = 3;                        /* (15 MIN) */
    preset_put(&set.pre[0]);
    names_first();
}
/* what is kept, as it is on the flash; v0.0.23's to v0.0.27's made into this one's */
static void load(void)
{
    int32_t got;
    memset(&set, 0, sizeof set);
    got = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    mended = 0;
    set_new = 0;
    if (from_0127(got)) { got = (int)sizeof set; set_new = 1; }
    if (got != (int)sizeof set || !settings_ok()) { factory(); set_new = 1; }
    else { set_new |= mended; (void)names_load(); (void)settle(); }
    dirty_at = 0;
    apply();
}
static void seq_first_of_all(void);
void app_init(void)
{
    fx_share = 100;
    load();
    set.hvol = 100;                      /* (as SELECT: HOLD's loudness is all of it when the power comes on) */
    apply();
    toy_init((int16_t *)(void *)fx_mem);
    seq_first_of_all();
    (void)plat_cpu2_set(1);              /* the drums' core (dsp/toy.c beats_go); without it all is done on one */
    plat_usb_audio_route(1);             /* the USB audio is the engine's input */
}

/* ----------------------------------------------------------------- audio --- */
#define BLOCK_TICKS (APP_BLOCK * 24000u / 44u)               /* a block's time, in 24 MHz ticks */
#ifdef PLAT_HOST
static volatile int32_t test_load;       /* the simulator's, in per cent (expect.c sets it) */
#endif
static volatile uint32_t rend_pk, overloads;                 /* the longest block lately; how often it had to rest */
#define SILENT 96u                       /* as the power comes on: nothing at all for so many blocks (0.56 s), and then up within so many, so that no step is heard */
#define FADE 32u
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float g;
    static uint32_t over, rest, woke;    /* woke: the blocks since the power came on */
    const uint32_t t0 = plat_ticks24();
    uint32_t took;
    const float in = woke >= SILENT + FADE ? 1 : woke > SILENT ? (float)(woke - SILENT) * (1.0f / FADE) : 0;
    const float to = (float)master_q12 * (1.0f / 4096.0f) * in, dg = (to - g) / (float)n;
    uint32_t i;
    if (woke < SILENT + FADE) woke++;
    if (panicked || rest) {
        if (rest) rest--;
        plat_usb_card_play(0, n);
        for (i = 0; i < 2u * n; i++) lr[i] = 0;
        return;
    }
    const uint32_t apart = *(volatile uint32_t *)&ctl.split;                       /* SPLIT: you for the card, the rest for the FM-1 */
    const float g0 = g;
    toy_process(&ctl, plat_usb_audio_in(), lr, n);
    {
        const int ota = !apart && out_now == OUT_OTA && plat_usb_card_out();
        for (i = 0; i < n; i++) {
            float l = (float)lr[2u * i], r = (float)lr[2u * i + 1u];
            g += dg;
            if (ota) l = r = 0.5f * (l + r);                 /* one speaker there, whichever side it is wired to */
            lr[2u * i] = (int32_t)(l * g);
            lr[2u * i + 1u] = (int32_t)(r * g);
        }
    }
    /* the Otamatone's own speaker, through the card; the FM-1 is silent then. No card that can: the FM-1 plays */
    if (apart) toy_rest(lr, g0, dg, !plat_usb_card_play(lr, n), n);
    else if (plat_usb_card_play(out_now == OUT_OTA ? lr : 0, n))
        for (i = 0; i < 2u * n; i++) lr[i] = 0;
    /* a safety, after KOI's: were this too slow, block after block, the main loop would starve, and with it the update
     * over USB. So after 24 blocks over 90 % it rests for 0.15 s: the sound gaps, the FM-1 stays in reach */
    took = plat_ticks24() - t0;
    if (took > rend_pk) rend_pk = took;
#ifdef PLAT_HOST
    toy_took(test_load * 0.01f);
#else
    toy_took((float)took / (float)BLOCK_TICKS);              /* (near its limit it leaves something out by itself: long before this) */
#endif
    over = took > BLOCK_TICKS * 9u / 10u ? over + 1u : over ? over - 1u : 0u;
    if (over >= 24u) { over = 0; rest = 26; overloads++; }
}
void app_panic(void) { panicked = 1; }
int app_sysex(const uint8_t *p, uint32_t n) { (void)p; (void)n; return 0; }

#include "input.c"
#include "draw.c"

static uint32_t band;                    /* a picture is three bands, all from one moment */
void app_ui_init(void)
{
    if (panicked) { toy_init((int16_t *)(void *)fx_mem); panicked = 0; }         /* after a backup came in, or was refused: the sound again, its echoes empty */
    an.seed = 77;
    an.was = (uint32_t)set.sound;
    an.last = plat_ms();
    ui.intro = plat_ms() | 1u;
    an.intro = 0;
}
static void draw_band(uint32_t band_, uint32_t now)
{
    if (ui.dark) { cv_begin(240, BAND, 0); return; }
    if (an.intro >= 0) { pby = (int32_t)band_ * BAND; intro_page(an.intro); return; }
    draw_page(band_, now);
    if (boxed()) box(now);
    else if (undoing(now)) undo_box(now);
    rec_marks(now);
    shouted(now);
    lock_box(now);
}
static void band_step(void) { draw_band(band, plat_ms()); cv_blit(0, band * BAND); band = (band + 1u) % 3u; }
void app_input_only(void)
{
    input();
    if (band) band_step();
}
void app_frame(void)
{
    const uint32_t now = plat_ms();
    port_step(now, plat_buttons());
    input();
    if (ann_on()) ann_tick(now);
    if (band == 0) {
        toy_status(&st);
        anim(now);
        battery_step(now);
        keep(now);
        ui.differs = (uint8_t)differs();
        loops_look();
        if (ui.intro && now - ui.intro >= INTRO_MS && (int32_t)(now - ui.intro) > 0) ui.intro = 0;
        an.intro = ui.intro ? clamp((int32_t)(now - ui.intro), 0, INTRO_MS) : -1;
        if (ui.intro) an.wag += an.intro < 400 ? 0 : 0.35f;                      /* (it swims hard) */
    }
    band_step();
}
/* all of it out to a file and in again over USB (fm1-base's device/backup.c; tools/presets). In: it is checked whole, and the FM-1 asks
 * on its screen. It may sing on while it goes out; the sound is off while it comes in */
int app_backup_playing(void) { return 0; }
void app_backup_flush(void) { if (dirty_at || set_new || names_new) (void)store_all(); }
void app_backup_hold(int on) { store_held = (uint8_t)on; }
void app_backup_restored(void)
{
    load();
    memset(away, 0, sizeof away);
    jam_from = jam.wait = 0;
    page_go(PG_HOME);
    ui.differs = (uint8_t)differs();
}
#include "expect.c"
#ifdef TADPOLE_PAGE                      /* (built for the browser, for the editor: tools/presets) */
#include "../tools/presets/web_edit.c"
#endif
