# UICode 文档索引

项目日常维护、构建和验证从 [仓库首页](../README.md) 进入。技术资料集中在本目录，历史报告保留当时的实施及测试背景。

## 当前技术文档

- [架构说明](architecture.md) — 四层架构、目录结构、Windows 模拟器和 Linux / AArch64 构建。
- [UnifiedBSHost 使用与打包](hosts/unified-bs-host.md) — 源码运行、便携版构建、验证、目录布局和发布方式。
- [测试清单](test-list.md) — 当前回归用例、运行命令及已记录的验证结果。
- [IPC 层说明](ipc-layer.html) — 9341 协议、SysV 消息队列、编解码与产品桥接。
- [IPC API 速查](ipc-api-cheatsheet.html) — 请求发送 API。

## 主机开发与产品运行时

- [产品 Manifest 与 Schema 契约](hosts/product-schemas.md) — TOML 产品配置、能力插件、控件和动作定义。
- [BS7535 运行时](hosts/bs7535.md)
- [RG26C 运行时](hosts/rg26c.md)
- [ZK1756 运行时](hosts/zk1756.md)
- [Board Agent](../tools/board_agent/README.md) — 板端 TCP 联调工具。

## 设计资料

- [BS7535 当前设计功能工作表](design/功能列表__BS7535当前设计.xlsx)

工作表用于记录界面设计和功能需求，实际运行行为由当前源码及验证结果确认。

## 历史记录

- [BS7535 完整复测及后续改进（2026-12-02 起）](history/bs7535-full-retest-20261202.md)
- [主控/9341 协议对齐实施说明（2026-11-27）](history/bs7535-implementation-20261127.md)
- [源码核验报告（2026-11-27）](history/bs7535-source-validation-20261127.md)
- [Figma A00–A25 审查汇总（2026-11-27）](history/figma-review-A00-A25.md)

第三方依赖文档保留在 `lvgl/`、`freetype/`。便携包内的 `README.txt` 由打包脚本生成，使用与发布规则见 UnifiedBSHost 手册。
