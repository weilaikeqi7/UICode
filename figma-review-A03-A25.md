# BS7535 方案A Figma 与代码逐屏审查（A02/A03 – A25）

- 性质：只读审查，未修改 Figma 和代码。
- 坐标基准：1280x1024 画布左上角。写法统一为「Figma → 代码」。
- 代码根目录：`ui/products/bs7535/`（下文路径均相对于 `D:\gt\BS7535\UICode`）。
- 抽屉引擎的共性差异只在 A03 一节记录，后续各屏只记本屏特有的问题。

---

## A02 / A03 — 主菜单 L1（119:46）与分划板 L2 行内 LOCK（119:47）：抽屉引擎共性差异

### 1. 外框与 HUD
1. 抽屉外框：x24 y84 w400 h850 → x24 y82 w400 h860。`views/layout_metrics.h:35-37`
2. 抽屉底色：#07110C @0.48 → 0x0A1711 @232（约 0.91）。代码接近实心板，设计稿可以透出视频。`views/theme_tokens.h:29`, `views/theme_tokens.h:42`, `views/drawer_view.c:16-17`
3. TopBar：h68，#050C08 @0.55 → h64，0x08130E @180（约 0.71）。`views/layout_metrics.h:14`, `views/theme_tokens.h:28`, `views/theme_tokens.h:41`
4. BottomBar：y950 h74 → y960 h64。`views/layout_metrics.h:15-16`

### 2. 抽屉头部
5. 头部几何：抽屉内 (18,16)、w368 h44 → PAD_X 20、y10、w360、h56。`views/drawer_view.c:22-24`, `views/layout_metrics.h:38-39`
6. 头部多出一条 1px 底部分隔线，Figma 没有。`views/drawer_view.c:25-27`
7. 标题字号：28px fw520 → med_22。`views/drawer_view.c:33`
8. 头部图标位置不符：
   - A02 没有头部图标，标题从 x42 起。
   - A03 的 24x24 图标与标题间距为 34。
   - 代码图标恒在 0、标题恒在 +32，图标尺寸 24。`views/drawer_view.c:29-37`
9. 右侧 Tag：18px fw330，右缘贴 x410 → reg_14、偏移 -12。`views/drawer_view.c:40-42`

### 3. 列表区与行几何
10. 列表区：y161（距抽屉顶 77）、h710 → LIST_Y 72、LIST_H 768。`views/layout_metrics.h:40-41`
11. 行宽：368 → 360。`views/layout_metrics.h:42`
12. 行高与节距：
    - Figma 节距均为 64；行高 A02 为 60、A03 为 56。
    - 代码行高 54 + 间距 6，节距 60。`views/layout_metrics.h:43-44`
    - 两屏行高需先与设计确认取哪个值。
13. 缺少抽屉页脚 DrawerFooter（y888 h30，16px fw330 #CFE8DA 提示文字），代码中没有对应对象。`views/drawer_view.c:10-108`

### 4. 行内元素
14. 左侧图标：24x24、距行左 14 → 22x22、距行左 12。`views/drawer_view.c:67-68`
15. 主标签：
    - 位置：距行左 50 → +44。
    - 字号：22px → med_18。
    - 字重：Figma 常态 fw380、焦点/LOCK 行 fw520；代码恒为 Medium，不随状态切换。`views/drawer_view.c:71-75`
16. 右侧值文字：
    - Figma 20px fw380，非焦点为纯白。
    - 代码 med_18。`views/drawer_view.c:94`, `views/drawer_view.c:216`
    - SUBMENU 行还用了 TEXT_SECONDARY 色。`views/drawer_view.c:193`
17. SUBMENU 行的 ›：
    - Figma 中 › 与值文字是同一段文本、同色，只有焦点行为绿色。
    - 代码把它做成独立的 14x16 图标，恒为 ACCENT 色，值文字放在 -34 处。`views/drawer_view.c:77-78`, `views/drawer_view.c:194`

### 5. 状态样式
18. 焦点行底色：#39FF88 @0.22 → @42（约 0.16）。`views/theme_tokens.h:46`
19. 焦点行缺少 3x40 绿色左竖条（FocusBar 171:1564）。`views/drawer_view.c:170-174`
20. LOCK 行底色：#FFB020 @0.24 → 0xF5B82E @48（约 0.19）。`views/theme_tokens.h:47`
21. LOCK 行缺少 3x40 琥珀左竖条（LockBar 171:1567）。`views/drawer_view.c:156-160`
22. LOCK 值：
    - Figma 是单段文本「◀ G1 ▶」，22px fw520。
    - 代码用三角图标 12x14 + semi_18。`views/drawer_view.c:91-100`, `views/drawer_view.c:210-214`
23. 开关：
    - 轨道 62x32 r16 → 58x28。`views/layout_metrics.h:47-48`
    - 滑块 26x26、内缩 3 → 20x20、内缩 4。`views/components.c:73`, `views/components.c:90`, `views/components.c:96`
24. ACTION 行右侧：
    - Figma 只有纯绿色文字（20px fw520）。
    - 代码画了 84x30 胶囊。`views/drawer_view.c:102-104`, `views/drawer_view.c:221-227`
25. DANGER 行：
    - 底色：#FF4D4F @0.08、无描边 → @26。`views/drawer_view.c:166-169`
    - 右侧：Figma 为纯文字 #FF6B6B fw520 → 代码为红色胶囊。`views/drawer_view.c:229-235`
    - 焦点态：Figma 没有设计；代码的 @55 + 2px 描边没有设计依据。`views/drawer_view.c:161-165`

### 6. 调色板
26. 主绿：#39FF88 → 0x22E584。`views/theme_tokens.h:16`
27. 琥珀：#FFB020 → 0xF5B82E。`views/theme_tokens.h:17`
    - 注释标注这两处是「Scheme 1 Clarity」，可能是有意替换，需与设计确认。
    - 以下三色一致：#FF4D4F、#CFE8DA、#1E4631。

### 7. 设计稿自身问题
28. A03「分划亮度自适应」的值显示为文字「开」，同屏其他同类行都是开关控件。
29. A03 节点名重复：L2Row_5 ×3，L2Row_2 ×2，L2Row_7 ×2。
30. A02 的列表节点名为 MenuList_11，但实际只有 10 行，且缺少 Row_07。

### 未能确认
- 抽屉描边是否为 1px #1E4631：描边由 bs_glass_box_create 实现，未打开核对。
- TopBar / BottomBar 内部元素和图标像素：不在本节范围内。

---

## A05 — 视频播放页（全屏态）（119:49）

A05 不显示 HUD TopBar/BottomBar，代码同样整体隐藏，这一点一致。

### 问题
1. **[功能/文案] 顶部标题缺「▶ 播放中 · 」前缀**
   - Figma：PlayerTitle 为「▶ 播放中 · VID_20261105_103512.mp4」。
   - 代码：只显示文件名，i18n 中也没有对应的 key。`views/playback_view.c:297`
2. **[功能/文案] 底部时长缺「时长 」前缀**
   - Figma：「时长 00:13」。
   - 代码：只输出 "%02d:%02d"，也没有 i18n key。`views/playback_view.c:311`
3. **[几何] 顶部左侧应为浮动胶囊**
   - Figma：PlayerTopLeft 为浮动胶囊，x24 y24 w446 h49，r8，#050C08 @0.62，描边 #1E4631。
   - 代码：通栏顶条 0,0 1280x56，HUD_BG @190（约 0.75），无圆角、无描边。`views/playback_view.c:222-225`, `views/theme_tokens.h:50`
4. **[几何] 缺少右上角独立胶囊**
   - Figma：PlayerTopRight 为独立胶囊，x936 y24 w297 h47，r8，右缘距屏幕右边 47。
   - 代码：meta 直接放在通栏顶条内，右偏 -24。`views/playback_view.c:233-236`
5. **[几何颜色] 底条尺寸与透明度**
   - Figma：PlayerBottomBar y948 h76，#050C08 @0.62，带 1px 描边。
   - 代码：y968 h56，@190，无描边。`views/playback_view.c:238-242`
6. **[字号颜色] 文件名标题**
   - Figma：22px fw520，#39FF88 绿。
   - 代码：med_20，白色。`views/playback_view.c:227-228`
7. **[字号颜色] 右上 meta**
   - Figma：20px fw380，纯白。
   - 代码：reg_18，TEXT_SECONDARY。`views/playback_view.c:234-235`
8. **[字号颜色] 时长**
   - Figma：22px fw520，白色，x34。
   - 代码：med_20，左偏 24。`views/playback_view.c:244-246`
9. **[字号颜色] 文件大小**
   - Figma：20px fw330，纯白，右缘距屏幕右边 30。
   - 代码：reg_18，TEXT_SECONDARY，右偏 -24。`views/playback_view.c:249-251`

### 未能确认
- meta 时间是否带秒（Figma 为「2026-11-05 10:35:12」）：format_ctime 的格式串未读到。`views/playback_view.c:28`
- 大小格式是否为「12.40MB」（两位小数、无空格）：format_size 未读到。

---

## A06 — 弹窗与俄语三语适配示例（119:50）

### 抽屉：系统设置 L2，俄语
1. **[文案] 标题**：Figma「06 Настройки」→ 代码 `titleSystem = 10 Система`。编号（06 / 10）和用词都不一致。`lang/2russian.txt:196`
2. **[文案] 语言行**：Figma「Язык / Lang」→ 代码「Язык」。Figma 带英文副标，方便误切语言后找回。`lang/2russian.txt:197`
3. **[文案] 日期时间入口**：Figma「Дата и настройки」→ 代码 `dateTimeEntry = Дата и время`。代码与 A22 标题一致，Figma 此处可能是笔误，需要和设计确认。`lang/2russian.txt:201`
4. **[文案] 无线入口**：Figma「Сеть и инфо」→ 代码 `wirelessEntry = Беспр. и инфо`。`lang/2russian.txt:202`
5. **[文案] 录制入口**：Figma「Запись и аудио」→ 代码 `mediaCfgEntry = Запись и звук`。`lang/2russian.txt:203`
6. **[文案] 格式化**：Figma「Формат памяти」→ 代码 `formatSd = Формат. SD`。`lang/2russian.txt:204`
7. **[文案] 危险行右值**：Figma 为「Подтв.」（20px fw380 #FF6B6B），代码键 `confirm = Подтв.` 与之一致。代码走的是胶囊样式，见 A03 第 25 条。`lang/2russian.txt:7`
8. **[功能] 缺少「Версия ПО V1.0.0 ›」行**：Figma 有这一行；代码系统设置的俄语 key 中没有版本号项。`lang/2russian.txt:196-205`
9. **[功能] 菜单条目与 Figma 不一致**：
   - 代码有 `standbyTime` 和 `shutdownTime` 两行，A06 中没有。
   - A06 只画了 7 行，完整清单以 A20 为准，此处仅作记录。`lang/2russian.txt:199-200`
10. **[几何] 行高与节距**：Figma 行高 64、节距 72，与 A02（60/64）、A03（56/64）又不一样。设计稿三屏三种行高，需要设计统一。
11. **[功能] 右值字重**：Figma 中 SUBMENU 行右值普遍为 fw520（如「11-16 18:20 ›」「RAV ›」）；「Wi-Fi / BLE ›」为绿色。代码不支持按行区分字重和颜色。`views/drawer_view.c:192-193`

### 删除确认弹窗（DeleteConfirmModal_RU 119:256）
12. **[几何] 弹窗尺寸**：Figma 520x300，r14 → 代码 BS_MODAL_W/H 为 480x248。`views/layout_metrics.h:121-122`, `views/dialogs_view.c:35`
13. **[颜色] 弹窗底色与描边**：
    - 底色：Figma #08140E @0.82 → 代码 bs_glass_box 使用 CARD_BG @236（约 0.93）。`views/theme_tokens.h:30`, `views/theme_tokens.h:43`
    - 描边：Figma 为 #FF6B4A → 代码 danger 时为 BS_COL_DANGER 0xFF4D4F、2px。`views/dialogs_view.c:132-135`
    - 设计稿中的危险橙红 #FF6B4A、#FF6B6B 两色在 theme_tokens 中都没有定义。
14. **[功能/结构] 弹窗结构不同**：
    - Figma 结构：标题「✕ Удалить файл?」（32px fw520 #FF6B4A）+ 右上「MODAL」Tag（16px）+ 正文两行（文件名 + 「Удаление необратимо. Подтвердите.」，22px fw330）。
    - 代码结构：一个 32x32 警告图标 + 单个 med_20 消息「Удалить выбранный файл?」，没有标题和正文之分，也不显示文件名。`views/dialogs_view.c:39-47`, `lang/2russian.txt:262`
15. **[文案] 缺少不可逆提示**：「Удаление необратимо. Подтвердите.」在代码中没有对应 key。
16. **[几何颜色] 按钮**：
    - 位置：Figma 两个按钮右对齐（取消 x192 w142 h53，删除 x350 w144 h49，相对弹窗）→ 代码取消按钮在左 36、确认按钮在 W-216，左右分开。`views/dialogs_view.c:50-53`
    - 删除按钮：Figma 为实心 #FF6B4A 底 + 白字，r10。
    - 取消按钮：Figma 为绿 @0.20 底 + 绿描边 + 白字。
    - 代码按钮样式见 `views/components.c:105-114`，尺寸未核对。
17. **[颜色] 背景遮罩**：代码有黑色 @140 全屏遮罩；Figma 没有遮罩层，弹窗直接浮在视频上。`views/dialogs_view.c:30-32`

### 未能确认
- 弹窗按钮的实际尺寸，以及 `bs_glass_box_create` 的圆角参数：dialogs_view.c 第 35-37 行的参数只看到一部分。
- 俄语 ModeBadge「Слияние」与 TopBar 的对照：本轮未取 hud 文案。

---

## A07 — 01 图像模式 L2，日夜切换行内 LOCK（121:330）

Figma 共 3 行：日夜切换（LOCK，「◀ 黑夜 ▶」）/ 观察模式（双光融合）/ 目标识别（开关 ON）；Tag「L2 · LOCK」。
代码对应 BS_PAGE_OBSERVE，共 5 行：主画面模式 / 画中画开关 / 画中画源 / 目标识别 / 数字变焦。`features/menu_schema.c:83-97`

### 问题
1. **[功能] 缺少「日夜切换」行**：Figma 第 1 行为日夜切换（行内 LOCK 编辑）。代码 OBSERVE 页没有这一行；日夜项只出现在 03 可见光图像页（BS_PAGE_VIS_ISP）。需确认日夜切换是放在 01 还是 03，或两处都放。`features/menu_schema.c:88-95`, `features/menu_schema.c:118`
2. **[功能] 多出 3 行**：代码有 pipSwitch（TOGGLE）、pipSource（VALUE）、digitalZoom（VALUE「x%.*f」）三行，A07 中没有。`features/menu_schema.c:90-92`, `features/menu_schema.c:94-95`
3. **[功能] 条目顺序**：Figma 为 日夜 → 观察模式 → 目标识别；代码为 主画面模式 → PIP 开关 → PIP 源 → 目标识别 → 数字变焦。`features/menu_schema.c:88-95`
4. **[文案] 页标题**：Figma「01 图像模式」→ 代码 titleObserve「01 观察模式」/「01 Observe Mode」/「01 Наблюдение」。L1 入口 l1Observe 同为「01 观察模式」。`resources/i18n_catalog.c:19`, `resources/i18n_catalog.c:39`, `resources/i18n_catalog.c:224`, `lang/2russian.txt:54`
5. **[文案] 观察模式行**：Figma 标签「观察模式」→ 代码 mainScreenMode「主画面模式」/「Main Channel」/「Осн. канал」。取值「双光融合」与 fusion 一致，默认 main_mode=2（融合）也与 Figma 一致。`resources/i18n_catalog.c:40`, `resources/i18n_catalog.c:14`, `state/bs_state.c:73`
6. **[文案] 日夜行**：Figma「日夜切换」→ 代码 dayNight「日夜模式」。取值「黑夜」与 night 一致。`resources/i18n_catalog.c:56`, `resources/i18n_catalog.c:13`
7. **[图标] 行图标与头部图标**：
   - 行图标：Figma 日夜行用 Icon_02_Visible，观察模式行用 Icon_01_Image，目标识别行用 Icon_05_Reticle（绿环 + 琥珀点）。
   - 代码依次为 EYE / PIP / DISPLAY / TARGET / CONTRAST，观察模式行用 EYE，与 Figma 的 Image 图标不符。`features/menu_schema.c:88-95`
   - 头部图标：Figma 为 HdrIcon_Image（绿色）→ 代码为 BS_ICON_EYE。`features/menu_schema.c:84`
8. **[几何] 行高与节距**：本屏行高 64、节距 72（y 8885 → 8957 → 9029），与 A06 相同，与 A02/A03 不同。见 A03 第 12 条，需设计统一。
9. **[字号] LOCK 值**：本屏「◀ 黑夜 ▶」为 20px fw520 #FFB020，A03 同类 LOCK 值为 22px fw520。设计稿两屏不一致。
10. **[设计稿] DrawerFooter（122:360）没有子节点**：只有 368x30 空框、没有提示文字，与 A02 页脚不一致。

### 一致项
- Tag「L2 · LOCK」在锁定时切换，与代码一致。`features/menu_schema.c:86`
- 目标识别为 TOGGLE 行，与代码一致。`features/menu_schema.c:93`

### 未能确认
- 目标识别默认值：Figma 为 ON。bs_state.c 中没有显式给 recognition_on 赋初值，推测是 memset 后的 false，与 Figma 不符；也可能由 IPC 同步覆盖。`state/bs_state.c:73-86`, `ipc/bs_ipc_bridge.c:36`
- 日夜切换行内 LOCK 的取值集合（白天 / 黑夜 / 自动？）：Figma 只画了「黑夜」。

<!-- END:A07 -->

---

## A08 — 02 可见光参数 L2，亮度行内 LOCK（121:331）

Figma 共 7 行（Tag「L2 · 7 项」）：
亮度（LOCK「◀ 60% ▶」）/ 对比度 55% / 透雾开关（ON）/ 透雾强度 50% / 饱和度 50% / 色调 50% / 曝光设置「自动 ›」。
代码 BS_PAGE_VIS_ISP 共 8 行：
日夜模式 / 亮度 / 对比度 / 饱和度 / 色调 / 透雾开关 / 透雾强度 / 曝光与增益。`features/menu_schema.c:113-133`

### 问题
1. **[功能] 多出「日夜模式」行**：代码第 0 行为 dayNight，Figma 中日夜放在 A07（01 页）。两屏要统一放置位置，见 A07 第 1 条。`features/menu_schema.c:118-119`
2. **[功能] 条目顺序**：Figma 中透雾开关、透雾强度排在对比度之后、饱和度之前；代码排在色调之后。`features/menu_schema.c:120-131`
3. **[功能] 数值缺少「%」单位**：Figma 亮度、对比度、饱和度、色调、透雾强度均显示「NN%」；代码统一用 "%u"，没有 %。同文件分划板手动亮度已使用 "%u%%"，可直接参照。`features/menu_schema.c:120-130`, `features/menu_schema.c:209`
4. **[功能] 曝光入口没有右值**：Figma「曝光设置」右值为「自动 ›」（反映 AE 状态）；代码 SUBMENU 行的 value 传 ""。`features/menu_schema.c:131`
5. **[文案] 页标题与编号**：
   - Figma「02 可见光参数」→ 代码 titleVisIsp「03 可见光图像」/「03 Visible ISP」/「03 Видим. спектр」。
   - 编号不一致的原因：代码 L1 中 02 为红外伪彩，可见光为 03。L1 顺序需与 A02 对齐确认。`resources/i18n_catalog.c:55`, `resources/i18n_catalog.c:235`, `lang/2russian.txt:78`, `features/menu_schema.c:58-62`
6. **[文案] 曝光入口**：Figma「曝光设置」→ 代码 visExpEntry「曝光与增益」/ 俄「Выдержка и усил.」。`resources/i18n_catalog.c:58`, `lang/2russian.txt:86`
7. **[功能] Tag**：Figma 非锁定态以外仍显示「L2 · 7 项」（本屏实际处于 LOCK，但 Tag 没有切换成「L2 · LOCK」，与 A07 不一致）；代码只有「L2」/「L2 · LOCK」，不带项数。需设计确认 Tag 规则。`features/menu_schema.c:116`
8. **[默认值] 与 Figma 示例值不一致**（Figma 可能只是示例，需确认）：
   - 对比度 Figma 55 → 代码 50；
   - 透雾强度 Figma 50 → 代码 40；
   - 透雾开关 Figma ON → 代码 bs_state.c 中没有显式赋值，推测为 false；
   - 亮度 LOCK 中显示 60，代码默认 50（编辑中，可不计）。`state/bs_state.c:81-85`
9. **[图标] 行图标**：
   - 亮度：Figma Icon_02_Visible → 代码 SUN；
   - 透雾开关 / 透雾强度：Figma 均为 Icon_Defog（三横线）→ 代码分别为 EYE / CONTRAST，代码没有 Defog 图标；
   - 曝光设置：Figma Icon_Exposure（相机）→ 代码 GEAR；
   - 对比度（Contrast）、饱和度和色调（Palette）一致。`features/menu_schema.c:121-131`
   - 头部图标：Figma HdrIcon_Visible → 代码 BS_ICON_SUN。`features/menu_schema.c:114`
10. **[字号] LOCK 值**：「◀ 60% ▶」为 20px fw520，与 A07 相同，与 A03（22px）不同。
11. **[设计稿] 节点命名**：饱和度、色调、曝光设置三行节点名都叫 Row_Contrast（165:5 / 165:8 / 165:11），文字节点都叫 L3/V3。
12. **[设计稿] DrawerFooter（122:363）为空框**，与 A07 相同。

### 一致项
- 透雾开关为 TOGGLE、曝光为 SUBMENU，与代码一致。`features/menu_schema.c:128`, `features/menu_schema.c:131`
- 饱和度、色调、透雾开关、透雾强度、亮度、对比度的中文文案一致。`resources/i18n_catalog.c:56-58`

### 未能确认
- 各数值的取值范围和步进：bs_isp_lrf_exec 未打开。`features/image_isp_ctrl.c`

<!-- END:A08 -->

---

## A09 — 03 红外参数 L2，NUC 行内 LOCK（121:332）

Figma 共 6 行（Tag「L2 · 6 项」）：
红外亮度 60% / 红外对比度 65% / 热点追踪（ON）/ 图像增强(锐度) 50% / 手动去坏点「›」/ 非均匀校正 (NUC)（LOCK「◀ 背景 ▶」）。
代码 BS_PAGE_IR_ISP 共 6 行：
亮度 / 对比度 / 图像增强 / 场景模式 / 热点追踪 / NUC与坏点维护（SUBMENU → L3 BS_PAGE_IR_NUC）。`features/menu_schema.c:153-169`

### 问题
1. **[功能] NUC 的交互层级不同**：
   - Figma：NUC 是 L2 上的 VALUE 行，行内 LOCK 直接切换类型（示例「背景」）。
   - 代码：L2 只有 SUBMENU 入口 irNucEntry，NUC 类型 nucMode 在 L3 页的第 0 行。`features/menu_schema.c:167`, `features/menu_schema.c:177-178`
   - 若按 Figma 实现，L2 需新增 nucMode VALUE 行；L3 的执行、坏点维护等是否保留，需与 A21 一起确认。
2. **[功能] 「手动去坏点」位置不同**：Figma 在 L2 上作为 SUBMENU（绿色「›」）；代码 bpManual 在 L3，是 ACTION 行，并且只有 ir_cap.manual_bp 为真才显示。`features/menu_schema.c:182-184`
3. **[功能] 多出「场景模式」行**：代码有 irScenario（室内 / 户外），A09 中没有。`features/menu_schema.c:164-165`
4. **[功能] 条目顺序**：Figma 为 亮度 → 对比度 → 热点追踪 → 图像增强 → 坏点 → NUC；代码为 亮度 → 对比度 → 图像增强 → 场景 → 热点追踪 → NUC 入口。`features/menu_schema.c:158-167`
5. **[功能] 数值缺少「%」**：Figma 亮度、对比度、增强均为「NN%」；代码用 "%u"。`features/menu_schema.c:158-163`
6. **[文案] 页标题与编号**：Figma「03 红外参数」→ 代码 titleIrIsp「04 红外图像」。编号偏移原因同 A08 第 5 条。`resources/i18n_catalog.c:65`
7. **[文案] 亮度 / 对比度行缺「红外」前缀**：Figma「红外亮度」「红外对比度」；代码与可见光页共用 brightness / contrast 键（「亮度」「对比度」）。如需区分，要新增 irBrightness / irContrast 键。`resources/i18n_catalog.c:56`, `features/menu_schema.c:159`, `features/menu_schema.c:161`
8. **[文案] 图像增强**：Figma「图像增强(锐度)」→ 代码 irEnhance「图像增强」。`resources/i18n_catalog.c:66`
9. **[文案] NUC 行标签**：Figma「非均匀校正 (NUC)」→ 代码入口 irNucEntry「NUC与坏点维护」，L3 内为 nucMode「NUC 校正类型」。取值「背景」与 nucBackground「背景校正」也不同（Figma 是短词）。`resources/i18n_catalog.c:67`, `resources/i18n_catalog.c:69-70`
10. **[图标] 行图标与头部图标**：
    - 亮度：Figma Icon_02_Visible → 代码 SUN；
    - 图像增强：Figma Icon_Sharpness（三柱）→ 代码 FLAME；
    - NUC：Figma Icon_03_Infrared（芯片）→ 代码 SHIELD；
    - 手动去坏点：Figma Icon_BadPixel（方框 + 琥珀点），代码没有对应图标；
    - 热点追踪 Reticle / TARGET、对比度一致。`features/menu_schema.c:159-167`
    - 头部：Figma HdrIcon_Infrared（芯片）→ 代码 BS_ICON_FLAME。`features/menu_schema.c:154`
11. **[设计稿] NUC 行状态混用**：Row_BgNUC_Focus 为琥珀 @0.24 底 + 绿色描边 + 琥珀 LockBar + 绿色值文字，把焦点和 LOCK 两种状态的样式混在一起。与 A03/A07/A08 的 LOCK 行（琥珀描边、琥珀值）不一致，需设计确认。
12. **[设计稿] Tag**：锁定态下 Tag 仍为「L2 · 6 项」，同 A08 第 7 条。
13. **[设计稿] 节点命名**：图像增强行的文字节点名为 L3/V3，与对比度行重复。

### 一致项
- 热点追踪为 TOGGLE，文案「热点追踪」一致。`features/menu_schema.c:166`, `resources/i18n_catalog.c:67`

### 未能确认
- 红外亮度 / 对比度 / 增强的默认值（Figma 60 / 65 / 50）、热点追踪默认 ON：bs_state.c 中 ir_* 的初值没有 grep 到。
- 底栏摘要「SHARP 50%」：hud_bar_view.c 未打开，不确定代码是否在红外模式下显示锐度。
- 图像增强、NUC 相关 key 的英文和俄文：本轮只核对了中文目录。

<!-- END:A09 -->

---

## A10 — 04 电子罗盘 L2，磁偏角行内 LOCK（121:333）

Figma 共 4 行（Tag「L2 · LOCK」）：
电子罗盘开关（ON）/ 磁偏角补偿（LOCK「◀ +3.20° ▶」）/ 开始罗盘校正「启动」/ 保存罗盘设置「写入」。
代码 BS_PAGE_COMPASS 共 4–5 行：
电子罗盘开关 / 姿态标尺显示 / 磁偏角补偿 / 保存罗盘配置 / 开始罗盘校准（仅 compass_cap.manual_cal 为真时显示）。`features/menu_schema.c:293-307`

本屏除抽屉外只有 HUD 和 PitchScale，没有浮层卡。

### 问题
1. **[功能] 多出「姿态标尺显示」行**：代码有 tiltShow（TOGGLE），A10 没有。Figma 屏上一直显示 PitchScale，需确认姿态标尺开关应放在 04 还是显示设置页。`features/menu_schema.c:299`, `resources/i18n_catalog.c:104`
2. **[功能] 条目顺序**：Figma 中校正排在保存之前（开关 → 磁偏角 → 校正 → 保存）；代码为 开关 → 姿态 → 磁偏角 → 保存 → 校准。`features/menu_schema.c:298-305`
3. **[功能] 校正行类型与显示条件**：
   - Figma「开始罗盘校正」为 ACTION 行，右值为绿色文字「启动」。
   - 代码 compassCalStart 为 SUBMENU，右值为空；并且只在 manual_cal 能力下出现，Figma 没有体现这个裁剪条件。`features/menu_schema.c:303-305`
   - i18n 中没有「启动」对应的 key（现有 apply = 应用、confirm、save、write）。
4. **[文案] 保存行右值**：Figma「写入」→ 代码使用 save「保存」。代码已有 write「写入」键，改为 write 即可。`features/menu_schema.c:302`, `resources/i18n_catalog.c:9`
5. **[文案] 页标题与编号**：Figma「04 电子罗盘」→ 代码 titleCompass「07 罗盘姿态」/「07 Compass」。L1 入口为 l1Compass，编号同样是 07。`resources/i18n_catalog.c:103`, `resources/i18n_catalog.c:279`
6. **[文案] 校正行**：Figma「开始罗盘校正」→ 代码 compassCalStart「开始罗盘校准」（校正 / 校准用词不同）。`resources/i18n_catalog.c:106`
7. **[文案] 保存行**：Figma「保存罗盘设置」→ 代码 compassSave「保存罗盘配置」/「Save Config」。`resources/i18n_catalog.c:105`, `resources/i18n_catalog.c:281`
8. **[文案] 英文 write 与 save 同为「Save」**：两者在英文下无法区分。`resources/i18n_catalog.c:203`
9. **[图标] 行图标**：
   - 校正行：Figma Icon_Rotate → 代码 REFRESH；
   - 磁偏角行：Figma Icon_04_Compass，与代码 COMPASS 一致；
   - 保存行：Icon_Save 与代码 SAVE 一致。`features/menu_schema.c:301-304`

### 一致项
- 磁偏角取值格式「+3.20°」与代码 "%+.2f°" 一致。`features/menu_schema.c:300`
- 「电子罗盘开关」「磁偏角补偿」中文文案一致。`resources/i18n_catalog.c:104-105`
- Tag 锁定态为「L2 · LOCK」，与代码一致。`features/menu_schema.c:296`
- 底栏摘要「COMP ON +3.2°」只到 1 位小数，与菜单 2 位小数不同，属于 HUD 层的问题，见「未能确认」。

### 未能确认
- 磁偏角取值范围和步进（±？/ 0.01°？）：bs_ir_compass_exec 未打开。
- 底栏「COMP ON +3.2°」的格式：hud_bar_view.c 未打开。
- 俄文 titleCompass 等 key：本轮未核对 2russian.txt 对应行。

<!-- END:A10 -->

---
