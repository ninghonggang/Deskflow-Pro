#!/usr/bin/env bash
# R1-4: inbound client stable (has connected, no disconnect churn in window).
set -euo pipefail

LOG="${MAC_CORE_LOG:-$HOME/deskflow.log}"
WINDOW_SEC="${MESH_R1_STABILITY_SEC:-600}"
PEER="${MESH_R1_PEER_SCREEN:-DESKTOP-0J9OKKC}"
MAX_DISCONNECTS="${MESH_R1_MAX_DISCONNECTS:-1}"

if date -v-1S +%Y-%m-%dT%H:%M:%S >/dev/null 2>&1; then
  CUTOFF="$(date -v-"${WINDOW_SEC}"S +%Y-%m-%dT%H:%M:%S)"
else
  CUTOFF="$(date -d "@$(($(date +%s) - WINDOW_SEC))" +%Y-%m-%dT%H:%M:%S)"
fi

ts() { awk 'substr($0,2,19)' <<<"$1"; }

echo "=== R1-4 inbound stability $(date -Iseconds 2>/dev/null || date) ==="
echo "log=$LOG peer=$PEER window=${WINDOW_SEC}s cutoff=$CUTOFF max_disconnects=$MAX_DISCONNECTS"
echo ""

established=0
if lsof -nP -iTCP:24800 -sTCP:ESTABLISHED 2>/dev/null | grep -q .; then
  established=1
fi
echo "=== TCP:24800 ESTABLISHED now ==="
lsof -nP -iTCP:24800 -sTCP:ESTABLISHED 2>/dev/null || echo "(none)"

if [[ ! -f "$LOG" ]]; then
  echo "FAIL: missing log $LOG"
  exit 1
fi

connected_w=$(awk -v cutoff="$CUTOFF" -v peer="$PEER" '
  function ts(line) {
    if (substr(line, 1, 1) != "[") return ""
    return substr(line, 2, 19)
  }
  index($0, "has connected") && index($0, peer) && ts($0) >= cutoff { n++ }
  END { print n+0 }
' "$LOG")

disconnect_w=$(awk -v cutoff="$CUTOFF" -v peer="$PEER" '
  function ts(line) {
    if (substr(line, 1, 1) != "[") return ""
    return substr(line, 2, 19)
  }
  index($0, "has disconnected") && index($0, peer) && ts($0) >= cutoff { n++ }
  END { print n+0 }
' "$LOG")

last_connect=$(grep -F "client \"$PEER\" has connected" "$LOG" 2>/dev/null | tail -n 1 | sed 's/^\[\([^]]*\)\].*/\1/' | cut -c1-19)
last_disconnect=$(grep -F "client \"$PEER\" has disconnected" "$LOG" 2>/dev/null | tail -n 1 | sed 's/^\[\([^]]*\)\].*/\1/' | cut -c1-19)

echo ""
echo "in window: has_connected=$connected_w has_disconnected=$disconnect_w"
echo "last_connect=${last_connect:-—} last_disconnect=${last_disconnect:-—}"

session_up=0
if [[ -n "$last_connect" ]] && { [[ -z "$last_disconnect" ]] || [[ "$last_connect" > "$last_disconnect" ]]; }; then
  session_up=1
fi

ok=1
if [[ "$established" -eq 0 ]]; then
  echo "FAIL: no ESTABLISHED session on 24800"
  ok=0
fi
if [[ "$session_up" -eq 0 ]]; then
  echo "FAIL: last peer event is not a stable connect (connect after disconnect)"
  ok=0
fi
if [[ "$disconnect_w" -gt "$MAX_DISCONNECTS" ]]; then
  echo "FAIL: disconnect churn ($disconnect_w > $MAX_DISCONNECTS)"
  ok=0
fi

if [[ "$ok" -eq 1 ]]; then
  echo "PASS: R1-4 inbound stable (as configured)"
  exit 0
fi
exit 1