# BS7535 方案A · Figma（A00–A25）与 `ui/products/bs7535` 代码一致性审查（汇总版）

- 性质：只读审查。没有改 Figma，也没有改产品代码（`images/` 下未提交的删除保持原样）。
- 写法：「Figma → 代码」。代码路径相对于 `ui/products/bs7535/`。
- Figma 通道：`ulx6llq9`，页面 `Page 1`，方案A 帧 `118:2`、`119:45~50`、`121:330~342`、`165:56~707`。
- 本文件是总入口，内容包括：优先级清单、A00/A01/A11–A15/A20–A24 的逐屏结论、测试与构建结果。其余各屏的逐条明细在下列文件里，本文不再重复：

| 屏 | 明细文件 |
|---|---|
| A02/A03 抽屉引擎共性（30 条）、A05、A06、A07 | `figma-review-A03-A25.md` |
| A04、A05 补充、A16 | `tmp-review/part-1.md` |
| A06、A17、A18、A19 | `tmp-review/part-2.md` |
| A07、A08、A09、A10、A25 | `tmp-review/part-3.md` |

---

## 0. 结论速览

1. **测试全部通过**，但测试校验的是代码自己的尺寸，不是 Figma 的尺寸。`host_gui.py --selftest` PASS；`run.py` 6/6 PASS（252 项检查）。geo 锚点写死的是代码值（TopBar 64、BotBar y960、抽屉 400x860@24,82），与 Figma（68 / y950 h74 / 850@84）不同。所以「测试绿」不代表「和 Figma 对上」。
2. **整体结构对得上**：单抽屉 L1→L4、HUD 顶底栏、5:4 回放网格、罗盘 24 点校准、DeviceAbility 裁剪都已实现。
3. **视觉 token 系统性偏离**：主绿、琥珀、面板透明度、栏高、行高、字号。这类改动集中在 `theme_tokens.h`、`layout_metrics.h`、`font_table.c` 三个文件。
4. **菜单 schema 与 Figma 有较多结构差异**：A11、A12、A13、A15、A20–A24 的行集合、顺序、文案都不同，另有若干 Figma 有、代码没有的功能行。
5. **发现几处功能/交互问题**（见 P0），和视觉无关，建议优先处理。

---

## 1. 优先级清单

### P0 — 功能 / 交互 / 数据正确性

| # | 问题 | 位置 |
|---|---|---|
| P0-1 | **伪彩选择交互反了**：在某行按 M 进入 LOCK，+/- 实际是把全局 `pseudo_color` 前后步进并立即下发；再按 M「确认」时，`exec_pseudo` 用的是**焦点行号**，预览结果被丢掉；按 ESC「取消」反而保留预览值（cancel_lock 没处理 PSEUDO）。确认和取消的语义正好颠倒。 | `features/image_isp_ctrl.c:88-99`, `features/menu_schema.c:105-109`, `features/menu_schema.c:494-502`, `features/menu_nav.c:216-231` |
| P0-2 | **15 种伪彩的名称和序号与 Figma 只有前 3 个一致**。Figma：01 白热 / 02 黑热 / 03 铁红 / 04 沙漠黄 / 05 绿热 / 06 红热 / 07 彩虹 / 08 熔岩 / 09 极光 / 10 医学蓝 / 11 高亮 / 12 轮廓 / 13 冰蓝 / 14 融合1 / 15 融合2。代码：白热 / 黑热 / 铁红 / 熔岩 / 彩虹 / 彩虹HC / 红热 / 绿热 / 蓝热 / 黄热 / 褐热 / 医疗 / 极光 / 高亮 / 自定义。序号直接作为 IPC 值下发，必须先按 HM-TM36 协议表定稿。 | `resources/i18n_catalog.c:48-52`, `features/image_isp_ctrl.c:97` |
| P0-3 | **LOCK 态 ESC 不回滚**：页脚提示 hintLock 写的是「ESC 取消」，但除罗盘磁偏角和日期时间外，其余 VALUE 行每步都立即下发 IPC，ESC 只退出 LOCK，不恢复原值。需要产品确认 LOCK 语义：要么改为「确认才下发 / ESC 回滚」，要么把提示改成「ESC 退出」。 | `features/menu_nav.c:227-231`, `features/menu_schema.c:494-502`, `resources/i18n_catalog.c:32` |
| P0-4 | **测距时长单位冲突**：代码档位 `{单次, 10, 30, 60, 一直}`，显示「%ds」（秒）；Figma A13 为「10 分钟」，页脚「时长(分)」。需按 `UiRequestAdjustRangeDuration` 协议确认单位。 | `features/image_isp_ctrl.c:168`, `features/menu_schema.c:284-287` |
| P0-5 | **辅助卡里写死了英文**：NUC 卡「Bad Pixels: %u」「Hot Pixel Corr: %u」，设备信息卡「FW: / SSID: / PWD: / RTSP:」都没有走 i18n，中文和俄语界面下会出现英文。Figma 是「产品型号：/软件版本：/热点名称：/连接密码：/视频地址：」。 | `views/aux_cards_view.c:264`, `views/aux_cards_view.c:270`, `views/aux_cards_view.c:407-414` |
| P0-6 | **手动去坏点光标可能出现两个**：Figma A21 注明「十字光标由 HM-TM36 机芯视频叠加」，代码另外画了一个 64x64 绿色十字。交互模型也不同：Figma 是菜单行「水平移动 X / 垂直移动 Y / 去除 / 撤销」；代码是全屏光标层，M 键循环切换 5 个方向、绕回 0 时打点，没有任何操作提示（`bpCursorHint` 未使用）。 | `views/aux_cards_view.c:199-215`, `features/compass_badpixel_ctrl.c:105-131` |
| P0-7 | **Figma 有、代码缺的功能行**：<br>· A20「系统版本与自检 V1.0.0 ›」<br>· A23「模块自检 6/6 正常 ›」<br>· A22「电量显示模式」（代码 `batteryLevel` 恒发 -1）<br>· A22「保存配置」、A24「保存媒体设置」<br>· A12「保存校准参数」<br>· A25「恢复自动曝光」<br>· A11 已存距离槽列表<br>· A18 菜单内自检卡 | `features/menu_schema.c:331-411`, `features/settings_ctrl.c:25` |

### P1 — 视觉系统（集中改 3 个单一真源文件）

| # | 项 | Figma | 代码 | 位置 |
|---|---|---|---|---|
| P1-1 | 主绿 / 琥珀 / 冻结青 | #39FF88 / #FFB020 / #99CCFA | 0x22E584 / 0xF5B82E / 0x38BDF8 | `views/theme_tokens.h` |
| P1-2 | 面板透明度 | 顶底栏 0.55、抽屉 0.48、卡片 0.58、弹窗 0.82 | 180(0.71) / 232(0.91) / 236(0.93) / 不透明 | `views/theme_tokens.h` |
| P1-3 | 焦点 / LOCK / 危险行底 | 0.22 / 0.24 / 0.08 | 42 / 48 / 26 | `views/theme_tokens.h:46-47`, `views/drawer_view.c:166-168` |
| P1-4 | 栏高 | TopBar 68；BotBar y950 h74 | 64；y960 h64 | `views/layout_metrics.h:14-16` |
| P1-5 | 抽屉 | 24,84 400x850；行 368 宽、行高 64、节距 72（A07 以后各屏） | 24,82 400x860；行 360x54、节距 60 | `views/layout_metrics.h:35-44` |
| P1-6 | 字号 | 标题 28 Semi；行标签 22（焦点 / LOCK 用 Semi）；值 20；LRF 34 | 标题 med_22，标签 / 值 med_18，LRF semi_32；字库缺 34、semi_22、reg_22、26、17、15、13 | `views/drawer_view.c:33`, `views/drawer_view.c:71`, `views/drawer_view.c:94`, `resources/font_table.c` |
| P1-7 | 焦点 / LOCK 左竖条 3x40 | 有 | 无 | `views/drawer_view.c:156-174` |
| P1-8 | ACTION / DANGER 行右值 | 纯文字（绿 / #FF6B6B） | 84x30 胶囊 | `views/drawer_view.c:102-104`, `views/drawer_view.c:221-235` |
| P1-9 | 开关 | 62x32，滑块 26 | 58x28，滑块 20 | `views/layout_metrics.h:47-48` |
| P1-10 | DrawerFooter 页脚说明 | 每屏都有（如「TYA-01A · 单次/1Hz · 时长(分)」） | 无此对象 | `views/drawer_view.c:10-108` |
| P1-11 | L3 / L4 标题 | 面包屑「父 › 子」（如「设置 › 录制与音频」） | 平铺标题（如「录像与音频设置」） | `resources/i18n_catalog.c` |
| P1-12 | Tag 后缀 | `L2 · 15 种`、`L2 · 7 项`、`L3 · TM36 / NET / MEDIA / ISP` | 只有 `Lx` / `Lx · LOCK` | `features/menu_schema.c` 各 case |
| P1-13 | BottomBar 左串 | 每页一个专属摘要（见下表） | 只有 2 个模板，字段间 3 个空格 | `views/hud_bar_view.c:384-402` |
| P1-14 | ModeBadge 宽度 | 随文字自适应（双光融合 108、红外 68），LRF 读数跟随 | 固定 116，读数固定 x158 | `views/hud_bar_view.c` |
| P1-15 | 姿态标尺 | 72x400 竖排，居中「0°」22 Semi 绿，±20 用 16 Reg | lv_scale + 琥珀箭头 + 底部读数框「%.1f°」 | `views/attitude_view.c` |

各页 BottomBar 左串（Figma）：

| 屏 | 左串 |
|---|---|
| A11 | `30.1G  G1/S1  ZERO 300M  ×4.0` |
| A12 | `30.1G  G1/S1  CAL X+12  Y-4` |
| A13 | `30.1G  LRF 1Hz/10m  G1/S1` |
| A14 | `30.1G  BRI 75%  CON 50%  ×4.0` |
| A15 | `30.1G  PAL 03/15  G1/S1  ×4.0` |
| A20 | `30.1G  LANG ZH  UNIT M  ×4.0` |
| A21 | `30.1G  HM-TM36  BADPX ON  NUC` |
| A22 | `30.1G  STANDBY 10m  UNIT M` |
| A23 | `30.1G  WIFI AP  BS7535 V1.0.0` |
| A24 | `30.1G  RAV 10s  MIC ON  BURST 3` |
| A25 | `30.1G  GC2053  AE OFF  12.5ms` |

### P2 — 文案 / 格式 / 图标

- **变倍符号代码内部就不一致**：菜单行用 ASCII「x%.*f」，HUD 用「×」；Figma 全部是「×4.0」。`features/menu_schema.c:94`, `features/menu_schema.c:267`, `features/menu_schema.c:326`；对比 `views/hud_bar_view.c:377`。
- **时长 / 数量格式**：
  - `fmt_minutes` 输出「10m」，Figma「10 分钟」。`features/menu_schema.c:30-37`
  - 连拍「3x」，Figma「3 张」。`features/menu_schema.c:398`
  - RAV「10s」，Figma「10 秒」。`features/menu_schema.c:405`
  - 距离单位「米 (m)」，Figma「米 (M)」。`resources/i18n_catalog.c:100`
- **语言行图标**用了 BS_ICON_INFO，而 INFO 和 WARN、SHIELD 是同一个绘制分支（圆圈加「!」），看起来像告警图标。Figma 是 Icon_Lang（圆环加琥珀「A」）。`features/menu_schema.c:336`, `views/bs_icons.c:316-323`
- **冻结图标**：Figma Icon_Freeze 是方框加暂停双竖条，代码 BS_ICON_FREEZE 是雪花。`views/bs_icons.c:265-271`
- **18 个 i18n key 未被引用**：`hintBrowse` / `hintLock` / `hintPb` / `hintPlay` / `bpCursorHint` / `hintCalRun` / `hintCalSave` / `dlgCalSave` / `dlgRetZero` / `calibTitle` / `calibGuide` / `calibProgress` / `pbTimeCond` / `retL1` / `exitMenu` / `return` / `auto` / `manual`。按键提示类文案在界面上都看不到。

---

## 2. 逐屏结论（本轮新增）

### A00 设计规范与三语字号（119:45）
1. 色板：#39FF88 → 0x22E584；#FFB020 → 0xF5B82E；#99CCFA → 0x38BDF8；#FF6B4A、#FF6B6B、#E6FFF0、#7AA88F、#17291F、#08140E 在 token 中没有定义。#FF4D4F、#CFE8DA、#1E4631 一致。`views/theme_tokens.h:11-34`
2. 面板透明度规范 48%–68% → 代码 91%–93%。`views/theme_tokens.h:41-47`
3. 字号规范要求 34 Semi（LRF）、22 Semi（焦点行 / 按钮 / 0°）、22 Reg（弹窗正文）。`font_table.c` 只加载了 reg 14/16/18/20/24、med 16/18/20/22/24、semi 18/20/24/28/32。
4. 布局规范：TopBar 68 / BotBar 74 / Drawer 850 / Row 368x60 gap 4 → 代码 64 / 64 / 860 / 360x54 gap 6。
5. HUD 图标规范：SD 28x32、分划 28x28、无线 32x28 → 代码都是 24x24。

### A01 主界面实况 OSD（118:2）
1. TopBar / BotBar 的高度和透明度同 P1-2、P1-4。
2. ModeBadge 108x43 自适应 → 固定 116x40；LRF 34px@x152 → semi_32@x158。
3. TopCompass：Figma 范围 614.5–893.5，不在屏幕中心（中心应为 640）；代码居中。HeadingPill 用 #06100C@0.62 + 绿描边，代码用 ACCENT@34 绿底。
4. RecDot 16x16 → 18x18。
5. FreezePill：#264040@0.55 + #6699CC 描边 + #99CCFA 字 → CYAN@40。
6. 姿态标尺结构不同（同 P1-15）。

### A11 分划板 · 距离管理 L3（121:334）
1. 标题：「分划板 › 距离管理」`L3 · SUB` → 「距离管理」`L3`。`features/menu_schema.c:221-222`
2. 结构差异：
   - Figma 是平铺 5 行：校准设置 › / 设置主距离 300m / 新增距离 + 添加 / 修改当前距离 300m › / 删除当前距离 —，页脚「增删改距离 · 主距离 300m」。
   - 代码分两段：先列出距离，再进入动作页（设为默认 / 进入校枪 / 修改 / 删除）。
   - 第一段里默认距离的右值显示「确认」，没有含义。`features/menu_schema.c:224-243`
3. DistanceEditorCard：
   - Figma：(760,140) 470x460，含已存槽「[1] 100m [2] ★ 300m(主) [3] 500m」、琥珀描边的数字框、单位「m」、提示「未保存退出弹出确认弹窗」。
   - 代码：(448,82) 420x210，标题「编辑射击距离 (米)」，4 个 64x82 数字框，没有槽列表、没有单位、没有未保存提示，且只在新增 / 修改时显示。`views/aux_cards_view.c:173-197`
4. Figma 自身问题：第 2–4 行节点都叫 Row_SetPrimaryDist。

### A12 分划板 · 校准设置 L4（121:335）
1. 标题：「距离 › 校准设置」→「校枪归零」。`resources/i18n_catalog.c:90`
2. X / Y：Figma「◀ +12 px ▶」「-4 px」→ 代码「%d」，没有「+」号也没有「px」。文案「水平偏置 X / 垂直偏置 Y」→「X 偏移微调 / Y 偏移微调」。`features/menu_schema.c:263-266`
3. 末两行：
   - Figma：DANGER「相对清零 / 绝对重置」+ ACTION「保存校准参数 · 写入」。
   - 代码：两个 ACTION「设为相对零位 / 设为绝对零位」，都显示「写入」，没有保存行。`features/menu_schema.c:270-271`
4. Figma 自身问题：
   - 抽屉高 600，与其他屏的 850 不一致。
   - 「数字变倍」行节点名为 Row_OffsetY，用的是 Y 轴图标。
   - 第 5、6 行同名。
   - 页脚为空。

### A13 测距机（121:336）
1. 标题：「09 测距机」→「06 激光测距」。`resources/i18n_catalog.c:97`
2. 行集合：
   - Figma 3 行：测距机使能（开关）/ 测距频率（LOCK「◀ 1 Hz ▶」）/ 测距时长「10 分钟」。
   - 代码 5 行：测距机电源 / 单次/连续测距（开关）/ 测距频率 / 持续时长 / 距离单位。`features/menu_schema.c:280-289`
3. 频率值：Figma「1 Hz」→ 代码「单次 / 连续」（英文「Single / 1Hz Cont」）。`features/menu_schema.c:282-283`
4. 时长：单位冲突，见 P0-4。文案「测距时长」→「持续时长」。`resources/i18n_catalog.c:99`
5. 「距离单位」：Figma 放在 A22，代码放在本页。
6. 页脚「TYA-01A · 单次/1Hz · 时长(分)」：代码无页脚。

### A14 显示（121:337）——与代码对得最好的一屏
1. 行集合和顺序一致：PIP / 扩展 CVBS / 主显亮度 / 主显对比度 / 画中画源 / 画面冻结 / OSD 日期时间 / 数字变倍。`features/menu_schema.c:314-327`
2. 标题：「10 显示」→「09 显示设置」。`resources/i18n_catalog.c:141`
3. 文案：「画中画源 (PIP)」→「画中画源」。`resources/i18n_catalog.c:42`
4. 变倍值：「×4.0」→「x4.0」（见 P2）。
5. 图标：
   - PIP 行：Icon_11_Display → PIP。
   - 亮度行：Icon_02_Visible → SUN。
   - PIP 源行：Icon_01_Image → PIP。
   - 冻结行：暂停双竖条 → 雪花。
6. 页脚「主显 / PIP / 变倍 / 冻结 / OSD」缺失。
7. Figma 自身问题：「数字变倍」行使用 Icon_Contrast（对比度图标）。

### A15 伪彩（121:338）
1. 结构不同：
   - Figma：抽屉里只有 1 行 LOCK「伪彩模式 ◀ 03/15 铁红 ▶」，右侧 PalettePreviewCard 位于 (800,150) 370x516，2 列 15 个色块，当前项琥珀高亮，页脚「按机芯 pseudoColorNum 动态生成」。
   - 代码：抽屉列出 15 行，选中项右侧显示「●」，没有预览卡。`features/menu_schema.c:99-111`
2. 名称和序号：见 P0-2；交互：见 P0-1。
3. 标题：「07 伪彩」（26px）→「02 红外伪彩」。Tag「L2 · 15 种」→「L2」。
4. 动态数量这点一致：代码按 `pseudoColorCount` 裁剪。`ipc/bs_ipc_bridge.c:478-480`
5. Figma 自身问题：
   - 标题 26px，其他屏是 28px。
   - TopCompass 的「NW 315」填色为 #FF8000@0.30，疑似误改。

### A20 系统设置 L2（165:56）
1. 标题：「06 系统设置」→「10 系统设置」；Tag「L2 · 7 项」→「L2」。
2. 行集合：
   - Figma 7 行：语言 / 日期时间与偏好 / 无线连接与信息 / 录制与音频 / 格式化存储卡 / 恢复出厂设置 / 系统版本与自检。
   - 代码 8 行：系统语言 / 自动待机 / 自动关机 / 日期与时间 / 无线与设备信息 / 录像与音频设置 / 格式化存储卡 / 恢复出厂设置。`features/menu_schema.c:336-346`
   - 自动待机、自动关机在 Figma 中位于 A22；「系统版本与自检」代码中没有。
3. 文案：
   - 「语言」→「系统语言」；值「中文」→「简体中文」。
   - 「日期时间与偏好」→「日期与时间」。
   - 「无线连接与信息」→「无线与设备信息」。
   - 「录制与音频」→「录像与音频设置」。
   - 出处：`resources/i18n_catalog.c:147-150`
4. 子菜单右值：Figma「11-16 18:20 ›」「Wi-Fi / BLE ›」「RAV 开 ›」「V1.0.0 ›」→ 代码都是空串。
5. DANGER 行右值：Figma「确认 ›」→ 代码「清空」「复位」胶囊。
6. 页脚「支持外挂 16 语言原生自称」缺失。

### A21 红外 · 手动去坏点与 NUC L3（165:187）
1. 页面定位不同：
   - Figma 是专门的「红外 › 手动去坏点」页（`L3 · TM36`），6 行：手动去坏点开关 / 光标居中 / 水平移动 X / 垂直移动 Y / 去除当前坏点「执行」/ 撤销上次去除。
   - 代码是「红外 NUC 与坏点」综合页，行为：NUC 类型 / 立即执行 / 阈值 / 手动标记 / 保存 / 撤销 / 清空 / 热像素保存 / 热像素清空。`features/menu_schema.c:171-193`
2. 手动去坏点的交互和光标：见 P0-6。
3. NucStatusCard：
   - Figma：(800,740) 370x146，标题「单点非均匀校正 (NUC)」，两行说明（第二行琥珀色「支持快门 / 背景 / 渐晕校正（背景请盖上物镜盖）」）。
   - 代码：(448,82) 420x250，标题「红外维护状态」，内容为坏点数 / 阈值 / 热像素值 / 状态，其中两行写死英文。`views/aux_cards_view.c:31-38`, `views/aux_cards_view.c:262-272`
4. Figma 只提到快门 / 背景 / 渐晕 3 种 NUC，代码有 4 种（多一个虚焦）。`resources/i18n_catalog.c:70-71`
5. Figma 自身问题：HeadingText 填色为 #FF8000@0.30，疑似误改。

### A22 日期时间与通用偏好 L3（165:316）
1. 结构不同：
   - Figma：「日期设置 2026-11-16」一行；「时间设置」一行，LOCK 态按段编辑「◀ [18] : 20 : 00 ▶」（HourSegHighlight 高亮当前段）。
   - 代码：年 / 月 / 日 / 时 / 分 / 秒 6 行，加「应用系统时间」。`features/menu_schema.c:356-368`
2. Figma 本页还有 5 行：定时待机 10 分钟 / 定时关机 30 分钟 / 距离单位 米 (M) / 电量显示模式 百分比 / 保存配置 写入。代码中：待机和关机在 L2，距离单位在 LRF 页，电量显示模式和保存配置没有实现。
3. 标题：「设置 › 日期与偏好」→「日期与时间」。

### A23 无线连接与设备信息 L3（165:447）
1. 行：
   - Figma：Wi-Fi 开关 / 蓝牙 (BLE) / 星闪 (SparkLink) / 模块自检「6/6 正常 ›」。
   - 代码：Wi-Fi 开关 / 蓝牙开关 / 星闪 (SLE) 开关 / 刷新「应用」。刷新行复用了回放页的 key `pbRefresh`。`features/menu_schema.c:378-387`
2. Tag：「L3 · NET」→「L3」。
3. DeviceInfoCard：
   - Figma：(800,180) 370x360，标题「热点与设备信息」，6 行 17px 文字，其中包含「产品型号」，RTSP 行为绿色。
   - 代码：(448,82) 520x260，标题「设备与无线信息」，4 行，前缀写死英文，没有产品型号，RTSP 行为 reg_16 次级色。`views/aux_cards_view.c:163-171`, `views/aux_cards_view.c:405-414`
4. Figma 自身问题：
   - 三个无线行都用了 Icon_Wifi。代码分别用 WIFI / BT / SLE，代码更合理。
   - DevFoot「通过 GET_WIFI_INFO / GET_VERSION_INFO 实时查询」是开发标注。

### A24 录制与音频 L3（165:576）
1. 顺序：
   - Figma：RAV 后坐力预录 / 预录缓存时长 / 麦克风 / 连拍张数 / 单文件时长 / 保存媒体设置。
   - 代码：连拍 / 单段最长录像 / RAV / RAV 时长 / 麦克风；没有保存行，因为每步都以 saveFlag=1 立即保存。`features/menu_schema.c:397-409`, `features/settings_ctrl.c:29-39`
2. 文案：
   - 「单文件时长」→「单段最长录像」。
   - 「RAV 后坐力预录」→「后坐力预录 (RAV)」。
   - 「预录缓存时长」→「RAV 预录时长」。
   - 出处：`resources/i18n_catalog.c:161-163`
3. 值格式：「3 张 / 10 分钟 / 10 秒」→「3x / 10m / 10s」。
4. 麦克风按 `audio_in` 裁剪：与 Figma 页脚说明一致。`features/menu_schema.c:407`

---

## 3. 设计稿自身需要设计方先统一的问题

1. **标题编号前后矛盾**：A07–A10 为 01–04；A13「09 测距机」、A14「10 显示」、A15「07 伪彩」、A20「06 系统设置」，与 L1（代码 01–10）各不相同。
2. **行高和节距三套**：A02 为 60/64，A03 为 56/64，A07 以后为 64/72，A19 为 56/62。
3. **危险色三套**：#FF4D4F / #FF6B4A / #FF6B6B。
4. **可见文案中混有开发标注**：「(dialogType=2)」「0x03010001」「0x03060002」「GET_WIFI_INFO …」。
5. **节点命名错乱**：MenuList_A08 被复用到 A20 / A22 / A24 / A25，行名与内容对不上。
6. **个别填色疑似误改**：A15、A21 的 TopCompass 局部为 #FF8000@0.30。
7. **单屏不一致**：A12 抽屉高 600；A15 标题 26px。

---

## 4. 构建与测试

| 项 | 结果 |
|---|---|
| 模拟器产物 | `cmake-build/sim/bs7535/Release/bin/bs7535UiAarch64V01c01Glibc.exe`，11-27 12:05 构建，晚于最新源码改动（12:04），产物是最新的。本轮没有重新编译。 |
| `python tools/tests/bs7535_host/host_gui.py --selftest` | **PASS**：Tk UI，28 notifications / 72 requests / 23 responses，geo audit OK。 |
| `python tools/tests/bs7535_host/run.py` | 不在仓库根目录运行时报 `missing simulator executable`（exe 按当前目录的相对路径查找）。加 `--exe <绝对路径>` 后 **6/6 PASS**：00_hello 8、10_hud 41、20_menu 76、30_reticle 38、40_playback 49、50_selftest_i18n_geo 40。 |
| i18n 一致性 | `i18n_catalog.c` 中 zh 和 en 各 248 key，互相对齐；`lang/0chinese|1english|2russian.txt` 各 249 key（多一个 `langId`），没有缺 key。 |

**测试层面的风险**：`tools/tests/bs7535_host/geo.py` 用代码当前尺寸识别画面、校验锚点：
- 识别画面：抽屉按 400x860、OSD 按 1280x64、自检按 680x500。`geo.py:136-148`
- 锚点：TopBar 0,0,1280,64；BotBar y960；抽屉 24,82,400,860；辅助卡 x448。`geo.py:222-241`
- 裁剪白名单：`geo.py:8-17`

按 P1-4、P1-5 对齐 Figma 后，必须同步修改这三处；否则画面识别会退化成 `osd_off`，锚点检查被静默跳过。目前测试只能防止代码自身回退，不能证明与 Figma 一致。

---

## 5. 建议处理顺序

1. **先找设计方确认**：伪彩表（P0-2）、测距时长单位（P0-4）、LOCK 的 ESC 语义（P0-3）、标题编号、行高、Figma 中缺的或多的菜单行（第 3 节）。
2. **代码先修不依赖设计的 bug**：P0-1 伪彩确认逻辑、P0-5 写死的英文。
3. **统一改 token**：`theme_tokens.h`、`layout_metrics.h`、`font_table.c`（P1-1 ~ P1-9），同步更新 `geo.py` 锚点。
4. **抽屉引擎能力补齐**：页脚、面包屑标题、Tag 后缀、按页 BottomBar 摘要、焦点 / LOCK 竖条、纯文字 ACTION / DANGER（P1-7 ~ P1-13）。
5. **最后按页调整 schema、文案、图标**（第 2 节、P2）。
