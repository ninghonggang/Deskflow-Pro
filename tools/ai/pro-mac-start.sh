#!/usr/bin/env bash
# Start Deskflow-Pro Mac server (does not use Deskflow-TIS).
set -euo pipefail
export DESKFLOW_MAC_APP="${DESKFLOW_MAC_APP:-/Applications/Deskflow-Pro.app}"
exec bash "$(dirname "$0")/mac-start.sh" "$@"