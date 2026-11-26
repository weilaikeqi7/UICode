# BS7535 主控替身与可视化交互测试套件

用独立进程扮演 9341 主控，通过 TCP 与 BS7535 模拟器（`bs7535UiAarch64V01c01Glibc.exe`）对接：可在可视化窗口内实时下发全量 28 条 9341 协议通知、用直观垂直 4 键遥控 4 级单抽屉菜单与 5:4 回放相册、抓取实时实景画面（`<=960x768`）与 LVGL 控件树做空间布局体检，也可一键运行 6 大自动化回归用例。

---

## 1. 目录结构与底层复用

`bs7535_host` 复用 [tools/tests/rg26c_host/](../rg26c_host/) 的通用底层 TCP 传输与线协议编解码（[link.py](../rg26c_host/link.py)、[simproc.py](../rg26c_host/simproc.py)、[wire_tables.py](../rg26c_host/wire_tables.py)），在其上独立实现 BS7535（`1280x1024`，方案 5A）的业务状态机、几何审计与主控模拟器界面：

```text
tools/
├── run_bs7535_host_sim.cmd                # Windows 一键双击/命令行启动主控模拟器 (自动拉起 UI)
├── run_bs7535_host_sim.ps1                # PowerShell 启动脚本 (支持 -NoAutoStart / -Exe / -Port)
└── tests/bs7535_host/
    ├── README.md                          # 本文档
    ├── host_gui.py                        # BsHostSimulatorApp 可视化 9341 主控台 (含 --selftest)
    ├── host_model.py                      # BsHostControllerModel：28 通知 / 23 订阅响应 / 自动闭环状态机
    ├── geo.py                             # 1280x1024 控件树展平、6 类屏幕识别与 layout_metrics 锚点体检
    ├── _kit.py                            # BsEnv 自动化测试夹具
    ├── run.py                             # 无头端到端自动化验收入口
    └── cases/
        ├── 00_hello.py                    # 握手(1280x1024/默认中文0/3语包) & 960x768 P6 抓帧
        ├── 10_hud_visibility.py           # ROE_S8=-1 哨兵、测距/倒计时/录像/抓拍/冻结/低电/Roll避让
        ├── 20_menu_and_ability.py         # DeviceAbility L1 裁剪(10->8行)、15色伪彩、罗盘24点校准
        ├── 30_reticle.py                  # A03 11行分划板(含手动亮度)、A11 4位距离编辑器、脏退出确认
        ├── 40_playback_5x4.py             # 方案 5A (4x2 每页 8 张 280x224 5:4)、A05 全屏无进度条、删除弹窗
        └── 50_selftest_i18n_geo.py        # 6 项自检弹窗、关机弹框闭环与 中/英/俄 三语零溢出体检
```

固件侧配套文件：[ui/products/bs7535/sim/bs_sim.c](../../../ui/products/bs7535/sim/bs_sim.c) 与 [ui/products/bs7535/ipc/bs_ipc_bridge.c](../../../ui/products/bs7535/ipc/bs_ipc_bridge.c)。

---

## 2. 快速启动

### 2.1 一键启动可视化主控模拟器

```powershell
# 方式 A：直接运行 cmd 启动器（无签名策略限制，默认连接端口 29342）
.\tools\run_bs7535_host_sim.cmd

# 方式 B：PowerShell 启动
powershell -ExecutionPolicy Bypass -File .\tools\run_bs7535_host_sim.ps1

# 方式 C：Python 直接启动（指定端口或仅打开测试台稍后手动连接）
python tools/tests/bs7535_host/host_gui.py --auto-start --port 29342
python tools/tests/bs7535_host/host_gui.py
```

### 2.2 离线自检与无头自动化回归

```powershell
# 主控台离线自检（校验 Tk UI、28 条通知封包、请求解析、960x768 预览限制与几何审计）
python tools/tests/bs7535_host/host_gui.py --selftest

# 运行 BS7535 全部 6 个端到端无头测试用例
python tools/tests/bs7535_host/run.py
```

---

## 3. BS7535 交互约定与测试台功能

### 3.1 直观垂直 4 键映射（Q1）

| 按钮 / 键盘热键 | IPC 报文 | BS7535 实际行为 |
| --- | --- | --- |
| **开菜单** | `UiNotificationMainMenuOperate {action:1, option:0}` | 打开左侧单抽屉 L1 菜单 |
| **ESC 退回** / `Esc` | `UiNotificationMainMenuOperate {action:0, option:0}` | 注入 `LV_KEY_ESC` 逐级退回（有脏分划修改时弹确认框） |
| **关全部菜单** | `UiNotificationMainMenuOperate {action:0, option:1}` | 强制关闭所有抽屉与弹窗回到实况屏 |
| **▲ UP** / `↑` | `UiNotificationKeyEventInfo {inMenu:1, keyCode:0, keyEvent:1}` | 列表上一行；`LOCK` 数值编辑态 `+1` |
| **▼ DOWN** / `↓` | `UiNotificationKeyEventInfo {inMenu:1, keyCode:1, keyEvent:1}` | 列表下一行；`LOCK` 数值编辑态 `-1` |
| **⏎ ENTER** / `Enter` | `UiNotificationKeyEventInfo {inMenu:1, keyCode:4, keyEvent:1}` | 进入子菜单 / 切换开关 / 进出 `LOCK` 调参 / 确认弹窗 |

### 3.2 左侧 5 大业务控制台页签

1. **`系统/能力/自检`**：`0中文/1English/2Русский` 语言热切、`DeviceAbility` L1 硬件裁剪（全开 10 项 / 裁剪测距+罗盘 8 项）、`OsdShowSwitch` & `DeviceStatus`（含 `-1` 不变哨兵）、6 项外设自检 `[0..5]`、关机确认与撤销弹窗。
2. **`HUD/图像/拍摄`**：`A01` 评审满态一键推送、观察模式（可见光/红外/融合 + PIP）、`0..14` 全 15 种伪彩、数字变倍、冻结、抓拍、录像每秒自动计时、SD 卡与低电/外电模拟。
3. **`姿态/测距/坏点`**：`Yaw/Pitch/Roll` 滑块与拖动实时下发、磁偏角、罗盘 24 点校准采样/评分、测距电源/双目标(`1000/1240m`)/倒计时(`58s`)、坏点阈值/数量/热像素修复值。
4. **`分划板/校枪`**：`ReticleOverallInfo`（枪数 1..20、样式数、颜色数、显隐/旋转/亮度自适应/弹道解算）与当前各武器距离零位、手动亮度实时镜像看板。
5. **`媒体/应答/坏帧/覆盖`**：资源路径下发、28 条 5:4 模拟媒体库重置/清空、主控停全屏、自定义版本/WiFi 应答与 NUC/格式化/恢复出厂手动补发、未知消息号/错位头/截断坏帧注入、全协议覆盖矩阵。

---

## 4. `1280x1024` 预览帧缓冲限制说明

BS7535 原生画布为 `1280x1024`，但 `SIM_FRAME_BUF_BYTES` 帧缓冲上限为 `3 MB`（`1280x1024x3 = 3.93 MB` 会触发抓帧溢出错）。因此 `host_gui.py` 通过 `MAX_PREVIEW_W = 960`、`MAX_PREVIEW_H = 768` 按严格 `5:4` 等比请求实景帧（`960x768x3 = 2.21 MB`），并在 `_redraw_canvas()` 中按真实图像宽度反算线框缩放比，保证控件线框与 1280x1024 实景 1:1 对齐。
