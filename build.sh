#!/bin/sh
set -eu
cd "$(dirname "$0")"
target=${1:-}
if [ -z "$target" ]; then
    case "$(uname -s)" in
        Linux) target=ubuntu;;
        MINGW*|MSYS*|CYGWIN*) target=windows;;
        Darwin|iOS|iPadOS) target=ipad;;
        *) echo "Choose null|ubuntu|windows|ipad|llm"; exit 1;;
    esac
fi
case "$target" in
    null) cmake -S . -B build-null -DARCADE_HEADLESS=ON -DCMAKE_BUILD_TYPE=Release; cmake --build build-null -j2; ./build-null/arcade_null;;
    ubuntu) pio run -e linux; .pio/build/linux/program;;
    windows) cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release; cmake --build build-windows -j2; ./build-windows/arcade.exe;;
    ipad) python3 web/run_ipad.py;;
    llm) echo "Boot github.com/vincentteuben/arcade (see llms.txt)";;
    *) echo "Unknown target: $target"; exit 1;;
esac
