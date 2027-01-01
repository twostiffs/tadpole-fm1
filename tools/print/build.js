// SPDX-License-Identifier: GPL-3.0-only
// The printed quickstart and cheatsheet, A4, black and white:  node build.js OUT-FOLDER     (needs Playwright and its Chromium)
// The words are here, the drawings in art.js. Follow MANUAL.md: change VERSION and what the new version changes.
const VERSION = 'v0.1.2', DRAFT = '';     // DRAFT: '' when it is built
const { chromium } = require('playwright'), fs = require('fs'), path = require('path'), A = require('./art.js');
const OUT = process.argv[2] || '.';
const face = (w, n) => `@font-face{font-family:B;font-weight:${w};src:url(data:font/ttf;base64,${fs.readFileSync(path.join(__dirname, 'fonts/BarlowSemiCondensed-' + n + '.ttf')).toString('base64')})}`;
const CSS = face(500, 'Medium') + face(600, 'SemiBold') + face(700, 'Bold') + face(800, 'ExtraBold') + `
@page{size:210mm 297mm;margin:0} *{box-sizing:border-box;margin:0;padding:0} html{-webkit-print-color-adjust:exact;print-color-adjust:exact}
body{font:600 10pt/1.25 B;color:#000;background:#fff} svg{display:block;overflow:visible} svg text{font-family:B}
.page{width:210mm;height:297mm;padding:10mm 10mm 9mm;position:relative;break-after:page;display:flex;flex-direction:column;gap:4.5mm;overflow:hidden} .page:last-child{break-after:auto}
.box{border:.7mm solid #000;background:#fff;box-shadow:none;position:relative} .box::before{content:'';position:absolute;z-index:-1;left:1mm;top:1.2mm;width:100%;height:100%;background:#000;transform:translate(.2mm,.2mm)}
.page{z-index:0} .hero{overflow:visible}
.b{display:inline-block;border:.35mm solid #000;border-bottom-width:.8mm;border-radius:1.3mm;padding:0 1.3mm;font-weight:700;line-height:1.2;white-space:nowrap;background:#fff}
.k{display:inline-block;background:#000;color:#fff;border-radius:3mm;padding:.15mm 1.7mm;font-weight:700;line-height:1.2;white-space:nowrap}
.n{display:inline-flex;align-items:center;justify-content:center;background:#000;color:#fff;border-radius:50%;font-weight:800;flex:none}
h2{font:800 14pt/1 B;letter-spacing:.01em} h2 span{display:inline-block;background:#000;color:#fff;padding:.9mm 3mm 1.1mm;border-radius:4mm}
.ic{display:inline-block;vertical-align:middle;flex:none}
table{border-collapse:collapse;width:100%} td,th{text-align:left;vertical-align:middle} th{font-weight:800}
.foot{position:absolute;left:10mm;right:10mm;bottom:5mm;display:flex;justify-content:space-between;font-size:8pt;font-weight:600}
`;
const b = s => `<span class="b">${s}</span>`, k = s => `<span class="k">${s}</span>`;
const num = (n, mm, pt) => `<span class="n" style="width:${mm}mm;height:${mm}mm;font-size:${pt}pt">${n}</span>`;
const svg = (w, h, s, vb) => `<svg style="width:${w}mm;height:${h}mm" viewBox="${vb || `0 0 ${w} ${h}`}">${s}</svg>`;
const tag = (x, y, h) => `<rect x="${x}" y="${y}" width="${h * 2.45}" height="${h}" rx="${h / 2}" fill="#fff" stroke="#000" stroke-width=".9"/>${A.text(x + h * 1.225, y + h * .7, VERSION, h * .57, { w: 800 })}`;
const foot = (a, c) => `<div class="foot"><span>${a}</span><span>${c}</span></div>`;
const bubble = (x, y, w, h, s, size, tail) => `<g><path d="${tail}" stroke="#000" stroke-width="1.4" stroke-linejoin="round" fill="#000"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${h / 2}" fill="#fff" stroke="#000" stroke-width=".8"/><path d="${tail}" fill="#fff"/>${A.text(x + w / 2, y + h / 2 + size * .35, s, size, { w: 800 })}</g>`;

/* ------------------------------------------------------------------ quickstart --- */
const QCSS = `
.legend{font-size:9.6pt;line-height:1.18} .legend div{display:flex;gap:2mm;align-items:center;margin-bottom:1.75mm}
.cards{display:grid;gap:4.5mm} .card{padding:3mm 3.2mm 3mm;display:flex;flex-direction:column} .card h3{font:800 13.5pt/1.02 B;display:flex;align-items:center;gap:2mm;margin-bottom:1.6mm}
.card p{font-size:10.2pt;line-height:1.3} .card p+p{margin-top:1mm} .art{display:flex;justify-content:center;margin:auto 0}`;
const card = (n, t, art, p) => `<div class="box card"><h3>${n ? num(n, 7.4, 14) : ''}<span>${t}</span></h3>${art ? `<div class="art">${art}</div>` : ''}${p.map(s => `<p>${s}</p>`).join('')}</div>`;
const bigKey = (s, w = 15, on) => A.key(0, 0, w, 10, s, 4.6, on);
const at = (x, y, s) => `<g transform="translate(${x} ${y})">${s}</g>`;
const plus = (x, y) => A.text(x, y, '+', 7, { w: 800 });
const arrow = (x, y) => `<path d="M${x} ${y}h4.2" stroke="#000" stroke-width="1" stroke-linecap="round"/><path d="M${x + 4} ${y - 1.8}l3 1.8l-3 1.8z"/>`;

const own = s => `<svg class="ic" style="width:8mm;height:8mm" viewBox="-18 -18 38 39">${A.disc(2, 3, 17.2)}${A.disc(0, 0, 17.2)}${A.disc(0, 0, 14.8, '#fff')}${s}</svg>`;
const note = own(A.rect(-9, -8, 5, 16) + A.rect(-2.5, -8, 5, 16) + A.rect(4, -8, 5, 16));
const beat = own('<path d="M-6 8L-2.5 -9H2.5L6 8Z" fill="none" stroke="#000" stroke-width="2.4" stroke-linejoin="round"/>' + A.stick(0, 4, 7, -7, 2.2));
const env = own('<path d="M-10 8L-5 -8L-1 -1H5L10 8" fill="none" stroke="#000" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>');
const long = own(A.disc(-7, 0, 3.6) + A.rect(-2, -1.5, 13, 3));
const quick = `
<section class="page">
  <div class="box hero" style="height:59mm"><svg style="width:188.6mm;height:57.6mm;overflow:hidden" viewBox="0 1.8 188.6 57.6">${A.sky(188.6, 60.6, 147, 29)}
    ${A.tadpole(147, 28.5, 19)}${bubble(107, 6.5, 22, 9.5, 'HELLO!', 5.4, 'M121 14.6L130.5 20L126 13.5Z')}
    ${A.comic(9, 27, 'TADPOLE', 24)}<rect x="9" y="33.6" width="62" height="11.4" rx="5.7"/>${A.text(40, 42.1, 'QUICKSTART GUIDE', 7.6, { c: '#fff', w: 800 })}${tag(74, 34.3, 10)}
    <rect x="9" y="47.6" width="119" height="7" rx="3.5" fill="#fff"/>${A.text(12, 52.4, 'A playful looper-style groovebox, also for an Otamatone or other monophonic instrument', 3.2, { a: 'start' })}</svg></div>
  <div style="display:flex;gap:5.5mm;align-items:center">
    ${svg(127, 76.3, A.device({ marks: [['A', 62, 100], ['B', 172, 100], ['C', 62, 198], ['D', 172, 198], ['E', 46, 256], ['F', 662, 100], ['G', 870, 100], ['H', 34, 326]] }), '0 0 1000 603')}
    <div class="legend" style="flex:1">
      ${[['A', '<b>MASTER</b> volume'], ['B', '<b>SELECT</b> how much of all effects'], ['C', '<b>PRESETS</b> choose a sound'], ['D', '<b>ALGORITHM</b> choose the instrument'], ['E', '<b>OCT− OCT+</b> lower and higher'], ['F', '<b>KNOB 1, 2</b> shape the instrument'], ['G', '<b>KNOB 3, 4</b> the filter, or an effect'], ['H', '<b>Keys</b> play up to eight at once']].map(([n, t]) => `<div>${num(n, 5.4, 10)}<span>${t}</span></div>`).join('')}
    </div></div>
  <div class="cards" style="grid-template-columns:repeat(3,1fr);grid-template-rows:1fr 1fr;flex:1">
    ${card(1, 'Switch on', svg(52, 28, A.tadpole(20, 13, 10.8, 'yawn') + A.text(43, 7, 'YAWN', 5.4, { w: 800 })), ['The tadpole wakes up. In a hurry? Press any key.'])}
    ${card(2, 'Pick a sound', svg(52, 28, A.knob(26, 7, 5) + A.turn(26, 7, 7.2) + A.keys(1, 15.6, 50, 11.4)), [`Turn ${k('PRESETS')} and play the keys. 17 sounds are built in.`])}
    ${card(3, 'Bend it', svg(52, 27, [0, 1, 2, 3].map(i => A.knob(5.8 + 13.4 * i, 11, 4.1) + A.turn(5.8 + 13.4 * i, 11, 5.7) + A.text(5.8 + 13.4 * i, 22.5, 'KNOB ' + (i + 1), 3.6)).join('')), [`Turn ${k('KNOB 1')} to ${k('KNOB 4')} and hear what happens.`])}
    ${card(4, 'Start a beat', svg(52, 15, at(0.5, 2, bigKey('SEQ', 12)) + arrow(13.4, 7.3) + A.knob(26.4, 7.3, 3.4) + A.turn(26.4, 7.3, 4.8) + arrow(32.5, 7.3) + at(40, 2, bigKey(['PLAY', 'STOP'], 11.5))), [`Press ${b('SEQ')}. Choose a beat with ${k('KNOB 1')} and press ${b('PLAY')}.`])}
    ${card(5, 'Record a loop', svg(52, 15, at(0, 1.6, bigKey('HOME', 12)) + arrow(12.9, 7.3) + at(20, 1.9, bigKey('REC', 11)) + [1, 2, 3, 4].map(i => `<circle cx="${30.2 + 4.7 * i}" cy="4.2" r="2" fill="#fff" stroke="#000" stroke-width=".5"/>` + A.text(30.2 + 4.7 * i, 5.3, i, 3.1, { w: 800 })).join('') + A.text(42, 13, 'PLAY!', 5, { w: 800 })), [`Press ${b('HOME')}, then ${b('REC')}. Wait for four clicks and play. After one round it plays back.`])}
    ${card(6, 'Add another', svg(52, 15, A.knob(6, 7.3, 3.6) + A.turn(6, 7.3, 5.1) + arrow(12.4, 7.3) + at(21, 2, bigKey('REC', 11)) + arrow(33.6, 7.3) + A.text(46.4, 9, 'JAM', 5, { w: 800 })), [`New sound with ${k('PRESETS')}, then ${b('REC')} again. Pick a third and play on top.`])}
  </div>
  <div class="box" style="padding:2.2mm 4mm;margin-bottom:3.5mm;font-size:10.6pt;display:flex;gap:4mm;justify-content:space-between;align-items:center"><span style="font-weight:800;font-size:13pt">Lost?</span><span>${b('HOME')} takes you to the main screen.</span><span>Hold it there to undo what you turned.</span></div>
  ${foot('Turn over to save your jam and go further', `Tadpole ${VERSION}${DRAFT}, unofficial firmware for the M-VAVE FM-1`)}
</section>
<section class="page" style="gap:3.3mm">
  <h2><span>KEEP IT</span></h2>
  <div class="cards" style="grid-template-columns:repeat(3,1fr);height:51mm">
    ${card('', 'Save your sound', svg(52, 13, at(6, 1, bigKey('SAVE', 14)) + arrow(22.7, 6.3) + at(32, 1, bigKey('SAVE', 14))), [`On the main screen, press ${b('SAVE')} twice. It becomes a preset of your own, from 18 on.`])}
    ${card('', 'Save the jam', svg(52, 13, at(0.5, 1, bigKey('SAVE', 12)) + arrow(13.4, 6.3) + A.knob(26.4, 6.3, 3.4) + A.turn(26.4, 6.3, 4.8) + arrow(32.5, 6.3) + at(40, 1, bigKey('SAVE', 11.5))), [`The same on the SEQ page, with 16 slots on ${k('KNOB 1')}. Loops you have not saved are gone when you switch off.`])}
    ${card('', 'Change it later', svg(52, 13, `<rect x="12" y=".6" width="28" height="11.6" rx="1.4" fill="#fff" stroke="#000" stroke-width=".7"/><path d="M12 3.4H40" stroke="#000" stroke-width=".6"/><path d="M8 13H44" stroke="#000" stroke-width="1.2" stroke-linecap="round"/>` + [[15, 8.6, 5], [21, 6.6, 3], [25, 5, 6], [32, 7.6, 5]].map(a => A.rect(a[0], a[1], a[2], 1.5)).join('')), ['You can’t change single notes on the FM-1. Record the loop again, or change it in the web-based editor, which also exports WAV and MIDI.'])}
  </div>
  <h2><span>MAKE IT YOURS</span></h2>
  <div class="box" style="padding:3mm 4mm;font-size:10.2pt"><table class="mine">
    ${[['galaxy', b('FX'), 'Effects', `${k('KNOB 1')} chooses one, ${k('KNOB 2')} how much. ${k('SELECT')} moves to the next: up to three.`],
       ['slicer', `${b('FX')} ${b('FX')}`, 'Slicer', `Chops a long note into a rhythm. The white keys are the steps. ${k('KNOB 1')} all the way left: off.`],
       ['arp', b('ARP'), 'Arpeggio', `One note becomes a pattern. ${k('KNOB 1')} chooses the chord, all the way left: off.`],
       ['env', b('ENV'), 'Envelope', `How notes begin and end. ${b('ENV')} again: the same for the filter.`],
       ['lfo', b('LFO'), 'LFO', `Turns a knob for you. ${k('KNOB 1')} chooses which, ${k('KNOB 2')} how much.`],
       ['long', b('SEQ'), 'Long', `Choose LONG with ${k('SELECT')}, press ${b('REC')} and jam over your loops for minutes.`],
       ['hold', b('SEL'), 'Hold', 'Holds currently played notes while you play over them. Again: let go.'],
       ['', b('EDIT'), 'Scale', `Tap on the main screen: notes snap to a scale. Hold and turn ${k('KNOB 1')} to choose it.`],
       ['', b('PLAY'), 'Tempo', `Hold ${b('PLAY')} and turn ${k('KNOB 1')}.`]].map(([i, c, t, s]) => `<tr><td style="width:10mm;padding:.55mm 0">${i === 'env' ? env : i === 'long' ? long : i ? A.icon(i, 8) : c.includes('EDIT') ? note : beat}</td><td style="width:19mm">${c}</td><td style="width:21mm;font-weight:800;font-size:11.5pt">${t}</td><td>${s}</td></tr>`).join('')}</table></div>
  <h2><span>PLAY IT WITH AN OTAMATONE</span></h2>
  <div style="flex:1;display:flex;flex-direction:column;justify-content:space-between;padding-bottom:4mm">
  ${(() => { const bx = (x, y, w, h, t, u, inv) => `<rect x="${x + 1}" y="${y + 1.2}" width="${w}" height="${h}" rx="3"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="3" fill="${inv ? '#000' : '#fff'}" stroke="#000" stroke-width=".7"/>` + A.text(x + w / 2, y + h / 2 + (u ? -.4 : 1.4), t, 4.1, { c: inv ? '#fff' : '#000' }) + (u ? A.text(x + w / 2, y + h / 2 + 4, u, 3.5, { c: inv ? '#fff' : '#000', w: 600 }) : ''); const c = d => `<path d="${d}" fill="none" stroke="#000" stroke-width="1" stroke-linecap="round"/>`;
      return svg(190, 35.5, c('M24 25H42') + c('M66 21H90') + c('M66 29H90') + c('M116 25H128') + c('M155 25H166') + c('M141.5 17V11') +
        `<g transform="rotate(24 13 24)"><rect x="10.6" y="0" width="5.2" height="20" rx="2.6"/><rect x="12.3" y="2.4" width="1.8" height="12" rx=".9" fill="#fff"/></g><circle cx="13" cy="25" r="10.4" fill="#fff" stroke="#000" stroke-width="1.1"/>${A.disc(9.4, 23, 1.3)}${A.disc(16.6, 23, 1.3)}<path d="M8 28.4q5 2.8 10 0" fill="none" stroke="#000" stroke-width="1.1" stroke-linecap="round"/>` +
        A.text(33.5, 23.2, '4-pole', 3.5) + A.text(33.5, 29.2, 'cable', 3.5) + bx(42, 17, 24, 16, 'Headset', 'splitter') + A.text(78.5, 19.2, 'mic', 3.5) + A.text(78.5, 33, 'headphone', 3.5) + bx(90, 17, 26, 16, 'USB', 'sound card') + bx(128, 17, 27, 16, 'USB-C splitter', 'with power') + bx(129.5, 2, 24, 9, 'USB charger') + bx(166, 17, 22, 16, 'FM-1', 'USB-C', 1)); })()}
  <p style="font-size:10.2pt;line-height:1.35"><b style="font-weight:800">Techno, Neo:</b> as in the picture, from the OTM Link jack. The headset splitter is only for a sound card with two jacks. <b style="font-weight:800">Deluxe:</b> a 3.5 mm cable from its headphone jack to the sound card’s mic jack, no headset splitter. Start with its volume low.<br><b style="font-weight:800">Something else?</b> Anything that plays one note at a time should work too: a synth, a flute or your voice in a microphone.<br><b style="font-weight:800">Where it sounds:</b> ${b('GLO')}, SOUND OUT. FM-1, OTAMATONE or SPLIT: you from the Otamatone, drums and loops from the FM-1.</p>
  <div class="box" style="height:36mm"><svg style="position:absolute;width:188.6mm;height:34.6mm;overflow:hidden" viewBox="0 1.5 188.6 34.6">${A.sky(188.6, 39.6, 160, 17, { top: .7 })}${A.tadpole(157, 18, 12.5)}<path d="M135 15L143.5 18.5L135 21Z" stroke="#000" stroke-width="1.4" stroke-linejoin="round"/><rect x="6" y="4.5" width="130" height="28" rx="6" fill="#fff" stroke="#000" stroke-width=".8"/><path d="M134.8 15.6L142.3 18.5L134.8 20.5Z" fill="#fff"/></svg>
    <div style="position:absolute;left:11.5mm;top:3.4mm;width:120mm;height:27mm;display:flex;flex-direction:column;justify-content:center;font-size:10.4pt"><p>Leave the headphone jacks of the FM-1 and the Otamatone empty. Switch on, wait for <b style="font-weight:800">HELLO!</b> on the screen and play. Tadpole follows your slides and sings them with the instrument you have chosen.</p><p style="font-weight:500;font-size:9pt;margin-top:.8mm">Tried so far: an Otamatone Techno and one sound card.</p></div></div></div>
  ${foot('More in the cheatsheet and the manual', `Tadpole ${VERSION}${DRAFT}, unofficial firmware for the M-VAVE FM-1`)}
</section>`;

/* ------------------------------------------------------------------ cheatsheet --- */
const CCSS = `
.page{gap:2.7mm;font-size:8.8pt;line-height:1.16} h2{font-size:11pt;margin-bottom:1mm} h2 span{padding:.6mm 2.4mm .8mm}
.b{border-width:.3mm;border-bottom-width:.65mm;border-radius:1.1mm;padding:0 1mm} .k{padding:.1mm 1.4mm}
.t{border:.6mm solid #000} .t td,.t th{padding:.47mm 1.3mm;border-bottom:.2mm solid #000} .t tr:last-child td{border-bottom:0} .t th{background:#000;color:#fff;font-size:8.6pt;border:0}
.t td+td,.t th+th{border-left:.2mm solid #000} .t td:first-child{font-weight:800;white-space:nowrap} .two{display:grid;grid-template-columns:1fr 1fr;gap:5mm}
.head{height:21mm} .d{color:#000;font-weight:500} .run{line-height:1.36} .pr td{padding:.82mm 1.2mm} .s2{font-size:9.1pt}`;
const head = (t, s) => `<div class="box head"><svg style="width:188.8mm;height:19.8mm;overflow:hidden" viewBox="0 0 188.8 19.8">${A.sky(188.8, 19.8, 16, 9, { top: .55 })}${A.tadpole(14, 9.2, 6.6)}${A.comic(31, 14.2, 'TADPOLE', 12.5)}<rect x="86" y="4.8" width="74" height="10.4" rx="5.2"/>${tag(162.5, 5.2, 9.6)}${A.text(123, 12.1, t, 6, { c: '#fff', w: 800 })}</svg></div>`;
const tbl = (h, rows, w = [], cls = '') => `<table class="t ${cls}">${w.length ? `<colgroup>${w.map(x => `<col style="width:${x}">`).join('')}</colgroup>` : ''}${h ? `<tr>${h.map(x => `<th>${x}</th>`).join('')}</tr>` : ''}${rows.map(r => `<tr>${r.map(x => `<td>${x}</td>`).join('')}</tr>`).join('')}</table>`;
const PAT = ['STRAIGHT', 'OFF-BEAT', 'QUARTERS', 'LONG', 'GALLOP', 'DOTTED', 'PUSH', 'CLAVE', 'TRANCE', 'PUMP', 'BROKEN'], DR = ['KICK', 'SNARE', 'HAT', 'OPEN', 'PERC', 'CRASH'];

const cheat = `
<section class="page">
  ${head('CHEATSHEET: CONTROLS')}
  <div><h2><span>WHAT THE KNOBS DO ON EACH PAGE</span></h2>
  ${tbl(['Page', 'Press', 'SELECT', 'KNOB 1', 'KNOB 2', 'KNOB 3', 'KNOB 4', 'EDIT'], [
    ['Main screen', b('HOME'), 'all effects, 0 to 100 %', 'the instrument', 'the instrument', 'CUTOFF *', 'RESONANCE *', 'snap to scale'],
    ['Effects', b('FX'), 'place 1, 2 or 3', 'EFFECT', 'AMOUNT', 'its own', 'its own', 'SYNCED or FREE'],
    ['Slicer', `${b('FX')} ${b('FX')}`, 'STEPS, 1 to 16', 'PATTERN or OFF', 'AMOUNT', 'SPEED', 'EDGE', 'before or after FX'],
    ['LFO', b('LFO'), 'LFO 1 or 2', 'TARGET', 'AMOUNT', 'SPEED', 'SHAPE', 'SYNCED or FREE'],
    ['Amp envelope', b('ENV'), '', 'ATTACK', 'DECAY', 'SUSTAIN', 'RELEASE', ''],
    ['Filter envelope', `${b('ENV')} ${b('ENV')}`, '', 'ATTACK', 'DECAY', 'SUSTAIN', 'AMOUNT', ''],
    ['Accents (ACID)', `3 × ${b('ENV')}`, 'white keys: the steps', 'SHAPE', 'ACCENT', 'CUTOFF *', 'RESONANCE *', ''],
    ['Arpeggio', b('ARP'), '', 'CHORD or OFF', 'PATTERN', 'SPEED', 'OCTAVES', ''],
    ['Drums', b('SEQ'), 'drums, loops or LONG', 'BEAT', 'VOLUME', 'TEMPO', 'REVERB', 'drum machine'],
    ['Loop 1, 2', b('SEQ'), 'drums, loops or LONG', 'STEPS', 'VOLUME', 'SPEED', 'TIMING', 'effects on or off'],
    ['Long', b('SEQ'), 'drums, loops or LONG', 'ON or OFF', 'VOLUME', '', '', ''],
    ['Mixer', `${b('SEQ')} ${b('SEQ')}`, 'drums, loops or you', 'PAN', 'VOLUME', 'SIZE of reverb', 'REVERB', ''],
    ['… hold EDIT', '', '', 'PUMP', 'ATTACK', 'RELEASE', 'what it pushes', ''],
    ['Drum machine', `${b('SEQ')} ${b('EDIT')}`, 'which drum', 'BAR', 'VOLUME', 'SOUND', 'TUNE', 'back'],
    ['… hold a step', '', 'NUDGE', 'HITS, also slow', 'SHAPE', 'CHANCE', 'WHEN', ''],
    ['… hold EDIT', '', '', 'COPY the bar', 'LENGTH', '', '', ''],
    ['Save', b('SAVE'), 'what to do', 'which number', '', '', '', ''],
    ['Settings', b('GLO'), 'which row', 'change it', '', '', '', '']],
    ['24mm', '20mm', '30.5mm', '24.5mm', '21.5mm', '21.5mm', '21.5mm', '26.5mm'])}
  <div style="margin-top:1.2mm">* or an effect’s setting that you choose: hold ${b('FX')} and turn ${k('KNOB 3')} or ${k('KNOB 4')}. &ensp; The same button again: home. FX, ENV and SEQ have two pages, ENV three with ACID.</div></div>
  <div><h2><span>TAP OR HOLD</span></h2>
  ${tbl(['', 'Tap', 'Hold'], [
    [b('PLAY'), 'start and stop drums and loops', `${k('KNOB 1')} tempo &ensp; ${k('KNOB 2')} swing &ensp; or tap ${b('REC')} in time`],
    [b('REC'), 'record a loop, stop recording', `${k('SELECT')} which loop &ensp; ${b('EDIT')} empty it &ensp; (change notes: in the editor)`],
    [b('SEL'), 'hold currently played notes; again: let go', `${k('KNOB 1')} volume &ensp; ${k('KNOB 2')} octave of the held notes`],
    [b('EDIT'), 'main screen: snap to scale, on or off', `${k('KNOB 1')} scale &ensp; ${k('KNOB 2')} how hard it snaps &ensp; a key: root note`],
    [`${b('OCT−')} ${b('OCT+')}`, 'lower, higher', `${k('KNOB 1')} fine tune &ensp; ${k('KNOB 2')} transpose`],
    [b('SAVE'), 'save the sound; on the SEQ page the loops', 'save the sound as a new preset'],
    [b('HOME'), 'main screen', 'on the main screen: undo your changes to the preset'],
    [`${b('FX')} ${b('LFO')} ${b('ENV')} ${b('ARP')}`, 'open the page', 'one second, then let go: switch it all off, or on again']],
    ['37mm', '62mm', 'auto'])}</div>
  <div class="two"><div><h2><span>KEYS ON THE SLICER PAGE</span></h2>${svg(92.5, 21, A.keys(0, 0, 92.5, 21, { white: i => ({ t: i + 1 }), black: i => ({ t: 'ABCDEFGHIJK'[i] }) }))}
      <div class="run" style="margin-top:1.2mm">White: steps on and off. Black: ready patterns. ${PAT.map((p, i) => `<b>${'ABCDEFGHIJK'[i]}</b>&nbsp;${p}`).join(' ')}</div></div>
    <div><h2><span>KEYS IN THE DRUM MACHINE</span></h2>${svg(92.5, 21, A.keys(0, 0, 92.5, 21, { white: i => ({ t: i + 1 }), black: i => i < 6 ? { t: i + 1 } : { on: false } }))}
      <div class="run" style="margin-top:1.2mm">White: steps, tap for loud, soft, off. Black: play and choose a drum. ${DR.map((p, i) => `<b>${i + 1}</b>&nbsp;${p}`).join(' ')}</div></div></div>
  <div><h2><span>IF THE SCREEN SAYS</span></h2>
  ${tbl(null, [['NO ROOM', 'the effects’ memory is full: use fewer', 'PLUG IN SOUND CARD', 'check the cables and the splitter’s power'], ['PAUSED', 'your effect rests until you stop the loops', 'NO MIC', 'use a 4-pole cable, or another sound card'], ['TAKEN, FULL', 'hold REC and press EDIT to empty the loop', '3 FALLING BARS', 'too much at once: fewer effects or keys'], ['KEYS ARE OFF', 'LONG plays: press PLAY to stop it', 'CARD HAS NO SPEAKER', 'choose FM-1 as SOUND OUT']].map(r => [r[0], r[1], `<b style="font-weight:800">${r[2]}</b>`, r[3]]), ['29mm', '64mm', '35mm', 'auto'])}</div>
  ${foot(`${b('BUTTON')} &nbsp;${k('KNOB')}`, `Tadpole ${VERSION}${DRAFT}`)}
</section>
<section class="page s2">
  ${head('CHEATSHEET: SOUNDS')}
  <div class="two" style="grid-template-columns:97mm 1fr;gap:4mm"><div><h2><span>INSTRUMENTS</span></h2>
  ${tbl(['ALGORITHM', 'KNOB 1', 'KNOB 2'], [['SAX', 'BREATH', 'GROWL'], ['BRASS', 'BLOW, warm to blaring', 'MUTE'], ['STRINGS', 'BOW, light to hard', 'VIBRATO'], ['PAN FLUTE', 'BREATH, tone to air', 'OVERBLOW'], ['VOICE', 'VOWEL', 'SIZE'], ['ORGAN', 'DRAWBARS', 'ROTOR, still to fast'], ['PIANO', 'HAMMER, soft to hard', 'RING'], ['TOY PIANO', 'HAMMER, soft to hard', 'BATTERY, 100 is fresh'], ['PLUCK', 'TOUCH, soft to sharp', 'RING'], ['BELL', 'METAL, wood to metal', 'RING'], ['GROWLER', 'BITE, calm to angry', 'MOUTH, shut to ee'], ['ACID', 'SHAPE, saw to square', 'ACCENT'], ['SINE', 'FOLD, pure to sharp', 'FM, soft to metallic'], ['SQUARE', 'WIDTH', 'SUB, an octave below'], ['SAW', 'SPREAD, 1 to 5 saws', 'SYNC'], ['CHIP', 'BITS, fewer is rougher', 'RATE, lower is grittier']], ['22mm', '37mm', 'auto'])}</div>
  <div><h2><span>EFFECTS</span></h2>
  ${tbl(['', '', 'KNOB 3', 'KNOB 4'], [['delay', 'DELAY', 'TIME', 'REPEATS'], ['tape', 'TAPE DELAY', 'TIME', 'WOBBLE'], ['reverb', 'REVERB', 'SIZE', 'TONE'], ['galaxy', 'GALAXY', 'SIZE', 'LENGTH'], ['back', 'BACKWARDS', 'LENGTH', 'SPACE'], ['lofi', 'LO-FI REVERB', 'CRUNCH', 'SIZE'], ['chorus', 'CHORUS', 'SPEED', 'DEPTH'], ['trem', 'TREMOLO', 'SPEED', 'SHAPE'], ['drive', 'OVERDRIVE', 'TONE', 'GAIN'], ['fuzz', 'FUZZ', 'FILTER, up is darker', 'GAIN'], ['cass', 'CASSETTE', 'WOBBLE', 'SPEAKER'], ['grains', 'GRAINS', 'SIZE', 'PITCH'], ['reso', 'RESONATOR', 'RING', 'TONE']].map(([i, n, x, y]) => [A.icon(i, 4.55), `<b style="font-weight:800;white-space:nowrap">${n}</b>`, x, y]), ['7mm', '25mm', '32mm', 'auto'], 'fx')}</div></div>
  <div class="two" style="grid-template-columns:97mm 1fr;gap:4mm"><div><h2><span>SCALES, FROM C</span></h2>
  ${tbl(null, [['ALL NOTES', 'all 12', ''], ['MAJOR', 'C D E F G A B', ''], ['MINOR', 'C D Eb F G Ab Bb', ''], ['SWEDEN', 'C D Eb F G A Bb', 'dorian'], ['IRELAND', 'C D E F G A Bb', 'mixolydian'], ['SPAIN', 'C Db E F G Ab Bb', 'flamenco'], ['HUNGARY', 'C D Eb F# G Ab B', 'Hungarian minor'], ['UKRAINE', 'C D Eb F# G A Bb', 'Ukrainian dorian'], ['EGYPT', 'C D E- F G A B- (- quarter tone lower)', 'rast'], ['IRAN', 'C Db E F Gb Ab B', '“Persian”'], ['INDIA', 'C Db E F G Ab B', 'bhairav'], ['ETHIOPIA', 'C Db F Gb A', 'anchihoye'], ['GUINEA', '7 equal steps', 'balafon'], ['CHINA', 'C D E G A', 'pentatonic'], ['JAPAN', 'C D Eb G Ab', 'hirajoshi'], ['OKINAWA', 'C E F G B', 'ryukyu'], ['JAVA', '5 equal steps', 'slendro'], ['ANDES', 'C Eb F G Bb', 'minor pentatonic'], ['MISSISSIPPI', 'C Eb F Gb G Bb', 'blues']], ['21mm', '49mm', 'auto'], 'pr')}</div>
  <div style="display:flex;flex-direction:column;justify-content:space-between">
    <div><h2><span>ARPEGGIO</span></h2><div class="run"><b>CHORD</b> OCTAVE, FIFTH, MAJOR, MINOR, SUS 4, DIM, DOM 7, MAJOR 7, MINOR 7, DOM 9, MAJOR 9, MINOR 9, DREAMY, SCALE<br><b>PATTERN</b> UP, DOWN, UP AND DOWN, INSIDE OUT, PEDAL, TWICE, ROLL, RANDOM</div></div>
    <div><h2><span>LFO SHAPES</span></h2><div class="run">Sine, triangle, up, down, square, random, HUMAN (a new value for each note), DRIFT (wanders randomly, without jumps)</div></div>
    <div><h2><span>BEATS AND THEIR TEMPO</span></h2><div class="run">MOTORIK <b>153</b>, ROCK <b>116</b>, POP <b>126</b>, SYNTHWAVE <b>105</b>, TECHNO <b>128</b>, <span style="white-space:nowrap">DRUM N BASS <b>172</b></span>, JUNGLE <b>165</b>, AMBIENT <b>70</b>, DUB <b>72</b>, METRONOME, <span style="white-space:nowrap">MY BEAT</span> (your own)</div></div>
    <div><h2><span>SOUND OUT</span></h2><div class="run"><b>FM-1</b> or <b>OTAMATONE</b>: all from there. <b>SPLIT</b>: you from the Otamatone, drums and loops from the FM-1.</div></div>
    <div><h2><span>BUTTON LIGHTS</span></h2><div class="run"><b>Dark</b> does nothing here. <b>Glowing</b> can be pressed. <b>Half lit</b> is on elsewhere. <b>Lit</b> is on. <b>Blinking</b> waits for you.</div></div>
    <div><h2><span>ON THE MAIN SCREEN</span></h2><div style="display:grid;grid-template-columns:1fr 1fr;gap:.9mm 3mm;align-items:center">${[[A.icon('arp', 6), 'arpeggio is on'], [A.icon('slicer', 6), 'slicer is on'], [A.icon('hold', 6), 'a note is held'], [A.dark(4.6), 'an LFO moves this']].map(([i, t]) => `<div style="display:flex;gap:1.6mm;align-items:center"><span style="width:6.4mm;display:flex;justify-content:center">${i}</span>${t}</div>`).join('')}</div></div>
  </div></div>
  <div><h2><span>BUILT-IN PRESETS</span></h2><div class="box" style="border-width:.6mm;padding:1.6mm 2.5mm;columns:3;column-gap:5mm">${[['KITCHEN RADIO', 'sax'], ['WET CARPET', 'brass'], ['BEAR UPSTAIRS', 'growler'], ['SOCK ORCHESTRA', 'strings'], ['HOLIDAY TAPE 3', 'organ'], ['TOYS ARE LOST', 'toy piano'], ['PLUMBER DREAMS', 'pluck'], ['LOST AMBULANCE', 'sine'], ['WHALE DENTIST', 'sax'], ['CLOUD PARKING', 'voice'], ['SNOW ELEVATOR', 'piano'], ['OWL RECEPTION', 'pan flute'], ['NIGHT BUS RAVE', 'saw'], ['ANGRY MODEM', 'acid'], ['ESCALATOR RIOT', 'chip'], ['PIGEON AIRPORT', 'bell'], ['TABULA RASA', 'sine'], ['YOUR OWN', 'up to 47']].map(([n, i], j) => `<div style="display:flex;gap:1.6mm;break-inside:avoid;line-height:1.38"><b style="width:5mm;text-align:right;font-weight:800">${j + 1}${j === 17 ? '+' : ''}</b><b>${n}</b><span class="d">${i}</span></div>`).join('')}</div></div>
  ${foot(`${b('BUTTON')} &nbsp;${k('KNOB')}`, `Tadpole ${VERSION}${DRAFT}`)}
</section>`;

(async () => {
    const br = await chromium.launch(), pg = await br.newPage();
    for (const [name, title, css, html] of [['quickstart', 'Tadpole quickstart guide', QCSS, quick], ['cheatsheet', 'Tadpole cheatsheet', CCSS, cheat]]) {
        await pg.setContent(`<!doctype html><html lang="en"><meta charset="utf-8"><title>${title} ${VERSION}</title><style>${CSS}${css}</style><body>${html}</body></html>`);
        await pg.evaluate(() => document.fonts.ready);
        for (const m of await pg.evaluate(() => [...document.querySelectorAll('.page')].flatMap((p, i) => { const r = p.getBoundingClientRect(), mm = r.width / 210, f = p.querySelector('.foot').getBoundingClientRect(); const low = Math.max(...[...p.children].filter(c => !c.classList.contains('foot')).map(c => c.getBoundingClientRect().bottom)); return [`page ${i + 1}: ${((f.top - low) / mm).toFixed(1)} mm left above the footer`, ...[...p.querySelectorAll('.card,td,.box')].filter(c => [...c.children].some(q => !q.matches('svg') && (q.getBoundingClientRect().right > c.getBoundingClientRect().right || q.getBoundingClientRect().bottom > c.getBoundingClientRect().bottom))).map(c => '  TOO FULL: ' + c.textContent.slice(0, 50))]; }))) console.log(name, m);
        await pg.pdf({ path: path.join(OUT, `tadpole-${VERSION}-${name}${DRAFT && '-draft'}.pdf`), preferCSSPageSize: true, printBackground: true });
    }
    await br.close();
})();
