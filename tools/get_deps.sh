#!/bin/bash
# Descarga las librerías exactas usadas en el port (en ./deps)
set -e
cd "$(dirname "$0")/.."
mkdir -p deps && cd deps
get(){ [ -d "$1" ] || git clone -q "$2" "$1"; (cd "$1" && git fetch -q --depth 1 origin "$3" 2>/dev/null || true; git checkout -q "$3"); echo "$1 -> $3"; }
get SDL2        https://github.com/libsdl-org/SDL      2e5b9a860e69afc9fa5259c7b1f0bd52857d475e  # SDL 2.32.x
get openal-soft https://github.com/kcat/openal-soft    dc7d7054a5b4f3bec1dc23a42fd616a0847af948  # 1.24.3
get ogg         https://github.com/xiph/ogg            06a5e0262cdc28aa4ae6797627a783b5010440f0
get vorbis      https://github.com/xiph/vorbis         1b75110b5a2754ba1931d82dd83cb822b266a21d
get libpng      https://github.com/pnggroup/libpng     49363adcfaf098748d7a4c8c624ad8c45a8c3a86  # v1.6.51
get gl4es       https://github.com/ptitSeb/gl4es       2037865590d410bcd7b8d1f22b841472ed6d39ac
