#!/usr/bin/env bash
# Deskflow-Pro isolated tests (does not use deskflow-src / Deskflow-TIS).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${DESKFLOW_PRO_BUILD:-$ROOT/build-pro}"

if ! command -v cmake >/dev/null 2>&1; then
  echo "cmake not found in PATH" >&2
  exit 1
fi

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
cmake --build "$BUILD" --parallel "$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)"

CTEST=(
  ClipboardCapabilityTests
  ClipboardModuleRegistryTests
  FileClipboardTests
  FileClipTests
)
for t in "${CTEST[@]}"; do
  ctest --test-dir "$BUILD" -R "^${t}$" --output-on-failure
done

echo "Deskflow-Pro clipboard unit tests passed."