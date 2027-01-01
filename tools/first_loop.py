#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The loop a new FM-1 starts with: app/first_loop.tadloop, a loop as the editor saves it, as the slot's bytes in app/first_loop.h. An older version's is
converted as the editor does it. After another loop was put there: python3 tools/first_loop.py (needs gcc and node)"""
import json, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
js = subprocess.run([sys.executable, ROOT / 'tools/presets/make_page.py', '--js'], check=True, capture_output=True, text=True).stdout
js += '\nprocess.stdout.write(Array.from(TP.fromOneJam(require("fs").readFileSync(0, "utf8")).data).join(","))'
text = (ROOT / 'app/first_loop.tadloop').read_text()
b = subprocess.run(['node', '-e', js], input=text, check=True, capture_output=True, text=True).stdout.split(',')
out = ['/* SPDX-License-Identifier: GPL-3.0-only */', f'/* {json.loads(text)["name"]}, by twostiffs: made from first_loop.tadloop by tools/first_loop.py */', f'static const uint8_t FIRST_LOOP[{len(b)}] = {{']
out += ['    ' + ','.join(b[i:i + 40]) + ',' for i in range(0, len(b), 40)] + ['};', '']
(ROOT / 'app/first_loop.h').write_text('\n'.join(out))
