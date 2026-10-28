# 新增一个产品（以 RG26C 为例）

本工程用 **一套共享代码 + 每个产品一个目录** 的方式管理多个整机产品：

```
zk1756UiCode/
├── CMakeLists.txt              # -DPRODUCT=<name> 选择产品
├── lv_conf.h                   # 所有产品共用一份 LVGL 配置
├── assets/                     # 体积大的共用资源（MiSans 字体等）
├── lvgl/  freetype/            # 三方库
└── ui/
    ├── core/  ipc/  runtime/  platform/   # 共享层
    └── product/
        ├── zk1756/  bs7535/    # 已有两型
        └── rg26c/              # 本次迁入的第三型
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
set(PRODUCT_FONTS_DIR   ${CMAKE_SOURCE_DIR}/assets/fonts)
set(PRODUCT_IMAGES_DIR  ${CMAKE_SOURCE_DIR}/assets/images)
```

> `product.cmake` 在 `project()` **之前** 被 include，所以只能用 `CMAKE_SOURCE_DIR`；
> 用 `PROJECT_SOURCE_DIR` 会得到空值，路径变成 `/assets/...`，运行期所有图片都加载失败。

## 2. 提供界面 / 业务源码

`ui/CMakeLists.txt` 支持两种产品形态：

| 形态 | 判据 | 适用 |
| --- | --- | --- |
| 共享菜单架构 | 产品目录**没有** `sources.cmake` | ZK1756 / BS7535：共用菜单/播放/分划板框架，只换界面 |
| 自带清单 | 产品目录**有** `sources.cmake` | RG26C：整套界面和语义分发都是自己的 |

`rg26c/sources.cmake` 需要定义四个变量：

```cmake
set(UI_USE_SHARED_INDEV OFF)   # 自己的 3 键输入层，不用共享的 4 键
set(UI_PRODUCT_SOURCES   ...)  # .c 列表
set(UI_PRODUCT_HEADERS   ...)  # .h 列表（只影响 IDE 分组）
set(UI_PRODUCT_INCLUDE_DIRS ...)
set(UI_PRODUCT_DEFINES   ...)
```

界面代码在 `ui/product/rg26c/view/{core,components,screens}/`。这个目录原来叫
`generated/`（SquareLine 导出），现在**全部手工维护**，不要再从 SquareLine 导出
覆盖它；改名就是为了让这件事一眼看得出来。

## 3. 入口文件

每个产品目录下必须有：

- `main.c` —— 真机入口（fbdev + `ui_runtime_run_linux`），参考 `ui/product/rg26c/main.c`
- `simulator.c` —— Windows/SDL2 模拟器入口

两者都定义 `GlobalParameters global_parameters;` 和 `AppArgs app_args;`（共享层 extern 引用）。

## 4. IPC 接入方式

协议是同一份 9341 协议（`MSG_4_*` 枚举值和报文布局完全一致），所以有三条路：

1. **共享强类型 handler**（推荐，产品若与 ZK1756 语义一致）
   直接复用 `ui/ipc/notifications` 和 `ui/ipc/responses`。
2. **产品自带解析 + 原始报文钩子**（RG26C 当前方案）
   实现 `ui_ipc_raw_handler_t` 并调用 `ui_ipc_raw_handler_register()`，
   返回 `ROE_SUCCESS` 表示「我处理了」，共享派发表不再执行。
   见 `ui/ipc/raw_dispatch.h` 和 `ui/product/rg26c/ipc/interop.c`。
3. **产品端口注册**（跨产品差异的共享功能）
   - `ui_ipc_media_response_register()` —— 媒体文件列表/播放/删除/停止
   - `ui_ipc_reticle_response_register()` —— 分划板 / 武器配置 10 条响应
   - `ui_ipc_product_port_register()` —— 26 个通用产品事件

> 硬性约束：产品的 `protocol/ipcMsgQue4UiType*.h` 与共享 `ui/ipc/protocol/protocol.h`
> 定义了同名 `MSG_4_*` 枚举，**绝不能在同一个 .c 里同时 include**，否则枚举重定义。
> RG26C 的桥接层 `ipc/rg26c_bridge.c` 因此只 include `ui/core/types.h` +
> `ui/ipc/requests/request_internal.h`，参数用 `void *` 传递。

## 5. 资源存放

字体（MiSans 三款约 23MB）放在仓库根 `assets/fonts/`，不按产品复制。
界面图片按产品放：量小的放 `assets/images/`（RG26C），量大的留在产品目录
（ZK1756 / BS7535 的 `ui/product/<p>/images/`）。

`UI_IMAGES_PATH` / `IMAGES_PATH` 必须 **以 `/` 结尾** 且保留 `A:` 前缀。

## 6. 编译

```bash
# 模拟器（Windows / MinGW + SDL2）
cmake -G Ninja -DPRODUCT=rg26c -DSDL2_DIR=D:/msys64/ucrt64/lib/cmake/SDL2 -S . -B build-sim
cmake --build build-sim

# 真机（aarch64 交叉）
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=/opt/linux/x86-arm/aarch64-v01c01-linux-gnu-gcc/bin/aarch64-v01c01-linux-gnu-gcc \
      -DPRODUCT=rg26c -S . -B build-arm
cmake --build build-arm
```

产物固定输出到 `bin/<product>/<PRODUCT_TARGET>`（Windows 为 `.exe`）。

## 6.1 画布尺寸的两种接法（RG26C）

`-W/-H` 传的是**画布尺寸**，不是屏幕尺寸。运行期拿它和 `/dev/fb0` 实际上报值比较，
结果存进 `args.res_is_same`，全部版面差异都由这一个标志驱动：

| 接法 | 传入画布 | 底层 fb | `res_is_same` | 版面 |
| --- | --- | --- | --- | --- |
| 一 | 1024×768 | 1024×768 | 1 | 整屏铺满，不画按键边条 |
| 二 | 960×720 | 1280×768 | 0 | 界面按 960×720 布局；多出的 320×48 由 `ui_top_button` 画左右竖条（各 160 宽）+ 底部 48 高横条放硬件按键 |

`res_is_same != 1` 时具体做的四件事：

1. 四个 screen 的容器高度用 `set_h_res - 48`，给底部横条让位（`ui_Initial_interface` / `ui_Playback_list` / `ui_self` / `ui_Video_playback`）；
2. `ui_top_button_init()` 才会被调用，创建左右竖条与底部横条；
3. 录制角标 `ui_Record` 的 x 从 10 挪到 170，躲开左侧竖条；
4. 按键/云台/OLED 状态图标改画在底部横条上（`msgNotify.c` 里四处 `res_is_same` 判断）。

边条尺寸不再是写死的 960/720/160，改为跟随画布推导：

```c
int32_t side_w = ((int32_t)args.get_w_res - (int32_t)args.set_w_res) / 2;  /* 1280-960 -> 160 */
lv_obj_set_width(ui_Bottom_Button, (int)args.set_w_res);
lv_obj_set_height(ui_Left_Button,  (int)args.set_h_res);
```

模拟器默认让底层等于画布（接法一）。要复现接法二：

```bash
bin/rg26c/rg26cUiAarch64V01c01Glibc.exe -W 960 -H 720 -fb 1280x768
```

参考图：`tools/screenshots/rg26c-1024x768-fullscreen.png`（接法一）、
`tools/screenshots/rg26c-960x720-framed-1280x768.png`（接法二）。

## 7. 迁入时最容易踩的坑

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| 所有图片/字体加载失败，`File open failed: 13` | 宏路径以 `PROJECT_SOURCE_DIR` 拼接 | 改用 `CMAKE_SOURCE_DIR` |
| `enum redeclaration MSG_4_*` | 共享与产品协议头同 TU | 桥接层不要 include 产品枚举头 |
| `undefined reference to UiIpcHandleResponseWeapon*` | 共享派发表引用了产品实现 | 走产品端口注册（见 4.3） |
| `undefined reference to playback_bridge_*` | 同上 | 走 `ui_ipc_media_response_register()` |
| `g_my_keypad_btn_points` 尺寸冲突 | 共享 indev 是 `[4]`，产品是 `[3]` | 产品设 `UI_USE_SHARED_INDEV OFF` |
| `struct tm` 不完整类型（仅交叉编译报） | 老代码靠 musl/glibc 头间接包含 | 显式 `#include <time.h>` |
| LVGL 9.2 生成代码在 9.6 下报 API 不存在 | API 改名 | `lv_disp_set_theme`→`lv_display_set_theme` 等 |
| `lv_obj_add_flag` 等报 deprecated | 9.6 提供了专用 setter，语义不变 | 已全部迁移，见 8 节 |
| `comparison of integer expressions of different signedness` | 老业务代码用 `int i` 比 `uint32_t` 计数 | 把计数侧 `(int)` 转换，见 8 节 |
| 时间/倒计时显示成 `255` | `uint8_t` 做 `-= 1` 后判 `< 0`，永不成立 | 改成显式回绕，见 8 节 |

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
