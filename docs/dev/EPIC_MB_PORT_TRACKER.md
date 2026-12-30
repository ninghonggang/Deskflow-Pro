# Epic MB 端口抽取跟踪

真源对照：`PRO_TARGET_ARCHITECTURE.md` · `ARCH_STATUS.md`  
**约定**：每项独立 commit；`done` = 已接线 + 主调用点迁出。

## 已完成（`main` ≥ `45510af`）

| ID | 说明 |
|----|------|
| I-1 | `IInputOwnershipPort` + Server 注入 |
| I-2 | `ISwitchPolicyProvider` → `SwitchPolicy` |
| CL-5 | `TransferPolicy::decide` |
| CL-6 | 剪贴板 UI IPC → `IGuiCoreIpcPort` |
| CL-4 | `IClipboardAsyncFileFetchPort` |
| CL-7 | `IFileTransferUI` |
| CL-8 | `IFileClipSessionFactory` |
| CL-9 | `IClipboardHost` 瘦组合（arch-lint 已有） |
| C-1 | `IConnectionSessionFactory` |
| C-2 | `IPeerHandshake` / `defaultPeerHandshake()` |
| L-6 | `ProConnectionPanelQuery` |
| G-2 | `ICoreProcessLauncherPort` |
| G-5 | `MainWindow` 连接面板数据迁出 Query UseCase |
| X-2 | `ClipboardAsyncFileFetchPortTests`（Fake 模板） |
| M-4+ | `IMeshHostStateWirePort` / `IMeshInboundClientWirePort` / `IMeshLayoutRevisionWirePort` / `IMeshInputSwitchRelayPort` |
| G-3 | `INetworkMonitorPort` |

## 已完成（第二波）

| ID | 说明 |
|----|------|
| M-2 | `ILayoutPeerInference` |
| M-3 | `IMeshConnectionStrategySelector` |
| C-5 | `IGuiCoreIpcPort` |
| C-3 | `IPeerTlsTrustPort` |
| M-7 | `IMeshOutboundInstanceLock` |
| X-1 | arch-lint GUI `LastPeer*` 禁令 |

## 已完成（第一波）

| ID | 说明 | Commit 区间 |
|----|------|-------------|
| — | 基线端口 | `c4e1322` |
| D-1 … D-2 | 发现/组验证 | `79664c7`…`de8bca7` |
| M-4 / C-4 / M-1 | mesh/出站 | `4301549`…`fcd7d60` |

## 待办

- [x] M-4+：HSTA/DLRV/LPUL/LOFR/INSW GUI  relay 端口化（见 `IMesh*WirePort`）
- [x] G-3：`INetworkMonitorPort`（启停/地址查询经端口）
- [ ] X-3：Phase 1 剪贴板 **G5 真机签字**（产品闸门，非代码 partial 清零）