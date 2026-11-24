# RG26C 9341 主控模拟器与全功能几何测试 —— 进度与跨机接力清单

- **分支名称**：`test/rg26c-host-sim`
- **基线提交**：基于 `main` (`52e0a51`)，功能提交 `0460b5b`
- **适用产品**：`rg26c`（1024×768 全屏 & 960×720@1280×720 带边条双画布）

---

## 1. 家里电脑快速拉取与启动指南

### 1.1 拉取测试分支
```powershell
git fetch origin
git checkout test/rg26c-host-sim
```

### 1.2 重新编译 RG26C Windows 模拟器
> 注：`cmake-build/` 目录在 `.gitignore` 中，不随 Git 提交；切换回家里电脑后需先编译一次 `rg26c` 模拟器。  
> 若 MSYS2 UCRT64 工具链路径不在 `D:\msys64\ucrt64\bin`，请提前将家里实际的 `ucrt64\bin` 加入系统 `PATH`。

```powershell
cmake -S . -B cmake-build/sim/rg26c/Release -G "MinGW Makefiles" -DUI_PRODUCT=rg26c -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build/sim/rg26c/Release -j
```
编译产物路径：`cmake-build/sim/rg26c/Release/bin/rg26cUiAarch64V01c01Glibc.exe`

### 1.3 启动独立可视化 9341 主控模拟器
```powershell
# 方式一（推荐）：直接用 Python 启动，绕开 PowerShell 脚本签名限制
python tools/tests/rg26c_host/host_gui.py --auto-start

# 方式二：运行免签名 .cmd 批处理（PowerShell / CMD / 资源管理器双击均可）
.\tools\run_rg26c_host_sim.cmd
```
默认端口为 `29341`（可在界面顶部修改）。

### 1.4 运行自动化回归与离线检查
```powershell
# 离线结构/协议表/GUI/几何校验
python tools/tests/arch_guard/run.py
python tools/gen_wire_tables.py --check
python tools/tests/rg26c_host/host_gui.py --selftest
python tools/tests/rg26c_host/run.py --offline
python tools/tests/sim_regression/run.py

# 实机 TCP 全功能对测（端口默认 29341）
python tools/tests/rg26c_host/run.py --verbose
```

### 1.5 回家后 AI 新对话无缝接力提示词
打开家里电脑的 Antigravity 工作区后，直接在新对话粘贴以下内容：
> 请先阅读 `@docs/rg26c-host-test-progress.md` 和 `@tools/tests/rg26c_host/README.md`，我们当前在 `test/rg26c-host-sim` 分支继续 RG26C 主控模拟器与界面几何测试工作。

---

## 2. 已完成工作清单（全绿验收状态）

### 2.1 模拟器侧 TCP 桥接与树结构导出
- `ui/app/sim_host_bridge.h/.c`：单线程非阻塞 WinSock2 / POSIX TCP 信封桥接（`UIBG` 24B 头、`KIND_CONTROL=1`、`KIND_TX_IPC=2`、`KIND_RX_IPC=3`、`OP_RX_IPC=6`、`SIM_HOST_MAX_PUSH_PER_TICK=8`），入站经 `ui_ipc_validate_message()` 预检后直投 `ui_ipc_sim_push_raw()`。
- `ui/app/sim_host_control.h/.c`：`HELLO` / `GEO_DUMP` / `STATE_DUMP` / `PING` / `QUIT` 控制面指令分派。
- `ui/app/sim_geo_dump.h/.c`：导出 `screen` / `top` / `sys` 三棵 LVGL 控件树的类别、绝对坐标 `(x, y, w, h)`、相对坐标 `(rx, ry)`、隐藏标志及标签文本。
- `ui/products/rg26c/sim/rg_sim.c`、`ui/app/product_descriptor.h`、`ui/app/sim_main.c`、`ui/base/app_args.h`：接入 `--host-port`、产品 `state_json` hook 并在桥接激活时跳过本地 loopback 自应答。
- `ui/sources/platform_sim.txt`、`CMakeLists.txt`、`ui/CMakeLists.txt`、`Makefile`、`mk/ui.mk`、`tools/tests/arch_guard/run.py`：纳入源清单与架构守卫并保持 Win32 `ws2_32` 链接。

### 2.2 协议真源生成
- `tools/gen_wire_tables.py` -> `tools/tests/rg26c_host/wire_tables.py`：修复 `#define` 整型常量数组维度（如 `selfItem[UI_IPC_SELF_TEST_ITEM_NUM]`）及 `= MSG_4_*_OFFSET` 符号枚举解析，经 `--check` 校验通过（`msg 214 / struct 197 / req 93`）。

### 2.3 主控业务模型与可视化测试台
- `tools/tests/rg26c_host/link.py`：18B 帧头打包解包、双向请求解码、`encode_notify_resource_paths` / `encode_rsp_version` / `encode_rsp_wifi` / `encode_rsp_media_list` 变长组帧。
- `tools/tests/rg26c_host/simproc.py`：模拟器进程生命周期管理、TCP 连接与 `OP_RX_IPC=6` ACK 对齐、非阻塞接收、Windows 单 EXE 临时目录暂存与 MSYS2 `PATH` 注入。
- `tools/tests/rg26c_host/host_model.py`：实现 `rg_ipc_bridge.c` 订阅的 26 条通知、45 条出站请求解析与状态维护、9 条订阅响应、28 条模拟媒体库（对齐 `media_paging.c` 的 `year<=2024` / `month<=0` / `day<=0` / `hour<0` / `minute<0` / `requestedFileType=-1` 前缀哨兵筛选）、自动回复与闭环联动。
- `tools/tests/rg26c_host/host_gui.py` & `tools/run_rg26c_host_sim.cmd` / `.ps1`：独立 Tkinter 主控窗口，含 5 分类点击发包、实时双向报文流水与 Hex 详情、比例线框透视画布、点击定位控件与实时几何审计。
- `tools/tests/rg26c_host/geo.py` & `cases/*` & `baseline/*`：四维几何不变量 + `layout_metrics.h` 锚点核对 + 9 套几何基线（含 `1024x768`、`960x720@1280x720` 带边条、四语言、自检屏、回放缩略图与表格）。

### 2.4 本轮已通过的测试结果
- `python tools/tests/arch_guard/run.py`：**PASS**
- `python tools/gen_wire_tables.py --check`：**PASS** (`msg 214 / struct 197 / req 93`)
- `python tools/tests/rg26c_host/host_gui.py --selftest`：**PASS** (`26 notifications, 45 requests, 9 responses, geo audit OK`)
- `python tools/tests/rg26c_host/run.py --offline`：**PASS** (`9 variant(s), 0 failed`)
- `python tools/tests/sim_regression/run.py`：**PASS** (`zk1756`, `bs7535`, `rg26c`)
- `python tools/tests/rg26c_host/run.py --port 29341 --verbose`：**PASS** (`summary: 16 passed, 0 failed, 0 skipped` —— 覆盖 `00 hello`、`10 hud`、`20 menu`、`30 menu_rows`、`40 requests`、`50 playback`、`60 geom`×9、`80 robust`)

---

## 3. 已知几何审计发现与回家后待办事项

- [ ] **人工交互点测与多语视觉复核**：在家里启动 `host_gui.py --auto-start`，点击 5 大发包页签覆盖各异常分支（`result != 0` 失败回滚、坏帧拒收、连续测距/云台联动），并结合右侧线框图人工目视复核 4 种语言（尤其阿拉伯语 RTL）长文本边界。
- [ ] **处理自检页行高 1px 溢出告警（可选微调）**：`geo.audit_geometry()` 在 `geom-selftest-1024x768` 检出 **14 条 `parent_overflow` 告警** —— `ui/products/rg26c/views/layout_metrics.h:107` 中 `RG_SELF_ITEM_H = 20` 比 `misans_medium_16` 标签实际渲染高度 `21px` 小 `1px`。若决定放大为 `22` 或 `24`，修改并重编译模拟器后执行 `python tools/tests/rg26c_host/run.py --update-baseline --filter geom` 更新基线即可消除告警。
- [ ] **合并回主分支**：所有人工与回归测试验收完成后，将 `test/rg26c-host-sim` 合并回 `main` 分支（并视需要一并推送本地 `main` 领先 `origin/main` 的提交 `52e0a51`）。
