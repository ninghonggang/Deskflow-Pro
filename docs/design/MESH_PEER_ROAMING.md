# Mesh 对端漫游（ShareMouse SM-FEA-003 对齐）

## 产品行为

- 组内任一节点 **DHCP / 换网段** 后，在 **同组密钥 + TLS 指纹** 前提下，对端应在 **≤90s** 内恢复双向 mesh（入站 `has connected` + 出站 `connected to server`）。
- **生产路径**：UDP 24801 **先广播**再定向 hint（避免 stale `lastPeerHost` 挡住 DHCP）；服务端启动即发 `DeskflowAnnounce` 且约 20s 周期；`lastPeerHost` TCP 不可达时不拨 stale IP，改跑发现后重写出站 ini。
- **禁止**依赖手改 ini 或关 `autoServerDiscovery`（mesh-outbound 仍显式 host，由 GUI 发现更新）。
- **本机过滤**：发现结果经 `QtLocalAddressProbe` / `isLocalPeerHost` 丢弃，避免对称 listen 误连自己。

## 实现落点

| 环节 | 模块 |
|------|------|
| 主动查询 | `MeshPeerRediscoveryUseCase::probePeerHostViaDiscovery` |
| 被动公告 | `ServerDiscovery` Responder → GUI `peerAnnounceReceived` |
| 持久化 | `applyPeerEndpoint` → `pairing/lastPeerHost`、`client/remoteHost` |
| 出站重拨 | `SymmetricMeshUseCase::startOutboundIfNeeded`（发现后重写 ini；断连时即使 IP 未变也重启） |
| 子进程发现 | mesh outbound `ClientApp`：`autoServerDiscovery` + `discoveryHints` |

## 验收（G2 子项）

双机 A/B：只改 B 的 IP，不碰 A 的配置；90s 内 A 日志出现 B 屏名 `has connected`，A UI 出站已连接。