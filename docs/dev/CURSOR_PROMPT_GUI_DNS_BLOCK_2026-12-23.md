# 交给 Cursor：修复 Mac GUI 主线程同步 DNS/mDNS 反查卡死（beachball）

> 诊断时间：2026-12-23 16:30，HEAD = `19798be`。  
> 性质：**代码问题，非系统故障，不需要重启电脑**。  
> 用法：整段粘贴给 Cursor，或让它读本文件。

---

```text
任务：修复 Mac 端 Deskflow-Pro GUI 主线程卡死（beachball / 鼠标转圈）。这是代码问题，不要用调阈值、加 sleep 或重启电脑来规避。

【现场证据（决定性）】
在 16:30:54 与 16:30:58 两次对 GUI 进程（/Applications/Deskflow-Pro.app/Contents/MacOS/Deskflow，PID 96473）执行 `sample <pid> 1`，主线程 873/873 与 885/885 帧全部卡在同一条调用栈：

  QTimerInfoList::activateTimers()
    → QTimer::timerEvent
    → QtPrivate::QCallableObject<MainWindow::connectSlots()::$_2, ...>::impl
    → deskflow::gui::usecases::MeshPeerRediscoveryUseCase::refreshPeerHostFromDiscovery()
    → deskflow::gui::usecases::MeshPeerRediscoveryUseCase::probePeerHostViaDiscovery()
    → peerDiscoveryHintAddresses()::$_0::operator()
    → QHostInfo::fromName(QString const&)
    → getnameinfo
    → si_nameinfo → search_host_byaddr → mdns_hostbyaddr → _mdns_search_ex → kevent

即 GUI 主线程被同步阻塞式 DNS/mDNS 反向解析卡住。当前配置 lastPeerHost / remoteHost / recentRemoteHosts 均为纯 IP "192.168.0.20"，tlsEnabled=true、CheckPeers 生效（discoveryAllowed()==true），所以每 10 秒定时器都会触发这条路径。

【根因（代码层）】
1. src/lib/gui/usecases/MeshPeerRediscoveryUseCase.cpp:26-52 `peerDiscoveryHintAddresses()` 对 Settings 里的每个 host 字符串无条件调用同步 `QHostInfo::fromName(h)`（:39）。即使 h 是纯 IP 字面量 "192.168.0.20"，Qt 的 fromName 仍会走 getnameinfo 做 mDNS 反向解析，在 macOS 上可能长时间阻塞（kevent 等待 mDNS 响应）。
2. 同文件 :69-95 `probePeerHostViaDiscovery()` 还在主线程做两次同步 `deskflow::discovery::findServer(..., 2500, ...)`（:81、:84，各 2500ms 超时），进一步阻塞 GUI。
3. 触发源：src/lib/gui/MainWindow.cpp:648-668 `meshOutboundMaintain` 定时器（interval 10000）每 10 秒调用 `refreshPeerHostFromDiscovery()`；还有 :606/:620/:750 的 singleShot 也调用它。未连通时高频重入，一个探测没回来就叠下一个。

【为什么前三次修复无效】
b717321（TLS 应用数据 poll）、88fffc2（日志热路径缓存）、19798be（Dock activationPolicy）都没有触及这条 GUI 主线程同步 DNS 阻塞路径，所以「修了还是卡死」符合预期。系统侧亦正常：macOS 15.7.9、内存 73% free、无 Deskflow 崩溃报告（最近 12-18）、deskflow.log 与 gui-launch.log 在 16:25 后无日志风暴。这是代码缺陷，重启电脑只会暂时清掉 mDNS 状态，10 秒后照样复现。

【修复要求】
1. 纯 IP 字面量零解析：peerDiscoveryHintAddresses() 中先用 QHostAddress::parseSubnet/h 或 QHostAddress(h) 判断是否为合法 IP 字面量；是则直接 uniq.insert(addr)，禁止对纯 IP 调用 QHostInfo::fromName。只对真正的主机名做解析。
2. 主机名解析改异步：确需域名解析时用 QHostInfo::lookupHost() 异步回调，禁止在 GUI 主线程调用 QHostInfo::fromName / QHostInfo::lookupHost 的阻塞重载；若必须同步，移到后台线程（QtConcurrent::run / QThreadPool）并把结果以信号回主线程。
3. 探测整体移出主线程：probePeerHostViaDiscovery() 的两次 findServer（各 2500ms）不得在 GUI 主线程同步执行；改为后台线程执行，结果通过信号回到主线程后再调用 applyPeerEndpoint（写 Settings 必须在主线程）。
4. 防重入与降频：给 meshOutboundMaintain 与 singleShot 触发的 rediscovery 加 in-flight 互斥 guard，避免前一个探测未返回时重复入队；未连通时的探测频率与超时总和须小于定时器间隔。
5. 新增回归保护：在 tools/ai/arch-lint.sh 增加 FAIL 规则——src/lib/gui/ 与 src/lib/gui/usecases/ 下禁止出现 QHostInfo::fromName（同步解析）；并补单测覆盖 peerDiscoveryHintAddresses 对纯 IP / 主机名 / 多值逗号分隔的处理，用 fake 验证 GUI 主线程零阻塞。
6. 遵守 tech-guard 与开发 skill：.cursor/skills/deskflow-pro-tech-guard/SKILL.md、.cursor/skills/deskflow-pro-development/SKILL.md；不得调阈值或加 sleep 规避；不提交 translations/*.ts。

【验收】
- 双机同 SHA 部署（pro-deploy + win-deploy），Mac 端运行 ≥5 分钟，对 GUI 进程连续 3 次 `sample <pid> 1`，主线程不得再出现 QHostInfo::fromName / getnameinfo / mdns_hostbyaddr / findServer 阻塞栈；GUI 无 beachball、可正常操作菜单与设置。
- tools/ai/arch-lint.sh exit 0（含新规则）、tools/ai/pro-test.sh 全绿。
- 贴出 sample 主线程栈前后对比 + arch-lint/pro-test 输出。

【已知次生问题（本轮不处理，单独跟进）】
Win 端 deskflow.log 仍累计 392 次 "new client is unresponsive"，每约 3 秒重连循环（16:25:44–16:26:14 密集，16:29:05 曾 successfully has connected）。这是 Barrier hello 断流遗留（cc1c1a5 相关），与本轮 GUI 主线程卡死是两条独立问题，不要混在一处修改。
```
