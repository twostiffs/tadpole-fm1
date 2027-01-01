#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build TADPOLE: app/build/tadpole.fwsc, or with --host the simulator (app/build/host/tadpole_host).
# The .fwsc needs JieLi's toolchain and three files of its SDK: platform/fm1-base/tools/setup_toolchain.sh --only
# jieli,ac79-sdk fetches both, checked against pinned hashes. Python 3 needs Pillow.
set -e
cd "$(dirname "$0")/.."
[ -f platform/fm1-base/.pinned ] || sh tools/fetch_platform.sh
exec python3 platform/fm1-base/tools/build.py app "$@"
