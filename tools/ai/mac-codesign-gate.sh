#!/usr/bin/env bash
# Shared macOS codesign gates for Deskflow-Pro (sourced by pro-deploy.sh / mac-start.sh).
# Unsigned or stale signatures break LAN inbound on :24800 (loopback may still work).
set -euo pipefail

mac_codesign_die() {
  printf '[%s] ERROR: %s\n' "$(date +%H:%M:%S)" "$*" >&2
  printf '[%s] ERROR: fix: ninja -C build-pro codesign-dev  OR  bash tools/ai/pro-deploy.sh\n' "$(date +%H:%M:%S)" >&2
  exit 1
}

# Prints nothing; returns 0 if bundle reports unsigned.
mac_codesign_bundle_is_unsigned() {
  local bundle="$1"
  codesign -dv --verbose=2 "$bundle" 2>&1 | grep -q "not signed at all"
}

# Fail if bundle is unsigned or strict verify fails.
mac_codesign_assert_valid() {
  local bundle="$1"
  local label="${2:-$bundle}"
  [ -d "$bundle" ] || mac_codesign_die "missing app bundle: $label"
  if mac_codesign_bundle_is_unsigned "$bundle"; then
    mac_codesign_die "Mac app is not signed (codesign -dv): $label"
  fi
  if ! codesign --verify --deep --strict "$bundle" 2>/dev/null; then
    codesign --verify --deep --strict "$bundle" 2>&1 || true
    mac_codesign_die "codesign --verify --deep --strict failed: $label"
  fi
}

# Re-run codesign-dev when stamp is stale vs GUI/core or verify fails.
mac_codesign_ensure_build_bundle_signed() {
  local build_dir="$1"
  local ninja="${2:-ninja}"
  local bundle="$build_dir/bin/Deskflow.app"
  local stamp="$build_dir/CMakeFiles/codesign-dev.stamp"
  local core="$bundle/Contents/MacOS/deskflow-core"
  local gui="$bundle/Contents/MacOS/Deskflow"

  [ -d "$bundle" ] || mac_codesign_die "build bundle missing: $bundle (run ninja Deskflow deskflow-core codesign-dev)"

  local need=0
  if mac_codesign_bundle_is_unsigned "$bundle"; then
    need=1
  elif ! codesign --verify --deep --strict "$bundle" 2>/dev/null; then
    need=1
  elif [ ! -f "$stamp" ]; then
    need=1
  elif [ -f "$core" ] && [ "$core" -nt "$stamp" ]; then
    need=1
  elif [ -f "$gui" ] && [ "$gui" -nt "$stamp" ]; then
    need=1
  fi

  if [ "$need" -eq 1 ]; then
    printf '[%s] codesign: build bundle stale or invalid — running codesign-dev\n' "$(date +%H:%M:%S)"
    # Fingerprint or Resources changes after the stamp can break the seal; ninja may no-op
    # if only sealed resources changed — drop the stamp so codesign-dev must re-run.
    rm -f "$stamp"
    "$ninja" -C "$build_dir" codesign-dev
  fi
  mac_codesign_assert_valid "$bundle" "build-pro/bin/Deskflow.app"
}