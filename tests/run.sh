#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
cd "$(dirname "$0")/.." || exit 1
mkdir -p build/results build/ep-ui
set -e
cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/ep_ui_test.c -lm -o build/test
build/test build/ep-ui > build/results/ui.log || { grep -v 'ok$' build/results/ui.log; exit 1; }
tail -2 build/results/ui.log

for suite in ep_audio ep_pan yc_audio; do
    cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal "tests/${suite}_test.c" -lm -o "build/$suite"
done
build/ep_audio > build/results/audio.log
build/ep_pan > build/results/pan.log
build/yc_audio build/results/YC.wav > build/results/yc.log
tail -1 build/results/audio.log
cat build/results/yc.log
cc -O2 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/faces_audio_test.c -lm -o build/faces
build/faces > build/results/faces.log
tail -1 build/results/faces.log
for suite in punch tape hold_rec live_take; do
    cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal "tests/${suite}_test.c" -lm -o "build/$suite"
    "build/$suite" > "build/results/$suite.log"
    tail -1 "build/results/$suite.log"
done
cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/ep_release_test.c -lm -o build/release
build/release build/ep-release.wav
cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/contact_test.c -lm -o build/contact
build/contact build/contact.wav
