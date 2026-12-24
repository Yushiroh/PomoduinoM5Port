#!/usr/bin/env bash
# Checks the pictures of every screen (see test_screens.cpp). Run preview/build.sh first: it compiles M5GFX for this.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; b="$here/../.pio/preview"; s="$here/../src"
source "${EMSDK:?set EMSDK to your Emscripten SDK folder}/emsdk_env.sh" 2>/dev/null
em++ -std=c++17 -O2 -Wall -D__linux__=1 -DLGFX_LINUX_FB -isystem "$here/../.pio/libdeps/cardputer/M5GFX/src" "$here/test_screens.cpp" "$s"/{app,screens,scenes,mascot,px}.cpp \
  "$b"/{LGFXBase,lgfx_fonts,lgfx_v1,lgfx_v1_panel}.cpp.o "$b"/lgfx_{miniz,pngle,qrcode,tjpgd,qoi}.c.o -sALLOW_MEMORY_GROWTH=1 -o "$b/test_screens.js"
"$EMSDK_NODE" "$b/test_screens.js"
