#!/usr/bin/env bash
# Copy Mac canonical deskflow-server links to Windows (symmetric mesh 2-node).
# Usage: DESKFLOW_WIN_HOST=192.168.0.17 bash tools/ai/sync-mesh-layout.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
MAC_LINKS="$HOME/Library/Deskflow/deskflow-server.conf"
WIN_HOST="${DESKFLOW_WIN_HOST:-192.168.0.17}"
WIN_USER="${DESKFLOW_WIN_USER:-nhg}"
WIN_PASS="${DESKFLOW_WIN_PASS:-nhg211981}"
export SSHPASS="$WIN_PASS"

if [[ ! -f "$MAC_LINKS" ]]; then
  echo "missing Mac layout: $MAC_LINKS" >&2
  exit 1
fi

echo "sync layout Mac -> $WIN_USER@$WIN_HOST"
sshpass -e scp -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o PubkeyAuthentication=no \
  "$MAC_LINKS" "$WIN_USER@$WIN_HOST:C:/ProgramData/Deskflow/deskflow-server.conf"
echo "ok — restart Deskflow GUI on Windows to reload server config"