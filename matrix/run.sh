#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "[1/6] Cleaning old build directories"
rm -rf -- build-wsl build-asan-wsl

echo "[2/6] Configuring and building the main test run"
cmake -S . -B build-wsl -DCMAKE_BUILD_TYPE=RelWithDebInfo -DMATRIX_ENABLE_WERROR=ON -DMATRIX_POWER_PERFORMANCE_TIMEOUT=3
cmake --build build-wsl --parallel

echo "[3/6] Running unit tests"
ctest --test-dir build-wsl --output-on-failure -LE performance

echo "[4/6] Running performance tests with CTest timeouts"
ctest --test-dir build-wsl --output-on-failure -L performance

echo "[5/6] Running valgrind memcheck"
cmake --build build-wsl --target memcheck

echo "[6/6] Configuring and building the sanitizer run"
cmake -S . -B build-asan-wsl -DCMAKE_BUILD_TYPE=Debug -DMATRIX_ENABLE_WERROR=ON -DMATRIX_ENABLE_SANITIZERS=ON -DMATRIX_SANITIZER_KIND=address,undefined
cmake --build build-asan-wsl --parallel
ctest --test-dir build-asan-wsl --output-on-failure -LE performance
