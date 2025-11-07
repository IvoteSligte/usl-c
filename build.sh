#!/usr/bin/env bash

echo "Building project."

SCRIPT_DIR="$(dirname $0)"

cd "$SCRIPT_DIR"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cd build
make -j
cd ..
