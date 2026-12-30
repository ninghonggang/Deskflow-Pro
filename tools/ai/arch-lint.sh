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

# 1) lazy file: no process-wide atomic / static sync helpers
for needle in s_lazyFileClipboardEnabled setLazyFileClipboardEnabled syncClientLazyFileClipboard; do
  hits=$(grep -rn "$needle" src/lib --include='*.cpp' --include='*.h' --include='*.mm' || true)
  if [[ -n "$hits" ]]; then
    echo "[FAIL] removed lazy file global API still referenced (${needle}):"
    echo "$hits"
    fail=1
  fi
done

lazy_atom=$(grep -rn 'std::atomic<bool>.*[Ll]azy.*[Ff]ile' src/lib --include='*.cpp' --include='*.h' --include='*.mm' || true)
if [[ -n "$lazy_atom" ]]; then
  echo "[FAIL] lazy file std::atomic<bool> in src/lib:"
  echo "$lazy_atom"
  fail=1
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

# 4) Phase 1 — three-way clipboard isolation (ARCH_RECTIFY §3.4 + ARCH_REVIEW §2.3)
if grep -qE 'using[[:space:]]+IClipboardImageSync[[:space:]]*=[[:space:]]*INonFileClipboardSync' \
  src/lib/deskflow/clipboard/IClipboardImageSync.h 2>/dev/null; then
  echo "[FAIL] IClipboardImageSync must not alias INonFileClipboardSync"
  fail=1
fi

if grep -qn 'defaultNonFileClipboardSync' src/lib/deskflow/clipboard/BarrierClipboardImageSync.cpp; then
  echo "[FAIL] BarrierClipboardImageSync must not delegate to defaultNonFileClipboardSync"
  fail=1
fi

if awk '/void Server::syncTextClipboardLanes\(\)/,/^}/' src/lib/server/ServerClipboardLaneSync.cpp | grep -q 'syncClipboardFileOffer'; then
  echo "[FAIL] text lane sync must not call syncClipboardFileOffer"
  fail=1
fi
if awk '/void Server::syncImageClipboardLanes\(\)/,/^}/' src/lib/server/ServerClipboardLaneSync.cpp | grep -q 'syncClipboardFileOffer'; then
  echo "[FAIL] image lane sync must not call syncClipboardFileOffer"
  fail=1
fi
if awk '/void Server::syncClipboards\(\)/,/^}/' src/lib/server/ServerClipboardLaneSync.cpp \
  | grep -qE 'pushToActive|syncClipboardFileOffer'; then
  echo "[FAIL] Server::syncClipboards must delegate to per-lane sync methods only"
  fail=1
fi
if awk '/void ClipboardSender::sendRemaining/,/^}/' src/lib/deskflow/ClipboardSender.cpp | grep -qE 'while\s*\('; then
  echo "[FAIL] ClipboardSender::sendRemaining must not busy-wait drain"
  fail=1
fi

orch_wait=$(
  grep -rnE 'wait_for|sleep_for|pumpOnce|condition_variable' \
    src/lib/deskflow/clipboard/ClipboardOrchestrator*.cpp \
    src/lib/deskflow/clipboard/IClipboardFilePort.h \
    src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp \
    src/lib/client/ServerProxy1_9.cpp 2>/dev/null || true
)
if grep -rq 'kOfferEchoIgnoreWindow' src/lib/deskflow/clipboard/ClipboardOrchestratorGrab.cpp 2>/dev/null; then
  echo "[FAIL] ClipboardOrchestratorGrab must not use kOfferEchoIgnoreWindow (use ClipboardOwnership)"
  fail=1
fi
if grep -rqE 'fileOfferSentAt(Set)?|m_offerSentAt' src/lib 2>/dev/null; then
  echo "[FAIL] fileOfferSentAt timestamp fields removed (Phase 1.2 ownership state machine)"
  grep -rnE 'fileOfferSentAt(Set)?|m_offerSentAt' src/lib || true
  fail=1
fi

if [[ -n "$orch_wait" ]]; then
  echo "[FAIL] Phase 1.1: sync wait patterns in orchestrator/file port (use fetchAsync only):"
  echo "$orch_wait"
  fail=1
fi

host_virt=$(grep -cE '^\s*virtual\s' src/lib/deskflow/clipboard/IClipboardHost.h 2>/dev/null || true)
host_virt=${host_virt:-0}
if [[ "$host_virt" -gt 2 ]]; then
  echo "[FAIL] IClipboardHost must be a thin composite (≤2 virtual methods); found ${host_virt}"
  fail=1
fi
for role_header in \
  IClipboardSlotStore.h IClipboardPolicyView.h IClipboardPeerView.h IClipboardUiPort.h \
  IPrimaryClipboardPort.h IPeerClipboardTransport.h IPrimaryTransferPort.h; do
  role_path="src/lib/deskflow/clipboard/${role_header}"
  role_virt=$(grep -cE '^\s*virtual\s' "$role_path" 2>/dev/null | head -1 || true)
  role_virt=${role_virt:-0}
  if [[ "$role_virt" -gt 40 ]]; then
    echo "[FAIL] ${role_header} has ${role_virt} virtual methods (>40)"
    fail=1
  fi
done

if grep -qE 'virtual bool fileClipboardPromiseActive\(\)' src/lib/deskflow/IPlatformComputer.h 2>/dev/null; then
  echo "[FAIL] IPlatformComputer must not declare fileClipboardPromiseActive (use IClipboardFilePort::promiseActive)"
  fail=1
fi
if ! grep -qE 'virtual bool promiseActive\(\) const = 0' src/lib/deskflow/clipboard/IClipboardFilePort.h 2>/dev/null; then
  echo "[FAIL] IClipboardFilePort::promiseActive must be pure virtual"
  fail=1
fi

if grep -q 'm_primaryReceiver' src/lib/server/Server.h src/lib/server/Server.cpp 2>/dev/null; then
  echo "[FAIL] primary file receive state must live in ClipboardPrimaryTransfer, not Server"
  fail=1
fi

sched_idle_hits=$(grep -rn 'scheduleSyncWhenMouseIdle' src/lib --include='*.cpp' --include='*.h' 2>/dev/null || true)
if [[ -n "$sched_idle_hits" ]]; then
  echo "[FAIL] scheduleSyncWhenMouseIdle removed (use syncClipboardsToActive + NeedsResolution):"
  echo "$sched_idle_hits"
  fail=1
fi

if grep -qE 'std::thread|\.detach\(\)' src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp 2>/dev/null; then
  echo "[FAIL] FilePromiseSyncFetchAdapter must not spawn detached threads"
  fail=1
fi
if grep -qE 'for \(;;\)|sleep_for' src/lib/client/ServerProxy1_9.cpp 2>/dev/null; then
  echo "[FAIL] ServerProxy1_9 must not use blocking poll loops (for(;;)/sleep_for)"
  fail=1
fi

if ! grep -q 'ServerTextClipboardLane' src/lib/deskflow/clipboard/ServerClipboardLanes.h 2>/dev/null; then
  echo "[FAIL] ServerClipboardLanes.h must declare physical text/image/file lane types"
  fail=1
fi
if ! grep -q 'm_barrier' src/lib/deskflow/clipboard/ServerClipboardLanes.h 2>/dev/null; then
  echo "[FAIL] ServerClipboardSlotEntity must separate barrier cache from eager/file lanes"
  fail=1
fi

core_mesh_ini=$(
  grep -rn 'mesh-outbound-client\.ini' src/lib/client src/lib/server src/lib/deskflow 2>/dev/null || true
)
if [[ -n "$core_mesh_ini" ]]; then
  echo "[FAIL] core must not discriminate mesh role via mesh-outbound-client.ini filename:"
  echo "$core_mesh_ini"
  fail=1
fi
if grep -rq 'isMeshOutboundSettingsFile' src/lib 2>/dev/null; then
  echo "[FAIL] isMeshOutboundSettingsFile removed (use Settings::Core::MeshOutboundSession)"
  fail=1
fi

if grep -qE 'Settings::value\(' src/lib/server/Server.cpp 2>/dev/null; then
  echo "[FAIL] Server.cpp must not call Settings::value (inject ServerBootstrapOptions)"
  fail=1
fi
if grep -qE 'static const .*SwitchConditionRegistry' src/lib/server/Server.cpp 2>/dev/null; then
  echo "[FAIL] Server.cpp must inject SwitchPolicy instead of static SwitchConditionRegistry"
  fail=1
fi

server_policy_hits=$(
  grep -nE 'primaryMotionAction|CornerSwitchCondition|mesh D-01b' src/lib/server/Server.cpp 2>/dev/null || true
)
if [[ -n "$server_policy_hits" ]]; then
  echo "[FAIL] Server.cpp must use InputOwnershipService/SwitchPolicy (no primaryMotionAction, CornerSwitchCondition, or mesh D-01b literals):"
  echo "$server_policy_hits"
  fail=1
fi

lane_seq_reads=$(
  grep -rn 'm_text\.m_seqNum\|m_image\.m_seqNum\|m_file\.m_seqNum' src/lib/server src/lib/deskflow/clipboard \
    --include='*.cpp' 2>/dev/null | grep -vE 'ServerClipboardLanes|ClipboardLaneSlotUpdate|ServerClipboardHost|ServerClipboardSlotStore|\.h:' || true
)
if [[ -z "$lane_seq_reads" ]]; then
  echo "[FAIL] per-lane seq must be read in production sync paths (not only declared/bumped)"
  fail=1
fi

if grep -qE 'syncFetch\(|FilePromiseSyncFetchAdapter.*syncFetch' src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp 2>/dev/null; then
  echo "[FAIL] FilePromiseSyncFetchAdapter must not call blocking syncFetch"
  fail=1
fi

if awk '/void MSWindowsComputer::onRenderFormat/,/^}/' src/lib/platform/MSWindowsComputer.cpp 2>/dev/null \
  | grep -qE 'getEvent|dispatchEvent|EventTypes::System'; then
  echo "[FAIL] MSWindowsComputer::onRenderFormat must not pump/dispatch the event queue or drop System events"
  fail=1
fi

if awk '/void MSWindowsComputer::onFilePromiseStagingReady/,/^}/' src/lib/platform/MSWindowsComputer.cpp 2>/dev/null \
  | grep -qE 'SetClipboardData'; then
  echo "[FAIL] onFilePromiseStagingReady must not call SetClipboardData (staging only; render inside WM_RENDERFORMAT)"
  fail=1
fi

win_cpp='src/lib/platform/MSWindowsComputer.cpp'
if awk '/bool MSWindowsComputer::fileClipSetPromise/,/^}/' "$win_cpp" 2>/dev/null \
  | grep -q 'startFilePromisePrefetch'; then
  echo "[FAIL] fileClipSetPromise must not prefetch on COFR install (lazy §3 step ②); use WM_RENDERFORMAT + paste gesture"
  fail=1
fi

if grep -q 'completeRenderFormat' "$win_cpp" 2>/dev/null; then
  if awk '/void MSWindowsComputer::completeRenderFormat/,/^}/' "$win_cpp" 2>/dev/null \
    | grep -qE 'SetClipboardData'; then
    echo "[FAIL] completeRenderFormat must not SetClipboardData without WM_RENDERFORMAT/OpenClipboard contract"
    fail=1
  fi
fi

# arch-lint self-test: rules must match known violations
if ! printf '%s\n' 'void MSWindowsComputer::onRenderFormat(UINT f) { getEvent(); }' \
  | grep -qE 'getEvent|dispatchEvent|EventTypes::System'; then
  echo "[FAIL] arch-lint self-test: onRenderFormat pump rule did not match synthetic violation"
  fail=1
fi
if ! printf '%s\n' 'void MSWindowsComputer::onFilePromiseStagingReady(LPARAM l) { SetClipboardData(CF_HDROP, h); }' \
  | grep -qE 'SetClipboardData'; then
  echo "[FAIL] arch-lint self-test: staging SetClipboardData rule did not match synthetic violation"
  fail=1
fi

# P2: Win hook/window thread must not block on clipboard OS calls or reader join
win_cpp='src/lib/platform/MSWindowsComputer.cpp'
for fn in onClipboardRead setClipboard startClipboardRead fileClipSetPromise fileClipClearPromise; do
  if awk "/^(bool |void )?MSWindowsComputer::${fn}/,/^}/" "$win_cpp" 2>/dev/null | grep -qE '\.join\(\)|sleep_for'; then
    echo "[FAIL] MSWindowsComputer::${fn} must not join() or sleep_for on the window thread"
    fail=1
  fi
done
if awk '/bool MSWindowsComputer::setClipboard/,/^}/' "$win_cpp" 2>/dev/null | grep -qE 'OpenClipboard|EmptyClipboard'; then
  echo "[FAIL] MSWindowsComputer::setClipboard must not call OpenClipboard/EmptyClipboard on window thread"
  fail=1
fi
if awk '/void MSWindowsComputer::startClipboardRead/,/^}/' "$win_cpp" 2>/dev/null | grep -qE 'std::thread'; then
  echo "[FAIL] MSWindowsComputer::startClipboardRead must use clipboard worker, not std::thread"
  fail=1
fi
if grep -nE 'GetAsyncKeyState\s*\(' "$win_cpp" 2>/dev/null | grep -qvE '//|/\*'; then
  echo "[FAIL] MSWindowsComputer must not poll paste via GetAsyncKeyState"
  fail=1
fi

if awk '/void Server::notifyInputMayPaste/,/^}/' src/lib/server/Server.cpp 2>/dev/null | grep -qE '\bsyncClipboards\s*\('; then
  echo "[FAIL] Server::notifyInputMayPaste must not call syncClipboards()"
  fail=1
fi
if ! awk '/void Server::notifyInputMayPaste/,/^}/' src/lib/server/Server.cpp 2>/dev/null \
  | grep -q 'clipboardIdleSyncShouldRescheduleAfterPasteNotify'; then
  echo "[FAIL] Server::notifyInputMayPaste must reschedule idle sync via clipboardIdleSyncShouldRescheduleAfterPasteNotify"
  fail=1
fi
if awk '/bool MSWindowsComputer::getClipboard/,/^}/' "$win_cpp" 2>/dev/null | grep -qE 'MSWindowsClipboard|OpenClipboard'; then
  echo "[FAIL] MSWindowsComputer::getClipboard must not OpenClipboard on the event thread"
  fail=1
fi
if awk '/bool MSWindowsComputer::fileClipGetPaths/,/^}/' "$win_cpp" 2>/dev/null | grep -qE 'MSWindowsClipboard|OpenClipboard'; then
  echo "[FAIL] MSWindowsComputer::fileClipGetPaths must not OpenClipboard on the event thread"
  fail=1
fi
if grep -qE '!localPhysical|localPhysical\s*[=!]' src/lib/server/Server.cpp 2>/dev/null; then
  echo "[FAIL] Server.cpp must use InputOrigin, not bare localPhysical"
  fail=1
fi

if ! printf '%s\n' 'void MSWindowsComputer::onClipboardRead() { m_clipboardReader.join(); }' | grep -qE '\.join\(\)'; then
  echo "[FAIL] arch-lint self-test: onClipboardRead join rule did not match synthetic violation"
  fail=1
fi
# MB-X1: mesh peer binding must go through IPeerEndpointStore (not GUI Settings)
gui_peer_binding=$(
  grep -rnE 'Settings::Pairing::(LastPeerHost|LastPeerScreenName|LastPeerStableId)' \
    src/lib/gui --include='*.cpp' --include='*.h' 2>/dev/null || true
)
if [[ -n "$gui_peer_binding" ]]; then
  echo "[FAIL] GUI must use peerEndpointStore/Service instead of Settings::Pairing::LastPeer*:"
  echo "$gui_peer_binding"
  fail=1
fi

if ! printf '%s\n' 'void Server::notifyInputMayPaste() { syncClipboards(); }' | grep -qE '\bsyncClipboards\s*\('; then
  echo "[FAIL] arch-lint self-test: notifyInputMayPaste sync rule did not match synthetic violation"
  fail=1
fi

staging_viol_fixture="$ROOT/tools/ai/arch-lint-fixtures/mswindows-staging-setclipboard-violation.cpp"
if [ -f "$staging_viol_fixture" ]; then
  if ! awk '/void MSWindowsComputer::onFilePromiseStagingReady/,/^}/' "$staging_viol_fixture" 2>/dev/null \
    | grep -qE 'SetClipboardData'; then
    echo "[FAIL] arch-lint fixture must trip onFilePromiseStagingReady SetClipboardData rule"
    fail=1
  fi
fi

if [[ $fail -ne 0 ]]; then
  exit 1
fi

if [[ $warn -ne 0 ]]; then
  echo "[arch-lint] completed with WARN (exit 0)"
fi

exit 0