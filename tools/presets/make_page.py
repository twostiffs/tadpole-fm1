#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The editor, one file that needs nothing else. After tools/build.sh --web: python3 tools/presets/make_page.py OUT.html
page.html with model.js and export.js, fm1-base's backup protocol (web/backup, web/fm1ports.js: MPL-2.0), its Barlow fonts (OFL-1.1) and this
version's names, limits and built-in presets, read from the source (gcc makes the presets' bytes of it: tables.c)."""
import base64, html, json, re, subprocess, sys, tempfile
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BASE = ROOT / 'platform' / 'fm1-base'
WASM = ROOT / 'app/build/emu/app.wasm'   # Tadpole for the browser, with web_edit.c in it
sys.dont_write_bytecode = True
sys.path.insert(0, str(BASE / 'tools'))
import make_site

def code(name): return re.sub(r'/\*.*?\*/', '', (ROOT / 'app' / name).read_text(), flags=re.S)
S, D, C, P, H, L, J, B = code('settings.c'), code('themes.c'), code('dsp/scales.h'), code('presets.h'), code('dsp/toy.h'), code('looper.c'), code('jams.c'), code('beat.c')
def body(src, start):                    # what stands between the braces after `start`
    i = src.index('{', src.index('=', src.index(start))); n = 0
    for j in range(i, len(src)):
        n += (src[j] == '{') - (src[j] == '}')
        if not n: return src[i + 1:j]
def strings(src, start): return re.findall(r'"([^"]*)"', body(src, start))
def rows(src, start): return len(re.findall(r'\{', body(src, start)))
def enum(src, first):                    # an enum's names, in their order
    return [w.split('=')[0].strip() for w in re.search(r'enum \{ (' + first + r'\b[^}]*)\}', src).group(1).split(',')]
def number(src, pat): return int(re.search(pat, src).group(1), 0)

def values():
    sounds = strings(S, 'SOUND_N[S_N]')
    colours = [f'rgb({",".join(c)})' for c in re.findall(r'RGB\((\d+), (\d+), (\d+)\)', body(D, 'BG[S_N]'))]
    starts = [int(n) for row in re.findall(r'\},\s*\{(\d+), (\d+)\}\}', body(S, 'VSET[S_N]')) for n in row]        # where each instrument's two settings begin
    fx = enum(H, 'FX_NONE')
    assert len(starts) == 2 * len(sounds) and len(sounds) == len(colours) == len(enum(H, 'S_SAX')) - 1
    v = {'version': re.search(r'VERSION_TEXT "TADPOLE ([^"]+)"', (ROOT / 'app/app.c').read_text()).group(1), 'kind': number(S, r'#define KIND (\d+)'),
         'sounds': sounds, 'colours': colours, 'starts': starts, 'effects': strings(S, 'FX_NAME[FX_N]'), 'timed': [fx.index(k) for k in ('FX_DELAY', 'FX_TAPE', 'FX_TREM')],
         'times': number(H, r'#define TOY_TIMES (\d+)'), 'targets': 1 + 4 + 3 * number(H, r'#define TOY_FX (\d+)') + 2, 'waves': len(strings(S, 'WAVE_N[W_N]')),
         'turns': rows(S, 'TURN[]'), 'steps': rows(S, 'STEP[]'), 'arps': len(strings(S, 'ARP_NAME[ARP_N]')), 'chords': len(strings(S, 'CHORD_TXT[CHORD_N]')),
         'arpSpeeds': rows(S, 'ARPS[]'), 'scales': rows(C, 'SCALE[]') // 2, 'beats': re.findall(r'"([^"]*)"', body(L, 'BEAT[DRUM_N]')), 'paces': rows(L, 'PACE[]'), 'drums': strings(B, 'DRUM_ROW[TOY_DRUMS]'), 'shapes': strings(B, 'SHAPE_TXT[SHAPE_N]'), 'chances': strings(B, 'CHANCE_TXT[CHANCE_N]'), 'whens': strings(B, 'WHEN_TXT[WHEN_N]'), 'tempo': [number(S, r'#define TEMPO_MIN (\d+)'), number(S, r'#define TEMPO_MAX (\d+)')],
         'jams': number(J, r'#define NJAM (\d+)'), 'accents': number(H, r'#define ACCENTS (0x\w+)u'), 'keys': number((BASE / 'include/plat.h').read_text(), r'#define NKEYS (\d+)')}
    assert len(v['effects']) == len(fx) - 1
    return v

def tables():                            # the built-in presets, this version's and (tables.c): {'now': [(bytes, name) ...]}
    out = {}
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['gcc', '-std=gnu11', '-O2', '-w', f'-I{ROOT}/app', f'-I{BASE}/include', str(HERE / 'tables.c'), '-lm', '-o', f'{d}/tables'], check=True)
        for l in subprocess.run([f'{d}/tables'], check=True, capture_output=True, text=True).stdout.splitlines():
            which, data, name = l.split(' ', 2)
            if which == 'words': out[which] = json.loads(name); continue
            out.setdefault(which, []).append((data, name))
    return out

def scripts():                           # the protocol with fm1-base's MIDI link, the model
    page = make_site.tool_pages(ROOT / 'app')['backup/index.html']
    protocol = re.search(r'(// --- backup protocol: begin.*?// --- backup protocol: end)', page, re.S).group(1)
    link = re.search(r'// one MIDI in/out pair.*?\n(class Link \{.*?\n\})\n', page, re.S).group(1)
    return protocol, link, (HERE / 'model.js').read_text()

def main(out):
    if not WASM.exists(): raise SystemExit('first, with Emscripten (docs/DETAILS.md): tools/build.sh --web')
    protocol, link, model = scripts()
    fonts = ''.join(f"@font-face {{ font-family: 'Barlow Semi Condensed'; font-weight: {w}; src: url(data:font/woff2;base64,"
                    f"{base64.b64encode((BASE / f'web/fonts/BarlowSemiCondensed-{w}.woff2').read_bytes()).decode()}) format('woff2'); }}\n" for w in (600, 700))
    v = page_values()
    fill = {'FONTS': fonts, 'TABLES': 'const T = ' + json.dumps(v) + ';', 'PROTOCOL': protocol, 'LINK': link, 'MODEL': model, 'VERSION': v['version'], 'EXPORT': (HERE / 'export.js').read_text(), 'LICENCES': html.escape('\n\n'.join((ROOT / 'LICENSES' / f).read_text().strip() for f in ('MIT-Emscripten-musl.txt', 'OFL-1.1-Barlow.txt'))), 'WASM': base64.b64encode(WASM.read_bytes()).decode()}
    text = re.sub(r'\{\{([A-Z]+)\}\}', lambda m: fill[m.group(1)], (HERE / 'page.html').read_text())
    Path(out).write_text(text)

def page_values():
    t = tables()
    return {**values(), **t.pop('words'), 'first': (ROOT / 'app/first_loop.tadloop').read_text(), 'builtIn': {k: [{'data': d, 'name': n} for d, n in v] for k, v in t.items()}}

if __name__ == '__main__':
    if len(sys.argv) != 2: raise SystemExit(__doc__)
    if sys.argv[1] == '--js': print('\n'.join(['const T = ' + json.dumps(page_values()) + ';', scripts()[0], scripts()[2]]))      # (for the test)
    else: main(sys.argv[1])
