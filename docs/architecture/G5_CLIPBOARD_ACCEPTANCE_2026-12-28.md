# G5 剪贴板真机验收（2026-12-28）

基线：`3497982c`。分析命令：

```bash
bash tools/ai/g5-clipboard-acceptance.sh -n 12000
```

## 结果摘要（日志自动分析 · 需补测）

| ID | Result | 证据摘要 |
|----|--------|----------|
| P0-WIN | **BLOCK** | Win `deskflow.log` 无部署后 `file promise: rendered … SetClipboardData=0x…`；全文件仅 `15:31:48 WM_RENDERALLFORMATS` |
| G5-1 | PASS | `16:34:57` Win `received clipboard 0 from "NhgMacBook", sequence: 181`（文本） |
| G5-2 | PASS* | `14:17:04` Win `clipboard image: sync encode via CF_DIB`（*早于 `16:23` 部署，非本轮操作窗口） |
| G5-3 | PASS* | 同上 DIB 与历史 offer 共存（*非部署后专项注入） |
| G5-4 | BLOCK | 依赖 P0-WIN |
| G5-5 | PASS | tail 内多次 `has connected` + lazy 重新 enable |
| G5-6 | PASS | `client is dead` 计数 ≤3 |
| B-1 | SKIP | 需人工「复制后 50ms 内粘贴」；`notifyInputMayPaste` 取消 idle timer 见 `Server.cpp:1555`、`kMouseIdleMs=50` |
| B-2 | **FAIL** | Mac lazy enabled 时仍出现 `file clip: streaming …`（例 `14:52:02`）；Win offer 安装即 `startFilePromisePrefetch` → 与「仅粘贴时传文件」产品语义不一致 |

## B-1 修复建议（本轮未改代码）

`notifyInputMayPaste()` 取消 pending idle-sync 后，可对**当前 active lane**补一次轻量 sync（或仅 bump 在途 grab），避免 50ms 内粘贴丢同步。

## B-2 修复（2026-12-28）

Win `fileClipSetPromise` 不再在 COFR 安装时 `startFilePromisePrefetch`；仅在 `WM_RENDERFORMAT` 且粘贴手势成立时启动 CFET 预取（与设计 §3 ②③ 对齐）。部署后复测：跨屏无 Mac `file clip: streaming`，Win Ctrl+V 才有。

## 签字门禁

**Phase 1 仍 partial**：完成 P0-WIN 真机粘贴并成功跑通 G5-4、G5-3（部署后时间窗）后，方可将 §6「Phase 1 封口」改为可签字。