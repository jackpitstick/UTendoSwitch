#!/bin/sh
# Build the whole console for the PC with address/undefined-behaviour checks and soak-test it.
set -e
cd "$(dirname "$0")/.."
${CC:-cc} -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  tests/sim.c core/*.c shell/*.c games/*/*.c apps/*/*.c -o tests/sim
./tests/sim
