// SPDX-License-Identifier: GPL-3.0-only
// The drawings for the printed sheets: only black and white, no grey; shades are dots. The tadpole, the rays and the icons follow app/themes.c and app/draw.c.
const f = n => +n.toFixed(2);
const disc = (x, y, r, c = '#000') => `<circle cx="${f(x)}" cy="${f(y)}" r="${f(r)}" fill="${c}"/>`;
const ring = (x, y, r, w) => `<circle cx="${f(x)}" cy="${f(y)}" r="${f(r)}" fill="none" stroke="#000" stroke-width="${w}"/>`;
const stick = (a, b, c, d, w) => `<path d="M${f(a)} ${f(b)}L${f(c)} ${f(d)}" stroke="#000" stroke-width="${w}" stroke-linecap="round"/>`;
const rect = (x, y, w, h, c = '#000') => `<rect x="${f(x)}" y="${f(y)}" width="${f(w)}" height="${f(h)}" fill="${c}"/>`;
const text = (x, y, s, size, o = {}) => `<text x="${f(x)}" y="${f(y)}" font-size="${size}" font-weight="${o.w || 700}" fill="${o.c || '#000'}" text-anchor="${o.a || 'middle'}">${s}</text>`;

const G = {
    delay: () => [0, 1, 2].map(i => disc(-6.5 + 7.5 * i, 0, 4.4 - 1.3 * i)).join(''),
    tape: () => ring(-5.5, -1.5, 3.6, 2.2) + ring(5.5, -1.5, 3.6, 2.2) + stick(-9, 5.5, 9, 5.5, 2.2),
    reverb: () => disc(0, 0, 2.4) + ring(0, 0, 6.2, 1.9) + ring(0, 0, 11, 1.1),
    lofi: () => { let s = ''; for (let j = -6; j < 6; j++) for (let i = -6; i < 6; i++) { const q = (i + .5) ** 2 + (j + .5) ** 2; if (q < 1 || (q > 6 && q < 11) || (q > 24 && q < 35)) s += rect(2 * i + (q < 1 ? 0 : j < 0 ? -1 : 1), 2 * j, 2.05, 2.05); } return s; },
    grains: () => [[-6, -4, 2.6], [1, -7, 1.7], [6.5, -2, 2.9], [-2, 1, 2], [-7, 5, 1.7], [2.5, 6.5, 2.6]].map(a => disc(...a)).join(''),
    drive: () => stick(3, -9, -4, 1, 3) + stick(-4, 1, 4, -1, 3) + stick(4, -1, -3, 9, 3),
    back: () => [-7, 1].map(a => stick(a + 5, -6, a, 0, 2.8) + stick(a, 0, a + 5, 6, 2.8)).join(''),
    trem: () => [2, 5, 8, 5, 2].map((h, i) => stick(-9 + 4.5 * i, -h, -9 + 4.5 * i, h, 2.4)).join(''),
    chorus: () => [-4, 4].map(h => { let d = ''; for (let a = -9; a <= 9; a += 1) d += `${d ? 'L' : 'M'}${a} ${f(h + 2.6 * Math.sin((a + 9) * .52))}`; return `<path d="${d}" fill="none" stroke="#000" stroke-width="2.2" stroke-linecap="round"/>`; }).join(''),
    cass: () => rect(-11, -7, 22, 15) + disc(-5, -1, 3, '#fff') + disc(5, -1, 3, '#fff') + rect(-5, 5, 10, 3.2, '#fff'),
    galaxy: () => { let s = disc(0, 0, 3.2); for (let i = 0; i < 12; i++) { const k = i % 6, a = .42 * k + (i < 6 ? .3 : 3.4416), h = 4.6 + 1.25 * k; s += disc(h * Math.cos(a), .8 * h * Math.sin(a), 2.3 - .26 * k); } return s; },
    fuzz: () => [-9, 0].map(a => `<path d="M${a} 5V-5H${a + 4.5}V5H${a + 9}" fill="none" stroke="#000" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>`).join(''),
    reso: () => stick(-9, -8, 9, -8, 2.2) + stick(-9, 8, 9, 8, 2.2) + [0, 1, 2, 3].map(i => stick(-6 + 4 * i, -7, -6 + 4 * i, 7, 1.6)).join(''),
    lfo: () => wave('#000'),
    slicer: () => rect(-9, -7, 3, 14) + rect(-4, -7, 3, 14) + rect(6, -7, 3, 14) + rect(1, 5, 3, 2),
    arp: () => [0, 1, 2, 3].map(i => disc(-8 + 5.3 * i, 6 - 4 * i, 2.5)).join(''),
    hold: () => `<path d="M-9 4A9 9 0 0 1 9 4" fill="none" stroke="#000" stroke-width="2.8" stroke-linecap="round"/>` + disc(0, 3, 2.6),
};
const wave = c => { let d = ''; for (let a = -9; a <= 9; a++) d += `${d ? 'L' : 'M'}${a} ${f(-5 * Math.sin((a + 9) / 18 * 2 * Math.PI))}`; return `<path d="${d}" fill="none" stroke="${c}" stroke-width="2.6" stroke-linecap="round"/>`; };
// the badge with its shadow, about 0,0
const badge = n => disc(2, 3, 17.2) + disc(0, 0, 17.2) + disc(0, 0, 14.8, '#fff') + G[n]();
const icon = (n, mm) => `<svg class="ic" style="width:${mm}mm;height:${mm}mm" viewBox="-18 -18 38 39">${badge(n)}</svg>`;
const dark = mm => `<svg class="ic" style="width:${mm}mm;height:${mm}mm" viewBox="-15 -15 30 30">${disc(0, 0, 14)}${wave('#fff')}</svg>`;

// the tadpole: mood sing, smile, yawn, blink
function tadpole(x, y, r, mood = 'sing', wag = 2.6) {
    const body = (X, Y, e, c) => {
        const up = [], dn = [];
        for (let i = 0; i < 25; i++) { const u = i / 24, w = r * .4 * (1 - u) * (1 - u * .3) + r * .05 + e, tx = X + r * (.4 + 1.1 * u), ty = Y + r * (.4 - .26 * u) + r * .26 * u * Math.sin(wag - u * 3.2); up.push([tx, ty - w]); dn.unshift([tx, ty + w]); }
        const a = up[24], b = dn[0];
        return `<path d="M${up.concat(dn).map(p => p.map(f).join(' ')).join('L')}Z" fill="${c}"/>` + disc(a[0], (a[1] + b[1]) / 2, (b[1] - a[1]) / 2, c) + disc(X, Y, r + e, c);
    };
    const e = r * .076;
    let s = body(x + r * .11, y + r * .13, e, '#000') + body(x, y, e, '#000') + body(x, y, 0, '#fff');
    const st = r / 8.2;
    for (let j = 0; j <= 9; j++) for (let i = -2; i <= 9; i++) { const dx = st * i + (j & 1 ? st / 2 : 0), dy = st * .9 * j, q = (dx + dy) / r; if (q > .72 && Math.hypot(dx, dy) < r * .93) s += disc(x + dx, y + dy, st * .36 * Math.min(q - .55, .8)); }
    const cheek = k => { let t = ''; for (let j = -2; j <= 2; j++) for (let i = -2; i <= 2; i++) { const a = (i + (j & 1 ? .5 : 0)) * r * .062, b = j * r * .056; if (Math.hypot(a, b) < r * .125) t += disc(x + k * r * .62 + a, y + r * .16 + b, r * .019); } return t; };
    s += cheek(-1) + cheek(1);
    for (const k of [-1, 1]) s += mood === 'yawn' || mood === 'blink' ? `<path d="M${f(x + k * r * .39 - r * .12)} ${f(y - r * .14)}q${f(r * .12)} ${f(r * .1)} ${f(r * .24)} 0" fill="none" stroke="#000" stroke-width="${f(r * .055)}" stroke-linecap="round"/>` : disc(x + k * r * .39, y - r * .14, r * .125) + disc(x + k * r * .39 - r * .035, y - r * .18, r * .035, '#fff');
    if (mood === 'smile' || mood === 'blink') s += `<path d="M${f(x - r * .2)} ${f(y + r * .38)}q${f(r * .2)} ${f(r * .2)} ${f(r * .4)} 0" fill="none" stroke="#000" stroke-width="${f(r * .06)}" stroke-linecap="round"/>`;
    else s += `<ellipse cx="${f(x)}" cy="${f(y + r * .46)}" rx="${f(r * (mood === 'yawn' ? .2 : .14))}" ry="${f(r * (mood === 'yawn' ? .26 : .13))}" fill="#000"/>`;
    return s;
}
// rays about x,y within w,h: every other wedge a fine screen of dots; then bigger dots along the bottom
let seq = 0;
function sky(w, h, x, y, o = {}) {
    const id = 's' + seq++, R = w + h, st = o.step || 1.5, r = o.r || .2;
    let d = '';
    for (let k = 0; k < 24; k += 2) { const a = .1 + k * Math.PI / 12, b = a + Math.PI / 12; d += `M${f(x)} ${f(y)}L${f(x + R * Math.cos(a))} ${f(y + R * Math.sin(a))}L${f(x + R * Math.cos(b))} ${f(y + R * Math.sin(b))}Z`; }
    let s = `<defs><pattern id="${id}" width="${st}" height="${st}" patternUnits="userSpaceOnUse">${disc(st / 4, st / 4, r)}${disc(st * .75, st * .75, r)}</pattern></defs><path d="${d}" fill="url(#${id})"/>`;
    const top = h * (o.top || .74), p = o.dots || 2.7;
    if (!o.flat) for (let j = 0, yy = top; yy < h + p; j++, yy += p / 2) for (let xx = j & 1 ? p / 2 : 0; xx < w + p; xx += p) s += disc(xx, yy, .08 + p * .3 * (yy - top) / (h - top));
    return s;
}
// letters with an outline and a shadow, as the names on the main screen
const comic = (x, y, s, size, a = 'start') => { const t = (dx, dy, c, st) => `<text x="${f(x + dx)}" y="${f(y + dy)}" font-size="${size}" font-weight="800" text-anchor="${a}" fill="${c}" ${st ? `stroke="#000" stroke-width="${f(size * .17)}" stroke-linejoin="round"` : ''}>${s}</text>`;
    let o = ''; for (let i = 5; i >= 0; i--) o += t(size * .02 * i, size * .022 * i, '#000', 1); return o + t(0, 0, '#fff'); };

const knob = (x, y, r) => disc(x, y, r) + disc(x, y, r * .82, '#fff') + disc(x, y, r * .68) + `<path d="M${f(x)} ${f(y - r * .58)}V${f(y - r * .2)}" stroke="#fff" stroke-width="${f(r * .16)}" stroke-linecap="round"/>`;
const turn = (x, y, r, w = r * .14) => { const p = a => [x + r * Math.cos(a), y + r * Math.sin(a)], a = p(2.55), b = p(.45), q = (h, t) => `${f(x + r * (h * Math.cos(.45) - t * Math.sin(.45)))} ${f(y + r * (h * Math.sin(.45) + t * Math.cos(.45)))}`; /* the head stays clear of the knob */
    return `<path d="M${a.map(f)}A${f(r)} ${f(r)} 0 1 1 ${b.map(f)}" fill="none" stroke="#000" stroke-width="${f(w)}" stroke-linecap="round"/><path d="M${q(.85, 0)}L${q(1.27, 0)}L${q(1.04, .42)}Z"/>`; };
const key = (x, y, w, h, s, size, on) => `<rect x="${f(x)}" y="${f(y + h * .1)}" width="${f(w)}" height="${f(h)}" rx="${f(h * .24)}"/><rect x="${f(x)}" y="${f(y)}" width="${f(w)}" height="${f(h)}" rx="${f(h * .24)}" fill="${on ? '#000' : '#fff'}" stroke="#000" stroke-width="${f(h * .06)}"/>` +
    (Array.isArray(s) ? text(x + w / 2, y + h * .46, s[0], size * .82, { c: on ? '#fff' : '#000' }) + text(x + w / 2, y + h * .82, s[1], size * .82, { c: on ? '#fff' : '#000' }) : text(x + w / 2, y + h / 2 + size * .35, s, size, { c: on ? '#fff' : '#000' }));

const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26], BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25], AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];
// o.white(i) / o.black(i): { t: text, on: black }
function keys(x0, y0, w, h, o = {}) {
    const p = w / 16, kw = p * .8, sw = p * .055; let s = '';
    const one = (x, y, hh, q, d) => { const on = q && 'on' in q ? q.on : d; s += `<rect x="${f(x)}" y="${f(y)}" width="${f(kw)}" height="${f(hh)}" rx="${f(kw / 2)}" fill="${on ? '#000' : '#fff'}" stroke="#000" stroke-width="${f(sw)}"/>`; if (q && q.t) s += text(x + kw / 2, y + hh / 2 + p * .17, q.t, f(p * .46), { c: on ? '#fff' : '#000' }); };
    BLACK.forEach((k, i) => one(x0 + (AFTER[i] + 1) * p - kw / 2, y0, h * .4, o.black && o.black(i), true));
    WHITE.forEach((k, i) => one(x0 + i * p + (p - kw) / 2, y0 + h * .46, h * .54, o.white && o.white(i), false));
    return s;
}
// the main screen, 240 x 240
const screen = (id) => `<defs><clipPath id="${id}"><rect width="240" height="240" rx="12"/></clipPath></defs><g clip-path="url(#${id})"><rect width="240" height="240" fill="#fff"/>${sky(240, 240, 120, 98, { step: 9, r: 1.25, dots: 13, top: .8 })}</g>
    <rect x="12" y="13" width="27" height="15" rx="4" fill="#fff" stroke="#000" stroke-width="3"/>${rect(40, 17, 4, 7)}${[0, 1, 2].map(i => rect(17 + 6.5 * i, 17, 4, 7)).join('')}
    <rect x="82" y="8" width="80" height="28" rx="14"/>${text(122, 28, 'LOOP 1', 18, { c: '#fff' })}<rect x="196" y="10" width="36" height="19" rx="5" fill="#fff"/>${text(214, 26, '120', 18)}
    ${[['drive', 24, 56], ['trem', 24, 98], ['delay', 24, 140], ['arp', 216, 56], ['slicer', 216, 98], ['hold', 216, 140]].map(([n, x, y]) => `<g transform="translate(${x} ${y})">${badge(n)}</g>`).join('')}
    ${tadpole(116, 97, 44)}${comic(118, 187, 'TOYS ARE LOST', 28, 'middle')}<rect x="62" y="201" width="116" height="20" rx="10" fill="#fff"/><rect x="64" y="201" width="30" height="20" rx="10"/>${text(79, 217, '6', 16, { c: '#fff' })}${text(136, 217, 'TOY PIANO', 16)}`;
// the FM-1 from above, 1000 x 598: marks [[number, x, y]]
function device(o = {}) {
    let s = `<rect x="14" y="17" width="984" height="584" rx="44"/><rect x="5" y="5" width="984" height="584" rx="42" fill="#fff" stroke="#000" stroke-width="7"/>`;
    for (const [n, x, y] of [['MASTER', 105, 92], ['SELECT', 215, 92], ['PRESETS', 105, 190], ['ALGORITHM', 215, 190], ['KNOB 1', 610, 92], ['KNOB 2', 714, 92], ['KNOB 3', 818, 92], ['KNOB 4', 922, 92]]) s += knob(x, y, 28) + text(x, y - 38, n, 20);
    s += key(68, 243, 88, 42, 'OCT−', 21) + key(170, 243, 88, 42, 'OCT+', 21);
    s += `<rect x="296" y="38" width="244" height="244" rx="26"/><g transform="translate(308 50) scale(.9167)">${screen('dv')}</g>`;
    ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO'].forEach((n, i) => s += key(576 + i * 65, 152, 58, 50, n, 21));
    ['HOME', 'SAVE', 'ARP', 'SEQ', ['PLAY', 'STOP'], 'REC'].forEach((n, i) => s += key(576 + i * 65, 222, 58, 50, n, 21));
    s += keys(36, 318, 922, 244);
    for (const [n, x, y] of o.marks || []) s += disc(x, y, 23, '#fff') + disc(x, y, 20) + text(x, y + 9, n, 26, { c: '#fff', w: 800 });
    return s;
}
module.exports = { f, disc, ring, stick, rect, text, icon, dark, badge, tadpole, sky, comic, knob, turn, key, keys, screen, device };
