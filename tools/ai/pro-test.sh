#!/usr/bin/env bash
# Deskflow-Pro isolated tests (does not use deskflow-src / Deskflow-TIS).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${DESKFLOW_PRO_BUILD:-$ROOT/build-pro}"
DESKFLOW_TOOLS="$(cd "$ROOT/.." && pwd)/.tools/cmake/data/bin/cmake"
CMAKE="${DESKFLOW_CMAKE:-}"
if [[ -z "$CMAKE" ]]; then
  if command -v cmake >/dev/null 2>&1; then
    CMAKE="$(command -v cmake)"
  elif [[ -x "$DESKFLOW_TOOLS" ]]; then
    CMAKE="$DESKFLOW_TOOLS"
  fi
fi
if [[ -z "$CMAKE" || ! -x "$CMAKE" ]]; then
  echo "cmake not found (set DESKFLOW_CMAKE or install cmake)" >&2
  exit 1
fi
NINJA="${DESKFLOW_NINJA:-$HOME/.workbuddy/binaries/python/versions/3.13.12/bin/ninja}"
CTEST_BIN="$(dirname "$CMAKE")/ctest"

"$CMAKE" -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}" -G Ninja \
  -DCMAKE_MAKE_PROGRAM="$NINJA"
CTEST=(
  ClipboardImageTests
  WinClipboardLaneGateTests
  WinFileRenderPolicyTests
  WinFilePromiseOfferGenerationTests
  WinStuckModifierReleaseTests
  ClipboardCapabilityTests
  ClipboardCtDomainTests
  ClipboardLazyFileScopeTests
  ClipboardModuleRegistryTests
  ClipboardOwnershipTests
  ClipboardThreeWayIsolationTests
  ClipboardLaneSlotUpdateTests
  AsyncFilePromiseTests
  InputOwnershipServiceTests
  SwitchPolicyTests
  FileClipboardTests
  FileClipTests
  PairingKeyFormatTests
  MeshOrchestratorTests
  MeshConnectionStrategyRegistryTests
  ScreenCatalogCodecTests
  SwitchConditionTests
  PairingGroupKeyTests
  Barrier19PeerHandshakeTests
  InputSwitchHintCodecTests
  ServerConfigLayoutCompilerTests
  ServerClipboardIdleSyncTests
  MeshInputOwnershipTests
  DiscoveryGroupKeyValidatorTests
  HostStateBroadcastTests
  SecureSocketHandshakeTests
)
"$CMAKE" --build "$BUILD" --parallel "$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)" --target "${CTEST[@]}"

for t in "${CTEST[@]}"; do
  "$CTEST_BIN" --test-dir "$BUILD/src/unittests" -R "^${t}$" --output-on-failure
done

echo "Deskflow-Pro clipboard unit tests passed."

bash "$ROOT/tools/ai/arch-lint.sh"