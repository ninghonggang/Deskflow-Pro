# Mesh 对端漫游（ShareMouse SM-FEA-003 对齐）

## 产品行为

- 组内任一节点 **DHCP / 换网段** 后，在 **同组密钥 + TLS 指纹** 前提下，对端应在 **≤90s** 内恢复双向 mesh（入站 `has connected` + 出站 `connected to server`）。
- **优先级 1（反向拨号）**：入站 mesh 客户端 `has connected` 时，server 从 **TCP 对端地址** 经 IPC `meshPeerEndpoint` 更新 `lastPeerHost` 并立即重拉 mesh-outbound（对面连上来就知道往哪拨回去）。
- **优先级 2**：UDP `peerAnnounce` / 主动 24801 发现（DHCP 且尚无入站时：stale 时广播优先，否则 hint 优先再广播）。
- **兜底**：`lastPeerHost` 上 TCP :24800 不可达时不拨 stale IP，触发发现。
- **禁止**手改 ini；mesh-outbound 的 host 由 GUI 上述路径维护。
- **组密钥即信**：`pairing/groupKey` 非空且对称 mesh 已配置时，入/出站 TLS **仍加密**，但**不再**要求对端证书指纹预先写入 `trusted-clients`/`trusted-servers`（等同「两侧同一入网口令」）。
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