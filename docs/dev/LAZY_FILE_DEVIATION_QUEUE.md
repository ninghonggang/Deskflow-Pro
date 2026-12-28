# 文件 lazy 传输 · 设计与实现偏差队列

真源：`docs/dev/clipboard_lazy_transfer.md` §0–§3。

| 序 | 状态 | 项 | 说明 |
|---|------|-----|------|
| 1 | **done** | Win COFR 安装即 CFET | `fileClipSetPromise` 不得 `startFilePromisePrefetch`；仅在 `WM_RENDERFORMAT` + 粘贴手势时预取（2026-12-28）。 |
| 2 | open | P0-WIN 真机 | Win 日志需出现 `file promise: rendered … SetClipboardData=`（粘贴后）；G5-4 依赖。 |
| 3 | open | B-1 50ms 粘贴 | `notifyInputMayPaste` 取消 idle 后可能漏同步；见 G5 文档 B-1。 |
| 4 | open | TLS 大文件流 | 跨屏 eager 修后若粘贴仍 `tls error`，查 `SecureSocket` 写失败 / 分块背压。 |
| 5 | open | 三路隔离回归 | `ARCH_REVIEW_2026-12-24` Phase 1；file offer 不得 skip 文本/图片 lane（已拆 lane，需 G5 故障隔离专项）。 |
| 6 | watch | mesh-outbound file relay | `meshPasteFetch` 仅应在 Mac ⌘V / Win 粘贴路径调用；offer relay 不得拉字节。 |
| 7 | watch | 非 lazy 对端回退 | `peerSupportsLazyFile` 为 false 时仍 eager `marshall` 全剪贴板（遗留协议，文档允许）。 |

更新：修完一项把状态改为 done，并写一行验收日志关键字。