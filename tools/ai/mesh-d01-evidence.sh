#!/usr/bin/env bash
# D-01 symmetric mesh evidence bundle (Mac local + optional Win via SSH).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
LOG="${MAC_CORE_LOG:-$HOME/deskflow.log}"
WINDOW_SEC="${MESH_D01_WINDOW_SEC:-120}"

if date -v-1S +%Y-%m-%dT%H:%M:%S >/dev/null 2>&1; then
  CUTOFF="$(date -v-"${WINDOW_SEC}"S +%Y-%m-%dT%H:%M:%S)"
else
  CUTOFF="$(date -d "@$(($(date +%s) - WINDOW_SEC))" +%Y-%m-%dT%H:%M:%S)"
fi

echo "=== D-01 evidence $(date -Iseconds 2>/dev/null || date) ==="
echo "Mac core log: $LOG"
echo "window: last ${WINDOW_SEC}s, cutoff=$CUTOFF"
echo ""

echo "=== lsof TCP:24800 ==="
lsof -nP -iTCP:24800 2>/dev/null || echo "(no listeners)"

echo ""
echo "=== deskflow-core processes ==="
pgrep -lf deskflow-core 2>/dev/null || echo "(none)"

echo ""
echo "=== core versions (ipc hello grep from log) ==="
grep -E 'ipc (server|client) got hello|version:' "$LOG" 2>/dev/null | tail -n 8 || echo "(no version lines)"

echo ""
echo "=== switch / reclaim / D-01 (last ${WINDOW_SEC}s, cutoff=$CUTOFF) ==="
if [ -f "$LOG" ]; then
  awk -v cutoff="$CUTOFF" '
    function ts(line) {
      if (substr(line, 1, 1) != "[") return ""
      return substr(line, 2, 19)
    }
    /switch from|reclaiming primary|mesh outbound peer|mesh D-01b/ {
      t = ts($0)
      if (t != "" && t >= cutoff) print
    }
  ' "$LOG" | tail -n 50 || true
  echo "--- counts in window ---"
  reclaim_w=$(awk -v cutoff="$CUTOFF" '
    function ts(line) {
      if (substr(line, 1, 1) != "[") return ""
      return substr(line, 2, 19)
    }
    /reclaiming primary/ && ts($0) >= cutoff { n++ }
    END { print n+0 }
  ' "$LOG")
  switch_w=$(awk -v cutoff="$CUTOFF" '
    function ts(line) {
      if (substr(line, 1, 1) != "[") return ""
      return substr(line, 2, 19)
    }
    /switch from/ && ts($0) >= cutoff { n++ }
    END { print n+0 }
  ' "$LOG")
  echo "reclaim: $reclaim_w  switch: $switch_w"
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
  echo "=== Win log slice (switch/reclaim/D-01) ==="
  bash "$ROOT/tools/ai/logs.sh" --grep 'switch from|reclaiming primary|D-01 input arbitration' -n 30 || true
fi