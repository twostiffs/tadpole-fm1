#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# MANUAL.md's pictures, into docs/manual: the screens come from the simulator, the FM-1 is drawn (draw.js).
# Needs tools/build.sh --host and --web, and Node with Playwright.
set -e
export TADPOLE_EMPTY=1                  # the pictures begin with empty loops (app/jams.c loop_first)
cd "$(dirname "$0")/../.."
[ -x app/build/host/tadpole_host ] || sh tools/build.sh --host
mkdir -p build/manual docs/manual
(cd build/manual && ../../app/build/host/tadpole_host ../../tools/manual/screens.txt . > log.txt 2>&1) || { grep FAIL build/manual/log.txt; exit 1; }
python3 tools/presets/make_page.py build/manual/editor.html
F=platform/fm1-base/assets/fonts
node tools/manual/connect.js $F docs/manual/connect.png one
node tools/manual/connect.js $F docs/manual/connect-splitter.png
exec node tools/manual/draw.js build/manual docs/manual
