# 多产品 UI 架构指南

本工程用 **一套共享代码 + 每个产品一个目录** 管理多个整机产品。本文件是架构指南
与新增产品步骤；RG26C 的版面细节、踩坑记录与 IPC 收敛编年史在
[docs/rg26c-migration-notes.md](../../docs/rg26c-migration-notes.md)
（章节号保留原 README 的 §6.1 / §6.2 / §7 / §8 / §9.x，代码注释引用指向该文件）。

## 1. 分层与目录约定

```
UiCode/
├── CMakeLists.txt / Makefile / mk/   # -DPRODUCT=<name> 或 PRODUCT=<name> 选产品
├── lv_conf.h                         # 所有产品共用一份 LVGL 配置
├── lvgl/  freetype/                  # 三方库
├── docs/                             # 迁入记录、i18n 指南
└── ui/
    ├── core/      # app_state、language_manager、types
    ├── ipc/       # 协议（pack(1) + 尺寸静态断言）、请求（X-Macro 单一清单）、
    │              # 强类型通知/响应 handler、分发、校验
    ├── platform/  # lv_port_indev（三产品共用）、image_path（IMAGES_PATH 唯一定义）
    ├── runtime/   # 主循环与线程模型：接收线程 → 有界环形队列 → UI 线程消费
    └── product/
        ├── zk1756/  bs7535/   # 共享菜单架构（business/menu/{model,builder,navigation,…}）
        └── rg26c/             # 自带清单形态
```

产品目录约定（以 rg26c 为例）：

```
ui/product/rg26c/
├── view/{core,components,screens}   # 界面代码，全部手工维护（原 SquareLine 导出，不再重新导出）
│   └── screens/initial/             # 主界面拆分：导航 / 时间 / 罗盘 / 屏幕构建
├── business/app/                    # 业务装配与界面逻辑
├── business/menu/                   # 菜单按域拆分（11 组菜单 + 状态 + 样式）
├── platform/  translations/         # 字体等移植层、多语言
├── images/  fonts/  mock_thumbs/    # 资源在产品目录，仓库级不设 assets/
└── sources.txt  sources.cmake  product.cmake   # .c 清单 / 头与宏 / 产品参数
```

产品私有、跨文件共享的声明放私有头（`business/menu/menu_internal.h`、
`view/screens/initial/initial_internal.h`），不对外暴露。

## 2. 新增一个产品

### 2.1 建目录并写 `product.cmake`

```cmake
set(PRODUCT_TARGET        rg26cUiAarch64V01c01Glibc)  # 产物名
set(PRODUCT_DISPLAY_NAME  "RG26C")
set(PRODUCT_WIDTH   960)
set(PRODUCT_HEIGHT  720)
set(PRODUCT_UI_SCALE  1.0)
set(PRODUCT_THUMB_SRC_W 160)
set(PRODUCT_THUMB_SRC_H 120)
```

- **不要**定义 `PRODUCT_IMAGES_DIR` / `PRODUCT_FONTS_DIR`：图片/字体放产品自己的
  `images/`、`fonts/`，构建系统自动回落。
- `product.cmake` 在 `project()` **之前**被 include，只能用 `CMAKE_SOURCE_DIR`；
  用 `PROJECT_SOURCE_DIR` 会得到空值。

### 2.2 提供界面 / 业务源码（一份清单，两条构建路线都读）

| 形态 | 判据 | 清单文件 | 适用 |
| --- | --- | --- | --- |
| 共享菜单架构 | 产品目录**没有** `sources.cmake` | `ui/sources/menu.txt` | ZK1756 / BS7535 |
| 自带清单 | 产品目录**有** `sources.cmake` | `ui/product/<name>/sources.txt` | RG26C |

清单一行一个 `.c`，路径相对产品目录（共享架构产品共用同一份 `menu.txt`），`#` 起到
行尾是注释。CMake 与 GNU Make 读的是同一份文本，**不要**在 `mk/ui.mk` 或
`sources.cmake` 里再抄一遍路径表：`tools/tests/build_manifest/run.sh` 会检查文件存在、
没有重复登记、两边确实在读清单、谁都没有又抄一份。

`sources.cmake` 仍负责 `UI_PRODUCT_HEADERS`、`UI_PRODUCT_INCLUDE_DIRS`、
`UI_PRODUCT_DEFINES` 与目标级设置，`.c` 已从中移出。

此外还有第三份清单 `ui/sources/menu_shared.txt`，登记 `ui/menu/` 下的共享菜单代码
（路径相对 `ui/`），只对共享菜单架构产品生效，见 §2.2.1。

### 2.2.1 共享菜单层 `ui/menu/`

`ui/menu/` 放 ZK1756 与 BS7535 **逐字节相同**的菜单业务代码——两个产品本来就同源，
差别只在界面控件和协议副本，那部分留在产品目录。当前已迁入视频域 5 个文件：
`menu/video/video_{adjust,device,image,mode,tools}.c`，事件声明在同目录
`menu/video/menu_video_events.h`（产品 `business/menu/events/event_internal.h` include 它）。

共享代码**不 include** 任何产品 `generated/` 头，也不直接引用 `ui_rowbrightness`、
`ui_menu_page1_title` 这类产品符号，全部经 `ui/menu/menu_view_port.h` 的
`menu_view_port_t` 钩子取：

| 钩子 | 用途 |
| --- | --- |
| `page1_title` / `page2_title` | 一级 / 二级页面标题对象 |
| `set_page1_title` / `set_page2_title` | 写标题（产品侧转 `ui_app_set_title` 以维护原文） |
| `row` / `row_switch` / `row_label` | 按 `menu_row_id_t` 取行、取行内开关/标签 |
| `set_row_checked` | 不经 LVGL 事件写开关状态 |
| `attitude_show` / `status_bar_show` | 姿态刻度三轴、状态栏整块显隐 |
| `focus_next` / `focus_prev` | 焦点链（`keypad_group` 由产品持有） |
| `playback_enter` | 进入相册（相册尚未迁入共享层） |

产品侧实现 `menu_view_port_default()` 并在启动时 `menu_view_port_register()` 注册——
参考 `ui/product/zk1756/business/menu/menu_view_port.c:1`（bs7535 那份内容相同）。
端口未注册、或某个钩子为空时：取值函数返回 `NULL`、写值函数空转、`row_switch`/
`row_label` 回落成行对象本身、`menu_view_page1_title_hidden()` 按“隐藏”返回，不会崩。

共享代码调的包装函数统一带 `menu_view_` 前缀（`menu_view_row()`、
`menu_view_row_set_checked()` 等）。这不是洁癖：产品 `business/menu/builder/builder.c`
里本来就有同名 `menu_row_set_checked()`，不加前缀链接期直接 multiple definition。

导航函数（34 个 `menu_show_*` / `menu_hide_*`）声明收在共享头 `ui/menu/menu_nav.h`，
实现暂时仍在产品 `business/menu/navigation/visibility.c`；产品的 `visibility.h` 已改成
只 include 共享头的薄壳。状态一律用共享的 `g_app`（`ui/core/app_state.h`），
不要再用 `UI_STATE_*`——那只是产品侧给 `g_app` 字段起的别名。

回归测试两个：`bash tools/tests/menu_view_port/run.sh`（未注册 / 完整端口 / 部分端口三种状态）、
`bash tools/tests/menu_layering/run.sh`（`ui/menu/` 里不许出现产品符号，产品目录不许再留
已迁走的文件，清单必须能对上文件）。

### 2.2.2 复制型共用文件与 `menu_metrics.h`

BS7535 的产品树是从 ZK1756 复制来的，两棵树里同名文件共 94 个逐字节相同、37 个有差异。
差异分两类：一类是真的要分叉（生成的界面控件、按键映射、姿态刻度、播放列表模型），
另一类**只差几个像素值和 clang-format 换行**——后者共 8 个文件：

`business/menu/layout/layout.{c,h}`、`business/menu/builder/{builder,subuilder}.c`、
`business/menu/model/subpages.c`、`business/menu/settings/settings_user{,_events}.c`、
`business/ipc/reticle_response_adapter.h`。

版式数值已抽到产品自己的 `business/menu/menu_metrics.h`，两款产品同一组宏、
只有数值不同（BS7535 面板按 1.25 倍整体放大）：

| 宏 | ZK1756 | BS7535 | 含义 |
| --- | --- | --- | --- |
| `MENU_L1_WIDTH` | 180 | 225 | 一级菜单宽度 |
| `MENU_LAYER_GAP` | 10 | 12 | 相邻层水平间距 |
| `MENU_TITLE_WIDTH` | 300 | 375 | 标题最大宽度 |
| `MENU_L1_X` | 20 | 25 | 一级菜单左边距 |
| `MENU_TOP_Y` | 77 | 96 | 菜单顶边距 |
| `MENU_TITLE_DY` | 15 | 19 | 标题相对容器顶边的偏移 |
| `MENU_SPACER_W` | 20 | 25 | 行尾间隔图宽度 |
| `MENU_ITEM1_LABEL_W/H`、`MENU_ITEM1_IMG_RIGHT_X` | 80 / 27 / 110 | 100 / 34 / 138 | 「待机定时」行的时间标签与右侧图标 |

抽完之后这 8 个文件两侧逐字节一致，`ui/sources/mirror.txt` 登记它们，
`bash tools/tests/product_mirror/run.sh` 逐个 `cmp`，不一致就打印 `diff` 并失败。
**要让某个文件真正分叉时，把它从 `mirror.txt` 移出**——那是显式决策，
比悄悄只改一侧、下次合并互相覆盖要安全。

这 8 个文件没有迁进 `ui/menu/`，原因是它们直接操作生成控件：
`builder.c` 调 `ui_rowlabel_create()`/`ui_comp_get_child()` 并往
`ui_menu_page1_window1/2/3` 里塞行，`layout.c` 直接遍历 30 个生成对象，
`subpages.c` 的数据表指向 `ui_lrf_row_switch` 这类生成的全局变量。
迁进共享层就得为每个控件再造一个钩子、或把生成控件表复制成一张端口表，
共享层会变成 `generated/` 的影子，收益不及镜像守卫。

### 2.3 入口文件

- `main.c` —— 真机入口（fbdev + `ui_runtime_run_linux`）
- `simulator.c` —— Windows/SDL2 模拟器入口

两者都定义 `GlobalParameters global_parameters;` 和 `AppArgs app_args;`。

### 2.4 IPC 接入

协议是同一份 9341 协议（`MSG_4_*` 枚举与报文布局一致）。现行方案：共享强类型
handler 解析报文、更新 `g_app`，语义事件经端口抛回产品 `business/app/ui_ipc_adapter.c`：

- `ui_ipc_product_port_register()` —— 通用产品事件
- `ui_ipc_media_response_register()` —— 媒体列表/播放/删除/停止
- `ui_ipc_reticle_response_register()` —— 分划板/武器配置响应

回调返回 `ui_ipc_product_action_t` 可让共享层代发请求。保留扩展点：
`ui_ipc_raw_handler_register()`（原始报文接管，当前无产品使用，见 `ui/ipc/raw_dispatch.h`）。

> 硬性约束：产品 `protocol/ipcMsgQue4UiType*.h` 与共享 `ui/ipc/protocol/protocol.h`
> 的同名 `MSG_4_*` 枚举**绝不能在同一个 .c 里同时 include**。

### 2.5 资源与路径

| 场景 | 图片 | 字体 |
| --- | --- | --- |
| 真机 | `IMAGES_PATH = "A:./assets/images/"` | 产品 `platform/font.c` 的 `"A:./assets/fonts/"`（可 `-f` 覆盖） |
| 模拟器 | 启动时被 `app_args.images_path` 覆盖成产品目录（可 `-i` 再覆盖） | 顶层 CMake 下发 `UI_SIMULATOR_FONT_PATH` |

`IMAGES_PATH` **只有一处定义**（`ui/platform/image_path.h`），必须以 `/` 结尾、保留
`A:` 前缀。**源码树位置 ≠ 部署路径**：固件运行期仍从设备 `./assets/` 读。不要在
`sources.cmake` 里定义绝对路径宏——会把构建机目录编进固件，真机图片全挂
（详见 docs §9.20.1）。

## 3. 编译

在仓库根目录执行，两条路线产物互不影响。

**GNU Make —— Windows 模拟器**（MSYS2 **UCRT64** 终端，不是 CMD/PowerShell/MSYS）：

```bash
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2
make -j8 PRODUCT=zk1756    # 或 bs7535 / rg26c
```

产物在 `make-build/sim/<产品>/Release/bin/`。非 UCRT64 环境需显式传
`PLATFORM=sim OS=Windows_NT`。

**GNU Make —— Hi3519 真机**（有 SDK 的 Linux/WSL/Docker）：

```bash
make -j8 PRODUCT=rg26c CROSS_COMPILE=/path/to/sdk/bin/aarch64-v01c01-linux-gnu-
```

产物在 `make-build/arm/<产品>/Release/bin/`。`BUILD_TYPE=Debug` 带调试符号；
`make help` / `make list-sources` 查看用法与编译单元。

**CMake / Ninja：**

```bash
cmake -G Ninja -DPRODUCT=rg26c -DSDL2_DIR=D:/msys64/ucrt64/lib/cmake/SDL2 -S . -B build-sim
cmake --build build-sim
# 真机：-DCMAKE_TOOLCHAIN_FILE=hi3519-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
```

## 4. 命名约定

- **新增共享层函数一律 `ui_ipc_xxx`**（小写下划线），类型维持 `UiXxx`（大驼峰）。
- 既有 `UiIpcXxx` 函数名（约 137 个符号、400+ 调用点，横跨 zk/bs）的全量改名
  **留待 bs7535 界面稳定后**单独做机械提交，不与功能改动混在一起。
- 产品内部符号不加 `ui_ipc_` 前缀，避免与共享层混淆。

## 5. 告警策略（0 告警，无豁免）

三个产品都是 0 告警，**不加任何 `-Wno-*` 豁免**。能直接修的必须修——多数不是
风格问题而是真 bug：`localtime` 隐式声明（64 位指针截断必崩）、`uint8_t x; if (x < 0)`
（回绕显示 255）、`count - 3` 下溢越界等。LVGL 9.2→9.6 弃用 API 已全量迁移
（`lv_obj_set_hidden` / `lv_obj_is_hidden` / `lv_scale_set_section_style_*` 等）；
flag 当运行时参数传的辅助函数只能用 `_Pragma` 把豁免压到具体一两行。
完整对照表见 [docs §8](../../docs/rg26c-migration-notes.md)。

## 6. 协议尺寸护栏

`ui/ipc/protocol/protocol_static_asserts.h` 集中约 226 条
`_Static_assert(sizeof(X) == N)`，挂在三个 types 头的 `#pragma pack(pop)` 之后，
所有编译单元生效；断言值以实测 sizeof 为准（pack(1) 下与平台无关），柔性数组
类型断言的是定长头。尺寸漂移在编译期即失败。运行期现状打印见
`tools/tests/ipc_frame/run.sh` 的 size_assert_test（230 项）。

## 7. rg26c 特有事项与模拟器回归

- **画布两种接法**：传入 960×720 才启用带边条接法（fb 1280×720，底部 48px 横条
  叠在画布上）；其余一律全屏。细节见 docs §6.1。
- **播放列表两种视图**：默认缩略图（12/页），`--playview 0` 切表格（10/页）。
  版面常量与日期项编辑态细节见 docs §6.2。
- **模拟器回归**（键位下标 0=ENTER 1=UP 2=DOWN）：

```bash
exe --ipc-selftest                          # 全量合成通知注入，期望 0 条 [IPC][DROP]
exe --ipc-menu --keys 2,2,2,0,2,2,2,2,2,0   # 菜单遍历，期望 [SIM][FOCUS] focused:1 hot_icons:1
exe --ipc-menu --no-gnss --keys ...         # 无 GNSS 机型变体
exe --mock                                  # 假数据播放列表/缩略图
```

- **真机验收清单**见 docs §9.18；子菜单焦点不变量的根因与复现见 docs §9.26。

## 8. 文档索引

- [docs/rg26c-migration-notes.md](../../docs/rg26c-migration-notes.md) —— 版面细节（§6.1/6.2）、踩坑速查（§7）、告警策略详表（§8）、IPC 收敛编年史（§9.1–9.28）
- [docs/i18n_language_switch_guide.md](../../docs/i18n_language_switch_guide.md) —— 多语言切换
- `tools/tests/ipc_frame/run.sh` —— 组帧回归 + 描述表一致性 + 协议尺寸护栏（WSL/Linux 下运行）