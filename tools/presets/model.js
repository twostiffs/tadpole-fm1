// SPDX-License-Identifier: GPL-3.0-only
// What an FM-1 with TADPOLE keeps (app/settings.c settings_t, app/names.c names_t), as the page handles it: read out of a backup,
// changed, and made into a backup again. No page and no MIDI in here: tests/preset_page_test.mjs runs it against the simulator.
// T: the names and limits of this version, from the source (make_page.py); PB: fm1-base's backup protocol
const TP = (() => {
  const ROOM = 20, V_AT = 64, PL_AT = V_AT + 2 * ROOM, LFO_AT = PL_AT + 12, PSZ = 56, HEAD = LFO_AT + PSZ - 22, KNOBS = 37, MAX = 64, KIND_AT = HEAD + MAX * PSZ + 7, FEWER_AT = KIND_AT + 1, SIZE = HEAD + MAX * PSZ + 10;      // ROOM: instruments (NV_MAX)
  const FEN = 52, FEN_0 = [0, 40, 0, 0], ON_FEN = 32, PSZ_WAS = PSZ - 4, SIZE_WAS = SIZE - 4 * (MAX + 1);      // the filter's envelope in a preset, and as it begins: to v0.0.27 there was none
  const NSIZE = 4 + MAX * 18, NAME_AT = 4 + MAX * 4, NLEN = 14, NAMES_MAGIC = 0x54414E31;
  const OBJ_SETTINGS = 0, OBJ_NAMES = 2, OBJ_JAM = 3, JAMS = T.jams, OBJ_LONG = OBJ_JAM + JAMS;
  // a jam (app/jams.c jam_t): its head (name, instruments, beat, volumes, swing, tempo), what each loop was played with, the loops, their six lanes
  const JAM_MAGIC = 0x324A4154, JAM_WAS = 0x314A4154, GREW = 20, HEARD = 52, J_SET = 28, J_SETSZ = HEARD + PSZ + 8, J_REST = HEARD + PSZ, J_LOOP = J_SET + 2 * J_SETSZ, J_LOOPSZ = 260, J_LANE = J_LOOP + 2 * J_LOOPSZ, J_LANESZ = 192, J_OLD = J_LANE + 6 * J_LANESZ, J_PLAIN = J_OLD + 4, J_PUMP = J_OLD + 2, J_ID = J_OLD + 3, OWN_SZ = 796, J_SIZE = J_PLAIN + OWN_SZ, J_0125 = J_PLAIN + 316, J_FULL = J_SIZE + 1024, POINTS = 4;      // (J_SIZE: with a beat of one's own, app/dsp/toy.h own_t; J_0125: that as v0.0.25 had it, without CHANCE, WHEN and NUDGE; J_OLD: from before there was a mixer)
  // and J_FULL: with the Otamatone's pitch too, a line for each loop, POINTS a step, 16 bits each (toy.h TOY_LINE)
  // its LONG (app/ways.c long_t): another object, with the same number in it (J_ID); nobody's business here but when it is sent: 0
  const LONG_MAGIC = 0x314C4154, L_ID = 6, L_ON = 7, L_LEN = 8, L_PRE = 12, L_SHARE = L_PRE + PSZ, L_VOL = L_SHARE + 1, L_WET = L_SHARE + 2, L_PAN = L_SHARE + 4, L_EV = L_SHARE + 8, LONG_MOST = 940;
  const EXT_JAM = "tadloop";
  const EXT_ONE = "tadpole", EXT_ALL = "tadpoles";
  const bad = (m) => Object.assign(new Error(m), { code: "file" });
  const i32 = (b, o) => b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24;
  const put32 = (b, o, v) => { b[o] = v; b[o + 1] = v >>> 8; b[o + 2] = v >>> 16; b[o + 3] = v >>> 24; };
  const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
  const mark = (p) => { let h = 2166136261; for (const v of p) h = Math.imul(h ^ v, 16777619); return h >>> 0; };

  // a name as the FM-1 can show it: capitals, digits and signs, 14 of them at most
  const name = (s) => String(s).normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/ß/g, "SS").toUpperCase()
    .replace(/[^ -_]/g, "").slice(0, NLEN);

  // a preset's bytes: are they one this version can play (settings.c preset_ok)
  function ok(p) {
    if (p.length !== PSZ) return false;
    const upto = (o, n, most) => { for (let i = 0; i < n; i++) if (p[o + i] > most) return false; return true; };
    if (p[0] >= T.sounds.length || p[1] > 4 || !upto(2, 2, 100) || !upto(19, 2, 100) || p[21] > 7) return false;
    for (let o = 4; o < 16; o += 4) if (p[o] >= T.effects.length || p[o + 1] > 100 || p[o + 2] > (T.timed.includes(p[o]) ? T.times - 1 : 100) || p[o + 3] > 100) return false;
    for (let o = 22; o < 30; o += 4) if (p[o] >= T.targets || p[o + 1] > 100 || p[o + 3] > 15 || (p[o + 3] & 7) >= T.waves || p[o + 2] > (p[o + 3] & 8 ? 100 : T.turns - 1)) return false;
    if (!upto(32, 2, 100) || p[34] >= T.steps || p[35] < 1 || p[35] > 16 || p[36] > 1) return false;
    for (const to of [p[KNOBS] & 15, p[KNOBS] >> 4]) if (to && (to < 5 || to > T.targets - 3)) return false;      // (an effect's setting: T_FX .. T_SEQ - 1)
    const way = p[42] & 7 | p[42] >> 7 << 3;
    if (!upto(38, 4, 100) || way < 1 || way >= T.arps || (p[42] >> 3 & 15) >= T.chords || p[43] >= T.arpSpeeds || p[44] < 1 || p[44] > 3 || p[45] < 10 || p[45] > 100) return false;
    if (p[46] >= T.scales || p[47] > 11 || p[48] > 100 || p[51] & 64 || !upto(FEN, 4, 100)) return false;
    const chord = p[16] | p[17] << 8 | p[18] << 16;
    for (let k = 0; k < 4; k++) if ((chord >> 5 * k & 31) > T.keys) return false;
    return !(chord >> 20);
  }
  // ACID's accents: the 16 steps of a bar, a bit each (settings.c acid_get)
  const ACID = T.sounds.indexOf("ACID"), acid = (p) => T.accents ^ (p[50] ^ 100 | p[49] >> 1 << 8 | p[51] >> 7 << 15);
  function acidSet(p, steps) { const x = steps ^ T.accents; p[50] = x & 255 ^ 100; p[49] = p[49] & 1 | (x >> 8 & 127) << 1; p[51] = p[51] & 127 | x >> 15 << 7; }
  // what is in it, in words: the instrument, the effects that are on, and the arpeggio, slicer and LFOs
  function sound(p) { return T.sounds[p[0]]; }
  function used(p) {
    const on = p[51], out = [];
    if (on & 1) for (let o = 4; o < 16; o += 4) if (p[o] && p[o + 1]) out.push(T.effects[p[o]]);
    if (on & 16) out.push("ARP");
    if (on & 4 && p[32]) out.push("SLICER");
    if (on & 2 && ((p[22] && p[23]) || (p[26] && p[27]))) out.push("LFO");
    return out;
  }

  // a jam's bytes: can this version play it (app/jams.c jam_ok)
  function jamOk(b) {
    if (![J_FULL, J_SIZE, J_0125, J_PLAIN, J_OLD].includes(b.length) || i32(b, 0) !== JAM_MAGIC) return false;
    const v = new DataView(b.buffer, b.byteOffset, b.length), tempo = v.getInt16(26, true);
    if (![18, 19].every((o) => b[o] < T.sounds.length || b[o] === 255) || b[20] >= T.beats.length || [21, 22, 23, 24, 25].some((o) => b[o] > 100) || tempo < T.tempo[0] || tempo > T.tempo[1]) return false;
    const pan = (v) => v > 100 && v < 156;                 // (-100 .. 100 in a byte: not one)
    if (b.length !== J_OLD && (pan(b[J_OLD]) || b[J_OLD + 1] > 101 || b[J_PUMP] > 100)) return false;
    const own = b.length >= J_0125 && b[J_PLAIN + 314], OWN = T.beats.length - 1;       // MY BEAT, the last of the beats
    if (own) {
      const o = J_PLAIN + 288, six = [0, 1, 2, 3, 4, 5];
      if (own !== 1 || b[J_PLAIN + 315] > 1 || b[J_PLAIN + 313] >= OWN || six.some((j) => !b[o + j] || b[o + j] >= OWN || b[o + 6 + j] > 100 || b[o + 12 + j] > 24 || (b[o + 18 + j] & 31) > 16 || b[o + 18 + j] >> 5 > 3)) return false;
    } else if (b[20] === OWN) return false;
    const n = [0, 1].map((q) => b[J_LOOP + q * J_LOOPSZ + 3]);
    if (n[0] > 5 || n[1] > 5 || n[0] + n[1] > 6) return false;
    for (let q = 0; q < 2; q++) {
      const o = J_SET + q * J_SETSZ, f = (k) => v.getFloat32(o + 4 * k, true), upto = (k, most) => f(k) >= 0 && f(k) <= most, r = o + J_REST, from = v.getInt16(r + 4, true);
      if (![0, 1, 2, 3, 6, 11, 12].every((k) => upto(k, 1)) || ![4, 5, 7, 9, 10].every((k) => upto(k, 59999)) || v.getUint32(o + 32, true) >= T.sounds.length) return false;
      if (!ok(b.slice(o + HEARD, r)) || b[r] > 100 || b[r + 1] >> 1 > 100 || b[r + 2] >= T.paces || b[r + 3] > (q ? 1 : 7) || pan(b[r + 6]) || b[r + 7] > 100 || from < 0 || from > 511) return false;
    }
    for (let k = 0; k < 6; k++) for (let i = 0; i < 64; i++) { const v = b[J_LANE + k * J_LANESZ + i]; if (v > 127 && (v & 127) < 2) return false; }
    for (let i = J_SIZE + 1; i < b.length; i += 2) if (b[i] >> 5 > 6) return false;
    return true;
  }
  // a preset, and a slot, from v0.0.27 or before, as this version has them (app/upgrade.c fen_first, app/jams.c jam_was, app/dsp/drums.c toy_own_new)
  function grown(p) { const q = new Uint8Array(PSZ); q.set(p); q[50] = 100; q[51] |= ON_FEN; q.set(FEN_0, FEN); return q; }
  function newer(b) {
    const SET = J_SETSZ - GREW, LOOP = J_LOOP - 2 * GREW;
    if (i32(b, 0) !== JAM_WAS || b.length < LOOP) return b;
    const w = new Uint8Array(b.length + 2 * GREW);
    w.set(b.subarray(0, J_SET)); put32(w, 0, JAM_MAGIC); w.set(b.subarray(LOOP), J_LOOP);
    for (const q of [0, 1]) {
      const a = J_SET + q * SET, o = J_SET + q * J_SETSZ, as = HEARD - 16;
      w.set(b.subarray(a, a + as), o); w.set(T.fenRest, o + as); w.set(grown(b.subarray(a + as, a + as + PSZ_WAS)), o + HEARD); w.set(b.subarray(a + as + PSZ_WAS, a + SET), o + J_REST);
    }
    if (w.length >= J_PLAIN) w[J_PUMP] = w[J_ID] = 0;
    if (w.length >= J_0125 && w[J_PLAIN + 314] && !w[J_PLAIN + 315]) { const o = w.subarray(J_PLAIN); o[315] = 1; for (let j = 0; j < 6; j++) for (let i = 0; i < STEPS; i++) if (!two(o, 96, j, i) || two(o, 192, j, i) > 2) setTwo(o, 192, j, i, 0); }
    return w;
  }
  // a LONG's bytes (app/jams.c long_ok)
  function longOk(b) {
    const n = b[4] | b[5] << 8, len = b.length >= L_EV ? i32(b, L_LEN) : 0, pan = b[L_PAN];
    if (b.length !== L_EV + 4 * n || i32(b, 0) !== LONG_MAGIC || !n || n > LONG_MOST || b[L_ON] > 1 || len < 1 || len > 65536 || !ok(b.slice(L_PRE, L_SHARE)) || [L_SHARE, L_VOL, L_WET].some((o) => b[o] > 100) || (pan > 100 && pan < 156)) return false;
    for (let o = L_EV; o < b.length; o += 4) { const v = i32(b, o) >>> 0; if (v >>> 25 === 1 && ((v >>> 10 & 7) >= 4 || (v & 1023) > 100)) return false; }
    return true;
  }
  const jamSounds = (b) => [b[18], b[19]].filter((k) => k !== 255).map((k) => T.sounds[k]);
  const jamBeat = (b) => `${T.beats[b[20]]} ${b[26] | b[27] << 8}`;
  const jamSteps = (b) => [0, 1].filter((q) => b[18 + q] !== 255).map((q) => { const n = b[J_LOOP + q * J_LOOPSZ]; return n === 16 || n === 32 ? n : 64; }).join(" and ");
  const jamOf = (b, long = null) => { const t = b.slice(4, 4 + NLEN), end = t.indexOf(0); if (long) long[L_ID] = 0; if (b.length > J_ID) b[J_ID] = 0; return { data: b, name: name(String.fromCharCode(...(end < 0 ? t : t.slice(0, end)))), long }; };
  function jamBytes(q) { const b = Uint8Array.from(q.data), t = name(q.name).trim(); b.fill(0, 4, 4 + NLEN); for (let i = 0; i < t.length; i++) b[4 + i] = t.charCodeAt(i); return b; }

  // the built-in presets: always this version's and always first, yours after them. With more than 47 of yours the last ones have no room
  // and are not there, till some of yours are deleted (app/names.c settle). An entry with `fixed` is one of them, and is not to be changed
  const bytes = (h) => Uint8Array.from(h.match(/../g), (x) => parseInt(x, 16));
  const table = (k) => T.builtIn[k].map((q) => ({ data: bytes(q.data), name: q.name })), FIRST = table("now");
  function settle(list) {
    const own = list.filter((q) => !q.fixed), there = list.filter((q) => q.fixed), n = Math.min(FIRST.length, MAX - own.length);
    return [...FIRST.slice(0, n).map((q, k) => there[k] || { ...q, was: -1, fixed: true }), ...own];
  }
  const fixed = (list) => list.filter((q) => q.fixed).length;

  // what v0.0.23 to v0.0.27 kept (KIND 11 and 12), made into this version's (app/upgrade.c from_0127). Older ones are not read
  const KIND_WAS = 11, known = (v) => v >= KIND_WAS && v <= T.kind, sizeOf = (kind) => kind < 13 ? PSZ_WAS : PSZ;
  function wider(s) {
    const w = new Uint8Array(SIZE), live = HEAD - 4, end = live + MAX * PSZ_WAS;
    w.set(s.subarray(0, live)); w[LFO_AT + 51 - 22] |= ON_FEN; w[LFO_AT + 50 - 22] = 100; w.set(FEN_0, HEAD - 4);
    for (let k = 0; k < i32(s, 36) && k < MAX; k++) w.set(grown(s.subarray(live + k * PSZ_WAS, live + (k + 1) * PSZ_WAS)), HEAD + k * PSZ);
    w.set(s.subarray(end), HEAD + MAX * PSZ);
    w[KIND_AT] = T.kind;
    return w;
  }

  // what plays, as a preset; and a preset, as what plays
  function plays(s) {
    const p = new Uint8Array(PSZ), v = V_AT + 2 * i32(s, 4), c = i32(s, 48);
    p.set([i32(s, 4), i32(s, 8) + 2, s[v], s[v + 1]]); p.set(s.subarray(PL_AT, PL_AT + 12), 4);
    p.set([c, c >> 8, c >> 16, i32(s, 40), i32(s, 44), i32(s, 32)], 16); p.set(s.subarray(LFO_AT, HEAD), 22);
    return p;
  }
  function play(s, p) {
    put32(s, 4, p[0]); put32(s, 8, p[1] - 2);
    s[V_AT + 2 * p[0]] = p[2]; s[V_AT + 1 + 2 * p[0]] = p[3];
    s.set(p.subarray(4, 16), PL_AT); put32(s, 48, p[16] | p[17] << 8 | p[18] << 16);
    put32(s, 40, p[19]); put32(s, 44, p[20]); put32(s, 32, p[21]); put32(s, 20, 0);
    s.set(p.subarray(22), LFO_AT);
  }

  // a backup image -> { settings, list: [{ data, name, was, fixed }], at }: `was`: where it stands on the FM-1; `at`: the one that plays
  function open(image) {
    const objs = PB.parse(image).objs, get = (n) => (objs.find((o) => o.obj === n) || { data: [] }).data;
    let s = Uint8Array.from(get(OBJ_SETTINGS));
    const r = get(OBJ_NAMES);
    const old = s.length === SIZE_WAS && [11, 12].includes(s[SIZE_WAS - 3]);
    if (old) s = wider(s);
    if (s.length !== SIZE || s[KIND_AT] !== T.kind) throw bad("These presets are from another version of Tadpole. Install the newest one and try again.");
    const n = i32(s, 36), at = i32(s, 16), first = FIRST.length - s[FEWER_AT];     // first: so many built-in ones
    if (n < 1 || n > MAX || at < 0 || at >= n || first < 0 || first > n) throw bad("This backup is damaged.");
    const named = r.length === NSIZE && i32(r, 0) === NAMES_MAGIC;
    let list = [], now = null, fresh = false;    // now: the one that plays; fresh: with nothing turned since
    for (let k = 0; k < n; k++) {
      const data = s.slice(HEAD + k * PSZ, HEAD + (k + 1) * PSZ);
      if (!ok(data)) throw bad(`This backup is damaged (preset ${k + 1}).`);
      const t = named ? r.slice(NAME_AT + k * NLEN, NAME_AT + (k + 1) * NLEN) : [], end = t.indexOf(0);
      const q = { data, name: name(String.fromCharCode(...(end < 0 ? t : t.slice(0, end)))), was: k };
      if (k === at) { fresh = same(plays(s), data); now = k < first ? { fixed: k } : q; }
      if (k >= first) list.push(q);
    }
    list = settle(list);
    const here = now.fixed === undefined ? list.indexOf(now) : now.fixed < fixed(list) ? now.fixed : 0;
    if (now.fixed !== undefined && fresh) play(s, list[here].data);
    list.forEach((q, k) => { q.was = k; });
    s[FEWER_AT] = FIRST.length - fixed(list); put32(s, 16, here); put32(s, 36, list.length);
    // the loops' slots, each with its LONG. One that is damaged is left out
    const jams = Array.from({ length: JAMS }, (_, k) => {
      const b = newer(Uint8Array.from(get(OBJ_JAM + k))), l = Uint8Array.from(get(OBJ_LONG + k));
      return jamOk(b) ? jamOf(b, b[J_ID] && b.length > J_ID && longOk(l) && l[L_ID] === b[J_ID] ? l : null) : null;
    });
    return { settings: s, list, at: here, jams, old: old || image[4] < PB.VERSION };       // (old: from an earlier version)
  }
  // and back: the settings with this list of presets in them, as a backup image. The preset that plays is still that one, wherever it
  // stands now; if it is gone, the one in its place plays
  function make({ settings, list, at, jams = [] }) {
    const s = Uint8Array.from(settings), r = new Uint8Array(NSIZE), n = list.length;
    if (n < 1 || n > MAX || !list.every((q) => ok(q.data)) || !settle(list).every((q, k) => q === list[k] && (!q.fixed || (same(q.data, FIRST[k].data) && q.name === FIRST[k].name)))) throw bad("These presets can't be sent.");
    let now = list.findIndex((q) => q.was === at);
    if (now < 0) {
      now = Math.min(at, n - 1);
      play(s, list[now].data);
    }
    put32(s, 16, now); put32(s, 36, n); s[KIND_AT] = T.kind; s[FEWER_AT] = FIRST.length - fixed(list);
    s.fill(0, HEAD, HEAD + MAX * PSZ);
    put32(r, 0, NAMES_MAGIC);
    list.forEach((q, k) => {
      s.set(q.data, HEAD + k * PSZ);
      put32(r, 4 + 4 * k, mark(q.data));
      const t = name(q.name).trim();
      for (let i = 0; i < t.length; i++) r[NAME_AT + k * NLEN + i] = t.charCodeAt(i);
    });
    const parts = [[OBJ_SETTINGS, s], [OBJ_NAMES, r]];
    const longs = [];
    for (let k = 0; k < JAMS; k++) {
      const q = jams[k], b = q ? jamBytes(q) : new Uint8Array(0), l = q && q.long ? Uint8Array.from(q.long) : new Uint8Array(0);
      if (q && (!jamOk(b) || (l.length && !longOk(l)))) throw bad("These loops can't be sent.");
      if (b.length > J_ID) b[J_ID] = l.length ? k + 1 : 0;
      if (l.length) l[L_ID] = k + 1;
      parts.push([OBJ_JAM + k, b]); longs.push([OBJ_LONG + k, l]);
    }
    parts.push(...longs);
    const image = new Uint8Array(16 + parts.reduce((n, [, d]) => n + 8 + d.length, 0) + 4);
    PB.MAGIC.forEach((c, i) => { image[i] = c; });
    image[4] = PB.VERSION; image[6] = parts.length;
    put32(image, 12, PB.crc32(image, 0, 12));
    let o = 16;
    for (const [obj, d] of parts) {
      image[o] = obj; image[o + 2] = d.length; image[o + 3] = d.length >> 8;
      put32(image, o + 4, PB.crc32(d));
      image.set(d, o + 8);
      o += 8 + d.length;
    }
    put32(image, o, PB.crc32(image, 0, o));
    return image;
  }
  // do two hold the same presets, in the same places, under the same names
  const alike = (a, b) => a.length === b.length && a.every((q, k) => same(q.data, b[k].data) && q.name === b[k].name);

  const alikeJams = (a, b) => !a === !b && (!a || a.every((q, k) => !q === !b[k] && (!q || (same(jamBytes(q), jamBytes(b[k])) && same(q.long || [], b[k].long || [])))));

  // a jam as a file, and back
  const hex = (d) => [...d].map((v) => v.toString(16).padStart(2, "0")).join("");
  const unhex = (h) => Uint8Array.from(h.match(/../g) || [], (x) => parseInt(x, 16)), isHex = (t) => typeof t === "string" && /^([0-9a-f]{2})*$/i.test(t);
  const oneJam = (q) => JSON.stringify({ tadpole: "loop", version: 7, name: name(q.name).trim(), loop: hex(jamBytes(q)), ...(q.long && { long: hex(q.long) }) }, null, 1) + "\n";
  function fromOneJam(text) {
    let j = null;
    try { j = JSON.parse(text); } catch (_) { /* none */ }
    if (!j || j.tadpole !== "loop" || typeof j.loop !== "string") throw bad("This is not a Tadpole loop.");
    if (![1, 2, 3, 4, 5, 6, 7].includes(j.version)) throw bad("This loop is from a newer Tadpole. Update yours first.");
    const data = isHex(j.loop) ? newer(unhex(j.loop)) : [], long = j.long === undefined ? null : isHex(j.long) ? unhex(j.long) : [];
    if (!jamOk(data) || (long && !longOk(long))) throw bad("This loop is damaged.");
    return { ...jamOf(data, long), name: name(typeof j.name === "string" ? j.name : "").trim() };
  }

  // a jam to be edited: what the editor shows of it, and its bytes, of which all it does not show stays as it was (recorded timing, the mixer, the speed ...).
  // A note: a the step it begins at, l its length (past the end it goes on from the beginning), n its pitch; late and stop, as recorded (app/dsp/toy.h lane_t);
  // k: the lane it is in; c: how the Otamatone went, POINTS a step from its first on: 32nds of a semitone from n, null: not known there; g: it went on into this one from the note before (both only
  // where there is such a line). f: ACID, its accent is the other way round than its step has it (toy.h CELL_TURNED). as: what the FM-1 makes of the preset (heard_t); own: MY BEAT, or null
  const LANES = 6, STEPS = 64, NONE = 255, TO_NEXT = 255, eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  const laneAt = (q, k) => J_LANE + (q ? LANES - 1 - k : k) * J_LANESZ;
  // PUMP's ATTACK, RELEASE and whom, in the bits beside a loop's `dry` and `free` (app/jams.c pump_rel): all 0 is 0, 50 and ALL
  const DRY0 = J_SET + J_REST + 1, DRY1 = DRY0 + J_SETSZ, FREE0 = DRY0 + 2;
  const jamLen = (b, q) => { const n = b[J_LOOP + q * J_LOOPSZ]; return n === 16 || n === 32 ? n : STEPS; };
  function notesOf(b, q) {
    const len = jamLen(b, q), out = [];
    for (let k = 0; k < b[J_LOOP + q * J_LOOPSZ + 3]; k++) {
      const o = laneAt(q, k), cell = b.subarray(o, o + len), late = o + STEPS, stop = late + STEPS;
      for (let a = 0; a < len; a++) if (cell[a] > 1) {
        let l = 1;
        while (l < len && cell[(a + l) % len] === 1) l++;
        const x = { a, l, n: cell[a] & 127, ...(cell[a] > 127 && { f: 1 }), late: b[late + a], stop: b[stop + (a + l - 1) % len], k }, line = J_SIZE + q * 2 * POINTS * STEPS;
        if (b.length === J_FULL) {
          const c = Array.from({ length: POINTS * l }, (_, i) => { const at = line + 2 * ((POINTS * a + i) % (POINTS * len)), v = b[at] | b[at + 1] << 8; return v >> 13 === k + 1 ? v : 0; }), first = c.find((v) => v);
          if (first) { x.c = c.map((v) => v ? (v & 0xFFF) - 32 * x.n : null); x.g = !(first & 0x1000); }
        }
        out.push(x);
      }
    }
    return out;
  }
  function moveOf(b, q) {                  // the four knobs' moves: a value a step, 255 where the knob rests
    const o = J_LOOP + q * J_LOOPSZ;
    return [0, 1, 2, 3].map((k) => Array.from({ length: STEPS }, (_, i) => b[o + 1] >> k & 1 && b[o + 4 + k * STEPS + i] <= 100 ? b[o + 4 + k * STEPS + i] : NONE));
  }
  const ownOf = (b) => { if (b.length < J_0125 || !b[J_PLAIN + 314]) return null; const w = new Uint8Array(OWN_SZ); w.set(b.subarray(J_PLAIN)); w[312] = 0; return [...w]; };
  // LONG, as the page has it: its bytes, and what can be changed there
  const longRead = (l) => l ? { raw: hex(l), on: l[L_ON], vol: l[L_VOL], len: i32(l, L_LEN), pre: [...l.subarray(L_PRE, L_SHARE)], things: l[4] | l[5] << 8 } : null;
  // what is in LONG, to be looked at (app/dsp/toy.h TAKE_*): its notes [from, until, note] and the Otamatone's lines [[at, pitch] ...], in sixteenths
  function longNotes(l) {
    const b = unhex(l.raw), n = b[4] | b[5] << 8, notes = [], lines = []; let at = 0, line = null;
    for (let i = 0; i < n; i++) {
      const v = i32(b, L_EV + 4 * i) >>> 0, what = v >>> 25, low = v & 8191; at += v >>> 13 & 4095;
      const t = at / 32;
      if (what > 1) notes.push([t, t + Math.max(1, (low & 4095) * (low & 4096 ? 16 : 1)) / 32, what]);
      else if (!what && !(low & 4096)) { if (!low) { if (line) line.push([t, line[line.length - 1][1]]); line = null; } else { if (!line) lines.push(line = []); line.push([t, low / 32]); } }
    }
    if (line) line.push([l.len, line[line.length - 1][1]]);
    return { notes, lines };
  }
  const longWrite = (l) => { if (!l) return null; const b = unhex(l.raw); b[L_ON] = l.on; b[L_VOL] = l.vol; return b; };
  function jamRead({ data, name: t, long = null }) {
    const b = Uint8Array.from(data), v = new DataView(b.buffer);
    return { name: t, bpm: v.getInt16(26, true), beat: b[20], dv: b[22], pump: b[J_PUMP] || 0, pumpA: b[DRY0] >> 1, pumpR: ((b[DRY1] >> 1) + 50) % 101, pumpOn: b[FREE0] >> 1, long: longRead(long), own: ownOf(b), raw: hex(b),
      loops: [0, 1].map((q) => { const s = J_SET + q * J_SETSZ; return { as: [...b.subarray(s, s + HEARD)], pre: [...b.subarray(s + HEARD, s + HEARD + PSZ)], pace: b[s + J_REST + 2], len: jamLen(b, q), vol: b[23 + q], notes: notesOf(b, q), move: moveOf(b, q) }; }) };
  }
  // notes into lanes: each where it was, if it can be; null: more than five at once
  function lanesOf(notes, len, kept = true) {
    const out = [], full = [], free = (k, n) => { for (let i = 0; i < n.l; i++) if (full[k][(n.a + i) % len]) return false; return true; };
    const put = (k, n) => { for (let i = 0; i < n.l; i++) full[k][(n.a + i) % len] = 1; out[k].push(n); }, open = () => { out.push([]); full.push(new Uint8Array(len)); };
    const rest = [], all = notes.filter((n) => n.a < len).sort((x, y) => x.a - y.a || x.n - y.n);
    for (const n of all) { if (!kept || n.k === undefined) { rest.push(n); continue; } while (out.length <= n.k) open(); if (free(n.k, n)) put(n.k, n); else rest.push(n); }
    for (const n of rest) { let k = out.findIndex((_, i) => free(i, n)); if (k < 0) { k = out.length; open(); } put(k, n); }
    while (out.length && !out[out.length - 1].length) out.pop();
    if (kept && out.length > 1) { const b = lanesOf(notes, len, false); if (b.length < out.length) return b; }
    return out;
  }
  const fits = (loops) => { const n = loops.map((l) => lanesOf(l.notes, l.len).length); return n[0] < LANES && n[1] < LANES && n[0] + n[1] <= LANES; };
  function jamWrite(j) {
    let b = unhex(j.raw);
    const was = jamRead({ data: b, name: j.name });
    if (!eq({ ...j, id: 0, raw: 0, long: 0 }, { ...was, id: 0, raw: 0, long: 0 })) {
      if (b.length < J_PLAIN) { const w = new Uint8Array(J_PLAIN); w.set(b); b = w; }                  // (its mixer's bytes 0: then the reverb is as long as it was)
      if (!eq(j.own, was.own)) { const w = new Uint8Array(b.length === J_FULL ? J_FULL : j.own ? J_SIZE : J_PLAIN); w.set(b.subarray(0, J_PLAIN)); if (j.own) w.set(j.own, J_PLAIN); if (b.length === J_FULL) w.set(b.subarray(J_SIZE), J_SIZE); b = w; }
      b[26] = j.bpm; b[27] = j.bpm >> 8; b[20] = j.beat; b[22] = j.dv; b[J_PUMP] = j.pump;
      b[DRY0] = b[DRY0] & 1 | j.pumpA << 1; b[DRY1] = b[DRY1] & 1 | (j.pumpR + 51) % 101 << 1; b[FREE0] = b[FREE0] & 1 | j.pumpOn << 1;
      j.loops.forEach((l, q) => {
        const o = was.loops[q], at = J_LOOP + q * J_LOOPSZ, set = J_SET + q * J_SETSZ;
        b[23 + q] = l.vol;
        if (!eq(l.pre, o.pre)) { b.set(l.as, set); b.set(l.pre, set + HEARD); b[set + J_REST] = 100; b[set + J_REST + 1] &= 254; }           // (all of its sound: share, dry)
        if (l.len !== o.len || !eq(l.move, o.move)) { b[at + 1] = l.move.reduce((m, v, k) => m | (v.slice(0, l.len).some((x) => x <= 100) ? 1 << k : 0), 0); l.move.forEach((v, k) => b.set(v, at + 4 + k * STEPS)); }
        b[at] = l.len;
      });
      if (j.loops.some((l, q) => l.len !== was.loops[q].len || !eq(l.notes, was.loops[q].notes))) {           // (the lanes are both loops' together: written anew)
        b.fill(0, J_LANE, J_LANE + LANES * J_LANESZ);
        const line = new Uint8Array(1024); let any = 0;
        j.loops.forEach((l, q) => {
          const at = J_LOOP + q * J_LOOPSZ, lanes = lanesOf(l.notes, l.len);
          b[at + 3] = lanes.length; b[at + 2] = lanes.length ? 0 : 1;
          lanes.forEach((ns, k) => { const o = laneAt(q, k); for (const n of ns) { for (let i = 1; i < n.l; i++) b[o + (n.a + i) % l.len] = 1; b[o + n.a] = n.n | (n.f && l.pre[0] === ACID ? 128 : 0); b[o + STEPS + n.a] = n.late || 0; b[o + 2 * STEPS + (n.a + n.l - 1) % l.len] = n.stop || 0; } });
          lanes.forEach((ns, k) => { for (const n of ns) if (n.c) { let first = 1; n.c.slice(0, POINTS * n.l).forEach((c, i) => {
            if (c === null) return;
            const at = 2 * (q * POINTS * STEPS + (POINTS * n.a + i) % (POINTS * l.len)), v = k + 1 << 13 | (first && !n.g ? 0x1000 : 0) | Math.max(1, Math.min(0xFFF, c + 32 * n.n));
            line[at] = v; line[at + 1] = v >> 8; first = 0; any = 1;
          }); } });
        });
        if (any || b.length === J_FULL) { const w = new Uint8Array(any ? J_FULL : j.own ? J_SIZE : J_PLAIN); w.set(b.subarray(0, Math.min(b.length, w.length, J_SIZE))); if (any) w.set(line, J_SIZE); b = w; }
      }
      [0, 1].forEach((q) => { b[18 + q] = b[J_LOOP + q * J_LOOPSZ + 3] ? b[J_SET + q * J_SETSZ + 32] : 255; });
    }
    return { data: b, name: j.name, long: longWrite(j.long) };
  }
  // the same without its effects: what the instruments play, with their arpeggio, slicer, filter and LFOs (for the exports)
  function dry({ data, name: t, long }) {
    const b = Uint8Array.from(data), l = long && Uint8Array.from(long);
    b[21] = 0; if (b.length > J_PUMP) b[J_PUMP] = 0;
    for (const q of [0, 1]) { const r = J_SET + q * J_SETSZ + J_REST; b[r] = 0; b[r + 7] = 0; }
    if (l) l[L_SHARE] = l[L_WET] = 0;
    return { data: b, name: t, long: l };
  }
  // ACID: has this note of the loop an accent? One that is slid to has none of its own; f: the other way round
  const slid = (l, x) => l.notes.some((m) => m !== x && m.stop === TO_NEXT && (m.a + m.l) % l.len === x.a && (m.k === undefined || x.k === undefined || m.k === x.k));
  const accented = (l, x) => !!((slid(l, x) ? 0 : acid(l.pre) >> (x.a & 15) & 1) ^ (x.f ? 1 : 0));
  // twice as long: it goes on as it began; half as long: what was past there goes (as on the FM-1, app/looper.c len_turn)
  function jamLong(l, len) {
    while (l.len < len) {
      const n = l.len;
      l.notes = l.notes.flatMap((x) => { const on = x.l === n && x.stop === TO_NEXT; return on ? [{ ...x, l: 2 * n, ...(x.c && { c: [...x.c, ...x.c] }) }] : [x, { ...x, a: x.a + n }]; });
      l.move.forEach((v) => { for (let i = 0; i < n; i++) v[i + n] = v[i]; });
      l.len = 2 * n;
    }
    if (l.len > len) {
      l.notes = l.notes.filter((x) => x.a < len).map((x) => x.l >= l.len || x.a + x.l > len ? { ...x, l: Math.min(len, x.l >= l.len ? len : len - x.a), stop: x.l >= l.len ? x.stop : 0 } : x);
      l.move.forEach((v) => v.fill(NONE, len));
      l.len = len;
    }
  }
  // MY BEAT, a step of it: 2 bits each, but WHEN and NUDGE a byte (toy.h own_t)
  const two = (w, o, j, i) => w[o + 16 * j + (i >> 2)] >> 2 * (i & 3) & 3, setTwo = (w, o, j, i, v) => { const at = o + 16 * j + (i >> 2), n = 2 * (i & 3); w[at] = w[at] & ~(3 << n) | v << n; };
  const ownStep = (w, j, s) => { const n = w[306 + j] & 31; return n ? 16 * (w[306 + j] >> 5) + s % n : s % STEPS; };          // which of its steps is heard at s
  // a step's hits: 1 .. 4, or 3 and 4 SLOW, over two steps (toy.h own_roll); its NUDGE, -15 .. 15 (own_nudge)
  function ownGet(w, j, i) {
    const f = w[412 + 64 * j + i], h = two(w, 96, j, i), s = two(w, 192, j, i), slow = h ? s > 2 : s > 0, n = f << 24 >> 28;
    return { hit: two(w, 0, j, i), hits: slow ? h ? 4 : 3 : h + 1, slow: slow ? 1 : 0, shape: slow ? (h || s) - 1 : h ? s : 0, chance: two(w, 316, j, i), when: f & 7, nudge: f & 8 ? n < 0 ? n - 8 : n + 8 : n };
  }
  function ownSet(w, j, i, v) {            // what is given of those
    const q = { ...ownGet(w, j, i), ...v }, far = q.nudge > 7 || q.nudge < -8;
    if (q.hits < 3) q.slow = 0;
    if (q.hits < 2) q.shape = 0;
    setTwo(w, 0, j, i, q.hit); setTwo(w, 316, j, i, q.chance);
    setTwo(w, 96, j, i, q.slow ? q.hits > 3 ? 1 + q.shape : 0 : q.hits - 1); setTwo(w, 192, j, i, q.slow ? q.hits > 3 ? 3 : 1 + q.shape : q.shape);
    w[412 + 64 * j + i] = q.when | (far ? 8 : 0) | ((far ? q.nudge > 0 ? q.nudge - 8 : q.nudge + 8 : q.nudge) & 15) << 4;
  }
  const ownDrum = (w, j) => ({ sound: w[288 + j], vol: w[294 + j], tune: w[300 + j], len: w[306 + j] & 31, bar: w[306 + j] >> 5 });
  function ownDrumSet(w, j, v) { const q = { ...ownDrum(w, j), ...v }; w[288 + j] = q.sound; w[294 + j] = q.vol; w[300 + j] = q.tune; w[306 + j] = q.len ? q.len | q.bar << 5 : 0; }

  // one preset as a small file to share, and back
  const one = (q) => JSON.stringify({ tadpole: "preset", version: acid(q.data) === T.accents ? T.kind : T.kind + 1, name: name(q.name).trim(), sound: sound(q.data),
                                      preset: [...q.data].map((v) => v.toString(16).padStart(2, "0")).join("") }, null, 1) + "\n";
  function fromOne(text) {
    let j = null;
    try { j = JSON.parse(text); } catch (_) { /* none */ }
    if (!j || j.tadpole !== "preset" || typeof j.preset !== "string") throw bad("This is not a Tadpole preset.");
    if (!known(j.version) && j.version !== T.kind + 1) throw bad(j.version > T.kind ? "This preset is from a newer Tadpole. Update yours first." : "This preset is from an older Tadpole.");
    const data = Uint8Array.from((j.preset.match(/../g) || []).map((h) => parseInt(h, 16)));
    const now = data.length === sizeOf(j.version) ? j.version < 13 ? grown(data) : data : [];
    if (!/^[0-9a-f]*$/i.test(j.preset) || !ok(now)) throw bad("This preset is damaged.");
    return { data: now, name: name(typeof j.name === "string" ? j.name : "").trim(), was: -1 };
  }
  const fileName = (q, other = "") => (name(q.name).trim() || other || sound(q.data)).toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "") || "preset";
  return { MAX, NLEN, EXT_ONE, EXT_ALL, EXT_JAM, JAMS, jamOk, jamRead, jamWrite, jamLong, dry, fits, ownStep, ownGet, ownSet, ownDrum, ownDrumSet, jamSounds, jamBeat, jamSteps, alikeJams, oneJam, fromOneJam, longNotes, name, ok, sound, used, fixed, settle, open, make, alike, one, fromOne, fileName, mark, ACID, acid, acidSet, accented, FEN, ON_FEN, grown, newer };
})();
