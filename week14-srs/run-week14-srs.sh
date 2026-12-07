#!/usr/bin/env bash
set -euo pipefail

# Скрипт тұрған папкадан жұмыс істейді.
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

if ! command -v cmake >/dev/null 2>&1; then
    printf '%s\n' 'CMake жоқ. WSL тәуелділіктерін орнатыңыз:' \
        'sudo apt update && sudo apt install build-essential cmake libgl1-mesa-dev xorg-dev'
    exit 1
fi

cmake -S . -B build-wsl -DCMAKE_BUILD_TYPE=Release
cmake --build build-wsl --target cg --parallel
exec ./build-wsl/bin/cg "$@"
