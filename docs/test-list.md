# UnifiedBSHost 验证清单

回归实现随产品运行时保留在 [tools/unified_host/product_hosts](../tools/unified_host/product_hosts/)，不再单独维护旧测试目录。本文只列出验证入口与覆盖范围；各产品运行时说明见 [BS7535](hosts/bs7535.md)、[RG26C](hosts/rg26c.md)、[ZK1756](hosts/zk1756.md)。

## 运行入口

交付包：

```powershell
dist\UnifiedBSHost\UnifiedBSHost.exe --selftest --all
dist\UnifiedBSHost\UnifiedBSHost.exe --suite --all
```

单产品可把 `--all` 换成 `--product bs7535`、`--product rg26c` 或 `--product zk1756`。`--selftest` 不启动 Qt 或模拟器；`--suite` 启动模拟器并执行完整回归。BS7535 的 `VideoUnderlay_Sim` 仅在 Windows 模拟器启用；真机视频仍由硬件视频层提供。

RG26C、ZK1756 源码入口支持直接列出用例（在 `UICode` 根目录执行）；BS7535 用例清单见下表。

```powershell
python tools\unified_host\product_hosts\rg26c_host\run.py --list
python tools\unified_host\product_hosts\zk1756_host\run.py --list
```

## BS7535（6 个用例）

| 用例 | 覆盖范围 |
|---|---|
| `00_hello.py` | 握手、三语包、1280×1024 逻辑画布与 960×768 P6 抓帧 |
| `10_hud_visibility.py` | HUD 显隐、模拟视频底层、透明 OSD 像素合成、低电与姿态避让 |
| `20_menu_and_ability.py` | 能力裁剪、15 级伪彩、罗盘校准、NUC、声音与版本信息 |
| `30_reticle.py` | 分划板样式、距离编辑器、边界值、校准与退出确认 |
| `40_playback_5x4.py` | 4×2/每页 8 项回放、5:4 缩略图、页面切换、全屏播放、删除二次确认 |
| `50_selftest_i18n_geo.py` | 自检流程、弹窗像素合成、中/英/俄几何与溢出检查 |

## RG26C（8 个用例文件）

| 用例 | 覆盖范围 |
|---|---|
| `00_hello.py` | 握手、PING、基础状态与抓帧 |
| `10_hud.py` | 26 条通知、HUD 状态、`STATE_DUMP` 与几何审计 |
| `20_menu.py` | 环形菜单、菜单层级、返回行为与状态恢复 |
| `30_menu_rows.py` | 功能域逐行遍历、前后导航与页面切换 |
| `40_requests.py` | 出站请求帧头、长度与结构体字段解码 |
| `50_playback.py` | 媒体分页、播放、相邻切换、停止、删除与变长载荷 |
| `60_geom.py` | 双画布、多语言、多页面几何基线与越界审计 |
| `80_robust.py` | 未知消息、错位帧头、截断载荷拒收与正常帧恢复 |

## ZK1756（6 个用例）

| 用例 | 覆盖范围 |
|---|---|
| `00_hello.py` | 握手、PING、状态导出与 640×480 实景抓帧 |
| `10_hud.py` | 状态栏、电池、变倍、伪彩、OSD 与关机弹窗 |
| `20_menu.py` | 21 项三级环形菜单、LRF/Setting 跳转与状态保存 |
| `30_playback.py` | 回放分页、播放/相邻切换/停止、删除确认 |
| `40_geom.py` | 中/英/俄 OSD、菜单、自检与双回放视图几何 |
| `50_robust.py` | 未知消息、异常帧与截断载荷处理、正常帧恢复 |

## 最近一次完整验证

2026-11-28 对当前 `dist/UnifiedBSHost` 执行的结果：

| 产品 | 离线自检 | 完整回归 |
|---|---:|---:|
| BS7535 | 32/32 | 6 cases / 707 checks |
| RG26C | 29/29 | 18 cases / 584 checks |
| ZK1756 | 27/27 | 11 cases / 504 checks |

完整回归按运行时参数化展开，因此 RG26C、ZK1756 的执行 case 数多于用例文件数。
