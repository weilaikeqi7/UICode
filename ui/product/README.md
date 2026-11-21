# 新增一个产品（以 RG26C 为例）

本工程用 **一套共享代码 + 每个产品一个目录** 的方式管理多个整机产品：

```
UiCode/
├── CMakeLists.txt              # -DPRODUCT=<name> 选择产品
├── lv_conf.h                   # 所有产品共用一份 LVGL 配置
├── lvgl/  freetype/            # 三方库
└── ui/
    ├── core/  ipc/  runtime/  platform/   # 共享层
    └── product/
        ├── zk1756/  bs7535/    # 已有两型
        └── rg26c/              # 本次迁入的第三型
```

每个产品目录自带 `images/` 与 `fonts/`，**不设仓库级 `assets/`**（三个产品一致）：

```
ui/product/rg26c/
├── images/     # 187 个 png
├── fonts/      # 8 个 ttf（MiSans 3 款 + MiSansArabic 3 款 + Inter 2 款）
├── mock_thumbs/
├── view/  business/  platform/  translations/
└── sources.cmake  product.cmake
```

## 1. 建目录并写 `product.cmake`

```cmake
set(PRODUCT_TARGET        rg26cUiAarch64V01c01Glibc)  # 产物名
set(PRODUCT_DISPLAY_NAME  "RG26C")
set(PRODUCT_WIDTH   960)
set(PRODUCT_HEIGHT  720)
set(PRODUCT_UI_SCALE  1.0)
set(PRODUCT_THUMB_SRC_W 160)
set(PRODUCT_THUMB_SRC_H 120)
```

> **不要**在 `product.cmake` 里定义 `PRODUCT_IMAGES_DIR` / `PRODUCT_FONTS_DIR`：
> 图片和字体都放产品自己的 `ui/product/<name>/images`、`fonts`，由
> `ui/CMakeLists.txt`（模拟器绝对路径）与顶层 `CMakeLists.txt`（模拟器字体目录）
> 自动回落到 `${PRODUCT_DIR}/images`、`${PRODUCT_DIR}/fonts`。三个产品都是这样。
>
> `product.cmake` 在 `project()` **之前** 被 include，所以只能用 `CMAKE_SOURCE_DIR`；
> 用 `PROJECT_SOURCE_DIR` 会得到空值，路径变成 `//...`。

## 2. 提供界面 / 业务源码

`ui/CMakeLists.txt` 支持两种产品形态：

| 形态 | 判据 | 适用 |
| --- | --- | --- |
| 共享菜单架构 | 产品目录**没有** `sources.cmake` | ZK1756 / BS7535：共用菜单/播放/分划板框架，只换界面 |
| 自带清单 | 产品目录**有** `sources.cmake` | RG26C：整套界面和语义分发都是自己的 |

`rg26c/sources.cmake` 需要定义四个变量：

```cmake
set(UI_PRODUCT_SOURCES   ...)  # .c 列表
set(UI_PRODUCT_HEADERS   ...)  # .h 列表（只影响 IDE 分组）
set(UI_PRODUCT_INCLUDE_DIRS ...)
set(UI_PRODUCT_DEFINES   ...)
```

按键输入三个产品**共用** `ui/platform/lv_port_indev.c`，不需要再设
`UI_USE_SHARED_INDEV`。产品差异只有键位表，写在各自的
`business/app/ui_keymap.c` 里（见 §9.25）。

界面代码在 `ui/product/rg26c/view/{core,components,screens}/`。这个目录原来叫
`generated/`（SquareLine 导出），现在**全部手工维护**，不要再从 SquareLine 导出
覆盖它；改名就是为了让这件事一眼看得出来。

## 3. 入口文件

每个产品目录下必须有：

- `main.c` —— 真机入口（fbdev + `ui_runtime_run_linux`），参考 `ui/product/rg26c/main.c`
- `simulator.c` —— Windows/SDL2 模拟器入口

两者都定义 `GlobalParameters global_parameters;` 和 `AppArgs app_args;`（共享层 extern 引用）。

## 4. IPC 接入方式

协议是同一份 9341 协议（`MSG_4_*` 枚举值和报文布局完全一致），三个产品当前走
同一条默认路径：共享强类型 handler 解析报文、更新 `g_app`，再通过端口把语义
事件抛回各产品 `business/app/ui_ipc_adapter.c` 的回调，产品差异全部留在回调里。

1. **共享强类型 handler + 产品端口回调**（三个产品的现行方案）
   - 直接复用 `ui/ipc/notifications` 和 `ui/ipc/responses`；
   - 产品差异通过端口注册接回：
     - `ui_ipc_product_port_register()` —— 43 个通用产品事件（26 条基础 + 17 条增量补齐）
     - `ui_ipc_media_response_register()` —— 媒体文件列表/播放/删除/停止
     - `ui_ipc_reticle_response_register()` —— 分划板 / 武器配置 10 条响应
   - 回调返回 `ui_ipc_product_action_t` 可让共享层代发请求（如退出弹窗）。
2. **产品自带解析 + 原始报文钩子**（保留的扩展点，当前无产品使用）
   迁入产品若自带一套既有语义分发、暂未按强类型 handler 重构，可实现
   `ui_ipc_raw_handler_t` 并调用 `ui_ipc_raw_handler_register()`，
   返回 `ROE_SUCCESS` 表示「我处理了」，共享派发表不再执行。
   见 `ui/ipc/raw_dispatch.h`。（RG26C 迁移期间曾用此方案，现已移除。）

> 硬性约束：产品的 `protocol/ipcMsgQue4UiType*.h` 与共享 `ui/ipc/protocol/protocol.h`
> 定义了同名 `MSG_4_*` 枚举，**绝不能在同一个 .c 里同时 include**，否则枚举重定义。
> raw_dispatch 钩子因此不 include `protocol.h`，只透传原始报文与长度，
> 由接管者按自己产品的协议头解析。

## 5. 资源存放

三个产品目录形态一致：图片在自己 `ui/product/<name>/images/`，字体在
`ui/product/<name>/fonts/`。仓库根**没有** `assets/` 目录。

```bash
ui/product/rg26c/images/   # 187 个 png
ui/product/rg26c/fonts/    # 8 个 ttf
ui/product/zk1756/images/  # 102 个 png
ui/product/zk1756/fonts/   # 15 个 ttf（14 Webnar + MiSans-Regular）
ui/product/bs7535/images/  # 102 个 png
ui/product/bs7535/fonts/   # 15 个 ttf（14 Webnar + MiSans-Regular）
```

这带来两件必须记住的事：

| 场景 | 图片路径怎么来 | 字体路径怎么来 |
| --- | --- | --- |
| 真机 | 共享 `ui/platform/image_path.h` 里唯一的 `IMAGES_PATH = "A:./assets/images/"` | 产品 `platform/font.c` 的 `"A:./assets/fonts/"`（可被 `-f` 覆盖） |
| 模拟器（WIN32） | 同一个默认值，但启动时被 `app_args.images_path = UI_SIMULATOR_IMAGE_PATH` 覆盖成产品目录（也可 `-i` 再覆盖） | 顶层 `CMakeLists.txt` 给 `UI_SIMULATOR_FONT_PATH="<绝对路径>/fonts/"` |

**源码树位置 ≠ 部署路径**。搬目录只改源码树，固件运行期仍从设备上的
`./assets/images/`、`./assets/fonts/` 读，部署脚本不需要跟着改。

`IMAGES_PATH` 必须 **以 `/` 结尾** 且保留 `A:` 前缀。它**只有一处定义**
（`ui/platform/image_path.h`），CMake 不再下发 `UI_IMAGES_PATH`，三个产品的
`ui.h` 都只是 `#include "ui/platform/image_path.h"`。

> 不要在 `product.cmake` 里定义 `PRODUCT_IMAGES_DIR`/`PRODUCT_FONTS_DIR`，也不要
> 在 `sources.cmake` 的 `UI_PRODUCT_DEFINES` 里重复定义图片/字体路径宏——那样会把
> 构建机的绝对路径编进真机固件，所有图片都 `File open failed: 13`（详见 §9.20.1）。

## 6. 编译

在 UiCode 根目录执行。支持 `bs7535`、`zk1756` 和 `rg26c`，任选下面一条路线；两者的缓存和产物目录互不影响。

### 独立 GNU Make（不用 CMake 或 Ninja）

**Windows 模拟器：** 在 **MSYS2 UCRT64** 终端运行（不是 CMD、PowerShell 或 MSYS 终端）。

```bash
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2
make -j8 PRODUCT=bs7535
```

SDL2 默认从 `/ucrt64` 查找；安装在其他位置时可传 `SDL2_PREFIX=/path/to/sdl2`。生成的 `.exe` 和对应的 `SDL2.dll` 在 `make-build/sim/bs7535/Release/bin/`。模拟器从源码树的产品目录读取图片、字体和语言文件，运行时请保留这些目录。

**Hi3519 真机：** 在已有 Hi3519 SDK 的 Linux、WSL 或 Docker 容器里运行。需要 GNU Make、基础 Unix 命令（GNU coreutils）和厂商的 AArch64 GCC/binutils。

```bash
make -j8 PRODUCT=bs7535
# SDK 不在默认的 /opt/toolchain/bin 时，指定完整编译器前缀（末尾带连字符）
make -j8 PRODUCT=rg26c CROSS_COMPILE=/path/to/sdk/bin/aarch64-v01c01-linux-gnu-
```

产物在 `make-build/arm/<产品>/Release/bin/`，文件名与 CMake 路线相同。部署时仍从设备的 `./assets/` 加载资源。

两种平台通用：默认 `PRODUCT=bs7535 BUILD_TYPE=Release`；传 `BUILD_TYPE=Debug` 可构建带调试符号的版本。`make clean PRODUCT=bs7535 BUILD_TYPE=Debug` 只清理指定平台、产品和配置。`make help` 查看用法，`make list-sources` 查看所选目标的编译单元。新增或删除编译单元、调整平台选项时，要同步核对根目录的 `mk/` 清单和 CMake 配置。

### 原有 CMake / Ninja

```bash
# 模拟器（Windows / MinGW + SDL2）
cmake -G Ninja -DPRODUCT=rg26c -DSDL2_DIR=D:/msys64/ucrt64/lib/cmake/SDL2 -S . -B build-sim
cmake --build build-sim

# 真机（在安装了现有 SDK 的 Linux/WSL/Docker 中）
cmake -G Ninja -DPRODUCT=rg26c -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=hi3519-toolchain.cmake -S . -B build-arm
cmake --build build-arm
```

CMake 产物仍输出到 `bin/<product>/<PRODUCT_TARGET>`（Windows 为 `.exe`）。

## 6.1 画布尺寸的两种接法（RG26C）

`-W/-H` 传的是**画布尺寸**，不是屏幕尺寸。**是否启用带边条接法只看传入的画布
是不是 960×720**（`ui_app.c` 的 `rg26c_args_from_app_args()`），结果存进
`args.res_is_same`，全部版面差异都由这一个标志驱动：

| 传入画布 | 底层 fb | `res_is_same` | 版面 |
| --- | --- | --- | --- |
| 1024×768（默认） | 1024×768 | 1 | 整屏铺满，不画按键边条 |
| **960×720** | **1280×720** | 0 | 界面按 960×720 布局；多出的 320px **全在左右两条竖边**（各 160 宽），垂直方向没有多余像素，底部 48 高横条**叠在画布最下方**，所以内容区高度是 720−48=672 |
| 其它任意值 | 任意 | 1 | 一律按默认全屏处理，不画按键边条 |

> 判定条件是 `set_w_res == UI_FRAMED_CANVAS_W && set_h_res == UI_FRAMED_CANVAS_H`
> （常量 960/720 定义在 `view/core/ui.h`）。**不要**改回「`set != get` 就算带边条」：
> 那样任何分辨率不匹配（例如 800×600 画布配 1280×720 底层）都会误入带边条分支，
> 平白让出 48px 并画出按键条。

> 接法二的底层高度曾经误判成 768（以为多出来的是 320×48，底部横条画在画布之外）。
> 实际 fb 是 1280×720：横条只能压在画布上（`layer_top` + `BOTTOM_MID`），
> 各页面必须让出这 48px，否则分页栏下边框会被横条盖住。

`res_is_same != 1` 时具体做的四件事：

1. 四个 screen 的容器高度用 `set_h_res - 48`，给叠在画布上的底部横条让位（`ui_Initial_interface` / `ui_Playback_list` / `ui_self` / `ui_Video_playback`），48 的唯一出处是 `UI_TOP_BUTTON_BOTTOM_H`（`view/screens/ui_top_button.h`）；
2. `ui_top_button_init()` 才会被调用，创建左右竖条与底部横条；
3. 录制角标 `ui_Record` 的 x 从 10 挪到 170，躲开左侧竖条；
4. 按键/云台/OLED 状态图标改画在底部横条上（`msgNotify.c` 里四处 `res_is_same` 判断）。

边条尺寸不再是写死的 960/720/160，改为跟随画布推导：

```c
int32_t side_w = ((int32_t)args.get_w_res - (int32_t)args.set_w_res) / 2;  /* 1280-960 -> 160 */
lv_obj_set_width(ui_Bottom_Button, (int)args.set_w_res);
lv_obj_set_height(ui_Left_Button,  (int)args.set_h_res);
```

模拟器默认让底层等于画布。要复现带边条接法（必须显式传 960×720）：

```bash
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe -W 960 -H 720 -fb 1280x720
```

参考图（原 `tools/screenshots/`，已随 tools/ 辅助脚本一并清理，需要时可从
9cb3b5e 之前的提交取回）：`rg26c-1024x768-fullscreen.png`（接法一）、
`rg26c-960x720-framed-1280x720.png`（接法二）。

## 6.2 播放列表的两种视图（RG26C）

三个产品现在一致：**默认缩略图**，可用 `--playview` 切回表格。

| 视图 | `--playview` | 每页条数 | 布局 |
| --- | --- | --- | --- |
| 缩略图（默认） | `1` | 12 | 4 列 x 3 行网格，图片 + 右下角时长 + 下方文件名 |
| 表格 | `0` | 10 | 名称 / 大小 / 时长 / 时间 四列 |

```bash
# 默认就是缩略图
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe -f /mnt/data/app/assets/fonts/
# 切回表格
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe --playview 0
```

每页条数在运行期由 `media_page_rows()` 决定（`business/app/ui_playlist.c`），
请求主控时的 `fileNum` 与分页运算都走它，所以两种视图共用同一套翻页逻辑。
接收缓冲与 `ui_PlayList[]` 容量按较大值 `UI_MAX_MEDIA_FILE_NUM_PER_PAGE`（12）分配。

### 6.2.1 版面：两画布接法用同一套缩略图尺寸

RG26C 没有 ZK1756/BS7535 顶部那条「N Storage Files.」。版面常量分两组，
屏幕创建时按 `args.res_is_same` 选一组，统一经函数取用（不要在控件代码里直接写宏）：

| 元素 | 全屏接法 | 带边条接法 | 取用函数 |
| --- | --- | --- | --- |
| 筛选栏 + 播放/删除模式按钮 | y = 28 | y = 16 | `playlist_filter_y()` |
| 列表 / 网格容器 | y = 80 | y = 68 | `playlist_grid_y()` |
| 分页栏 | 距底 40 | 距底 12 | `playlist_pager_bottom()` |
| 页面高度 | 768 | 720 − 48 = 672 | `playlist_page_height()` |
| 筛选行内控件间距 | 6 | 6 | `UI_PLAYLIST_FILTER_GAP`（对齐另两个产品的 `PB_FILTER_GAP`） |

**带边条接法必须让出底部 48px**（`UI_TOP_BUTTON_BOTTOM_H`）。这里踩过两次坑，
方向正好相反：

1. 最初把页面算成 `720 − 48 = 672`，但当时误以为多出来的 320×48 全在画布之外，
   于是改成「页面高度 = 画布高度」；同时为了让内容不挤，把筛选栏从 16 下移到 28、
   网格从 68 下移到 80、分页底距从 12 加到 40。
2. 实际上底层是 **1280×720**，底部横条只能叠在画布最下方 48px 上。页面按全高 720 算，
   分页栏底边落在 680，被横条（顶边 672）盖住下边框。主界面/自检/视频播放三页
   始终是 `set_h_res - 48`，只有播放列表被改错了。

现在的做法是回到 672，同时把整行内容上移 12px（筛选栏与网格之间仍保持 52px），
分页底距收回 12px，于是 3 行缩略图不需要缩小也能放下。

**关键约束：卡片尺寸是固定的，不随画布变化**（`UI_THUMB_IMG_W/H` =
204x153，4:3；卡片高 173）。两种接法下算出的可用高度：

| 接法 | 页面高 | 网格可用高 | 3 行 x 173 + 2 x 6 | 上下留白 | 列间距 |
| --- | --- | --- | --- | --- | --- |
| 1024x768 | 768 | 612 | 531 | 各 40 | 35 |
| 960x720（fb 1280x720） | 672 | 556 | 531 | 各 12 | 22 |

所以两种接法缩略图完全一样大，只是上下留白和列间距不同——网格整体在可用区域内
**横向按剩余宽度均分、纵向用 `pad_top` 居中**，不靠缩放去填满。

> 改这几个 y 偏移时必须同步改常量，否则网格算出的可用高度会和实际容器对不上。

筛选行里混了两种高度：日期项 `ui_DateItem` 是 **45**，搜索/播放模式/删除模式按钮是
**36**。行高由最高的日期项决定，36 的按钮在行内被垂直居中，而右侧两个模式按钮
是独立 `TOP_RIGHT` 定位、直接用 `UI_PLAYLIST_FILTER_Y`，结果两边**错开 7px**，
看着不在同一行。

`ui_Playback_list.c` 在创建完筛选行后按行高把模式按钮的纵向中心对齐：

```c
lv_obj_update_layout(ui_Playback_list);
{
    const lv_coord_t row_h = lv_obj_get_height(ui_UPLIST);
    const lv_coord_t btn_h = lv_obj_get_height(ui_BTN2);
    const lv_coord_t btn_y = playlist_filter_y() + (row_h - btn_h) / 2;

    lv_obj_set_y(ui_BTN2, btn_y);
    lv_obj_set_y(ui_BTN3, btn_y);
}
```

实测对齐后两边中心 y 相差 1px（原 `tools/measure_row.py` 能量出这个偏差，脚本已随 tools/ 清理删除）。
改日期项或按钮高度时这段会自动跟随，不用再手工调 y。

### 6.2.2 日期项的编辑态：上下箭头与焦点

按 ENTER 进入编辑态（`SELECT_STATE`）时，日期项上方要出现向上箭头、下方出现向下箭头。
这里有两个坑，都来自组件 `view/components/ui_comp_dateitem.c`：

1. **箭头素材只有 8x5**（`ui/product/rg26c/images/up-1.png` / `down-1.png`），原样显示在
   1024x768 的屏上几乎看不见。`playlist_spin_prepare()` 用
   `lv_image_set_scale(obj, PLAYLIST_SPIN_ARROW_SCALE)`（384 = 150%）放大到约 12x8，
   与 zk1756 的 `imageup.png`（11x7）观感接近。放大后「箭头 + 数字框 + 箭头」约 50 高，
   超过组件定死的 45，所以容器高度也要同步改成内容自适应。
2. **箭头默认 `lv_obj_set_hidden(true)`**，而组件容器是 COLUMN flex——hidden 的子对象
   不占位。显隐一次，容器内容高度从「只有数字框」变成「箭头 + 数字框 + 箭头」，
   父级 flex 重新居中，数字框上下移动约 7px（两个箭头加行距的一半），
   看起来就像焦点丢了。

所以显隐**只切透明度、不切 hidden**，容器高度也改成内容自适应：

```c
lv_obj_set_height(item, LV_SIZE_CONTENT);        /* 45 定高会把箭头裁掉 */
lv_obj_set_hidden(add, false);                   /* 常驻占位 */
lv_obj_set_style_opa(add, LV_OPA_TRANSP, ...);   /* 未编辑 = 透明 */
/* 编辑态：只把 opa 在 COVER / TRANSP 之间切 */
```

这与 zk1756/bs7535 的 `pb_spin_create()` / `pb_spin_set_editing()` 是同一套做法，那边
源码注释写得很清楚：「保持占位 + opa 0 可以让 row 的高度自始至终不变」。

实测（`--keys 2` 导航态 vs `--keys 2,0` 编辑态，逐列比对青色像素行）：数字框边框
两态都在 y=63..93 不动，编辑态只在 57..61 / 95..99 多出上下箭头。

调值的日期基准由 `playlist_sync_datetime_from_clock()` 用系统时钟初始化（原先这段
代码内联在「发送文件列表请求」里）。`--mock` 建完播放页也会调一次，否则模拟器里
按 UP/DOWN 调年份会从 0 开始涨（0 → 1 → 2），看起来像日期没初始化。

> `ui_Hint.c` 里仍是 hidden 写法（同一个组件、同一个坑），但那是另一个页面、
> 布局依赖 45 定高，改动需要单独验证，暂未同步。

**模拟器里点浮层 ENTER 会「焦点丢失」的坑**（只影响模拟器，真机没有这条路径）：
`simulator.c` 的 `simulator_key_clicked()` 曾经在「`ui_Menu` 隐藏」时顺手
`ui_display_menu()`，好让按键能打开菜单。但 `ui_display_menu()` 会
`lv_group_remove_all_objs(keypad_group)` 再换成菜单图标——如果当时正停在播放列表上，
焦点会被整组摘掉，ENTER 也送不到页面，表现就是「按 ENTER 焦点没了、上下箭头不出来」。
现在加了屏幕判断，只有菜单所在的屏幕（主界面）是当前屏幕时才走这条捷径：

```c
if(key->key_index == 0U && ui_Menu != NULL && lv_obj_is_hidden(ui_Menu) &&
    lv_obj_get_screen(ui_Menu) == lv_screen_active()) {
    ui_display_menu();
}
```

`--keys` 走的是 `lv_port_indev_simulate_key()`，不经过这个回调，所以**只测 `--keys`
发现不了这个问题**——要复现真实点击用 `tools/click_sim.ps1`（原脚本，已随 tools/ 清理删除）：

```powershell
& .\tools\click_sim.ps1 -Exe (Resolve-Path 'bin\rg26c\rg26cUiAarch64V01c01Glibc.exe') `
  -SimArgs '-l 0 --mock' -Clicks '222,729;134,729' -Out '.dsh-tmp\click-sel.png'
```

`Clicks` 是客户区坐标，x 固定：UP(46) ENTER(134) DOWN(222)；y 取决于窗口高度
（浮层贴左下角，`BOTTOM_LEFT` 偏移 -8，面板高 58，按钮中心在面板中线）：

| 窗口 | 点击坐标 |
| --- | --- |
| 1024x768（接法一） | `222,729;134,729` |
| 1280x720（接法二） | `222,683;134,683` |

也可以完全绕开鼠标，用 `--keys 2,0` 注入（下标 0=ENTER 1=UP 2=DOWN）。

缩略图来源有两条容易踩的点：

1. **目录**：协议 `MSG_4_NOTIFY_RESOURCE_PATH_INFO` 的 4 个字符串依次是
   `album`（相册绝对路径）和 `thumbnail` / `reticle` / `translate`
   （**相对 album 的子路径**，见 `ui/core/app_state.h` 的注释）。
   缩略图目录 = 两者拼接，由 `set_thumbnail_dir()` 完成
   （`business/app/msgNotify.c`，规则与另外两个产品的
   `pb_state_thumbnail_dir()` 一致），结果存进 `play_thumb_path`。
   只取第 2 个字符串会拼出 `A:.thumbs` —— 相对当前工作目录，真机上一张缩略图
   都找不到；模拟器因为 mock 目录本身就是相对路径，看不出这个问题。
   注意这几条字符串是**长度前缀、不带 NUL 结尾**的，必须按长度拷贝。
2. **文件名**：协议只给目录、不给每条记录的缩略图文件名，所以按
   「主文件名相同」扫目录匹配（后缀不固定），未命中回退到 `<主干>.jpg`。
   解码走 TJPGD 整图解码到内存再 COVER 缩放，与另外两个产品同一套做法——
   LVGL 内置解码器是分块的，无法缩放/裁切。

模拟器验证：

```bash
# --mock 造一页 12 条假数据，缩略图取 ui/product/rg26c/mock_thumbs/
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe --mock
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe --mock -v 0     # 表格视图
```

`mock_thumbs/` 里的 JPEG 是 160x120（4:3），与 `PRODUCT_THUMB_SRC_W/H` 一致。

参考图（原 `tools/screenshots/`，已清理）：`rg26c-playlist-thumbnail-1024x768.png`（缩略图）、
`rg26c-playlist-thumbnail-960x720-framed.png`（缩略图 + 按键边条）、
`rg26c-playlist-table-1024x768.png`（表格）。

## 7. 迁入时最容易踩的坑

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| 所有图片/字体加载失败，`File open failed: 13` | 宏路径以 `PROJECT_SOURCE_DIR` 拼接 | 改用 `CMAKE_SOURCE_DIR` |
| `enum redeclaration MSG_4_*` | 共享与产品协议头同 TU | 桥接层不要 include 产品枚举头 |
| `undefined reference to UiIpcHandleResponseWeapon*` | 共享派发表引用了产品实现 | 走产品端口注册（见 4.3） |
| `undefined reference to playback_bridge_*` | 同上 | 走 `ui_ipc_media_response_register()` |
| 各产品键数不同（3 键 / 4 键） | 曾经各写一份 indev，数组尺寸还冲突 | 共用 `lv_port_indev.c`，差异只写键位表，见 §9.25 |
| `struct tm` 不完整类型（仅交叉编译报） | 老代码靠 musl/glibc 头间接包含 | 显式 `#include <time.h>` |
| LVGL 9.2 生成代码在 9.6 下报 API 不存在 | API 改名 | `lv_disp_set_theme`→`lv_display_set_theme` 等 |
| `lv_obj_add_flag` 等报 deprecated | 9.6 提供了专用 setter，语义不变 | 已全部迁移，见 8 节 |
| `comparison of integer expressions of different signedness` | 老业务代码用 `int i` 比 `uint32_t` 计数 | 把计数侧 `(int)` 转换，见 8 节 |
| 时间/倒计时显示成 `255` | `uint8_t` 做 `-= 1` 后判 `< 0`，永不成立 | 改成显式回绕，见 8 节 |
| 真机缩略图一张都不显示，模拟器正常 | `thumbnail` 是相对 `album` 的子路径，只取它会拼出 `A:.thumbs`（工作目录） | `set_thumbnail_dir()` 拼接，见 §6.2 |

## 8. 告警策略

`rg26c` 的界面代码虽然最早是 SquareLine 1.5.3 按 LVGL 9.2 导出的，但**已经转为
手工维护，不再从 SquareLine 重新导出**，所以目录名从 `generated/` 改成了
`view/`，并且**没有**给产品源码加任何 `-Wno-*` 豁免。三个产品现在都是 0 告警。

1. **不要用 `set_source_files_properties(... COMPILE_OPTIONS "-Wno-...")` 盖住告警。**
   一旦盖上，以后真正的问题也会被一起吞掉。要么按下面第 2 条修掉，要么像第 3 条
   那样把豁免缩到具体几行。
2. **能直接修的必须修**，这些都不是风格问题，是内存/显示问题：

   | 类别 | 处理 |
   | --- | --- |
   | `implicit declaration of 'localtime'/'strftime'` | 64 位下返回值被当 `int` 截断，指针高位丢失必崩 → 补 `<time.h>` |
   | `invalid use of incomplete typedef 'lv_timer_t'` | 别再 include `src/misc/lv_timer_private.h`，改用 `lv_timer_get_user_data()` |
   | `Include public headers from the src folder is deprecated` | `lvgl/src/misc/lv_log.h` → `lvgl/logging/lv_log.h` |
   | `-Wformat-overflow`（`sprintf` 进 `char[8]`） | 缓冲区加大 + `snprintf` |
   | `-Wpointer-sign`（报文 `ROE_U8*` 当字符串用） | 显式 `(ROE_CHAR*)` / `(ROE_S8*)` 转换 |
   | `-Wtype-limits`（`uint8_t x; if (x < 0)`） | **这是真 bug**：`-= 1` 从 0 回绕到 255，显示成 `255`，改成显式回绕 |
   | `-Wsign-compare` | 计数是 `uint32_t`、下标是 `int`：把计数侧 `(int)` 转换；顺带修掉 `count - 3` 在 `count < 3` 时回绕成巨值的越界隐患 |
3. **deprecated API 的迁移对照**（LVGL 9.2 → 9.6，全产品 185 处已改完）：

   ```c
   lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN)      -> lv_obj_set_hidden(o, true)
   lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN)   -> lv_obj_set_hidden(o, false)
   lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)      -> lv_obj_is_hidden(o)
   lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE)-> lv_obj_set_scrollable(o, false)
   lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE)   -> lv_obj_set_clickable(o, true)
   lv_scale_section_set_style(sec, PART, &st)  -> lv_scale_set_section_style_main/indicator/items(scale, sec, &st)
   ```

   注意 `add_flag` / `remove_flag` / `has_flag` / `set_flag` **整族**在 9.6 都标了
   弃用，而 `lv_obj_flag_t` 又没有留下任何非弃用的通用读写接口。所以像
   `_ui_flag_modify(target, flag, value)` 这种把 flag 当运行时参数传的辅助函数，
   不可能靠换 API 消掉告警，只能用 `_Pragma` 把豁免压到那一两行：

   ```c
   _Pragma("GCC diagnostic push")
   _Pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")
   enable = !lv_obj_has_flag(target, (lv_obj_flag_t)flag);
   _Pragma("GCC diagnostic pop")
   ```

   多 flag 的写法（`LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_CLICKABLE`）在 9.6 没有对应的
   单次调用形式，要拆成两条专用 setter。
4. `lv_scale_section_set_style` 的 `LV_PART_MAIN/INDICATOR/ITEMS` 与新接口是
   一一对应的；新接口多一个 `scale` 首参，需要从 `lv_scale_add_section(scale)`
   反查归属的 scale 对象。

改完执行 `bash tools/warn_report.sh`，正常应输出 `build rc=0` / 告警总数 `0`；
再加 `bash tools/cross_check.sh zk1756 bs7535` 确认没牵连其它产品。
（这两个脚本已随 tools/ 辅助脚本一并清理，需要时按同名重建，判据就是上面两项。）

## 9. RG26C 的 IPC 收敛（进行中）

目标：让 RG26C 和 ZK1756 / BS7535 用同一套 IPC 架构 —— 共享 `ui/ipc` 负责
协议解析与校验，产品只实现 `ui_ipc_product_port` 回调。

### 9.1 现状

| 层 | ZK1756 / BS7535 | RG26C（目标） |
| --- | --- | --- |
| 发送 | 直接调 `UiIpcSendXxx()` | **已完成**：`requests.c` 已删除，调用点直接调共享 API |
| 报文枚举 | 共享 `protocol.h` | **已完成**：产品侧不再有枚举副本 |
| 接收分发 | 共享 `dispatch/` + 产品端口 | **已完成**：`recv.c` 与 `interop.c` 已删除，77 条全部走共享分发 |
| 协议结构体 | 共享 `protocol/*.h` | **已完成**：`protocol/` 目录已删除，协议类型引用数为 0 |

过渡期做法（`interop.c` / `recv.c` / `rg26c_message_migrated()` 均已随迁移完成删除，
此处仅留作历史）：`ipc/interop.c` 的原始报文接管按类型「让位」——`rg26c_message_migrated()`
里列出的类型返回 `ROE_FAILURE`，交给共享分发；其余仍由 `ipc/recv.c` 处理。
每迁一条就从两边各删一处。

### 9.2 模拟器验证手段（`--ipc-selftest`）

模拟器不跑收包线程，所以由 `simulator.c` 手动初始化事件队列、每帧调用
`ui_ipc_process_pending_events()`，并按真机帧格式注入合成报文：

```
4 字节 dataLength + data[18 字节报文头 + 载荷]
```

报文头有两个字段是校验器硬性要求的，构造时别漏：

- `version == UI_IPC_MESSAGE_VERSION`
- `concreteMsgType == (uint8_t)(msgType - MSG_4_NOTIFY_INIT)`（响应类用 `MSG_4_REQ_RES_INIT`）

漏填会看到 `[IPC][DROP] invalid queued message`，报文被静默丢弃。

### 9.3 三处协议分歧：已按协议文档定案

> **已定案（第 21 轮）**：以《9341平台进程间通信协议.docx》为准（三个产品共用该协议），
> 结论是 **共享层的定义全部正确，RG26C 原有的协议副本已经过时**：
>
> | 报文 | 文档章节 | 文档载荷 | 共享层 | RG26C 旧副本 |
> | --- | --- | --- | --- | --- |
> | 设备自检信息 `0x02070002` | §3.7.1.3 | 状态 + 7 项 + `reserved` = 9 字节 | 一致 ✅ | 8 字节（缺 `reserved`）❌ |
> | 外设实时信息 `0x02070003` | §3.7.1.4 | SD比例 + 外接电源 + 电量 + SD容量(F32) = 7 字节 | 一致 ✅ | 3 字节 ❌ |
> | 卫星定位数据 `0x02090200` | §3.7.6.1 | 质量 + 卫星数 + 带号 + X(8) + Y(8) + 经度 + 纬度 + 海拔 = 31 字节 | 一致 ✅ | 经纬度在前 ❌ |
>
> 同时核对了枚举值：`0x02070000` 区间内 设备能力=0 / 设备状态=1 / 自检=2 / 实时=3 / 电量=4，
> 与文档「通知类型」编号完全一致；`GNSS_DATA = 0x02090200` 与文档偏移量一致。
>
> 因此三条报文都已迁移到共享层，产品侧不再保留任何协议副本（见 9.3 之后的收尾记录）。

以下为定案前的原始记录，保留供追溯：

这两处 RG26C 副本与共享层**载荷布局不同**，直接迁移会让报文被校验器丢弃：

| 报文 | RG26C 副本 | 共享层 |
| --- | --- | --- |
| `MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO` | `{sdCardLeftVol:U8, isAc:U8, vccLevel:U8}` = 3 字节 | `{sdPercent:U8, externalPower:U8, batteryPercent:U8, sdAvailableGB:F32}` = 7 字节 |
| `MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO` | `{isShow:U8, testStatus[7]}` = 8 字节 | `{selfCheckState:U8, selfItem[7], reserved:U8}` = 9 字节 |

需要拿主控实际报文核对后再决定改哪一边。同理，这两条在迁完之前不能从
`recv.c` 删掉。

另有一处**非布局**差异（数值层面）：`MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA`
在 RG26C 副本里是 `0x3080100`，共享层是 `0x3080200`。RG26C 不使用该报文，
但另两个产品用的是共享值，建议核对协议文档。

### 9.5 共享层通知 handler 多数是空实现

排查 14 条「只更新 `g_app`、不发事件」的通知时发现：其中 **11 条的共享 handler
根本是空壳** —— 形如

```c
ROE_S32 UiIpcHandleNotificationPanTiltOperateInfo(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}
```

既不解析也不用。ZK1756 / BS7535 用不到这些实时数据，所以一直没暴露。

给迁入产品补事件时，做法是**只转发、不落 `g_app`**，对老产品零影响：

```c
ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_OBSERVE_MODE,
                         (const UiNotificationObserveMode *)msgData);
```

⚠️ 有个坑：`g_app.video.mode` 是**伪彩索引（0..7）**，`ZK1756` 的菜单可见性
判断依赖它，不要拿观察模式的 `mainScreenMode` 去覆盖它。

已按这种方式补齐 3 个事件：`OBSERVE_MODE`、`RANGE_COUNTDOWN`、`RESOURCE_PATH`
（后者在 `UiIpcHandleNotificationResourcePathInfo` 解析完目录后带
`&g_app.resources` 发出，迁入产品用它设置媒体目录与缩略图目录）。

随后又补齐 7 个：`CALIBRATION_SCORE`、`PANTILT_OPERATE`、`PANTILT_H_RUNNING`、
`PANTILT_V_RUNNING`、`MAIN_DISPLAY_STATUS`、`BATTERY_INFO`、`DEVICE_INIT_CONFIG`
（最后一个保留原有的语言解析，只在末尾追加 emit）。

### 9.6 第三处协议分歧：GNSS 数据

`MSG_4_NOTIFY_GNSS_DATA` 两边**总长都是 31 字节**，但字段顺序不同：

```
RG26C 副本 : valid, satNum, longitude, latitude, altitude, gaussZone, gaussX, gaussY
共享层     : valid, satNum, gaussZone, gaussX, gaussY, longitude, latitude, altitude
```

同长度、不同序 —— 必有一边与主控实际报文不符。ZK1756 / BS7535 一直用共享层的
解析，如果共享层是错的，它们的定位显示应该是乱的。需核对协议文档后再决定改哪边；
在此之前 `GNSS_DATA` 不能迁。

### 9.7 「纯空转」handler 直接删掉，不必迁适配器

当时 `recv.c` 里有一大批报文 handler 只做「强转 + return」——既不调 setter 也不写全局，
纯粹是把报文接过来再丢掉。这类不需要写适配器，直接从 `recv.c` 删掉、把类型
加进 `rg26c_message_migrated()` 让共享层处理即可。（`recv.c` 与该判定函数现已删除。）

判据（原 `tools/analyze_remaining.py`，已清理）：去掉注释与日志后，函数体里
既没有 `set_*` / `ui_*` 调用，也没有任何全局赋值。

按这个判据一次删掉 36 条，`recv.c` 从 598 行降到 268 行。
⚠️ 判据要盯住「非 set_ 的副作用」——例如媒体列表响应的 handler 调的是
`play_list_display()` 而不是 `set_*`，第一版判据把它误判成空转，必须排除。

**教训（真实踩过）**：第二版判据用 `/\*.*?\*/` 正则去块注释，遇到文件里的大段
块注释会吞掉后面的代码，把 `handlePseudcolorModeAdjustResponse` 误判成空转删掉了
（它实际调用 `set_PseudcolorModeAdjust`，负责「切换伪彩成功后更新菜单项文字，
失败则回滚索引」）。复核时用 `git show HEAD:ui/product/rg26c/ipc/recv.c`
重新提取原始函数体逐个人工核对，36 个里只有这 1 个误删，已按 RESET/FORMAT
同一模式补回产品事件 `PSEUDOCOLOR_RESULT` 并端到端验证。

结论：**批量删除前必须用 git 原始版本复核**，静态判据不可全信。

### 9.8 媒体响应走 `media_response_port`（与 ZK1756 同一套机制）

播放列表的四条响应（列表 / 删除 / 播放 / 停止）不再由产品自行解析，而是由共享层
`s/response_media_handler.c` 完成「报文校验 + 变长条目指针步进」后，通过
`ui_ipc_media_response_register()` 注册的四个回调交给产品：

```c
static const ui_ipc_media_response_ops_t rg26c_media_ops = {
    .on_file_list = rg26c_media_on_file_list,   /* -> play_list_display() */
    .on_delete    = rg26c_media_on_delete,      /* -> set_del_ok()        */
    .on_play      = rg26c_media_on_play,        /* -> set_play_ok()       */
    .on_stop      = rg26c_media_on_stop,        /* -> set_exit_play_ok()  */
};
```

因此 `play_list_display()` 的参数也改成了共享结构体：

```c
void play_list_display(const UiResponseGetMediaFileList* fileInfo,
                       const UiMediaFileInfo* const* fileList);
```

注意共享端给的是**条目指针数组**（`UiMediaFileInfo **`），不是连续定长数组；
条目本身是柔性数组（`name[]`），步进由共享层负责。

### 9.9 一个已经排除的宏冲突隐患

RG26C 的 `ipcMsgQue4UiTypeCommon.h` 曾在 include 共享 `protocol.h` **之前**
定义 `UI_MAX_MEDIA_FILE_NUM_ONE_PAGE 10`，而共享头把它定义成 `12`（报文单页容量）。
同名宏的最终取值取决于 include 顺序，实测 GCC 没有报重定义（更隐蔽）。

已改成不重名：表格页容量叫 `UI_MEDIA_PAGE_ROWS_TABLE`（10），
共享的 `UI_MAX_MEDIA_FILE_NUM_ONE_PAGE`（12）只表示报文容量。

### 9.11 请求侧也在收敛：调用点直接建共享结构

协议副本的引用已经从 254 处降到 32 处。做法是「调用点直接构造共享请求结构并调共享 API」，
不再经过产品自己的 `SendMsg4Ui*` 封装。例如菜单里的云台控制：

```c
/* 之前 */
RequestHolderRunStatus_st requestHolderRunStatus;
requestHolderRunStatus.dir = 1;
requestHolderRunStatus.type = 1;
SendMsg4UiHolderRunStatusReq(sendMsgQueId, &requestHolderRunStatus);

/* 现在 */
UiRequestPanTiltMoveControl requestHolderRunStatus;
requestHolderRunStatus.direction = 1;
requestHolderRunStatus.ctrlType = 1;
UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
```

字段对照：

| 私有结构 | 共享结构 | 字段变化 |
| --- | --- | --- |
| `RequestHolderRunStatus_st` | `UiRequestPanTiltMoveControl` | `dir`→`direction`, `type`→`ctrlType` |
| `RequestHolderRunSpeed_st` | `UiRequestPanTiltSpeedControl` | `dir`→`direction`, `speed`→`ctrlType` |
| `RequestThreshold_st` | `UiRequestInfraredSetBadPixelThreshold` | 同名 |
| `RequestType_st`（坏点） | `UiRequestInfraredBadPixelOperate` | `type`→`opType` |
| `RequestType_st`（语言） | `UiRequestSaveLanguageConfig` | `type`→`langType` |
| `RequestFileList_st` | `UiRequestGetMediaFileList` | `timeInfo.*` 展平、`fileNo`→`startIndex`、`fileNum`→`requestCount`、`reqFileType`→`requestedFileType` |
| `TimeInfo_st` | `UiRequestSetSystemTime` | 同名 |
| `RequestCompassStartCali_st` | `UiRequestStartCompassCalibration` | 同名（但私有结构多一个报文头） |

⚠️ 两处 `RequestType_st` 用的是**同一个私有类型却对应两条不同报文**（坏点操作 / 保存语言），
替换时必须按行号范围区分，不能按类型名批量替换。

### 9.12 迁移后的两项自动自查

批量删除 / 大批量让位之后，光「编译通过 + 界面正常」不足以保证没有静默死路。
两个脚本专门查这类问题（均已随 tools/ 辅助脚本清理删除，判据保留在表里）：

| 脚本 | 查什么 | 期望输出 |
| --- | --- | --- |
| `tools/check_dispatch_coverage.py`（已清理） | `rg26c_message_migrated()` 里每个类型，共享层是否真有 handler 表项（越界/NULL 都会静默丢包） | `区间表覆盖不到: 0` / `无法分发: 0` |
| `tools/check_events.py`（已清理） | 适配器里的每个 `case`，共享层是否真的会 `emit`（加了分支忘了 emit = 永不触发） | 死分支 `无` |

编写这两个脚本时踩过的坑：`protocol.h` 的枚举是隐式递增的，必须按顺序求值；
`OFFSET`/`BUTT` 是枚举成员而不是宏；响应侧的 handler 表是 `g_*` 前缀（通知侧是 `f_*`）。

当前状态：迁移期 72 个让位类型全部可分发，适配器现在是 33 个分支，全部有对应 emit。

### 9.14 分划板那条其实是死数据

`MSG_4_NOTIFY_RETICLE_OVERALL_INFO` 一度被列为「需要单独设计」，因为 RG26C 的
handler 会解析定长条目 + 每条一个长度前缀文件名，看起来是个真实功能。

实际查 `reticle[]` 的全部使用后：

```
msgNotify.c:24   extern ReticleInfo_st reticle[UI_RETICLE_NUM];   // 只有声明
recv.c:16        ReticleInfo_st reticle[UI_RETICLE_NUM];          // 定义
recv.c:51/53     memcpy + 赋值 filename                            // 只写
```

**只有写、没有读**。写进去的坐标和文件名从头到尾没被任何界面消费。
于是这条可以直接让位给共享层，不需要任何设计，`recv.c` 再减 6 处引用。

教训：判断一条报文「要不要特殊处理」之前，先确认它写入的数据**有没有读者**，
否则容易把死数据当成复杂需求。

### 9.15 `ipc/requests.c` 已删除

39 个 `SendMsg4Ui*` 封装、80 处调用点全部折叠成「调用点直接调共享 API」，
`ipc/requests.c` 与 `ipc/rg26c_requests.h` 已删除。做法按封装的三种形态：

| 形态 | 折叠后 |
| --- | --- |
| 包结构体 | `UiIpcSendYyyRequest(Q, &(UiRequestZzz){.f = 实参})` |
| 直接透传 | `UiIpcSendYyyRequest(Q, 实参)` |
| 无参数 | `UiIpcSendYyyRequest(Q)` |

用**复合字面量**而不是「先声明局部变量再传 &」是有原因的：很多调用点位于
`case` 标签之后，C 不允许在标签后直接声明变量，而复合字面量是表达式，任何语句位置都合法。

折叠脚本 `tools/fold_requests.py`（已清理）会先从封装体里反推「字段 ← 形参」的对应关系，
只处理 1:1 直传（允许一层强制转换）的封装，其余列出来人工处理；本次 39 个全部满足。

删除文件后要同步三处，否则会编译失败或留下陈旧产物：
1. `ui/product/rg26c/sources.cmake` 里删掉对应条目；
2. 依赖它间接拿到枚举的文件（如 `ipc/interop.c`）要显式 `#include "ui/ipc/protocol/protocol.h"`；
3. WSL 镜像不会自动删除文件，要手动 `rm` 掉，`tools/diff_rg26c.sh`（已清理）的 `FILES` 清单也要同步。

### 9.16 三条未知报文的现场诊断

三处协议分歧无法从代码判断（两边的协议副本都是各自产品验证过的）。为此在
`ipc/interop.c` 里加了探针：真机收到这 3 条时打印载荷原始字节。

```
[RG26C-PROBE] GNSS_DATA payloadLen=31 payload=01 0C 03 00 00 00 00 0C 24 FE 40 ...
```

- **GNSS_DATA**（31 字节，两边同长不同序）→ 探针能打出来，因为校验层放行；
- **SELF_TEST / PERIPHERAL_REAL_TIME**（长度不符）→ 校验层会先拒收，
  这时看的是共享层的 `[IPC][DROP] invalid queued message type:... receivedBytes:...`，
  `receivedBytes - 4 - 18` 就是载荷长度。

拿到原始字节后用 `tools/decode_probe.py`（已清理，按下方规则重建即可）解码，它会把同一串字节按**两种解释**
分别展开，并用「经纬度是否在合理区间」这类检查告诉你哪边更可能正确：

```bash
python3 tools/decode_probe.py GNSS_DATA "01 0C 03 00 00 ..."
python3 tools/decode_probe.py SELF_TEST "01 02 02 00 00 00 00 00"
python3 tools/decode_probe.py PERIPHERAL_REAL_TIME "37 01 03"
```

实测（模拟器按共享层顺序发出的一组 GNSS 数据）：

```
[共享层顺序]   lon=116.3975  lat=39.9087  alt=45.5      -> 4/4 项合理
[RG26C 顺序]   lon=4.2e-45   lat=-5.4e+37  alt=9.0e-44  -> 2/4 项合理
结论倾向：共享层顺序正确
```

其中 2/4 是 `valid` 和 `satNum` —— 两种解释共用这两个字段，所以「合理项数」
天然从 2 起算，不是误判。

`tools/test_decode.sh` 是解码器的自测脚本（5 组样例，覆盖三种报文和各自的两种形态）。

### 9.17 协议副本的最终归宿

`protocol/` 下原有 4 个副本头（133 个类型），逐轮收缩的过程：

| 文件 | 处理 |
| --- | --- |
| `ipcMsgQue4UiTypeRequest.h` | 已删除（迁移完请求类型后已无人 include） |
| `ipcMsgQue4UiTypeResponse.h` | 已删除（3 个响应类型全部迁到共享层，4 处 include 清空） |
| `ipcMsgQue4UiTypeCommon.h` | 曾保留（报文头等基础类型），最终随最后 3 条报文一起删除 |
| `ipcMsgQue4UiTypeNotify.h` | 曾保留（最后 3 条待确认协议的报文类型），最终一并删除 |

协议按文档定案后（见 9.3），`protocol/` 与 `ipc/` 两个目录**整体移除**，
产品侧协议类型引用数为 0。当前状态见 9.19。

顺带修了一处「放错位置」：`UI_MEDIA_PAGE_ROWS_TABLE`、`UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE`、
`UI_MEDIA_THUMB_COLUMNS` 等 5 个**界面版面宏**原先定义在协议副本里。
删掉 Response 头后 `ui_playlist_thumb.c` 拿不到它们，正好把它们搬到 `ui_playlist.h`——
协议副本只该描述报文，版面参数跟着界面走。

### 9.18 上机验收清单

收敛过程改动面很大（发送侧封装全删、接收侧 77→3 条、共享层新增 16 个事件），
真机上建议按下面顺序过一遍。每项都给了「怎么触发」和「应该看到什么」。

**基础**

- [ ] 开机进主界面，不崩溃、状态栏完整（时间 / 模式图标 / 变倍 / 电量 / 存储 / 状态图标）
- [ ] 三轴角度随设备转动实时更新（`R/P/Y`），数值单位与方向正确
- [ ] 菜单能展开 7 个图标，上下翻页正常，焦点高亮跟随

**收发链路（对应本次改动最大的部分）**

- [ ] 变倍 +/-：状态栏 `X` 值变化（走 `VIDEO_ZOOM` 事件）
- [ ] 拍照：出现拍照图标（`CAPTURE_STATUS`）
- [ ] 录像：计时走动 + 红点（`RECORD_STATUS`）
- [ ] 测距开关与倒计时：出现倒计时牌（`RANGE_COUNTDOWN`）
- [ ] 测距结果：目标距离与坐标显示（`RANGE_DATA`，本次从嵌套结构改成读扁平字段）
- [ ] 罗盘校准：进入校准后能看到得分/采样点数（`CALIBRATION_SCORE`）
- [ ] 系统设置里改语言 → 重启后语言保持（`DEVICE_INIT_CONFIG`）
- [ ] 系统设置里恢复出厂 / 格式化 → 有成功或失败提示（`RESET_RESULT` / `FORMAT_RESULT`）
- [ ] WiFi 开关 → 有反馈（`WIFI_SWITCH_RESULT`）
- [ ] 伪彩切换 → **成功时菜单项文字更新，失败时回滚原选项**（`PSEUDOCOLOR_RESULT`）
- [ ] 云台上下左右微调：按键图标有按下/抬起反馈（`PANTILT_OPERATE`）
- [ ] OLED 状态图标随主显示开关变化（`MAIN_DISPLAY_STATUS`）
- [ ] 外接电池电量图标（`BATTERY_INFO`）

**播放列表（改动最大的一块）**

- [ ] 进入播放列表：12 张缩略图按 4×3 排布，居中
- [ ] 切到表格视图：**正好 10 行**（不是 12）
- [ ] 翻页 / 返回 / 上一页 / 下一页都正常
- [ ] 删除一个文件后有提示，列表刷新
- [ ] 播放一个文件能进入播放页，退出正常
- [ ] 两种画布（1024×768 与 960×720）下缩略图尺寸一致、整体居中

**回归（另两个产品）**

- [ ] ZK1756、BS7535 各自功能正常（本次给共享层加了 16 个事件、改了 9 个共享文件，
      它们不处理新事件、默认分支忽略，但需要实测确认没有副作用）

### 9.19 收尾：原「剩余步骤」已全部完成

本节原先列着四条待办（三条卡在协议分歧的报文、协议副本、236 处调用点折叠）。
协议按《9341平台进程间通信协议》定案后全部做完，逐条对照如下。

| 原待办 | 结果 |
| --- | --- |
| `NOTIFY_PERIPHERAL_SELF_TEST_INFO`（8 vs 9 字节） | 文档 §3.7.1.3 为 9 字节（含 `reserved`），共享层正确；已迁到 `set_self_data()`，走 `UI_IPC_PRODUCT_EVENT_SELF_TEST` |
| `NOTIFY_PERIPHERAL_REAL_TIME_INFO`（3 vs 7 字节） | 文档 §3.7.1.4 为 7 字节（末位 SD 容量 F32），共享层正确；已迁到 `set_state_data()`，走 `PERIPHERAL_REALTIME` |
| `NOTIFY_GNSS_DATA`（字段顺序不同） | 文档 §3.7.6.1 为高斯坐标在前，共享层正确；已迁到 `set_gnss_data()`，走新增的 `UI_IPC_PRODUCT_EVENT_GNSS` |
| `NOTIFY_RETICLE_OVERALL_INFO` | 早已解决：`reticle[]` 只写不读，属死数据，直接让位（见 9.14） |
| 删 `protocol/ipcMsgQue4UiType*.h` 副本 | 4 个文件全删，`protocol/` 目录移除，协议类型引用 0 处 |
| 折叠 `SendMsg4Ui*` 调用点、删 `requests.c` | 51 个封装、236 处调用点全部折叠完，`requests.c` 已删除 |

收尾后的产品侧只剩：

```
business/app/ui_ipc_adapter.c   33 个产品事件的转发回调（与另两个产品同角色）
business/app/msgNotify.c        业务 setter
business/app/msgRes.c
```

`ipc/`、`protocol/` 两个目录不再存在；产品不再持有任何协议常量、报文分发或
队列管理代码。共享层经 `ui_ipc_product_port` 单向回调产品，与 ZK1756/BS7535
完全同构。

### 9.20 真机实测：两处只有上机才暴露的问题

代码侧没有已知待办。本次全部结论来自构建与 Windows 模拟器的合成报文注入，
真机行为需要用 9.18 的清单过一遍。**第一次上机就暴露了两个模拟器测不出来的
问题**，两个都不是「协议没对上」，而是编译期宏和共享层的一个越界判断，
记录如下。

重点确认三条按文档改过来的报文在 RG26C 真机上确实按新格式发：

- 自检面板 7 项状态与 SD 图标（`SELF_TEST`）
- 状态栏电量/外接电源图标与 SD 容量数字（`PERIPHERAL_REALTIME`）
- 底部定位牌：经纬度、带号、高斯 X/Y、海拔（`GNSS`）

若真机表现与预期不符，用 `tools/decode_probe.py`（已清理）把原始载荷解出来对比
（见 9.16），能立刻判断是报文格式还是产品侧解析的问题。

#### 9.20.1 所有图片都打不开：`sources.cmake` 把绝对路径宏写死了

现象：真机日志里每一个 PNG 都是同一句

```
image_decoder_get_info: File open failed: 13
```

紧跟的路径是 `A:/home/gaotao/code/uicode/assets/images/xxx.png`——**构建机的
WSL 绝对路径**，设备上当然没有这个目录。

原因是宏被定义了两遍，`sources.cmake` 那遍覆盖了兜底：

- `ui/CMakeLists.txt:508-519` 的共享逻辑本身是对的，只在 WIN32 分支
  （模拟器）才 `UI_IMAGES_PATH="A:${PRODUCT_IMAGES_DIR}/"`。
- 但 `ui/product/rg26c/sources.cmake` 的 `UI_PRODUCT_DEFINES` 里对同一个宏
  **无条件**又定义了一遍，而 `ui/CMakeLists.txt:521-523` 会把它
  `target_compile_definitions(ui_app PUBLIC ${UI_PRODUCT_DEFINES})`
  ——于是真机构建也吃到了绝对路径，`view/core/ui.h` 里的
  `#ifndef UI_IMAGES_PATH / #define UI_IMAGES_PATH "A:./assets/images/"`
  兜底永远不生效。

修法分两步：

1. 把 `sources.cmake` 里那条 `UI_IMAGES_PATH` 删掉（`UI_SIMULATOR_FONT_PATH`
   也一起删——顶层 `CMakeLists.txt` 已经给模拟器定义过，重复定义还会在
   `PRODUCT_FONTS_DIR` 不存在时展开成 `"/"`）。真机因此回落到
   `view/core/ui.h` 的 `"A:./assets/images/"`，与字体路径 `A:./assets/fonts/`
   （`platform/font.c:9` 一直写的是相对路径，所以真机字体从来没问题）一致
   ——这条旁证说明设备上确实部署着 `./assets/` 目录，缺的只是路径写法。
2. 之后又把资源目录统一搬进产品目录（§5），`product.cmake` 不再定义
   `PRODUCT_IMAGES_DIR` / `PRODUCT_FONTS_DIR`，由 `ui/CMakeLists.txt` 与顶层
   `CMakeLists.txt` 统一回落 `${PRODUCT_DIR}/images`、`${PRODUCT_DIR}/fonts`。
   此时 `ui/CMakeLists.txt` 的 WIN32 分支必须给「有 sources.cmake 但没定义
   `PRODUCT_IMAGES_DIR`」的产品兜底，否则模拟器会退回 `A:./assets/images/`
   相对路径而图片全部失效。

**教训**：凡是「共享层已经按平台分情况给了宏」的东西，产品侧的
`UI_PRODUCT_DEFINES` 就不能再无条件写一遍；`sources.cmake` 里出现的
`${CMAKE_SOURCE_DIR}` 绝对路径一律可疑。用 `tools/check_img_macro.sh`（已清理）
自查——它数 aarch64 的 `build.ninja` 里 `IMAGES_PATH` 出现几次，期望 0，
并对照打印 Windows 模拟器侧（那里应该还是绝对路径）。

#### 9.20.2 `type:33619968` 通知被整条丢弃：共享层把 4 种语言判成越界

现象：真机第一条报文就是

```
UiIpcDispatchNotification: [IPC][NOTIFY] no handler or handler failed type:33619968
```

`33619968` = `0x02010000` = `MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO`
（`ui/ipc/protocol/protocol.h`），也就是设备初始化配置。此后每秒刷的
`bty-0.png` 打不开是另一个问题（9.20.1），与此无关。

根因在共享 handler `ui/ipc/notifications/notification_system_device_handler.c`
开头那句越界检查：

```c
if(config->language >= (ROE_U8)g_app.ui.language_item.count) return ROE_FAILURE;
```

`g_app.ui.language_item.count` 是共享菜单层的语言数量，只有 **3**
（中文/英文/俄文，见 `ui/core/app_state.c`）；而 RG26C 自己有 **4** 种
（`business/app/ui_MenuContent.c` 的 `{"中文","英文","俄文","阿拉伯语"}`，
`main.c` 的 `-l NUM` 也是 0..3）。主控下发 `language=3` 是合法值，却被
判成越界，`return ROE_FAILURE` 让**整条通知**被丢弃——payload 里的卫星系统
和目视识别开关一起没了。

修法：越界时只跳过语言索引，不返回失败。

```c
/* 语言索引只影响共享菜单层（zk1756/bs7535，3 种语言），越界时记默认值就够了，
 * 不要把整条通知丢掉：payload 里还有卫星系统和目标识别开关，产品侧要靠它们。
 * RG26C 自带 4 种语言（中文/英文/俄文/阿拉伯文），主控下发 language=3 是合法值。 */
if(config->language < (ROE_U8)g_app.ui.language_item.count) {
    g_app.ui.language_item.index = config->language;
}
```

**教训**：共享 handler 里一句 `return ROE_FAILURE` 的代价是整条报文消失，
而同一个 payload 里可能还装着别的产品的字段。校验失败的字段跳过就好，
不要因为一个字段不合口味就把整条通知拒掉——尤其在「共享层不知道各产品
有几套语言」这种天然存在分歧的地方。

#### 9.20.3 这两个问题是怎么验的

模拟器测不出来的是**编译期宏**（`sources.cmake` 无条件定义）和**真机才有的
下发值**（`language=3`），所以两处都要能用别的手段复现：

- 图片路径：`tools/check_img_macro.sh`（已清理）数宏定义次数，再
  `strings bin/rg26c/rg26cUiAarch64V01c01Glibc | grep -o 'A:[^ ]*' | sort -u`
  确认二进制里只剩 `A:./assets/images/`、`A:./assets/fonts/` 这类相对路径。
  （唯一剩下的 `home/gaotao` 字符串是 LVGL 的
  `/home/gaotao/code/uicode/lvgl/src/image/lv_lodepng.c` 调试信息，与资源无关。）
- 通知被丢：模拟器 `--ipc-selftest` 里的 `sim_ipc_seed_device_init()` 会 push
  一条 `satelliteSystem=1, language=3, hotTrackSwitch=0,
  targetRecognitionSwitch=1` 的 DEVICE_INIT_CONFIG，正好踩中越界分支。
  用 `git stash push` 只回退 handler 这一个文件重跑，日志出现 1 条
  `no handler`；恢复后 0 条——因果确认。再临时在 `set_gps_index()` 打一行
  日志，能看到 `gpsMenu.mode.index=1 detectSwitch.index=0`，证明通知不只是
  没被丢，还真的写进了产品状态。

**这两个问题都不是模拟器的能力不足，而是「模拟器走的路径和真机走的路径不同」**：
模拟器给的是自己拼的绝对路径宏、自己拼的合法载荷。凡是「构建脚本里的条件分支」
和「共享层对各产品的隐含假设」，都必须单独验证，跑通模拟器证明不了。

### 9.21 资源目录统一进产品目录（`assets/` 已消失）

最初 RG26C 的图片和字体放在仓库根 `assets/`，理由是「MiSans 约 24MB，避免按
产品复制」。实际统计下来这个理由不成立：

| 产品 | `platform/font.c` 引用的字体族 | images | fonts |
| --- | --- | --- | --- |
| zk1756 | Webnar × 36 处，0 处 MiSans/Inter | 102 | 14 Webnar |
| bs7535 | Webnar × 36 处，0 处 MiSans/Inter | 102（与 zk1756 完全相同） | 14 Webnar |
| rg26c | MiSans × 48 处 + Inter × 7 处，0 处 Webnar | 187 | 8 MiSans/Inter |

也就是说 **MiSans/Inter 只有 RG26C 用**，不存在跨产品复用；而且 `assets/images`
里的 195 个文件中有 62 个无人引用、被 zk1756/bs7535 引用的 7 个 `selfItem*.png`
在它们各自 `images/` 里也都有副本。共享层（`ui/core`、`ui/ipc`、`ui/runtime`、
`ui/platform`）引用 png 名 0 个。

搬迁做法（保留 git 历史）：

```bash
git mv assets/images ui/product/rg26c/images
git mv assets/fonts  ui/product/rg26c/fonts
```

孤儿文件全部搬过去、一个不删（留着可能后续要用）。随后三处配置要同步：

1. `ui/product/rg26c/product.cmake`：删掉 `PRODUCT_FONTS_DIR` /
   `PRODUCT_IMAGES_DIR` 两行，与 ZK1756/BS7535 一样靠兜底。
2. `ui/product/rg26c/sources.cmake`：`UI_PRODUCT_DEFINES` 整个清空（见 §9.20.1）。
3. `ui/CMakeLists.txt` 的 WIN32 分支：原来只有 `if(UI_PRODUCT_HAS_SOURCES_CMAKE)`
   里面 `if(DEFINED PRODUCT_IMAGES_DIR)` 才定义宏，现在改成

   ```cmake
   if(UI_PRODUCT_HAS_SOURCES_CMAKE AND DEFINED PRODUCT_IMAGES_DIR)
       target_compile_definitions(ui_app PUBLIC UI_IMAGES_PATH="A:${PRODUCT_IMAGES_DIR}/")
   else()
       target_compile_definitions(ui_app PUBLIC UI_IMAGES_PATH="A:${PRODUCT_DIR}/images/")
   endif()
   ```

   否则 RG26C 的模拟器构建会一个宏都拿不到，退回 `A:./assets/images/`，
   而那个目录已经不在仓库根了 —— 模拟器图片会全部打不开。

**注意源码树位置和部署位置是两件事**：搬到 `ui/product/rg26c/images/` 只影响
构建期（模拟器拿绝对路径）与源码组织；真机固件里的路径仍是 `A:./assets/images/`，
设备上的部署结构不用改。

验证方式（搬完之后必须全过）：

```bash
# 这四个脚本已随 tools/ 辅助脚本清理删除，命令与期望输出保留作重建依据
bash tools/diff_rg26c.sh                    # WSL 镜像一致，不一致 0
bash tools/check_img_macro.sh               # aarch64 宏命中 0；模拟器仍是绝对路径
bash tools/warn_report.sh                   # build rc=0 / 告警总数 0
bash tools/cross_check.sh zk1756 bs7535     # 两者 rc=0
strings bin/rg26c/rg26cUiAarch64V01c01Glibc | grep -o 'A:[^ ]*' | sort -u
#   -> 只剩 A:./assets/images/、A:./assets/fonts/ 及派生文件名，无构建机绝对路径
```

再加两条模拟器截图回归（`--mock` 的 1024×768 与 960×720+1280×720 两种接法），
确认缩略图与图标都画得出来、日志里没有 `File open failed`。

### 9.22 带边条接法下，「相对父容器中心」的定位会整体漂移

第二种接法（960×720 画布 / 1280×720 底层）让主界面内容区从 768 变成 672
（见 §6.1 与 `UI_TOP_BUTTON_BOTTOM_H`）。凡是挂在主界面上、用
`LV_ALIGN_RIGHT_MID` / `LEFT_MID` / `CENTER` **再加大偏移**的控件，都会跟着
父容器中心移动，而旁边用 `TOP_*` + 固定 `y` 的控件不动 —— 两者就错开了。

实际案例：菜单图标列 `ui_Menu` 用 `LV_ALIGN_TOP_RIGHT` + 固定 `y=125`，
两种接法位置完全一样；而「图像模式」说明标签 `ui_IconExplanation` 原来写死

```c
lv_obj_set_align(ui_IconExplanation, LV_ALIGN_RIGHT_MID);
lv_obj_set_y(ui_IconExplanation, -180);   /* 相对父容器中心，不是相对顶部 */
```

于是全屏时中心在 `768/2 - 180 = 204`，带边条时变成 `672/2 - 180 = 156`，
比菜单第一项图标（中心约 202）高出 48。

修法是**按实际父高补偿，让绝对位置始终以 1024×768 设计稿为准**
（`ui_Initial_interface.c`）：

```c
#define UI_ICON_EXPLAIN_CENTER_Y 204
const lv_coord_t parent_h = (args.res_is_same != 1)
                                ? (lv_coord_t)args.set_h_res - UI_TOP_BUTTON_BOTTOM_H
                                : (lv_coord_t)args.set_h_res;
lv_obj_set_y(ui_IconExplanation, UI_ICON_EXPLAIN_CENTER_Y - parent_h / 2);
```

全屏时恰好退化为原来的 `-180`，所以原设计一个像素都没动。

**排查这类问题的顺序**：先看「没动的那一个」用的是什么对齐方式。
这里菜单没动、标签动了，说明问题在标签而不在菜单。同一屏里
`ui_LocalCoord` 用 `BOTTOM_MID` 是刻意贴底、本就该跟着让位，不要一起改。

验证：两种接法各截一张菜单打开态（`--ipc-menu`），在标签左边框同一列扫
青色像素行，全屏与带边条都得到 185..217，菜单图标边框也都是 179/180/223/224。

### 9.23 图片目录可以像字体目录一样用参数指定（`-i/--imagepath`）

**起因**：BS7535 的界面尺寸是 ZK1756 的 ×1.25，但两个产品的 `images/` 目录
内容完全相同，真机上又都部署在同一路径 `./assets/images/`。于是 BS7535 的
容器放大了、图标没放大，视觉上与 ZK1756 不一致。要给它单独一套图，就需要
图片目录能像字体目录（`-f/--fontpath`）一样在启动时指定。

**难点**：图片路径是**编译期字符串拼接**——

```c
lv_image_set_src(obj, IMAGES_PATH "SD.png");   /* 宏 + 字面量，必须是编译期常量 */
```

这种写法没法直接换成运行期变量。全工程有 85（zk1756）/ 85（bs7535）/ 304（rg26c）
处拼接，另外还有 28 处把拼接结果当作**静态初始化**的菜单图标表
（`business/menu/model/subpages.c` 的 `.icon = IMAGES_PATH "menu1-1.png"`），
逐个改调用点代价很大。

**做法**：不改任何调用点，改为包装 LVGL stdio（`A:`）驱动的 `open` 回调。
新增共享文件 `ui/platform/image_path.c`：

```c
void ui_image_path_init(const char * path)   /* lv_init() 之后、加载图片之前调用一次 */
{
    ui_images_set_path(path);
    lv_fs_drv_t * drv = lv_fs_get_drv(LV_FS_STDIO_LETTER);  /* 公开 API */
    g_orig_open = drv->open_cb;
    drv->open_cb = image_open_redirect;                       /* 包一层重定向 */
}
```

重定向只命中路径里含 `images/` 的请求，取最后一段文件名拼到新目录：

| 原路径 | 传入 `-i ./assets/images_bs7535/` 后 |
| --- | --- |
| `./assets/images/SD.png`（真机） | `./assets/images_bs7535/SD.png` |
| `D:/.../ui/product/bs7535/images/SD.png`（模拟器） | `./assets/images_bs7535/SD.png` |
| `./assets/fonts/Webnar-*.ttf` | 不变（不含 `images/`） |

字体路径不受影响；不传参数时钩子虽然装了，但 `g_images_path` 为空，
所有请求原样放行，**行为与原来完全一致**。

**用法**（三个产品的真机 `main.c` 与模拟器都支持）：

```bash
# 真机
./bs7535Ui -f /mnt/data/app/assets/fonts/ -i /mnt/data/app/assets/images_bs7535/
# 模拟器
bin/bs7535/bs7535UiAarch64V01c01Glibc.exe --imagepath ui/product/bs7535/images
```

`AppArgs` 新增 `images_path`（默认 `NULL`），`ui/CMakeLists.txt` 把
`platform/image_path.c` 无条件编进共享层。

**验证方式**（不用肉眼猜）：

```bash
# 指向空目录：应当全部 File open failed，证明重定向确实生效
... --imagepath .dsh-tmp/empty_images   # 实测 176 条 File open failed
# 指向真实目录：0 条失败，界面正常
# 不传参数：0 条失败，且无 "image directory overridden" 日志
```

> 注意 `ui_image_path_init()` 必须在 `lv_init()` 之后调用——`A:` 驱动是
> `lv_init()` 里注册的，早了拿不到。三个产品的调用点都紧跟 `lv_init()`。

### 9.24 `IMAGES_PATH` 收成唯一一处定义，模拟器改走运行期路径

§9.23 之后图片路径仍有两个「定义点」：三个产品 `ui.h` 各有一份
`#ifndef UI_IMAGES_PATH / #define UI_IMAGES_PATH "A:./assets/images/"`，
`ui/CMakeLists.txt` 还给模拟器下发绝对路径宏。这次全部收拢：

```c
/* ui/platform/image_path.h —— 全工程唯一一处 */
#ifndef IMAGES_PATH
#define IMAGES_PATH "A:./assets/images/"
#endif
```

- 三个产品的 `ui.h` 删掉本地宏块，只保留 `#include "ui/platform/image_path.h"`。
- `ui/CMakeLists.txt` 的 WIN32 分支不再定义 `UI_IMAGES_PATH`（整段删除）。
- 顶层 `CMakeLists.txt` 新增 `UI_SIMULATOR_IMAGE_PATH="${UI_SIM_IMAGE_DIR}/"`
  （无 `PRODUCT_IMAGES_DIR` 时回落 `${PRODUCT_DIR}/images`）。
- 三产品 `simulator.c`：`.images_path = UI_SIMULATOR_IMAGE_PATH`（原来是 `NULL`），
  启动时经 §9.23 的重定向覆盖成产品目录；`-i` 仍可再覆盖。

**真机行为不变**：不传 `-i` → `images_path = NULL` → 重定向不生效 → 走宏默认值
`A:./assets/images/`，与字体 `./assets/fonts/` 对应。

**宏为什么删不掉**：几百处 `lv_image_set_src(obj, IMAGES_PATH "x.png")` 靠它做
编译期字符串拼接，另有 28 处菜单图标静态初始化表。能做到的是「只有一处定义」。

**验证**：三产品模拟器与 aarch64 均 rc=0、rg26c 告警 0；
`tools/check_img_macro.sh`（已清理）现在要求 `UI_IMAGES_PATH` 在 aarch64 **和模拟器**的
`build.ninja` 里都命中 0 次，`UI_SIMULATOR_*_PATH` 只出现在模拟器构建里；
三产品模拟器不传 `-i` 截图均正常（0 条 `File open failed`），
日志里各有 `[IMG] image directory overridden: <产品目录>/images/`。

### 9.25 按键输入层收敛：三产品共用 indev，差异只剩一张键位表

RG26C 原先带一份自己的 `platform/indev.c`（153 行），因为「3 键 vs 共享的 4 键」
而设 `UI_USE_SHARED_INDEV OFF`。逐行对比后发现，两份文件除了键表，其余
（group 创建、read 回调、取键清零、simulate、deinit）**完全等价**——
共享版反而更健壮（有空指针检查、重复 init 会先 deinit），RG26C 版没有。

**三产品的 IPC 按键协议本来就是一致的**：`0=UP 1=DOWN 4=ENTER`，只是各自
把协议码映射到不同下标的序号数组，再各自翻译成 LVGL 键。真正该收敛的是
「协议码 → 逻辑键」这一层，而不是再抄一份 3 键版。

#### 做法

共享层 `ui/platform/lv_port_indev.{c,h}` 提供实现 + 一个配置入口：

```c
typedef struct { uint8_t slot; uint32_t key; } UiKeypadKey;   /* slot=序号 key=LVGL 键 */
typedef struct {
    const UiKeypadKey * keys;      /* 键表 */
    uint8_t key_count;             /* 键数，同时决定序号数组大小 */
    const uint8_t * ipc_slots;     /* 协议码 -> 序号，未定义填 0xFF */
    uint8_t ipc_code_count;
} UiKeypadConfig;

void ui_keypad_config(const UiKeypadConfig * config);  /* init 之前调用 */
void ui_keypad_inject_ipc(uint8_t code);               /* IPC 通知的统一入口 */
```

每个产品只剩一份 `business/app/ui_keymap.c`：

| 产品 | 键数 | 序号含义 | `ipc_slots`（协议码 0..4） |
| --- | --- | --- | --- |
| rg26c | 3 | 0=ENTER 1=UP 2=DOWN | `{1, 2, X, X, 0}` |
| zk1756 / bs7535 | 4 | 0=UP 1=ENTER 2=DOWN 3=ESC | `{0, 2, X, X, 1}` |

`ui_init()` 里统一一行：

```c
ui_keypad_config(ui_keymap_get());
lv_port_indev_init();
```

原先散落的直写全部改成走接口：

- `rg26c/msgNotify.c:set_button_data()` → `ui_keypad_inject_ipc(code)`，并删掉
  它定义的 `g_my_keypad_btn_points[3]`。
- `zk1756/bs7535/ui_ipc_adapter.c:on_key_event()` → `ui_keypad_inject_ipc()`；
  `on_main_menu()` 的 ESC → `lv_port_indev_simulate_key(3)`。
- 三产品 `ui.h` 的 `extern uint8_t g_my_keypad_btn_points[]` 全部删除。
- 删除 `rg26c/platform/indev.{c,h}`、`sources.cmake` 的 `UI_USE_SHARED_INDEV OFF`。

#### 三个实现细节

1. **序号数组收进共享层**（`static uint8_t g_keypad_slots[4]`），不再暴露全局符号，
   从根上消除 `[3]`/`[4]` 的尺寸冲突。
2. **`ui_keypad_inject_ipc()` 必须挡掉 0xFF 哨兵**。协议码 2/3 未定义，表里填 0xFF；
   第一版没挡，会把 255 当下标越界写。现在 `slot >= g_key_count` 直接返回。
3. **取键时按 slot 查表，不假设键表有序**，也不要求 slot 连续。「无按键」用私有
   哨兵 `0xFFFFFFFF`，不能占用 LVGL 的合法键值（`LV_KEY_HOME=2` 等都是有效键，
   LVGL 也没有 `LV_KEY_COUNT`）。

#### 验证

三产品模拟器 + aarch64 均 rc=0、rg26c 告警 0。行为逐条实测（不是只看编译）：

| 用例 | 结果 |
| --- | --- |
| rg26c `--keys 2,0` | 焦点到 2026 → 编辑态，上下箭头出现 |
| rg26c 真实鼠标 `222,729;134,729` | 同上（这条是当初焦点被摘的坑，见 §6.2.2） |
| rg26c `--keys 2,2,2,0` | `final index:3 state:1`，焦点在「30」且可编辑 |
| zk1756 / bs7535 ENTER + 两次 DOWN | 菜单弹出，焦点从第 1 项走到第 3 项 |
| rg26c `--ipc-selftest` | 含 KEY_EVENT 在内的通知全部正常 |

> **教训**：验证按键改动一定要重建二进制再跑。本次中途出现过「第二次点击无效」，
> 用 `git stash` 对比基线后才发现跑的是旧产物，不是回归。`git stash` 是判断
> 「是不是我改坏的」最快的办法。

### 9.26 子菜单返回后出现两个焦点：`ui_MP1I[]` 的下标不是常量

现象：菜单里从「电子罗盘」进入二级菜单，选「返回」，回来后**罗盘图标和它旁边
的图标同时高亮**，看起来像有两个焦点。

#### 根因

`ui_MP1I[]` 只是「当前机型有哪些菜单图标」的一张**紧凑列表**，下标含义随主控
上报的外设清单变化。`msgNotify.c:set_perpheral_data()` 里有两套映射：

| `gnssCount` | `ui_MP1I[3]` | `ui_MP1I[4]` | `IMAGE_COUNT` |
| --- | --- | --- | --- |
| == 1 | `ui_MP1I4`（卫星定位） | `ui_MP1I5`（电子罗盘） | 12 |
| != 1 | `ui_MP1I5`（电子罗盘） | `ui_MP1I7`（设置） | 11 |

而 10 个子菜单的「返回」分支全都硬编码了 `lv_group_focus_obj(ui_MP1I[K])`：

| 子菜单 | 返回分支 | 原写法 | 焦点落到 |
| --- | --- | --- | --- |
| `ui_MenuContent_1`（图像模式） | 233 | `ui_MP1I[0]` | 图像模式 ✅ |
| `ui_MenuContent_2`（可见光） | 422 | `ui_MP1I[1]` | 可见光 ✅ |
| `ui_MenuContent_3`（红外） | 579 | `ui_MP1I[2]` | 红外 ✅ |
| `ui_MenuContent_4`（卫星定位） | 904 | `ui_MP1I[3]` | **无 GNSS 时是罗盘** ❌ |
| `ui_MenuContent_5`（电子罗盘） | 1112 | `ui_MP1I[4]` | **无 GNSS 时是设置** ❌ |
| `ui_MenuContent_7`（设置） | 1398 | `ui_MP1I[5]` | **无 GNSS 时是伪彩** ❌ |
| 其余 4 处 | … | `[6] [8] [9] [10]` | 同样错位 ❌ |

无 GNSS 机型上：罗盘在 `ui_MP1I[3]`，返回却去聚焦 `ui_MP1I[4]`（设置）。
**罗盘图标停在 `modecompass-2.png`（它打开子菜单时自己点亮的），焦点却给了设置**
→ 两个图标同时是亮的。

配套的 `ui_playlist.c` 退出播放列表时写的是 `lv_group_focus_obj(ui_MP1I[7])`
（本意是「回放」），同样错位。

> 为什么不是「group 同时聚焦两个对象」：LVGL 的 group 只有一个 `obj_focus`，
> 不可能。两个亮点来自**两个对象各自停在「选中」样式**上——菜单图标靠
> `-2.png` 图 + `recolor_opa` 表达选中，而「复位」只由 DEFOCUSED 事件驱动
> （`ui_event_MP1I*` 里换回 `-1.png`）。焦点对象错了，原来那个图标就再也
> 收不到 DEFOCUSED，于是永远亮着。

#### 修法

把目标从「数组下标」改成「图标控件指针」——`ui_MP1I5` 永远是罗盘，
`ui_MP1I10` 永远是回放，与外设清单无关：

```c
/* 不要用 ui_MP1I[下标]：下标映射随 gnssCount 变，见 msgNotify.c set_perpheral_data */
lv_group_focus_obj(ui_MP1I5);
```

10 个子菜单的返回分支 + `ui_display_menu()` 的两处 `lv_group_remove_obj()` +
`ui_playlist.c` 的退出回焦，全部一起改。`ui_MP1I[]` 只在三处仍按下标使用，
且都是**遍历**（建 group、重排位置、清空），不涉及具体图标的语义。

#### 复现与验证

模拟器加了 `--no-gnss`（外设清单里去掉 GNSS），才能复现下标前移：

```bash
# 有 GNSS：3×DOWN 到罗盘 → ENTER → 5×DOWN 到「返回」→ ENTER
rg26cUi...exe --ipc-menu --keys 2,2,2,0,2,2,2,2,2,0
# 无 GNSS：先去掉了 GPS 图标，2×DOWN 就到罗盘
rg26cUi...exe --ipc-menu --no-gnss --keys 2,2,0,2,2,2,2,2,0
```

`--keys` 跑完会打一条不变量日志（`simulator.c`）：

```
[SIM][FOCUS] menu_state:0 focused:1 hot_icons:1 last_hot:3
```

`hot_icons` = 停在 `*-2.png` 的图标个数，**必须恒为 1**（菜单打开时）或 0
（菜单关闭时）；`focused` = 那个高亮图标是否正是 group 焦点。修复前是
`focused:0 hot_icons:2`，修复后 `focused:1 hot_icons:1`。

| 用例 | 修复前 | 修复后 |
| --- | --- | --- |
| 有 GNSS 返回 | `icon[4]` 亮且聚焦 ✅ | 同（本来就对） |
| 无 GNSS 返回 | `icon[3]` 亮、`icon[4]` 也亮，焦点在 `icon[4]` ❌ | `icon[3]` 亮且聚焦 ✅ |

三产品 aarch64 构建 rc=0、rg26c 告警 0、`diff_rg26c.sh`（已清理）不一致 0。

> **教训**：`ui_MP1I[]` 这类「按外设动态拼出来的紧凑列表」，下标**不是稳定的
> 身份**。任何「我知道第 3 个是罗盘」的硬编码都会在另一种外设组合下错位，
> 而且错得很安静——编译没问题，只有实际少一个外设的机型才会露出来。
> 需要指向某个具体图标时，用它的控件指针（`ui_MP1I5`），不要用下标。

### 9.27 发送层重写：76 个函数收成两个宏，组帧只剩一处边界检查

发送侧原来是五层转发 + 93 个手写包装函数，每加一个消息要动三个文件。
本次重写**不改线上格式**，只改代码形态。

#### 组帧器

`request_sender.c` 现在只有一个入口：

```c
ROE_S32 ui_ipc_send(ROE_S32 msg_queue_id, ROE_SL msgType,
                    const void * payload, ROE_SIZE payload_size,
                    const ROE_S8 * const * strings, ROE_U8 string_count);
```

配套一个静态工具，**全部边界检查只在这一处**：

```c
static ROE_S32 frame_append(UiIpcRawData * raw, ROE_SIZE * used, const void * src, ROE_SIZE len)
{
    if(len == 0) return ROE_SUCCESS;
    if(src == NULL || *used > sizeof(raw->data) || len > sizeof(raw->data) - *used) return ROE_FAILURE;
    memcpy(raw->data + *used, src, len);
    *used += len;
    return ROE_SUCCESS;
}
```

被删掉的旧结构：`set_msg_header4_ui()` / `fill_msg4_ui_transmission()` /
`fill_extendstring_to_msg()` / `UiIpcSendRawMessage()` / `UiIpcSendMessage()` /
`UiIpcSendRequest()`，以及 `request_internal.h` 里的 `UiIpcStringList`、
`UiIpcRequestBuildParams`、`UI_MAX_EXTEND_STRING_NUM`。

> 旧设计最难读的地方：这些函数的**返回值既是长度又是错误码**，调用方要拿
> `< 0` 判错、拿正数当偏移继续写，四层都这样。现在 `used` 始终等于已写字节数，
> 成功/失败单独返回。

#### 包装函数 → 已升级为 X-Macro（见 §9.28）

本小节最初用 `UI_IPC_DEFINE_REQUEST` / `UI_IPC_DEFINE_EMPTY_REQUEST` 两个宏
分散在 6 个 .c 里生成包装函数；随后改为**单一清单驱动**，见下一节。
结论不变的是：**函数签名与手写时完全一致，调用点一行未改，类型检查保留**。

#### 顺手修掉的三处

1. **`concreteMsgType` 两种算法统一**。发送侧 `protocol.h:333` 取低 8 位，
   校验侧原来是 `msgType - base_type`。因为 `MSG_4_REQ_RES_INIT = 0x03000000`
   低 24 位为 0，两者一直等价，但**靠巧合成立**。校验器现在直接调
   `ui_ipc_concrete_type()`，「低 8 位」成为唯一定义。
2. **空字符串段的线上格式修正**。旧实现空串只发 1 个长度字节 `0`；而接收侧
   `validate_length_prefixed_strings` 要求每条长度 ≥ 1，即**旧代码发的空串对端必拒**。
   现在统一发 `01 00`。非空串的字节完全不变。
3. **`gettimeofday()` 失败不再丢消息**。时间戳不参与任何校验逻辑，失败填 `{0,0}` 继续发。
   另给 `msgsnd` 失败补上 `errno`（`EAGAIN` 队列满 / `EIDRM` 队列被删，处置完全不同）。

> 注意第 2 点是**有意的行为变更**，不是字节级等价。目前只有删除/播放媒体文件
> 用字符串段，文件名不会为空，实际无影响。

#### Windows 桩

`ui/CMakeLists.txt:115-120` 在 WIN32 下用 `platform/windows/windows_ipc_stub.c`
**顶替** `request_sender.c`，所以桩必须导出 `ui_ipc_send`（原来是 `UiIpcSendRequest`）。
只改真实实现不改桩 → 模拟器全部 93 个符号链接失败。

#### 验证

新增 `tools/tests/ipc_frame/frame_format_test.c`（WSL 跑，**已入库**，入口是同级 `run.sh`），把 `msgsnd` 用宏拦下来，
抓出组好的帧与按协议手工计算的期望字节逐段比较，不连真队列、不依赖 LVGL 运行时：

```
24 项组帧断言 ALL PASSED   —— 定长 / 无载荷 / 字符串段 / 空串 /
                              254 与 255 字节文件名边界 / 各类非法输入 / msgsnd 失败传播
18 个协议类型 concreteMsgType 新旧算法 mismatches: 0
校验器：合法帧接受、篡改 concreteMsgType 拒绝、篡改 version 拒绝
```

三产品 aarch64 构建 rc=0、rg26c 告警 0、模拟器 `--ipc-selftest` 全量通知注入正常、
`--ipc-menu` 焦点不变量仍是 `focused:1 hot_icons:1`。

> **教训**：「宏生成函数」值不值，取决于调用点改不改。这次保留签名 → 零调用点改动 +
> 保留类型检查，收益全拿；如果图省事改成 `ui_ipc_request(id, void*)` 的表驱动入口，
> 几百处调用点要改，还丢了编译期类型安全，不划算。

### 9.28 再进一步：X-Macro 单一清单，表驱动与类型安全兼得

§9.27 留下的问题：93 条请求的定义散在 6 个 .c 里，`MSG_4_REQ_RES_VIDEO_ZOOM`
和 `sizeof(UiRequestAdjustVideoZoom)` 是**两处独立书写**，写岔没人拦；而且协议
描述不是数据，没法遍历导出给主控核对。

直接换纯表驱动（`ui_ipc_request(id, const void*)`）能解决这两点，但代价是
**传错指针从编译错误变成静默发出内容错误的合法报文**——不崩、不告警、协议校验
全过，只是行为不对。三产品 400 多处调用点全靠人保证 id 与指针配对，不划算。

#### 做法：一份清单，包含四次

`ui/ipc/requests/request_list.h`（**故意没有 include guard**）是唯一真相：

```c
UI_REQ(VideoZoom, MSG_4_REQ_RES_VIDEO_ZOOM, 0, UiRequestAdjustVideoZoom)
UI_REQ_EMPTY(Shutdown, MSG_4_REQ_RES_SHUTDOWN)
UI_REQ_VAR(PlayMediaFile, MSG_4_REQ_RES_PLAY_MEDIA_FILE)
UI_REQ(CameraExposure, MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST, UI_IPC_REQF_VALIDATE, UiRequestAdjustCameraExposure)
UI_REQ(PlayAdjacentMediaFile, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, UI_IPC_REQF_VALUE_ARG, ROE_U8)
```

93 条 = 60 定长 + 31 无载荷 + 2 变长。四处包含各生成一样东西：

| 文件 | 生成内容 |
| --- | --- |
| `request_sender.h` | 93 个函数**声明** + `UiIpcRequestId` 枚举 |
| `request_definitions.c` | 91 个函数**定义**（只有 2 个变长函数手写） |
| `request_table.c` | `g_request_desc[]` 描述表 + 名字表 + `ui_ipc_request()` |
| `tools/tests/ipc_frame/request_table_test.c` | 完整性断言 |

```c
#define UI_REQ(name, msgType, flags, PayloadType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 q, UI_IPC_CAT(UI_IPC_ARG_, flags)(PayloadType));
#define UI_REQ_EMPTY(name, msgType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 q);
#define UI_REQ_VAR(name, msgType)                 /* 变长，声明与定义都手写 */
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
```

**新增一种请求现在只改一行**：清单加一条，声明、定义、描述表自动跟上。

#### 为什么不能只留一个 CUSTOM：一个参数不能装两个语义

最初把 8 个手写函数统一写成 `UI_REQ_CUSTOM(name, msgType, size)`，结果
「载荷大小」和「是否手写」被压进了同一个参数：

- 定长的 `CameraExposure` / `RecordMediaFile` / `InfraredManualRemoveBadPixel` /
  `InfraredSdNuc` / `GetMediaFileList` 写 `sizeof(...)`；
- 变长的 `DeleteMediaFile` / `PlayMediaFile` 写 `0`；
- **`PlayAdjacentMediaFile` 是定长 1 字节，却跟着写了 `0`**——错的就是这一类。

于是「size 为 0」同时表示「变长」和「我写错了」，读的人无法区分。
中途曾改成五类（FIXED / EMPTY / CHECKED / VALUE / STRING），但那是把
「载荷形态」和「函数怎么写」混在一起了：**带校验的、按值传参的，载荷都是定长**。
最终只保留三类，差别用 flags 表达：

| 宏 | 载荷 | 函数 | 描述表大小 |
| --- | --- | --- | --- |
| `UI_REQ` | 定长 | 生成 | `sizeof(类型)` |
| `UI_REQ_EMPTY` | 无 | 生成 | 0 |
| `UI_REQ_VAR` | 变长文件名 | 手写 | 0（发送时才知道） |

flags（定义在 `request_internal.h`，**必须是纯十进制数字**，因为要拼进宏名）：

- `UI_IPC_REQF_VALIDATE`：组帧前先调手写的 `ui_ipc_validate_<name>(const void *)`，
  校验不过返回 `ROE_FAILURE`，一帧都不发；
- `UI_IPC_REQF_VALUE_ARG`：具名函数参数按值传递（历史签名），组帧时取局部变量地址。

于是 `CameraExposure` 只是「定长 + 需要校验」，`PlayAdjacentMediaFile` 只是
「定长 + 按值传参」，都不必手写组帧壳。**手写函数从 8 个降到 2 个**（两个变长的），
另外保留 5 个纯校验函数——校验是业务规则，本来就该写在业务 `.c` 里。

生成器靠 `UI_IPC_CAT(a,b)` 间接展开再拼接宏名。直接写 `UI_IPC_ARG_##flags`
会得到 `UI_IPC_ARG_UI_IPC_REQF_VALIDATE`（不展开），写成 `0x01u` 又会得到
`UI_IPC_ARG_0x01u`（非法标识符），这两个坑都踩过。

描述表是 `{msgType, payloadSize, kind, flags}`；`ui_ipc_request()` 只拒绝 `UI_IPC_REQ_VAR`，
因为变长载荷不是一个 `const void *` 能描述的。带校验的定长项走表驱动入口时不重复
业务规则，需要校验就用具名函数。

#### 文件变动

- 新增 `request_list.h`、`request_definitions.c`、`request_table.c`
- 删除 `request_system_video_network.c` / `request_video_peripheral_system.c` /
  `request_user_config.c` / `request_reticle.c`（内容已全部由清单生成）
- `request_queries_operations.c` 只剩 4 个纯校验函数（不组帧）
- `request_media.c` 剩 1 个校验函数 + 2 个变长发送函数
- `request_internal.h` 是 `ui_ipc_send()` 声明 + `UI_IPC_REQF_*` 常量
- `ui/CMakeLists.txt:38-43` 源文件清单同步；`request_list.h` 加进头文件列表，
  否则 IDE 不索引、改清单不触发重编

#### 验证

`tools/gen_request_list.py`（已清理）从旧宏机械生成清单，避免手抄 93 条出错；随后用脚本
比对「原头文件 93 个声明」与「清单 93 条」，**双向差集为空**。

`tools/tests/ipc_frame/frame_format_test.c` 现在跑三组：

```
44 项组帧断言 ALL PASSED（表驱动与具名函数字节完全一致、VAR 被拒且未发送；
             生成的组帧壳仍调用业务校验：合法值发一帧、非法值与 NULL 一帧不发；
             按值传参的线上字节与旧手写版一致）
93 条描述表：无空洞、类型码全在请求区间、无重复、抽样 sizeof 正确；
             三类条数 fixed=60 empty=31 var=2，其中 5 个带校验、1 个按值传参
18 个协议类型 concreteMsgType 新旧算法 mismatches: 0 + 校验器行为
```

三产品 aarch64 rc=0、rg26c 告警 0、模拟器 `--ipc-selftest` 与 `--ipc-menu`
焦点不变量 `focused:1 hot_icons:1` 均不变。

> **取舍记录**：X-Macro 的成本是「同一文件被包含多次」这个技巧需要注释解释，
> 否则后人看着会懵；`request_list.h` 顶部已写明用法。换来的是协议描述变成
> 一份可遍历的数据 + 类型码与 sizeof 不可能写岔 + 保留编译期类型安全 +
> 400 多处调用点零改动。纯表驱动只拿到前两项，代价是最后一项，故未采用。
