/* SPDX-License-Identifier: GPL-3.0-only */
/* The drums: ten beats and one of your own, beside the instrument and its effects. All of it is made here, no samples.
 * A beat is four bars of 16 steps, six drums: X hard, x, o soft. Each drum is one voice */
enum { D_KICK, D_SNARE, D_HAT, D_OPEN, D_PERC, D_CRASH, D_N };
enum { P_CLAP, P_RIM, P_SHAKER, P_TOM, P_TICK, P_METAL };
typedef struct {
    float khz, ksweep, ksw, kms, kdrive, kclick, knock, knhz;                  /* the kick: its pitch, how much higher it starts, for how long (ms), how long it is, how hard, its beater; a knock of its wood: how much, its pitch */
    float shz, stone, s2, sdrop, skin, snhz, sms, sair, gate, room;      /* the snare: its skin's pitch and share, a second pitch (times the first), how much higher it starts, how long (0: as its rattle, and that without air); its rattle's pitch and length, and how much air is over it; gate: a room, shut after so many ms, and how loud */
    float metal, hms, oms, hats, hhp; int32_t low;                       /* the hats: noise .. metal, shut and open: how long, how loud; how thin; the metal: high squares, or many overtones of low ones */
    int32_t perc; float pms, perc_g, phz, pdrop;                         /* the extra one: its kind, length, level, pitch; how much higher it starts */
    float cms, crash; int32_t bell;      /* the crash: how long, how loud; bell: a cowbell instead */
    float rate, bits;                    /* an old sampler's: so many samples a second (0: none), so many steps to 1 */
    float gain;                          /* so that the beats are as loud as each other */
} kit_t;
typedef struct {
    kit_t kit;
    const char *hit[D_N];
} beat_t;
/* each after the drummers and the machines its music was made with; the sounds are our own, nothing is sampled. Four bars: KICK, SNARE, HAT, OPEN HAT,
 * the extra one, CRASH */
static const beat_t BEATS[DRUM_OWN] = {
    /* an old kit in a dry room, played straight on for ever: hats a little open, a crash as it comes round */
    [DRUM_MOTORIK] = {{66, 1.1f, 14, 80, 1.5f, .65f, 0, 0,  205, .75f, 0, .5f, 0, 2300, 48, 0, 0, 0,  .45f, 45, 150, .66f, .55f, 0,  P_SHAKER, 32, .25f, 6500, 0,  420, .50f, 0,  0, 0,  1},
        {"X.x...x.X.x...x." "X.x...x.X.x...x." "X.x...x.X.x...x." "X.x...x.X.x...x.",
         "....X.......X..." "....X.......X..." "....X.......X..." "....X.......X.xx",
         "..x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X...",
         "................" "................" "................" "..............x.",
         "................" "................" "................" "................",
         "X..............." "................" "................" "................"}},
    /* a rock band's, as plain as can be: a heavy kick, a fat snare right behind it, loose hats, all the weight on two and four */
    [DRUM_ROCK] = {{58, 1.3f, 16, 140, 2.6f, 1.0f, .30f, 185,  176, 1.15f, 1.62f, .35f, 95, 2000, 95, .10f, 190, .22f,  .30f, 70, 330, .80f, .46f, 0,  P_TOM, 230, .66f, 78, .5f,  850, .66f, 0,  0, 0,  .87f},
        {"X.......X......." "X.......X.X....." "X.......X......." "X.......X.X...X.",
         "....X.......X..." "....X.......X..." "....X.......X..." "....X.......X.X.",
         "..x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X...",
         "................" "..............x." "................" "................",
         "................" "................" "................" "................",
         "X..............." "................" "................" "................"}},
    /* an indie band at the disco: four to the floor, the hats open between, sixteenths, a dry snare with hands on it */
    [DRUM_POP] = {{64, 1.0f, 20, 78, 3.6f, .75f, .55f, 235,  212, 1.25f, 0, .25f, 62, 1500, 72, .02f, 0, 0,  .55f, 17, 120, .52f, .50f, 0,  P_CLAP, 105, .62f, 1050, 0,  430, .38f, 0,  21000, 90,  .79f},
        {"X...X...X...X..." "X...X...X...X.x." "X...X...X...X..." "X...X...X.x.X...",
         "....X.......X..." "....X.......X..x" "....X.......X..." "....X.......XxXX",
         "x.o.x.o.x.o.x.o." "x.o.x.oox.o.x.o." "x.o.x.o.x.o.x.o." "x.o.x.oox.o.x...",
         "..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X.....",
         "............x..." "............x..." "............x..." "....x.......x.x.",
         "X..............." "................" "................" "................"}},
    /* the same years as the big hair, seen in a dream: a kick that drives, a big snare in a room that is shut at once, electronic toms falling */
    [DRUM_SYNTH] = {{56, 1.5f, 10, 62, 2.0f, 1.0f, .55f, 155,  186, 1.0f, 1.5f, .3f, 70, 2600, 70, .12f, 120, .36f,  .20f, 24, 210, 1.0f, .60f, 0,  P_TOM, 260, .72f, 88, .55f,  760, .52f, 0,  28000, 128,  1.17f},
        {"X.....x.X......." "X.....x.X.x....." "X.....x.X......." "X.....x.X.x.....",
         "....X.......X..." "....X.......X..." "....X.......X..." "....X.......X...",
         "XoxoXoxoXoxoXoxo" "XoxoXoxoXoxoXoxo" "XoxoXoxoXoxoXoxo" "XoxoXoxoXo......",
         "..............x." "..............x." "..............x." "................",
         "................" ".............xoo" "................" "..........XXxxoo",
         "X..............." "................" "................" "................"}},
    /* the classic machine: a round boom, hands, hats of thin metal, a cowbell now and then */
    [DRUM_TECHNO] = {{49, .9f, 7, 340, 1.25f, .14f, 0, 0,  182, .75f, 1.83f, .05f, 38, 5200, 48, .22f, 0, 0,  1, 20, 170, 2.6f, .58f, 1,  P_CLAP, 80, .72f, 1000, 0,  70, .60f, 1,  0, 0,  .92f},
        {"X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.x.",
         "................" "..........o..o.." "................" "..........o.oxxX",
         "x.o.x.o.x.o.x.oo" "x.o.x.o.x.o.x.oo" "x.o.x.o.x.o.x.oo" "x.o.x.o.x.o.x.oo",
         "..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X.....",
         "....X.......X..." "....X.......X..." "....X.......X..." "....X.......X...",
         "................" "...x..x...x....." "................" "...x..x.x..x...."}},
    /* two steps, straight on: a kick, a snare, a kick a little after the three, a snare */
    [DRUM_DNB] = {{51, 2.6f, 26, 125, 2.3f, .95f, 0, 0,  195, 1.1f, 1.55f, .9f, 48, 3600, 80, .14f, 0, 0,  .70f, 32, 190, .76f, .66f, 0,  P_RIM, 20, .15f, 1900, 0,  560, .56f, 0,  0, 0,  1},
        {"X.........X....." "X.........X....." "X.........X....." "X.x.......X.....",
         "....X.......X..." "....X.......X..." "....X.......X..." "....X..o....X..o",
         "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X...",
         "................" "................" "................" "..............x.",
         "................" "................" "................" "................",
         "X..............." "................" "................" "................"}},
    /* the six seconds everybody has sampled, cut up and put together in a hurry: straight for two bars, a little broken in the third, a shuffle under it, and a rush at the end */
    [DRUM_JUNGLE] = {{90, 1.2f, 14, 62, 3.4f, .9f, .25f, 300,  305, .9f, 1.7f, .4f, 38, 3000, 50, .05f, 70, .12f,  .35f, 60, 190, .46f, .40f, 0,  P_SHAKER, 24, .26f, 4200, 0,  380, .52f, 0,  15000, 34,  .96f},
        {"X.X.......xX...." "X.X.......xX...." "X.X....x..X...x." "X.X.......x.....",
         "....X..o.o..X..o" "....X..o.o..X.oo" "....X.o..o.oX..o" "....X..oxxXoxxXX",
         "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x." "x.x.x.x.x.......",
         "................" "..............x." "................" "................",
         "oxooxoxooxooxoxo" "oxooxoxooxooxoxo" "oxooxoxooxooxoxo" "oxooxoxoo.......",
         "X..............." "................" "................" "................"}},
    /* slow and soft: a deep heartbeat, a brush now and then, knocks far away, air between them */
    [DRUM_AMBIENT] = {{58, .25f, 14, 190, 1.0f, .03f, 0, 0,  235, .28f, 1.42f, 0, 75, 5200, 42, .10f, 0, 0,  .9f, 34, 300, 1.5f, .70f, 1,  P_METAL, 170, .24f, 1480, 0,  700, 1.0f, 0,  0, 0,  1.12f},
        {"x.........o....." "x..............." "x.....o........." "x.......o.......",
         "................" "........o......." "................" "........o.......",
         "............o..." "....o.......o..." "............o..." "....o.........o.",
         "................" "................" "................" "....o...........",
         "......o........." "................" "......o..o......" "...........o....",
         "................" "................" "................" "................"}},
    /* one drop, as plain as it was played: nothing on the one, kick and rim together on the three, steady hats, and a small fill to come round with */
    [DRUM_DUB] = {{46, 3.0f, 48, 175, 2.4f, .6f, 0, 0,  205, 1.5f, 0, 1.7f, 105, 1500, 125, .06f, 0, 0,  .75f, 24, 210, .36f, .38f, 0,  P_TOM, 260, .70f, 112, 2.6f,  800, .36f, 0,  0, 0,  .72f},
        {"........X......." "........X......." "........X......." "........X.......",
         "........X......." "........X......." "........X......." "........X...x.xX",
         "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.....",
         "................" "................" "................" "................",
         "................" "................" "................" "................",
         "................" "................" "................" "................"}},
    /* a metronome: the first beat of each bar is higher */
    [DRUM_CLICK] = {{64, .7f, 9, 58, 1.5f, .45f, 0, 0,  225, .5f, 0, .1f, 28, 6200, 32, .24f, 0, 0,  1, 22, 230, 2.3f, .74f, 1,  P_TICK, 14, .62f, 1175, 0,  520, 2.4f, 0,  0, 0,  1},
        {"................" "................" "................" "................",
         "................" "................" "................" "................",
         "................" "................" "................" "................",
         "................" "................" "................" "................",
         "X...x...x...x..." "X...x...x...x..." "X...x...x...x..." "X...x...x...x...",
         "................" "................" "................" "................"}},
};
static struct {
    float env[D_N], k[D_N], roll[D_N], amp[D_N], met[6], met3[3][6], a3[3], b3[3], since, room, room_lp, skin, sair, phs2, kn, phk, ph3, hold[2], held, pht, ph, phs, t, click, lp1, lp2, h1, h2, sm, clap;
    float cb1, cb2;
    svf_t sn, pc, cb; int32_t late[D_N]; float want[D_N];
    uint32_t seed;
} dr = {.seed = 99u};
int32_t toy_beat(int32_t drums, int32_t which, int32_t cell)
{
    const char h = drums > 0 && drums < DRUM_OWN ? BEATS[drums].hit[which][cell % TOY_STEPS] : '.';
    return h == 'X' ? 100 : h == 'x' ? 68 : h == 'o' ? 32 : 0;
}
/* sixteenths; clock16 below */
/* ------------------------------------------------------- MY BEAT --- */
int toy_own_ok(const own_t *o)
{
    int32_t j;
    if (o->on > 1 || o->slow > 1 || o->from >= DRUM_OWN) return 0;
    for (j = 0; j < D_N; j++) if (!o->sound[j] || o->sound[j] >= DRUM_OWN || o->vol[j] > 100 || o->tune[j] > 2 * OWN_TUNE || (o->len[j] & 31) > 16 || o->len[j] >> 5 > 3) return 0;
    return 1;
}
void toy_own_new(own_t *o)
{
    int32_t j, i;
    if (o->slow) return;
    o->slow = 1;                         /* (one hit has no shape there; as own_roll reads it, it would be a slow roll) */
    for (j = 0; j < D_N; j++) for (i = 0; i < TOY_STEPS; i++) if (!own_get(o->hits[j], i) || own_get(o->shape[j], i) >= SHAPE_N) own_set(o->shape[j], i, 0);
}
void toy_own_from(own_t *o, int32_t drums)
{
    int32_t j, i;
    uint8_t *const q = (uint8_t *)o;
    for (i = 0; i < (int32_t)sizeof *o; i++) q[i] = 0;
    o->from = (uint8_t)(drums > 0 && drums < DRUM_OWN ? drums : DRUM_MOTORIK);
    for (j = 0; j < D_N; j++) {
        o->sound[j] = o->from; o->vol[j] = OWN_VOL; o->tune[j] = OWN_TUNE;
        for (i = 0; i < TOY_STEPS; i++) { const int32_t h = toy_beat(drums, j, i); own_set(o->hit[j], i, h > 80 ? 3 : h > 50 ? 2 : h ? 1 : 0); }
    }
    o->on = o->slow = 1;
}
static float chance(uint32_t a) { a *= 2654435761u; a ^= a >> 15; a *= 2246822507u; a ^= a >> 13; return (float)(a >> 16) * (1 / 32768.0f) - 1; }      /* -1 .. 1, always the same for the same step */
/* a drum's hits in one step: the next at late[j], and then so many more, a gap apart. at: those still to come, in so many samples (0: none), of the sixteenth no; NUDGE may bring one step's
 * after the next one's. early: the sixteenth that was seen to before it came. hand: struck by hand, so it goes on though they stand. off, was: what a kick, a snare or a tom last gave, and what is left of it where a roll cuts it (no click) */
#define OWN_WAIT 3
static struct { float amp[D_N], tone[D_N], off[3], was[3]; int32_t n[D_N], k[D_N], gap[D_N], shape[D_N], at[D_N][OWN_WAIT]; uint32_t no[D_N][OWN_WAIT], early[D_N], struck, hand; } ow = {.tone = {1, 1, 1, 1, 1, 1}};
static float own_hit(int32_t j, int32_t k)                   /* how hard the hit k of them is */
{
    static const float EVEN[4] = {1, 0.80f, 0.90f, 0.74f};                      /* (no hand strikes twice alike) */
    const float up = ow.n[j] > 1 ? 0.35f + 0.65f * (float)k / (float)(ow.n[j] - 1) : 1;
    return fm_minf(1.3f, ow.amp[j] * (ow.n[j] < 2 ? 1 : ow.shape[j] == SHAPE_EVEN ? EVEN[k & 3] : (ow.shape[j] == SHAPE_RISING ? up : 1.35f - up) * (k & 1 ? 0.90f : 1)));
}
static void own_hits(int32_t j, int32_t hard, int32_t hits, int32_t shape, int32_t vol, int32_t when, float len)
{
    static const float HARD[4] = {0, 0.32f, 0.68f, 1};
    const float v = (float)vol * (1.0f / OWN_VOL);
    ow.amp[j] = HARD[hard] * v * v;
    ow.n[j] = hits; ow.k[j] = 0; ow.shape[j] = shape; ow.gap[j] = (int32_t)(len / (float)hits);
    dr.late[j] = when; dr.want[j] = own_hit(j, 0);
}
static int own_comes(const own_t *o, int32_t j, int32_t n)   /* does drum j strike n sixteenths after PLAY: its CHANCE, thrown anew each time, and its WHEN */
{
    const int32_t i = own_step(o, j, n), len = o->len[j] & 31, round = n / (len ? len : TOY_STEPS), when = own_when(o, j, i);
    if (!own_get(o->hit[j], i)) return 0;
    if (when == WHEN_FIRST ? round : when >= WHEN_1OF4 ? (round & 3) != when - WHEN_1OF4 : when && (round & 1) != when - WHEN_1OF2) return 0;
    return chance((uint32_t)n * D_N + (uint32_t)j + cl.run * 7919u) < 1 - 0.5f * (float)own_get(o->chance[j], i);
}
static void own_put(int32_t j, int32_t no, float when)       /* the hit of that sixteenth, so many samples from now */
{
    int32_t k, q = 0;
    for (k = 1; k < OWN_WAIT; k++) if (ow.at[j][q] && (!ow.at[j][k] || ow.at[j][k] > ow.at[j][q])) q = k;             /* (there is always room for it; were there none, in place of the last) */
    ow.at[j][q] = when < 1 ? 1 : (int32_t)when; ow.no[j][q] = (uint32_t)no;
}
/* it begins. A roll fills its step (a SLOW one two), wherever it was moved; but if the next step's hit comes sooner, it hurries to be done by then, down to half its length. A SLOW one is cut off there */
static void own_start(const own_t *o, int32_t j, int32_t no, int32_t when, float quarter, float d)
{
    const int32_t i = own_step(o, j, no), next = own_step(o, j, no + 1);
    float len = quarter * (no & 1 ? 1 - d : 1 + d);
    int32_t hits, shape;
    if (own_roll(o, j, i, &hits, &shape)) len = 2 * quarter;
    else if (hits > 1 && own_comes(o, j, no + 1)) {
        const float to = len + (quarter * (float)own_nudge(o, j, next) - quarter * (float)own_nudge(o, j, i)) * (1 / 16.0f);
        if (to > 0 && to < len) len = fm_maxf(to, 0.5f * len);
    }
    ow.hand &= ~(1u << j);
    own_hits(j, own_get(o->hit[j], i), hits, shape, o->vol[j], when, len);
}
static void own_steps(const toy_ctl_t *c, const own_t *o, uint32_t n)
{
    const float d = fm_clampf(c->swing, 0, 0.5f), quarter = fm_maxf(c->beat_len, 5000) * 0.25f, len = quarter * (cl.last & 1 ? 1 - d : 1 + d);
    int32_t j, k, q;
    for (j = 0; j < D_N; j++) {
        if (cl.d) {
            const int32_t now = cl.count, off = own_nudge(o, j, own_step(o, j, now)), then = own_nudge(o, j, own_step(o, j, now + 1));
            if (!(now && ow.early[j] == (uint32_t)now) && own_comes(o, j, now)) own_put(j, now, (float)cl.late + (off > 0 ? len * (float)off / 16.0f : 0));
            ow.early[j] = 0;
            if (then < 0 && own_comes(o, j, now + 1)) { ow.early[j] = (uint32_t)now + 1; own_put(j, now + 1, (float)cl.late + len * (1 + (float)then / 16.0f)); }
        }
        for (k = 0, q = -1; k < OWN_WAIT; k++) if (ow.at[j][k] && (q < 0 || ow.at[j][k] < ow.at[j][q])) q = k;
        if (q >= 0 && ow.at[j][q] <= (int32_t)n) { own_start(o, j, (int32_t)ow.no[j][q], ow.at[j][q], quarter, d); ow.at[j][q] = 0; }     /* (one a block) */
        for (k = 0; k < OWN_WAIT; k++) if (ow.at[j][k]) ow.at[j][k] = ow.at[j][k] > (int32_t)n ? ow.at[j][k] - (int32_t)n : 1;
    }
}
/* its drums, each as in the beat its sound is from */
static const kit_t *kit_of(int32_t beat) { return &BEATS[beat > 0 && beat < DRUM_OWN ? beat : DRUM_MOTORIK].kit; }
static const kit_t *own_kit(const own_t *o, float *tune)
{
    static kit_t kit;
    const kit_t *b[D_N];
    int32_t j;
    for (j = 0; j < D_N; j++) { b[j] = kit_of(o->sound[j]); tune[j] = fm_exp2f((float)(o->tune[j] - OWN_TUNE) / 12.0f); }
    kit = *kit_of(o->from);              /* (the old sampler's roughness is all the kit's) */
    kit.khz = b[D_KICK]->khz; kit.ksweep = b[D_KICK]->ksweep; kit.ksw = b[D_KICK]->ksw; kit.kms = b[D_KICK]->kms; kit.kdrive = b[D_KICK]->kdrive; kit.kclick = b[D_KICK]->kclick;
    kit.knock = b[D_KICK]->knock; kit.knhz = b[D_KICK]->knhz;
    kit.shz = b[D_SNARE]->shz; kit.stone = b[D_SNARE]->stone; kit.s2 = b[D_SNARE]->s2; kit.sdrop = b[D_SNARE]->sdrop; kit.skin = b[D_SNARE]->skin;
    kit.snhz = b[D_SNARE]->snhz; kit.sms = b[D_SNARE]->sms; kit.sair = b[D_SNARE]->sair; kit.gate = b[D_SNARE]->gate; kit.room = b[D_SNARE]->room;
    kit.metal = b[D_HAT]->metal; kit.hms = b[D_HAT]->hms; kit.hats = b[D_HAT]->hats; kit.hhp = b[D_HAT]->hhp; kit.low = b[D_HAT]->low; kit.oms = b[D_OPEN]->oms;
    kit.perc = b[D_PERC]->perc; kit.pms = b[D_PERC]->pms; kit.perc_g = b[D_PERC]->perc_g; kit.phz = b[D_PERC]->phz; kit.pdrop = b[D_PERC]->pdrop;
    kit.cms = b[D_CRASH]->cms; kit.crash = b[D_CRASH]->crash; kit.bell = b[D_CRASH]->bell;
    return &kit;
}
/* the clock: how many sixteenths since PLAY (count: the same, but for ever on), and where in this one; d: how many went by in this block, the last of them at sample n - late */
static void clock16(const toy_ctl_t *c, uint32_t n)
{
    const uint32_t on = *(volatile const uint32_t *)&c->play;
    const float p = swung(c, at, 0.25f);
    const int32_t now = (int32_t)p, all = 192;
    int32_t d = now - cl.last;
    cl.d = cl.begun = 0;
    if (on != cl.run) { cl.run = on; cl.step = -1; d = on && p - (float)now < 0.5f; if (!d) cl.last = now; }                /* (the beat is now, or was a moment ago: at once) */
    if (!on) { cl.step = -1; ST.clock = ST.drum_at = -1; ST.drum_n = -1; return; }
    if (d > all / 2) d -= all;
    if (d < -all / 2) d += all;
    if (d > 0) {
        cl.last = now; cl.d = d;
        cl.late = (int32_t)n - (int32_t)((p - (float)now) * fm_maxf(c->beat_len, 5000) * 0.25f);
        if (cl.late < 1) cl.late = 1;
        cl.begun = cl.step < 0;
        cl.count = cl.begun ? 0 : (cl.count + d) & 0x7FFFFFFF;
        cl.step = cl.step < 0 ? 0 : (cl.step + d) % TOY_CLOCK;
    }
    cl.part = now == cl.last ? p - (float)now : 0;           /* (a beat heard may move it back: then it waits) */
    ST.clock = cl.step < 0 ? -1 : (float)cl.step + cl.part;
    ST.drum_n = cl.step < 0 ? -1 : cl.count;
    ST.drum_at = cl.step < 0 ? -1 : (float)(cl.step % TOY_STEPS) + cl.part;
}
/* the four clicks before a recording: beside the mixer, so that they are heard however soft the drums are. The first is higher */
static struct { uint32_t seen; int32_t left, whole; float beats, env, ph, hz; } ck;
static void clicks(const toy_ctl_t *c, float *L, float *R, uint32_t n)
{
    const uint32_t q = *(volatile const uint32_t *)&c->count;
    const int32_t whole = (int32_t)at, fresh = q != ck.seen, to_go = cl.step < 0 ? 0 : (c->count_at - cl.step) & (TOY_CLOCK - 1);
    int32_t hit = 0;
    uint32_t i;
    ck.seen = q;
    if (fresh) { ck.left = 4; ck.beats = 0; hit = (q & 3u) == COUNT_NOW; }
    if ((q & 3u) == COUNT_NONE || !ck.left) hit = 0;
    else if ((q & 3u) == COUNT_TILL) hit = (fresh || cl.d) && to_go && to_go <= 16 && !(to_go & 3);
    else if ((q & 3u) == COUNT_BEAT && ck.left == 4) hit = !fresh && whole != ck.whole;
    else if (!fresh) { ck.beats += (float)n / fm_maxf(c->beat_len, 5000); hit = ck.beats >= (float)(4 - ck.left); }
    ck.whole = whole;
    if (hit) {
        ck.hz = ck.left == 4 || ((q & 3u) == COUNT_TILL && to_go == 16) ? 1760 : 1175;
        ck.left--; ck.env = 1; ck.ph = 0;
    }
    if (ck.env < 1e-4f) { ck.env = 0; return; }
    for (i = 0; i < n; i++) {
        const float y = 0.42f * ck.env * sinp(ck.ph);
        ck.env *= 0.9985f; ck.ph += ck.hz / TOY_SR; if (ck.ph >= 1) ck.ph -= 1;
        L[i] += y; R[i] += y;
    }
}
static int32_t kicked = -1;              /* the sample of this block a kick began at, for PUMP; -1: none */
static void drums(const toy_ctl_t *c, float *L_, float *R_, uint32_t n)
{
    static const kit_t *b = &BEATS[1].kit;
    static float tune[D_N] = {1, 1, 1, 1, 1, 1};             /* MY BEAT's; the others' are as they are */
    static int32_t apart;                /* its hats and its crash are not of one beat: each by itself */
    const own_t *const own = c->drums == DRUM_OWN ? c->own : 0;
    const uint32_t struck = *(volatile const uint32_t *)&c->strike;
    static float vol;
    const float dvol = (0.78f * c->drum_level - vol) * 0.2f / (float)n;
    int32_t j, quiet = 1;
    svfc_t cs, cp, cb;
    uint32_t i;
    static const float MET[2][6] = {{2430, 3170, 3690, 4210, 5410, 6370}, {205, 304, 370, 523, 540, 800}};     /* the hats' metal: six squares out of tune with each other */
    const kit_t *of[3];                  /* whose the hat, the open one and the crash are */
    float ks, kick_to, mi[6], hp[3], lv[D_N], skin, knock, gate;
    kicked = -1;
    if (own) {
        b = own_kit(own, tune);
        apart = own->sound[D_HAT] != own->sound[D_OPEN] || own->sound[D_HAT] != own->sound[D_CRASH] || own->tune[D_HAT] != own->tune[D_OPEN] || own->tune[D_HAT] != own->tune[D_CRASH] || own->tune[D_HAT] != OWN_TUNE;
        if (cl.step >= 0) own_steps(c, own, n);
    } else if ((uint32_t)(c->drums - 1) < DRUM_OWN - 1u) { b = &BEATS[c->drums].kit; apart = 0; for (j = 0; j < D_N; j++) tune[j] = 1; }
    if (!own || cl.step < 0) for (j = 0; j < D_N; j++) { int32_t k; for (k = 0; k < OWN_WAIT; k++) ow.at[j][k] = 0; ow.early[j] = 0; if (!(ow.hand >> j & 1u)) { ow.n[j] = 0; if (dr.late[j] > (int32_t)n) dr.late[j] = 0; } }
    if (struck != ow.struck) {           /* struck by hand */
        ow.struck = struck; j = (int32_t)(struck & 7u);
        if (j < D_N) { ow.hand |= 1u << j; own_hits(j, (int32_t)(struck >> 3 & 3u), (int32_t)(struck >> 5 & 3u) + 1, (int32_t)(struck >> 7 & 3u), own ? own->vol[j] : OWN_VOL, 1, fm_maxf(c->beat_len, 5000) * (struck >> 9 & 1u ? 0.5f : 0.25f)); }
    }
    if (cl.d && !own) for (j = 0; j < D_N; j++) {
        const int32_t h = toy_beat(c->drums, j, cl.step);
        if (h) { ow.n[j] = 0; ow.hand &= ~(1u << j); dr.want[j] = (float)h * 0.01f; dr.late[j] = cl.late; }
    }
    for (j = 0; j < D_N; j++) quiet &= !dr.late[j] && dr.env[j] < 1e-4f;
    quiet &= dr.room < 1e-4f;
    if (quiet) { vol = 0.78f * c->drum_level; return; }
#define FADE(ms) fm_expf(-1000.0f / ((ms) * TOY_SR))
    for (j = 0; j < 3; j++) { const int32_t e = j < 2 ? D_HAT + j : D_CRASH; of[j] = own ? kit_of(own->sound[e]) : b; hp[j] = 1 - fm_expf(fm_logf(1 - of[j]->hhp) * tune[e] * ow.tone[e] * ow.tone[e]); }
    for (j = 0; j < D_N; j++) lv[j] = (own ? kit_of(own->sound[j]) : b)->gain;
    skin = b->skin > 0 ? FADE(b->skin) : 1; knock = FADE(18);
    gate = dr.roll[D_SNARE] < 1 ? fm_minf(b->gate, 600.0f / TOY_SR * (float)ow.gap[D_SNARE]) : b->gate;
    dr.k[D_KICK] = FADE(b->kms); dr.k[D_SNARE] = FADE(b->sms); dr.k[D_HAT] = FADE(b->hms); dr.k[D_OPEN] = FADE(b->oms); dr.k[D_PERC] = FADE(b->pms); dr.k[D_CRASH] = FADE(b->cms);
    ks = 1 - FADE(b->ksw); kick_to = b->khz * tune[D_KICK] / TOY_SR;
    svf_set(&cs, fm_minf(ow.tone[D_SNARE] * ow.tone[D_SNARE] * b->snhz * tune[D_SNARE], 9000), 0.6f); svf_set(&cb, 900 * tune[D_CRASH], 0.8f);
    svf_set(&cp, fm_minf(tune[D_PERC] * (b->phz), 11000), b->perc == P_RIM ? 9 : 1.4f);
    for (j = 0; j < 6; j++) mi[j] = MET[b->low][j] / TOY_SR;
    for (i = 0; i < n; i++) {
        const float w = noise(&dr.seed);
        float x = 0, y, hat, l, r;
        for (j = 0; j < D_N; j++) {
            if (dr.late[j] && !--dr.late[j]) {
                static const float TONE[4] = {1, 0.965f, 1.015f, 0.98f};         /* (a softer hit is a little lower and duller) */
                const int32_t q = ow.n[j] < 2 || !ow.k[j] ? -1 : j == D_KICK ? 0 : j == D_SNARE ? 1 : j == D_PERC ? 2 : -1;
                ow.tone[j] = ow.n[j] > 1 ? TONE[ow.k[j] & 3] : 1;
                if (q >= 0) ow.off[q] += ow.was[q];
                dr.env[j] = dr.roll[j] = 1; dr.amp[j] = dr.want[j];
#ifdef TADPOLE_PAGE
                page_log((int32_t)i, 3, j, dr.want[j], 1);
#endif
                if (++ow.k[j] < ow.n[j]) {
                    dr.roll[j] = fm_expf(-1.4f * fm_minf(1, 1200.0f / (float)ow.gap[j]) / (float)ow.gap[j]);          /* (damped a little when the next comes, so that they are heard apart; the last rings out) */
                    dr.want[j] = own_hit(j, ow.k[j]); dr.late[j] = ow.gap[j];
                }
                if (j == D_KICK) { kicked = (int32_t)i; dr.ph = 0; dr.t = b->ksweep; dr.click = dr.kn = 1; dr.phk = 0; }
                if (j == D_SNARE) { dr.phs = dr.phs2 = 0; dr.since = 0; dr.skin = 1; }
                if (j == D_HAT) dr.env[D_OPEN] = 0;          /* (shut it) */
                if (j == D_PERC) { dr.clap = 0; dr.pht = dr.ph3 = 0; }
            }
            dr.env[j] *= fm_minf(dr.k[j], dr.roll[j]);
        }
        if (dr.env[D_KICK] > 1e-4f) {
            float wood = 0;
            dr.ph += ow.tone[D_KICK] * kick_to * (1 + dr.t * 2); if (dr.ph >= 1) dr.ph -= 1;
            dr.t -= dr.t * ks; dr.click *= 0.985f;
            if (b->knock > 0) { dr.kn *= fm_minf(knock, dr.roll[D_KICK]); dr.phk += b->knhz * tune[D_KICK] / TOY_SR; if (dr.phk >= 1) dr.phk -= 1; wood = b->knock * dr.kn * sinp(dr.phk); }
            ow.was[0] = lv[D_KICK] * 0.62f * dr.amp[D_KICK] * sat(b->kdrive * (dr.env[D_KICK] * sinp(dr.ph) + wood)) / sat(b->kdrive);
            x += lv[D_KICK] * 0.62f * dr.amp[D_KICK] * sat(b->kdrive * (dr.env[D_KICK] * sinp(dr.ph) + wood + 0.30f * b->kclick * dr.click * (0.6f * w + 0.4f))) / sat(b->kdrive);
        }
        dr.sm += ((dr.env[D_SNARE] * dr.amp[D_SNARE]) - dr.sm) * 0.05f;
        if (dr.sm > 1e-5f) {
            const int two = b->skin > 0;             /* (skin and rattle, each by itself) */
            const float e = two ? (dr.skin *= fm_minf(skin, dr.roll[D_SNARE])) : dr.env[D_SNARE], hz = ow.tone[D_SNARE] * b->shz * tune[D_SNARE] * (1 + b->sdrop * e * e * e) / TOY_SR;
            float tone;
            dr.phs += hz; if (dr.phs >= 1) dr.phs -= 1;
            tone = sinp(dr.phs);
            if (b->s2 > 0) { dr.phs2 += hz * b->s2; if (dr.phs2 >= 1) dr.phs2 -= 1; tone = 0.65f * tone + 0.5f * sinp(dr.phs2); }
            ow.was[1] = lv[D_SNARE] * 0.875f * b->stone * e * (two ? dr.amp[D_SNARE] : dr.sm) * tone;
            dr.sair += (w - dr.sair) * 0.5f;
            x += lv[D_SNARE] * (1.75f * dr.sm * (0.55f * svf_bp(&dr.sn, &cs, w) + (two ? 0.05f * w + b->sair * (w - dr.sair) : 0.10f * w)) + 0.875f * b->stone * e * (two ? dr.amp[D_SNARE] : dr.sm) * tone);
        }
        if (b->gate > 0) {               /* the room: it stays as loud, and then it is shut */
            dr.since += 1000 / TOY_SR;
            dr.room += ((dr.since < gate ? dr.amp[D_SNARE] : 0) - dr.room) * (dr.since < gate ? 0.004f : 0.0035f);
            dr.room_lp += (w - dr.room_lp) * 0.32f;
            x += lv[D_SNARE] * b->room * dr.room * dr.room_lp;
        }
        if (apart) {
            const float g[3] = {1.3f * of[0]->hats * 0.55f * dr.env[D_HAT] * dr.amp[D_HAT], 1.3f * of[1]->hats * 0.50f * dr.env[D_OPEN] * dr.amp[D_OPEN], b->bell ? 0 : 1.7f * b->crash * dr.env[D_CRASH] * dr.amp[D_CRASH]};
            const float *hz;
            int32_t q;
            hat = 0;
            for (q = 0; q < 3; q++) if (g[q] > 1e-5f) {
                const int32_t e = q < 2 ? D_HAT + q : D_CRASH;
                const float metal = of[q]->metal, a = hp[q];
                hz = MET[of[q]->low];
                y = w * (1 - metal);
                for (j = 0; j < 6; j++) { dr.met3[q][j] += hz[j] * (tune[e] / TOY_SR); if (dr.met3[q][j] >= 1) dr.met3[q][j] -= 1; y += 0.42f * metal * (dr.met3[q][j] < 0.5f ? 1.0f : -1.0f); }
                dr.a3[q] += (y - dr.a3[q]) * a; y -= dr.a3[q]; dr.b3[q] += (y - dr.b3[q]) * a; hat += (y - dr.b3[q]) * g[q] * lv[e];
            }
        } else {
        hat = w * (1 - b->metal);
        if (b->metal > 0 && (dr.env[D_HAT] > 1e-4f || dr.env[D_OPEN] > 1e-4f || (dr.env[D_CRASH] > 1e-4f && !b->bell)))
            for (j = 0; j < 6; j++) { dr.met[j] += mi[j]; if (dr.met[j] >= 1) dr.met[j] -= 1; hat += 0.42f * b->metal * (dr.met[j] < 0.5f ? 1.0f : -1.0f); }
        dr.h1 += (hat - dr.h1) * hp[0]; y = hat - dr.h1; dr.h2 += (y - dr.h2) * hp[0]; hat = y - dr.h2;  /* only the very top */
        hat *= lv[D_HAT] * (1.3f * b->hats * (0.55f * dr.env[D_HAT] * dr.amp[D_HAT] + 0.50f * dr.env[D_OPEN] * dr.amp[D_OPEN]) + (b->bell ? 0 : 1.7f * b->crash * dr.env[D_CRASH] * dr.amp[D_CRASH]));
        }
        y = 0;
        if (b->bell && dr.env[D_CRASH] > 1e-4f) {
            dr.cb1 += 540 * tune[D_CRASH] / TOY_SR; if (dr.cb1 >= 1) dr.cb1 -= 1;
            dr.cb2 += 800 * tune[D_CRASH] / TOY_SR; if (dr.cb2 >= 1) dr.cb2 -= 1;
            x += lv[D_CRASH] * b->crash * dr.env[D_CRASH] * dr.amp[D_CRASH] * svf_bp(&dr.cb, &cb, (dr.cb1 < 0.5f ? 0.6f : -0.6f) + (dr.cb2 < 0.5f ? 0.6f : -0.6f));
        }
        if (b->perc == P_TICK) {
            if (dr.env[D_PERC] > 1e-4f) { dr.pht += tune[D_PERC] * (dr.amp[D_PERC] > 0.8f ? 1760 : 1175) / TOY_SR; if (dr.pht >= 1) dr.pht -= 1; y = b->perc_g * dr.env[D_PERC] * dr.amp[D_PERC] * sinp(dr.pht); }
        } else if (b->perc == P_TOM) {
            if (dr.env[D_PERC] > 1e-4f) {
                const float e = dr.env[D_PERC];
                dr.pht += ow.tone[D_PERC] * b->phz * tune[D_PERC] * (1 + b->pdrop * e * e * e) * (0.45f + 0.80f * dr.amp[D_PERC]) / TOY_SR; if (dr.pht >= 1) dr.pht -= 1;
                y = b->perc_g * (0.55f + 0.45f * dr.amp[D_PERC]) * e * (sinp(dr.pht) + 0.16f * e * e * w); ow.was[2] = y;
            }
        } else if (b->perc == P_METAL) {            /* two tones that beat against each other */
            if (dr.env[D_PERC] > 1e-4f) {
                dr.pht += b->phz * tune[D_PERC] / TOY_SR; if (dr.pht >= 1) dr.pht -= 1;
                dr.ph3 += 1.47f * b->phz * tune[D_PERC] / TOY_SR; if (dr.ph3 >= 1) dr.ph3 -= 1;
                y = b->perc_g * dr.env[D_PERC] * dr.amp[D_PERC] * 2 * sinp(dr.pht) * sinp(dr.ph3);
            }
        } else if (b->perc_g > 0 && dr.env[D_PERC] > 1e-4f) {
            float e = dr.env[D_PERC] * dr.amp[D_PERC];
            dr.clap += 1 / TOY_SR;
            if (b->perc == P_CLAP && dr.clap < 0.03f) { const float q = dr.clap * 100; e = dr.amp[D_PERC] * (dr.roll[D_PERC] < 1 ? dr.env[D_PERC] : 1) * (1 - (q - (float)(int32_t)q)); }           /* many hands */
            if (b->perc == P_RIM) y = dr.clap < 0.0003f ? e : 0;                 /* a knock: it rings by itself */
            else y = e * w;
            y = b->perc_g * (b->perc == P_RIM ? 5 : 1.6f) * svf_bp(&dr.pc, &cp, y);
        } else if (b->perc_g > 0) y = b->perc_g * 5 * svf_bp(&dr.pc, &cp, 0);
        y = (y + ow.off[2]) * lv[D_PERC]; x += ow.off[0] + ow.off[1];
        ow.off[0] *= 0.98f; ow.off[1] *= 0.98f; ow.off[2] *= 0.98f;
        if (b->rate > 0) {               /* the old sampler: held, and in steps */
            dr.held += b->rate / TOY_SR;
            if (dr.held >= 1) { const float q = x + y, h = hat; dr.held -= 1; dr.hold[0] = (float)(int32_t)(q * b->bits + (q < 0 ? -.5f : .5f)) / b->bits; dr.hold[1] = (float)(int32_t)(h * b->bits + (h < 0 ? -.5f : .5f)) / b->bits; }
            x = dr.hold[0]; hat = dr.hold[1]; y = 0;
        }
        l = vol * (x + 0.75f * hat + 1.15f * y); r = vol * (x + 1.15f * hat + 0.75f * y);
        vol += dvol;
        L_[i] += l; R_[i] += r;
    }
    for (j = 0; j < D_N; j++) if (dr.env[j] < 1e-5f) dr.env[j] = 0;
    {   /* what rings out: no numbers too small to count with (they are slow) */
        float *const q[] = {&dr.sm, &dr.skin, &dr.sair, &dr.kn, &dr.room, &dr.click, &dr.sn.a, &dr.sn.b, &dr.pc.a, &dr.pc.b, &dr.cb.a, &dr.cb.b, &dr.h1, &dr.h2, &dr.t, &ow.off[0], &ow.off[1], &ow.off[2]};
        for (j = 0; j < (int32_t)(sizeof q / sizeof q[0]); j++) if (fm_fabsf(*q[j]) < 1e-9f) *q[j] = 0;
    }
#undef FADE
}
