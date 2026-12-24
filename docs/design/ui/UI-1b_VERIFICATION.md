# UI-1b 主窗施工验收（2026-12-17）

对照：`prototypes/main-window-preview.html`、`MAIN_WINDOW_REDESIGN.md` §6。

## 已交付（Qt）

| 项 | 说明 |
|----|------|
| 标题栏 | Deskflow-Pro、本机名/IP、状态 pill、组内对等/连接态/TLS |
| 双栏 | 左：布局示意（本机 + 最多 4 台组内设备）；右：在线设备卡片 |
| 底栏 | 启停/重启、屏幕布局、添加设备、设置、诊断日志 |
| 文案 | 「组内设备」；状态栏「组内 N 台设备在线」 |
| 旧单选 | Server/Client 大段隐藏；**编辑** 菜单保留角色与兼容配置 |
| 拓扑 bug 修复 | 不再绘制 server 配置网格全部空位，避免重叠「栅栏」 |

## 自动化验证（Agent 已跑）

```bash
export DESKFLOW_CMAKE="../.tools/cmake/data/bin/cmake"  # 见 Deskflow/.tools
bash tools/ai/pro-test.sh          # 剪贴板 + PairingKeyFormatTests
bash tools/ai/pro-mac-start.sh --status   # 24800 LISTEN + deskflow-core server
bash tools/ai/logs.sh --mac        # 无 FATAL assistive
```

## 截图

本机未授予 Cursor/终端 **屏幕录制** 时无法自动截主窗。请你早上打开 **Deskflow-Pro**，目视应与效果图一致（左侧仅 Mac—Windows 两台示意，无横向叠影）。

可选：`bash tools/ai/pro-deploy.sh` 同步 Windows（需可 push `src/`）。

## 仍属后续 Phase（非 UI-1b 范围）

| Phase | 内容 |
|-------|------|
| 3a | core 侧组密钥校验、发现增强 |
| 3b | 对称 mesh（每台 listen+互连），届时可去掉菜单内「角色」 |
| 布局页多 profile | **首期不做**（`USER_GOALS.md` §4 Out of scope），设计稿下拉仅留视觉参考 |
| 布局页视觉 | **UI-1c 已做**：深色网格 QSS、中文 Tab/提示、`ScreenLayoutPresentation` |