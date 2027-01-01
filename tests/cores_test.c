/* SPDX-License-Identifier: GPL-3.0-only */
/* The engine on two cores: whoever does what, and however long each takes, it must sound the same to the last bit; and no piece may write what another
 * uses (built with -fsanitize=thread that is checked too: a thread stands in for the second core). TOY_CORES: the cores' calls are here.
 *   cores_test [seed]        it prints a sum of all it played.
 *   MODE=1 one core; MODE=2 two, shared out by chance; MODE=3 as 2, and the second gives up half-way (then it need not be the same: only sound) */
#include "toy.h"
#include "plat.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int mode;
static __thread uint32_t core;
static pthread_t th;
static struct { void (*fn)(uint32_t); uint32_t arg; } job;
static uint32_t odd = 5, runs, gone;
static const uint32_t TAKES[4] = {TAKE(60, 0, 90), TAKE(1, 20, MOVE_CUT << 10 | 60), TAKE(0, 90, 50 * 32), TAKE(64, 100, 400)};
static uint32_t rnd(uint32_t n) { odd = odd * 1664525u + 1013904223u; return (odd >> 16) % n; }
static void *run(void *p) { (void)p; core = 1; job.fn(job.arg); return 0; }
int plat_cpu2_on(void) { return mode > 1 && !gone; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (mode < 2 || gone) return 0;
    job.fn = fn; job.arg = arg; runs++;
    return !pthread_create(&th, 0, run, 0);
}
int plat_cpu2_wait(void) { pthread_join(th, 0); if (mode == 3 && runs == 700) { gone = 1; return -1; } return 0; }
uint32_t plat_core(void) { return core; }
uint32_t plat_ticks24(void) { static __thread uint32_t t, s = 77; s = s * 1664525u + 1013904223u; return t += (s >> 16) % 2000u; }    /* (any time at all: so the pieces go here and there) */
static int16_t mem[TOY_ROOM * TOY_NINTH];
static toy_ctl_t c;
static loop_t P[2];
static lane_t lane[TOY_LANES];
static uint16_t line[TOY_LOOPS * TOY_LINE];
static void way(way_t *w, int32_t own, int32_t wild)      /* wild: they want the same memory, and must wait for each other; else each has a third of it */
{
    int32_t i, fx[3];
    for (i = 0; i < 3; i++) do fx[i] = wild || i == own ? (int32_t)rnd(FX_N) : rnd(3) ? FX_NONE : FX_TREM; while (!wild && own == 2 && toy_room(fx[i]) > 2);
    w->mix = 1; w->route = 0;
    for (i = 0; i < 3; i++) { w->route |= TOY_PLACE(i, fx[i], i); w->amount[i] = 0.01f * (float)rnd(100); w->p1[i] = 0.01f * (float)rnd(100); w->p2[i] = 0.01f * (float)rnd(100); }
    w->seq = rnd(65536); w->seq_len = 16; w->seq_beats = .25f; w->seq_amount = rnd(2) ? .8f : 0; w->seq_after = rnd(2);
    w->lfo[0].to = 1 + (int32_t)rnd(T_N - 1); w->lfo[0].wave = (int32_t)rnd(W_N); w->lfo[0].hz = 2; w->lfo[0].depth = .5f;
    w->arp = rnd(4) ? ARP_OFF : ARP_OFF + 1; w->arp_beats = .25f; w->arp_gate = .6f;
}
int main(int n_, char **v)
{
    static own_t own;
    static int32_t o[512], in[512];
    double turn = 0;
    uint64_t sum = 1469598103934665603ull;
    double e = 0;
    int32_t b, i, j, k;
    mode = getenv("MODE") ? atoi(getenv("MODE")) : 1;
    odd = n_ > 1 ? (uint32_t)atoi(v[1]) * 7919u + 5u : 5u;
    toy_init(mem);
    c.cut = .8f; c.v1 = c.v2 = .5f; c.beat_len = 22050; c.env_d = 50; c.held_level = c.you_level = 1; c.loop = P; c.lane = lane; c.line = line; c.play = 1; c.drum_level = .6f; c.beat = 1 << 2 | BEAT_FIRST;
    P[0].n = P[1].n = 3; c.own = &own;
    for (b = 0; b < 3000; b++) {
        if (b % 150 == 0) {
            const int32_t wild = !rnd(4);
            way(&c.way, 0, wild); way(&c.loop_way[0], 1, wild); way(&c.loop_way[1], 2, wild);
            c.sound = (int32_t)rnd(S_N); c.drums = rnd(3) ? (int32_t)rnd(DRUM_N) : DRUM_OWN;
            toy_own_from(&own, (int32_t)rnd(DRUM_OWN)); for (i = 0; i < 6; i++) for (j = 0; j < TOY_STEPS; j++) { own.fine[i][j] = (uint8_t)((rnd(3) ? 0 : rnd(16) << 4) | (rnd(3) ? 0 : rnd(8))); own.chance[i][j / 4] = (uint8_t)(rnd(2) ? 0 : rnd(256)); } own.len[rnd(6)] = (uint8_t)rnd(17); own.sound[rnd(6)] = (uint8_t)(1 + rnd(DRUM_OWN - 1)); own.tune[rnd(6)] = (uint8_t)rnd(25);
            for (i = 0; i < 64; i++) own.hits[rnd(6)][rnd(16)] = (uint8_t)rnd(256), own.shape[rnd(6)][rnd(16)] = (uint8_t)rnd(256); c.room_size = .3f; c.room_at = rnd(2) ? 9 : 0;
            for (j = 0; j < TOY_TRACKS; j++) { c.pan[j] = rnd(2) ? 0 : .01f * (float)((int32_t)rnd(201) - 100); c.wet[j] = rnd(2) ? 0 : .4f; }
            c.via = TOY_VIA(rnd(4), rnd(4), rnd(4));
            for (j = 0; j < 2; j++) {
                c.loop_level[j] = .6f; c.loop_pace[j] = 1; c.loop_as[j] = (heard_t){.v1 = .5f, .v2 = .4f, .cut = .8f, .env_d = 50, .sound = (int32_t)rnd(S_N)};
                P[j].len = 64;
            }
            P[0].gone = P[1].gone = !rnd(3);     /* (no loop: eight notes at once, in two pieces) */
            for (k = 0; k < TOY_LANES; k++) for (i = 0; i < 64; i++) lane[k].cell[i] = (uint8_t)(rnd(3) ? 1 : 40 + rnd(40));
            for (i = 0; i < TOY_LOOPS * TOY_LINE; i++) line[i] = (uint16_t)(rnd(4) ? LINE_OF(rnd(3)) | (rnd(9) ? 0 : LINE_ANEW) | (1600 + rnd(400)) : 0);
            c.fen_by = rnd(2) ? .7f : 0; c.fen_d = 90; c.fen_s = .2f; c.pump = rnd(2) ? .6f : 0; c.split = !rnd(3); c.take = TAKES; c.take_n = 4; c.take_len = 16; c.take_on = !rnd(4);
            c.snap = (int32_t)rnd(2); c.pull = .5f; c.octave = (int32_t)rnd(3) - 1;
        }
        if (b % 40 == 0 || (P[0].gone && b % 40 < 9)) { c.ev[c.ev_w % TOY_EV] = 50 + rnd(30) + 256; c.ev_w++; }
        if (b % 40 == 30) for (i = 50; i < 80; i++) { c.ev[c.ev_w % TOY_EV] = (uint32_t)i; c.ev_w++; if (i % 8 == 7) toy_process(&c, 0, o, 1 + rnd(256)); }
        toy_took(.3f);
        for (i = 0; i < 256; i++) { turn += (b % 200 < 150 ? 200 + 100 * sin(b * .05) : 0) / TOY_SR; turn -= floor(turn); in[2 * i] = in[2 * i + 1] = b % 200 < 150 ? (int32_t)(turn < .3 ? 2500000 : -1100000) : 0; }       /* (the Otamatone) */
        toy_process(&c, b % 600 < 450 ? in : 0, o, 256);
        if (c.split) toy_rest(o, 1, 0, 1, 256);
        for (i = 0; i < 512; i++) { sum = (sum ^ (uint32_t)o[i]) * 1099511628211ull; e += fabs((double)o[i]); }
    }
    printf("%016llx loud %.0f\n", (unsigned long long)sum, e / (3000.0 * 512));
    if (mode > 1) fprintf(stderr, "two cores: %u jobs\n", runs);
    return 0;
}
