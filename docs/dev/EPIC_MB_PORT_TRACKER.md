# Epic MB 端口抽取跟踪

真源对照：`PRO_TARGET_ARCHITECTURE.md` · `ARCH_STATUS.md`  
**约定**：每项独立 commit；`done` = 已接线 + 主调用点迁出。

## 已完成（`main` ≥ `de8bca7`）

| ID | 说明 | Commit 区间 |
|----|------|-------------|
| — | 基线：`IPeerEndpointStore` / `IMeshRuntimeQuery` / `IMeshOutboundLauncher` / `IMeshGroupConfigSource` | `c4e1322` |
| D-1 | `DiscoveryLocateOptions` + `IDiscoveryClientTransport` 定向 hint | `79664c7` |
| D-4 | `LastPeer*` 读写收口 Store（GUI/core/mesh source） | `5c85ccb` |
| M-4 | `MeshInboundPeerConnectService`（入站 ROAM） | `4301549` |
| C-4 | `IMeshOutboundSettingsWriter` + `IPeerReachabilityPort` | `c1f4acd`+`50601fe` |
| M-1 | 调用方 `meshRuntimeQuery()` 替代散落 `MeshRuntimeAccess::` | `fcd7d60`+fixes |
| D-6 | `IDiscoveryPolicy` | `c4d4f1b` |
| D-3 | `IGroupMembershipValidator` + `ServerDiscovery` 接线 | `c4d4f1b` |
| D-2 | `ServerApp` → `IDiscoveryServerResponder` | `de8bca7` |

## 待办（按实施顺序）

### 组网 / 连接（优先）

- [ ] M-2：`loadSnapshot` 屏名推断迁 pairing/layout 端口
- [ ] M-3：`IMeshStrategySelector`（`connectionStrategyId`）
- [ ] M-4+：`Server` mesh IPC（INSW/HSTA/DLRV）→ `MeshWireFacade`
- [ ] M-7：`MeshOutboundInstanceLock` 与 `IMeshOutboundLauncher` 同域
- [ ] C-5：`IConnectionIpcPort`（meshPeerEndpoint / connectionState）
- [ ] C-3：`IPeerTrustPort`（自动信任指纹）
- [ ] C-1：`IConnectionSessionFactory`
- [ ] C-2：`IPeerHandshake` 扫尾 `ClientProxy*`

### 输入 / 剪贴板

- [ ] I-1 / I-2：`InputOwnershipService` + `SwitchPolicy` 注入 Server
- [ ] CL-4 … CL-9：剪贴板 Phase 1 封口（见 `ARCH_RECTIFY`）

### GUI / 布局

- [ ] L-6：`ProConnectionPanelUseCase` 查询端口化
- [ ] G-5：`MainWindow` 瘦身
- [ ] G-2：`ICoreProcessLauncherPort`

### 横切

- [ ] X-1：`arch-lint` 禁止 GUI/UseCase 直写 `Settings::Pairing::LastPeer*`
- [ ] X-2：各域 Fake 适配器单测模板
- [ ] X-3：`ARCH_STATUS` 清零 `partial`/`to-be`