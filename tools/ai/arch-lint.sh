#!/usr/bin/env bash
# Deskflow-Pro architecture guardrails (WP-1+).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

fail=0
warn=0
MESH_INFRA_LEVEL="${ARCH_LINT_MESH_INFRA:-FAIL}"
ALLOWLIST="$ROOT/tools/ai/arch-lint.allowlist"

is_allowlisted() {
  local file="$1"
  [[ ! -f "$ALLOWLIST" ]] && return 1
  while IFS= read -r line || [[ -n "$line" ]]; do
    line="${line%%#*}"
    line="$(echo "$line" | sed 's/^[[:space:]]*//;s/[[:space:]]*$//')"
    [[ -z "$line" ]] && continue
    if [[ "$file" == *"$line"* ]] || [[ "$ROOT/$line" == "$file" ]] || [[ "$line" == "$file" ]]; then
      return 0
    fi
  done < "$ALLOWLIST"
  return 1
}

# 1) lazy file flag state — single definition in ClipboardOrchestrator.cpp only
ORCH_CPP='src/lib/deskflow/clipboard/ClipboardOrchestrator.cpp'

for needle in setLazyFileClipboardEnabled s_lazyFileClipboardEnabled; do
  hits=$(grep -rn "$needle" src/lib --include='*.cpp' --include='*.h' --include='*.mm' || true)
  if [[ -z "$hits" ]]; then
    continue
  fi
  bad=$(echo "$hits" | grep -v "^${ORCH_CPP}:" || true)
  if [[ -n "$bad" ]]; then
    echo "[FAIL] ${needle} outside ${ORCH_CPP}:"
    echo "$bad"
    fail=1
  fi
done

lazy_atom=$(grep -rn 'std::atomic<bool>.*[Ll]azy.*[Ff]ile' src/lib --include='*.cpp' --include='*.h' --include='*.mm' || true)
if [[ -n "$lazy_atom" ]]; then
  bad=$(echo "$lazy_atom" | grep -v "^${ORCH_CPP}:" || true)
  if [[ -n "$bad" ]]; then
    echo "[FAIL] lazy file std::atomic<bool> outside ${ORCH_CPP}:"
    echo "$bad"
    fail=1
  fi
fi

# 1b) lazy file effective flag: Orchestrator read only at policy sync boundaries
lazy_reader_hits=$(
  grep -rn 'ClipboardOrchestrator::lazyFileClipboardEnabled' src/lib --include='*.cpp' --include='*.h' || true
)
if [[ -n "$lazy_reader_hits" ]]; then
  allowed_lazy_reader='src/lib/deskflow/clipboard/ClipboardOrchestrator.cpp:src/lib/client/Client.cpp:src/lib/server/Server.cpp'
  bad_lazy_reader=()
  while IFS= read -r line; do
    [[ -z "$line" ]] && continue
    file="${line%%:*}"
    rel="${file#${ROOT}/}"
    case ":${allowed_lazy_reader}:" in
      *":${rel}:"*) ;;
      *) bad_lazy_reader+=("$line") ;;
    esac
  done <<< "$lazy_reader_hits"
  if [[ ${#bad_lazy_reader[@]} -gt 0 ]]; then
    echo "[FAIL] ClipboardOrchestrator::lazyFileClipboardEnabled outside policy sync sites:"
    printf '%s\n' "${bad_lazy_reader[@]}"
    fail=1
  fi
fi

# 2) mesh domain must not use app infrastructure (allowlist until WP-5)
pattern='QSettings|QNetworkInterface|common/Settings\.h|QFile|QDir|QStandardPaths'
mesh_hits=$(grep -rnE "$pattern" src/lib/deskflow/mesh --include='*.cpp' --include='*.h' || true)
unlisted=()
if [[ -n "$mesh_hits" ]]; then
  while IFS= read -r line; do
    [[ -z "$line" ]] && continue
    file="${line%%:*}"
    if is_allowlisted "$file"; then
      continue
    fi
    unlisted+=("$line")
  done <<< "$mesh_hits"
fi

if [[ ${#unlisted[@]} -gt 0 ]]; then
  msg="[${MESH_INFRA_LEVEL}] mesh domain infrastructure outside allowlist:"
  if [[ "$MESH_INFRA_LEVEL" == FAIL ]]; then
    echo "$msg"
    printf '%s\n' "${unlisted[@]}"
    fail=1
  else
    echo "$msg"
    printf '%s\n' "${unlisted[@]}"
    warn=1
  fi
fi

# 3) GUI thread must not call blocking QHostInfo::fromName (DNS/mDNS stalls beachball)
gui_fromname_hits=$(
  grep -rn 'QHostInfo::fromName' src/lib/gui --include='*.cpp' --include='*.h' --include='*.mm' || true
)
if [[ -n "$gui_fromname_hits" ]]; then
  echo "[FAIL] QHostInfo::fromName in src/lib/gui (use worker + common/adapters/MeshPeerDiscoveryDnsResolve):"
  echo "$gui_fromname_hits"
  fail=1
fi

if [[ $fail -ne 0 ]]; then
  exit 1
fi

if [[ $warn -ne 0 ]]; then
  echo "[arch-lint] completed with WARN (exit 0)"
fi

exit 0