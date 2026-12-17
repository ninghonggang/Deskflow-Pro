#!/usr/bin/env bash
# Resolve Windows client SSH host from active deskflow-core TCP (DHCP-safe).
# See also ../../../CLIENTS.md (repo parent 001-Deskflow).
#
# Usage:
#   eval "$(bash tools/ai/resolve-win-host.sh)"   # sets DESKFLOW_WIN_HOST if unset
#   bash tools/ai/resolve-win-host.sh --print
set -euo pipefail

PRINT=0
[ "${1:-}" = "--print" ] && PRINT=1

if [ -n "${DESKFLOW_WIN_HOST:-}" ]; then
  HOST="$DESKFLOW_WIN_HOST"
  SRC="env DESKFLOW_WIN_HOST"
else
  HOST=""
  PID="$(pgrep -f 'deskflow-core server' 2>/dev/null | head -1 || true)"
  if [ -n "$PID" ]; then
    HOST="$(lsof -nP -p "$PID" -a -iTCP 2>/dev/null \
      | sed -n 's/.*->\([0-9][0-9.]*\):[0-9]* (ESTABLISHED).*/\1/p' \
      | head -1)"
    [ -n "$HOST" ] && SRC="lsof pid=$PID ESTABLISHED peer"
  fi
  if [ -z "$HOST" ]; then
    HOST="192.168.0.51"
    SRC="fallback default (no DESKFLOW_WIN_HOST, no live deskflow peer)"
  fi
fi

if [ "$PRINT" = 1 ]; then
  printf '%s\n' "$HOST"
  exit 0
fi

printf 'export DESKFLOW_WIN_HOST=%q\n' "$HOST"
printf '# DESKFLOW_WIN_HOST source: %s\n' "$SRC" >&2