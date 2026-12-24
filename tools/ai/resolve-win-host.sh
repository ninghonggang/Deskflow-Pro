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
  # ROAM: stale env should not mask an active mesh TCP peer on another DHCP address.
  if ! nc -z -G 2 "$HOST" 24800 2>/dev/null; then
    AUTO=""
    AUTO="$(lsof -nP -iTCP:24800 -sTCP:ESTABLISHED 2>/dev/null \
      | sed -n 's/.*->\([0-9][0-9.]*\):24800.*/\1/p' \
      | grep -v '^127\.' | head -1 || true)"
    if [ -n "$AUTO" ] && [ "$AUTO" != "$HOST" ]; then
      HOST="$AUTO"
      SRC="lsof peer (env $DESKFLOW_WIN_HOST :24800 closed)"
    fi
  fi
else
  HOST=""
  SRC=""
  # Any deskflow 24800 session: inbound client or mesh-outbound dial to peer :24800.
  if [ -z "$HOST" ]; then
    HOST="$(lsof -nP -iTCP:24800 -sTCP:ESTABLISHED 2>/dev/null \
      | sed -n 's/.*->\([0-9][0-9.]*\):24800.*/\1/p' \
      | grep -v '^127\.' | head -1 || true)"
    [ -n "$HOST" ] && SRC="lsof :24800 ESTABLISHED peer"
  fi
  if [ -z "$HOST" ]; then
    PID="$(pgrep -f 'deskflow-core server' 2>/dev/null | head -1 || true)"
    if [ -n "$PID" ]; then
      HOST="$(lsof -nP -p "$PID" -a -iTCP 2>/dev/null \
        | sed -n 's/.*->\([0-9][0-9.]*\):[0-9]* (ESTABLISHED).*/\1/p' \
        | grep -v '^127\.' | head -1 || true)"
      [ -n "$HOST" ] && SRC="lsof server pid=$PID ESTABLISHED peer"
    fi
  fi
  if [ -z "$HOST" ]; then
    HOST="192.168.0.20"
    SRC="fallback default (set DESKFLOW_WIN_HOST or establish :24800 mesh)"
  fi
fi

if [ "$PRINT" = 1 ]; then
  printf '%s\n' "$HOST"
  exit 0
fi

printf 'export DESKFLOW_WIN_HOST=%q\n' "$HOST"
printf '# DESKFLOW_WIN_HOST source: %s\n' "$SRC" >&2