#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The engine's tests and the USB sound card's, on the PC.
set -e
cd "$(dirname "$0")/.."
[ -f platform/fm1-base/.pinned ] || sh tools/fetch_platform.sh
mkdir -p build
B=platform/fm1-base
S="-fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover=undefined"
${CC:-gcc} -std=gnu11 -O2 -ffp-contract=off -Iapp/dsp -I$B/include $S tests/toy_test.c -lm -o build/toy_test
# (in 13 parts, as many at a time as there are processors)
seq 0 12 | xargs -P "$(nproc 2> /dev/null || echo 2)" -I{} sh -c 'build/toy_test {} > build/toy_test.{}.txt 2>&1 || { cat build/toy_test.{}.txt; echo "FAIL: engine, part {}"; exit 1; }' ||
    { echo "engine: FAILED"; exit 1; }
seq 0 12 | xargs -I{} cat build/toy_test.{}.txt
echo "engine: all passed"
# two cores must sound as one does, to the last bit, and never write what the other uses (a thread stands in for the second)
C="-std=gnu11 -ffp-contract=off -DTOY_CORES -Iapp/dsp -I$B/include app/dsp/toy.c tests/cores_test.c -lm -lpthread"
${CC:-gcc} -O2 $C -o build/cores_test
for s in 1 2 3 4 5 6; do
    [ "$(MODE=1 build/cores_test $s)" = "$(MODE=2 build/cores_test $s 2> /dev/null)" ] || { echo "two cores: FAILED, seed $s"; exit 1; }
    MODE=3 build/cores_test $s > /dev/null 2>&1
done
${CC:-gcc} -O1 -g -fsanitize=thread $C -o build/cores_test_threads 2> /dev/null && { MODE=2 TSAN_OPTIONS=exitcode=9 build/cores_test_threads 1 > build/cores_test.txt 2>&1 || { cat build/cores_test.txt; echo "two cores: FAILED"; exit 1; }; }
echo "two cores: all passed"
# the model, taught what a sound card is asked: its rate, its mute and its volumes (tests/card_test.c answers)
sed -e 's/        } else if (v == 0x42) {/        } else if (v == 0x02) {\n            card_data(ep_radr[0]);\n            regs[0][17] = 0;\n        } else if (v == 0x42) {/' \
    -e 's/    } else if (rt == 0x01 \&\& rq == 11) {/    } else if ((rt == 0x22 || rt == 0x21) \&\& rq == 1) {\n        if (rt == 0x21 \&\& !card_set(val, idx)) return 0;\n        n = 0;\n    } else if (rt == 0xA1) {\n        if (!card_get(rq, val, idx, rsp)) return 0;\n        n = 2;\n&/' \
    -e 's/regs\[0\]\[17\] = 0x10;  *\/\* no answer \*\//regs[0][17] = card_no();/' \
    -e 's/^#include "..\/chip\/fm1_usb.h"/&\nstatic void card_data(const uint8_t *); static int card_set(uint32_t, uint32_t), card_get(uint32_t, uint32_t, uint32_t, uint8_t *); static uint8_t card_no(void);/' \
    $B/bsp/tests/usb_host_test.c > $B/bsp/tests/usb_host_test_card.c
${CC:-gcc} -std=gnu11 -O1 -w -DTEST_UAC=1 -I$B/bsp/tests -I$B/bsp/chip -I$B/bsp/boards/fm1 $S tests/card_test.c -lm -o build/card_test
build/card_test
rm -f $B/bsp/tests/usb_host_test_card.c
