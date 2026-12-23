#!/usr/bin/env bash
# ROAM-2 helper: poll Mac inbound stability after peer IP change (agent-run post DHCP).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TIMEOUT_SEC="${ROAM_ACCEPT_SEC:-90}"
INTERVAL=5
start=$SECONDS

echo "=== ROAM smoke (≤${TIMEOUT_SEC}s) ==="
while (( SECONDS - start < TIMEOUT_SEC )); do
  if bash "$ROOT/tools/ai/mesh-r1-stability.sh"; then
    echo "ROAM-2: PASS (inbound stable within $((SECONDS - start))s)"
    exit 0
  fi
  sleep "$INTERVAL"
done
echo "ROAM-2: FAIL (timeout ${TIMEOUT_SEC}s)"
exit 1