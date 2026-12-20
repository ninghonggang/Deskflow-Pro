#!/usr/bin/env bash
# Code-level verification (no physical mesh test). Runs unit tests + static wiring checks.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

echo "== mesh-code-verify: unit tests + arch-lint =="
bash "$ROOT/tools/ai/pro-test.sh"

echo "== mesh-code-verify: wiring greps =="
rg -q 'recvInputSwitchHint' "$ROOT/src/lib/server/ClientProxy1_0.cpp"
rg -q 'handleClientInputSwitchHint' "$ROOT/src/lib/server/Server.cpp"
rg -q 'consumeServerSideExtensions' "$ROOT/src/lib/server/ClientProxyUnknown.cpp"
rg -q 'defaultTlsPeerAuthenticator' "$ROOT/src/lib/net/SecureSocket.cpp"
rg -q 'defaultLayoutCompiler' "$ROOT/src/lib/gui/usecases/LayoutSyncUseCase.cpp" || rg -q 'defaultLayoutCompiler' "$ROOT/src/lib/gui/layout/ServerConfigLayoutCompiler.cpp"
rg -q 'defaultNonFileClipboardSync' "$ROOT/src/lib/server/Server.cpp"
rg -q 'defaultDiscoveryClientTransport' "$ROOT/src/lib/deskflow/discovery/UdpDiscoveryTransport.cpp"
rg -q 'tryConsumeLocalKey' "$ROOT/src/lib/server/Server.cpp"
rg -q 'discoveryProofToken' "$ROOT/src/lib/deskflow/ServerDiscovery.cpp"
rg -q 'kMsgDHostState' "$ROOT/src/lib/deskflow/ProtocolTypes.cpp"
rg -q 'onClipboardGrabbed' "$ROOT/src/lib/deskflow/clipboard/ClipboardOrchestratorGrab.cpp"
rg -q 'sendInputSwitchHint' "$ROOT/src/lib/client/ServerProxy.cpp"
rg -q 'onClipboardContentChanged' "$ROOT/src/lib/deskflow/clipboard/ClipboardOrchestratorContentChanged.cpp"
rg -q 'MeshOutboundIpcServer' "$ROOT/src/lib/deskflow/ipc/MeshOutboundIpcServer.cpp"
rg -q 'meshRelayInputSwitchHint' "$ROOT/src/lib/server/Server.cpp"

echo "mesh-code-verify: OK"