/* SPDX-License-Identifier: GPL-3.0-only */
/* The loops: what was recorded goes round while you play on. Each has voices of its own and keeps the instrument, the filter and the
 * envelope, the slicer, the LFOs and the effects it was played with (toy.c set_play), whatever preset you go on to; its knobs move as they were turned. (Its arp plays the notes that were held) */
typedef struct {
    int32_t step, all, from;
    float pace, part, b, vol, g, to[MOVE_N], v[MOVE_N];          /* b: a breath of silence; where the knobs go, and are */
    heard_t as;
    filter_t f;
    int32_t n;                           /* its lanes, and so its voices */
    int32_t arps; float held[TOY_LANES]; arp_t arp;       /* it has an arp; the notes that has; where it is */
    uint8_t whole[TOY_LANES];            /* this voice sings a note that never ends (whole_note): which; 0: none */
    uint8_t fresh[TOY_LANES];            /* it has just begun: its pitch's line begins there */
    float near[TOY_LANES], struck[TOY_LANES];                /* where its line was on the scale; and struck */
} looper_t;
#define LOOPER {.step = -1, .b = 1, .g = 1, .f = {.cut = 1, .cut0 = 1}}
static looper_t loops[TOY_LOOPS] = {LOOPER, LOOPER};
static void loop_note(const way_t *w, looper_t *o, int32_t which, int32_t k, int32_t at, int32_t cell)     /* as in cell[at] (toy.h); 0: that note is over */
{
    eng_t *const E = &eng[1 + which];
    const int32_t key = cell & 127, turned = cell >> 7;
    voice_t *const v = &vo[NV + toy_lane(which, k)];
    const float note = key && w->snap ? snapped(w, (float)key, 1, 0) : (float)key;
    o->whole[k] = 0;
    if (o->arps) { o->held[k] = note; return; }              /* (the arp plays it) */
    if (key && v->on && E->snd == S_ACID) { v->want = note; if (turned) leans(E); return; }     /* (it slides there) */
    v->on = 0;
    if (!key) return;
    v->note = o->struck[k] = note; v->vol_to = 1; v->ear = 0;
    o->fresh[k] = 1; o->near[k] = 0;
    E->at = at; E->turned = turned;
    begin(E, v, note);
}
static const uint16_t *line_of(const toy_ctl_t *c, int32_t which) { return c->line ? c->line + which * TOY_LINE : 0; }
/* a note that is one with the one before, and that still sounds: the pitch goes there, and nothing begins */
static int32_t goes_over(const toy_ctl_t *c, const looper_t *o, int32_t which, int32_t k, float at, int32_t all)
{
    const uint16_t *const q = line_of(c, which);
    int32_t i = (int32_t)(at * 4 + 0.999f);
    uint32_t v;
    if (!q || o->arps || !vo[NV + toy_lane(which, k)].on) return 0;
    if (i >= 4 * all) i = 4 * all - 1;
    v = q[i];
    return line_whose(v) == k && !(v & LINE_ANEW);
}
/* what sounds goes the way the Otamatone went. at: the loop's step, and how much of it is over */
static void loop_line(const toy_ctl_t *c, looper_t *o, int32_t which, float at)
{
    const uint16_t *const q = line_of(c, which);
    const way_t *const w = &c->loop_way[which];
    const float p = at * 4;
    const int32_t i = (int32_t)p, all = 4 * o->all;
    uint32_t a, b;
    int32_t k;
    if (!q || o->arps || i >= all) return;
    a = q[i]; b = q[(i + 1) % all];
    for (k = 0; k < o->n; k++) {
        voice_t *const v = &vo[NV + toy_lane(which, k)];
        const int32_t in_a = line_whose(a) == k, in_b = line_whose(b) == k;
        float to;
        if (!v->on || (!in_a && !(in_b && o->fresh[k]))) continue;
        if (o->fresh[k] && in_b && (!in_a || ((b & LINE_ANEW) && !(a & LINE_ANEW)))) to = line_note(b);          /* (its first point is still to come) */
        else { to = line_note(a); if (in_b && !(b & LINE_ANEW)) to += (line_note(b) - to) * (p - (float)i); o->fresh[k] = 0; }
        if (w->snap) to = snapped(w, to, w->pull, &o->near[k]);
        v->ear = 1;
        if (o->fresh[k] && v->env < 0.02f && v->t <= 0) v->note = o->struck[k] = to;
        slid(&eng[1 + which], w, v, to, &o->struck[k]);
    }
}
static voice_t *loop_voices(int32_t which) { return &vo[NV + (which ? TOY_LANES - loops[which].n : 0)]; }
static void voice_new(voice_t *v) { *v = (voice_t){.x = {0, 0.21f, 0.42f, 0.63f, 0.84f}}; bow[v - vo].at = bow[v - vo].nz_at = 0; }
static void loop_lanes(const toy_ctl_t *c, looper_t *o, int32_t which)           /* it may have been given more; or it begins anew */
{
    const int32_t n = c->loop ? *(const volatile uint8_t *)&c->loop[which].n : 0, was = o->n;
    int32_t k;
    if (n == was) return;
    for (k = was; k < n; k++) { voice_new(&vo[NV + toy_lane(which, k)]); o->held[k] = 0; }
    o->n = n;
    if (which) o->arp.cur += n - was;    /* (its first voice is another now) */
    if (o->arp.cur < 0 || o->arp.cur >= n) o->arp.cur = 0;
}
/* a note held from the first step past the last one: it goes on from round to round, and is not begun again; but what is struck is struck each round */
static int32_t whole_note(const lane_t *q, int32_t all) { int32_t i; if (q->cell[0] < 2 || q->late[0] || q->stop[all - 1] != TO_NEXT) return 0; for (i = 1; i < all && q->cell[i] == 1; i++) {} return i == all ? q->cell[0] : 0; }
static void loop_steps(const toy_ctl_t *c, looper_t *o, int32_t which)           /* which notes begin, and which are over; where the knobs go */
{
    const loop_t *q = c->loop ? &c->loop[which] : 0;
    const float pace = fm_clampf(c->loop_pace[which], 0.5f, 8), as[MOVE_N] = {o->as.v1, o->as.v2, o->as.cut, o->as.reso};
    const way_t *const w = &c->loop_way[which];
    int32_t all, now, k, d;
    float p;
    if (cl.step < 0 || !q) {
        for (k = 0; k < o->n; k++) loop_note(w, o, which, k, 0, 0);
        o->step = -1; ST.loop_at[which] = -1;
        return;
    }
    all = toy_steps(q);
    p = ((float)((cl.step - c->loop_from[which]) & (TOY_CLOCK - 1)) + cl.part) / pace;
    now = (int32_t)p;
    p -= (float)now;
    now %= all;
    ST.loop_at[which] = (float)now + p;
    if (cl.begun) o->step = -1;
    else if (all != o->all || pace != o->pace || c->loop_from[which] != o->from) { o->step = now; o->part = p; }          /* (another length, speed or beginning: on from there) */
    if (cl.begun) for (k = 0; k < TOY_LANES; k++) o->whole[k] = 0;
    if (cl.begun) for (k = 0; k < MOVE_N; k++) o->v[k] = o->to[k] = as[k];
    for (k = 0; k < MOVE_N; k++) if (!(q->moved >> k & 1)) o->to[k] = as[k];
    o->all = all; o->pace = pace; o->from = c->loop_from[which];
    d = o->step < 0 ? 1 : now - o->step;
    if (d < 0) d += all;
    if (d >= all / 2) return;            /* (a beat heard may move it back a little: then it waits) */
    for (k = 0; k < MOVE_N; k++) if (d && (q->moved >> k & 1) && q->move[k][now] <= 100) o->to[k] = (float)q->move[k][now] * 0.01f;
    for (k = 0; k < o->n; k++) {
        const lane_t *const q = &c->lane[toy_lane(which, k)];
        const uint8_t v = q->cell[now], stop = q->stop[now];
        const float late = (float)q->late[now] * (1 / 256.0f), was = d ? -1 : o->part;
        const int32_t goes = whole_note(q, all), snd = eng[1 + which].snd, struck = snd == S_PIANO || snd == S_TOYPIANO || snd == S_PLUCK || snd == S_BELL;
        if (goes) {                      /* (it may come in the middle of a round, just recorded: then at once) */
            const int32_t is = o->whole[k] == goes;
            if (struck ? (!is && !now) || (d && !now) : !is) { loop_note(w, o, which, k, 0, goes); o->whole[k] = (uint8_t)goes; }
            continue;
        }
        if (o->whole[k] && v == 1) { o->whole[k] = 0; continue; }                /* (it was made shorter: it ends where it is to end now) */
        if (d && o->step >= 0 && q->cell[o->step % all] > 1 && (float)q->late[o->step % all] * (1 / 256.0f) > o->part) loop_note(w, o, which, k, o->step % all, q->cell[o->step % all]);       /* (one at the very end of the last step) */
        if (!v) loop_note(w, o, which, k, 0, 0);               /* (at once: it may have been emptied) */
        if (v > 1 && was < late && p >= late) {
            if (!goes_over(c, o, which, k, (float)now + late, all)) loop_note(w, o, which, k, now, v);
            else if (v >> 7 && snd == S_ACID) leans(&eng[1 + which]);
        }
        if (q->cell[(now + 1) % all] != 1 && stop != TO_NEXT && !(v > 1 && p < late) && p >= (stop ? (float)stop * (1 / 256.0f) : 1 - fm_minf(0.4f, 0.15f / pace))) loop_note(w, o, which, k, 0, 0);
    }
    o->step = now; o->part = p;
}
/* one of them, into x; 0: it is silent */
static int32_t loop_play(const toy_ctl_t *c, int32_t which, float *x, uint32_t n)
{
    eng_t *const E = &eng[1 + which];
    const float *const mod = E->mod;
    looper_t *const o = &loops[which];
    voice_t *mine;
    const heard_t *const as = &c->loop_as[which];
    const int32_t change = E->snd != as->sound;
    const float b0 = o->b, v0 = o->vol, dn = 1.0f / (float)n;
    int32_t snd;
    float top = 0, glide;
    int32_t j, sounds = 0, held = 0;
    uint32_t i;
    for (i = 0; i < n; i++) x[i] = 0;
    mine = loop_voices(which);
    if (E->snd < 0) { E->snd = (uint32_t)as->sound < S_N ? as->sound : S_SAX; o->as = *as; }
    else if (!change) o->as = *as;
    snd = E->snd;
    E->acc = c->loop_way[which].acc;
    E->ENV.a = o->as.env_a; E->ENV.r = o->as.env_r; E->ENV.s = 1 - o->as.env_s;
    E->ENV.kd = 1.0f - fm_expf(-1000.0f * (float)n / ((o->as.env_d + 5) * TOY_SR));
    if ((c->loop_way[which].arp != ARP_OFF) != o->arps) {
        o->arps = !o->arps; o->arp.pos = 0;
        for (j = 0; j < o->n; j++) mine[j].on = 0, o->held[j] = 0;
    }
    if (!change) { loop_steps(c, o, which); if (o->step >= 0) loop_line(c, o, which, (float)o->step + o->part); }      /* (a new sound: after a breath of silence) */
    if (o->arps && !change) {
        float note[TOY_LANES + CHORD_MOST];
        int32_t m = 0;
        for (j = 0; j < o->n; j++) if (o->held[j] > 0) note[m++] = o->held[j];
        if (o->n) arp_play(E, c, &c->loop_way[which], &o->arp, note, m, 1, mine, o->n, n);
    }
    glide = fm_minf(0.12f, 10.0f * (float)n / (fm_maxf(c->beat_len, 5000) * fm_maxf(o->pace, 0.5f)));      /* (from step to step it turns, however slowly it goes) */
    for (j = 0; j < MOVE_N; j++) o->v[j] += (o->to[j] - o->v[j]) * glide;
    E->s1 = fm_clampf(o->v[MOVE_V1] + mod[T_V1], 0, 1); E->s2 = fm_clampf(o->v[MOVE_V2] + mod[T_V2], 0, 1);
    if (snd == S_STRINGS) E->s1 *= BOW_MOST;
    o->vol += (c->loop_level[which] - o->vol) * 0.2f;
    o->b = change ? 0 : 1;
    ST.loop_on[which] = 0;
    for (j = 0; j < o->n; j++) { sounds |= mine[j].on || mine[j].env > 0.002f; ST.loop_on[which] |= (o->arps ? o->held[j] > 0 : vo[NV + toy_lane(which, j)].on != 0) << j; }
    thin_out(mine, o->n, thin_most(thin, 1, o->n));
    if (c->loop && c->loop[which].gone) for (j = 0; j < o->n; j++) mine[j].mute = 1;                     /* emptied: silent, however long its notes ring */
    if (sounds) {
        if (snd == S_ORGAN) rotor(E, n);
        if (snd == S_TOYPIANO) {
            float load = 0;
            for (j = 0; j < o->n; j++) load += mine[j].env > 0.01f ? fm_expf(-1.6f * mine[j].t) : 0;
            battery(&E->bat, &E->nseed, E->s2, fm_minf(1, 0.4f * load), (float)n / TOY_SR);
        }
        for (j = 0; j < o->n; j++) sing(E, &mine[j], x, n);
        if (snd == S_TOYPIANO && E->s2 < 0.999f) battery_out(&E->bat, x, n);
        for (i = 0; i < n; i++) {
            const float u = (float)(i + 1) * dn;
            x[i] *= 0.5f * (b0 + (o->b - b0) * u) * (v0 + (o->vol - v0) * u);
            if (fm_fabsf(x[i]) > top) top = fm_fabsf(x[i]);
        }
        if (top < 1e-9f) for (i = 0; i < n; i++) x[i] = 0;
    } else if (fm_fabsf(o->f.a.a) + fm_fabsf(o->f.a.b) + fm_fabsf(o->f.b.a) + fm_fabsf(o->f.b.b) < 1e-7f) o->f.a.a = o->f.a.b = o->f.b.a = o->f.b.b = o->f.la = o->f.lb = 0;
    else sounds = 1;                     /* (the filter rings on) */
    for (j = 0; j < o->n; j++) held |= mine[j].on;
    sweeps(E, o->as.fen_a, o->as.fen_d, o->as.fen_s, o->as.fen_by, SND[snd].rel + o->as.env_r, held, n);
    if (sounds) {
        lowpass(E, &c->loop_way[which], &o->f, fm_clampf(o->v[MOVE_CUT], 0, 1), fm_clampf(o->v[MOVE_RESO], 0, 1), x, n);
        hold(x, x, n, 1.1f, &o->g);
    }
    if (change) {
        E->snd = (uint32_t)as->sound < S_N ? as->sound : S_SAX;
        if (cl.begun) { o->step = -1; o->v[MOVE_CUT] = o->to[MOVE_CUT] = as->cut; o->v[MOVE_RESO] = o->to[MOVE_RESO] = as->reso; }       /* (another jam came in: its first step is still to be played) */
        o->v[MOVE_V1] = o->to[MOVE_V1] = as->v1; o->v[MOVE_V2] = o->to[MOVE_V2] = as->v2;
        for (j = 0; j < o->n; j++) {
            voice_new(&mine[j]);
        }
    }
    return sounds;
}
