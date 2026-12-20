# 功能开发债队列（不含真机签收 / R1 测试）

> **维护**：完成一项即从本表删行或标 `done` 并写落点。  
> **索引**：`MESH_DEVELOPMENT_TRACKER.md` · `ARCH_STATUS.md`

**最后更新**：2026-12-20

---

## 执行顺序

_当前队列为空；新债项自上而下追加。_

---

## 本回合已完成（2026-12-20）

| ID | 摘要 |
|----|------|
| WP-1B | lazy 全链注入：`ClipboardLazyFileScope` 无 Orchestrator 回退；`Computer` + 平台 `lazyFileClipboardReadPolicy` |
| WP-4b-slot | `ServerClipboardSlotStore` 持有槽位实体；`ServerClipboardHost` 经 `asMutableView` 暴露 |
| WP-4b-1 | `onClipboardContentChanged` 迁入 Orchestrator |
| M3-INSW | mesh-outbound IPC + GUI 中继 + Server 本地无目标时 `meshRelayInputSwitchHint` |
| M4-panic-cfg | `Settings::Pairing::MeshPanic*` + `Server` 启动 `configure()` |
| D-04-linux | X11 `_NET_WM_STATE` 探测（无 X11 仍用桩） |
| D-11-disk | `Sink::open` 磁盘空间预检 + 64MiB 余量 |
| D-01-clip | outbound `sendClipboard` / grab 在 `EnableClipboard=false` 早退 |
| MB-CL-img | 已与 `defaultNonFileClipboardSync` 同路径（Image 委托 Text） |
| WP-4b-2 | `onPeerDisconnected` 迁入 Orchestrator |
| WP-6-doc | `MESH_PRODUCT_SPEC` §5.2.4 已实现补强 |

---

## 明确不在此队列

- R1 / D01 **verified**、部署签收  
- `translations`、`ShareMouse` `.dmg`、`.workbuddy-ai/`  
- 线协议变更、QML、24800 端口  