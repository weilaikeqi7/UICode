# ZK1756 主控替身与可视化交互测试套件

用独立进程扮演 9341 主控，通过 TCP 与 ZK1756 模拟器（`zk1756lcUiAarch64V01c01Glibc.exe`）对接：可在 GUI 窗口内实时下发协议通知、遥控 4 级菜单与回放列表、抓取模拟器实景画面与整棵 LVGL 控件树做空间布局体检，也可一键运行全功能端到端自动化回归测试。

---

## 1. 定位与目录结构

`zk1756_host` 通过扩展路径复用 `tools/tests/rg26c_host/` 的通用底层传输与协议表（[link.py](../rg26c_host/link.py)、[simproc.py](../rg26c_host/simproc.py)、[wire_tables.py](../rg26c_host/wire_tables.py)），在其上独立封装 ZK1756 专属的状态机、几何审计规则、可视化主控台及回归基线：

```text
tools/tests/zk1756_host/
├── README.md                              # 本文档
├── host_gui.py                            # ZK1756 可视化 9341 主控模拟器 GUI（含 --selftest 离线自检）
├── run.py                                 # 自动化测试 CLI 入口（支持 --filter / --update-baseline 等）
├── host_model.py                          # ZkHostControllerModel：9341 业务状态机、协议自动应答、模拟媒体库
├── geo.py                                 # ZK1756 LVGL 控件树展平、坐标不变式、5 类屏幕识别与布局体检
├── _kit.py                                # 测试夹具（断言、IPC 通知注入、KEY 遥控、audit/baseline 比对）
├── cases/
│   ├── 00_hello.py                        # 握手(product/canvas/build_time)、PING、STATE_DUMP、640x480 抓帧
│   ├── 10_hud.py                          # SD/电池/变倍/伪彩/姿态/测距/拍照录像/OSD开关 & 关机弹窗闭环
│   ├── 20_menu.py                         # L1 21 行 3 页环形导航、LRF/Setting L2 子菜单与语言保存
│   ├── 30_playback.py                     # 回放默认时间、分页、播放/相邻切换/停止、删除二次确认弹窗闭环
│   ├── 40_geom.py                         # 3 语言 × 观察/自检/回放缩略图/回放表格 共 6 变体几何体检与基线
│   └── 50_robust.py                       # 未知消息号、concreteMsgType 错位、截断载荷拒收与正常帧恢复
└── baseline/                              # 7 份零容差几何回归基线
    ├── zk1756-hello.json
    ├── zk1756-geom-en-1024x768.json
    ├── zk1756-geom-zh-1024x768.json
    ├── zk1756-geom-ru-1024x768.json
    ├── zk1756-geom-selftest-1024x768.json
    ├── zk1756-geom-pb-thumb-1024x768.json
    └── zk1756-geom-pb-table-1024x768.json
```

固件侧配套文件：
- [ui/products/zk1756/sim/zk_sim.h](../../../ui/products/zk1756/sim/zk_sim.h) 与 [ui/products/zk1756/sim/zk_sim.c](../../../ui/products/zk1756/sim/zk_sim.c)：通过 `zk_sim_get_hooks()` 实现 `STATE_DUMP` 回调，在 [product_descriptor.c](../../../ui/products/zk1756/product_descriptor.c) 挂载到 `s_desc.sim_hooks`。

---

## 2. 环境准备与编译

### 2.1 编译 ZK1756 模拟器（MSYS2 UCRT64）

```powershell
# 若普通 PowerShell 提示找不到 gcc/cmake/python，请先将 MSYS2 UCRT64 加入当前终端 PATH：
$env:MSYSTEM = "UCRT64"
$env:PATH = "D:\msys64\ucrt64\bin;D:\msys64\usr\bin;$env:PATH"

# CMake 构建（输出 cmake-build/sim/zk1756/Release/bin/zk1756lcUiAarch64V01c01Glibc.exe，host_gui.py 默认查找该路径）
cmake cmake-build/sim/zk1756/Release
cmake --build cmake-build/sim/zk1756/Release -j

# 或使用 GNU Make（输出到 make-build/sim/zk1756/Release/bin/zk1756lcUiAarch64V01c01Glibc.exe）
make PRODUCT=zk1756 PLATFORM=sim -j
```

> 注意：向 [ui/products/zk1756/sources.txt](../../../ui/products/zk1756/sources.txt) 增删 `.c` 源码后，请先执行一次 `cmake cmake-build/sim/zk1756/Release` 重新生成构建文件再 `cmake --build`。

---

## 3. ZK1756 被测软件功能全景与交互约定

ZK1756 为固定 **`1024x768`** 分辨率 UI，支持 **3 种语言**（`0:中文`、`1:English`、`2:Русский`，默认英文 `1`）、**2 种回放视图**（`-v 1` 缩略图 / `-v 0` 表格）和 **2 种启动首屏**（`-p 0` 主观察屏 / `-p 1` 开机外设自检屏）。

### 3.1 按键与菜单遥控约定（与 `rg26c` 不同，务必注意）

| 操作 | 协议报文 / 键值 | ZK1756 实际语义 |
| --- | --- | --- |
| **开菜单** | `UiNotificationMainMenuOperate {action:1, option:0}` | 打开 L1 主菜单第 1 页（默认高亮第 0 项 `LRF`） |
| **ESC 退回** | `UiNotificationMainMenuOperate {action:0, option:0}` | 注入 `LV_KEY_ESC` 逐级退回（从 L4→L3→L2→L1，L1 再退则关菜单并发 `EXIT_MENU_MODE`） |
| **关全部菜单** | `UiNotificationMainMenuOperate {action:0, option:1}` | 强制关闭全部菜单层 |
| **UP** | `UiNotificationKeyEventInfo {inMenu:1, keyCode:0, keyEvent:1}` | **向下移动焦点 / 下标 +1**（菜单与回放列表均用 `ui_focus_next`；L1 主菜单按 `0..20` 环形跨页）；编辑数值时步进 `+1` |
| **DOWN** | `UiNotificationKeyEventInfo {inMenu:1, keyCode:1, keyEvent:1}` | **向上移动焦点 / 下标 -1**（菜单与回放列表均用 `ui_focus_prev`；L1 从第 0 项按 DOWN 直接回绕到第 20 项 `Setting`）；编辑数值时步进 `-1` |
| **ENTER** | `UiNotificationKeyEventInfo {inMenu:1, keyCode:4, keyEvent:1}` | 进入子菜单 / 切换开关 / 进入或退出编辑态 / 确认弹窗 / 播放或触发删除 |

### 3.2 四级层叠菜单（L1 → L2 → L3 → L4）

L1 顶层主菜单共 **21 项（3 个分页窗口，每页 7 行）**，由 `menu_nav.c` 的 `top_nav_preprocess_cb` 在 21 项间无缝环形翻页：

- **L1 第 1 页（索引 0..6）**：`LRF（测距）` → `Image Mode（图像/伪彩模式）` → `Brightness（亮度）` → `Contrast（对比度）` → `Sharpness（锐度）` → `Extend（扩展显示）` → `PIP（画中画）`
- **L1 第 2 页（索引 7..13）**：`WiFi` → `Bluetooth（蓝牙）` → `Tilt（倾角显示）` → `Compass（电子罗盘）` → `Reticle（分划板）` → `Ballistic（弹道解算）` → `Mic（麦克风）`
- **L1 第 3 页（索引 14..20）**：`RAV（后坐力预录）` → `Standby（待机定时）` → `Compass Calib（罗盘校准）` → `Dead Pixel（坏点修复）` → `Status Bar（状态栏显隐）` → `Playback（媒体回放）` → `Setting（系统设置）`

各层子菜单与面板：
- **L2 子菜单**：
  - `LRF`（5 项）：测距开关、单次测距、连续测距、单位切换（`M` / `Y`）、Return
  - `Image Mode`（9 项）：8 种伪彩模式（`White Hot` 等 0..7）+ Return
  - `Standby`（3 项）：待机开关、待机分钟数（支持单复数国际化 `1 minute` / `n minutes`）、Return
  - `Compass Calib`（3 项）：开始罗盘校准（带双按钮确认弹框）、磁偏角编辑、Return
  - `Setting`（6 项）：日期编辑器、时间编辑器、语言切换（`中文/English/Русский`，即时发 `SAVE_LANGUAGE_CONFIG` 并触发全界面重译 `relocalize`）、恢复出厂设置（双按钮确认框）、格式化 SD 卡（双按钮确认框）、系统信息（单按钮信息框，自动查询版本与 WiFi SSID/密码/URL）
  - `Reticle`（8 固定行 + 20 预建距离槽）：分划显示开关、分划旋转开关、枪型配置方案（Profile）、分划样式、分划颜色、分划复位（确认框）、新增距离（4 位数字编辑器 `0..9999`）、保存分划板（确认框），以及 20 个零动态分配距离行
  - `Dead Pixel` 入口（3 项）：进入 `Bad Pixel Repair`（L3 面板）、进入 `Hot Pixel Repair`（L3 面板）、Return
- **L3 面板**：
  - 分划板距离操作：`Calibration（进入 L4 校准）`、`Set Primary（设为主要距离）`、`Modify（改距离）`、`Delete（删距离）`
  - 坏点修复面板：`坏点数量`、`阈值调节`、`清除`、`恢复`、`保存`、`返回`
  - 热像素修复面板：`修正值`、`清除`、`恢复`、`保存`、`返回`
- **L4 分划板校准**：`Zero X`、`Zero Y`、`Zero Clear（确认框）`、`Digital Zoom`、`Freeze（画面冻结开关）`

### 3.3 HUD、OSD-Off、开机自检屏与模态弹框

- **主屏状态栏 & HUD 叠加**：底部状态栏显示 SD 卡状态与可用 GB（1 位小数）、伪彩图标、枪型与主距离摘要、变倍倍率（带精度小数位）、WiFi 图标、日期（`YY/MM/DD`）、时间（`HH:MM`）、4 档电量图标；右上角显示测距读数框；屏幕左/右/顶部分别有 Roll/Pitch/Yaw 姿态刻度（主菜单打开时自动避让）；`lv_layer_top()` 常驻多图层分划叠加、录像计时红点及抓拍图标。
- **OSD-Off 极简屏**：收到 `MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH {all:0}` 后切换至极简屏，仅保留测距读数框等最少元素。
- **开机外设自检屏（`-p 1`）**：居中展示 7 项外设（可见光 / 红外 / SD / WiFi / 测距 / 罗盘 / 卫星定位）的“进行中 / 正常 / 异常(红)”状态，异常时压入 `popup_stack` 并在底部显示 `Confirm` 行。
- **12 个模态弹框与数字编辑器**：`lv_layer_top()` 跨屏 `power_off` 关机确认框 + 主屏 6 个双按钮确认框（罗盘校准/格式化/恢复出厂/保存分划板/保存修改/校零动作）+ 单按钮系统信息框 + 4 个数字编辑器（年/月/日日期、时/分时间、带正负号与 2 位小数的 6 位磁偏角、4 位分划距离）。

### 3.4 媒体回放系统与删除二次确认弹窗

- **默认时间筛选与分页**：进入回放页时，`年/月/日/时/分` 5 个时间筛选框自动预填当前系统时间（仅作 `Search` 编辑起点；进入时的首次列表请求 `filter_enabled=false`、`year=2024`、`startIndex=0`、`requestCount=12` 为全量无筛选查询）。
- **焦点链固定顺序（最多 24 槽）**：
  `ALL (0)` → `年/月/日/时/分 5 个过滤框 (1..5)` → `Search (6)` → `Preview Mode (7)` → `Delete Mode (8)` → `当前页媒体条目 0..N-1 (9..20)` → `Back (21)` → `Previous (22)` → `Next (23)`。
  首次列表响应到达后默认聚焦 **第 1 条媒体条目（slot 9）**。
- **全屏播放条**：缩略图（TJPGD 解码，非 JPEG 或缺失文件回退 LVGL 图像加载）或表格行按 `ENTER` 发 `PlayMediaFile` 进入播放屏；播放屏内 `UP` 下一个、`DOWN` 上一个、`ENTER` 停止播放并返回原选中行。
- **删除模式二次确认弹窗**：切到 `Delete Mode` 后在任意文件条目按 `ENTER`，弹出居中的 `delete_dialog`（显示多语言提示 `确认删除该文件？` + 目标文件名），**默认焦点落在 `Cancel`（取消）防止误删**；按 `UP`/`DOWN` 可在 `OK` 与 `Cancel` 之间切换，按 `Cancel` 或 `ESC` 直接关闭弹窗并恢复列表焦点，切到 `OK` 按 `ENTER` 才发送 `MSG_4_REQ_RES_DEL_MEDIA_FILE` 并在末页删空时自动回退上一页。
- **模拟删除安全说明**：在本测试台中点击“确定删除”，只会从 `ZkHostControllerModel.media_library` 内存列表里移除对应模拟条目，**绝对不会删除电脑本地硬盘上的任何真实文件**。

---

## 4. 可视化主控模拟器 (`host_gui.py`) 全功能操作指南

### 4.1 启动命令与 CLI 参数

```powershell
# 直接打开 GUI 并自动启动连接 ZK1756 模拟器
python tools/tests/zk1756_host/host_gui.py --auto-start

# 仅打开 GUI 窗口（稍后手动点【启动并连接 UI】或【连接已有端口】）
python tools/tests/zk1756_host/host_gui.py

# 自定义模拟器路径或监听端口（默认端口 29351，避免与 rg26c 默认 29341 冲突）
python tools/tests/zk1756_host/host_gui.py --exe cmake-build/sim/zk1756/Release/bin/zk1756lcUiAarch64V01c01Glibc.exe --port 29351 --auto-start

# 离线自检（验证 Tk 界面、23 通知打包、39 请求 / 8 响应表与几何审计，无须编译产物）
python tools/tests/zk1756_host/host_gui.py --selftest
```

### 4.2 界面五大功能区详述

1. **顶部启动与连接栏**：
   - `语言` 下拉框：选择启动语言（`0:中文` / `1:English` / `2:Русский`，传给 `-l`）。
   - `回放` 下拉框：选择回放界面形态（`1:缩略图` / `0:表格`，传给 `-v`）。
   - `首屏` 下拉框：选择开机首屏（`0:主观察屏` / `1:自检屏(-p 1)`，传给 `-p`）。
   - `端口` 输入框：TCP 端口（默认 `29351`）。
   - 控制按钮：`启动并连接 UI`（以 `-W 1024 -H 768` 拉起模拟器并自动下发默认资源路径）、`连接已有端口`（挂载外部已运行的模拟器）、`停止模拟器`、`抓几何&状态`（手动立即抓拍实景 + `GEO_DUMP` + `STATE_DUMP`）、`一键全自动遍历测试`（后台线程依次运行 `10_hud` → `20_menu` → `30_playback` → `50_robust` 并实时刷新日志）。

2. **策略配置与实时覆盖率状态栏**：
   - `自动回复UI请求`：勾选后 `ZkHostControllerModel` 按真实业务自动回应全部 UI 请求；取消勾选可观察 UI 超时/阻塞行为。
   - `应答Result`：切换主控应答结果码（`0:成功` / `1:失败`），用于验证保存失败、删除失败等异常分支（例如删除失败时焦点恢复原条目）。
   - `操作后自动刷画面/几何`：每次发送通知、按键或处理 UI 请求后 60ms 自动重抓实景与控件树。
   - 右侧蓝色状态文本：实时显示 `连接状态/端口 | 通知 X/23 | 请求 X/39 | 响应 X/8 | 几何 PASS(错/警)`。

3. **常驻遥控按键条 & 键盘快捷键**：
   - 按键：`开菜单`、`ESC 退回`、`关全部菜单`、`▲ UP(下移/+1)`、`▼ DOWN(上移/-1)`、`⏎ ENTER`，以及 `inMenu=1` 复选框（切换菜单态与非菜单态物理按键模拟）。
   - 键盘热键：只要焦点不在文本输入框/下拉框内，直接按键盘 `↑` / `↓` / `Enter` / `Esc` 即可实时遥控 ZK1756 界面。

4. **左侧主控模拟发送区（3 个标签页）**：
   - **页签 1：`遥控/弹窗/媒体`**：
     - 动态语言热切换按钮：`切中文(0)` / `切英文(1)` / `切俄文(2)`（发 `UiNotificationDeviceInitConfig`）。
     - 全局弹窗：`关机确认弹窗`（`dialogType=2`）、`撤销全部弹窗`（`dialogType=0, option=1`）。
     - 资源与模拟媒体库：`下发缩略图与语言路径`（默认复用 `ui/products/rg26c` 下的 `mock_thumbs` 与 `ui/products/zk1756/lang`）、`重置媒体库(28条)`、`清空媒体库(0条)`（用于测空列表兜底与删空翻页）。
   - **页签 2：`HUD / 姿态 / 测距 / 坏帧`**：
     - `推送满格状态`：一键推送 `SD 32.5G / 外电 / Bat 88% / 变倍 x4.5 / OSD 全开`。
     - `推送姿态 & 测距`：一键推送 `Yaw=45° / Pitch=3.5° / Roll=-6.2°` 与测距 `256.4m / 512.8m`。
     - `每秒自动累加录像计数`：勾选后每秒自动递增推送 `UiNotificationRecordStatus` 录像秒数。
     - `坏帧: 未知消息号 (0x00010203)`：向 UI 注入非法消息号验证接收端拦截与拒收日志。
   - **页签 3：`协议覆盖矩阵`**：实时列出全部 **23 条入站通知 / 39 条出站请求 / 8 条订阅响应** 中尚未覆盖的清单，方便手动点测查漏补缺。

5. **右侧实景视觉与几何检视区（3 个标签页）**：
   - **页签 1：`模拟器实景 & 空间透视`**：
     - 通过 `FRAME_DUMP` 每 600ms 抓取真实模拟器帧缓冲显示；顶部复选框支持开关 `显示模拟器实景`、`叠加控件线框`、`显示隐藏控件`、`显示未裁剪原始框`。
     - 线框颜色规范：青色=当前选中控件、红色=画布越界错误、紫色=`top` 顶层叠加、绿色=`label`、橙色=`image`、蓝色=普通容器（隐藏控件用虚线框）。
     - 鼠标点击画布任意控件，自动命中最小最深可见区域并在顶部信息栏展示精确绝对坐标 `(x,y)`、尺寸 `w x h`、右下角 `rb`、相对坐标 `rel` 及文本，同时双向联动右侧控件树高亮定位。
   - **页签 2：`位置与大小合理性体检`**：
     - 自动识别当前屏幕类型（`osd` / `osd_off` / `self_test` / `playback` / `video_play`）。
     - 检查红线错误（越界 `out_of_bounds`、父子坐标失真、布局锚点偏移）与告警（零尺寸可见文本、非裁剪容器溢出 `parent_overflow`），并逐项核对关键锚点：`ZK_STATUS_BAR (0,718 1024x50)`、`ZK_ATT_YAW`、`ZK_MENU_L1 (20,77 180x428)`、`ZK_SELF_PANEL (w=650)`、`ZK_PB_PREVIEW (688,67 154x42)`、`ZK_PB_DELETE (877,67 141x42)`、`ZK_PLAYBAR (w=750 h=96)`。
   - **页签 3：`LVGL 控件树 & STATE_DUMP`**：
     - 支持按路径/文本实时过滤控件树，点击行可联动高亮画布控件；右侧窗口实时格式化展示 `zk_sim.c` 上报的 `STATE_DUMP` 12 项业务状态（`top_menu_open`、`top_page`、`in_playback_page`、`in_video_play`、`pb_delete_confirm_open`、`popup_depth`、`focused`、`page_rows`、`language_idx`、`brightness`、`contrast`、`sharpness`）。

6. **底部双向报文流水 & 解析详情区**：
   - 表格按时间实时记录并着色区分 `[TX->UI]`（蓝）、`[RX<-UI]`（绿）、`[HANDLE]`（青）、`[REJECT]`（红）、`[INFO]`（灰），同时镜像打印到控制台；提供【清空日志】按钮。
   - 点击任意一条报文，右侧文本框以 JSON 格式显示结构体全部解码字段、`payload_len` 与原始十六进制字节 `payload_hex`。

---

## 5. 自动化回归测试套件 (`run.py`) 详解

### 5.1 常用命令

```powershell
# 全量 TCP 端到端回归（默认 headless 无窗口、port 29351）
python tools/tests/zk1756_host/run.py --verbose

# 如当前有独立模拟器占用了 29351 端口，可指定其他端口
python tools/tests/zk1756_host/run.py --port 29371 --verbose

# 带可见 SDL 窗口运行，便于肉眼观察测试动作
python tools/tests/zk1756_host/run.py --show-window

# 仅列出全部用例或按关键词过滤
python tools/tests/zk1756_host/run.py --list
python tools/tests/zk1756_host/run.py --filter playback --verbose

# 当明确调整了 ZK1756 布局或文本并确认几何体检无误后，重录 7 份基线
python tools/tests/zk1756_host/run.py --port 29371 --update-baseline --verbose
```

### 5.2 测试用例清单（共 11 项执行单元）

| 用例 | 执行单元数 | 核心验证内容 |
| --- | --- | --- |
| `00 hello` | 1 | 控制面 `HELLO`（校验 `product=="zk1756"`、`1024x768`、`build_time`、开启抓帧）、`PING` 回声、`STATE_DUMP` 关键字段、`GEO_DUMP` 不变式与 `zk1756-hello.json` 基线、640x480 `PPM P6` 实景抓帧非纯黑检查 |
| `10 hud` | 1 | 批量注入 SD/电池/变倍/伪彩/罗盘/测距状态/测距值/拍照/录像/OSD 开关通知，断言 HUD 文本实际刷新到 `"32.5G"`、`"4.5X"`；弹窗下发与 `dialog dismiss` 后断言发送 `EXIT_DIALOG_BOX` 且 `popup_depth` 清零；全流程零 `[Error]` |
| `20 menu` | 1 | `MainMenuOperate(1,0)` 打开 L1 → `UP(0)` 连续翻遍 0/1/2 三页并回绕至第 0 页 → 打开 `LRF` 子菜单并几何审计 → `ESC` 退回 → `DOWN(1)` 回绕至末项 `Setting` → 进入 `Language` 切语言并验证发送 `SAVE_LANGUAGE_CONFIG` → 逐级 `ESC` 退回直到发送 `EXIT_MENU_MODE` 关闭顶层菜单 |
| `30 playback` | 1 | 进回放校验首发请求为 `year=2024` 全量查询、筛选默认当前年份、`1/3` 分页、`mock_01.mp4` 可见 → 翻到第 2 页 (`startIndex=12`) 再回第 1 页 (`startIndex=0`) → 播放 `mock_01.mp4` 验证全屏播放条、`PlayAdjacentMediaFile` 与 `StopMediaFilePlay` → 切 `Delete Mode` 触发删除确认弹窗，先直接按 `ENTER` 验证默认焦点在 `Cancel`（不发删除请求），再重新弹窗按 `UP` 切至 `OK` 验证发送 `DeleteMediaFile(mock_01.mp4)` → 按 `Back` 验证发送 `ExitPlaybackList` 并退出 |
| `40 geom` | 6 | 分别启动 6 个独立变体并零容差比对基线：`geom-en-1024x768` (`-l 1` L1 菜单)、`geom-zh-1024x768` (`-l 0` 中文 L1)、`geom-ru-1024x768` (`-l 2` 俄文 L1)、`geom-selftest-1024x768` (`-p 1` 自检屏)、`geom-pb-thumb-1024x768` (`-v 1` 回放缩略图)、`geom-pb-table-1024x768` (`-v 0` 回放表格) |
| `50 robust` | 1 | 向 UI 注入未知消息号 `0x00010203`、`concreteMsgType` 错位帧、空载荷截断帧，断言协议校验器全部拒收，随后注入合法配置通知仍可正常处理 |

### 5.3 几何基线动态时间归一化说明

由于每次测试运行日期与分钟不同，[geo.py](geo.py) 在生成/比对基线指纹 `Node.signature()` 时会自动对以下实时动态节点做归一化（仍保留绝对垂直坐标 `y`、高度 `h` 与可见性校验）：
- **`_VOLATILE_TEXT`**：匹配 `YYYY-MM-DD`、`YY/MM/DD`（状态栏日期如 `26/11/24`）及 `HH:MM(:SS)` 文本，统一归一化为 `<volatile>`；
- **`_STATUS_RIGHT_CLOCK_PATHS`**：状态栏右下角自适应容器 `screen/0/1` 及日期/时间子节点受比例字体分钟数字宽度影响会有 1~2px 横向弹性变化，归一化动态 `x`/`w`；
- **回放时间筛选 Spin 标签**：高度 28、宽度 55/43 的 2~4 位数字标签归一化为 `<clock_spin>`。

---

## 6. 协议覆盖与主控模拟业务逻辑

`ZkHostControllerModel`（[host_model.py](host_model.py)）完整登记了 [zk_ipc_bridge.c](../../../ui/products/zk1756/ipc/zk_ipc_bridge.c) 对接的全部协议：

- **23 条入站通知（主控 → UI）**：设备初始化配置、资源路径、物理按键、主菜单遥控、全局弹窗、分划板总配置与变长裁剪更新、OSD 总开关、视频变倍、画面冻结、红外伪彩、拍照/录像状态、设备录制状态、外设 7 项自检、SD/电池实时信息、坏点阈值/数量/热像素修复值、电子罗盘姿态、初始磁偏角、测距机状态与距离读数。
- **39 条出站请求（UI → 主控） & 8 条主要订阅响应**：包含语言保存、通用/媒体配置读写、版本查询（返回 `"ZK1756_V01.01_HOST"`）、WiFi 信息查询（返回 `"ZK1756_AP_HOST"` / `"12345678"` / `"rtsp://192.168.1.1/live"`）、格式化、恢复出厂、系统时间设置、扩展屏/PIP/变倍/冻结、伪彩/亮度/对比度/锐度/坏点/热像素操作、罗盘校准/磁偏角/保存、WiFi/蓝牙开关、测距操作/频次/时长，以及媒体列表/播放/相邻切换/停止/删除/退出完整闭环。

---

## 7. 常见问题排查

1. **PowerShell 运行 `python` 报错 `Python was not found`**：
   - Windows 应用执行别名拦截了 `python` 命令；先在终端执行 `$env:PATH = "D:\msys64\ucrt64\bin;D:\msys64\usr\bin;$env:PATH"` 再运行，或使用完整路径 `D:\msys64\ucrt64\bin\python.exe`。
2. **`启动并连接 UI` 提示端口占用或连接超时**：
   - 检查是否已有未关闭的 `zk1756lcUiAarch64V01c01Glibc.exe` 占用端口 `29351`，可先点击【停止模拟器】或在 GUI/CLI `--port` 中改用空闲端口（如 `29371`）。
3. **修改 C 代码或调整控件布局后基线报错 `baseline changed`**：
   - 若确认是预期的布局或文案调整，先重新编译，确认 `位置与大小合理性体检` 0 错误后执行 `python tools/tests/zk1756_host/run.py --update-baseline --verbose`，并再用不带 `--update-baseline` 参数重跑一遍验证。
4. **回放第 2 页 / 删除首条文件后控制台出现 `image_decoder_get_info: File open failed: 13`**：
   - 默认模拟相册复用 `ui/products/rg26c/mock_thumbs/`（仅预置 `mock_01.jpg` ~ `mock_12.jpg` 共 12 张缩略图），而模拟媒体库共有 28 条；`mock_13` ~ `mock_28` 在 ZK1756 缩略图回退分支会尝试读取对应 `.jpg` 属已知环境现象，不影响真实功能与其余错误检查。
