#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "[1/5] Cleaning old build directories"
rm -rf -- build-linux build-asan-linux

echo "[2/5] Configuring and building the main test run"
cmake -S . -B build-linux \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DSPLAY_SET_API_PERFORMANCE_TIMEOUT=15 \
  -DSPLAY_SET_CLI_PERFORMANCE_TIMEOUT=25 \
  -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
cmake --build build-linux --parallel
ctest --test-dir build-linux --output-on-failure -LE performance

echo "[3/5] Running performance tests with CTest timeouts"
ctest --test-dir build-linux --output-on-failure -L performance

echo "[4/5] Running valgrind memcheck"
cmake --build build-linux --target memcheck

echo "[5/5] Configuring and building the sanitizer run"
cmake -S . -B build-asan-linux -DCMAKE_BUILD_TYPE=Debug -DSPLAY_SET_ENABLE_SANITIZERS=ON -DSPLAY_SET_SANITIZER_KIND=address,undefined
cmake --build build-asan-linux --parallel
ctest --test-dir build-asan-linux --output-on-failure -LE performance
