#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Exercise the loader on fake NOR only. Optionally supply a previous hardware package.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
current=dist/ReFACE-OFF-0.5.1-HARDWARE.fwsc
previous=${1:-$current}
cc -O2 tests/ota_test.c -o build/ota
cc -O2 tests/ldr_test.c -o build/ldr
build/ota "$current"
build/ldr "$previous" "$current"
if [ "$previous" != "$current" ]; then build/ldr "$current" "$previous"; fi
