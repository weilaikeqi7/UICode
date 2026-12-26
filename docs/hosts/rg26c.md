# RG26C UnifiedBSHost 运行时模块

对应源码不是独立 Tk 测试台，而是 `UnifiedBSHost` 的 RG26C 产品运行时，同时为 BS7535/ZK1756 提供共享协议传输层。

## 目录

```text
tools/unified_host/product_hosts/rg26c_host/
├── host_model.py                  # 26 条通知 / 45 条请求 / 9 条响应状态机
├── geo.py                         # 双画布控件树与布局审计
├── _kit.py                        # IPC 注入、遥控、几何基线夹具
├── run.py                         # UnifiedBSHost 调用的无头回归入口
├── workflows.py                   # 自动走查与离线自检
├── cases/                         # 产品回归用例
├── baseline/                      # 双画布、多语言、多页面几何基线
├── link.py                        # 三产品共享 9341 协议编解码
├── simproc.py                     # 三产品共享模拟器进程/TCP 管理
└── wire_tables.py                 # 三产品共享线格式表
```

## 使用

```powershell
dist\UnifiedBSHost\UnifiedBSHost.exe
dist\UnifiedBSHost\UnifiedBSHost.exe --selftest --product rg26c
dist\UnifiedBSHost\UnifiedBSHost.exe --suite --product rg26c
```

## 回归覆盖

- 控制面握手、PING、STATE_DUMP 与基础几何。
- 26 条通知注入、HUD 状态与几何审计。
- L1/L2 菜单、功能域逐行遍历与异常回滚。
- 出站请求帧头、长度和结构体字段解码。
- 28 条模拟媒体分页、播放与删除。
- 11 个几何变体：4 个全屏语言变体、2 个 framed 变体、自检、2 个回放变体，以及 RU/AR i18n 压力场景。
- 自检超时和退出、外置弹窗及菜单退出。
- 未知消息、错位帧头、截断载荷拒收与恢复。

完整用例清单见 [测试清单](../test-list.md)，便携版构建与验证见 [UnifiedBSHost 手册](unified-bs-host.md)。
