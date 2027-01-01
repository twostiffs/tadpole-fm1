/* SPDX-License-Identifier: GPL-3.0-only */
/* What the simulator's scripts (tests, *.txt) can ask: `expect WHAT N`. */
#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    const char a = what[0], b = what[1];
    const place_t *p = &set.pl[set.sel];
    if (a == 's' && b == 'o') *got = set.sound;              /* sound out heard preset page npre target differs; k1 .. k4; f1 .. f3 */
    else if (a == 'o' && b == 'u') *got = set.out;
    else if (a == 'h' && b == 'e') *got = (int)(st.heard + .5f);
    else if (a == 'p' && b == 'r') *got = set.preset + 1;
    else if (a == 'p' && b == 'a') *got = ui.page;
    else if (a == 'n' && b == 'p') *got = set.npre;
    else if (a == 't' && b == 'h') *got = set.theme;
    else if (a == 'n' && b == 'm') { int32_t k = 0; while (k < NPRE && strcmp(FIRST_NAME[k], name_of(set.preset))) k++; *got = k < NPRE ? k + 1 : names.name[set.preset][0] ? -1 : 0; }        /* nm: the name it shows: which of those it came with; 0 none; -1 another */
    else if (a == 'n' && b == 'o') *got = !is_free(set.sel);
    else if (a == 's' && b == 'y') *got = set.sync;
    else if (a == 'c' && b == 'h') *got = (int)set.chord;
    else if (a == 't' && b == 'a') *got = ui.target + 1;
    else if (a == 'd' && b == 'i') *got = differs();
    else if (a == 'k') *got = b < '3' ? set.v[set.sound][b - '1'] : b == '3' ? set.cut : set.reso;
    else if (a == 'x') *got = b == '1' ? p->amount : p->p[b - '2'];
    else if (a == 'b' && b == 'p') *got = set.tempo;                                                 /* bpm */
    else if (a == 'm' && b == 'b') *got = clk.beat > 0 ? clock_bpm() : 0;                    /* mbpm: the clock's tempo */
    else if (a == 'd' && b == 'v') *got = !is_free(set.sel) && is_time(p->fx, 0) ? div_of(time_of(p)) : -1;
    else if (a == 'm' && b == 's') *got = (int)(ctl.p1[set.sel] * 1000.0f / TOY_SR + .5f);  /* ms: a time as the engine has it */
    else if (a == 'w' && b == 'u') { const uint32_t m = in_use(); *got = (int)((m >> B_FX & 1u) | (m >> B_LFO & 1u) << 1 | (uint32_t)slicing() << 2 | (m >> B_ENV & 1u) << 3 | (m >> B_ARP & 1u) << 4); }
    else if (a == 'w') *got = b == 's' ? set.swing : b == 't' ? set.tune - 50 : b == 'p' ? set.trans - 12 : b == 'v' ? set.hvol : b == 'o' ? set.hoct - 2 :
                              b == 'l' ? set.light : b == 'd' ? set.dark : b == 'x' ? ui.dark : b == 'c' ? set.octave : b == 'r' ? (int)right_side() :
                              b == 'm' ? fx_share : b == 'n' ? set.more.on : boxed() ? ui.down : 0;
                              /* ws swing, wt cents, wp transpose, wv wo the held's, wl light, wd display off, wx it is dark, wc octave, wr the right side's
                               * pictures, wm SELECT's, wn what is on, wu what is in use, wb the box, its button + 1 */
    else if (a == 'e') *got = b > '4' ? set.more.fen[b - '5'] : set.more.env[b - '1'];     /* e1 .. e4; e5 .. e8 the filter's */
    else if (a == 'g') *got = b == 'p' ? (set.more.on & ON_ARP ? arp_way(&set.more) : 0) : b == 'c' ? arp_chord(&set.more) : b == 'r' ? set.more.rate : b == 'o' ? set.more.oct : b == 'l' ? set.more.gate : st.arp;       /* the arp: gp gc (its chord) gr go gl; gn how many played */
    else if (a == 'j') *got = b == 's' ? set.more.scale : b == 'r' ? set.more.root : b == 'p' ? set.more.pull : b == 'o' ? set.more.snap & 1 : st.held;     /* the scale: js jr jp jo; jh notes held */
    else if (a == 'q') *got = b == 'a' ? (set.more.on & ON_SEQ ? set.seq.amount : 0) : b == 'e' ? set.seq.edge : b == 'r' ? set.seq.rate : b == 'l' ? set.seq.len : b == 'f' ? set.seq.after : (int)seq_steps();      /* qa qe qr ql qf qs */
    else if (a == 'A') *got = b == 's' ? (int)acid_get(&set.more) : b == 'k' ? (int)acid_get(&kept[1].p.more) : (int)(ctl.ev[(ctl.ev_w + TOY_EV - 1u) % TOY_EV] >> 9 & 1u);        /* ACID's accents: As yours, a bit a step, Ak loop 2's; Ae the last key event was hard */
    else if (a == 'u' && b == 's' && !what[2]) *got = ui.batt;           /* the battery's picture (BATT_*) */
    else if (a == 'u' && b != 's') { test_bars = b == '-' ? -1 : (int8_t)(b - '0'); *got = 1; }          /* uB 1: from now on plat_battery is B */
    else if (a == 'v' && b == '0') *got = (int)lfos_at(T_V1, T_FX - T_V1);                    /* v0: the LFOs that move the instrument or the filter */
    else if (a == 'v') *got = (int)lfos_at(T_FX + 3 * (b - '1'), 3);      /* v1 .. v3: the LFOs that move this place's effect, a bit each */
    else if (a == 'y') *got = b == 'm' ? save_does() : b == 'i' ? ui.intro != 0 : ui.row;          /* ym what SAVE does: 0 replace 1 new 2 delete; yi the start-up's picture; yr the settings' row */
    else if (a == 'z') {                 /* z 1: your presets 18, 20 and 25 are plain ones, and there are 16 of them at least (the tests of the pages begin there) */
        static const struct { uint8_t at, sound, v[2], cut, reso; place_t fx[TOY_FX]; } P[3] = {
            {0, S_SAX, {50, 0}, 100, 0, {{FX_REVERB, 40, {45, 50}}}},
            {2, S_PANFLUTE, {50, 0}, 100, 0, {{FX_TAPE, 40, {T4(140), 50}}, {FX_REVERB, 50, {65, 50}}}},
            {7, S_SAW, {60, 0}, 62, 35, {{FX_CHORUS, 60, {40, 40}}, {FX_DELAY, 40, {T4(120), 50}}, {FX_REVERB, 40, {55, 50}}}}};
        int32_t i;
        if (set.npre < NPRE + 16) { for (i = 0; i < 16; i++) set.pre[NPRE + i] = FIRST[i]; set.npre = NPRE + 16; }
        for (i = 0; i < 3; i++) {
            preset_t *q = &set.pre[NPRE + P[i].at];
            memset(q, 0, sizeof *q);
            q->sound = P[i].sound; q->octave = 2; memcpy(q->v, P[i].v, 2); memcpy(q->fx, P[i].fx, sizeof q->fx); q->cut = P[i].cut; q->reso = P[i].reso;
            lfo_first(q->lfo); seq_first(&q->seq); more_first(&q->more);
        }
        preset_put(&set.pre[NPRE]); set.preset = NPRE; ui.intro = 0;
        changed();
        *got = 1;
    }
    else if (a == 't' && b != 'a' && b != 'h') {             /* the simple sequencer: to it plays; tt the row, tv its volume; td the beat, tw its reverb, tx the loop REC goes to next, + 1, tr what is there goes as it begins, tf where in it; te REC, tc the beats till then. The loop in hand: tn its steps,
                                                              * tl where in them, tk which notes sound, tp its speed, ty dry, tg free, ts its instrument (-1 empty), tm the knobs that move, a bit each */
        const int32_t q = sq.sel && sq.sel <= TOY_LOOPS ? sq.sel - 1 : 0;
        toy_status(&st);
        *got = b == 'o' ? sq.on != 0 : b == 'w' ? mx.wet[0] : b == 'x' ? rec.next : b == 'r' ? rec.over : b == 'd' ? sq.drums : b == 'v' ? mx.vol[sq.sel] : b == 't' ? sq.sel : b == 'e' ? rec.on : b == 'c' ? count_in(plat_ms()) : b == 'n' ? steps(q) : b == 'p' ? sq.pace[q] : b == 'y' ? kept[q].dry : b == 'g' ? sq.free[q] : b == 's' ? (has_loop(q) ? ctl.loop_as[q].sound : -1) :
               b == 'f' ? (int)st.drum_at : b == 'l' ? (int)st.loop_at[q] : b == 'm' ? sq.loop[q].moved : st.loop_on[q];
    }
    else if (a == 'r' && b >= 'j' && b <= 'l') {             /* rj17 rk17 rl17: the point 17 of its line: the pitch in tenths of a semitone, 0 none; which lane's note; it is played anew there */
        const uint16_t v = sq.line[sq.sel && sq.sel <= TOY_LOOPS ? sq.sel - 1 : 0][clamp(atoi(what + 2), 0, TOY_LINE - 1)];
        *got = b == 'j' ? (int)(line_note(v) * 10 + .5f) : b == 'k' ? line_whose(v) : (v & LINE_ANEW) != 0;
    }
    else if (a == 'r' && b >= 'a' && b <= 'i') {             /* ra17 rb17 rc17: the step 17 of the loop in hand, its first three notes; Rn how many lanes it has; rd17 .. rg17: the knobs there; rh17 ri17: how late the first begins and stops */
        const loop_t *q = &sq.loop[sq.sel && sq.sel <= TOY_LOOPS ? sq.sel - 1 : 0];
        const char *c = what + 2;
        int32_t v = 0;
        while (*c >= '0' && *c <= '9') v = 10 * v + *c++ - '0';
        *got = b == 'h' ? lane(q - sq.loop, 0)->late[v] : b == 'i' ? lane(q - sq.loop, 0)->stop[v] : b < 'd' ? (b - 'a' < q->n ? lane(q - sq.loop, b - 'a')->cell[v] : 0) : q->move[b - 'd'][v];
    }
    else if (a == 'K') *got = knob_to(b - '1');              /* K3 K4: what they turn on the main screen, 0 the filter, else T_* */
    else if (a == 'M') *got = b == 't' ? sq.strip : b == 'u' ? mx.pump : b == 'a' ? mx.pa : b == 'r' ? mx.pr : b == 'h' ? mx.pon : b == 'p' ? *pan_of(sq.strip) : b == 'v' ? *vol_of(sq.strip) : b == 'w' ? *wet_of(sq.strip) : b == 's' ? mx.size : ui.page == PG_MIX;     /* the mixer: Mo the page is up, Mt the strip in hand (0 the drums, the loops, 3 you), its Mp pan, Mv volume, Mw reverb; Ms the reverb's size, Mu PUMP */
    else if (a == 'T' && b == '6') { int32_t q; for (q = 0; q < TOY_LOOPS; q++) sq.loop[q].len = TOY_STEPS; *got = 1; }           /* (T6: both loops to 64 steps, for the tests that need room) */
    else if (a == 'J') *got = b == 'o' ? ui.page == PG_SAVE && ui.jams : b == 'd' ? jam.does : b == 't' ? jam.at + 1 : b == 'u' ? jam.used : b == 'f' ? jam_from : jam.wait;       /* the loops' slots: Jo the page is up, Jd SAVE LOAD DELETE, Jt the slot in hand, Ju those with something, a bit each, Jf the one the loops are from, Jw one that waits for the end of the loop */
    else if (a == 'R') {                 /* the effects' memory: Ru yours and Rl the loops', in ninths; Ro which of yours have none, a bit each; Rt the one that is only looked at; Rs who shares yours, a bit each;
                                          * Rh what is left out as there is too much to do; R7 so much: from now on a block takes 70 % of its time */
        int32_t loops, yours;
        room_used(&loops, &yours);
        toy_status(&st);
        if (b >= '0' && b <= '9') { test_load = 10 * (b - '0'); *got = 1; }
        else *got = b == 'n' ? sq.loop[sq.sel && sq.sel <= TOY_LOOPS ? sq.sel - 1 : 0].n : b == 'u' ? yours : b == 'l' ? loops : b == 'o' ? plan.out : b == 't' ? (trying() ? ui.tried : 0) : b == 's' ? (plan.via[1] == plan.via[0]) | (plan.via[2] == plan.via[0]) << 1 : st.thin;
    }
    else if (a == 'D') {                 /* the drum machine: Do the page is up, Dr the drum in hand, Db the bar; Dx there is a MY BEAT; its Dv volume, Ds sound, Dt tune, Dl length; Dn sixteenths since PLAY; Da7 Dh7 Dg7: how hard the drum in hand is struck at step 7 (0 .. 63), how many times (5 and 6: 3 and 4 SLOW), which way; Dc7 Dw7 Dm7: its CHANCE, WHEN and NUDGE */
        const char *c = what + 2;
        int32_t v = 0, way;
        while (*c >= '0' && *c <= '9') v = 10 * v + *c++ - '0';
        toy_status(&st);
        *got = b == 'o' ? ui.page == PG_DRM : b == 'r' ? dm.row : b == 'b' ? dm.bar + 1 : b == 'x' ? own.on : b == 'v' ? own.vol[dm.row] : b == 's' ? own.sound[dm.row] : b == 't' ? own.tune[dm.row] - OWN_TUNE : b == 'l' ? own.len[dm.row] & 31 : b == 'm' ? own_nudge(&own, dm.row, v) : b == 'c' ? own_get(own.chance[dm.row], v) : b == 'w' ? own_when(&own, dm.row, v) :
               b == 'n' ? st.drum_n : b == 'a' ? beat_level(dm.row, v) : b == 'h' ? 1 + dm_roll(dm.row, v, &way) : (dm_roll(dm.row, v, &way), way);
    }
    else if (a == 'L') {                 /* LONG: Ln how many things are in it, Lo it is on, Lp it plays, Ll its length in sixteenths, Lw it waits for the next round, Lk the padlock shows, Ls how many seconds are left, Lg how many are left, Lu the loops are not in a slot as they are. Lb3: button 3's light: 0 dark, 1 glows, 2 half lit, 3 lit (PLAY 4: red); Lt5: key 5's */
        const char *c = what + 2;
        int32_t v = 0;
        while (*c >= '0' && *c <= '9') v = 10 * v + *c++ - '0';
        *got = b == 'n' ? lng.n : b == 'o' ? lng.on : b == 'p' ? lng_now : b == 'l' ? lng.len : b == 'w' ? lg.begins != 0 : b == 'k' ? plat_ms() < ui.lock_until : b == 's' ? long_minutes() : b == 'g' ? long_left() : b == 'u' ? unsaved :
               b == 't' ? (lamp.keys >> v & 1u ? 3 : (int)(lamp.glows >> v & 1u)) : v == B_PLAY ? (lamp.lit >> B_PLAY & 1u ? 4 : lamp.lit & LED_PLAY_GREEN ? 3 : lamp.glow & (LED_PLAY_GREEN | 1u << B_PLAY) ? 1 : 0) :
               lamp.lit >> v & 1u ? 3 : lamp.half >> v & 1u ? 2 : (int)(lamp.glow >> v & 1u);
    }
    else if (a == 'f') *got = set.pl[b - '1'].fx;
    else if (a == 'l') *got = b == '1' || b == '2' ? set.lfo[b - '1'].to : b == 'a' ? set.lfo[set.lsel].depth : b == 'r' ? set.lfo[set.lsel].rate : b == 's' ? set.lfo[set.lsel].wave & 7 :
                              b == 'f' ? set.lfo[set.lsel].wave >> 3 : (int)(turn_hz(&set.lfo[set.lsel]) * 100 + .5f);     /* l1 l2 targets; la lr ls lf the one in hand; lh its speed in 0.01 Hz */
    else return 0;
    return 1;
}
#endif
