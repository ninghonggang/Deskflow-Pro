#!/usr/bin/env bash
# Run when stuck cmake/ninja on build-pro block the volume: kill them first, then use home mirror.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${DESKFLOW_PRO_BUILD:-$HOME/dfp-build-pro-mirror}"
CMAKE="${DESKFLOW_CMAKE:-$(cd "$ROOT/.." && pwd)/.tools/cmake/data/bin/cmake}"
NINJA="${DESKFLOW_NINJA:-$HOME/.workbuddy/binaries/python/versions/3.13.12/bin/ninja}"
CTEST="$(dirname "$CMAKE")/ctest"

killall -9 cmake ninja 2>/dev/null || true
sleep 2

mkdir -p "$BUILD"
rsync -a --delete "$ROOT/build-pro/" "$BUILD/"
rm -f "$BUILD/.ninja_lock"

exec bash "$ROOT/tools/ai/pro-test.sh"