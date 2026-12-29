# 文件 lazy 传输 · 设计与实现偏差队列

真源：`docs/dev/clipboard_lazy_transfer.md` §0–§3。

| 序 | 状态 | 项 | 说明 |
|---|------|-----|------|
| 1 | **done** | Win COFR 安装不 prefetch | `fileClipSetPromise` 不 `startFilePromisePrefetch`；`WM_RENDERFORMAT` 触发 prefetch + OS 延迟渲染契约（2026-12-29 去掉粘贴手势门禁）。 |
| 2 | verify | P0-WIN 真机 | staging 完成后窗口线程重入 `onRenderFormat`；日志 `file promise: rendered … SetClipboardData=`；跨屏移鼠标 30s 无钩子卡死。 |
| 3 | **done** | B-1 输入 vs idle 同步 | `notifyInputMayPaste` 取消 idle timer 后通过 `clipboardIdleSyncShouldRescheduleAfterPasteNotify` 再调 `syncClipboardsWhenMouseIdle`（不热路径 `syncClipboards()`）；验收：`ServerClipboardIdleSyncTests` + `arch-lint` notifyInputMayPaste 守门（2026-12-29 P0-1）。 |
| 4 | **done** | TLS 大文件流 | `fileclip::Sender` 每块等待 `StreamOutputFlushed` 再泵下一块，避免 SSL 输出积压（2026-12-28）。 |
| 5 | verify | 三路隔离回归 | 实现已拆 `syncText/Image/FileOffer` lane；`WinClipboardLaneGateTests` + `ClipboardThreeWayIsolationTests`；G5 故障注入留真机专项。 |
| 8 | **done** | Win 剪贴板执行线程 | `MSWindowsClipboardWorker` 串行 OS 调用；窗口线程仅 PostMessage（2026-12-29 P0-1）。 |
| 6 | **done** | mesh-outbound file relay | `ipcMeshOutboundFilePasteFetch` 仅 `enqueuePrimaryFileFetch`→mesh relay 线程；COFR 只 `ipcNotifyMeshRelayFileOffer`（已核对）。 |
| 7 | watch | 非 lazy 对端回退 | `peerSupportsLazyFile` 为 false 时仍 eager `marshall` 全剪贴板（遗留协议，文档允许）。 |

更新：修完一项把状态改为 done，并写一行验收日志关键字。