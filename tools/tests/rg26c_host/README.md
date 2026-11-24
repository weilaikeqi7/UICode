# rg26c 主控替身与可视化交互测试套件

用独立进程扮演 9341 主控，通过 TCP 与 rg26c 模拟器对接：可实时点击下发任意协议通知、接收并自动处理 UI 发出的全部请求、抓取整棵 LVGL 控件树做空间位置与大小合理性检视，也支持全功能自动化回归。

## 1. 可视化交互式主控模拟器（推荐手动点测/排查布局）

```powershell
# 方式一：直接运行 Python GUI（推荐，不触发 PowerShell 脚本策略限制）
python tools/tests/rg26c_host/host_gui.py --auto-start

# 方式二：运行免签名批处理脚本（支持 PowerShell/CMD，或资源管理器双击）
.\tools\run_rg26c_host_sim.cmd

# 方式三：如当前系统拦截未签名 .ps1，可加 Bypass 策略运行
powershell -ExecutionPolicy Bypass -File .\tools\run_rg26c_host_sim.ps1
```

主控窗口功能：
- **顶部启动与策略栏**：支持切换画布形态（`1024x768 全屏` / `960x720@1280x720 带边条`）、语言（中/英/俄/阿语）、回放视图（缩略图/表格）、首屏（主屏/自检屏）；支持【自动回复 UI 请求】、【应答 Result 码切换】、【闭环物理联动】与【一键全自动遍历测试】。
- **常驻遥控器按键条**：在主控窗口上方始终提供【开菜单 / 关菜单 / UP / DOWN / ENTER / inMenu】，并支持键盘方向键 `↑` / `↓`、`Enter`、`Esc` 遥控（替代原 Windows 模拟器窗口虚拟按键浮层）。
- **左侧 5 分类发送面板**：覆盖全部 26 条入站通知（遥控/按键/弹窗、能力/配置/自检、HUD/拍摄/红外、罗盘/GNSS/测距/云台、自定义应答/媒体库/坏帧注入与覆盖率看板）。
- **右侧界面几何透视与体检区**：
  - **界面空间位置透视图**：按比例渲染所有可见 LVGL 控件线框（越界标红），支持鼠标点击任意控件联动定位坐标/尺寸；
  - **位置与大小合理性体检**：实时检测越界、坐标失真、父容器溢出、同层控件重叠以及 `layout_metrics.h` 宏值锚点对照；
  - **LVGL 控件树 & STATE_DUMP**：树形搜索控件与实时查看产品内部状态。
- **底部双向报文流水**：GUI 与后台终端同步实时打印 `[TX->UI]`、`[RX<-UI]`、`[HANDLE]`，点击任意行查看结构体字段详情与十六进制帧字节。

## 2. 自动化测试套件

```powershell
python tools/tests/rg26c_host/run.py                    # 全量 TCP 端到端测试（默认 headless）
python tools/tests/rg26c_host/run.py --show-window      # 带可见 SDL 窗口跑自动化测试
python tools/tests/rg26c_host/run.py --filter menu      # 只跑名字含 menu 的用例
python tools/tests/rg26c_host/run.py --update-baseline  # 重录几何基线
python tools/tests/rg26c_host/host_gui.py --selftest    # GUI 与协议表离线自检
```

用例清单：
- `00 hello`：控制面握手（product/canvas/fb/build_time/max_data_len）、PING、STATE_DUMP、基础几何。
- `10 hud`：26 条通知逐条注入验证，核对 STATE_DUMP、HUD 文本实际刷新与几何体检。
- `20 menu`：UP/DOWN/ENTER 键位驱动 L1 环形主菜单与 L2 子菜单焦点。
- `30 menu_rows`：10 个功能域逐域逐行全遍历（含 L3 坏点面板、罗盘校准闭环、恢复出厂/格式化/WiFi/版本/日期编辑器、伪彩失败回滚、测距联动、云台速度编码、关机弹窗）。
- `40 requests`：出站请求逐帧核对 `dataLength`、18B 帧头与结构体字段解码。
- `50 playback`：28 条模拟媒体 3 页分页、缩略图/视频播放（`PlayMediaFile` / `PlayAdjacentMediaFile` / `StopMediaFilePlay`）、删除（`DeleteMediaFile`）及退出。
- `60 geom`：4 语言 × 双画布（`1024x768` & `960x720@1280x720` 带边条）× 4 页面（OSD/自检/回放缩略图/回放表格）几何合理性与零容差基线比对。
- `80 robust`：未知消息号、帧头 `concreteMsgType` 不一致、截断载荷必须拒收且不影响正常帧。
