#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# One command from this folder to an installable file, on Linux x86-64 or Windows with WSL:
#     sh tools/make_fwsc.sh          ->  app/build/tadpole.fwsc
# It fetches fm1-base and felucca-bsp from GitHub at pinned commits, JieLi's compiler (checked against a pinned SHA-256)
# and three files of JieLi's SDK (at a pinned commit) from JieLi's own hosts, runs the tests, then builds.
# Needs: curl, git, gcc, python3 with Pillow, xz, patch. On Ubuntu:
#     sudo apt install curl git gcc python3-pil xz-utils patch
set -eu
cd "$(dirname "$0")/.."
for t in curl git gcc python3 xz patch; do command -v $t > /dev/null || { echo "missing: $t (see the top of this script)"; exit 1; }; done
python3 -c 'import PIL' 2> /dev/null || { echo "missing: Pillow (sudo apt install python3-pil)"; exit 1; }
[ -f platform/fm1-base/.pinned ] || sh tools/fetch_platform.sh
(cd platform/fm1-base && sh tools/setup_toolchain.sh --only jieli,ac79-sdk)
sh tests/run_tests.sh
sh tools/build.sh
ls -l app/build/*.fwsc
echo "Built. A new build has not been tried on a real FM-1: make a full flash backup before you install it."
