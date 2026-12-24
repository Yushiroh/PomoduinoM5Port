#!/usr/bin/env bash
# Logic tests on the PC. Uses g++/clang++, or Emscripten + node when there is no compiler (EMSDK = its folder).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
src=("$here/test_app.cpp" "$here/../src/app.cpp")
flags=(-std=c++17 -O2 -Wall -Wextra)
if cxx=$(command -v g++ || command -v clang++); then "$cxx" "${flags[@]}" "${src[@]}" -o "$out/t"; "$out/t"
else source "${EMSDK:?no C++ compiler: set EMSDK to an Emscripten SDK folder}/emsdk_env.sh" 2>/dev/null
  em++ "${flags[@]}" -fsanitize=undefined "${src[@]}" -o "$out/t.js"; "$EMSDK_NODE" "$out/t.js"; fi
