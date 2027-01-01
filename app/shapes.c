/* SPDX-License-Identifier: GPL-3.0-only
 * Smooth-edged shapes, from KOI's pond.c (ephemeralwaves, GPL-3.0-only), less what is not used here. */
typedef struct { float x, y; } pt_t;
static int32_t pby;                      /* the band's first row on the screen */
#define BAND 80

/* -------- smooth shapes -------- */
static inline void px_mix(int32_t x, int32_t y, uint16_t c, int32_t a)   /* a 0 .. 256; x, y inside the band */
{
    uint16_t *p = &cv_px[(uint32_t)y * 240u + (uint32_t)x];
    int32_t b = swap16(*p), r = b >> 11, g = (b >> 5) & 63, u = b & 31;
    if (a >= 255) { *p = swap16(c); return; }
    r += (((c >> 11) - r) * a + 128) >> 8;
    g += ((((c >> 5) & 63) - g) * a + 128) >> 8;
    u += (((c & 31) - u) * a + 128) >> 8;
    *p = swap16((uint32_t)(r << 11 | g << 5 | u));
}
#define POLY_MAX 64
static void poly(const pt_t *v, int32_t n, uint16_t c, float alpha)
{
    static int16_t cov[244];             /* how far each pixel's cover differs from the one before it (a span costs its ends, not its length) */
    static uint8_t by[POLY_MAX];         /* the edges that reach this row */
    float lo = 1e9f, hi = -1e9f;
    int32_t i, y, y0, y1, a256 = (int32_t)(fm_clampf(alpha, 0, 1) * 256.0f);
    const uint16_t whole = swap16(c);
    for (i = 0; i < n; i++) { lo = fm_minf(lo, v[i].y); hi = fm_maxf(hi, v[i].y); }
    y0 = (int32_t)fm_clampf(lo - (float)pby, 0, BAND);
    y1 = (int32_t)fm_clampf(hi - (float)pby + 1.0f, 0, BAND);
    for (y = y0; y < y1; y++) {
        const float s0 = (float)(y + pby) + 0.125f, s3 = s0 + 0.75f;
        int32_t s, xl = 240, xr = -1, nb = 0, e;
        for (i = 0; i < n; i++) {
            const float a = v[i].y, b = v[i + 1 < n ? i + 1 : 0].y;
            if (!((a <= s0 && b <= s0) || (a > s3 && b > s3))) by[nb++] = (uint8_t)i;
        }
        for (s = 0; s < 4 && nb; s++) {        /* (nonzero winding: a body crossing itself stays whole) */
            const float sy = (float)(y + pby) + 0.125f + 0.25f * (float)s;
            float xs[12];
            int8_t ws[12];
            int32_t m = 0, j, w = 0;
            for (e = 0; e < nb && m < 12; e++) {
                const int32_t i = by[e];
                const pt_t *a = &v[i], *b = &v[i + 1 < n ? i + 1 : 0];
                float x;
                int32_t d = 1;
                if ((a->y <= sy) == (b->y <= sy)) continue;
                if (a->y > b->y) d = -1;
                x = a->x + (sy - a->y) * (b->x - a->x) / (b->y - a->y);
                for (j = m++; j > 0 && xs[j - 1] > x; j--) { xs[j] = xs[j - 1]; ws[j] = ws[j - 1]; }
                xs[j] = x;
                ws[j] = (int8_t)d;
            }
            for (j = 0; j + 1 < m; j++) {
                int32_t a, b, ia, ib;
                w += ws[j];
                if (!w) continue;
                a = (int32_t)(fm_clampf(xs[j], 0, 239.9f) * 16.0f);
                b = (int32_t)(fm_clampf(xs[j + 1], 0, 239.9f) * 16.0f);
                if (b <= a) continue;
                ia = a >> 4; ib = b >> 4;
                if (xr < 0) { xl = ia; xr = ia - 1; }
                while (xl > ia) cov[--xl] = 0;
                while (xr < ib + 2) cov[++xr] = 0;
                if (ia == ib) { cov[ia] = (int16_t)(cov[ia] + b - a); cov[ia + 1] = (int16_t)(cov[ia + 1] - (b - a)); }
                else {
                    cov[ia] = (int16_t)(cov[ia] + 16 - (a & 15));
                    cov[ia + 1] = (int16_t)(cov[ia + 1] + (a & 15));
                    cov[ib] = (int16_t)(cov[ib] + (b & 15) - 16);
                    cov[ib + 1] = (int16_t)(cov[ib + 1] - (b & 15));
                }
            }
        }
        for (i = xl, s = 0; i <= xr; i++) {
            s += cov[i];
            if (s >= 64 && a256 >= 255) cv_px[(uint32_t)y * 240u + (uint32_t)i] = whole;
            else if (s) px_mix(i, y, c, (s > 64 ? 64 : s) * a256 >> 6);
        }
    }
}
static void disc(float x, float y, float r, uint16_t c, float al)      /* a smooth dot */
{
    int32_t i, j, x0 = (int32_t)fm_clampf(x - r - 1, 0, 240), x1 = (int32_t)fm_clampf(x + r + 2, 0, 240);
    int32_t y0 = (int32_t)fm_clampf(y - r - 1 - (float)pby, 0, BAND), y1 = (int32_t)fm_clampf(y + r + 2 - (float)pby, 0, BAND);
    const float in = r > .5f ? (r - .5f) * (r - .5f) : 0, out = (r + .5f) * (r + .5f);
    const int32_t all = (int32_t)(al * 256.0f);
    const uint16_t whole = swap16(c);
    for (j = y0; j < y1; j++) {
        const float dy = (float)(j + pby) + .5f - y, dy2 = dy * dy;
        int32_t a = x1, b = x1;          /* what is whole for certain, a .. b, is filled at once */
        if (all >= 255 && dy2 < in) {
            const float half = fm_sqrtf(in - dy2) - .6f;
            if (half > 2) { a = (int32_t)fm_clampf(x - half, 0, 240); b = (int32_t)fm_clampf(x + half, 0, 240); if (b > x1) b = x1; if (a < x0) a = x0; if (b < a) a = b = x1; }
        }
        for (i = x0; i < x1; i++) {
            if (i == a) { for (; i < b; i++) cv_px[(uint32_t)j * 240u + (uint32_t)i] = whole; if (i >= x1) break; }
            const float dx = (float)i + .5f - x, q = dx * dx + dy2;
            if (q < in) px_mix(i, j, c, all);
            else if (q < out) px_mix(i, j, c, (int32_t)(fm_minf(r + .5f - fm_sqrtf(q), 1) * al * 256.0f));
        }
    }
}
static void ring_draw(float x, float y, float r, float w, uint16_t c, float al)
{
    int32_t j, s, y0 = (int32_t)fm_clampf(y - r - 2 - (float)pby, 0, BAND), y1 = (int32_t)fm_clampf(y + r + 3 - (float)pby, 0, BAND);
    const float o = r + w * .5f + .5f, in = fm_maxf(r - w * .5f - .5f, 0);
    for (j = y0; j < y1; j++) {
        float dy = (float)(j + pby) + .5f - y, q = o * o - dy * dy, xo, xi;
        if (q <= 0) continue;
        xo = fm_sqrtf(q);
        q = in * in - dy * dy;
        xi = q > 0 ? fm_sqrtf(q) : 0;
        for (s = -1; s <= 1; s += 2) {
            int32_t a = (int32_t)fm_clampf(s < 0 ? x - xo : x + xi, 0, 239), b = (int32_t)fm_clampf(s < 0 ? x - xi : x + xo, 0, 239);
            for (; a <= b; a++) {
                float dx = (float)a + .5f - x, d;
                if ((dx < 0) != (s < 0)) continue;
                d = w * .5f + .5f - fm_fabsf(fm_sqrtf(dx * dx + dy * dy) - r);
                if (d > 0) px_mix(a, j, c, (int32_t)(fm_minf(d, 1) * al * 256.0f));
            }
        }
    }
}
static void oval(float x, float y, float rx, float ry, uint16_t c)
{
    pt_t p[28];
    int32_t i;
    for (i = 0; i < 28; i++) { const float a = (float)i * (FM_TWO_PI / 28); p[i].x = x + rx * fm_cosf(a); p[i].y = y + ry * fm_sinf(a); }
    poly(p, 28, c, 1);
}
static void stick(float ax, float ay, float bx, float by, float w, uint16_t c)     /* a thick line with round ends */
{
    const float dx = bx - ax, dy = by - ay, q = 0.5f * w * fm_rsqrtf(dx * dx + dy * dy + 1e-6f);
    pt_t p[4];
    p[0].x = ax - dy * q; p[0].y = ay + dx * q; p[1].x = bx - dy * q; p[1].y = by + dx * q;
    p[2].x = bx + dy * q; p[2].y = by - dx * q; p[3].x = ax + dy * q; p[3].y = ay - dx * q;
    poly(p, 4, c, 1);
    disc(ax, ay, w * 0.5f, c, 1);
    disc(bx, by, w * 0.5f, c, 1);
}
