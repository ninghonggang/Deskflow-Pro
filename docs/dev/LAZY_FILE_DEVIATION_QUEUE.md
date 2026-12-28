# 文件 lazy 传输 · 设计与实现偏差队列

真源：`docs/dev/clipboard_lazy_transfer.md` §0–§3。

| 序 | 状态 | 项 | 说明 |
|---|------|-----|------|
| 1 | **done** | Win COFR 安装即 CFET | `fileClipSetPromise` 不得 `startFilePromisePrefetch`；仅在 `WM_RENDERFORMAT` + 粘贴手势时预取（2026-12-28）。 |
| 2 | verify | P0-WIN 真机 | 代码：staging 完成后若粘贴手势仍在则重入 `onRenderFormat`；日志关键字 `rendered … SetClipboardData=`。 |
| 3 | **done** | B-1 50ms 粘贴 | `notifyInputMayPaste` 取消 idle 后对 active 立即 `syncClipboards()`（2026-12-28）。 |
| 4 | **done** | TLS 大文件流 | `fileclip::Sender` 每块等待 `StreamOutputFlushed` 再泵下一块，避免 SSL 输出积压（2026-12-28）。 |
| 5 | verify | 三路隔离回归 | 实现已拆 `syncText/Image/FileOffer` lane（`ServerClipboardLaneSync.cpp`）；单测 `ClipboardThreeWayIsolationTests`；G5 故障注入留真机专项。 |
| 6 | **done** | mesh-outbound file relay | `ipcMeshOutboundFilePasteFetch` 仅 `enqueuePrimaryFileFetch`→mesh relay 线程；COFR 只 `ipcNotifyMeshRelayFileOffer`（已核对）。 |
| 7 | watch | 非 lazy 对端回退 | `peerSupportsLazyFile` 为 false 时仍 eager `marshall` 全剪贴板（遗留协议，文档允许）。 |

更新：修完一项把状态改为 done，并写一行验收日志关键字。