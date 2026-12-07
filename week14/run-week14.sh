#!/usr/bin/env bash
set -euo pipefail

# Work from this script's directory, even when launched from elsewhere.
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

if ! command -v cmake >/dev/null 2>&1; then
    printf '%s\n' 'CMake is missing. Install the WSL build dependencies:' \
        'sudo apt update && sudo apt install build-essential cmake libgl1-mesa-dev xorg-dev'
    exit 1
fi

# Keep Linux artifacts separate from the Windows build directory.
cmake -S . -B build-wsl -DCMAKE_BUILD_TYPE=Debug
cmake --build build-wsl --target cg --parallel
exec ./build-wsl/bin/cg "$@"

