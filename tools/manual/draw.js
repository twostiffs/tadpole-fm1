// SPDX-License-Identifier: GPL-3.0-only
// Draws MANUAL.md's pictures: node tools/manual/draw.js SCREENS OUT [name ...]   (see make.sh)
// The FM-1 is a drawing of our own; where its controls sit is as in M-VAVE's manual and fm1-base's web/fm1panel.js.
const { chromium } = require('playwright'), fs = require('fs'), path = require('path');
const [IN, OUT, ...only] = process.argv.slice(2);
const FONTS = path.join(__dirname, '../../platform/fm1-base/web/fonts');
const b64 = f => fs.readFileSync(f).toString('base64');
const shot = n => `data:image/png;base64,${b64(path.join(IN, n + '.png'))}`;

const INK = '#2c2632', PAPER = '#fffcf4', PAGE = '#f3efe6', BODY = '#4a4653', TRAY = '#363240', CAP = '#5d5868', DARK = '#24202a',
      SUN = '#ffc83c', MINT = '#62cac4', CORAL = '#f0645c', SKY = '#92a0e2', SOFT = '#dcd6ca';
const CSS = `
@font-face { font-family: B; font-weight: 600; src: url(data:font/woff2;base64,${b64(path.join(FONTS, 'BarlowSemiCondensed-600.woff2'))}); }
@font-face { font-family: B; font-weight: 700; src: url(data:font/woff2;base64,${b64(path.join(FONTS, 'BarlowSemiCondensed-700.woff2'))}); }
* { box-sizing: border-box; margin: 0; }
body { background: ${PAGE}; font: 600 23px/1.25 B; color: ${INK}; width: 1000px; }
#pic { width: 1000px; padding: 30px; position: relative; }
svg { display: block; } svg text { font-family: B; font-weight: 700; }
.chip { display: inline-block; background: ${BODY}; color: #fff; border-radius: 9px; padding: 3px 11px 4px; font-weight: 700; font-size: 20px; white-space: nowrap; }
.chip.page { background: ${MINT}; color: ${INK}; } .chip.own { background: ${SUN}; color: ${INK}; } .chip.off { background: ${SOFT}; color: #6d6675; }
.scr { display: block; border: 9px solid ${DARK}; border-radius: 20px; image-rendering: pixelated; }
.num { display: inline-block; background: ${CORAL}; color: #fff; border-radius: 50%; width: 34px; height: 34px; line-height: 33px; text-align: center; font-weight: 700; font-size: 21px; }
h2 { font-size: 29px; font-weight: 700; margin-bottom: 12px; }
small { font-size: 20px; color: #5b5464; font-weight: 600; }
.row { display: flex; gap: 14px; align-items: flex-start; } .col { display: flex; flex-direction: column; }`;

/* ------------------------------------------------------------------ the FM-1 --- */
const T = (x, y, s, size, fill = '#fff', more = '') => `<text x="${x}" y="${y}" font-size="${size}" fill="${fill}" text-anchor="middle" ${more}>${s}</text>`;
const PAGES = ['FX', 'ENV', 'LFO', 'GLO', 'ARP', 'SEQ'], OWN = ['SEL', 'EDIT', 'HOME', 'SAVE', 'PLAY', 'REC', 'OCT-', 'OCT+'];
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26], BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25], AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];
const KNOBS = { MASTER: [105, 92], SELECT: [215, 92], PRESETS: [105, 190], ALGORITHM: [215, 190], 'KNOB 1': [610, 92], 'KNOB 2': [714, 92], 'KNOB 3': [818, 92], 'KNOB 4': [922, 92] };
const knob = (x, y, r, on, dim) => `<g opacity="${dim ? .35 : 1}"><circle cx="${x}" cy="${y}" r="${r + 5}" fill="${on ? on : TRAY}"/><circle cx="${x}" cy="${y}" r="${r}" fill="${DARK}"/>
    <line x1="${x}" y1="${y - r + 5}" x2="${x}" y2="${y - r + 14}" stroke="#fff" stroke-width="3.5" stroke-linecap="round"/></g>`;
const turn = (x, y, r, c = CORAL) => {           // an arrow round a knob: turn it
    const p = a => [x + r * Math.cos(a), y + r * Math.sin(a)], a = p(2.55), b = p(.55);
    return `<path d="M${a} A${r} ${r} 0 1 1 ${b}" fill="none" stroke="${c}" stroke-width="5" stroke-linecap="round"/>
        <path d="M${b[0] - 13} ${b[1] - 5} L${b[0] + 11} ${b[1] - 3} L${b[0] - 5} ${b[1] + 13} Z" fill="${c}"/>`;
};
// the keys: lit {k: colour}, names {k: text}
function keybed(x0, y0, w, h, lit = {}, names = {}, dim = 0) {
    const pitch = (w - 24) / 16, kw = pitch * .8;
    let s = `<rect x="${x0}" y="${y0}" width="${w}" height="${h}" rx="18" fill="${TRAY}"/>`;
    const key = (k, x, y, hh, base) => { s += `<rect x="${x}" y="${y}" width="${kw}" height="${hh}" rx="${kw / 2}" fill="${lit[k] || base}" opacity="${dim && !lit[k] ? .4 : 1}"/>`; if (names[k]) s += T(x + kw / 2, y + hh / 2 + 7, names[k], 20, INK); };
    BLACK.forEach((k, i) => key(k, x0 + 12 + (AFTER[i] + 1) * pitch - kw / 2, y0 + h * .06, h * .34, '#aaa5b2'));
    WHITE.forEach((k, i) => key(k, x0 + 12 + i * pitch + (pitch - kw) / 2, y0 + h * .45, h * .49, '#efecf2'));
    return s;
}
// o.on: controls in hand (the others fade), o.turn: knobs with an arrow, o.plain: without the colours by kind
function panel(o) {
    const on = o.on, dim = n => on && !on.includes(n);
    let s = `<svg width="${o.w}" viewBox="0 0 1000 598" xmlns="http://www.w3.org/2000/svg"><rect x="3" y="3" width="994" height="592" rx="42" fill="${BODY}"/>`;
    for (const [n, [x, y]] of Object.entries(KNOBS)) {
        s += knob(x, y, 23, on && on.includes(n) ? CORAL : 0, dim(n)) + T(x, y - (o.turn && o.turn.includes(n) ? 41 : 36), n, 17, '#fff', dim(n) ? 'opacity=".35"' : '');
        if (o.turn && o.turn.includes(n)) s += turn(x, y, 33, SUN);
    }
    const button = (x, y, w, h, n) => {
        const kind = on ? (on.includes(n) ? CORAL : CAP) : PAGES.includes(n) ? MINT : OWN.includes(n) ? SUN : CAP, ink = kind === CAP || kind === CORAL ? '#fff' : INK;
        s += `<g opacity="${dim(n) ? .4 : 1}"><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="${kind}"/>` +
             (n === 'PLAY' ? T(x + w / 2, y + h / 2 - 1, 'PLAY', 13, ink) + T(x + w / 2, y + h / 2 + 13, 'STOP', 13, ink) : T(x + w / 2, y + h / 2 + 6, n.replace('-', '−'), 17, ink)) + '</g>';
    };
    s += `<rect x="58" y="240" width="210" height="56" rx="15" fill="${TRAY}"/>`;
    button(70, 249, 86, 38, 'OCT-'); button(170, 249, 86, 38, 'OCT+');
    s += `<rect x="300" y="42" width="236" height="236" rx="24" fill="${DARK}"/><image x="312" y="54" width="212" height="212" href="${shot(o.screen)}" ${on && !on.includes('SCREEN') ? 'opacity=".5"' : ''}/>`;
    s += `<rect x="568" y="148" width="400" height="136" rx="18" fill="${TRAY}"/>`;
    ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO'].forEach((n, i) => button(581 + i * 63, 160, 56, 50, n));
    ['HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'].forEach((n, i) => button(581 + i * 63, 222, 56, 50, n));
    s += keybed(36, 316, 928, 256, o.lit, o.names, on && !on.includes('KEYS'));
    for (const [n, x, y] of o.marks || []) s += `<circle cx="${x}" cy="${y}" r="17" fill="${CORAL}" stroke="${BODY}" stroke-width="3"/>` + T(x, y + 7, n, 21);
    return s + '</svg>';
}

/* --------------------------------------------------------------- the pictures --- */
const chip = (t, c = '') => `<span class="chip ${c}">${t}</span>`;
const item = (c, t, w = 120) => `<div class="row" style="margin-bottom:13px"><div style="flex:0 0 ${w}px">${c}</div><div>${t}</div></div>`;
// a page: its screen, the four knobs under what they change, and the rest beside
function page(screen, title, items) {
    let k = '';
    for (let i = 0; i < 4; i++) { const x = 9 + (31 + i * 59) / 240 * 402; k += knob(x, 60, 22) + turn(x, 60, 34) + `<line x1="${x}" y1="0" x2="${x}" y2="18" stroke="${INK}" stroke-width="3" stroke-dasharray="4 5"/>` + T(x, 118, 'KNOB ' + (i + 1), 18, INK); }
    return `<div class="row" style="gap:36px"><div style="flex:0 0 420px"><img class="scr" width="420" src="${shot(screen)}"><svg width="420" height="126">${k}</svg></div>
        <div><h2>${title}</h2>${items.map(i => item(...i)).join('')}</div></div>`;
}
const NOTE = ['F', 'F#', 'G', 'Ab', 'A', 'Bb', 'B', 'C', 'C#', 'D', 'Eb', 'E'];
const crop = (f, cx, cy, half, size) => `<span style="display:inline-block;width:${size}px;height:${size}px;overflow:hidden;border-radius:50%;flex:none"><img src="${shot(f)}" style="image-rendering:pixelated;width:${240 * size / (2 * half)}px;margin:${-(cy - half) * size / (2 * half)}px 0 0 ${-(cx - half) * size / (2 * half)}px"></span>`;
const batt = f => `<span style="display:inline-block;width:99px;height:72px;overflow:hidden;border-radius:12px;flex:none"><img src="${shot(f)}" style="image-rendering:pixelated;width:720px;margin:-27px 0 0 -27px"></span>`;

const PIC = {
    acc() {
        const lit = {}, names = {};
        WHITE.forEach((k, i) => { names[k] = i + 1; if (0x2449 >> i & 1) lit[k] = '#ffb35c'; });
        return panel({ w: 940, screen: 'acc', on: ['ENV', 'KNOB 1', 'KNOB 2', 'KNOB 3', 'KNOB 4', 'SCREEN', 'KEYS'], lit, names }) +
            `<div style="margin:18px 0 22px">With ACID: ${chip('ENV', 'page')} ${chip('ENV', 'page')} ${chip('ENV', 'page')}. Tap a <b>white key</b> and its step gets an accent, or loses it. Tall bars are accents, the dot is the step that plays.</div>`;
    },
    fm1() {
        const L = (n, a, b) => `<div class="row" style="margin-bottom:9px"><span class="num" style="flex:none">${n}</span><div><b>${a}</b> ${b}</div></div>`;
        const C = (c, k, b) => `<div class="row" style="margin-bottom:9px"><div style="flex:0 0 78px">${chip(c, k)}</div><div>${b}</div></div>`;
        return panel({ w: 940, screen: 'main', marks: [[1, 62, 92], [2, 172, 92], [3, 62, 190], [4, 172, 190], [5, 52, 268], [6, 300, 46], [7, 662, 92], [8, 870, 92], [9, 40, 322]] }) +
            `<div class="row" style="margin-top:22px;gap:30px"><div style="flex:1">${L(1, 'MASTER', 'volume')}${L(2, 'SELECT', 'how much of the effects')}${L(3, 'PRESETS', 'choose a preset')}${L(4, 'ALGORITHM', 'choose the instrument')}
            ${L(5, 'OCT − / +', 'lower, higher')}${L(6, 'Screen', '')}${L(7, 'KNOB 1, 2', 'the instrument’s settings')}${L(8, 'KNOB 3, 4', 'the filter, or an effect')}${L(9, 'Keys', 'sing too, no Otamatone needed')}</div>
            <div style="flex:1"><div style="margin-bottom:9px">${['FX', 'ENV', 'LFO', 'ARP', 'SEQ', 'GLO'].map(b => chip(b, 'page')).join(' ')}</div><div style="margin-bottom:18px">open a page; FX and SEQ have two</div>
            ${C('SEL', 'own', 'hold the note')}${C('EDIT', 'own', 'snap to a scale')}${C('HOME', 'own', 'main screen')}${C('SAVE', 'own', 'save, load, delete')}${C('REC', 'own', 'record a loop')}${C('PLAY', 'own', 'start and stop')}</div></div>`;
    },
    main() {
        const S = 480, X = 230, Y = 8, q = v => v * 462 / 240 + 9;
        // (what, side, height of its text, where on the screen it points)
        const N = [['Battery', 'l', 48, 10, 21], ['Effects, from<br>the top down', 'l', 150, 6, 77], ['Wave: an LFO<br>moves this effect', 'l', 262, 34, 109], ['The preset’s<br>name', 'l', 346, 46, 177],
            ['Its number, and<br>the instrument', 'l', 424, 66, 210], ['Tempo, a dot<br>on the beat', 'r', 48, 237, 21], ['Arpeggio is on', 'r', 122, 234, 56], ['Slicer is on', 'r', 200, 234, 98], ['A note is held', 'r', 278, 234, 140], ['Wave: an LFO<br>moves instrument<br>or filter', 'r', 400, 196, 210]];
        let l = '', t = '';
        for (const [s, side, y, px, py] of N) {
            const x1 = side === 'l' ? 186 : 754, yy = y + Y;
            l += `<path d="M${x1} ${yy} L${X + q(px)} ${Y + q(py)}" stroke="${CORAL}" stroke-width="3.5" fill="none"/><circle cx="${X + q(px)}" cy="${Y + q(py)}" r="5.5" fill="${CORAL}"/>`;
            t += `<div style="position:absolute;top:${yy}px;transform:translateY(-50%);width:182px;${side === 'l' ? 'left:0;text-align:right;padding-right:6px' : 'left:760px'}">${s}</div>`;
        }
        return `<div style="position:relative;height:${S + 60}px"><div style="position:absolute;left:${X}px;top:${Y}px"><img class="scr" width="${S}" src="${shot('main')}"></div>
            <svg width="940" height="${S + 20}" style="position:absolute;left:0;top:0">${l}</svg>${t}<div style="position:absolute;top:${S + 24}px;width:100%;text-align:center"><small>At the top in the middle: the loop REC goes to, or a message</small></div></div>`;
    },
    icons() {
        const E = [['delay', 'DELAY'], ['tape', 'TAPE DELAY'], ['reverb', 'REVERB'], ['galaxy', 'GALAXY'], ['back', 'BACKWARDS'], ['lofi', 'LO-FI REVERB'], ['chorus', 'CHORUS'], ['trem', 'TREMOLO'], ['drive', 'OVERDRIVE'], ['fuzz', 'FUZZ'], ['cass', 'CASSETTE'], ['grain', 'GRAINS'], ['reso', 'RESONATOR']];
        const cell = (i, t, w) => `<div style="width:${w}px;text-align:center;font-size:20px">${i}<div>${t}</div></div>`;
        return `<h2>Effects, on the left</h2><div style="display:flex;flex-wrap:wrap;row-gap:16px">${E.map(([f, n]) => cell(crop('ic_' + f, 24, 56, 14.3, 80), n, 134)).join('')}</div>
            <div class="row" style="margin-top:26px;gap:0"><div style="width:470px"><h2>On the right</h2><div class="row" style="gap:0">${cell(crop('main', 216, 56, 14.3, 80), 'ARPEGGIO', 145)}${cell(crop('main', 216, 98, 14.3, 80), 'SLICER', 145)}${cell(crop('main', 216, 140, 14.3, 80), 'HELD NOTE', 145)}</div></div>
            <div><h2>Battery</h2><div class="row" style="gap:0">${cell(batt('b_full'), 'FULL', 145)}${cell(batt('b_low'), 'BARS LEFT', 145)}${cell(batt('b_empty'), 'EMPTY', 145)}</div></div></div>`;
    },
    hold() {
        const H = [['FX', 'box_fx', 'What K3 and K4 turn', [3, 4]], ['PLAY', 'box_play', 'Tempo and swing'], ['REC', 'box_rec', 'Which recording', ['SELECT']], ['SEL', 'box_sel', 'The held note'], ['OCT−', 'box_oct', 'Tuning (or OCT+)'], ['EDIT', 'box_edit', 'Scale']];
        return `<div style="display:grid;grid-template-columns:repeat(3,220px);justify-content:space-between;row-gap:34px;padding:0 40px">${H.map(([b, f, t, kn = [1, 2]]) => `<div style="width:220px;text-align:center"><div style="margin-bottom:10px">hold ${chip(b, b === 'FX' ? 'page' : 'own')}</div><img class="scr" width="220" src="${shot(f)}">
            <svg width="220" height="82">${(kn.length > 1 ? [70, 170] : [120]).map((x, i) => knob(9 + x * 202 / 240, 34, 15) + turn(9 + x * 202 / 240, 34, 24) + T(9 + x * 202 / 240, 76, kn[i] > 0 ? 'KNOB ' + kn[i] : kn[i], 16, INK)).join('')}</svg><b>${t}</b></div>`).join('')}</div>`;
    },
    scale() {
        const lit = {}, names = {};
        for (let k = 0; k < 27; k++) if ([0, 2, 3, 5, 7, 8, 10].includes((k + 5) % 12)) { lit[k] = (k + 5) % 12 ? '#ffd873' : CORAL; names[k] = NOTE[k % 12]; }
        return panel({ w: 940, screen: 'box_edit', on: ['EDIT', 'KNOB 1', 'KNOB 2', 'SCREEN', 'KEYS'], turn: ['KNOB 1', 'KNOB 2'], lit, names }) +
            `<div class="row" style="margin-top:20px;gap:26px;justify-content:space-between"><div>${chip('hold EDIT')} and:</div><div>${chip('KNOB 1')} scale</div><div>${chip('KNOB 2')} how hard it snaps</div><div>${chip('a key')} root note</div></div>`;
    },
    env() {
        const two = [['env', chip('ENV', 'page') + ' how loud', ['ATTACK', 'DECAY', 'SUSTAIN', 'RELEASE']], ['fenv', chip('ENV', 'page') + ' again: the filter', ['ATTACK', 'DECAY', 'SUSTAIN', 'AMOUNT']]];
        return `<div class="row" style="gap:70px;justify-content:center">${two.map(([f, t, k]) => `<div style="width:360px;text-align:center"><div style="margin-bottom:10px">${t}</div><img class="scr" width="360" src="${shot(f)}">
            <svg width="360" height="112">${k.map((n, i) => { const x = 9 + (31 + i * 59) / 240 * 342; return knob(x, 40, 16) + turn(x, 40, 26) + T(x, 98, n, 16, INK); }).join('')}</svg></div>`).join('')}</div>
            <div style="text-align:center;margin-top:10px">${chip('hold ENV')} a second: the one you see off, on again</div>`;
    },
    long() {
        return `<div class="row" style="gap:35px">${[['long_rec', 'Recording: what is left'], ['long_home', 'Also on the main screen'], ['long', 'Done: on or off, and its volume']].map(([f, t]) => `<div style="width:290px;text-align:center"><img class="scr" width="290" src="${shot(f)}"><div style="margin-top:8px"><b>${t}</b></div></div>`).join('')}</div>`;
    },
    arp() { return page('arp', 'Arpeggio', [[chip('ARP', 'page'), 'opens the page'], [chip('KNOB 1'), 'CHORD: what one note becomes; all the way left: OFF'], [chip('KNOB 2'), 'PATTERN: the dots show it'], [chip('KNOB 3'), 'SPEED'], [chip('KNOB 4'), 'OCTAVES'], [chip('hold ARP'), 'a second: on, off again']]); },
    fx() { return page('fx', 'Effects', [[chip('FX', 'page'), 'opens the page'], [chip('SELECT'), 'choose one of the three places; the dark one is chosen'], [chip('KNOB 1'), 'EFFECT: choose one'], [chip('KNOB 2'), 'AMOUNT'], [chip('KNOB 3, 4'), 'the effect’s own settings'], [chip('EDIT', 'own'), 'time SYNCED or FREE (only delays and tremolo)'], [chip('hold FX'), 'a second: all off, on again'], [chip('FX', 'page') + ' again', 'the slicer']]); },
    lfo() { return page('lfo', 'LFO', [[chip('LFO', 'page'), 'opens the page'], [chip('SELECT'), 'LFO 1 or 2; the dark one is chosen'], [chip('KNOB 1'), 'TARGET: what it moves'], [chip('KNOB 2'), 'AMOUNT'], [chip('KNOB 3'), 'SPEED'], [chip('KNOB 4'), 'SHAPE of the wave'], [chip('EDIT', 'own'), 'SYNCED to the tempo, or FREE'], [chip('hold LFO'), 'a second: off, on again']]); },
    slicer() {
        const lit = {}, names = {}, s = 0xDDDD;
        WHITE.forEach((k, i) => { names[k] = i + 1; if (s >> i & 1) lit[k] = '#ffb35c'; });
        BLACK.forEach((k, i) => { names[k] = 'ABCDEFGHIJK'[i]; lit[k] = MINT; });
        return page('slicer', 'Slicer', [[chip('FX', 'page') + ' ' + chip('FX', 'page'), 'opens the page'], [chip('KNOB 1'), 'PATTERN; all the way left: OFF'], [chip('KNOB 2'), 'AMOUNT: how deep it cuts'], [chip('KNOB 3'), 'SPEED: how long a step is'], [chip('KNOB 4'), 'EDGE: soft to hard'], [chip('SELECT'), 'how many steps'], [chip('EDIT', 'own'), 'before or after the effects'], [chip('hold FX'), 'a second: on, off again']]) +
            `<div style="margin:14px 0 8px">On this page the <b>white keys</b> are the steps, lit when they are on. The <b>black keys</b> are ready patterns.</div><svg width="940" height="236" viewBox="0 0 940 236">${keybed(0, 0, 940, 236, lit, names)}</svg>
            <div style="margin-top:12px"><small>${['STRAIGHT', 'OFF-BEAT', 'QUARTERS', 'LONG', 'GALLOP', 'DOTTED', 'PUSH', 'CLAVE', 'TRANCE', 'PUMP', 'BROKEN'].map((n, i) => `<b style="color:${INK}">${'ABCDEFGHIJK'[i]}</b>&nbsp;${n}`).join('&ensp; ')}</small></div>`;
    },
    seq() {
        const three = [['sq_drums', chip('SEQ', 'page') + ' the drums', ['BEAT', 'VOLUME', 'TEMPO', 'REVERB']], ['sq_loop', chip('SELECT') + ' a loop', ['STEPS', 'VOLUME', 'SPEED', 'TIMING']], ['sq_mix', chip('SEQ', 'page') + ' again: the mixer', ['PAN', 'VOLUME', 'SIZE', 'REVERB']]];
        return `<div class="row" style="gap:35px">${three.map(([f, t, k]) => `<div style="width:290px;text-align:center"><div style="margin-bottom:10px">${t}</div><img class="scr" width="290" src="${shot(f)}">
            <svg width="290" height="112">${k.map((n, i) => { const x = 9 + (31 + i * 59) / 240 * 272; return knob(x, 40, 16) + turn(x, 40, 26) + T(x, 98, n, 16, INK); }).join('')}</svg></div>`).join('')}</div>
            <div class="row" style="margin-top:14px;gap:26px;justify-content:space-between"><div>${chip('PLAY', 'own')} start and stop</div><div>${chip('REC', 'own')} record one round</div><div>${chip('hold REC')} which one</div><div>${chip('SAVE', 'own')} the 16 slots</div></div>`;
    },
    drums() {
        const lit = {}, names = {}, D = ['KICK', 'SNARE', 'HAT', 'OPEN', 'PERC', 'CRASH'], C = ['#ff5446', '#ff9c28', '#ffdc46', '#6ed66e', '#50b0ff', '#cc82ff'];
        WHITE.forEach((k, i) => { names[k] = i + 1; if ([3, 4, 6, 12, 14].includes(i)) lit[k] = '#ffb35c'; });
        BLACK.slice(0, 6).forEach((k, i) => { names[k] = i + 1; lit[k] = C[i]; });
        return page('dm_page', 'Drum machine', [[chip('SEQ', 'page') + ' ' + chip('EDIT', 'own'), 'opens it, with DRUMS chosen'], [chip('SELECT'), 'choose a drum'], [chip('KNOB 1'), 'BAR, 1 to 4'], [chip('KNOB 2'), 'VOLUME of the drum'], [chip('KNOB 3'), 'SOUND, from any beat'], [chip('KNOB 4'), 'TUNE'], [chip('EDIT', 'own'), 'back; held: a box']]) +
            `<div style="margin:14px 0 8px">The <b>white keys</b> are the 16 steps. The first six <b>black keys</b> are the drums.</div><svg width="940" height="236" viewBox="0 0 940 236">${keybed(0, 0, 940, 236, lit, names)}</svg>
            <div style="margin-top:12px"><small>${D.map((n, i) => `<b style="color:${INK}">${i + 1}</b>&nbsp;${n}`).join('&ensp; ')}</small></div>
            <div class="row" style="margin-top:26px;gap:60px;justify-content:center">${[['dm_hold', 'Hold a step: rolls, chance, turns, nudge'], ['dm_box', 'Hold EDIT: copy, length']].map(([f, t]) => `<div style="width:320px;text-align:center"><img class="scr" width="290" src="${shot(f)}"><div style="margin-top:8px"><b>${t}</b></div></div>`).join('')}</div>`;
    },
    slots() {
        const step = (n, t) => `<div class="row" style="margin-bottom:22px"><span class="num" style="flex:none">${n}</span><div>${t}</div></div>`;
        return `<div class="row" style="gap:40px"><img class="scr" width="400" src="${shot('slots')}"><div style="padding-top:14px"><h2>Save a whole jam</h2>${step(1, chip('SEQ', 'page') + ' then ' + chip('SAVE', 'own'))}${step(2, chip('SELECT') + ' SAVE, LOAD or DELETE')}${step(3, chip('KNOB 1') + ' which of the 16 slots')}${step(4, chip('SAVE', 'own') + ' does it')}
            <div>Changed your mind? ${chip('HOME', 'own')} cancels.</div></div></div>`;
    },
    save() {
        const step = (n, t) => `<div class="row" style="margin-bottom:0"><span class="num" style="flex:none">${n}</span><div>${t}</div></div>`;
        return `<div class="row" style="gap:20px;margin-bottom:24px;justify-content:space-between">${step(1, chip('SAVE', 'own'))}${step(2, chip('SELECT') + ' what to do')}${step(3, chip('KNOB 1') + ' which number')}${step(4, chip('SAVE', 'own') + ' again')}</div>
            <div class="row" style="gap:35px">${[['save1', 'Save over one of yours'], ['save2', 'Save as a new one'], ['save3', 'Delete one of yours']].map(([f, t]) => `<div style="width:290px;text-align:center"><img class="scr" width="290" src="${shot(f)}"><div style="margin-top:8px"><b>${t}</b></div></div>`).join('')}</div>
            <div style="text-align:center;margin-top:14px">Changed your mind? ${chip('HOME', 'own')} cancels.</div>`;
    },
    settings() {
        return `<div class="row" style="gap:36px"><img class="scr" width="400" src="${shot('glo')}"><div style="padding-top:20px"><h2>Settings</h2>${[[chip('GLO', 'page'), 'opens and closes the page'], [chip('SELECT'), 'choose a row; the dark one is chosen'], [chip('KNOB 1'), 'change it']].map(i => item(...i)).join('')}
            <div style="margin-top:96px"><small>At the bottom: the version, and LOAD,<br>how hard the chip works.</small></div></div></div>`;
    },
    themes() {
        return `<div class="row" style="gap:35px">${[['main', 'TADPOLE'], ['th_meter', 'METER'], ['th_ink', 'SUMI']].map(([f, t]) => `<div style="width:290px;text-align:center"><img class="scr" width="290" src="${shot(f)}"><div style="margin-top:8px"><b>${t}</b></div></div>`).join('')}</div>`;
    },
};
(async () => {
    const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1000, height: 800 }, deviceScaleFactor: 2 });
    for (const n of only.length ? only.filter(n => PIC[n]) : Object.keys(PIC)) {
        await p.setContent(`<style>${CSS}</style><div id="pic">${PIC[n]()}</div>`);
        await p.evaluate(() => document.fonts.ready);
        const wide = await p.evaluate(() => [...document.querySelectorAll('#pic *')].filter(e => e.getBoundingClientRect().right > 1000.5 && !e.closest('span[style*=overflow]')).length);
        if (wide) console.log(`${n}: ${wide} parts reach past the edge`);
        await p.locator('#pic').screenshot({ path: path.join(OUT, n + '.png') });
    }
    if (!only.length || only.includes('page')) {             // the editor (tools/presets), with the simulator's presets and jam in it
        const q = await b.newPage({ viewport: { width: 1240, height: 1000 }, deviceScaleFactor: 2 });
        await q.goto('file://' + path.resolve(IN, 'editor.html'));
        await q.setInputFiles('#fileAll', path.join(IN, 'jam.tadpoles'));
        await q.waitForTimeout(500);
        const at = async (id, s, y) => { const c = await q.locator(id).boundingBox(); return [c.x + 62 + (c.width - 62) / 64 * (s + .5), c.y + y]; };
        for (const [s, y, n] of [[8, 90, 6], [16, 150, 3], [20, 122, 3], [24, 178, 7], [32, 150, 3], [40, 94, 6], [48, 178, 3], [52, 122, 3], [56, 150, 7]]) {
            await q.locator('#roll').scrollIntoViewIfNeeded();
            await q.mouse.move(...await at('#roll', s, y)); await q.mouse.down(); await q.mouse.move(...await at('#roll', s + n, y), { steps: 3 }); await q.mouse.up();
        }
        await q.locator('#drum').scrollIntoViewIfNeeded();
        await q.mouse.click(...await at('#drum', 14, 54));
        await q.evaluate(() => { document.getElementById('toast').hidden = true; scrollTo(0, 0); });
        await q.setViewportSize({ width: 1240, height: await q.evaluate(() => Math.ceil(document.getElementById('drum').getBoundingClientRect().bottom) + 290) });
        await q.waitForTimeout(200);
        await q.screenshot({ path: path.join(OUT, 'page.png') });
    }
    await b.close();
})();
