# 会话交接（2026-12-23）

> 新开对话后：**先读本文件** + `docs/design/MESH_DEVELOPMENT_TRACKER.md` + `deskflow-pro-development/SKILL.md`。

## 当前 Release 焦点

**R1 / P0-C 双机连通**（非 ARCH Phase 1–4）。真机 **未 verified**；明天用户回归验收。

| 项 | 状态（2026-12-23 晚） |
|----|----------------------|
| Mac SHA | `62e3b7c`（P1 hello/DLRV）+ 当晚补丁（出站拨号、底栏、mesh-out 日志） |
| Mac→Win 出站 | `~/mesh-outbound.log` 有 `connected to server`；Win 有 `client "NhgMacBook" has connected` |
| Win→Mac 入站 | **仍缺** Mac `~/deskflow.log` 中 `client "DESKTOP-0J9OKKC" has connected`；Win 侧曾**无** `mesh-outbound.log`（第二 core 未拉起） |
| Win 进程 | 曾仅 1× `deskflow-core`；`mesh-outbound-client.ini` 存在且 `remoteHost=192.168.0.53` |
| IP | Mac `.53`；Win 以 `resolve-win-host.sh` / `DESKFLOW_WIN_HOST` 为准（勿死记旧 `.17`） |

## 今晚代码变更（待 commit/deploy 指纹见构建）

1. **P1（已 push）`62e3b7c`**：`LayoutBroadcastService::readRevision` 在消息码已消费后用 `kMsgDLayoutRevision + 4`；出站 restart 抑制。
2. **P0 GUI DNS（已 push）`e47a764`**：主线程禁同步 DNS；`MeshPeerRediscoveryUseCase` 后台化。
3. **当晚补丁**：
   - `SymmetricMeshUseCase`：可达性探测失败仍 **dial**（Win 探针失败曾跳过出站）。
   - `MeshOutboundProcess`：不再 `setStandardOutputFile`（否则 GUI 解析不到 `connected to server`）；日志同时写 `~/mesh-outbound.log`。
   - **R1-5**：`ConnectionDashboardUseCase::symmetricSummaryLine` + `StatusBar::setSymmetricMeshStatusLine`；`meshOutboundConnected` 仅用真实 `isPeerConnected()`。
   - 单测 `LayoutBroadcastServiceTests`（DLRV 先读 4 字节 code 再 `readRevision`）。

## 明天验收（用户）

```bash
bash tools/ai/pro-test.sh && tools/ai/arch-lint.sh
cat /Applications/Deskflow-Pro.app/Contents/Resources/build-fingerprint.txt
bash tools/ai/logs.sh --mac
bash tools/ai/logs.sh --grep 'has connected|mesh outbound|DESKTOP'
# Win 上应出现 %USERPROFILE%\mesh-outbound.log 且 Mac deskflow.log 有 DESKTOP has connected
```

## 运维（Agent 自用）

```bash
bash tools/ai/pro-deploy.sh    # Mac 构建安装
bash tools/ai/win-deploy.sh    # push 后 CI Win 包
bash tools/ai/resolve-win-host.sh --print
```

## 边界

| 改 | 不改 |
|----|------|
| Deskflow-Pro `main` | Deskflow-TIS / `deskflow-src` |
| `build-pro/` | `build-clipboard/` |

---

*更新：2026-12-23 用户下班委托；Agent 夜间续修 R1。*