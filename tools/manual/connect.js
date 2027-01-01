// SPDX-License-Identifier: GPL-3.0-only
// How to connect an Otamatone, in the TADPOLE theme's style: node connect.js FONTS OUT.png [one]   (one: a sound card with one 4-pole jack, no headset splitter; colours and tadpole from app/themes.c)
const { chromium } = require('playwright'), fs = require('fs'), path = require('path');
const [FONTS, OUT, ONE] = process.argv.slice(2);
const INK = '#1c1622', CREAM = '#fffcf4', PINK = '#ffb0c8', PALE = '#ffc8d6', RED = '#e84230', CHEEK = '#ff7882', SUN = '#ffc83c', MINT = '#62cac4', SKY = '#92a0e2', GREEN = '#187a48';
const f = n => +n.toFixed(2), W = 1000, H = 740;
const face = w => `@font-face{font-family:B;font-weight:${w[1]};src:url(data:font/ttf;base64,${fs.readFileSync(path.join(FONTS, `BarlowSemiCondensed-${w[0]}.ttf`)).toString('base64')})}`;
const disc = (x, y, r, c = INK) => `<circle cx="${f(x)}" cy="${f(y)}" r="${f(r)}" fill="${c}"/>`;
const T = (x, y, s, size = 25, c = INK, a = 'middle') => `<text x="${x}" y="${y}" font-size="${size}" fill="${c}" text-anchor="${a}">${s}</text>`;
const L = (x, y, s, size = 23, a = 'middle') => `<text x="${x}" y="${y}" font-size="${size}" text-anchor="${a}" fill="${INK}" stroke="${PALE}" stroke-width="7" stroke-linejoin="round" paint-order="stroke">${s}</text>`;
// a box with the thick outline and the shadow down to the right
const box = (x, y, w, h, c, r = 20) => `<rect x="${x + 6}" y="${y + 8}" width="${w}" height="${h}" rx="${r}" fill="${INK}" stroke="${INK}" stroke-width="7"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${c}" stroke="${INK}" stroke-width="7"/>`;
const cable = (d, c = CREAM) => `<path d="${d}" fill="none" stroke="${INK}" stroke-width="17" stroke-linecap="round"/><path d="${d}" fill="none" stroke="${c}" stroke-width="7" stroke-linecap="round"/>`;
const plug = (x, y, a, c = CREAM) => `<g transform="translate(${x} ${y}) rotate(${a})"><rect x="-34" y="-11" width="34" height="22" rx="7" fill="${c}" stroke="${INK}" stroke-width="6"/></g>`;
const step = (n, x, y) => disc(x, y, 21) + disc(x, y, 17, RED) + T(x, y + 8.5, n, 25, '#fff');

function sky() {
    let s = `<rect width="${W}" height="${H}" fill="${PALE}"/>`; const x = 160, y = 500, R = 1400;
    for (let k = 0; k < 24; k += 2) { const a = .1 + k * Math.PI / 12, b = a + Math.PI / 12; s += `<path d="M${x} ${y}L${f(x + R * Math.cos(a))} ${f(y + R * Math.sin(a))}L${f(x + R * Math.cos(b))} ${f(y + R * Math.sin(b))}Z" fill="${PINK}"/>`; }
    for (let j = 0, yy = 590; yy < H + 20; j++, yy += 13) for (let xx = j & 1 ? 13 : 0; xx < W + 20; xx += 26) s += disc(xx, yy, 1 + 9 * (yy - 590) / 150, '#ffdcdc');
    return s;
}
// the Otamatone: a note with a face. Upright about its head 0,0 with radius r; the caller turns it
function otamatone(r) {
    const top = -r * 4.25, hw = r * .2;
    // stem and the note's flag, in one piece
    const flag = `M${-hw} 0V${f(top + hw)}Q${-hw} ${f(top)} 0 ${f(top)}Q${hw} ${f(top)} ${f(hw * 1.05)} ${f(top + r * .2)}C${f(r * .32)} ${f(top + r * .72)} ${f(r * 1.12)} ${f(top + r * .72)} ${f(r * 1.02)} ${f(top + r * 1.62)}C${f(r * .86)} ${f(top + r * 1.2)} ${f(r * .5)} ${f(top + r * 1.12)} ${hw} ${f(top + r * 1.08)}V0Z`;
    const shape = (dx, dy, c, e) => `<g transform="translate(${dx} ${dy})"><path d="${flag}" fill="${c}" stroke="${INK}" stroke-width="${e}" stroke-linejoin="round"/>${`<circle r="${r}" fill="${c}" stroke="${INK}" stroke-width="${e}"/>`}</g>`;
    let s = shape(r * .1, r * .12, INK, 9) + shape(0, 0, CREAM, 9);
    s += `<rect x="${-hw + 7}" y="${f(top + r * .95)}" width="${f(2 * hw - 14)}" height="${f(r * 2.1)}" rx="${f(hw - 7)}" fill="${INK}"/>`;      // the ribbon you play
    return s;
}
// its face, always upright
function faceOf(x, y, r) {
    let s = '';
    const st = r / 8.2;
    for (let j = 0; j <= 9; j++) for (let i = -2; i <= 9; i++) { const dx = st * i + (j & 1 ? st / 2 : 0), dy = st * .9 * j, q = (dx + dy) / r; if (q > .72 && Math.hypot(dx, dy) < r * .9) s += disc(x + dx, y + dy, st * .36 * Math.min(q - .5, .85), PINK); }
    for (const k of [-1, 1]) s += disc(x + k * r * .66, y + r * .14, r * .13, CHEEK) + disc(x + k * r * .42, y - r * .16, r * .115);
    // the wide rubber mouth, squeezed open
    return s + `<path d="M${f(x - r * .56)} ${f(y + r * .38)}Q${x} ${f(y + r * .3)} ${f(x + r * .56)} ${f(y + r * .38)}Q${f(x + r * .3)} ${f(y + r * .74)} ${x} ${f(y + r * .74)}Q${f(x - r * .3)} ${f(y + r * .74)} ${f(x - r * .56)} ${f(y + r * .38)}Z" fill="${RED}" stroke="${INK}" stroke-width="7" stroke-linejoin="round"/>`;
}
// Tadpole itself, on the FM-1's screen
function tadpole(x, y, r) {
    const body = (X, Y, e, c) => { const up = [], dn = [];
        for (let i = 0; i < 25; i++) { const u = i / 24, w = r * .4 * (1 - u) * (1 - u * .3) + r * .05 + e, tx = X + r * (.4 + 1.1 * u), ty = Y + r * (.4 - .26 * u) + r * .26 * u * Math.sin(2.6 - u * 3.2); up.push([tx, ty - w]); dn.unshift([tx, ty + w]); }
        const a = up[24], b = dn[0]; return `<path d="M${up.concat(dn).map(p => p.map(f).join(' ')).join('L')}Z" fill="${c}"/>` + disc(a[0], (a[1] + b[1]) / 2, (b[1] - a[1]) / 2, c) + disc(X, Y, r + e, c); };
    let s = body(x + r * .11, y + r * .13, r * .09, INK) + body(x, y, r * .09, INK) + body(x, y, 0, CREAM);
    for (const k of [-1, 1]) s += disc(x + k * r * .62, y + r * .16, r * .14, CHEEK) + disc(x + k * r * .39, y - r * .14, r * .125);
    return s + disc(x, y + r * .46, r * .15, RED);
}
function fm1(x, y, w, h) {
    let s = box(x, y, w, h, '#4a4653', 26);
    const knob = (a, b) => disc(x + a, y + b, 14) + `<path d="M${x + a} ${y + b - 10}v7" stroke="#fff" stroke-width="3.5" stroke-linecap="round"/>`;
    for (const a of [34, 76]) for (const b of [32, 70]) s += knob(a, b);
    for (let i = 0; i < 4; i++) s += knob(254 + i * 39, 32);
    for (let j = 0; j < 2; j++) for (let i = 0; i < 6; i++) s += `<rect x="${x + 239 + i * 25.5}" y="${y + 58 + j * 25}" width="20" height="19" rx="5" fill="${[[1, 0, 1, 1, 0, 1], [0, 0, 1, 1, 0, 0]][j][i] ? MINT : SUN}"/>`;
    for (let i = 0; i < 2; i++) s += `<rect x="${x + 22 + i * 40}" y="${y + 92}" width="33" height="14" rx="5" fill="${SUN}"/>`;
    s += `<rect x="${x + 110}" y="${y + 12}" width="112" height="98" rx="12" fill="${INK}"/><rect x="${x + 117}" y="${y + 19}" width="98" height="84" rx="7" fill="${PINK}"/>` + tadpole(x + 160, y + 62, 25);
    const p = (w - 40) / 16;
    s += `<rect x="${x + 14}" y="${y + 122}" width="${w - 28}" height="${h - 136}" rx="13" fill="${INK}"/>`;
    [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14].forEach(i => s += `<rect x="${f(x + 20 + (i + 1) * p - p * .39)}" y="${y + 129}" width="${f(p * .78)}" height="30" rx="${f(p * .39)}" fill="#aaa5b2"/>`);
    for (let i = 0; i < 16; i++) s += `<rect x="${f(x + 20 + i * p + p * .11)}" y="${y + 165}" width="${f(p * .78)}" height="${h - 187}" rx="${f(p * .39)}" fill="${CREAM}"/>`;
    return s;
}
const ox = 160, oy = 520, r = 96;
const jx = ONE ? 505 : 400;            // where the 4-pole cable goes in
const svg = `<svg id="pic" width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg"><defs><clipPath id="c"><rect x="14" y="14" width="${W - 28}" height="${H - 28}" rx="34"/></clipPath></defs>
  <g clip-path="url(#c)">${sky()}</g><rect x="14" y="14" width="${W - 28}" height="${H - 28}" rx="34" fill="none" stroke="${INK}" stroke-width="9"/>
  ${cable(`M${ox + 60} ${oy - 10} C330 530 ${jx} 520 ${jx} 390`)}
  <g transform="translate(${ox} ${oy}) rotate(9)">${otamatone(r)}</g>${faceOf(ox, oy, r)}
  ${ONE ? cable('M600 296 H790') : cable('M440 278 C480 278 490 262 545 262', RED) + cable('M440 314 C480 314 490 330 545 330', SKY) + cable('M700 296 H790')}${cable('M860 130 V240')}${cable('M860 350 V440')}
  ${ONE ? plug(jx, 378, -90) : plug(jx, 354, -90) + plug(562, 262, 0, RED) + plug(562, 330, 0, SKY)}${plug(784, 296, 0)}${plug(860, 246, 90)}${plug(860, 458, 90)}
  ${ONE ? box(410, 222, 190, 148, MINT) + T(505, 276, 'USB') + T(505, 304, 'sound card') + T(505, 338, 'one 4-pole jack', 20)
        : box(341, 246, 118, 100, SUN) + T(400, 290, 'Headset') + T(400, 318, 'splitter') + box(562, 222, 146, 148, MINT) + T(635, 290, 'USB') + T(635, 318, 'sound card')}
  ${box(784, 246, 152, 100, SUN)}${T(860, 290, 'USB-C')}${T(860, 318, 'splitter')}
  ${box(796, 62, 128, 70, CREAM)}${T(860, 106, 'Charger')}
  ${fm1(530, 458, 406, 230)}
  ${ONE ? '' : L(505, 236, 'mic') + L(508, 380, 'headphone')}${L(776, 428, 'FM-1', 30, 'end')}${L(ONE ? 474 : 370, 430, '4-pole cable', 23, 'end')}
  ${L(270, 92, 'Otamatone Techno', 34, 'start')}${L(270, 124, 'the OTM Link jack', 23, 'start')}
  ${disc(316, 634, 30)}${disc(312, 630, 27, CREAM)}${disc(312, 630, 10)}<path d="M290 652L334 608" stroke="${INK}" stroke-width="15" stroke-linecap="round"/><path d="M290 652L334 608" stroke="${RED}" stroke-width="7" stroke-linecap="round"/>
  ${L(356, 612, 'Leave the', 22, 'start')}${L(356, 637, 'FM-1’s headphone', 22, 'start')}${L(356, 662, 'jack empty', 22, 'start')}
</svg>`;
(async () => {
    const b = await chromium.launch(), p = await b.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: 2 });
    await p.setContent(`<style>${[['SemiBold', 600], ['Bold', 700]].map(face).join('')}body{margin:0}svg{display:block}text{font-family:B;font-weight:700}</style>${svg}`);
    await p.evaluate(() => document.fonts.ready);
    await p.locator('#pic').screenshot({ path: OUT, omitBackground: true });
    await b.close();
})();
