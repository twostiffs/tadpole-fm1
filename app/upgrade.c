/* SPDX-License-Identifier: GPL-3.0-only */
/* What v0.0.23 to v0.0.27 kept, made into this one's: their presets had no filter envelope, so each was four bytes shorter. (Older ones' are not read.) tests/upgrade_test.py. */
#define PRE_WAS (sizeof(preset_t) - 4u)
#define SET_WAS (sizeof set - 4u * (NMAX + 1))
static void bytes_up(uint8_t *p, uint32_t from, uint32_t to, uint32_t n) { while (n--) { p[to + n] = p[from + n]; __asm__ volatile("" ::: "memory"); } }        /* (over itself, the last one first; no memmove here) */
static void fen_first(more_t *m) { m->fen[0] = m->fen[2] = m->fen[3] = 0; m->fen[1] = 40; m->on |= ON_FEN; m->mix = 100; }
/* the settings, in place. 1: they are this version's now */
static int from_0127(int32_t got)
{
    uint8_t *const p = (uint8_t *)&set;
    const uint32_t live = __builtin_offsetof(settings_t, pre), was = live - 4u, end = __builtin_offsetof(settings_t, light);
    const uint8_t kind = p[was + NMAX * PRE_WAS + (__builtin_offsetof(settings_t, kind) - end)];
    int32_t k;
    if (got != (int32_t)SET_WAS || set.magic != SET_MAGIC || (kind != 11 && kind != 12)) return 0;
    bytes_up(p, was + NMAX * PRE_WAS, end, sizeof set - end);
    for (k = NMAX - 1; k >= 0; k--) { bytes_up(p, was + (uint32_t)k * PRE_WAS, live + (uint32_t)k * sizeof(preset_t), PRE_WAS); if (k < set.npre) fen_first(&set.pre[k].more); }
    fen_first(&set.more);
    set.kind = KIND;
    return 1;
}
