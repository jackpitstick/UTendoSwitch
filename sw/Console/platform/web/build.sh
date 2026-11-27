#!/bin/sh
# Build the browser preview: compiles the console (core, shell, games, apps) to WebAssembly
# with clang and embeds it in shell.html, producing build/index.html (one self-contained page).
# Needs clang with the wasm32 target, wasm-ld (lld) and Python 3 (python3 or python).
set -e
cd "$(dirname "$0")"
mkdir -p build
clang --target=wasm32 -O2 -std=c99 -ffreestanding -nostdlib -fno-builtin \
  -Wall -Wextra -Wno-unused-parameter \
  -Wl,--no-entry -Wl,--allow-undefined -Wl,--strip-all \
  -o build/game.wasm web_main.c ../../core/*.c ../../shell/*.c ../../games/*/*.c ../../apps/*/*.c
PY=$(command -v python3 || command -v python)
"$PY" - <<'EOF'
import base64
b64 = base64.b64encode(open("build/game.wasm", "rb").read()).decode()
html = open("shell.html").read().replace("/*WASM_B64*/", b64)
open("build/index.html", "w").write(html)
print(f"build/index.html ({len(html) // 1024} KB, wasm {len(b64) * 3 // 4 // 1024} KB)")
EOF
