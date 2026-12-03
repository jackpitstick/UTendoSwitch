#!/bin/sh
# Checks Pong's drawing on the PC against a model of the RA8875's two layers.
set -e
cd "$(dirname "$0")/.."
${CC:-cc} -std=c99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  tests/pong_draw_test.c core/gfx.c -o tests/pong_draw_test
./tests/pong_draw_test
