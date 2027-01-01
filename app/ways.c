/* SPDX-License-Identifier: GPL-3.0-only */
/* What you sound through, and each loop: the arp and the scale, the slicer, the LFOs and the effects (dsp/toy.h way_t). A loop keeps those it was recorded with, whatever you go on to.
 * All share one memory, nine ninths of it (toy_room). A loop that goes through the same as you shares yours; when you change it the loop stays, and you
 * go on to others. What there is no room for: turned to, it is refused; a preset plays without it, until there is room again. While the loops stand, the memory is yours. */
static struct { preset_t p; uint8_t share, on, follow, dry; } kept[TOY_LOOPS];        /* on: it needs its effects; dry: it is to do without them, and the slicer; follow: it is being recorded, they are still as yours */
/* LONG: what you played for some minutes, by itself (dsp/toy.h TAKE_*; long.c). It has the sound it was played in, and its own place in the mixer. While it plays it is in your place: your voices, your units */
#define LONG_N 940
typedef struct { uint32_t magic; uint16_t n; uint8_t id, on; int32_t len; preset_t p; uint8_t share, vol, wet, rsv; int8_t pan; uint8_t rsv2[3]; uint32_t ev[LONG_N]; } long_t;      /* id: the slot it belongs to has the same (jams.c); len: sixteenths */
_Static_assert(sizeof(long_t) == 3836 && sizeof(long_t) <= PLAT_STORE_MAX, "a record (model.js knows where all is)");
static long_t lng;
static uint8_t lng_now;                  /* it plays, or is about to */
static int32_t you_are(preset_t *p) { if (lng_now) { *p = lng.p; return lng.share; } preset_get(p); return fx_share; }
static uint8_t split;                    /* you are in the Otamatone, all else in the FM-1 */
typedef struct { uint8_t via[1 + TOY_LOOPS], at[3][TOY_FX], room[3][TOY_FX], out, drums; } plan_t;                      /* you, then the loops: which set of units; where each unit's memory is, and how much; out: those of yours without any, a bit each; drums: where the mixer's reverb is, + 1 */
static plan_t plan;
static uint8_t room_on;                  /* the mixer's reverb needs some */
/* the mixer: the drums, the loops, you. After the effects: so those that share a set of units must want the same here, else each needs its own */
enum { TR_DRUMS, TR_YOU = 1 + TOY_LOOPS, TR_N };
static struct { uint8_t vol[TR_N], wet[TR_N], size, pump, pa, pr, pon; int8_t pan[TR_N]; } mx;     /* PUMP's: how much, ATTACK, RELEASE (50: as it always was), and whom it pushes: all, a loop, or you */
static uint32_t mx_turned;               /* just now: until it rests nobody comes together again (on its way through the middle a pan is like the others' for a moment) */
static uint8_t *vol_of(int32_t t) { return t == TR_YOU && lng_now ? &lng.vol : &mx.vol[t]; }
static uint8_t *wet_of(int32_t t) { return t == TR_YOU && lng_now ? &lng.wet : &mx.wet[t]; }
static int8_t *pan_of(int32_t t) { return t == TR_YOU && lng_now ? &lng.pan : &mx.pan[t]; }
static int same_mix(int32_t a, int32_t b) { return !(split && !lng_now && (a == TR_YOU || b == TR_YOU)) && *pan_of(a) == *pan_of(b) && *wet_of(a) == *wet_of(b) && (!mx_turned || plan.via[a % TR_YOU] == plan.via[b % TR_YOU]); }
static preset_t fits;                    /* your sound, the last time that all of it fitted (or as much as a preset had) */
static uint8_t fits_share, refused;      /* refused: just now, so nothing else is said */
static uint32_t chord_of(const preset_t *p) { return p->chord[0] | (uint32_t)p->chord[1] << 8 | (uint32_t)p->chord[2] << 16; }
static int has_fx(const preset_t *p, int32_t share) { return (p->more.on & ON_FX) && share && (p->fx[0].fx || p->fx[1].fx || p->fx[2].fx); }
static int same_kind(const preset_t *a, const preset_t *b)   /* the same effects, however they are set; and an arp, or none */
{
    int32_t k;
    if ((a->more.on ^ b->more.on) & ON_ARP) return 0;
    for (k = 0; k < TOY_FX; k++) if ((a->more.on & ON_FX ? a->fx[k].fx : 0) != (b->more.on & ON_FX ? b->fx[k].fx : 0)) return 0;
    return 1;
}
static int fx_mover(const preset_t *p, const mover_t *m)     /* it moves something the units share */
{
    if (!(p->more.on & ON_LFO) || !m->depth) return 0;
    return m->to >= T_SEQ ? p->seq.after && (p->more.on & ON_SEQ) : m->to >= T_FX && p->fx[(m->to - T_FX) / 3].fx;
}
static int same_fx(const preset_t *a, int32_t as, const preset_t *b, int32_t bs)                /* both can go through the same units */
{
    const int sa = a->seq.after && (a->more.on & ON_SEQ), sb = b->seq.after && (b->more.on & ON_SEQ);
    int32_t k;
    if (as != bs || ((a->more.on ^ b->more.on) & ON_FX) || memcmp(a->fx, b->fx, sizeof a->fx) || sa != sb || (sa && memcmp(&a->seq, &b->seq, __builtin_offsetof(slicer_t, knobs)))) return 0;
    for (k = 0; k < TOY_FX; k++) if ((a->fx[k].fx == FX_RESO && chord_of(a) != chord_of(b)) || (is_time(a->fx[k].fx, 0) && ((a->loose ^ b->loose) >> k & 1))) return 0;
    for (k = 0; k < TOY_LFO; k++) {
        const int fa = fx_mover(a, &a->lfo[k]), fb = fx_mover(b, &b->lfo[k]);
        if (fa != fb || (fa && memcmp(&a->lfo[k], &b->lfo[k], sizeof a->lfo[k]))) return 0;
    }
    return 1;
}
static uint32_t ninths(const plan_t *q)  /* those that are taken, a bit each */
{
    uint32_t m = 0;
    int32_t i;
    for (i = 0; i < 3 * TOY_FX; i++) m |= ((1u << q->room[i / TOY_FX][i % TOY_FX]) - 1u) << q->at[i / TOY_FX][i % TOY_FX];
    return q->drums ? m | 1u << (q->drums - 1) : m;
}
static int find_room(plan_t *q, int32_t set, int32_t unit, int32_t need)         /* the smallest gap that is large enough */
{
    const uint32_t m = ninths(q);
    int32_t i, len, best = -1, least = TOY_ROOM + 1;
    if (!need) { q->room[set][unit] = 0; return 1; }
    for (i = 0; i < TOY_ROOM; i += len + 1) {
        for (len = 0; i + len < TOY_ROOM && !(m >> (i + len) & 1u); len++) {}
        if (len >= need && len < least) { least = len; best = i; }
    }
    if (best < 0) return 0;
    q->at[set][unit] = (uint8_t)best; q->room[set][unit] = (uint8_t)need;
    return 1;
}
/* what goes where, from what there is: what sounds stays where it is, if it can */
static int32_t plan_with(const preset_t *you, int32_t share, plan_t *q, int all)                /* so many of the loops' effects found no room. all: the loops are to have theirs; else only you */
{
    const plan_t was = plan;
    const int silent = !(you->more.on & ON_FX) || !share;    /* (it is not to be heard: no harm if there is no room) */
    uint8_t used = 0;
    const int need_[TOY_LOOPS] = {all && kept[0].on, all && kept[1].on}, room = room_on && (all || *wet_of(TR_YOU));
    int32_t j, k, u, by[3] = {-1, -1, -1}, tidy, least = 1000;
    plan_t best;
    /* the loops first: with one like it; on where it was; else in any that is free, and best not in yours */
    for (j = 0; j < TOY_LOOPS; j++) {
        int32_t to = TOY_PAST;
        if (need_[j]) {
            if (j && need_[0] && q->via[1] < TOY_PAST && same_mix(1, 1 + j) && same_fx(&kept[0].p, kept[0].share, &kept[j].p, kept[j].share)) to = q->via[1];
            else if (was.via[1 + j] < TOY_PAST && !(used >> was.via[1 + j] & 1)) to = was.via[1 + j];
            else if (same_mix(1 + j, TR_YOU) && same_fx(&kept[j].p, kept[j].share, you, share) && !(used >> was.via[0] & 1)) to = was.via[0];
            else for (k = 0; k < 3; k++) if (!(used >> k & 1) && k != was.via[0] && !(need_[1] && j == 0 && k == was.via[2])) { to = k; break; }
            if (to < (int32_t)TOY_PAST) { used |= (uint8_t)(1 << to); if (by[to] < 0) by[to] = j; }
        }
        q->via[1 + j] = (uint8_t)to;
    }
    {   /* then you */
        int32_t to = -1;
        for (j = 0; j < TOY_LOOPS; j++) if (need_[j] && same_mix(1 + j, TR_YOU) && same_fx(&kept[j].p, kept[j].share, you, share)) { to = q->via[1 + j]; break; }
        if (to < 0 && !(used >> was.via[0] & 1)) to = was.via[0];
        for (k = 0; to < 0 && k < 3; k++) if (!(used >> k & 1)) to = k;
        q->via[0] = (uint8_t)to;
    }
    for (tidy = 0; tidy < 3; tidy++) {   /* 1: yours may move, so that the gaps come together; 2: the loops' too. (What moves begins afresh) */
        int32_t failed = 0;
        memset(q->room, 0, sizeof q->room); memset(q->at, 0, sizeof q->at); q->out = 0;
        q->drums = room && tidy < 2 ? was.drums : 0;
        for (k = 0; k < 2; k++) {        /* what stays, then what is new */
            for (j = TOY_LOOPS; j >= 0; j--) {
                if (k && !j && room && !q->drums) {     /* (before yours, as they are a layer) */
                    const uint32_t m = ninths(q);
                    for (u = 0; u < TOY_ROOM && (m >> u & 1u); u++) {}
                    if (u < TOY_ROOM) q->drums = (uint8_t)(u + 1); else failed++;
                }
                const int32_t s = q->via[j ? j : 0], mine = !j;
                const preset_t *const p = mine ? you : &kept[j - 1].p;
                if (s >= (int32_t)TOY_PAST || (mine ? by[s] >= 0 : by[s] != j - 1)) continue;
                for (u = 0; u < TOY_FX; u++) {
                    const int32_t need = toy_room(p->fx[u].fx), stay = need && was.room[s][u] == need && tidy < (mine ? 1 : 2);
                    if (!k && stay) { q->at[s][u] = was.at[s][u]; q->room[s][u] = (uint8_t)need; }
                    if (k && !stay && need && !find_room(q, s, u, need)) { if (mine) q->out |= (uint8_t)(1 << u); else failed++; }
                }
            }
        }
        k = 100 * failed + (q->out & 1) + (q->out >> 1 & 1) + (q->out >> 2);
        if (k < least) { least = k; best = *q; }             /* (nothing moves if that does not help) */
        if (!k) break;
    }
    *q = best;
    if (by[q->via[0]] >= 0) q->out = 0;
    if (silent) q->out = 0;
    return least / 100;
}
/* loops that stand need nothing: they have their effects all the same while there is room, for what dies away, and so that nothing is made anew; is there none, it is all yours until they play */
static int loops_play(void);
static int32_t plan_for(const preset_t *you, int32_t share, plan_t *q)
{
    const int32_t failed = plan_with(you, share, q, 1);
    return (failed || q->out) && !loops_play() ? plan_with(you, share, q, 0) : failed;
}
/* a sound as the engine has it. units: which set of them */
static float samples_of(const preset_t *p, int32_t k) { const int32_t t = time_of(&p->fx[k]); return p->loose >> k & 1 ? toy_time(t) : DIV[div_of(t)].beats * beat_len(); }
static int moves_in(const preset_t *p, int32_t to) { return to == T_NONE ? 0 : to == T_V2 ? VSET[p->sound].n[1][0] != 0 : to >= T_SEQ ? (p->more.on & ON_SEQ) != 0 : to >= T_FX ? p->fx[(to - T_FX) / 3].fx != FX_NONE : 1; }
static void way_out(way_t *w, const preset_t *p, int32_t share, const plan_t *q, int32_t set)
{
    uint32_t route = 0;
    int32_t k;
    for (k = 0; k < TOY_FX; k++) {
        const place_t *f = &p->fx[k];
        const int gone = set >= (int32_t)TOY_PAST || q->room[set][k] != toy_room(f->fx);
        w->amount[k] = p->more.on & ON_FX ? f->amount * 0.01f : 0;
        w->p1[k] = is_time(f->fx, 0) ? samples_of(p, k) : f->p[0] * 0.01f; w->p2[k] = f->p[1] * 0.01f;
        route |= TOY_PLACE(k, gone ? FX_NONE : f->fx, k) | TOY_AT(k, gone ? 0 : q->at[set][k]);
    }
    w->mix = (float)share * 0.01f;
    w->chord = chord_of(p);
    w->seq = p->seq.lo | (uint32_t)p->seq.hi << 8; w->seq_len = p->seq.len; w->seq_after = p->seq.after;
    w->seq_beats = STEP[p->seq.rate].beats; w->seq_amount = p->more.on & ON_SEQ ? p->seq.amount * 0.01f : 0; w->seq_edge = p->seq.edge * 0.01f;
    w->arp = p->more.on & ON_ARP ? arp_way(&p->more) : ARP_OFF; w->arp_chord = arp_chord(&p->more); w->arp_oct = p->more.oct; w->arp_beats = ARPS[p->more.rate].beats; w->arp_gate = p->more.gate * 0.01f;
    w->acc = acid_get(&p->more) ^ ACCENTS;
    w->snap = p->more.snap & 1; w->scale = p->more.scale; w->root = p->more.root; w->pull = p->more.pull * 0.01f;
    for (k = 0; k < TOY_LFO; k++) {
        const mover_t *m = &p->lfo[k];
        lfo_t *l = &w->lfo[k];
        const int fx_off = m->to >= T_FX && m->to < T_SEQ && !(p->more.on & ON_FX);
        l->to = moves_in(p, m->to) && (p->more.on & ON_LFO) && !fx_off ? m->to : T_NONE;
        l->wave = m->wave & 7;
        l->depth = m->depth * 0.01f;
        l->hz = turn_hz(m);
        l->beats = m->wave & LFO_FREE ? 0 : TURN[m->rate].beats;
    }
    __asm__ volatile("" ::: "memory");
    *(volatile uint32_t *)&w->route = route;                 /* (last: an effect comes with its settings) */
}
static void ways_out(void)
{
    preset_t you;
    plan_t q;
    int32_t j;
    const int32_t share = you_are(&you);
    for (j = 0; j < TOY_LOOPS; j++) if (kept[j].follow) { kept[j].p = you; kept[j].share = fx_share; kept[j].on = !kept[j].dry && has_fx(&you, fx_share); }
    plan_for(&you, share, &q);
    plan = q;
    way_out(&ctl.way, &you, share, &plan, plan.via[0]);
    for (j = 0; j < TOY_LOOPS; j++) {
        way_out(&ctl.loop_way[j], &kept[j].p, kept[j].share, &plan, plan.via[1 + j]);
        if (kept[j].dry) ctl.loop_way[j].seq_amount = 0;
    }
    if (!lng_now) { fits = you; fits_share = fx_share; }
    __asm__ volatile("" ::: "memory");
    *(volatile uint32_t *)&ctl.room_at = plan.drums;
    *(volatile uint32_t *)&ctl.via = TOY_VIA(plan.via[0], plan.via[1], plan.via[2]);
}
void app_say(const char *a, const char *b);
static void app_shout(const char *a, const char *b);
static const char *lost_name(int32_t out) { int32_t k; for (k = 0; k < TOY_FX; k++) if (out >> k & 1) return FX_NAME[set.pl[k].fx]; return ""; }
/* after something was turned: is there room for all that played? If not it is as it was, and says so. A new preset plays with what there is room for */
static void ways_fit(void)
{
    preset_t you;
    plan_t q;
    int32_t k;
    if (lng_now) { put_new = 0; return; }                    /* (yours is not heard: it is seen to when it is) */
    preset_get(&you);
    for (k = 0; k < TOY_LOOPS; k++) if (kept[k].follow) put_new |= 2;           /* (being recorded: the loop goes with you) */
    plan_for(&you, fx_share, &q);
    if (!put_new && (q.out & ~plan.out)) {
        for (k = 0; k < TOY_FX; k++) set.pl[k] = fits.fx[k];
        for (k = 0; k < TOY_LFO; k++) set.lfo[k] = fits.lfo[k];
        set.loose = fits.loose; set.seq = fits.seq; set.chord = chord_of(&fits);
        set.more.on = (uint8_t)((set.more.on & ~(ON_FX | ON_LFO | ON_SEQ)) | (fits.more.on & (ON_FX | ON_LFO | ON_SEQ)));
        fx_share = fits_share;
        app_shout("LOOPS HAVE IT:", "NO ROOM");
        refused = 1;
        return;
    }
    if ((put_new & 5) && q.out) { app_shout(put_new & 1 ? "NO ROOM:" : "PAUSED:", lost_name(q.out)); refused = 1; }         /* (4: the loops play, and have theirs back) */
    put_new = 0;
}
static int ways_ok(int loops)            /* as the loops are now: all have room, and you lose nothing. loops: it is about them, so they must have room as they play, though they stand */
{
    preset_t you;
    plan_t q;
    const int32_t share = you_are(&you);
    return !(loops ? plan_with(&you, share, &q, 1) : plan_for(&you, share, &q)) && ((loops && !loops_play()) || !(q.out & ~plan.out));
}
static void ways_fit(void);
static int loops_turn(void)              /* they begin, or stand: do they need their effects' memory back? 1: they had let it go */
{
    int32_t j, gone = room_on && !plan.drums;
    for (j = 0; j < TOY_LOOPS; j++) gone |= kept[j].on && plan.via[1 + j] >= TOY_PAST;
    put_new |= loops_play() ? 4 : 2;
    ways_fit();
    return gone != 0;
}
static void room_used(int32_t *loops, int32_t *yours)        /* in ninths; what you share is the loops' */
{
    int32_t j, k, n[3] = {0};
    for (j = 0; j < 3; j++) for (k = 0; k < TOY_FX; k++) n[j] += plan.room[j][k];
    *yours = plan.via[0] == plan.via[1] || plan.via[0] == plan.via[2] ? 0 : n[plan.via[0]];
    *loops = n[0] + n[1] + n[2] - *yours + !!plan.drums;
}
