// SPDX-License-Identifier: GPL-3.0-only
// The editor (tools/presets): its half of the work, model.js, against the simulator, and the page itself in Chromium, with an FM-1
// made of the simulator's own backup. After tools/build.sh --host and tools/build.sh --web:  node tests/preset_page_test.mjs      (needs playwright for the second half)
import fs from "fs";
import path from "path";
import zlib from "zlib";
import { execFileSync } from "child_process";
import { fileURLToPath, pathToFileURL } from "url";
import { createRequire } from "module";
const root = path.join(path.dirname(fileURLToPath(import.meta.url)), ".."), dir = path.join(root, "build/sim/page");
fs.mkdirSync(dir, { recursive: true });
const make = path.join(root, "tools/presets/make_page.py"), html = path.join(dir, "tadpole-editor.html");
const js = execFileSync("python3", [make, "--js"], { encoding: "utf8" });
execFileSync("python3", [make, html]);
const { T, PB, TP } = new Function(js + "\nreturn { T, PB, TP };")();
process.env.TADPOLE_EMPTY = "1";          // (no loop to begin with: app/jams.c loop_first)
let fails = 0;
const check = (ok, what) => { console.log(`${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const same = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)) === 0;
let runs = 0;
function sim(script) {                   // a script in the simulator; what it said
  const f = path.join(dir, `s${runs++}.txt`);
  fs.writeFileSync(f, "usb unplug\nmaster 4096\nwait 2500\n" + script);
  try { return execFileSync(path.join(root, "app/build/host/tadpole_host"), [f, dir], { encoding: "utf8" }); }
  catch (e) { console.log(e.stdout.split("\n").filter((l) => /FAIL/.test(l)).join("\n")); fails++; return e.stdout; }
}
const load = (n) => new Uint8Array(fs.readFileSync(path.join(dir, n)));
const put = (n, d) => fs.writeFileSync(path.join(dir, n), d);

// ------------------------------------------------------------------ the model
// the seventeen built-in ones, and four of mine: 15, 3, 10 and 1 saved as 18 to 21; 18 plays, with K2 turned and not saved
const keepAs = (from, to) => `turn PRESET ${from}\ntap SAVE\ntap SAVE\nexpect preset ${to}\n`;
sim(keepAs(14, 18) + keepAs(-15, 19) + keepAs(-9, 20) + keepAs(-19, 21) + "turn PRESET -3\nexpect preset 18\nturn K2 5\nbackup out:raw.tadpoles\n");
const NAMED = ["MY RIOT", "MY BEAR", "", "MY RADIO"], raw = TP.open(load("raw.tadpoles"));
check(raw.list.length === 21 && raw.at === 17 && raw.list[0].name === "KITCHEN RADIO" && raw.list[12].name === "NIGHT BUS RAVE" && raw.list[16].name === "TABULA RASA" && raw.list[17].name === "" && TP.fixed(raw.list) === 17, "a backup opens: 17 built-in presets and 4 of mine, their names, the one that plays");
check(TP.sound(raw.list[12].data) === "SAW" && TP.used(raw.list[12].data).join() === "OVERDRIVE,DELAY,REVERB,ARP,SLICER,LFO" && TP.used(raw.list[15].data).join() === "DELAY,REVERB,ARP,LFO" && TP.used(raw.list[0].data).join() === "CASSETTE,LFO", "what is in them, in words");
check(same(TP.make(raw), load("raw.tadpoles")), "made again unchanged: the same, byte for byte");
NAMED.forEach((n, k) => { raw.list[17 + k].name = n; });
put("a.tadpoles", TP.make(raw));
const a = TP.open(load("a.tadpoles")), mine = (m) => m.list.slice(TP.fixed(m.list));
// moved, copied, deleted, named; the one that plays goes along, with what was turned and not saved
const b = TP.open(load("a.tadpoles"));
b.list.splice(19, 0, ...b.list.splice(17, 1));           // 3, 10, 15, 1
b.list.splice(17, 1);
b.list.push({ ...b.list[5], name: "WWWWWWWWWWWWWW", was: -1, fixed: false }, { ...b.list[5], name: "", was: -1, fixed: false });
b.list[18].name = TP.name("  åsa's kör!! abcdefgh");
put("b.tadpoles", TP.make(b));
sim("restore out:b.tadpoles\nexpect npre 22\nexpect preset 19\nexpect sound 5\nexpect differs 1\nexpect nm -1\nwait 60\nshot named.png\nturn PRESET 2\nexpect differs 0\nexpect nm -1\nturn PRESET 1\nexpect nm 0\nexpect preset 22\nturn PRESET 1\nexpect preset 22\nwait 60\nturn PRESET -1\nwait 60\nshot wide.png\nwait 5000\nbackup out:c.tadpoles\n");
const c = TP.open(load("c.tadpoles"));
check(TP.alike(c.list, TP.open(TP.make(b)).list) && c.list[18].name === "  ASA'S KOR!!".trim(), "sent to the simulator and back: the same presets and names");
// the one that plays deleted: the next one plays, just as it was saved
const d = TP.open(load("a.tadpoles"));
d.list.splice(17, 1);
put("d.tadpoles", TP.make(d));
sim("restore out:d.tadpoles\nexpect npre 20\nexpect preset 18\nexpect sound 14\nexpect differs 0\n");
const last = TP.open(load("a.tadpoles")); last.list = last.list.slice(0, 17); put("one.tadpoles", TP.make(last));
sim("restore out:one.tadpoles\nexpect npre 17\nexpect preset 17\nexpect nm 17\nexpect differs 0\n");
for (const [w, f] of [["a built-in one gone", (l) => l.splice(3, 1)], ["one of mine before them", (l) => l.unshift(l.pop())], ["two of them changed round", (l) => l.unshift(...l.splice(1, 1))]]) {
  const x = TP.open(load("a.tadpoles")); f(x.list); let e = null; try { TP.make(x); } catch (y) { e = y; } check(!!e, "not made: " + w);
}
// every setting at its end, all 64: the FM-1 takes what the page takes; one step more, and the page does not
const p = Uint8Array.from(a.list[0].data), end = [];
const LIMIT = { 0: T.sounds.length - 1, 1: 4, 2: 100, 3: 100, 5: 100, 7: 100, 19: 100, 20: 100, 21: 7, 22: T.targets - 1, 23: 100, 24: T.turns - 1, 25: 15, 32: 100, 33: 100, 34: T.steps - 1, 35: 16, 36: 1, 37: 0xDD,
                38: 100, 39: 100, 40: 100, 41: 100, 43: T.arpSpeeds - 1, 44: 3, 45: 100, 46: T.scales - 1, 47: 11, 48: 100, 51: 63, 52: 100, 53: 100, 54: 100, 55: 100 };
for (const [o, v] of Object.entries(LIMIT)) {
  const q = Uint8Array.from(p); q[o] = v; end.push(q);
  const over = Uint8Array.from(p); over[o] = v + 1;
  check(TP.ok(q) && !TP.ok(over), `byte ${o}: ${v} and no more`);
}
for (let fx = 0; fx < T.effects.length; fx++) { const q = Uint8Array.from(p); q[4] = fx; q[6] = T.timed.includes(fx) ? T.times - 1 : 100; end.push(q); const over = Uint8Array.from(q); over[6]++; if (!TP.ok(q) || TP.ok(over)) check(false, "effect " + fx); }
const arp = (way, chord) => way & 7 | chord << 3 | way >> 3 << 7;       // (settings.c ARP_WORD)
for (let h = 0; h < T.chords; h++) { const q = Uint8Array.from(p); q[42] = arp(h % 2 ? T.arps - 1 : 7, h); end.push(q); if (!TP.ok(q)) check(false, "chord " + h); }
for (let w = 1; w < T.arps; w++) { const q = Uint8Array.from(p); q[42] = arp(w, 0); if (!TP.ok(q)) check(false, "pattern " + w); }
{ const bad = [arp(T.arps, T.chords - 1), arp(1, T.chords), arp(0, 3)].map((v) => { const q = Uint8Array.from(p); q[42] = v; return TP.ok(q); }); check(!bad.includes(true), "no such pattern, no such chord"); }
{ const q = Uint8Array.from(p); q[25] = 8 | T.waves - 1; q[24] = 100; end.push(q); }
const full = { ...a, at: 0, list: [] };
for (let k = 0; k < 64; k++) full.list.push({ data: end[k % end.length], name: "N" + k, was: k });
full.list = TP.settle(full.list);
check(full.list.length === 64 && !TP.fixed(full.list) && TP.fixed(TP.settle(full.list.slice(5))) === 5 && TP.fixed(TP.settle(full.list.slice(20))) === 17, "64 of mine: no room for a built-in one, and one comes back for each that goes");
put("full.tadpoles", TP.make(full));
sim("restore out:full.tadpoles\nexpect npre 64\nturn PRESET 70 60\nwait 300\nexpect preset 64\nexpect nm -1\nbackup out:full2.tadpoles\n");
check(TP.alike(TP.open(load("full2.tadpoles")).list, full.list), "64 presets, every setting at its end: the FM-1 takes them all");
// the loops' slots: two jams made on the simulator, named, one moved, copied and sent back; it plays what was sent. An older backup knows none
sim("tap SEQ\nturn SELECT 1\nturn K3 -2 200\ntap REC\nwait 2100\nexpect te 1\nkey 5 down\nwait 300\nkey 5 up\nwait 2000\ntap SAVE\ntap SAVE\nturn SELECT -1\nturn K1 2 100\ntap SAVE\nexpect Jt 2\ntap SAVE\nexpect Ju 3\nbackup out:jams.tadpoles\n");
const jm = TP.open(load("jams.tadpoles"));
check(jm.jams.length === 16 && jm.jams.filter(Boolean).length === 2 && TP.jamSounds(jm.jams[0].data).length === 1 && /^MOTORIK \d+$/.test(TP.jamBeat(jm.jams[0].data)) && /^POP \d+$/.test(TP.jamBeat(jm.jams[1].data)) && TP.jamSteps(jm.jams[0].data) === "16", "two jams in a backup, and what is in them");
check(same(TP.make(jm), load("jams.tadpoles")), "made again unchanged: the same, byte for byte, with the loops");
jm.jams[0].name = "GARDEN DUB"; jm.jams.splice(6, 0, ...jm.jams.splice(0, 1)); jm.jams[15] = { ...jm.jams[0], name: "WWWWWWWWWWWWWW" };
put("jams2.tadpoles", TP.make(jm));
sim("restore out:jams2.tadpoles\ntap SEQ\ntap SAVE\nexpect Jd 1\nexpect Jt 1\nturn PRESET 1\nexpect Jt 7\nshot jam_named.png\nturn PRESET 1\nexpect Jt 16\nshot jam_wide.png\nturn PRESET -1\ntap SAVE\nwait 60\nexpect Jf 7\nexpect td 1\nturn SELECT 1\nexpect tn 16\nexpect ts 0\nwait 5000\nbackup out:jams3.tadpoles\n");
check(TP.alikeJams(TP.open(load("jams3.tadpoles")).jams, jm.jams), "sent to the simulator and back: the same jams, in the same slots, under the same names");
sim("restore out:jams2.tadpoles\nrestore out:a.tadpoles\ntap SEQ\ntap SAVE\nexpect Ju 0\n");
{ const f = TP.fromOneJam(TP.oneJam(jm.jams[6])); check(TP.alikeJams([f], [jm.jams[6]]) && f.name === "GARDEN DUB", "one jam as a file and back"); }
for (const [o, v, w] of [[0, 0, "no jam"], [18, 200, "no such instrument"], [20, 99, "no such beat"], [263, 6, "too many notes at once"], [780, 129, "no such note"], [138, 99, "no such speed"]]) { const x = Uint8Array.from(jm.jams[6].data); x[o] = v; check(!TP.jamOk(x), "not a jam: " + w); }
for (const t of ["{}", "hej", TP.one(a.list[0])]) { let e = null; try { TP.fromOneJam(t); } catch (x) { e = x; } check(e && e.code === "file", `refused as a loop (${e && e.message})`); }
// a beat of one's own in it: longer, and as a file of its own kind
sim("tap SEQ\ntap EDIT\nkey 2 down\nkey 2 up\nturn K2 -1\ntap SAVE\ntap SAVE\nwait 300\nbackup out:own.tadpoles\n");
{
  const m = TP.open(load("own.tadpoles")), q = m.jams[0], f = TP.fromOneJam(TP.oneJam(q)), old = JSON.parse(TP.oneJam(jm.jams[6])).version;
  check(q.data.length === 2732 && /^MY BEAT \d+$/.test(TP.jamBeat(q.data)) && same(TP.make(m), load("own.tadpoles")), "MY BEAT in a slot: " + TP.jamBeat(q.data));
  check(TP.alikeJams([f], [q]) && JSON.parse(TP.oneJam(q)).version === 7 && old === 7, "and as a file and back");
  for (const [o, v, w] of [[2224, 0, "no such sound"], [2224, 11, "its own sound"], [2230, 101, "too loud"], [2236, 25, "too high"], [2242, 17, "too long"], [2250, 0, "it is not there"]]) { const x = Uint8Array.from(q.data); x[o] = v; check(!TP.jamOk(x), "no such beat: " + w); }
  check(!TP.jamOk(q.data.slice(0, 1936)), "no such beat: cut off");
  const w = TP.jamRead(q);
  // every step's settings, written and read, and each by itself
  let bad = 0; const v = [...w.own];
  for (let j = 0; j < 6; j++) for (let i = 0; i < 64; i++) TP.ownSet(v, j, i, { hit: (i + j) % 4, hits: 1 + (i >> 2) % 4, slow: i >> 5, shape: i % 3, chance: (i + 2 * j) % 4, when: i % 8, nudge: i % 31 - 15 });
  for (let j = 0; j < 6; j++) for (let i = 0; i < 64; i++) { const g = TP.ownGet(v, j, i); if (g.hit !== (i + j) % 4 || g.hits !== 1 + (i >> 2) % 4 || g.slow !== (g.hits > 2 ? i >> 5 : 0) || g.shape !== (g.hits > 1 ? i % 3 : 0) || g.chance !== (i + 2 * j) % 4 || g.when !== i % 8 || g.nudge !== i % 31 - 15) bad++; }
  TP.ownDrumSet(v, 1, { sound: 5, tune: 20, vol: 60, len: 7, bar: 2 });
  w.own = v; const b = TP.jamWrite(w); check(!bad && b.data.length === 2732 && TP.jamOk(b.data) && TP.ownStep(v, 1, 9) === 34, "a beat drawn in the page");
  m.jams[1] = { ...q, name: "BETWEEN" }; m.jams[2] = { data: b.data, name: "DRAWN" }; put("drawn.tadpoles", TP.make(m));
  // (the snare in hand, its bar 3: step 33 has hit 2, hits 1, SHAPE 2, CHANCE 2, WHEN 0, NUDGE -4)
  sim("restore out:drawn.tadpoles\ntap SEQ\ntap SAVE\nexpect Jd 1\nturn PRESET 2\nexpect Jt 3\ntap SAVE\nwait 60\nexpect Jf 3\nexpect Dx 1\nwait 5000\nbackup out:drawn2.tadpoles\n");
  check(same(TP.open(load("drawn2.tadpoles")).jams[2].data, m.jams[2].data.map((x, k) => k >= 4 && k < 18 ? TP.open(load("drawn2.tadpoles")).jams[2].data[k] : x)), "and the FM-1 takes it as it is");
}
// the loops, opened to be edited: played by hand, so off the steps, and a note over the end of a round. Written again unchanged: byte for byte. Changed in one place: the rest is as it was
sim("tap SEQ\nturn SELECT 1\nturn K3 -2 200\nturn K4 1\ntap REC\nwait 2100\nkey 5 down\nwait 330\nkey 5 up\nwait 170\nkey 9 down\nkey 12 down\nwait 410\nkey 9 up\nwait 90\nkey 12 up\nwait 550\nkey 3 down\nwait 700\nkey 3 up\nwait 1500\ntap SAVE\ntap SAVE\nwait 300\nbackup out:played.tadpoles\n");
{
  const q = TP.open(load("played.tadpoles")).jams[0], e = TP.jamRead(q), n = e.loops[0].notes;
  check(n.length >= 4 && n.some((x) => x.late) && n.some((x) => x.stop) && same(TP.jamWrite(e).data, q.data), `a loop as it was played, ${n.length} notes: the same again`);
  const c = JSON.parse(JSON.stringify(e)), key = (x) => [x.a, x.l, x.n, x.late, x.stop].join(); c.loops[0].notes.push({ a: 1, l: 2, n: 80, late: 0, stop: 0 }); c.bpm = 97;
  const d = TP.jamWrite(c), back = TP.jamRead(d);
  check(TP.jamOk(d.data) && back.bpm === 97 && back.loops[0].notes.map(key).sort().join(" ") === c.loops[0].notes.map(key).sort().join(" "), "a note more: the others keep their timing");
  check(same(d.data.slice(28, 220), q.data.slice(28, 220)) && same(d.data.slice(1932), q.data.slice(1932)), "and the mixer, the speed and the sounds are as they were");
  {   // the Otamatone's pitch beside it: the same again; it goes along with its note, wherever that goes, and the FM-1 takes it
    const o = Uint8Array.from(q.data), w = new Uint8Array(3756), m = e.loops[0].notes[0], put16 = (i, v) => { w[2732 + 2 * i] = v; w[2733 + 2 * i] = v >> 8; }; w.set(o);
    for (let i = 0; i < 4 * m.l; i++) put16(4 * m.a + i, m.k + 1 << 13 | (i ? 0 : 0x1000) | 32 * m.n + 5 * i);
    const with_ = { data: w, name: "SLIDE" }, r1 = TP.jamRead(with_), n1 = r1.loops[0].notes[0];
    check(TP.jamOk(w) && n1.c.length === 4 * m.l && n1.c[2] === 10 && !n1.g && r1.loops[0].notes.slice(1).every((x) => !x.c) && same(TP.jamWrite(r1).data, w), "a slide beside a note: the same again");
    n1.n += 3; n1.a += 1; n1.l = 1; r1.loops[0].notes = [n1]; const w2 = TP.jamWrite(r1), n2 = TP.jamRead(w2).loops[0].notes[0];
    check(w2.data.length === 3756 && TP.jamOk(w2.data) && n2.a === n1.a && n2.n === n1.n && n2.c.join() === "0,5,10,15", "moved, and it slides from there");
    const f = TP.oneJam(with_); check(JSON.parse(f).version === 7 && TP.alikeJams([TP.fromOneJam(f)], [with_]), "and as a file and back");
    const b = TP.open(load("played.tadpoles")); b.jams[4] = with_; put("slide.tadpoles", TP.make(b)); sim("restore out:slide.tadpoles\ntap SEQ\ntap SAVE\nturn PRESET 1\nexpect Jt 5\ntap SAVE\nwait 60\nexpect Jf 5\ntap SAVE\ntap SAVE\nwait 400\nbackup out:slide2.tadpoles\n");
    check(same(TP.open(load("slide2.tadpoles")).jams[1].data.slice(2732), w.slice(2732)), "the FM-1 plays it, and saves it as it was");
    r1.loops[0].notes = []; check(TP.jamWrite(r1).data.length < 3756, "without that note there is no such line");
    w[2733] = 0xE0; check(!TP.jamOk(w), "a line of no lane: no");
  }
  const all = [0, 1, 2, 3, 4].map((k) => ({ a: 0, l: 16, n: 60 + k, late: 0, stop: 255 })), f = (a, b) => TP.fits([{ len: 16, notes: a }, { len: 16, notes: b }]);
  check(f(all, all.slice(0, 1)) && !f(all, all.slice(0, 2)) && !f([...all, { a: 3, l: 1, n: 70 }], []) && f([{ a: 14, l: 4, n: 50 }, { a: 2, l: 12, n: 52 }], all), "five notes at once, six in both together, also over the end");
  const l = { len: 16, notes: [all[0], { a: 14, l: 4, n: 50, late: 9, stop: 3 }], move: [0, 1, 2, 3].map(() => Array(64).fill(255)) }; l.move[2][3] = 40;
  TP.jamLong(l, 64); check(l.len === 64 && l.notes.length === 5 && l.notes[0].l === 64 && l.move[2][51] === 40, "longer: it goes on as it began"); TP.jamLong(l, 16); check(l.notes.length === 2 && l.notes[0].l === 16 && l.notes[0].stop === 255 && l.notes[1].l === 2 && l.move[2][19] === 255, "shorter again");
}
// one as a file
const alone = TP.fromOne(TP.one(a.list[0]));
check(same(alone.data, a.list[0].data) && alone.name === "KITCHEN RADIO" && TP.fileName(a.list[0]) === "kitchen-radio", "one preset as a file and back");
for (const [t, w] of [["{}", "other JSON"], ["hej", "no JSON"], [TP.one(a.list[0]).replace(/"preset": "../, '"preset": "ff'), "a sound that is none"], [TP.one(a.list[0]).replace('"version": 13', '"version": 15'), "a newer one"], [TP.one(a.list[0]).replace('"version": 13', '"version": 5'), "an older one"], [TP.one(a.list[0]).replace(/..",?\n/, '"\n'), "cut short"]]) {
  let e = null; try { TP.fromOne(t); } catch (x) { e = x; }
  check(e && e.code === "file", `refused: ${w} (${e && e.message})`);
}
for (const [i, w] of [[2000, "a changed byte"], [4, "another version"]]) { const x = load("a.tadpoles"); x[i] ^= 1; let e = null; try { TP.open(x); } catch (y) { e = y; } check(e && e.code === "file", `refused: a backup with ${w}`); }
check(TP.name("Ångström é ß 😀 wéé~{}") === "ANGSTROM E SS " && TP.name("smörgåsbord och mer").length === 14, "names: capitals, only what the FM-1's letters have, 14 at most");

// backups from v0.0.23 to v0.0.27 (presets without the filter's envelope, loops without PUMP and LONG): the page and the FM-1 make the same of them
{
  const u32 = (v) => [v, v >>> 8, v >>> 16, v >>> 24].map((x) => x & 255), hexes = (n) => fs.readFileSync(path.join(root, "tests", n), "utf8").split("\n").filter((l) => l && l[0] !== "#").map((h) => Uint8Array.from(Buffer.from(h, "hex")));
  const slots = hexes("slots_0127.hex"), py = `import sys; sys.path.insert(0, "tests"); sys.dont_write_bytecode = True
from mkflash import came, record
k, n, at, turned = map(int, sys.argv[2:]); a = came(sys.argv[1]); t = lambda b, v: b[:2] + bytes([(b[2] + v) % 101]) + b[3:]
p = a + [t(a[i % 16], 7 + i) for i in range(n)]
print(record(p, at, t(p[at], 33) if turned else None, k, fewer=17 - len(a)).hex())`;
  const was = (from, kind, n, at, turned, jams) => {
    const s = Uint8Array.from(Buffer.from(execFileSync("python3", ["-c", py, from, kind, n, at, turned].map(String), { cwd: root, encoding: "utf8" }).trim(), "hex")), count = s[36], nm = new Uint8Array(1156), dv = new DataView(nm.buffer);
    dv.setUint32(0, 0x54414E31, true);
    for (let k = 0; k < count; k++) { const d = s.subarray(146 + 52 * k, 198 + 52 * k), name = k < count - n ? T.builtIn.now[k].name : "OWN " + k; dv.setUint32(4 + 4 * k, TP.mark(d), true); nm.set([...name].map((x) => x.charCodeAt(0)), 260 + 14 * k); }
    const parts = [[0, s], [2, nm], ...jams.map((d, k) => [3 + k, d])], head = [...PB.MAGIC, kind === 11 ? 12 : 15, 0, parts.length, 0, 0, 0, 0, 0], out = [...head, ...u32(PB.crc32(Uint8Array.from(head)))];
    for (const [obj, d] of parts) out.push(obj, 0, d.length & 255, d.length >> 8, ...u32(PB.crc32(d)), ...d);
    return Uint8Array.from([...out, ...u32(PB.crc32(Uint8Array.from(out)))]);
  };
  for (const [v, from, kind, n, at, turned, jams] of [["v0.0.23", "came_0123", 11, 5, 3, 0, []], ["v0.0.24, turned and not saved", "came_0124", 12, 5, 4, 1, []], ["v0.0.27", "came_0127", 12, 5, 19, 0, slots], ["v0.0.27, turned and not saved", "came_0127", 12, 47, 40, 1, slots]]) {
    const image = was(from, kind, n, at, turned, jams); put("old.tadpoles", image);
    sim("restore out:old.tadpoles\nbackup out:oldfm1.tadpoles\n");
    const page = TP.open(image), x = TP.make(page), y = TP.make(TP.open(load("oldfm1.tadpoles")));
    check(page.old && same(x, y) && page.list.length === 17 + n && page.jams.filter(Boolean).length === jams.length, `a backup from ${v}: the page makes the same of it as the FM-1`);
    if (!same(x, y)) { const m = []; for (let k = 0; k < Math.max(x.length, y.length) && m.length < 12; k++) if (x[k] !== y[k]) m.push(`${k - 24}: ${x[k]} ${y[k]}`); console.log("    " + m.join(", "), x.length, y.length); }
  }
  // and its files: a loop of every length there was
  slots.forEach((d, k) => { const j = JSON.parse(TP.oneJam({ data: d, name: "OLD" })); check(j.version <= 7 && TP.jamOk(TP.fromOneJam(JSON.stringify(j)).data), `a loop of ${d.length} bytes, as a file`); });
}

// a backup from v0.0.28, which knew no accents of yours: all as it was, each preset with the accents as they always were; the page and the FM-1 make the same of it
{
  put("v0128.tadpoles", zlib.inflateSync(Buffer.from(fs.readFileSync(path.join(root, "tests/came_0128.b64"), "utf8"), "base64")));
  const old = load("v0128.tadpoles"), m = TP.open(old), q = m.list[17];
  check(m.list.length === 18 && TP.sound(q.data) === "ACID" && m.list.every((x) => TP.acid(x.data) === T.accents) && TP.jamRead(m.jams[0]).loops[0].notes.every((n) => !n.f), "a backup from v0.0.28: the accents are as they always were");
  sim("restore out:v0128.tadpoles\nexpect preset 18\nexpect sound 15\nexpect As 9289\nexpect differs 0\ntap SEQ\ntap SAVE\ntap SAVE\nwait 60\nexpect Jf 1\nbackup out:v0128b.tadpoles\n");
  const n = TP.open(load("v0128b.tadpoles"));
  check(TP.alike(n.list, m.list) && TP.alikeJams(n.jams, m.jams) && n.list.every((x, k) => same(x.data, m.list[k].data)), "and not a byte of the presets and loops is changed");
  // accents of yours, and notes the other way round: to the FM-1, and back, and as files
  TP.acidSet(q.data, 0x8103); const e = TP.jamRead(m.jams[0]), was = e.loops[0].notes.map((x) => TP.accented(e.loops[0], x)); e.loops[0].notes[0].f = 1; TP.acidSet(e.loops[0].pre, 0x8103); m.jams[1] = { ...TP.jamWrite(e), name: "TURNED" };
  { const k = TP.jamRead(m.jams[0]); k.loops[0].pre[51] &= ~16; m.jams[2] = { ...TP.jamWrite(k), name: "CLICKED" }; }       // (with no arpeggio: its notes have their accents by themselves)
  check(TP.ok(q.data) && TP.acid(q.data) === 0x8103 && TP.used(q.data).join() === TP.used(n.list[17].data).join() && TP.jamOk(m.jams[1].data) && TP.jamRead(m.jams[1]).loops[0].notes[0].f === 1, "accents of yours, in a preset and in a loop");
  for (const v of [0, 0xFFFF, 0x8000, 1, 0x2449]) { const x = Uint8Array.from(q.data); TP.acidSet(x, v); if (TP.acid(x) !== v || !TP.ok(x)) check(false, "accents " + v); }
  put("turned.tadpoles", TP.make(m)); sim("restore out:turned.tadpoles\npress HOME\nwait 1400\nrelease HOME\nexpect preset 18\nexpect As 33027\ntap SEQ\ntap SAVE\nturn PRESET 1\nexpect Jt 2\ntap SAVE\nwait 60\nexpect Jf 2\nwait 3000\nbackup out:turned2.tadpoles\n");
  const t = TP.open(load("turned2.tadpoles")); check(TP.alike(t.list, m.list) && TP.alikeJams(t.jams, m.jams), "sent to the FM-1 and back: the same accents");
  const f = TP.one(q); check(JSON.parse(f).version === T.kind + 1 && same(TP.fromOne(f).data, q.data) && JSON.parse(TP.one(n.list[17])).version === T.kind && TP.alikeJams([TP.fromOneJam(TP.oneJam(m.jams[1]))], [m.jams[1]]), "and as files");
  check(was.length === e.loops[0].notes.length, "every note is asked for its accent");
}

// a slot with LONG: two bars round, a tune over four
sim("turn PRESET 12\nexpect preset 13\ntap SEQ\nturn K1 1\nturn SELECT 1\nturn K1 -2 200\ntap REC\nwait 2100\nkey 0 down\nwait 400\nkey 0 up\nwait 200\nkey 4 down\nwait 300\nkey 4 up\nwait 4000\ntap ARP\nturn K1 1\ntap SEQ\nturn SELECT 2\ntap REC\nwait 4300\nkey 5 down\nwait 1900\nkey 5 up\nwait 200\nkey 9 down\nwait 700\nkey 9 up\nwait 3000\ntap REC\nwait 200\nexpect Lo 1\ntap SAVE\ntap SAVE\nwait 1000\nbackup out:long.tadpoles\n");
{
  const m = TP.open(load("long.tadpoles")), q = m.jams[0], f = TP.fromOneJam(TP.oneJam(q)), e = TP.jamRead(q);
  check(q.long && e.long.on && TP.alikeJams(TP.open(TP.make(m)).jams, m.jams) && same(TP.open(TP.make(m)).jams[0].long, q.long) && TP.make(m).length === load("long.tadpoles").length, "LONG in a backup: the same again");
  check(TP.alikeJams([f], [q]) && same(f.long, q.long), "and as a file and back");
  e.pump = 40; e.long.vol = 55; m.jams[3] = TP.jamWrite(e); m.jams[3].name = "PUMPED"; put("pump.tadpoles", TP.make(m));
  sim("restore out:pump.tadpoles\ntap SEQ\ntap SAVE\nexpect Jd 1\nturn PRESET 1\nexpect Jt 4\ntap SAVE\nwait 60\nexpect Jf 4\nexpect Mu 40\nexpect Lo 1\n");
  const bad = Uint8Array.from(q.long); bad[0] ^= 1; let er = null; try { m.jams[0] = { ...q, long: bad }; TP.make(m); } catch (x) { er = x; } check(!!er, "a damaged LONG is not sent");
}

// ------------------------------------------------------------------ the page
let chromium = null;
try { ({ chromium } = createRequire(import.meta.url)("playwright")); } catch (_) { console.log("(no playwright: the page itself is not tested)"); }
if (chromium) {
  // an FM-1 behind Web MIDI (fm1-base's tests/backup_page_test.mjs has one: device/backup.c's side), in the page
  const src = fs.readFileSync(path.join(root, "platform/fm1-base/tests/backup_page_test.mjs"), "utf8");
  const part = (from, to) => { const i = src.indexOf(from); return src.slice(i, src.indexOf(to, i)); };
  const fake = part("const u32 = (b, o)", "const accessOf").replace(/Buffer\.from\(([^;]*?)\)\.toString\("latin1"\)/g, "String.fromCharCode(...$1)").replace("[...Buffer.from(text)", "[...new TextEncoder().encode(text)");
  if (/Buffer/.test(fake)) check(false, "the FM-1 made for the page still needs node");
  const browser = await chromium.launch(), page = await browser.newPage({ viewport: { width: 1200, height: 900 }, acceptDownloads: true });
  page.setDefaultTimeout(8000);
  const errors = [];
  page.on("pageerror", (e) => errors.push(e.message));
  page.on("request", (r) => { if (!/^(file|data|blob):/.test(r.url())) errors.push("asked for " + r.url()); });
  await page.addInitScript(({ fake, image, protocol }) => {
    const { PB, Fake } = new Function(protocol + `\nconst same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);\n${fake}\nreturn { PB, Fake: FakeFM1 };`)();
    const make = () => {
      const dev = window.dev = new Fake(Uint8Array.from(image), { identity: "FM-1_823001" }), input = { id: "i", name: "TADPOLE FM-1", state: "connected", onmidimessage: null, open: async () => {}, addEventListener() {}, removeEventListener() {} };
      dev.q.push = (m) => { setTimeout(() => input.onmidimessage && input.onmidimessage({ data: Uint8Array.from(m) }), 0); };
      const access = { inputs: new Map([["i", input]]), outputs: new Map([["o", { id: "o", name: "TADPOLE FM-1", state: "connected", open: async () => {}, send(d) { dev.sent = (dev.sent || 0) + 1; dev.rx(Array.from(d)); } }]]) };
      window.unplug = () => { input.state = "disconnected"; access.outputs.get("o").state = "disconnected"; access.onstatechange && access.onstatechange(); };
      return access;
    };
    let one = null;
    navigator.requestMIDIAccess = async () => one = one || make();
  }, { fake, image: [...load("a.tadpoles")], protocol: js.slice(js.indexOf("// --- backup protocol: begin"), js.indexOf("// --- backup protocol: end")) });
  await page.goto(pathToFileURL(html).href); await page.waitForFunction(() => window.__t);
  const text = (id) => page.textContent("#" + id), said = (t) => page.waitForFunction((x) => document.getElementById("toast").textContent.includes(x) && !document.getElementById("toast").hidden, t);
  const rows = () => page.$$eval("#list [data-i]", (e) => e.map((x) => [x.dataset.i, x.querySelector(".t").firstChild.textContent])), names = async () => (await rows()).filter(([i]) => i[0] === "p").map((x) => x[1]), my = async () => (await names()).slice(17);
  const loops = async () => (await rows()).filter((x) => !x[1].startsWith("EMPTY") && !x[1].includes("SMACK")).map(([i, n]) => +i + 1 + " " + n).join(), pick = (i) => page.click(`#list [data-i="${i}"]`);
  const device = async () => TP.open(Uint8Array.from(await page.evaluate(() => [...window.dev.image]))), give = (m) => page.evaluate((x) => { window.dev.image = Uint8Array.from(x); }, [...TP.make(m)]);
  const file = (id, n) => page.setInputFiles("#" + id, path.join(dir, n)), shot = (n) => page.screenshot({ path: path.join(dir, n + ".png"), fullPage: true });
  const down = async (id, n) => { const [d] = await Promise.all([page.waitForEvent("download"), page.click("#" + id)]); await d.saveAs(path.join(dir, n)); return d.suggestedFilename(); };
  const answer = async (t, b) => { await page.waitForFunction((x) => document.getElementById("dlg").open && (document.getElementById("dT").textContent + document.getElementById("dP").textContent).includes(x), t); await page.click(`#dB button:has-text("${b}")`); };
  const drag = async (a, b) => { const x = async (i) => { const g = page.locator(`#list [data-i="${i}"] .grip`); await g.scrollIntoViewIfNeeded(); return g.boundingBox(); }, p = await x(a); await page.mouse.move(p.x + 8, p.y + 18); await page.mouse.down(); const q = await x(b); await page.mouse.move(q.x + 40, q.y + 18, { steps: 6 }); await page.mouse.up(); await page.waitForTimeout(90); };
  const S = () => page.evaluate(() => __t.S()), ed = async (id, s, y, s2 = s) => { const c = page.locator("#" + id); await c.scrollIntoViewIfNeeded(); const b = await c.boundingBox(), at = (s) => b.x + 62 + (b.width - 62) / 64 * (s + .5); await page.mouse.move(at(s), b.y + y); await page.mouse.down(); if (s2 !== s) await page.mouse.move(at(s2), b.y + y, { steps: 4 }); await page.mouse.up(); };
  const roll = (n, low) => 22 + (low + 24 - n + .5) * 378 / 25;       // (where that note is, when the lowest shown is `low`)
  check(await page.evaluate(() => isSecureContext && !!__t.X()), "opened as a file: it may ask for MIDI, and it has its sound");
  await shot("start");
  check(await page.isVisible("#none") && await page.isDisabled("#bak") && await page.isDisabled("#read") && !await page.isVisible("#todo"), "nothing here yet: how to begin");
  // with no FM-1: a loop drawn, with drums, and played; what is heard is what a slot has
  await page.click("#new"); const low0 = 48;
  await ed("roll", 0, roll(60, low0), 3); await ed("roll", 4, roll(64, low0), 5); await ed("roll", 8, roll(67, low0)); await ed("roll", 8, roll(67, low0));
  let j = (await S()).jams[1];
  check(j.loops[0].notes.map((n) => [n.a, n.n, n.l].join()).join(" ") === "0,60,4 4,64,2", "two notes drawn, a third drawn and taken away");
  await ed("roll", 1, roll(60, low0), 7); check((await S()).jams[1].loops[0].notes.some((n) => n.a === 6 && n.n === 60 && n.l === 4), "a note moved"); await page.click("#undo"); check((await S()).jams[1].loops[0].notes.some((n) => n.a === 0 && n.n === 60), "and moved back by undo");
  await page.selectOption("#len0", "32"); check((await S()).jams[1].loops[0].notes.length === 4, "twice as long: it goes on as it began"); await page.click("#undo");
  await ed("lane", 2, 43, 5); check((await S()).jams[1].loops[0].move[2].slice(0, 7).map((v) => v < 101 ? 1 : 0).join("") === "0011110", "a knob move drawn");
  await ed("drum", 5, 54); await page.click('[data-h=hits][data-v="3"]'); await page.click('[data-h=shape][data-v="1"]'); await page.click('[data-h=chance][data-v="2"]'); await page.selectOption("#hW", "4"); await page.locator("#hN").fill("-3");
  j = (await S()).jams[1]; check(j.beat === 11 && JSON.stringify(TP.ownGet(j.own, 1, 5)) === '{"hit":3,"hits":3,"slow":0,"shape":1,"chance":2,"when":4,"nudge":-3}', "a built-in beat became MY BEAT, with a step of three hits, its SHAPE, CHANCE, WHEN and NUDGE");
  await shot("loops"); await ed("drum", 6, 54, 9); await ed("drum", 9, 54); j = (await S()).jams[1]; check([5, 6, 7, 8, 9].map((i) => TP.ownGet(j.own, 1, i).hit).join("") === "33330", "hits drawn along; tapped again: gone");
  { const c = await page.locator("#drum").boundingBox(); await page.mouse.click(c.x + 20, c.y + 126); } await page.selectOption("#rS", "5"); await page.selectOption("#rL", "7"); await page.locator("#rT").fill("5");
  j = (await S()).jams[1]; check(JSON.stringify(TP.ownDrum(j.own, 3)) === '{"sound":5,"vol":80,"tune":17,"len":7,"bar":0}', "a drum of its own sound, tune and length");
  await page.click("#play"); await page.waitForTimeout(700); check(await page.evaluate(() => { const c = __t.clock(); return !!c && c[2] >= 1; }), "it plays"); await page.click("#stop"); await page.click("#stop");
  { // what the page plays, in the simulator: the slot's bytes, once out of the page
    const name = await down("one", "drawn.tadloop"), q = TP.fromOneJam(fs.readFileSync(path.join(dir, "drawn.tadloop"), "utf8")); check(name === "jam-2.tadloop" && TP.jamOk(q.data) && q.data.length === 2732, "saved as " + name);
    const m = TP.open(load("a.tadpoles")); m.jams[0] = q; put("page.tadpoles", TP.make(m)); sim("restore out:page.tadpoles\ntap SEQ\ntap SAVE\nexpect Jd 1\ntap SAVE\nwait 60\nexpect Jf 1\nexpect td 11\nexpect tn 16\ntap PLAY\nwait 1000\ntap PLAY\n"); }
  check(await page.isVisible("#todo") && (await text("tdT")) === "1 change" && (await text("send")) === "Connect", "one change, and Connect to send it");
  // connected: what was made here comes along
  await page.click("#send"); await said("is added"); check((await loops()) === "2 JAM 2" && (await text("conn")).includes("connected") && (await text("send")) === "Send" && (await text("tdT")) === "1 change", "connected: the new loop is in the first empty slot, to be sent");
  await page.evaluate(() => { window.dev.answer = false; }); await page.click("#send"); await said("HOME was pressed"); check(!(await device()).jams[1], "HOME on the FM-1: nothing changed there");
  await page.evaluate(() => { window.dev.answer = true; }); await page.click("#send"); await said("Sent."); check(same((await device()).jams[1].data.slice(18), TP.fromOneJam(fs.readFileSync(path.join(dir, "drawn.tadloop"), "utf8")).data.slice(18)) && !await page.isVisible("#todo"), "SAVE: it has it, byte for byte");
  await page.reload(); await page.waitForFunction(() => window.__t); await file("fileAll", "a.tadpoles"); await said("is open");
  check((await text("tdT")).startsWith("Not on") && !await page.isVisible("#drop"), "a backup opened with no FM-1");
  await page.click("#tS"); await pick("p17"); await page.fill("#name", "AT THE CAFE"); await page.press("#name", "Enter"); await page.click("#dn1"); await down("bak", "cafe.tadpoles");
  check(TP.open(load("cafe.tadpoles")).list[18].name === "AT THE CAFE" && !await page.evaluate(() => !!window.dev), "changed and kept as a file");
  await page.click("#conn"); await said("Connected."); check((await names())[18] === "AT THE CAFE", "connected: what was open stays");
  await page.evaluate((x) => { window.dev.image = Uint8Array.from(x); }, [...load("a.tadpoles")]);
  await page.click("#read"); await answer("not sent are lost", "Read again"); await page.waitForFunction(() => !document.getElementById("wk").open && document.getElementById("todo").hidden); await page.click("#tS");
  check((await names()).length === 21 && (await names())[0] === "KITCHEN RADIO" && (await names())[19] === "PRESET 20", "it reads the FM-1's presets");
  // the presets
  await pick("p3"); check(await page.isDisabled("#name") && await page.isDisabled("#del") && await page.isDisabled("#up1") && await page.isDisabled("#dn1") && !await page.isDisabled("#cp") && (await text("left")).includes("Built in"), "a built-in one stays as it is");
  await drag("p19", "p17"); check((await my()).join() === "PRESET 18,MY RIOT,MY BEAR,MY RADIO", "dragged to the top of mine"); await drag("p18", "p4"); check((await names())[2] === "BEAR UPSTAIRS", "but not in among the built-in ones");
  await pick("p17"); await page.fill("#name", ""); await page.type("#name", "Räksmörgås på väg"); check((await page.inputValue("#name")) === "RAKSMORGAS PA " && (await text("left")) === "0 of 14 letters left", "a name: capitals, stops at 14"); await page.press("#name", "Enter");
  await page.click("#cp"); check((await my())[1] === "RAKSMORGAS P 2" && (await names()).length === 22, "copied, numbered: " + (await my())[1]);
  await pick("p20"); await page.click("#del"); check((await names()).length === 21 && !(await names()).includes("MY BEAR"), "deleted"); await page.click("#undo"); check((await names()).includes("MY BEAR"), "undone"); await page.click("#redo");
  await pick("p13"); await page.locator("#b19").fill("33"); check((await my()).at(-1) === "ANGRY MODEM 2" && await page.evaluate(() => { const s = __t.S().presets; return s[13].pre[19] !== 33 && s.at(-1).pre[19] === 33; }), "a built-in one turned: a copy of it is, the last of mine"); await shot("sounds");
  check((await down("one", "one.tadpole")) === "angry-modem-2.tadpole", "one preset as a file"); await file("fileOne", "one.tadpole"); await said("Added"); check((await names())[22] === "ANGRY MODEM 2", "and added again");
  put("bad.tadpole", "{}"); await file("fileOne", "bad.tadpole"); await said("not a Tadpole preset");
  await page.click("#more"); const list = await page.$$eval("#diff .t", (e) => e.map((x) => x.textContent)); await page.screenshot({ path: path.join(dir, "changes.png") }); check(list.some((x) => x.includes("RAKSMORGAS PA") && x.includes("Name, was PRESET 20")) && list.some((x) => x.includes("ANGRY MODEM 2New")) && list.some((x) => x.includes("MY BEARDeleted")), "what is changed, in a list: " + list.join(" | "));
  const want = await names(); await page.click("#send"); await said("Sent."); const after = await device(); check(after.list.map((q, k) => q.name || "PRESET " + (k + 1)).join() === want.join() && TP.sound(after.list[after.at].data) === TP.sound(a.list[17].data), "sent: the FM-1 has them, and what played plays on");
  put("now.tadpoles", Uint8Array.from(await page.evaluate(() => [...window.dev.image]))); sim("restore out:now.tadpoles\nexpect npre 23\nexpect sound 5\nexpect differs 1\n");
  await pick("p20"); await page.click("#up1"); await page.click("#drop"); check((await names()).join() === want.join() && !await page.isVisible("#todo"), "discarded: as it was sent");
  // turned on the FM-1 meanwhile: kept. Presets changed there: it asks
  const later = await device(); later.settings[24] = 2; await give(later); await pick("p20"); await page.click("#up1"); await page.click("#send"); await said("Sent."); check((await device()).settings[24] === 2, "a setting changed on the FM-1 meanwhile stays");
  await page.evaluate(() => { document.getElementById("toast").hidden = true; }); const other = await device(); other.list.pop(); await give(other); await page.click("#dn1"); await page.click("#send"); await answer("not as they were", "Cancel"); check((await device()).list.length === 22 && !await page.evaluate(() => document.getElementById("wk").open), "presets changed there: it asks first");
  // the loops
  await file("fileAll", "jams2.tadpoles"); await answer("OPEN A BACKUP", "Open"); await said("jams2.tadpoles is open"); await page.click("#tL");
  check(await loops() === "1 JAM 1,7 GARDEN DUB,16 WWWWWWWWWWWWWW" && (await text("nL")) === "3 of 16", "16 slots: three with something: " + await loops());
  await pick("6"); await page.fill("#name", "Fjärils kör"); await page.press("#name", "Enter"); await page.click("#up1"); check(await loops() === "1 JAM 1,6 FJARILS KOR,16 WWWWWWWWWWWWWW", "named, and moved to an empty slot");
  await drag("5", "2"); check(await loops() === "1 JAM 1,3 FJARILS KOR,16 WWWWWWWWWWWWWW", "dragged to another: " + await loops());
  await page.click("#cp"); check(await loops() === "1 JAM 1,2 FJARILS KOR 2,3 FJARILS KOR,16 WWWWWWWWWWWWWW", "copied into the first empty one"); check((await down("one", "one.tadloop")) === "fjarils-kor-2.tadloop", "one as a file");
  await page.click("#del"); await page.click("#undo"); await page.click("#undo"); check(await loops() === "1 JAM 1,3 FJARILS KOR,16 WWWWWWWWWWWWWW", "deleted, and both undone"); await file("fileJam", "one.tadloop"); await said("Added"); check((await loops()).startsWith("1 JAM 1,2 FJARILS KOR 2,3"), "and added from the file"); await file("fileJam", "one.tadpole"); await said("not a Tadpole loop");
  await page.click("#send"); await said("Sent."); { const d = await device(); check(d.jams.map((q, k) => q ? k + 1 + q.name : "").filter(Boolean).join() === "1,2FJARILS KOR 2,3FJARILS KOR,16WWWWWWWWWWWWWW" && same(d.jams[0].data, jm.jams[0]?.data || d.jams[0].data), "and sent"); }
  // right click takes a note or a hit away, and opens no menu; slow rolls; PUMP; LONG; the licences
  await file("fileAll", "long.tadpoles"); await said("long.tadpoles is open"); await pick("0");
  const right = (id, x, y) => page.evaluate(([id, x, y]) => { const c = document.getElementById(id), b = c.getBoundingClientRect(), o = { clientX: b.x + x, clientY: b.y + y, button: 2, buttons: 2, bubbles: true, cancelable: true, pointerId: 1 }; c.dispatchEvent(new PointerEvent("pointerdown", o)); const menu = c.dispatchEvent(new MouseEvent("contextmenu", o)); c.dispatchEvent(new PointerEvent("pointerup", { ...o, buttons: 0 })); return menu; }, [id, x, y]);
  { const x = async (i) => { const w = await page.$eval("#drum", (c) => c.getBoundingClientRect().width); return 62 + (w - 62) / 64 * (i + .5); };
    const was = (await S()).jams[0], own = (q) => q.beat === 11 ? q.own : null; const menu = await right("drum", await x(0), 20), q = (await S()).jams[0];
    check(!menu && TP.ownGet(own(q), 0, 0).hit === 0 && TP.ownGet(q.own, 0, 8).hit > 0, "right click on a hit: gone, and no menu"); await right("drum", await x(1), 20); check(TP.ownGet((await S()).jams[0].own, 0, 1).hit === 0, "on an empty step: nothing");
    await page.click("#undo"); check((await S()).jams[0].beat === was.beat, "undone"); }
  await ed("drum", 5, 54); await page.click('[data-h=hits][data-v="7"]'); check(JSON.stringify(TP.ownGet((await S()).jams[0].own, 1, 5)).startsWith('{"hit":3,"hits":3,"slow":1,"shape":0'), "three hits over two steps");
  await page.locator("#hN").fill("-15"); check(TP.ownGet((await S()).jams[0].own, 1, 5).nudge === -15, "NUDGE as far as it goes"); await shot("slow");
  { const r = (await S()).jams[0], low = await page.evaluate(() => { const n = __t.S().jams[0].loops[0].notes[0]; return [n.a, n.n]; }), n0 = r.loops[0].notes.length, b = await page.$eval("#roll", (c) => [c.getBoundingClientRect().width, c.getBoundingClientRect().height]); let gone = 0;
    for (let y = 26; y < b[1] && !gone; y += 7) { const menu = await right("roll", 62 + (b[0] - 62) / 64 * (low[0] + .5), y); if (menu) check(false, "a menu"); gone = n0 - (await S()).jams[0].loops[0].notes.length; }
    check(gone === 1, "right click on a note: gone, on an empty place: nothing is added"); await page.click("#undo"); }
  check(await page.locator(".pump.off #pa").isVisible(), "PUMP at 0: its others are there, dimmed"); await page.locator("#pu").fill("45"); check((await S()).jams[0].pump === 45 && !await page.locator(".pump.off").count(), "PUMP, and they are lit"); await page.locator("#pu").dispatchEvent("change");
  await page.locator("#pa").fill("20"); await page.locator("#pr").fill("80"); await page.selectOption("#po", "1"); await shot("pump");
  { const m = TP.open(load("a.tadpoles")), q = TP.jamWrite((await S()).jams[0]), e = TP.jamRead(q); check(TP.jamOk(q.data) && [e.pump, e.pumpA, e.pumpR, e.pumpOn].join() === "45,20,80,1", "its ATTACK, RELEASE and whom it pushes"); m.jams[0] = q; put("pumped.tadpoles", TP.make(m));
    sim("restore out:pumped.tadpoles\ntap SEQ\ntap SAVE\nexpect Jd 1\ntap SAVE\nwait 60\nexpect Jf 1\nexpect Mu 45\nexpect Ma 20\nexpect Mr 80\nexpect Mh 1\nturn SELECT 3\ntap SEQ\nturn K1 1\npress EDIT\nwait 100\nturn K2 5\nturn K3 -5\nturn K4 2\nrelease EDIT\ntap SAVE\nexpect Jd 0\ntap SAVE\nwait 1500\nbackup out:pumped2.tadpoles\n");
    const x = TP.open(load("pumped2.tadpoles")).jams.filter(Boolean).map((q) => TP.jamRead(q)).find((q) => q.pumpA !== 20); check(x && x.pumpA > 20 && x.pumpR < 80 && x.pumpOn === 3, "and turned on the FM-1, read here: " + (x && [x.pump, x.pumpA, x.pumpR, x.pumpOn])); }
  // what is shown: a click anywhere in a box, or its button; LONG's notes, only to be looked at; MUTE and From start are only for the ear
  { const box = (k) => page.locator(`#tracks [data-q="${k}"]`), lp = () => page.textContent("#vL .lp"), before = JSON.stringify(await S());
    await box(1).click({ position: { x: 8, y: 8 } }); check((await lp()) === "LOOP 2", "LOOP 2, by a click on its edge"); await box(0).locator("label:has(#lv0)").click({ position: { x: 5, y: 8 } }); check((await lp()) === "LOOP 1", "LOOP 1, by the word Volume");
    await box("l").click({ position: { x: 8, y: 8 } }); check((await lp()) === "LONG" && !await page.isVisible("#lane"), "LONG, by a click"); await shot("longview"); await page.click("#lA"); await shot("longall"); await page.click("#l4"); await page.click("#lF"); await page.click("#lB");
    await ed("roll", 20, 200); check(JSON.stringify(await S()) === before, "its notes are only to be looked at");
    const n = await page.evaluate(() => { const o = __t.S().jams[0].long; return __t.longNotes(o).notes.map((n) => n.map((v) => +v.toFixed(1))); }); check(n.length === 2 && n[1][2] - n[0][2] === 4 && n[0][1] - n[0][0] > 12 && n[0][1] - n[0][0] < 17, "LONG's two notes: " + JSON.stringify(n));
    await box(1).locator(".pickme").click(); check((await lp()) === "LOOP 2", "its Show"); await box("l").locator(".pickme").click(); check((await lp()) === "LONG", "LONG's Show"); await box(0).locator(".pickme").click(); await box("d").locator(".pickme").click(); await page.waitForTimeout(700); check(await page.evaluate(() => { const b = document.getElementById("drum").getBoundingClientRect(); return b.top >= 0 && b.bottom <= innerHeight; }), "the DRUMS' Show: they are in sight");
    const loud = () => page.evaluate(() => { const x = __t.X(); let t = 0; for (let i = 0; i < 60; i++) { x.web_render(1024); const b = new Float32Array(x.memory.buffer, x.web_out_l(), 1024); for (const v of b) t += v * v; } return t; });
    await page.click("#play"); await page.waitForTimeout(300); const all = await loud(); for (const k of [3, 1, 2, 0]) await page.click(`[data-m="${k}"]`); await loud(); await loud(); const none = await loud(); check(all > 1 && none < all / 1e4, `MUTE: all four, silent (${all.toFixed(1)}, ${none.toExponential(1)})`);
    await page.click('[data-m="3"]'); check(await loud() > .1 && await page.evaluate(() => !!__t.clock()), "the drums again, while it plays on"); for (const k of [1, 2, 0]) await page.click(`[data-m="${k}"]`);
    // STOP stands where it is, PLAY goes on from there, and STOP twice goes to the beginning. A note can be tried meanwhile
    const at = () => page.evaluate(() => { const c = __t.clock(); return c && c[2]; }); await page.waitForTimeout(900); await page.click("#stop"); const a = await at(); await page.waitForTimeout(500); check(a > 20 && await at() === a, "STOP: it stands at " + a);
    await page.keyboard.press("g"); await page.waitForTimeout(200); check(await at() === a, "a note tried: it stands there still"); await page.click("#play"); await page.waitForTimeout(400); const b = await at(); check(b >= a && b < a + 10, `PLAY: on from there (${a}, ${b})`);
    await page.click("#stop"); await page.click("#stop"); check(await at() === null, "STOP twice: the beginning"); await page.click("#play"); await page.waitForTimeout(450); const c = await at(); check(c !== null && c < 8, "and PLAY from there: " + c); await page.keyboard.press("Escape"); await page.click("#stop"); await page.click("#stop");
    for (const w of [1500, 1280, 1100, 900, 700, 375]) { await page.setViewportSize({ width: w, height: 800 }); await page.evaluate(() => scrollTo(0, 900)); await page.waitForTimeout(80);
      const r = await page.evaluate(() => { const R = (e) => e.getBoundingClientRect(), t = R(document.getElementById("trans")); return { top: t.top, l: t.left, r: t.right, h: t.height, w: innerWidth, sw: document.documentElement.scrollWidth, in: [...document.querySelectorAll("#trans>*")].every((e) => R(e).right <= t.right && R(e).left >= t.left), off: [...document.querySelectorAll("#tracks .track")].map((e) => Math.round(R(e.querySelector(".acts .mute")).left - R(e).left)), ys: [...document.querySelectorAll("#tracks .acts")].map((e) => R(e.querySelector(".mute")).top === R(e.querySelector(".pickme")).top) }; });
      check(r.top >= 0 && r.top < 20 && r.l >= 0 && r.r <= r.w && r.h < 64 && r.sw <= r.w && r.in, `${w} wide: PLAY and STOP in sight, scrolled down ${JSON.stringify(r)}`); check(new Set(r.off).size === 1 && r.ys.every(Boolean), `${w} wide: Mute and Show to the left in all boxes`); await shot("bar" + w); }
    await page.setViewportSize({ width: 1200, height: 900 }); await page.evaluate(() => scrollTo(0, 0)); check(JSON.stringify(await S()) === before, "nothing of it in the slot"); }
  { await file("fileAll", "a.tadpoles"); await answer("", "Open"); await said("a.tadpoles is open"); const r = (await rows())[0]; check(r[1] === "SMACK M SAX UP", "slot 1, empty: what Tadpole comes with"); await pick("0"); const q = (await S()).jams[0]; check(q.name === "SMACK M SAX UP" && q.bpm === 165 && q.loops[1].notes.length > 0, "opened, to be changed"); await shot("smack"); await page.click("#undo"); check(!(await S()).jams[0], "and back"); await file("fileAll", "long.tadpoles"); await said("long.tadpoles is open"); await pick("0"); }
  await page.locator("#gv").fill("60"); await page.click("#gO"); { const q = (await S()).jams[0]; check(q.long.vol === 60 && !q.long.on, "LONG quieter, and off"); } await page.click("#gX"); check((await S()).jams[0].long === null, "deleted"); await page.click("#undo"); await page.click("#undo"); check((await S()).jams[0].long.on === 1, "and back");
  await page.click("#lic"); { const t = await text("lics"); check(["GNU General Public License", "Mozilla Public License", "Permission is hereby granted", "SIL OPEN FONT LICENSE Version 1.1"].every((x) => t.toLowerCase().includes(x.toLowerCase())), "the licences: " + t.length + " letters"); } await page.click("#licX");
  // for other programs: a ZIP of WAVs, as long as each other before the last has rung out, which make the whole together, and the notes
  const dig = (z) => { const o = {}; for (let i = 0; z.readUInt32LE(i) === 0x04034b50;) { const n = z.readUInt16LE(i + 26), x = z.readUInt16LE(i + 28), l = z.readUInt32LE(i + 18), a = i + 30 + n + x, d = z.subarray(a, a + l); check(PB.crc32(Uint8Array.from(d)) === z.readUInt32LE(i + 14), "in the ZIP: " + z.toString("utf8", i + 30, i + 30 + n)); o[z.toString("utf8", i + 30, i + 30 + n).replace(/^.*?BPM ?/, "")] = d; i = a + l; } return o; };
  const pcm = (b) => { check(b.readUInt32LE(24) === 44100 && b.readUInt16LE(34) === 24 && b.readUInt16LE(22) === 2, "44.1 kHz, 24 bits, stereo"); const a = b.indexOf("data") + 8, v = new Float64Array((b.length - a) / 3 | 0); for (let i = 0; i < v.length; i++) v[i] = b.readIntLE(a + 3 * i, 3) / 8388608; return v; };
  const rms = (f, n) => { let s = 0; for (let i = 0; i < n; i++) s += f(i) ** 2; return Math.sqrt(s / n); };
  const bring = async (n) => { const [d] = await Promise.all([page.waitForEvent("download", { timeout: 40000 }), page.click("#xGo")]); await d.saveAs(path.join(dir, n)); return d.suggestedFilename(); };
  await file("fileAll", "long.tadpoles"); await answer("", "Open"); await said("long.tadpoles is open"); await pick("0"); await page.click("#ex"); await page.check("#xD"); await page.screenshot({ path: path.join(dir, "export.png") });
  { const n = await bring("export.zip"); check(/^JAM 1 \d{4}-\d\d-\d\d 116BPM.*\.zip$/.test(n), "exported: " + n); const z = dig(fs.readFileSync(path.join(dir, "export.zip")));
    check(Object.keys(z).sort().join() === ".mid,.wav,DRUMS DRY.wav,DRUMS.wav,LONG DRY.wav,LONG.wav,LOOP 1 DRY.wav,LOOP 1.wav", "every part, by itself and dry, and the notes");
    const all = pcm(z[".wav"]), ps = ["DRUMS.wav", "LONG.wav", "LOOP 1.wav"].map((k) => pcm(z[k])), m = Math.min(...ps.map((p) => p.length), all.length); const left = rms((i) => all[i] - ps[0][i] - ps[1][i] - ps[2][i], m) / rms((i) => all[i], m);
    check(left < .06, `the parts together are the whole, but for ${(100 * left).toFixed(1)} %`); check(rms((i) => all[i], 2 * 441) > .003, "it starts at the very beginning"); check(z[".mid"].toString("latin1", 0, 4) === "MThd" && z[".mid"].readUInt16BE(12) === 480, "a MIDI file"); }
  await page.click("#gO"); await page.click("#ex"); await page.uncheck("#xS"); await page.uncheck("#xD"); await page.uncheck("#xN"); await page.selectOption("#xE", "1"); { const n = await bring("cut.wav"), b = fs.readFileSync(path.join(dir, "cut.wav")); const l = pcm(b).length / 2, want = 64 * 15 * 44100 / 116; check(n.endsWith(".wav") && Math.abs(l - want) < 2, `once round, cut: ${l} samples, ${want.toFixed(1)} asked`); }
  await page.click("#ex"); await page.selectOption("#xR", "3"); await page.click("#xGo"); await page.click("#wX"); await said("Stopped"); check(true, "stopped halfway");
  // ACID: a click on a note is its accent, another one puts it back, right click still takes the note away; the steps of a preset
  await file("fileAll", "turned.tadpoles"); await answer("", "Open"); await said("turned.tadpoles is open"); await pick("2");
  { const at = async () => page.evaluate(() => { const l = __t.S().jams[2].loops[0]; return l.notes.map((n) => [n.a, n.n, n.l, n.f || 0]); }), before = await at(), b = await page.$eval("#roll", (c) => [c.getBoundingClientRect().width, c.getBoundingClientRect().height]);
    const n = before[0]; let y = 0; const c = page.locator("#roll"); const px = 62 + (b[0] - 62) / 64 * (n[0] + .3), click = async () => { await c.scrollIntoViewIfNeeded(); const o = await c.boundingBox(); await page.mouse.click(o.x + px, o.y + y); };
    for (y = 26; y < b[1]; y += 7) { await click(); const now = await at(); if (now.length === before.length && now.some((k) => k[3])) break; if (JSON.stringify(now) !== JSON.stringify(before)) await page.click("#undo"); }
    const now = await at(); check(now.length === before.length && now.filter((k) => k[3]).length === 1, "ACID: a click on a note switches its accent, and the note stays"); await page.locator("#roll").screenshot({ path: path.join(dir, "roll.png") });
    await click(); check(JSON.stringify(await at()) === JSON.stringify(before), "another click: as it was"); const menu = await right("roll", px, y); check(!menu && (await at()).length === before.length - 1, "right click: gone"); await page.click("#undo"); check((await at()).length === before.length, "and back");
    await shot("acid_loop"); }
  await page.click("#tS"); await pick("p17"); const sixteen = page.locator('[data-a]'); check((await sixteen.count()) === 16, "the accents of a preset: 16 steps");
  await sixteen.nth(1).click(); check((await page.evaluate(() => __t.S().presets[17].pre[50])) === (100 ^ 0x4A ^ 2), "a step switched on"); await shot("acid_sound"); await page.click("#tL");
  await page.click("#read"); await answer("not sent are lost", "Read again"); await page.waitForFunction(() => !document.getElementById("wk").open && document.getElementById("todo").hidden); check((await loops()).startsWith("1 JAM 1,2"), "the FM-1's again");
  const hurt = load("a.tadpoles"); hurt[900] ^= 4; put("hurt.tadpoles", hurt); await file("fileAll", "hurt.tadpoles"); await said("damaged"); check((await loops()).startsWith("1 JAM 1,2"), "a damaged backup: refused");
  // an FM-1 with v0.0.25: its backup says so. No answer; unplugged
  await page.evaluate((x) => { window.dev.image = Uint8Array.from(x); }, [...(() => { const x = TP.make(TP.open(load("a.tadpoles"))), put32 = (o, v) => [0, 8, 16, 24].forEach((n, k) => { x[o + k] = v >>> n; }); x[4] = 13; put32(12, PB.crc32(x, 0, 12)); put32(x.length - 4, PB.crc32(x, 0, x.length - 4)); return x; })()]);
  await page.click("#read"); await answer("doesn't run Tadpole", "OK"); check(true, "an FM-1 with an earlier Tadpole: said so");
  await page.evaluate(() => { window.dev.rx = () => {}; }); await page.click("#read"); await answer("holding HOME", "OK"); check((await loops()).startsWith("1 JAM 1,2"), "no answer: said so, nothing lost");
  await page.evaluate(() => window.unplug()); check((await text("conn")).startsWith("Connect "), "unplugged: Connect is back");
  await page.setViewportSize({ width: 420, height: 900 }); await shot("narrow"); check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), "it fits a narrow window");
  check(!errors.length, "no errors, and nothing fetched" + (errors.length ? ": " + errors.join("; ") : ""));
  await browser.close();
}
console.log(fails ? `${fails} FAILED` : "editor: all passed");
process.exit(fails ? 1 : 0);
