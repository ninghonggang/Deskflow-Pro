# Mesh 协议变更评审清单（W-07）

新增或修改对称 mesh 线网消息前逐项确认：

1. 在 `ProtocolTypes.h` / `ProtocolTypes.cpp` 登记四字码与 `ProtocolUtil` 定宽格式串。
2. 更新 `docs/dev/protocol_reference.md` 表格与版本列（通常 1.9+）。
3. 整数参数使用 `uint8_t` / `uint16_t` / `uint32_t` / `uint64_t`，禁止不把宽度写进格式串。
4. UTF-8 字符串使用 `%s` + `ProtocolUtil` 长度前缀；大载荷（如布局 JSON）注明 `MsgSize` 上限。
5. 适配层：`LayoutBroadcastService` / `ScreenCatalogCodec` / `HostAppearanceBroadcast` 等，禁止在 `Server.cpp` 深嵌套解析。
6. 单测：编解码往返或 registry 测试；`bash tools/ai/pro-test.sh` 通过。
7. `docs/design/MESH_DEVELOPMENT_TRACKER.md` 对应 Epic 行改为 `done` 并填日期。