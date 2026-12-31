#!/usr/bin/env bash
# Deskflow-Pro: Mac build + optional Windows CI deploy (does not touch deskflow-src / TIS).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
_DEFAULT_CMAKE="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && cd .. && pwd)/.tools/cmake/data/bin/cmake"
CMAKE="${DESKFLOW_CMAKE:-${_DEFAULT_CMAKE}}"
NINJA="${DESKFLOW_NINJA:-$HOME/.workbuddy/binaries/python/versions/3.13.12/bin/ninja}"
QT_PREFIX="${DESKFLOW_QT:-/Volumes/NhgWork/01-work/99-我的资料/MyProgram/001-Deskflow/Qt/6.12.1/macos}"
BUILD="$ROOT/build-pro"
PRO_APP="${DESKFLOW_PRO_MAC_APP:-/Applications/Deskflow-Pro.app}"

log() { printf '[%s] %s\n' "$(date +%H:%M:%S)" "$*"; }
die() { log "ERROR: $*"; exit 1; }

# codesign gates (LAN :24800 inbound requires a valid signed bundle; stamp mtime alone is not enough)
# shellcheck source=tools/ai/mac-codesign-gate.sh
source "$ROOT/tools/ai/mac-codesign-gate.sh"

[ -x "$CMAKE" ] || die "cmake not found: $CMAKE"
[ -x "$NINJA" ] || die "ninja not found: $NINJA"

eval "$(bash "$ROOT/tools/ai/build-fingerprint.sh" --export)"
log "build fingerprint: ${DESKFLOW_BUILD_SHA_SHORT} dirty=${DESKFLOW_BUILD_DIRTY}"

log "configure $BUILD"
"$CMAKE" -S "$ROOT" -B "$BUILD" -G Ninja \
  -DCMAKE_MAKE_PROGRAM="$NINJA" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$QT_PREFIX" \
  -DBUILD_TESTS=ON \
  -DBUILD_OSX_BUNDLE=ON \
  -DAPPLE_CODESIGN_DEV="Deskflow Local Dev"

log "build Deskflow + deskflow-core + codesign-dev (whole bundle: Qt frameworks, GUI, core)"
"$NINJA" -C "$BUILD" Deskflow deskflow-core ClipboardCapabilityTests ClipboardModuleRegistryTests \
  FileClipboardTests FileClipTests PairingKeyFormatTests codesign-dev

QT_BIN="$(dirname "$CMAKE")/../Qt/bin"
[ -x "${DESKFLOW_QT_MACDEPLOYQT:-$QT_PREFIX/bin/macdeployqt}" ] && MACDEPLOY="${DESKFLOW_QT_MACDEPLOYQT:-$QT_PREFIX/bin/macdeployqt}" || MACDEPLOY=""
if [ -n "$MACDEPLOY" ] && [ -x "$MACDEPLOY" ]; then
  log "macdeployqt on Deskflow.app (invalidates signature — re-sign bundle)"
  "$MACDEPLOY" "$BUILD/bin/Deskflow.app" -always-overwrite
  "$NINJA" -C "$BUILD" codesign-dev
fi

# Never ditto an unsigned/stale bundle to /Applications (Agent must not ninja-only core → ditto).
mac_codesign_ensure_build_bundle_signed "$BUILD" "$NINJA"
log "build bundle codesign verify OK"

log "unit tests"
CTEST_BIN="$(dirname "$CMAKE")/ctest"
"$CTEST_BIN" --test-dir "$BUILD/src/unittests" \
  -R 'ClipboardCapabilityTests|ClipboardModuleRegistryTests|ClipboardOwnershipTests|ClipboardThreeWayIsolationTests|FileClipboardTests|FileClipTests|PairingKeyFormatTests|MeshOrchestratorTests|MeshConnectionStrategyRegistryTests|ScreenCatalogCodecTests|PairingGroupKeyTests' \
  --output-on-failure

if [ -d "$BUILD/bin/Deskflow.app" ]; then
  FP_DIR="$BUILD/bin/Deskflow.app/Contents/Resources"
  mkdir -p "$FP_DIR"
  bash "$ROOT/tools/ai/build-fingerprint.sh" --export >"$FP_DIR/build-fingerprint.txt"
  log "wrote build-fingerprint.txt in build bundle (before ditto — post-install writes break sealed resources)"
  mac_codesign_ensure_build_bundle_signed "$BUILD" "$NINJA"

  log "install Mac app → $PRO_APP"
  rm -rf "$PRO_APP"
  ditto "$BUILD/bin/Deskflow.app" "$PRO_APP"
  mac_codesign_assert_valid "$PRO_APP" "$PRO_APP"
  log "installed app codesign verify OK"
fi

log "start Mac server (Deskflow-Pro.app)"
export DESKFLOW_MAC_APP="$PRO_APP"
bash "$ROOT/tools/ai/mac-start.sh" --restart

if [ "${DESKFLOW_SKIP_WIN_DEPLOY:-0}" != 1 ]; then
  log "Windows deploy via Deskflow-Pro GitHub Actions"
  export DESKFLOW_GH_REPO="${DESKFLOW_GH_REPO:-ninghonggang/Deskflow-Pro}"
  export DESKFLOW_BRANCH="${DESKFLOW_BRANCH:-main}"
  export DESKFLOW_GIT_REMOTE="${DESKFLOW_GIT_REMOTE:-origin}"
  bash "$ROOT/tools/ai/win-deploy.sh"
fi

log "done"