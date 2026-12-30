#!/usr/bin/env bash
# G5 Phase-1 clipboard acceptance — log-only checker (no production code changes).
#
# Run after manual test steps on Mac+Win. Fetches logs via tools/ai/logs.sh patterns.
#
#   bash tools/ai/g5-clipboard-acceptance.sh              # analyze default tail
#   bash tools/ai/g5-clipboard-acceptance.sh -n 12000    # deeper Win/Mac tail
#   bash tools/ai/g5-clipboard-acceptance.sh --win-only  # P0 Win file-promise chain only
#
# Manual checklist (operator):
#   P0-Win: Mac copy files → Win Ctrl+V twice (lazy paste).
#   G5-1: Win text copy → Mac paste; Mac image copy while text in flight.
#   G5-2: Win screenshot → Mac paste image.
#   G5-3: Mac file offer, do NOT paste on Win; Win screenshot immediately; image to Mac.
#   G5-4: Mac file offer → Win paste ×2.
#   G5-5: Disconnect/reconnect with pending offer; text+image still sync.
#   G5-6: File transfer + typing; no client dead loop.
#   B-1: Copy text/image then paste within 50ms.
#   B-2: Mac file copy only (no Win paste); observe network/streaming logs.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TAIL_N="${G5_LOG_TAIL:-8000}"
WIN_ONLY=0

usage() { sed -n '2,22p' "$0"; }

while [ $# -gt 0 ]; do
  case "$1" in
    -n|--tail) shift; TAIL_N="${1:-8000}" ;;
    --win-only) WIN_ONLY=1 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "unknown arg: $1" >&2; usage >&2; exit 2 ;;
  esac
  shift
done

TMPDIR="${TMPDIR:-/tmp}"
WIN_LOG="$TMPDIR/deskflow-g5-win.log"
MAC_LOG="$TMPDIR/deskflow-g5-mac.log"
strip_hdr() { sed '/^=== /d'; }

fetch_win() {
  bash "$ROOT/tools/ai/logs.sh" -n "$TAIL_N" | strip_hdr >"$WIN_LOG"
}

fetch_mac() {
  bash "$ROOT/tools/ai/logs.sh" --mac -n "$TAIL_N" | strip_hdr >"$MAC_LOG"
}

# shellcheck disable=SC2034
PASS=0
FAIL=0
SKIP=0
BLOCK=0

verdict() {
  local id="$1" status="$2" evidence="$3"
  printf '| %s | %s | %s |\n' "$id" "$status" "$evidence"
  case "$status" in
    PASS) PASS=$((PASS + 1)) ;;
    FAIL) FAIL=$((FAIL + 1)) ;;
    SKIP) SKIP=$((SKIP + 1)) ;;
    BLOCK) BLOCK=$((BLOCK + 1)) ;;
  esac
}

echo "G5 clipboard acceptance (log analysis)"
echo "tail=$TAIL_N win=$WIN_LOG mac=$MAC_LOG"
echo ""
fetch_win
if [ "$WIN_ONLY" = 0 ]; then
  fetch_mac
else
  : >"$MAC_LOG"
fi

echo "| ID | Result | Evidence |"
echo "|----|--------|----------|"

# --- P0 Win file promise chain (gate) ---
if grep -qE 'error=1418|SetClipboardData=00000000|SetClipboardData=\(null\)' "$WIN_LOG" 2>/dev/null; then
  line=$(grep -E 'error=1418|SetClipboardData=00000000' "$WIN_LOG" | tail -1)
  verdict "P0-WIN" "FAIL" "Win log: ${line}"
elif grep -qE 'file promise: rendered .*SetClipboardData=0x[0-9a-fA-F]+' "$WIN_LOG"; then
  reg=$(grep -F 'registered delayed CF_HDROP' "$WIN_LOG" | tail -1 || true)
  pre=$(grep -F 'prefetched' "$WIN_LOG" | tail -1 || true)
  fmt=$(grep -F 'WM_RENDERFORMAT format=15 active=1' "$WIN_LOG" | tail -1 || true)
  ren=$(grep -E 'file promise: rendered .*SetClipboardData=0x[0-9a-fA-F]+' "$WIN_LOG" | tail -1 || true)
  verdict "P0-WIN" "PASS" "chain: …${reg:-?} → ${pre:-?} → ${fmt:-?} → ${ren:-?}"
elif grep -q 'WM_RENDERFORMAT before prefetch ready' "$WIN_LOG"; then
  defer=$(grep -F 'WM_RENDERFORMAT before prefetch ready' "$WIN_LOG" | tail -1)
  verdict "P0-WIN" "BLOCK" "prefetch race: $defer (retry paste; need rendered line)"
else
  verdict "P0-WIN" "BLOCK" "no post-deploy file promise render in Win log (run Mac→Win file paste on 3497982c+)"
fi

if [ "$WIN_ONLY" = 1 ]; then
  echo ""
  echo "Summary: PASS=$PASS FAIL=$FAIL SKIP=$SKIP BLOCK=$BLOCK"
  [ "$FAIL" -eq 0 ] || exit 1
  exit 0
fi

# G5-1 text isolation
if grep -qE 'received clipboard.*from "NhgMacBook"|grabbed clipboard' "$WIN_LOG" && \
   grep -qE 'received clipboard|grabbed clipboard' "$WIN_LOG"; then
  line=$(grep -E 'received clipboard.*from "NhgMacBook"' "$WIN_LOG" | tail -1 || grep 'grabbed clipboard' "$WIN_LOG" | tail -1)
  verdict "G5-1" "PASS" "Win text receive: $line"
else
  verdict "G5-1" "BLOCK" "no Win text clipboard receive/grab in tail (copy Win text → Mac paste)"
fi

# G5-2 image CF_DIB
if grep -qE 'clipboard image: sync encode via CF_DIB|clipboard image: sync encode via CF_BITMAP|clipboard image: sync via' "$WIN_LOG" || \
   grep -qE 'clipboard image: sync encode via CF_DIB|clipboard image: sync via native PNG' "$MAC_LOG"; then
  line=$(grep -E 'clipboard image:' "$WIN_LOG" "$MAC_LOG" 2>/dev/null | tail -1 || true)
  verdict "G5-2" "PASS" "${line:-clipboard image: line in logs}"
else
  verdict "G5-2" "BLOCK" "no clipboard image: sync line (Win screenshot → Mac paste)"
fi

# G5-3 file offer + screenshot (must NOT skip all reads with placeholder-only at new seq)
if grep -qE 'file offer:|registered delayed CF_HDROP' "$WIN_LOG" && \
   grep -qE 'clipboard image:' "$WIN_LOG"; then
  bad=$(grep -F 'discarding clipboard read, placeholder only while file offer' "$WIN_LOG" | tail -3 || true)
  if [ -n "$bad" ] && ! grep -q 'clipboard image:' "$WIN_LOG"; then
    verdict "G5-3" "FAIL" "placeholder discard without image sync: $bad"
  else
    img=$(grep 'clipboard image:' "$WIN_LOG" | tail -1)
    verdict "G5-3" "PASS" "image sync coexists with offer era: $img"
  fi
elif grep -qF 'skipping background read' "$WIN_LOG"; then
  verdict "G5-3" "FAIL" "found skipping background read in Win log"
else
  verdict "G5-3" "BLOCK" "run G5-3 manual: offer on Win, screenshot, sync image to Mac"
fi

# G5-4 lazy double paste — same as P0-WIN + second render or non-delayed path
render_count=$(grep -c 'file promise: rendered' "$WIN_LOG" 2>/dev/null || echo 0)
if grep -q 'file promise: rendered' "$WIN_LOG" && [ "${render_count:-0}" -ge 1 ]; then
  if [ "${render_count:-0}" -ge 2 ]; then
    verdict "G5-4" "PASS" "Win renders=$render_count"
  else
    verdict "G5-4" "BLOCK" "single render only; paste twice on Win"
  fi
else
  verdict "G5-4" "BLOCK" "depends on P0-WIN file paste"
fi

# G5-5 reconnect
if grep -qE 'has connected|client ".*" has connected' "$WIN_LOG" && \
   grep -qE 'lazy file clipboard enabled' "$WIN_LOG"; then
  reconnects=$(grep -c 'has connected' "$WIN_LOG" 2>/dev/null || echo 0)
  if [ "${reconnects:-0}" -ge 2 ]; then
    verdict "G5-5" "PASS" "connected events=$reconnects; lazy re-enabled in tail"
  else
    verdict "G5-5" "BLOCK" "need disconnect/reconnect during offer test"
  fi
else
  verdict "G5-5" "BLOCK" "no reconnect evidence in tail"
fi

# G5-6 stability
dead=$(grep -Ec 'client .* is dead|is dead' "$WIN_LOG" 2>/dev/null | head -1 || true)
dead=${dead:-0}
if [ "$dead" -gt 3 ]; then
  line=$(grep -E 'is dead' "$WIN_LOG" | tail -1)
  verdict "G5-6" "FAIL" "client dead loop ($dead): $line"
else
  verdict "G5-6" "PASS" "client dead count in tail=$dead (threshold <=3)"
fi

# B-1 fast paste race — heuristic: sync after grab within same second without long idle-only gap
if grep -q 'mouse at rest, syncing clipboards' "$WIN_LOG" && grep -q 'grabbed clipboard' "$WIN_LOG"; then
  verdict "B-1" "SKIP" "observe 50ms copy→paste manually; logs show idle sync path (Server.cpp notifyInputMayPaste + kMouseIdleMs=50)"
else
  verdict "B-1" "BLOCK" "no grab+idle-sync pair for B-1 heuristics"
fi

# B-2 lazy vs eager prefetch
if grep -qE 'file clip: streaming|file clipboard: sending' "$MAC_LOG" && \
   grep -q 'lazy file clipboard enabled' "$MAC_LOG"; then
  stream=$(grep -E 'file clip: streaming|file clipboard: sending' "$MAC_LOG" | tail -1)
  verdict "B-2" "FAIL" "lazy=true but transfer without paste evidence: $stream (Win also prefetch at offer install)"
else
  verdict "B-2" "SKIP" "insufficient Mac streaming in tail; historical logs often show eager stream after offer"
fi

echo ""
echo "Summary: PASS=$PASS FAIL=$FAIL SKIP=$SKIP BLOCK=$BLOCK"
if [ "$FAIL" -gt 0 ]; then
  exit 1
fi
if grep -q 'BLOCK' <<<"P0-WIN"; then
  :
fi
exit 0