#!/usr/bin/env bash
# M0-8 helper: aggregate R1 + D01 checks from local logs (not a substitute for manual D01-2/6).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
LOG="${MAC_CORE_LOG:-$HOME/deskflow.log}"
WINDOW_SEC="${MESH_M08_WINDOW_SEC:-3600}"
MAC_NAME="${MESH_MAC_SCREEN:-NhgMacBook}"
WIN_NAME="${MESH_WIN_SCREEN:-DESKTOP-0J9OKKC}"
OUT="${MESH_M08_OUT:-$ROOT/docs/dev/evidence/R1_signoff_latest.txt}"

if date -v-1S +%Y-%m-%dT%H:%M:%S >/dev/null 2>&1; then
  CUTOFF="$(date -v-"${WINDOW_SEC}"S +%Y-%m-%dT%H:%M:%S)"
else
  CUTOFF="$(date -d "@$(($(date +%s) - WINDOW_SEC))" +%Y-%m-%dT%H:%M:%S)"
fi

mkdir -p "$(dirname "$OUT")"
{
  echo "=== M0-8 / R1 signoff bundle $(date -Iseconds 2>/dev/null || date) ==="
  echo "window=${WINDOW_SEC}s cutoff=$CUTOFF"
  echo ""

  echo "--- mesh-r1-stability ---"
  bash "$ROOT/tools/ai/mesh-r1-stability.sh" || echo "R1-4: FAIL"
  echo ""

  echo "--- mesh-d01-evidence (tail) ---"
  MESH_D01_WINDOW_SEC="$WINDOW_SEC" bash "$ROOT/tools/ai/mesh-d01-evidence.sh" 2>&1 | tail -n 40
  echo ""

  switch_w=$(awk -v cutoff="$CUTOFF" '
    function ts(line) {
      if (substr(line, 1, 1) != "[") return ""
      return substr(line, 2, 19)
    }
    /switch from/ && ts($0) >= cutoff { n++ }
    END { print n+0 }
  ' "$LOG")
  echo "D01-4 switch_count_in_window=$switch_w (need >= 20 for stress)"
  if [[ "$switch_w" -ge 20 ]]; then echo "D01-4: PASS (log count)"; else echo "D01-4: FAIL (log count)"; fi

  self_grab=$(awk -v cutoff="$CUTOFF" -v mac="$MAC_NAME" -v win="$WIN_NAME" '
    function ts(line) {
      if (substr(line, 1, 1) != "[") return ""
      return substr(line, 2, 19)
    }
    /grabbed clipboard/ && ts($0) >= cutoff {
      if (($0 ~ ("computer \"" mac "\" grabbed clipboard") && index($0, "from \"" mac "\"") > 0) ||
          ($0 ~ ("computer \"" win "\" grabbed clipboard") && index($0, "from \"" win "\"") > 0)) {
        n++
      }
    }
    END { print n+0 }
  ' "$LOG")
  echo "D01-5 self_grab_lines_in_window=$self_grab (want 0)"
  if [[ "$self_grab" -eq 0 ]]; then echo "D01-5: PASS"; else echo "D01-5: WARN (see log — local-primary grabs may be benign)"; fi

  mac_from_win=$(grep -F "grabbed clipboard 0 from \"$WIN_NAME\"" "$LOG" | awk -v cutoff="$CUTOFF" '
    { if (substr($0,2,19) >= cutoff) n++ } END { print n+0 }
  ')
  win_from_mac=$(grep -F "computer \"$WIN_NAME\" grabbed clipboard 0 from \"$MAC_NAME\"" "$LOG" | awk -v cutoff="$CUTOFF" '
    { if (substr($0,2,19) >= cutoff) n++ } END { print n+0 }
  ')
  echo "R1-7 mac<=win grabs=$mac_from_win win<=mac grabs=$win_from_mac"
  if [[ "$mac_from_win" -ge 1 && "$win_from_mac" -ge 1 ]]; then echo "R1-7: PASS (log)"; else echo "R1-7: FAIL (need bidirectional text clip in window)"; fi

  echo ""
  echo "Manual still required: D01-1/2/3/6/7 (single-cross 5s, injection feel, cross-state, idle 5min)"
} | tee "$OUT"

echo ""
echo "wrote $OUT"