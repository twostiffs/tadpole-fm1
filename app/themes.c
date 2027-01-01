/* SPDX-License-Identifier: GPL-3.0-only */
/* The three themes: their colours, their boxes, and what stands behind it all. COMIC: a comic book's page, the tadpole on it. METER: the needle of an
 * old amplifier. INK: a brush and ink on paper, the ring thicker the louder it sings. The pages (draw.c) are the same in all. */
/* each instrument's own colour */
static const uint16_t BG[S_N] = {RGB(255, 200, 60), RGB(246, 150, 178), RGB(130, 206, 140), RGB(190, 164, 240),
                                 RGB(226, 190, 140), RGB(172, 192, 84), RGB(96, 202, 196),
                                 RGB(255, 152, 58), RGB(146, 160, 226) /* (the ORGAN) */, RGB(196, 200, 212), RGB(112, 192, 244), RGB(240, 100, 92),
                                 RGB(222, 206, 172), RGB(255, 176, 200), RGB(150, 190, 130), RGB(214, 226, 70)};
#define SUN RGB(255, 200, 60)
#define CREAM RGB(255, 252, 244)
#define BLACK RGB(28, 22, 34)
#define SHEET RGB(245, 238, 222)
#define WOOD RGB(44, 32, 28)           /* METER: the cabinet */
/* the colours, by what they are for: TXT on the background; PAPER a light shape and INK on it; a row chosen and one not; a bar's bed, one in
 * a box, and a bar's filling; ALARM and what is written on it; REC_RED the dot while it records; what the pages stand on; the instrument's own. One set for all of a picture */
static struct { uint16_t txt, paper, ink, row1, row1t, row0, row0t, bed, well, fill, alarm, alarmt, ground, hue, rec; int32_t theme; } look;
#define TXT look.txt
#define PAPER look.paper
#define INK look.ink
#define ROW1 look.row1
#define ROW1T look.row1t
#define ROW0 look.row0
#define ROW0T look.row0t
#define BED look.bed
#define WELL look.well
#define FILL look.fill
#define ALARM look.alarm
#define ALARMT look.alarmt
#define GROUND look.ground
#define HUE look.hue
#define REC_RED look.rec
static uint16_t blend(uint16_t a, uint16_t b, int32_t q)     /* q 0 .. 256 of b */
{
    const int32_t r = a >> 11, g = a >> 5 & 63, u = a & 31;
    return (uint16_t)((r + (((b >> 11) - r) * q >> 8)) << 11 | (g + (((b >> 5 & 63) - g) * q >> 8)) << 5 | (u + (((b & 31) - u) * q >> 8)));
}
static void look_now(void)               /* before each picture's first band */
{
    const uint16_t hue = BG[set.sound];
    look.theme = set.theme; HUE = hue;
    if (set.theme == TH_METER) {
        TXT = INK = ROW0T = CREAM; PAPER = ROW0 = BED = RGB(84, 64, 54); WELL = WOOD; ROW1 = FILL = blend(hue, CREAM, 40); ROW1T = ALARMT = BLACK;
        ALARM = RGB(255, 96, 84); REC_RED = RGB(255, 60, 48); GROUND = WOOD;
    } else {
        TXT = INK = ROW1 = ROW0T = FILL = BLACK; PAPER = ROW0 = ROW1T = ALARMT = CREAM; ALARM = RGB(206, 40, 44); REC_RED = RGB(226, 42, 42);
        WELL = RGB(214, 208, 196); BED = set.theme == TH_INK ? RGB(222, 208, 182) : CREAM; GROUND = set.theme == TH_INK ? SHEET : hue;
    }
}

/* -------------------------------------------------------------- the boxes --- */
static uint32_t scatter(uint32_t a) { a = (a ^ 61u) ^ a >> 16; a *= 9u; a ^= a >> 4; a *= 0x27d4eb2du; return a ^ a >> 15; }
static float jitter(uint32_t a) { return (float)(scatter(a) & 4095u) * (2.0f / 4095.0f) - 1; }     /* -1 .. 1, the same for the same a */
static void pill_plain(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    const float r = (float)h * 0.5f;
    disc((float)x + r, (float)y + r, r, c, 1);
    disc((float)(x + w) - r, (float)y + r, r, c, 1);
    cv_rect(x + h / 2, y - pby, w - h, h, c);
}
static void hand_cut(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, float e)     /* a box with edges not quite straight, e bigger all round */
{
    static const int8_t C[28][2] = {   /* a circle's points, pushed out to a box: 64ths of its half width and height */
        {64, 17}, {64, 50}, {64, 64}, {64, 64}, {56, 64}, {34, 64}, {11, 64}, {-11, 64}, {-34, 64}, {-56, 64}, {-64, 64}, {-64, 64}, {-64, 50}, {-64, 17},
        {-64, -17}, {-64, -50}, {-64, -64}, {-64, -64}, {-56, -64}, {-34, -64}, {-11, -64}, {11, -64}, {34, -64}, {56, -64}, {64, -64}, {64, -64}, {64, -50}, {64, -17}};
    const uint32_t q = (uint32_t)(x * 31 + y * 17 + w);
    const float a = ((float)w * .5f + e) * (1.0f / 64), b = ((float)h * .5f + e) * (1.0f / 64), mx = (float)x + (float)w * .5f, my = (float)y + (float)h * .5f;
    pt_t p[28];
    uint32_t i;
    if (y + h + 2 < pby || y - 2 > pby + BAND) return;
    for (i = 0; i < 28u; i++) { p[i].x = mx + a * (float)C[i][0] + jitter(q + i); p[i].y = my + b * (float)C[i][1] + .9f * jitter(q + 60u + i); }
    poly(p, 28, c, 1);
}
/* a box with round corners, q their radius */
static void rounded(int32_t x, int32_t y, int32_t w, int32_t h, int32_t q, uint16_t c)
{
    int32_t i;
    if (y + h < pby || y > pby + BAND) return;
    for (i = 0; i < 4; i++) disc((float)(i & 1 ? x + w - q : x + q), (float)(i & 2 ? y + h - q : y + q), (float)q, c, 1);
    cv_rect(x + q, y - pby, w - 2 * q, h, c); cv_rect(x, y + q - pby, w, h - 2 * q, c);
}
/* a row, a label, a bar's bed: from 22 pixels high on it is a box of its own, with an edge */
static void pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    const int box = h >= 22;
    int32_t i;
    if (y + h + 8 < pby || y - 4 > pby + BAND) return;
    if (look.theme == TH_COMIC) {        /* an outline, and a shadow where there is room (a chosen one is pressed down) */
        if (h >= 24 && c != INK) pill_plain(x + 1, y + 2, w + 4, h + 4, INK);
        if (box || c != INK) pill_plain(x - 2, y - 2, w + 4, h + 4, INK);
        pill_plain(x, y, w, h, c);
    } else if (look.theme == TH_METER) {
        if (box) { rounded(x, y, w, h, 4, blend(c, BLACK, 110)); rounded(x, y, w, h - 3, 4, c); } else rounded(x, y, w, h, 3, c);
    } else if (box && c != INK) { hand_cut(x, y, w, h, blend(GROUND, INK, 90), 0); hand_cut(x, y, w, h, c, -1); }
    else {
        hand_cut(x, y, w, h, c, 0);
        if (box) for (i = 0; i < 5; i++) cv_rect(x + w - 6 + (i & 1) * 3, y + 4 + i * (h - 8) / 5 - pby, 7, 1, c);        /* (the brush runs dry) */
    }
}
/* how far a bar is filled, f pixels: the whole bar's own shape, slid in from the left; what is not in yet is cut off by its rounded left end. So it grows from nothing, evenly */
static void bar_fill(int32_t x, int32_t y, int32_t w, int32_t h, float f, uint16_t c)
{
    const float r = look.theme == TH_COMIC ? (float)h * 0.5f : 3;
    int32_t i, j;
    if (f <= 0) return;
    if (look.theme == TH_INK) { hand_cut(x, y, (int32_t)(f + 0.99f), h, c, 0); return; }
    for (j = y < pby ? pby : y; j < y + h && j < pby + BAND; j++) {
        const float u = (float)(j - y) + 0.5f, d = fm_maxf(fm_maxf(r - u, u - (float)h + r), 0), in = r - fm_sqrtf(fm_maxf(r * r - d * d, 0));              /* the ends are so far in, on this row */
        const float a = (float)x + in, b = (float)x + f - in * fm_minf(1, f / (float)h);
        const int32_t i0 = (int32_t)a, i1 = (int32_t)(b + 0.999f);
        for (i = i0; i < i1 && i < x + w; i++) {
            const float q = fm_minf((float)(i + 1), b) - fm_maxf((float)i, a);
            if (q > 0) px_mix(i, j - pby, c, (int32_t)(256 * q));
        }
    }
}
static void medal(float x, float y, float r, uint16_t c)     /* what an icon or a big number stands on, 2 r across */
{
    const int32_t x0 = (int32_t)(x - r), y0 = (int32_t)(y - r), d = (int32_t)(2 * r);
    if (look.theme == TH_COMIC) { disc(x + 2, y + 3, r + 1.5f, INK, 1); disc(x, y, r + 1.5f, INK, 1); disc(x, y, r - 1, c, 1); }
    else if (look.theme == TH_METER) disc(x, y, r - 1.5f, c, 1);
    else { if (c != INK) hand_cut(x0, y0, d, d, blend(GROUND, INK, 100), 0); hand_cut(x0, y0, d, d, c, c == INK ? 0 : -1); }
}
static void sheet_box(int32_t x, int32_t y, int32_t w, int32_t h)        /* a box over a page */
{
    if (look.theme == TH_COMIC) cv_rect(x + 5, y + 6 - pby, w, h, INK);
    if (look.theme == TH_METER) { rounded(x, y, w, h, 8, BLACK); rounded(x + 3, y + 3, w - 6, h - 6, 6, PAPER); return; }
    if (look.theme == TH_INK) { hand_cut(x, y, w, h, INK, 1); hand_cut(x + 3, y + 3, w - 6, h - 6, PAPER, 0); return; }
    cv_rect(x, y - pby, w, h, INK);
    cv_rect(x + 3, y + 3 - pby, w - 6, h - 6, PAPER);
}
/* the instrument's name, x its left */
static void big_name_in(int32_t x, int32_t y, const felucca_font_t *f, const char *s)
{
    static const int8_t O[12][2] = {{-3, 0}, {3, 0}, {0, -3}, {0, 3}, {-2, -2}, {2, -2}, {-2, 2}, {5, 1}, {1, 5}, {6, 3}, {3, 6}, {5, 5}};      /* COMIC: an outline, and a shadow to the right below */
    uint32_t i;
    if (y + 42 < pby || y + 2 > pby + BAND) return;         /* (its letters begin 5 rows down) */
    if (look.theme == TH_COMIC) for (i = 0; i < 12u; i++) cv_text(x + O[i][0], y + O[i][1] - pby, f, s, INK);
    cv_text(x, y - pby, f, s, look.theme == TH_COMIC ? PAPER : look.theme == TH_METER ? ROW1 : TXT);
}
static void big_name(int32_t x, int32_t y, const char *s) { big_name_in(x, y, &FONT_L, s); }

/* ---------------------------------------------------------------- the tadpole --- */
/* a white one with dots for eyes (INK: a black one, its eyes are paper) */
static void body_in(float x, float y, float r, float e, uint16_t c)        /* the tail and the head, e bigger all round */
{
    pt_t p[20];
    int32_t i;
    for (i = 0; i < 10; i++) {
        const float u = (float)i / 9.0f, w = r * .40f * (1 - u) * (1 - u * .3f) + fm_minf(2, r * .1f) + e;
        const float tx = x + r * (.40f + 1.10f * u), ty = y + r * (.40f - .26f * u) + r * .26f * u * fm_sinf(an.wag - u * 3.2f);
        p[i].x = tx; p[i].y = ty - w;
        p[19 - i].x = tx; p[19 - i].y = ty + w;
    }
    poly(p, 20, c, 1);
    if (e > 0) disc(p[9].x, (p[9].y + p[10].y) * .5f, (p[10].y - p[9].y) * .5f, c, 1);
    disc(x, y, r + e, c, 1);
}
static void body(float x, float y, float r)
{
    int32_t i, j;
    if (look.theme != TH_COMIC) { body_in(x, y, r, 0, look.theme == TH_INK ? INK : CREAM); return; }
    {
        const float e = fm_clampf(r * .076f, 1, 6), in = (r - 3) * (r - 3);
        body_in(x + r * .11f, y + r * .13f, r, e, INK); body_in(x, y, r, e, INK); body_in(x, y, r, 0, PAPER);
        if (r > 30 && r < 60) for (j = 0; j <= 8; j++) for (i = -2; i <= 8; i++) {           /* the shade: dots, bigger towards the edge */
            const float dx = 6 * (float)i + (j & 1 ? 3 : 0), dy = 5.5f * (float)j, q = (dx + dy) / r;
            if (q > .72f && dx * dx + dy * dy < in) disc(x + dx, y + dy, 3 * fm_minf(q - .55f, .8f), HUE, 1);
        }
        for (i = -1; i <= 1; i += 2) disc(x + r * .62f * (float)i, y + r * .16f, r * .13f, RGB(255, 120, 130), 1);
    }
}
#define EYES (look.theme == TH_INK ? SHEET : BLACK)
#define MOUTH (look.theme == TH_INK ? SHEET : RGB(232, 66, 48))

/* ------------------------------------------------------------- behind it all --- */
/* COMIC: twelve rays from x, y. Row by row: each crosses the same edges in the same order */
static void rays(float x, float y, uint16_t c)
{
    static const float COT[12] = {9.9666f, 2.6423f, 1.3901f, 0.8176f, 0.4509f, 0.1632f, -0.1003f, -0.3785f, -0.7194f, -1.2230f, -2.2178f, -6.1265f};              /* of the angles .10, and every 15 degrees from there */
    int32_t j, k, i;
    for (j = 0; j < BAND; j++) {
        const float dy = (float)(j + pby) + .5f - y;
        for (k = 0; k < 12; k += 2) {
            const int up = dy < 0;       /* (left and right change places) */
            const float a = x + dy * COT[up ? k : k + 1], b = x + dy * COT[up ? k + 1 : k];              /* from a to b */
            const float ma = 1 / fm_maxf(1, fm_fabsf(COT[up ? k : k + 1])), mb = 1 / fm_maxf(1, fm_fabsf(COT[up ? k + 1 : k]));
            const int32_t a0 = (int32_t)fm_clampf(a - .5f / ma, 0, 240), a1 = (int32_t)fm_clampf(a + .5f / ma + 1, 0, 240);
            const int32_t b0 = (int32_t)fm_clampf(b - .5f / mb, 0, 240), b1 = (int32_t)fm_clampf(b + .5f / mb + 1, 0, 240);
            for (i = a0; i < b1; i++) {
                float q;
                if (i == a1 && a1 < b0) { cv_rect(a1, j, b0 - a1, 1, c); i = b0; }
                q = fm_minf(fm_minf(((float)i + .5f - a) * ma, (b - (float)i - .5f) * mb) + .5f, 1);
                if (i < b1 && q > 0) px_mix(i, j, c, (int32_t)(q * 256));
            }
        }
    }
}
/* COMIC: dots on the slant, 12 apart, from the row y0 down, bigger and bigger to the last one */
static void halftone(int32_t y0, float most, uint16_t c)
{
    int32_t x, y, k;
    for (y = y0 - 1 > pby ? y0 - 1 : pby; y < pby + BAND; y++) {
        int16_t at[12];
        for (x = 0; x < 12; x++) at[x] = 0;
        for (k = (y - y0) / 6 - 1; k <= (y - y0) / 6 + 2; k++) {
            const float dy = (float)(y0 + 6 * k - y) - .5f, r = .3f + (most - .3f) * (float)(6 * k) / (float)(246 - y0);
            if (k < 0 || fm_fabsf(dy) > r + .5f) continue;
            for (x = 0; x < 12; x++) {
                const float dx = (float)((x + (k & 1 ? 0 : 6)) % 12) - 5.5f, q = r + .5f - fm_sqrtf(dx * dx + dy * dy);
                const int32_t a = (int32_t)(256 * fm_clampf(q, 0, 1));
                if (a > at[x]) at[x] = (int16_t)a;
            }
        }
        for (x = 0, k = 0; x < 240; x++) { if (at[k]) px_mix(x, y - pby, c, at[k]); if (++k == 12) k = 0; }
    }
}
/* INK: two hills, far and near, washed on from the paper */
static void hills(int32_t down)
{
    const uint16_t far = blend(SHEET, BLACK, 16), near = blend(SHEET, BLACK, 30);
    int32_t x, y;
    if (pby >= 156 || pby + BAND < 106 + down) return;
    for (x = 0; x < 240; x++) {
        const float u = (float)x, a = 120 + 13 * fm_sinf(2.2f + u / 38) + (float)down, b = 136 + 8 * fm_sinf(.6f + u / 24) + (float)down, c = 150 + 3 * fm_sinf(.6f + u / 60);
        const int32_t end = (int32_t)c;
        y = (int32_t)fm_minf(a, b);
        for (y = y < pby ? pby : y; y <= end && y < pby + BAND; y++) {
            const float top = (float)(y + 1);
            const int32_t qa = (int32_t)(256 * fm_clampf(top - a, 0, 1)), qb = (int32_t)(256 * fm_clampf(top - b, 0, 1)), qc = (int32_t)(256 * fm_clampf(top - c, 0, 1));
            if (qa) px_mix(x, y - pby, far, qa);
            if (qb) px_mix(x, y - pby, near, qb);
            if (qc) px_mix(x, y - pby, SHEET, qc);
        }
    }
}
/* INK: a ring in one stroke of the brush, which splits into its hairs before the end. lv: how hard it presses; turn: where it began (it goes back: the thick end leads, the hairs trail behind) */
static void ring_stroke(float x, float y, float lv, float turn)
{
    const float wide = 8 + 10 * lv, from = -1.1f + turn;
    int32_t i, k, n;
    disc(x + 47 * fm_cosf(from), y + 47 * fm_sinf(from), wide * .5f, BLACK, 1);            /* set down */
    for (k = 0; k < 5; k++) {            /* the whole brush; then four hairs */
        const float u0 = k ? .57f : 0, u1 = k ? .80f + .20f * fm_fabsf(jitter((uint32_t)k * 7u + 3u)) : .62f, lo = k ? (float)(k - 1) * .25f : 0;
        pt_t p[64];
        n = k ? 12 : 32;
        for (i = 0; i < n; i++) {
            const float v = (float)i / (float)(n - 1), u = u0 + (u1 - u0) * v, a = from + 5.75f * u, w = wide * (1 - .30f * u), in = 47 - .5f * w + 1.2f * fm_sinf(2 * a);
            const float thin = k ? .10f * v : 0, ca = fm_cosf(a), sa = fm_sinf(a), hi = k ? lo + .25f - thin : 1;
            const float r0 = in + w * (lo + thin) + .4f * jitter((uint32_t)(k * 64 + i)), r1 = in + w * hi + .4f * jitter((uint32_t)(k * 64 + i + 32));
            p[i].x = x + r0 * ca; p[i].y = y + r0 * sa;
            p[2 * n - 1 - i].x = x + r1 * ca; p[2 * n - 1 - i].y = y + r1 * sa;
        }
        poly(p, 2 * n, BLACK, 1);
    }
    for (i = 0; i < 5; i++) {            /* and some drops */
        const uint32_t q = (uint32_t)i;
        const float a = 2.4f + .33f * (float)i;
        disc(x + (57 + 4 * jitter(q + 3u)) * fm_cosf(a), y + (57 + 4 * jitter(q + 13u)) * fm_sinf(a), .8f + 1.8f * lv * (.5f + .5f * jitter(q + 41u)), BLACK, 1);
    }
}
static void seal(int32_t x, int32_t y)   /* INK: the maker's red stamp */
{
    int32_t i;
    hand_cut(x, y, 18, 18, ALARM, 0);
    for (i = 0; i < 3; i++) cv_rect(x + 4 + 4 * i, y + (i == 1 ? 3 : 6) - pby, 2, i == 1 ? 12 : 6, SHEET);
}
static void hill(float y, uint16_t c)    /* INK: under a page's knobs, to the bottom */
{
    int32_t x, j;
    if (pby + BAND < 170) return;
    for (x = 0; x < 240; x++) {
        const float f = y + 6 * fm_sinf(1 + (float)x / 40);
        for (j = (int32_t)f < pby ? pby : (int32_t)f; j < pby + BAND; j++) px_mix(x, j - pby, c, (int32_t)(256 * fm_clampf((float)(j + 1) - f, 0, 1)));
    }
}
/* METER: the cabinet's cloth, and the needle of an old amplifier */
static void grille(void)
{
    int32_t i;
    for (i = 0; i < 240; i += 6) cv_rect(0, i - pby, 240, 1, blend(WOOD, BLACK, 90));
}
static void line_flat(float ax, float ay, float bx, float by, float w, uint16_t c)       /* a thick line with square ends */
{
    const float dx = bx - ax, dy = by - ay, q = .5f * w * fm_rsqrtf(dx * dx + dy * dy + 1e-6f);
    const pt_t p[4] = {{ax - dy * q, ay + dx * q}, {bx - dy * q, by + dx * q}, {bx + dy * q, by - dx * q}, {ax + dy * q, ay - dx * q}};
    poly(p, 4, c, 1);
}
#define MK .85f                          /* the meter's size: its places below are those of a whole one, about 120, 96 */
#define MX(v) (120 + MK * ((v) - 120))
#define MY(v) (96 + MK * ((v) - 96))
static void meter_box(float x0, float y0, float x1, float y1, float q, uint16_t c)
{
    const int32_t x = (int32_t)(MX(x0) + .5f), y = (int32_t)(MY(y0) + .5f);
    rounded(x, y, (int32_t)(MX(x1) + .5f) - x, (int32_t)(MY(y1) + .5f) - y, (int32_t)(q * MK + .5f), c);
}
static void meter(void)
{
    const float a = -2.36f + 1.57f * fm_clampf(an.need, 0, 1), ca = fm_cosf(a), sa = fm_sinf(a), px = 120, py = MY(146), r = 78 * MK, thin = .4f + .6f * MK;
    int32_t i;
    if (pby > 156) return;
    meter_box(46, 40, 194, 152, 10, BLACK); meter_box(50, 44, 190, 148, 7, blend(CREAM, HUE, 70));
    for (i = 0; i <= 24; i++) {          /* the scale, red from 17 on */
        const float u = -2.36f + 1.57f / 24 * (float)i, v = u + 1.57f / 24, cu = fm_cosf(u), su = fm_sinf(u);
        const uint16_t c = i >= 17 ? RGB(232, 66, 48) : BLACK;
        if (i < 24) line_flat(px + r * cu, py + r * su, px + r * fm_cosf(v), py + r * fm_sinf(v), (i >= 17 ? 6 : 2.5f) * thin, c);
        if (i % 4 == 0) line_flat(px + r * cu, py + r * su, px + (r + 10 * MK) * cu, py + (r + 10 * MK) * su, 3 * thin, c);
    }
    line_flat(px + 2, py - 6 * MK, px + 2 + 84 * MK * ca, py + 3 * MK + 84 * MK * sa, 3 * thin, blend(CREAM, BLACK, 70));       /* its shadow */
    line_flat(px, py, px + 84 * MK * ca, py + 84 * MK * sa, 3.5f * thin, RGB(232, 66, 48));
    meter_box(50, 127, 190, 148, 7, BLACK); { const int32_t x = (int32_t)(MX(50) + .5f), y = (int32_t)(MY(127) + .5f); cv_rect(x, y - pby, (int32_t)(MX(190) + .5f) - x, (int32_t)(14 * MK), BLACK); }
    disc(px, MY(138), 8 * MK, RGB(110, 92, 84), 1); disc(px - 1, MY(138) - 1, 5 * MK, CREAM, 1);
    disc(MX(176), MY(138), 5 * MK, an.lv > .62f ? RGB(255, 80, 60) : RGB(92, 30, 26), 1);             /* the lamp */
}
/* behind a page */
static void behind(void)
{
    if (look.theme == TH_COMIC) halftone(176, 3.4f, blend(GROUND, CREAM, 100));
    else if (look.theme == TH_METER) grille();
    else hill(180, blend(SHEET, BLACK, 18));
}
/* the main screen's picture, but for COMIC's tadpole. x: its middle */
static void scene(float x)
{
    if (look.theme == TH_COMIC) {
        rays(x, 98, blend(GROUND, CREAM, 90));
        halftone(196, 4.2f, blend(GROUND, CREAM, 150));
    } else if (look.theme == TH_METER) {
        grille(); meter();
    } else {
        const uint16_t wash = blend(SHEET, HUE, 150);
        hills(0);
        oval(126, 92, 38 + 9 * an.lv, 36 + 9 * an.lv, wash); oval(109, 104, 25 + 7 * an.lv, 21 + 6 * an.lv, wash);
        ring_stroke(120, 93, an.lv, -an.spin * .12f);
        seal(171, 118);
    }
}
