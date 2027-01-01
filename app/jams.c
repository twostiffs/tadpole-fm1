/* SPDX-License-Identifier: GPL-3.0-only */
/* SAVE on the SEQ page: 16 slots, and in each a jam: both loops with all they were recorded with, the beat (and MY BEAT, if there is one: beat.c), the tempo, the swing and PUMP; and LONG (long.c), a record of its own beside it. (Not what you play on top.)
 * SELECT: SAVE, LOAD or DELETE; PRESET: which slot; SAVE: do it. Loaded while they play, it comes in at the next bar. Each is a record of its own on the flash; the preset
 * page (tools/presets/model.js) names and sorts them. Built and read in the picture's memory, as there is no other left: nothing is drawn meanwhile * Slot 1 has the loop that Tadpole comes with (first_loop.h) as long as nothing of yours is saved there: loaded as any other, replaced by saving, back when yours is deleted.
 */
#define NJAM 16
#define JAM_MAGIC 0x324A4154u            /* "TAJ2" */
#define JAM_MAGIC_WAS 0x314A4154u        /* "TAJ1": to v0.0.27, without the filter's envelope (jam_was) */
typedef struct {                         /* what the page shows of it: first in the record */
    uint32_t magic;
    char name[NAME_LEN];
    uint8_t sound[TOY_LOOPS];            /* 255: that loop is empty */
    uint8_t drums, wet, vol[1 + TOY_LOOPS], swing;       /* (the mixer's: the drums', and the loops'. Yours is no part of it) */
    int16_t tempo;
} jam_head_t;
typedef struct { heard_t as; preset_t p; uint8_t share, dry, pace, free; int16_t from; int8_t pan; uint8_t wet; } jam_loop_t;
typedef struct { jam_head_t head; jam_loop_t set[TOY_LOOPS]; loop_t loop[TOY_LOOPS]; lane_t lane[TOY_LANES]; int8_t pan; uint8_t size, pump, id; own_t own; uint16_t line[TOY_LOOPS][TOY_LINE]; } jam_t;          /* pan: the drums'; size: the reverb's, + 1; id: the LONG that has the same one is its, 0: none; own: MY BEAT; line: the Otamatone's pitch */
#define JAM_OWN (sizeof(jam_t) - TOY_LOOPS * TOY_LINE * 2u)                      /* without a line (the notes are from keys): it ends there (v0.0.26's) */
#define JAM_PLAIN (JAM_OWN - sizeof(own_t))          /* and without a beat of your own: it ends there (and is as an earlier version made it) */
#define JAM_OLD (JAM_PLAIN - 4u)         /* from before there was a mixer: without its last ones either */
#define JAM_0125 (JAM_PLAIN + OWN_0125)  /* v0.0.25's MY BEAT: without CHANCE, WHEN and NUDGE */
_Static_assert(sizeof(jam_head_t) == 28 && sizeof(jam_loop_t) == 116 && sizeof(own_t) == 796 && JAM_OWN == 2732 && sizeof(jam_t) == 3756 && sizeof(jam_t) <= PLAT_STORE_MAX, "a record (model.js knows where all is)");
_Static_assert(sizeof(jam_t) <= sizeof cv_px, "it fits");
static struct { jam_head_t head; uint16_t used; uint8_t does, at, wait, left, lng, stock; float clock; uint32_t said; } jam;         /* the page's: the slot in hand, what is to be done; wait: this one is to come in, + 1; left: so many beats till then, as told; stock: slot 1 has the loop it comes with */
enum { JAM_SAVE, JAM_LOAD, JAM_DELETE };
static uint32_t jam_mark;                /* what the slot they are from has (loops_mark) */
static jam_t *jam_room(void) { lcd_sync(); return (jam_t *)(void *)cv_px; }
#include "first_loop.h"
_Static_assert(sizeof FIRST_LOOP == JAM_OWN, "a slot of this version's (tools/first_loop.py)");
static int stock_on(void)
{
#ifdef PLAT_HOST
    if (getenv("TADPOLE_EMPTY")) return 0;                   /* (the tests that begin without loops) */
#endif
    return 1;
}
static int jam_look(int32_t k)           /* what is there, into jam.head */
{
    if (!k) jam.stock = 0;
    if (plat_store_head(OBJ_JAM + (uint32_t)k, &jam.head, sizeof jam.head) == (int)sizeof jam.head && (jam.head.magic == JAM_MAGIC || jam.head.magic == JAM_MAGIC_WAS) &&
        jam.head.drums < DRUM_N && (jam.head.sound[0] < S_N || jam.head.sound[0] == 255) && (jam.head.sound[1] < S_N || jam.head.sound[1] == 255)) return 1;
    if (!k && stock_on()) { memcpy(&jam.head, FIRST_LOOP, sizeof jam.head); jam.stock = 1; return 1; }
    memset(&jam.head, 0, sizeof jam.head);
    return 0;
}
static void jams_look(void) { int32_t k; jam.used = 0; for (k = 0; k < NJAM; k++) jam.used |= (uint16_t)(jam_look(k) << k); (void)jam_look(jam.at); }
static void jam_name(char *t, int32_t k) /* of the one in hand */
{
    int32_t i;
    for (i = 0; i < NAME_LEN && name_char(jam.head.name[i]); i++) t[i] = jam.head.name[i];
    t[i] = 0;
    if (!i) number(t, "JAM ", k + 1);
}
/* PUMP's ATTACK, RELEASE and whom: in the bits that were empty beside a loop's `dry` and `free`, so that a slot from before them has 0, 50 and ALL */
static int32_t pump_rel(const jam_t *j) { return (int32_t)((uint32_t)(j->set[1].dry >> 1) + 50u) % 101; }
static int frac_ok(float v) { return v >= 0 && v <= 1; }
static int time_ok(float v) { return v >= 0 && v < 60000; }
static int pan_ok(int32_t p) { return p >= -100 && p <= 100; }
static int jam_ok(const jam_t *j)
{
    int32_t q, k, i;
    if (j->head.magic != JAM_MAGIC || j->head.drums >= DRUM_N || j->head.wet > 100 || j->head.swing > 100 || j->head.tempo < TEMPO_MIN || j->head.tempo > TEMPO_MAX || j->pump > 100 || !pan_ok(j->pan) || j->size > 101 || j->loop[0].n + j->loop[1].n > TOY_LANES) return 0;
    for (q = 0; q < 1 + TOY_LOOPS; q++) if (j->head.vol[q] > 100) return 0;
    for (q = 0; q < TOY_LOOPS; q++) {
        const jam_loop_t *s = &j->set[q];
        const heard_t *h = &s->as;
        if ((uint32_t)h->sound >= S_N || !frac_ok(h->v1) || !frac_ok(h->v2) || !frac_ok(h->cut) || !frac_ok(h->reso) || !time_ok(h->env_a) || !time_ok(h->env_d) || !frac_ok(h->env_s) || !time_ok(h->env_r) ||
            !time_ok(h->fen_a) || !time_ok(h->fen_d) || !frac_ok(h->fen_s) || !frac_ok(h->fen_by)) return 0;
        if (!preset_ok(&s->p) || s->share > 100 || s->dry >> 1 > 100 || s->pace >= NPACE || s->free > (q ? 1 : 7) || s->from < 0 || s->from >= TOY_CLOCK || !pan_ok(s->pan) || s->wet > 100 || j->loop[q].n >= TOY_LANES) return 0;
    }
    if (j->own.on ? !toy_own_ok(&j->own) : j->head.drums == DRUM_OWN) return 0;
    for (k = 0; k < TOY_LANES; k++) for (i = 0; i < TOY_STEPS; i++) if (j->lane[k].cell[i] > 127 && (j->lane[k].cell[i] & 127) < 2) return 0;
    for (q = 0; q < TOY_LOOPS; q++) for (i = 0; i < TOY_LINE; i++) if (line_whose(j->line[q][i]) >= TOY_LANES) return 0;
    return 1;
}
/* one from v0.0.27 or before, made into this one's: what stands after a loop's settings is 20 bytes further on for each */
static void jam_was(jam_t *j, int32_t size)
{
    uint8_t *const p = (uint8_t *)j;
    const uint32_t a = sizeof(jam_head_t), now = sizeof(jam_loop_t), was = now - 20u, old = sizeof(heard_t) - 16u, rest = a + 2u * was;
    int32_t q;
    if (j->head.magic != JAM_MAGIC_WAS || size < (int32_t)rest) return;
    bytes_up(p, rest, a + 2u * now, (uint32_t)size - rest);
    for (q = TOY_LOOPS - 1; q >= 0; q--) {
        jam_loop_t *const s = &j->set[q];
        const uint32_t from = a + (uint32_t)q * was, to = a + (uint32_t)q * now;
        bytes_up(p, from + old + PRE_WAS, to + sizeof(heard_t) + sizeof(preset_t), now - sizeof(heard_t) - sizeof(preset_t));
        bytes_up(p, from + old, to + sizeof(heard_t), PRE_WAS);
        bytes_up(p, from, to, old);
        fen_first(&s->p.more);
        filter_env(&s->p.more, &s->as.fen_a, &s->as.fen_d, &s->as.fen_s, &s->as.fen_by);
    }
    if (size + 40 == (int32_t)JAM_OLD) j->pan = 0, j->size = 0;
    j->pump = j->id = 0;
    j->head.magic = JAM_MAGIC;
    if (j->own.on && toy_own_ok(&j->own)) toy_own_new(&j->own);
}
static int long_ok(void)                 /* what came into lng */
{
    int32_t i;
    if (lng.magic != LONG_MAGIC || !lng.n || lng.n > LONG_N || lng.on > 1 || lng.len < 1 || lng.len > 65536 || !preset_ok(&lng.p) || lng.share > 100 || lng.vol > 100 || lng.wet > 100 || !pan_ok(lng.pan)) return 0;
    for (i = 0; i < lng.n; i++) if (take_what(lng.ev[i]) == (int32_t)TAKE_KNOB && ((lng.ev[i] >> 10 & 7u) >= MOVE_N || (lng.ev[i] & 1023u) > 100u)) return 0;
    return 1;
}
/* the LONG of slot k: kept, or gone. 0: done */
static int long_keep(int32_t k) { return plat_store_save(OBJ_LONG + (uint32_t)k, &lng, (uint32_t)(sizeof lng - sizeof lng.ev) + 4u * lng.n); }
static int long_there(int32_t k) { uint32_t m; return plat_store_head(OBJ_LONG + (uint32_t)k, &m, sizeof m) == (int)sizeof m && m == LONG_MAGIC; }
static void long_drop(int32_t k) { if (long_there(k)) (void)plat_store_save(OBJ_LONG + (uint32_t)k, &lng, 0u); }
/* all that a slot would have, in one number: are they still as they are there? */
static uint32_t into(uint32_t h, const void *p, uint32_t n) { const uint8_t *q = p; while (n--) h = (h ^ *q++) * 16777619u; return h; }
static uint32_t loops_mark(void)
{
    uint32_t h = into(2166136261u, mx.vol, TR_YOU);
    int32_t q, k;
    h = into(into(h, mx.pan, TR_YOU), mx.wet, TR_YOU);
    h = (h ^ (uint32_t)mx.size ^ (uint32_t)mx.pump << 8 ^ (uint32_t)sq.drums << 16 ^ (uint32_t)set.swing << 24) * 16777619u;
    h = (h ^ (uint32_t)mx.pa ^ (uint32_t)(mx.pr + 51) % 101 << 8 ^ (uint32_t)mx.pon << 16) * 16777619u;
    if (!synced()) h = (h ^ (uint32_t)set.tempo) * 16777619u;
    for (q = 0; q < TOY_LOOPS; q++) if (has_loop(q)) {
        h = (h ^ (uint32_t)steps(q) ^ (uint32_t)sq.pace[q] << 8 ^ (uint32_t)sq.free[q] << 16 ^ (uint32_t)kept[q].dry << 24 ^ (uint32_t)q << 28) * 16777619u;
        h = into(into(h, &ctl.loop_as[q], sizeof ctl.loop_as[q]), &kept[q].p, sizeof kept[q].p);
        h = (h ^ kept[q].share ^ (uint32_t)sq.loop[q].moved << 8) * 16777619u;
        for (k = 0; k < sq.loop[q].n; k++) { const lane_t *const l = lane(q, k); int32_t i, any = 0; for (i = 0; i < TOY_STEPS; i++) any |= l->cell[i]; if (any) h = into(h, l, sizeof *l); }
        h = into(into(h, sq.loop[q].move, sizeof sq.loop[q].move), sq.line[q], sizeof sq.line[q]);
    }
    if (own.on) h = into(h, &own, sizeof own);
    if (lng.n) { h = into(h, &lng.p, sizeof lng.p); h = (h ^ lng.n ^ (uint32_t)lng.on << 10 ^ (uint32_t)lng.vol << 11 ^ (uint32_t)lng.wet << 18 ^ (uint32_t)(uint8_t)lng.pan << 24) * 16777619u; h = (h ^ long_made) * 16777619u; }
    return h;
}
static int loops_any(void) { return begun(0) || begun(1) || own.on || long_has(); }
static uint8_t unsaved;                  /* as it was for this picture (app.c) */
static int loops_unsaved(void) { return unsaved; }
static void loops_look(void) { unsaved = loops_any() && (!jam_from || loops_mark() != jam_mark); }
static void jam_out(jam_t *j)            /* the loops as they are, as a slot has them (under the name of the one in hand) */
{
    int32_t q;
    memset(j, 0, sizeof *j);
    j->head = jam.head;
    j->head.magic = JAM_MAGIC;
    j->head.drums = sq.drums; j->head.wet = mx.wet[0]; j->pan = mx.pan[0]; j->size = (uint8_t)(mx.size + 1); j->pump = mx.pump; j->head.swing = set.swing; j->head.tempo = (int16_t)clamp(tempo_now(), TEMPO_MIN, TEMPO_MAX);
    memcpy(j->head.vol, mx.vol, sizeof j->head.vol);
    for (q = 0; q < TOY_LOOPS; q++) {
        jam_loop_t *const s = &j->set[q];
        j->head.sound[q] = has_loop(q) ? (uint8_t)ctl.loop_as[q].sound : 255;
        s->as = ctl.loop_as[q]; s->p = kept[q].p; s->share = kept[q].share; s->dry = kept[q].dry;
        if (!preset_ok(&s->p)) { preset_get(&s->p); s->share = 100; }            /* (nothing was ever recorded there) */
        s->pace = sq.pace[q]; s->free = sq.free[q]; s->from = sq.from[q]; s->pan = mx.pan[1 + q]; s->wet = mx.wet[1 + q];
        j->loop[q] = sq.loop[q];
        if (sq.loop[q].gone) { j->loop[q].n = 0; j->loop[q].moved = 0; }
    }
    memcpy(j->lane, sq.lane, sizeof sq.lane);
    for (q = 0; q < TOY_LOOPS; q++) if (j->loop[q].n) memcpy(j->line[q], sq.line[q], sizeof sq.line[q]);
    j->own = own;
    j->set[0].dry |= (uint8_t)(mx.pa << 1); j->set[1].dry |= (uint8_t)((mx.pr + 51) % 101 << 1); j->set[0].free |= (uint8_t)(mx.pon << 1);
}
static uint32_t jam_size(const jam_t *j) /* no more than there is: one without a line is as v0.0.26 made it, and that can read it */
{
    int32_t q, i;
    for (q = 0; q < TOY_LOOPS; q++) for (i = 0; i < TOY_LINE; i++) if (j->line[q][i]) return sizeof *j;
    return j->own.on ? JAM_OWN : JAM_PLAIN;
}
static int jam_put(int32_t k)            /* into slot k. 0: done */
{
    jam_t *const j = jam_room();
    rec_end(); rec_flush(); loops_need();
    if (jam_from != k + 1) memset(jam.head.name, 0, NAME_LEN);                   /* (others than were there: the old name is not theirs) */
    jam_out(j);
    if (store_held) return -1;
    if (long_has()) {                    /* (first: should the power go in between, it is nobody's) */
        lng.id = j->id = (uint8_t)(1 + (lng.id + (plat_ms() & 127u)) % 255u);
        if (long_keep(k)) return -1;
    }
    if (plat_store_save(OBJ_JAM + (uint32_t)k, j, jam_size(j))) return -1;
    if (!long_has()) long_drop(k);
    jam_mark = loops_mark();
    jam_from = (uint8_t)(k + 1);
    jam.used |= (uint16_t)(1u << k);
    if (!k) jam.stock = 0;
    return 0;
}
static void jam_in(jam_t *j)             /* a slot's instead of these */
{
    int32_t q;
    if (j->own.on) { own = j->own; own.was = 0; }                /* (a slot without one: yours stays) */
    sq.drums = j->head.drums; mx.wet[0] = j->head.wet; mx.pan[0] = j->pan; mx.pump = j->pump; mx.pa = j->set[0].dry >> 1; mx.pr = (uint8_t)pump_rel(j); mx.pon = j->set[0].free >> 1; set.swing = j->head.swing; set.tempo = j->head.tempo;
    memcpy(mx.vol, j->head.vol, sizeof j->head.vol);
    mx.size = (uint8_t)(j->size ? j->size - 1 : (34 + j->head.wet) / 4);                /* (before there was a mixer: as long as it was then) */
    for (q = 0; q < TOY_LOOPS; q++) { sq.loop[q].n = 0; sq.loop[q].gone = 1; }   /* (never notes of the one with the other's instrument) */
    __asm__ volatile("" ::: "memory");
    memcpy(sq.lane, j->lane, sizeof sq.lane); memcpy(sq.line, j->line, sizeof sq.line);
    for (q = 0; q < TOY_LOOPS; q++) {
        const jam_loop_t *const s = &j->set[q];
        ctl.loop_as[q] = s->as;
        kept[q].p = s->p; kept[q].share = s->share; kept[q].dry = s->dry & 1; kept[q].follow = 0;
        sq.pace[q] = s->pace; sq.free[q] = s->free & 1; sq.from[q] = s->from; mx.pan[1 + q] = s->pan; mx.wet[1 + q] = s->wet;
        j->loop[q].gone = !j->loop[q].n;
        sq.loop[q] = j->loop[q];
        kept[q].on = has_loop(q) && !kept[q].dry && has_fx(&kept[q].p, kept[q].share);
    }
    room_on = room_need();
    seq_out();
}
#ifdef TADPOLE_PAGE
/* the web emulator begins with the loop Tadpole comes with */
static void loop_first(void)
{
    jam_t *const j = jam_room();
    memset(j, 0, sizeof *j);
    memcpy(j, FIRST_LOOP, sizeof FIRST_LOOP);
    if (!jam_ok(j)) return;
    jam_in(j);
    jam_mark = loops_mark(); jam_from = 1; jam.head = j->head; jam.at = 0;
    put_new |= 2; ways_fit(); apply();                       /* (nothing to keep) */
    refused = 0;
}
#endif
static void jam_get(int32_t k)           /* slot k's instead of these; if they play, from the beginning */
{
    jam_t *const j = jam_room();
    char t[NAME_LEN + 10];
    int32_t q;
    jam.wait = 0;
    memset(j, 0, sizeof *j);
    if (!k && jam.stock) { memcpy(j, FIRST_LOOP, sizeof FIRST_LOOP); q = (int32_t)JAM_OWN; }
    else q = plat_store_load(OBJ_JAM + (uint32_t)k, j, sizeof *j);
    if (j->head.magic == JAM_MAGIC_WAS) { jam_was(j, q); q += 40; }
    if ((q != (int)sizeof *j && q != (int)JAM_OWN && q != (int)JAM_0125 && q != (int)JAM_PLAIN && q != (int)JAM_OLD) || !jam_ok(j)) { app_shout("CAN'T", "READ IT"); return; }
    rec_end();
    rec.next = rec.mine = rec.row = 0;
    memset(rec.down, 0, sizeof rec.down); memset(rec.wait, 0, sizeof rec.wait);
    if (lng_now) long_go(0, 0);
    q = plat_store_load(OBJ_LONG + (uint32_t)k, &lng, sizeof lng);
    if (!j->id || q < (int)(sizeof lng - sizeof lng.ev) || lng.id != j->id || q != (int)(sizeof lng - sizeof lng.ev) + 4 * lng.n || !long_ok()) long_none();
    else long_made++;
    jam_in(j);
    jam_from = (uint8_t)(k + 1);
    jam_mark = loops_mark();
    jam.head = j->head; jam.at = (uint8_t)k;
    jam_name(t, k);
    app_shout("LOADED", t);
    put_new |= 1;                        /* (yours has to do with what room is left, and says so) */
    changed();
    refused = 0;
    if (sq.on) seq_run(1);
}
static void jam_tick(void)               /* one waits until what plays has gone all the way round: the longer loop; or the bar, when there is none. It counts the beats till then */
{
    static float len0;
    const float was = jam.clock;
    float len = 16, from = 0, at;
    int32_t q, n;
    if (!jam.wait) return;
    toy_status(&st);
    for (q = 0; q < TOY_LOOPS; q++) if (has_loop(q) && round_len(q) >= len) { len = round_len(q); from = (float)sq.from[q]; }
    at = st.clock - from + 2 * TOY_CLOCK;
    jam.clock = at - len * (float)(int32_t)(at / len);
    if (!sq.on || st.clock < 0 || (len == len0 && jam.clock < was - 0.5f)) { jam_get(jam.wait - 1); return; }
    len0 = len;
    n = (int32_t)((len - jam.clock) * 0.25f) + 1;
    if (n != jam.left && plat_ms() - jam.said > 1200u) { jam.left = (uint8_t)n; tell("NEXT IN", n, ""); }
}
/* ------------------------------------------------------- the page --- */
static uint32_t jam_has(void) { return jam.does == JAM_DELETE ? jam.used & ~(uint32_t)jam.stock : jam.used; }        /* (the loop it comes with is not one to delete) */
static int32_t jam_next(int32_t k, int32_t up)               /* the next slot this can be done with */
{
    int32_t i;
    for (i = 0; i < NJAM; i++) { k = (k + up + NJAM) % NJAM; if (jam.does == JAM_SAVE || (jam_has() >> k & 1)) break; }
    return k;
}
static void jam_at(int32_t k)
{
    char t[24];
    const int is = jam.used >> k & 1;
    jam.at = (uint8_t)k;
    (void)jam_look(k);
    jam.lng = (uint8_t)(is && long_there(k));
    jam_name(t, k);
    speak(is ? t : "EMPTY");
}
static void jams_open(void)              /* to save in the first empty slot; there is nothing to save, or no room: to load */
{
    int32_t k;
    ui.jams = 1;
    ui.save_at = plat_ms();
    page_go(PG_SAVE);
    jams_look();
    for (k = 0; k < NJAM && (jam.used >> k & 1); k++) {}
    jam.does = JAM_SAVE;
    if (jam.used && !begun(0) && !begun(1) && !long_has() && sq.drums != DRUM_OWN) { jam.does = JAM_LOAD; k = jam_from ? jam_from - 1 : jam_next(NJAM - 1, 1); if (!(jam.used >> k & 1)) k = jam_next(k, 1); }
    jam_at(k < NJAM ? k : jam_from ? jam_from - 1 : 0);
}
static void jams_turn(int32_t e)         /* SELECT */
{
    static const char *const N[3] = {"SAVE", "LOAD", "DELETE"};
    jam.does = (uint8_t)(jam.used ? clamp(jam.does + (e > 0 ? 1 : -1), 0, jam.used == jam.stock ? 1 : 2) : 0);
    ui.save_at = plat_ms();
    if (jam.does != JAM_SAVE && !(jam_has() >> jam.at & 1)) jam_at(jam_next(jam.at, -1));
    speak(N[jam.does]);
}
static void jams_which(int32_t e) { ui.save_at = plat_ms(); jam_at(jam_next(jam.at, e > 0 ? 1 : -1)); }
static void jams_press(void)             /* SAVE: do it */
{
    const int32_t k = jam.at;
    char t[NAME_LEN + 10];
    page_go(ui.from);
    if (jam.does == JAM_LOAD) {
        jam_name(t, k);
        jam.wait = (uint8_t)(k + 1); jam.clock = 0; jam.left = 0; jam.said = plat_ms();
        if (sq.on) app_shout("NEXT:", t);
        jam_tick();
        return;
    }
    if (jam.does == JAM_SAVE) { number(t, "SAVED IN ", k + 1); if (jam_put(k)) app_shout("NOT", "SAVED"); else app_shout(t, ""); return; }
    if (jam_from == k + 1) jam_from = 0;
    if (jam.wait == k + 1) jam.wait = 0;
    jam.used &= (uint16_t)~(1u << k);
    number(t, "DELETED ", k + 1);
    if (!store_held) long_drop(k);
    app_shout(store_held || plat_store_save(OBJ_JAM + (uint32_t)k, &jam.head, 0u) ? "NOT DELETED" : t, "");
    (void)jam_look(0); jam.used |= jam.stock;                    /* (slot 1: the one it comes with again) */
}
static void jams_none(void) { int32_t k; jams_look(); for (k = 0; k < NJAM; k++) { if (jam.used >> k & 1 && !(!k && jam.stock)) (void)plat_store_save(OBJ_JAM + (uint32_t)k, &jam.head, 0u); long_drop(k); } memset(&jam, 0, sizeof jam); }
