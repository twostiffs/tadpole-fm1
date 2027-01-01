#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The web emulator, "Try Tadpole", in one file: python3 tools/emulator/build.py OUT.html [EDITOR], after tools/build.sh --web.
EDITOR: where its link to the editor goes (on the web they stand beside each other). It starts as the FM-1 does, with empty loops; slot 1 has one to load."""
import base64, html, re, sys
from pathlib import Path
R = Path(__file__).resolve().parents[2]
out, editor = Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else 'editor.html'
page = (Path(__file__).parent / 'page.html').read_text()
# the projects on the page are those of NOTICE.md
notice = set(re.findall(r'^\| [^|]*', (R / 'NOTICE.md').read_text(), re.M)); notice = {u for row in notice for u in re.findall(r'\]\((https?://[^)]+)\)', row)}
credits = {u.replace('GH+', '').replace('"', '') for u in re.findall(r'^ \["[^"]+",((?:GH\+)?"[^"]+")', page, re.M)}
credits = {u if u.startswith('http') else 'https://github.com/' + u for u in credits}
if notice - credits or credits - notice - {'https://github.com/jpt/barlow'}: sys.exit(f'NOTICE.md and the page differ: {sorted(notice ^ credits)}')
fonts = ''.join(f"@font-face{{font-family:'Barlow Semi Condensed';font-weight:{w};src:url(data:font/woff2;base64,{base64.b64encode((R / f'platform/fm1-base/web/fonts/BarlowSemiCondensed-{w}.woff2').read_bytes()).decode()}) format('woff2')}}\n" for w in (600, 700))
fill = {'FONTS': fonts, 'EDITOR': html.escape(editor), 'VERSION': re.search(r'VERSION_TEXT "TADPOLE ([^"]+)"', (R / 'app/app.c').read_text()).group(1).lower(),
        'WASM': base64.b64encode((R / 'app/build/emu/app.wasm').read_bytes()).decode(),
        'LICENCES': html.escape('\n\n'.join((R / 'LICENSES' / f).read_text().strip() for f in ('MIT-Emscripten-musl.txt', 'OFL-1.1-Barlow.txt')))}
out.write_text(re.sub(r'\{\{([A-Z]+)\}\}', lambda m: fill[m.group(1)], page))
