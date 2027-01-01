/* SPDX-License-Identifier: GPL-3.0-only */
/* A USB sound card on the port, in felucca-bsp's model of the USB controller (its usb_host_test.c): found, its input
 * read while its output is sent, at 48 and at 44.1 kHz. This tests the logic; it is not a real controller. */
#define main their_main
#include "usb_host_test_card.c"
#undef main
#include <math.h>
static uint8_t card[320];
/* its volumes: unit 10 the headphones' (what the computer sends and the microphone, mixed), listed before what feeds it; 9
 * the microphone's own into that mix, 13 the microphone's to the computer: those two are not ours to touch */
static struct { int no, asked, wrong, mute[3], vol[3], min, max; uint32_t val, idx, wait; } au;
static uint8_t card_no(void) { const uint8_t v = au.no == 1 ? 0x04 : 0x10; return au.no ? v : 0x10; }     /* 1 it refuses (a stall), 2 says nothing */
static int card_set(uint32_t val, uint32_t idx)
{
    au.asked++;
    if (idx != 0x0A00) au.wrong++;
    if (au.no) return 0;
    au.val = val; au.wait = 1;
    return 1;
}
static void card_data(const uint8_t *d)
{
    if (!au.wait) return;
    au.wait = 0;
    if (au.val >> 8 == 1) au.mute[au.val & 3] = d[0];
    else au.vol[au.val & 3] = (int16_t)(d[0] | d[1] << 8);
}
static int card_get(uint32_t rq, uint32_t val, uint32_t idx, uint8_t *to)
{
    const int v = rq == 0x82 ? au.min : au.max;
    au.asked++;
    if (idx != 0x0A00 || val >> 8 != 2) au.wrong++;
    if (au.no) return 0;
    to[0] = (uint8_t)v; to[1] = (uint8_t)(v >> 8);
    return 1;
}
static uint32_t card_cfg(int out, int r48, int out_mps)
{
    static const uint8_t a[] = {9, 2, 0, 0, 3, 1, 0, 0x80, 50, 9, 4, 0, 0, 0, 1, 1, 0, 0, 9, 0x24, 1, 0, 1, 71, 0, 1, 1,
        10, 0x24, 6, 10, 12, 1, 0x01, 0x02, 0x02, 0,                    /* feature 10 of mixer 12: mute on the master, a volume left and right */
        9, 0x24, 3, 6, 2, 3, 0, 10, 0,                                  /* headphones */
        12, 0x24, 2, 1, 1, 1, 0, 2, 3, 0, 0, 0,                         /* from the computer */
        12, 0x24, 2, 2, 1, 2, 0, 1, 0, 0, 0, 0,                         /* the microphone */
        10, 0x24, 6, 9, 2, 1, 0x03, 0, 0, 0, 10, 0x24, 6, 13, 2, 1, 0x03, 0, 0, 0,
        8, 0x24, 4, 12, 2, 1, 9, 2};
    uint32_t n = 0, f = r48 ? 48000u : 44100u;
    memcpy(card, a, sizeof a); n = sizeof a;
    if (out) {
        const uint8_t p[] = {9, 4, 1, 0, 0, 1, 2, 0, 0, 9, 4, 1, 1, 1, 1, 2, 0, 0, 7, 0x24, 1, 1, 1, 1, 0,
            14, 0x24, 2, 1, 2, 2, 16, 2, (uint8_t)f, (uint8_t)(f >> 8), 0, 0x00, 0x77, 0x01, 9, 5, 0x01, 9, (uint8_t)out_mps, 0, 1, 0, 0, 7, 0x25, 1, 1, 0, 0, 0};
        memcpy(card + n, p, sizeof p); n += sizeof p;
    }
    {
        const uint8_t p[] = {9, 4, 2, 0, 0, 1, 2, 0, 0, 9, 4, 2, 1, 1, 1, 2, 0, 0, 7, 0x24, 1, 7, 1, 1, 0,
            11, 0x24, 2, 1, 1, 2, 16, 1, (uint8_t)f, (uint8_t)(f >> 8), 0, 9, 5, 0x82, 5, 100, 0, 1, 0, 0};
        memcpy(card + n, p, sizeof p); n += sizeof p;
    }
    card[2] = (uint8_t)n; card[3] = (uint8_t)(n >> 8);
    return n;
}
static void plug(int out, int r48, int mps)
{
    connect(KBD);
    dev[KBD].cfgd = card; dev[KBD].cfglen = (uint16_t)card_cfg(out, r48, mps);
    host_on();
    assert(enumerate());
    assert(uh.msg == UH_MSG_AUDIO && uh.aud == 1 && uh.aud_r48 == r48);
}
static void fresh(int no, int min, int max) { memset(&au, 0, sizeof au); au.no = no; au.min = min; au.max = max; for (int i = 0; i < 3; i++) { au.mute[i] = 1; au.vol[i] = -9999; } }
static void unplug(void) { line_state = 0; poll_n(20); usb_host_task(fm1_ms); usb_host_switch(0); usb_host_task(fm1_ms); assert(!uh_card_out()); assert(!uh_card_play((int32_t[256]){0}, 128)); }
static void stream(int r48)
{
    static int32_t lr[256];
    static double ph;
    double t = 0, next = 0, err = 0, last = 0, lastd = 0;
    uint32_t pk = 0, frames = 0, quiet = 0, in_ok = 0, k, dry0;
    fresh(0, -127 * 256, r48 ? 0 : -3 * 256);
    plug(1, r48, 200);
    assert(!au.wrong && !au.mute[0] && au.mute[1] && au.vol[0] == -9999);          /* its mute off and its volumes up, and only the headphones' */
    assert(au.vol[1] == (r48 ? 0 : -3 * 256) && au.vol[2] == au.vol[1] && uc_said == 5);
    assert(uc.found && uc.ep == 1 && uc.r48 == r48 && dev[KBD].alt == 1);
    assert(regs[1][24] == 0x11 && regs[1][26] == 0x12);          /* isochronous out to EP1, isochronous in from EP2 */
    k = uc_sent; poll_n(50); assert(uc_sent == k);               /* nothing is sent while the FM-1 plays itself */
    dry0 = uc_dry;
    for (int half = 0; half < 40000; half++, t += 0.5) {         /* 20 s of 2 kHz polls */
        fm1_ms = (uint32_t)(1000 + t);
        while (next <= t) {                                      /* the render, on the audio clock (0.02 % off the USB's) */
            for (int i = 0; i < 128; i++) { ph += 440 / 44117.647; lr[2 * i] = lr[2 * i + 1] = (int32_t)(sin(ph * 2 * M_PI) * 4e6); }
            assert(uh_card_play(lr, 128));
            next += 128 / 44117.647 * 1000 * 1.0002;
        }
        if (!(half & 1)) {                                       /* a USB frame: the packet goes, the card's comes */
            if (regs[1][17] & 1) {
                const int16_t *s = ep_tadr[1];
                uint32_t n = ep_cnt[1] / 4;
                assert(ep_cnt[1] <= 200 && (r48 ? n == 48 : n == 44 || n == 45));
                for (uint32_t i = 0; i < n; i++) {
                    double d = s[2 * i] - last;
                    assert(s[2 * i] == s[2 * i + 1]);
                    if (pk > 100 && fabs(d - lastd) > err) err = fabs(d - lastd);   /* a smooth sine: no jump in its slope */
                    last = s[2 * i]; lastd = d;
                }
                pk++; frames += n; quiet += !s[0] && !s[20];
                regs[1][17] = 0;
            }
            if (regs[1][20] & 0x20) { memset(ep_radr[1], 1, 96); regs[1][22] = 96; regs[1][23] = 0; regs[1][20] = 1; in_ok++; }
        }
        sie_wr(S_INDEX, 1);
        if (half % 3) usb_host_audio_poll(); else usb_poll();
    }
    printf("card at %s: %u packets out, %.0f frames a second, %u in, %u silent, ran dry %u, roughest step %.0f\n",
           r48 ? "48 kHz" : "44.1 kHz", pk, frames / 20.0, in_ok, quiet, uc_dry - dry0, err);
    assert(pk > 19900 && in_ok > 19900 && quiet < 30 && uc_dry == dry0 && err < 80 && uh.run);
    k = uc_sent; assert(!uh_card_play(0, 128)); regs[1][17] = 0; poll_n(20); assert(uc_sent == k && uh.run);   /* back to the FM-1 */
    unplug();
}
int main(void)
{
    uh_play_t p; uint32_t n, i;
    setvbuf(stdout, 0, _IONBF, 0);
    usb_start();
    stream(1); stream(0);
    fresh(0, 0, 40 * 256); plug(1, 1, 200); assert(au.vol[1] == 40 * 256); unplug();
    fresh(1, 0, 0); plug(1, 1, 200); assert(uc.found && uc_said == 15 && au.asked == 7 && !au.wrong); unplug();       /* refuses all: played to all the same */
    fresh(2, 0, 0); plug(1, 1, 200); assert(uc.found && au.asked == 1); unplug();      /* says nothing: asked once */
    plug(0, 1, 0); assert(!uc.found && !uh_card_out()); assert(!uh_card_play((int32_t[256]){0}, 128)); unplug();
    n = card_cfg(1, 1, 100); assert(!uh_parse_play(card, n, 1, &p));       /* too small a packet: not used */
    n = card_cfg(1, 1, 200);
    for (i = 0; i <= n; i++) { uint8_t *q = malloc(i ? i : 1); memcpy(q, card, i); uh_parse_play(q, i, 1, &p); { uh_unit_t u[UH_UNITS]; uint8_t f; uh_parse_units(q, i, &f, u); } free(q); }   /* cut short anywhere */
    puts("sound card in and out: all passed");
    return 0;
}
