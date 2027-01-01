// SPDX-License-Identifier: GPL-3.0-only
// The README's picture of the web emulator: node picture.js EMULATOR.html OUT.png
const { chromium } = require('playwright'), path = require('path');
(async () => {
    const [page, out] = process.argv.slice(2), b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1000, height: 640 }, deviceScaleFactor: 1.6 });
    await p.goto('file://' + path.resolve(page));
    await p.waitForTimeout(6500);                                           // (the tadpole has woken up)
    await p.screenshot({ path: out, clip: { x: 0, y: 0, width: 1000, height: Math.ceil(await p.evaluate(() => document.getElementById('fm1').getBoundingClientRect().bottom) + 12) } });
    await b.close();
})();
