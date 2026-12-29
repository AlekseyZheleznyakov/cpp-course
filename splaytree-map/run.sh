#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "[1/6] Cleaning old build directories"
rm -rf -- build-linux build-asan-linux

echo "[2/6] Configuring and building the main test run"
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSPLAY_MAP_ENABLE_WERROR=ON -DSPLAY_MAP_PERFORMANCE_TIMEOUT=8
cmake --build build-linux --parallel

echo "[3/6] Running unit tests"
ctest --test-dir build-linux --output-on-failure -LE performance

echo "[4/6] Running performance tests"
ctest --test-dir build-linux --output-on-failure -L performance

echo "[5/6] Running valgrind memcheck"
cmake --build build-linux --target memcheck

echo "[6/6] Configuring and building the sanitizer run"
cmake -S . -B build-asan-linux -DCMAKE_BUILD_TYPE=Debug -DSPLAY_MAP_ENABLE_WERROR=ON -DSPLAY_MAP_ENABLE_SANITIZERS=ON -DSPLAY_MAP_SANITIZER_KIND=address,undefined
cmake --build build-asan-linux --parallel
ctest --test-dir build-asan-linux --output-on-failure -LE performance
