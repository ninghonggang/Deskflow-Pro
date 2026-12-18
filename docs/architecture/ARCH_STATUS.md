# Deskflow-Pro 架构实现状态（as-built 真源）

> 与 `PRO_TARGET_ARCHITECTURE.md`（to-be）对照使用。Agent 动手前更新本表；WP 完成后迁移状态并削减豁免行。  
> 审查来源：`ARCH_REVIEW_2026-12-18.md` · 执行单：`docs/dev/CURSOR_HANDOVER_ARCH_FIX.md`

**状态词**：`as-built` 已接线可用 · `partial` 骨架/双路径 · `dead` 零引用待删 · `to-be` 仅设计

---

## 1. 剪贴板端口与策略

| 类型/接口 | 位置 | 状态 | 调用点 / 备注 | WP |
|-----------|------|------|---------------|-----|
| `IClipboardFilePort` | `deskflow/clipboard/` | as-built | `Computer::m_fileClipPort` | — |
| `SafeClipboardFilePort` | `deskflow/clipboard/` | partial | 包装已有；异常边界 WP-3 | WP-3 |
| `PlatformClipboardModuleRegistry` | `deskflow/clipboard/` | partial | 工厂可能桥回 `IPlatformComputer` | WP-2 |
| `PlatformComputerFilePort` | `deskflow/clipboard/` | partial | 过渡桥；WP-2 目标删除或单用途 | WP-2 |
| `ClipboardOrchestrator` | `deskflow/clipboard/` | partial | `syncLazyFileClipboard`；非唯一 Server 入口 | WP-4 |
| `CapabilityRegistry` / `TransferPolicy` | `deskflow/clipboard/` | partial | 无 `decide(ClipboardPayload)` | to-be |
| `IFileClipTransport` | — | removed (WP-1) | 需时按 to-be 重设计 | — |
| `INonFileClipboardSync` | — | removed (WP-1) | 语义在 `IClipboard` + Proxy | — |
| `IClipboardImageSync` | — | removed (WP-1) | 同上 | — |
| `FileClipSession` / `FileDescriptor` | — | to-be | 现状 `fileclip::Receiver/Sender/Manifest` | — |
| `IFileTransferUI` | — | to-be | 现状 progress dialog 在基础设施 | — |
| `LazyFileTransport` / `EagerFileTransport` | — | to-be | 现状 Proxy + `fileclip` | — |

---

## 2. 全局 lazy 文件开关（WP-1 已收口）

| 符号 | 位置 | 状态 |
|------|------|------|
| 写 | `ClipboardOrchestrator.cpp`（`setLazyFileClipboardEnabled` 内部） | **唯一写点** |
| 读 | `ClipboardOrchestrator::lazyFileClipboardEnabled()` | `IClipboard.cpp`、平台 clipboard、`*Computer`、单测 |

`fileclip::setLazyFileClipboard` / `lazyFileClipboard` 已从 `FileClipboard.*` 移除。长期目标：参数注入（方案 B）。

---

## 3. Connection / Layout / Input / Mesh

| 类型/接口 | 位置 | 状态 | 备注 | WP |
|-----------|------|------|------|-----|
| `IMeshConnectionStrategy` | `mesh/` | as-built | | — |
| `MeshPlanService` | `mesh/` | partial | `isMeshGroupConfigured` 写 Settings 副作用 | WP-5 |
| `MeshOrchestrator` | `mesh/` | partial | 缓存；迁出 Settings 前先 `invalidate` 审计 | WP-5 |
| `SettingsLayoutStore` | `gui/` / mesh | as-built | `ILayoutStore` 适配器；WP-5 allowlist | WP-5 |
| `MeshLayoutSyncApply` | `mesh/` | as-built | 逻辑冻结；仅迁基础设施调用 | WP-5 |
| `SwitchCondition` | `mesh/input/` | partial | 改名 `CornerJumpZoneCondition` → WP-5b | — |
| `IPeerHandshake` | `connection/` | partial | Epic MB-C1 | MB |
| `IDiscoveryTransport` | — | to-be | | MB-D1 |
| `IHostStateProvider` | mesh | partial | 仅 `NullHostStateProvider` | M4 |
| `IPanicKeyHandler` | mesh | partial | 仅 `NullPanicKeyHandler` | M4 |
| `kMsgCInputSwitchHint` | `ProtocolTypes` | partial | 常量登记；无线网 handler | M3 |

---

## 4. Server / GUI 豁免（临时）

| 项 | 位置 | 原因 | 移除 WP |
|----|------|------|---------|
| `Server.cpp` 平台宏 / 剪贴板分支 | `server/Server.cpp` | 待 Orchestrator 扩权 | WP-4 |
| `Client.cpp` lazy 写 | `client/Client.cpp` | 见 §2 | WP-1 |

`tools/ai/arch-lint.allowlist`（WP-1 创建）：精确路径 + 原因；WP-5 结束 mesh 领域条数为 0。

---

## 5. 变更日志

| 日期 | 变更 |
|------|------|
| 2026-12-18 | 初版（WP-0）；登记 dead 接口与 lazy 豁免表 |
| 2026-12-18 | WP-1：删三个死端口；lazy 原子迁入 `ClipboardOrchestrator`；`arch-lint.sh` |