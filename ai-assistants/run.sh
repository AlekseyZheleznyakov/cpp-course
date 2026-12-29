#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "[1/5] Cleaning old build directories"
rm -rf -- build-wsl build-asan-wsl

echo "[2/5] Configuring and building the main test run"
cmake -S . -B build-wsl -DCMAKE_BUILD_TYPE=RelWithDebInfo -DASSISTANTS_ENABLE_WERROR=ON
cmake --build build-wsl --parallel

echo "[3/5] Running unit tests"
ctest --test-dir build-wsl --output-on-failure

echo "[4/5] Running valgrind memcheck"
cmake --build build-wsl --target memcheck

echo "[5/5] Configuring and building the sanitizer run"
cmake -S . -B build-asan-wsl -DCMAKE_BUILD_TYPE=Debug -DASSISTANTS_ENABLE_WERROR=ON -DASSISTANTS_ENABLE_SANITIZERS=ON -DASSISTANTS_SANITIZER_KIND=address,undefined
cmake --build build-asan-wsl --parallel
ctest --test-dir build-asan-wsl --output-on-failure
