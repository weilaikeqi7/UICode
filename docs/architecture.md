# 多产品嵌入式 UI 工程架构说明（`zk1756` / `bs7535` / `rg26c`）

本工程采用 **C11 + LVGL 9.6 + FreeType** 构建，支持 **`zk1756`**（1024×768）、**`bs7535`**（1280×1024，1.25× 缩放）与 **`rg26c`**（1024×768 全屏 / 960×720@1280×720 带硬件按键边条）三款产品。三款产品共享同一套 **9341 IPC 协议**、基础平台抽象与公共 UI 工具包，各产品界面与业务逻辑在 `ui/products/<product>/` 下平级完全独立。

---

## 1. 四层单向依赖架构

```text
Layer 4: 产品层 (ui/products/{zk1756, bs7535, rg26c}/)
   │  三产品平级独立：state/ + views/ + features/ + ipc/ + resources/ + sim/
   ▼
Layer 3: 公共 UI 工具包 (ui/kit/) & 统一宿主入口 (ui/app/)
   │  font_loader / i18n / focus_mgr / popup_stack / clock_timer / media_browser / product_descriptor
   ▼
Layer 2: 纯协议 9341 IPC SDK (ui/ipc/)
   │  protocol/ + codec/ + client/ + dispatch/ + transport/（零 LVGL 依赖、零产品分支）
   ▼
Layer 1: 基础平台抽象 (ui/base/)
      roe_types / app_args / log / image_path / keypad_indev
```

- **严格单向依赖**（由 `tools/tests/arch_guard/run.py` 自动守卫）：
  - `ui/base/` 不依赖任何上层模块；
  - `ui/ipc/` 仅依赖 `ui/base/` 与标准 C/POSIX 头，**零 `lv_obj_t`、零 LVGL 头文件、零产品条件编译**；
  - `ui/kit/` 仅依赖 LVGL 与 `ui/base/`、`ui/ipc/protocol/`；
  - `ui/app/` 通过 `ui_product_descriptor_t` 多态契约驱动生命周期，不直接包含任何具体产品头文件；
  - `ui/products/<name>/` 三产品物理隔离、互不引用，修改任一产品（如 `bs7535` 后续界面定型）对另外两款产品完全零影响。

---

## 2. 目录结构

```text
cmake/                           # 构建辅助脚本：构建时间戳生成器 build_time.cmake
ui/
├── sources/
│   ├── common.txt               # 跨平台共享源码清单（CMake 与 GNU Make 共读单一真源）
│   └── platform_linux.txt       # Linux/ARM 真机附加源码清单
├── base/                        # Layer 1: 基础类型、参数、日志、图片路径、逻辑按键驱动
├── ipc/                         # Layer 2: 纯协议 9341 IPC SDK
│   ├── protocol/                # 消息号、18B 帧头、40 条通知 / 93 条请求 / 93 条响应 Wire 结构体
│   ├── codec/                   # 入站长度/字段边界校验、5 类变长解码器、统一出站组帧器
│   ├── client/                  # request_list.h X-Macro 驱动的全部 93 条出站请求发送 API
│   ├── dispatch/                # 统一强类型按需订阅表 ui_ipc_handlers_t 与单点分发器
│   └── transport/               # Linux SysV 消息队列收发、跨平台模拟器注入、线程安全环形事件队列
├── kit/                         # Layer 3a: 公共 UI 工具包
│   ├── font_loader.{h,c}        # 表驱动 FreeType 字体加载器（支持 3 级 fallback 链与统一销毁）
│   ├── i18n.{h,c}               # 统一多语言引擎（外挂 lang/*.txt + 内置多语回退 + 复数规则）
│   ├── focus_mgr.{h,c}          # 键盘焦点组事务重建器
│   ├── popup_stack.{h,c}        # 模态弹窗焦点栈
│   ├── clock_timer.{h,c}        # 跨平台线程安全本地时钟与 1 秒定时器
│   └── media_browser/           # 回放分页纯函数状态机与 TJPGD 整图 RGB888 缩略图解码器
├── app/                         # Layer 3b: 统一宿主生命周期入口
│   ├── product_descriptor.h     # 产品描述符契约
│   ├── linux_fbdev.{h,c}        # Linux FBDEV + 双缓冲旋转渲染后端
│   ├── linux_main.c             # 真机唯一 main()（非阻塞 IPC 退出与信号处理）
│   └── sim_main.c               # Windows/Linux SDL2 模拟器唯一 main()
└── products/                    # Layer 4: 三个完全平级独立的产品目录
    ├── zk1756/                  # 1024x768, 4 键, 21 项顶层菜单 + 分划板 + 回放双视图
    ├── bs7535/                  # 1280x1024 (1.25x), 4 键, 独立版式度量与字号表
    └── rg26c/                   # 1024x768 / 960x720@1280x720 双画布, 3 键, 7 槽环形菜单 + 11 功能域
```

---

## 3. CMake + GNU Make 双轨单一真源构建

每个产品的构建元数据集中于 `ui/products/<name>/product.mk` 与 `ui/products/<name>/sources.txt`，共享源码集中于 `ui/sources/{common,platform_linux}.txt`。CMake 与 GNU Make 共读同一套清单，并统一启用 `-Wall -Wextra -Werror=implicit-function-declaration -Werror=return-type` 严格零告警编译。

### 3.1 Windows SDL2 模拟器构建与运行
```powershell
# CMake + Ninja 构建指定产品（zk1756 | bs7535 | rg26c）
powershell -ExecutionPolicy Bypass -File tools/cmake_win_sim.ps1 -Product zk1756 -NoRun
powershell -ExecutionPolicy Bypass -File tools/cmake_win_sim.ps1 -Product bs7535 -NoRun
powershell -ExecutionPolicy Bypass -File tools/cmake_win_sim.ps1 -Product rg26c  -NoRun
```

### 3.2 Linux / Hi3519 AArch64 交叉编译（Docker）
```powershell
# CMake 轨交叉编译三产品
powershell -ExecutionPolicy Bypass -File tools/cmake_docker_build.ps1 -Product all

# GNU Make 轨交叉编译三产品
powershell -ExecutionPolicy Bypass -File tools/make_docker_build.ps1 -Product all
```

### 3.3 构建时间戳
每次构建都会重写 `build_time_gen.h`，其中只有一条 `UI_BUILD_TIME` 宏：

- CMake 轨：顶层 `ui_build_time` 自定义目标（`ALL`）调用 `cmake -P cmake/build_time.cmake`，产物在 `cmake-build/<平台>/<产品>/<类型>/gen/ui_build/`。Docker 轨需把 `cmake/` 一并同步进容器，`tools/cmake_docker_build.ps1` 的 `Send-Tree` 已包含。
- GNU Make 轨：`Makefile` 内 `$(UI_BUILD_TIME_HEADER): FORCE` 规则用 `printf` + `date` 生成，产物在 `make-build/<平台>/<产品>/<类型>/gen/`。

两个脚本产出的头文件格式逐字一致。`ui/base/build_info.c` 是唯一包含它的编译单元，`ui_build_info_log()` 在 `main()` 第一句打印 `[UI][BUILD] compiled at YYYY-MM-DD HH:MM:SS`（构建机本地时间，含容器时区）。由于该头每次构建都重写，重新构建必定重编这 1 个文件并重新链接，即使源码未改也会刷新时间。

---

## 4. 自动化回归测试套件

在工程根目录下可执行以下 5 套自动化验证脚本：

```powershell
python tools/tests/arch_guard/run.py      # 架构分层依赖、三产品隔离与构建清单完整性守卫
python tools/tests/ipc_sdk/run.py         # 9341 协议 93 请求 / 40 通知 / 93 响应 / 5 变长解码全量单测
python tools/tests/ui_kit/run.py          # 公共 UI 工具包（分页/i18n/字体链/焦点/弹窗/缩略图）单测
python tools/tests/product_assets/run.py  # 三产品语言包完整性与 TTF 字体链字形 cmap 100% 覆盖校验
python tools/tests/sim_regression/run.py  # 三产品模拟器 Headless 端到端 IPC / 菜单 / 回放回归测试
python tools/tests/rg26c_host/run.py      # rg26c 主控替身：TCP 扮演 9341 主控 + 控件几何/业务态基线
```

### 4.1 rg26c 主控替身测试套件（`tools/tests/rg26c_host/`）

模拟器平时只做本地回环（`sim_tx_loopback_cb` 自己把请求答掉），无法验证"主控问、UI 答"的真实往返。`--host-port <n>` 打开 `ui/app/sim_host_bridge.c` 的 TCP 桥接后，UI 的出站 IPC 全部转给控制进程，入站帧则由控制进程注入，产品侧的本地回环自动让位（`rg_sim.c` 的 `on_sim_start` 按 `sim_host_port` 判断）。

线上信封 24 字节，全小端：`magic "UIBG"(4) | kind(1) | flags(1) | op(2) | seq(4) | len(4) | total(4) | index(4)`，payload 上限 4096，出站可多片、入站必须单片。

| kind | 方向 | 语义 |
| --- | --- | --- |
| 1 | 双向 | 控制命令：HELLO/GEO_DUMP/STATE_DUMP/PING/QUIT，应答 op 置 0x8000 |
| 2 | UI→主控 | 出站 IPC：`u32 msgType` + 线上帧（含 4B dataLength） |
| 3 | 主控→UI | 入站 IPC：同上布局，先过 `ui_ipc_validate_message` 再入队 |
| 6 | UI→主控 | 入站 IPC 回执：payload[0]=1 表示已受理，否则为错误文案 |

`GEO_DUMP` 返回整棵 LVGL 树的绝对/相对坐标（`ui/app/sim_geo_dump.c`），`STATE_DUMP` 由产品 `ui_sim_hooks_t.state_json` 导业务态（菜单层级、焦点、回放、弹窗）。测试侧 `geo.py` 只把三类当硬错误——路径重复、`rx` 与父坐标不自洽、宽高为负；横向滚动列表的越界溢出属正常，只统计不判错。时钟文本会在签名里归一化（`<volatile>`），否则基线每秒必红。

无回环网络的构建机（例如 bind 被策略拒绝的沙箱）有两级降级：`--host-selftest` 在不建 socket 的前提下把信封直接塞进入站缓冲跑通控制面；`run.py --offline` 改用 `--geo-dump` 落盘校验几何基线，全套用例仍可回归。
