#!/usr/bin/env bash
# Emit build identity for Mac/Win mesh deploy parity (M0-1). Sourceable or run standalone.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
DESKFLOW_BUILD_SHA="$(git rev-parse HEAD)"
DESKFLOW_BUILD_SHA_SHORT="$(git rev-parse --short=12 HEAD)"
if [ -z "$(git status --porcelain)" ]; then
  DESKFLOW_BUILD_DIRTY=0
else
  DESKFLOW_BUILD_DIRTY=1
fi
export DESKFLOW_BUILD_SHA DESKFLOW_BUILD_SHA_SHORT DESKFLOW_BUILD_DIRTY
if [ "${1:-}" = "--export" ]; then
  printf 'DESKFLOW_BUILD_SHA=%s\nDESKFLOW_BUILD_SHA_SHORT=%s\nDESKFLOW_BUILD_DIRTY=%s\n' \
    "$DESKFLOW_BUILD_SHA" "$DESKFLOW_BUILD_SHA_SHORT" "$DESKFLOW_BUILD_DIRTY"
else
  echo "$DESKFLOW_BUILD_SHA_SHORT dirty=$DESKFLOW_BUILD_DIRTY full=$DESKFLOW_BUILD_SHA"
fi