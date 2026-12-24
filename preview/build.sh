#!/usr/bin/env bash
# Build the browser preview: one self-contained HTML file.
#   usage: EMSDK=<Emscripten SDK folder> preview/build.sh [output.html]      (after "pio run", which fetches M5GFX)
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; root="$here/.."; out="${1:-$here/preview.html}"
gfx="$root/.pio/libdeps/cardputer/M5GFX/src"
[ -d "$gfx" ] || { echo "run 'pio run' first: the preview uses the M5GFX it downloads" >&2; exit 1; }
source "${EMSDK:?set EMSDK to your Emscripten SDK folder}/emsdk_env.sh" 2>/dev/null
b="$root/.pio/preview"; mkdir -p "$b"
# M5GFX has no web target; its Linux framebuffer target only needs a C library. No panel is used, just the sprite.
flags=(-O2 -D__linux__=1 -DLGFX_LINUX_FB -I"$gfx")
objs=()
for f in lgfx/v1/LGFXBase.cpp lgfx/v1/lgfx_fonts.cpp lgfx/v1/lgfx_v1.cpp lgfx/v1/lgfx_v1_panel.cpp \
         lgfx/utility/lgfx_miniz.c lgfx/utility/lgfx_pngle.c lgfx/utility/lgfx_qrcode.c lgfx/utility/lgfx_tjpgd.c lgfx/utility/lgfx_qoi.c; do
  o="$b/$(basename "$f").o"; objs+=("$o")
  if [ ! -f "$o" ]; then
    case "$f" in *.cpp) em++ -std=c++17 -w "${flags[@]}" -c "$gfx/$f" -o "$o" ;; *) emcc -w "${flags[@]}" -c "$gfx/$f" -o "$o" ;; esac
  fi
done
for f in "$root/src/app.cpp" "$root/src/screens.cpp" "$root/src/scenes.cpp" "$root/src/mascot.cpp" "$root/src/px.cpp" "$here/preview.cpp"; do
  o="$b/$(basename "$f").o"; objs+=("$o"); em++ -std=c++17 -Wall "${flags[@]}" -isystem "$gfx" -c "$f" -o "$o"
done
em++ -O2 "${objs[@]}" -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=createApp -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=0 \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString -sSINGLE_FILE_BINARY_ENCODE=0 -o "$b/app.js"
python3 - "$here/page.html" "$b/app.js" "$out" <<'P'
import sys
page, js, out = sys.argv[1:]
js = open(js, encoding="utf-8").read().replace("</script", "<\\/script")
html = open(page, encoding="utf-8").read()
assert html.count("/*APP_JS*/") == 1
open(out, "w", encoding="utf-8").write(html.replace("/*APP_JS*/", js))
P
ls -la "$out"
