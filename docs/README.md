# UICode 文档索引

项目文档统一放在本目录。当前实现与验证以“当前文档”为准；“设计资料”描述目标方案，“历史记录”保留带日期的审计与实施快照。

## 当前文档

- [架构说明](architecture.md)：四层依赖、目录结构、CMake/Make 构建与自动化入口。
- [验证清单](test-list.md)：三产品离线自检、完整回归用例与最新结果。
- [IPC 层说明](ipc-layer.html)：9341 协议、SysV 队列、编解码与产品桥接。
- [IPC API 速查](ipc-api-cheatsheet.html)：93 条请求的静态速查表。

## 主机与产品运行时

- [UnifiedBSHost](hosts/unified-bs-host.md)：源码运行、便携版构建、命令行自检与打包布局。
- [产品 Schema 契约](hosts/product-schemas.md)：控件类型、动作步骤与兼容性约束。
- [BS7535 运行时](hosts/bs7535.md)
- [RG26C 运行时](hosts/rg26c.md)
- [ZK1756 运行时](hosts/zk1756.md)

## 设计资料

- [方案 A 功能确定清单](design/功能确定_BS7535_界面功能清单.md)
- [方案 A 功能工作表](design/功能列表__BS7535当前设计.xlsx)
- [设计资料说明](design/README.md)：目标设计与当前代码差异。

## 历史记录

以下为 2026-11-27 快照，不应直接当作当前缺陷清单：

- [主控/9341 协议对齐实施说明](history/bs7535-implementation-20261127.md)
- [源码核验报告](history/bs7535-source-validation-20261127.md)
- [Figma A00–A25 审查汇总](history/figma-review-A00-A25.md)

第三方依赖文档保留在 `lvgl/`、`freetype/` 各自目录；`dist/UnifiedBSHost/README.txt` 是便携包内使用说明，不随源码文档迁移。
