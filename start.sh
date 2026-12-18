#!/bin/bash
set -e
cd "$(dirname "$0")"
cmake -S . -B build-terminal -DCMAKE_BUILD_TYPE=Release
cmake --build build-terminal --target MiniChat -j 4
exec ./build-terminal/MiniChat "$@"
