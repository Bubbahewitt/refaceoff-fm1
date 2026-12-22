#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build audio examples from generated notes. No microphone or MIDI device.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build dist
for test in tape_test yc_audio_test faces_preview om_loop_preview
do
    cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal "tests/$test.c" -lm -o "build/demo-$test"
done
build/demo-tape_test dist/Tape-Classic-EP.wav
build/demo-tape_test dist/Tape-Dry.wav dry
build/demo-yc_audio_test dist/YC.wav
build/demo-faces_preview
build/demo-om_loop_preview
