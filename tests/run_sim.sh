#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The pages, the buttons and the presets in the simulator: every tests/*.txt, four at a time. Pictures go to build/sim.
set -e
export TADPOLE_EMPTY=1                  # no loop to begin with (app/jams.c loop_first); tests/first_test.py is the one that wants it
cd "$(dirname "$0")/.."
sh tools/build.sh --host > /dev/null 2>&1 || { sh tools/build.sh --host; exit 1; }
mkdir -p build/sim
python3 tests/mkwav.py build/sim/tune.wav 40
python3 tests/mkflash.py build/sim/0120.bin
python3 tests/mkflash.py build/sim/full.bin full
ls tests/*.txt | xargs -P4 -I{} sh -c '
    n=$(basename {} .txt); mkdir -p build/sim/$n; cp build/sim/tune.wav build/sim/$n/ 
    img=$(sed -n "1s/^# presets: \(.*\)/..\/\1.bin/p" {})
    (cd build/sim/$n && FM1B_FLASH=$img ../../../app/build/host/tadpole_host ../../../{} . > log.txt 2>&1) && echo "ok   $n" || { echo "FAIL $n"; grep FAIL build/sim/$n/log.txt | head -5; exit 1; }'
python3 tests/upgrade_test.py
python3 tests/slot_test.py
python3 tests/slide_test.py
python3 tests/split_test.py
python3 tests/first_test.py
python3 tests/sound_test.py
echo "simulator: all passed"
