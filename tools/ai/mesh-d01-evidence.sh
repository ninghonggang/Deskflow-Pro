#!/usr/bin/env bash
# D-01 symmetric mesh evidence bundle (Mac local + optional Win via SSH).
# Does not require manual mouse testing; summarizes ports, PIDs, versions, switch/reclaim alignment.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
LOG="${MAC_CORE_LOG:-$HOME/deskflow.log}"
WINDOW_SEC="${MESH_D01_WINDOW_SEC:-120}"

echo "=== D-01 evidence $(date -Iseconds) ==="
echo "Mac core log: $LOG"
echo ""

echo "=== lsof TCP:24800 ==="
lsof -nP -iTCP:24800 2>/dev/null || echo "(no listeners)"

echo ""
echo "=== deskflow-core processes ==="
ps aux | grep -E '[d]eskflow-core' || true

echo ""
echo "=== core versions (ipc hello grep from log) ==="
grep -E 'ipc (server|client) got hello|version:' "$LOG" 2>/dev/null | tail -n 8 || echo "(no version lines)"

echo ""
echo "=== switch / reclaim counts (last ${WINDOW_SEC}s) ==="
if [ -f "$LOG" ]; then
  cutoff=$(date -v-"${WINDOW_SEC}"S "+%H:%M:%S" 2>/dev/null || date -d "@$(($(date +%s) - WINDOW_SEC))" "+%H:%M:%S")
  awk -v cutoff="$cutoff" '
    /switch from|reclaiming primary|mesh outbound peer/ {
      if ($2 >= cutoff || cutoff == "") print
    }
  ' "$LOG" | tail -n 40 || true
  echo "--- totals today ---"
  grep -c 'reclaiming primary' "$LOG" 2>/dev/null || echo "reclaim: 0"
  grep -c 'switch from' "$LOG" 2>/dev/null || echo "switch: 0"
else
  echo "(missing log)"
fi

if command -v sshpass >/dev/null 2>&1; then
  eval "$(bash "$ROOT/tools/ai/resolve-win-host.sh")"
  export SSHPASS="${DESKFLOW_WIN_PASS:-nhg211981}"
  echo ""
  echo "=== Win deskflow-core (remote) ==="
  WIN_PS='
$ProgressPreference="SilentlyContinue"
Get-CimInstance Win32_Process -Filter "Name=''deskflow-core.exe''" |
  Select-Object ProcessId,CommandLine |
  Format-List
'
  ENC="$(printf '%s' "$WIN_PS" | iconv -f UTF-8 -t UTF-16LE | base64 | tr -d '\n')"
  sshpass -e ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR -o ConnectTimeout=10 \
    "${DESKFLOW_WIN_USER:-nhg}@${DESKFLOW_WIN_HOST}" \
    "powershell -NoProfile -NonInteractive -OutputFormat Text -EncodedCommand $ENC" 2>/dev/null || echo "(ssh failed)"

  echo ""
  echo "=== Win log slice (switch/reclaim) ==="
  bash "$ROOT/tools/ai/logs.sh" --grep 'switch from|reclaiming primary' -n 25 || true
fi