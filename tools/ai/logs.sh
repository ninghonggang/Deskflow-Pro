#!/usr/bin/env bash
# Read Deskflow logs without manual quoting.
#
#   bash tools/ai/logs.sh                    # Windows core log, last 80 lines
#   bash tools/ai/logs.sh -n 200             # last 200 lines
#   bash tools/ai/logs.sh --errors           # Windows ERROR/WARN/fail/timeout lines, last 80
#   bash tools/ai/logs.sh --grep 'file clip' # filter Windows log by regex, last 80
#   bash tools/ai/logs.sh --deploy-out       # Windows deploy-final.out
#   bash tools/ai/logs.sh --mac              # Mac server core + GUI logs, last 80
#
# Env overrides: DESKFLOW_WIN_HOST, DESKFLOW_WIN_USER, DESKFLOW_WIN_PASS,
#                MAC_CORE_LOG (default ~/deskflow.log), MAC_GUI_LOG (/tmp/gui-launch.log)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# Always set DESKFLOW_WIN_HOST (eval can no-op if resolve script had nothing to export).
eval "$(bash "$ROOT/tools/ai/resolve-win-host.sh" 2>/dev/null)" || true
if [ -z "${DESKFLOW_WIN_HOST:-}" ]; then
  DESKFLOW_WIN_HOST="$(bash "$ROOT/tools/ai/resolve-win-host.sh" --print 2>/dev/null || echo 192.168.0.20)"
  export DESKFLOW_WIN_HOST
fi
WIN_HOST="${DESKFLOW_WIN_HOST}"
WIN_USER="${DESKFLOW_WIN_USER:-nhg}"
WIN_PASS="${DESKFLOW_WIN_PASS:-nhg211981}"
MAC_CORE_LOG="${MAC_CORE_LOG:-$HOME/deskflow.log}"
MAC_GUI_LOG="${MAC_GUI_LOG:-/tmp/gui-launch.log}"

MODE="win"
ERRORS=0
DEPLOY_OUT=0
PATTERN=""
N=80

while [ $# -gt 0 ]; do
  case "$1" in
    --mac) MODE="mac" ;;
    --errors) ERRORS=1 ;;
    --deploy-out) DEPLOY_OUT=1 ;;
    --grep) shift; [ $# -gt 0 ] || { echo "--grep needs a pattern" >&2; exit 2; }; PATTERN="$1" ;;
    -n|--tail) shift; [ $# -gt 0 ] || { echo "-n needs a number" >&2; exit 2; }; N="$1" ;;
    -h|--help) sed -n '2,16p' "$0"; exit 0 ;;
    *) echo "unknown arg: $1" >&2; exit 2 ;;
  esac
  shift
done

if [ "$MODE" = "mac" ]; then
  show() {
    local label="$1" file="$2"
    echo "=== $label ($file) ==="
    [ -f "$file" ] || { echo "(missing)"; return 0; }
    if [ -n "$PATTERN" ]; then
      grep -E -- "$PATTERN" "$file" | tail -n "$N" || true
    elif [ "$ERRORS" = 1 ]; then
      grep -Ei 'error|warn|fail|timeout|stall|exception' "$file" | tail -n "$N" || true
    else
      tail -n "$N" "$file"
    fi
  }
  show "Mac core" "$MAC_CORE_LOG"
  show "Mac GUI" "$MAC_GUI_LOG"
  exit 0
fi

command -v sshpass >/dev/null 2>&1 || { echo "sshpass missing" >&2; exit 1; }
export SSHPASS="$WIN_PASS"

# Live Win core log: default Settings path %USERPROFILE%\deskflow.log; fall back to newest candidate.
WIN_LOG_PS='
$ProgressPreference = "SilentlyContinue"
$home = [Environment]::GetFolderPath("UserProfile")
$candidates = @(
  (Join-Path $home "deskflow.log"),
  "C:\Users\nhg\deskflow.log",
  "C:\Users\nhg\core-interactive.log"
) | ForEach-Object { if (Test-Path $_) { Get-Item $_ } } | Sort-Object LastWriteTime -Descending
if (-not $candidates) { Write-Output "(no deskflow log found under $home)"; exit 0 }
$log = $candidates[0].FullName
Write-Output "=== Win core ($log) ==="
'

if [ "$DEPLOY_OUT" = 1 ]; then
  ps="\$ProgressPreference='SilentlyContinue'; Get-Content -Path 'C:\\Users\\nhg\\deploy-final.out' -Encoding UTF8"
elif [ -n "$PATTERN" ]; then
  pat=${PATTERN//\'/\'\'}
  ps="${WIN_LOG_PS}
Get-Content -Path \$log -Encoding UTF8 | Select-String -Pattern '$pat' | Select-Object -Last $N | ForEach-Object { \$_.Line }"
elif [ "$ERRORS" = 1 ]; then
  ps="${WIN_LOG_PS}
Get-Content -Path \$log -Encoding UTF8 | Select-String -Pattern 'ERROR|WARN|fail|timeout|stall|exception' | Select-Object -Last $N | ForEach-Object { \$_.Line }"
else
  ps="${WIN_LOG_PS}
Get-Content -Path \$log -Tail $N -Encoding UTF8"
fi

ENC="$(printf '%s' "$ps" | iconv -f UTF-8 -t UTF-16LE | base64 | tr -d '\n')"
sshpass -e ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR -o ConnectTimeout=10 \
  "$WIN_USER@$WIN_HOST" "powershell -NoProfile -NonInteractive -OutputFormat Text -EncodedCommand $ENC" 2>/dev/null