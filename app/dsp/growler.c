/* SPDX-License-Identifier: GPL-3.0-only */
/* GROWLER, a bass an octave below the key: two saws and a sine, pushed through a mouth. BITE: how hard; MOUTH: shut .. oo .. ah .. ee */
typedef struct { float ph[3], inc[3], g[3], dg[3]; svf_t f[2]; svfc_t c[2]; } growl_t;
static void growl_to(growl_t *q, int32_t k, float g, float dn, int32_t first) { if (first) q->g[k] = g; q->dg[k] = (g - q->g[k]) * dn; }
static inline float growl_turn(growl_t *q, int32_t k) { q->ph[k] += q->inc[k]; if (q->ph[k] >= 1) q->ph[k] -= 1; return q->ph[k]; }
static void growler_block(growl_t *q, float t, int32_t first, float hz, float bite, float mouth_, float dn)
{
    static const float F1[5] = {240, 380, 760, 420, 420}, F2[5] = {520, 850, 1250, 2300, 2300};
    const float m = mouth_ * 2.999f, u = m - (float)(int32_t)m;
    const int32_t z = (int32_t)m;
    int32_t k;
    if (first) { for (k = 0; k < 2; k++) q->f[k].a = q->f[k].b = 0; for (k = 0; k < 3; k++) q->ph[k] = 0; }
    q->inc[0] = hz / TOY_SR; q->inc[1] = 1.004f * hz / TOY_SR; q->inc[2] = 0.5f * hz / TOY_SR;
    svf_set(&q->c[0], F1[z] + (F1[z + 1] - F1[z]) * u, 3.0f + 2 * bite); svf_set(&q->c[1], F2[z] + (F2[z + 1] - F2[z]) * u, 4 + 3 * bite);
    growl_to(q, 0, 0.9f + 5 * bite * bite, dn, first);
    growl_to(q, 1, 0.35f * bite, dn, first);
    growl_to(q, 2, fm_minf(1, 0.45f + 0.6f * bite) * (1 + 0.5f * fm_expf(-t * 12)), dn, first);
}
static inline float growler_at(growl_t *q)
{
    float x, y, p;
    int32_t k;
    for (k = 0; k < 3; k++) q->g[k] += q->dg[k];
    x = saw(growl_turn(q, 0), q->inc[0]) + saw(growl_turn(q, 1), q->inc[1]);
    p = q->ph[0] + q->g[1] * sinp(growl_turn(q, 2)); p -= (float)(int32_t)p; if (p < 0) p += 1; if (p >= 1) p = 0;
    x = sat(q->g[0] * (0.45f * x + 0.8f * sinp(p)));
    y = 0.30f * sinp(q->ph[0]) + q->g[2] * (0.9f * svf_bp(&q->f[0], &q->c[0], x) + 0.75f * svf_bp(&q->f[1], &q->c[1], x)) + 0.10f * x;
    return 1.1f * sat(1.2f * y);
}
