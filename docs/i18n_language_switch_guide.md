# 多语言切换功能详细解读（BS7535 / ZK1756）

> 配套总览图：[`docs/i18n_architecture.html`](./i18n_architecture.html)  
> 适用范围：**BS7535** 与 **ZK1756**（两套产品现已统一为完全一致的直查链路；**RG26C** 仍使用独立编译期 `lv_i18n`，不经过本模块）。

---

## 1. 先用一句话建立全局认知

LVGL 的 `lv_label` 控件**只存当前屏幕上显示的字符串**（例如切到中文后，控件里只有 `"亮度"`，它自己不记得原来叫 `"Brightness"`）。

因此，本工程的多语言切换本质上只有**两步**：

1. **换词典（`LanguageManager_Load`）**：把目标语言包文件（如 `0chinese.txt`）读进内存，构建一张 `key -> 译文` 的哈希表。
2. **拿着每个控件的“英文原名小纸条”重新刷一遍屏幕（`LanguageManager_Relocalize`）**：遍历界面各模块，用事先保存好的英文原文去新词典里直查译文，再 `lv_label_set_text` 覆盖回控件。

> **为什么不再做“拿屏幕上的中文反查英文”？**  
> 过去曾存在一套旧译文反查 + 缓存机制，但它既增加复杂度，又容易受同义词/重复译文/缓存淘汰影响。当前版本已将其彻底删除：**所有业务控件都只保存英文原文（或规范 key），查词永远是单向直查**。

---

## 2. 核心文件与数据结构：到底有哪几张表？

新手最容易搞混的是“语言包文件”、“目录表”和“内存词条表”。其实它们职责非常清晰，只有 **3 层**：

```
磁盘上的外部语言包 (.txt)            编译进程序的目录表 (language_catalog.c)
┌────────────────────────────┐      ┌─────────────────────────────────────┐
│ 0chinese.txt / 1english.txt│      │ 1) s_source_map[]                   │
│ [meta]                     │      │    英文原文 ──► 规范 key             │
│   langId   = 0             │      │    "Brightness" ──► "luma"          │
│   language = 中文          │      │    "OFF"        ──► "off"           │
│   langType = 中文          │      │                                     │
│ [video]                    │      │ 2) s_default_entries[]              │
│   luma     = 亮度          │      │    规范 key ──► 内置默认英文         │
│   off      = 关            │      │    "luma" ──► "Brightness"          │
└─────────────┬──────────────┘      │    (用于缺项兜底 + 判断是否被客户改写)│
              │ 启动/切换时解析      └──────────────────┬──────────────────┘
              ▼                                         │
内存里的当前词典 (language_manager.c) ◄──────────────────┘
┌─────────────────────────────────────────────────────────────────────────┐
│ s_packs[16]        扫描到的所有语言包元数据（路径、文件名、langId、显示名） │
│ s_entries[512]     当前已加载语言包的全部词条 (key, text, customized)     │
│ s_entry_hash[1024] 开放寻址哈希表：按 key 以 O(1) 定位到 s_entries[idx]   │
│ s_current          当前生效的语言包下标（-1 表示尚未加载）                 │
│ s_source_lang      当前语言包是否为源语言（英文）包：1=英文，0=其它语言    │
└─────────────────────────────────────────────────────────────────────────┘
```

对应源码位置：

| 文件 | 职责 |
|---|---|
| `ui/core/language_catalog.h/.c` | 静态词条目录：`s_source_map[]`（英文原文→规范 key）与 `s_default_entries[]`（内置英文兜底值），提供 `LanguageCatalog_ResolveKey`、`LanguageCatalog_DefaultText`、`LanguageCatalog_Hash`。 |
| `ui/core/language_manager.h/.c` | 运行时管理器：目录扫描、原子解析加载、哈希查词、复数格式化、回调派发。通过 LVGL 的 `lv_fs`（盘符 `A:`）读写文件，Linux 设备和 Windows 模拟器共用同一套代码。 |
| `ui/product/<product>/lang/*.txt` | 外部语言包文本文件（UTF-8），客户可直接修改，无需重新编译程序。 |
| `ui/product/<product>/business/...` | 产品业务层：保存各控件的英文原文，并实现重译回调 `ui_relocalize_ui()`。 |

---

## 3. 一条文字是怎么被翻译的？（核心查词流程）

假设当前已经加载了中文包 `0chinese.txt`，代码调用：

```c
LanguageManager_TranslateUi("Brightness");
```

内部执行路径（`ui/core/language_manager.c:1080-1100`）：

```
输入 source = "Brightness"
   │
   ▼ 1. LanguageCatalog_ResolveKey("Brightness")
      先查 s_source_map[] ──► 命中 { "Brightness", "luma" }，返回 key = "luma"
      （若未命中 s_source_map，则把 source 本身当 key 尝试直查）
   │
   ▼ 2. lm_find_entry("luma")
      计算 FNV-1a 哈希 ──► 查 s_entry_hash[1024] ──► O(1) 命中 s_entries[idx]
      得到 entry->text = "亮度"
   │
   ▼ 3. 返回结果
      • 若未找到 entry：原样返回 source（"Brightness"），绝不显示空字符串或崩溃
      • 若找到 entry：返回 "亮度"
```

### 再切到俄语、再切回英语时会发生什么？

- 切俄语：`LanguageManager_Load(2)` 把 `s_entries` 整体换成 `2russian.txt` 的词条；`ui_relocalize_ui()` 拿着**同一张英文小纸条** `"Brightness"` 再调一次直查，得到 `"Яркость"`。
- 切回英语：`LanguageManager_Load(1)` 把 `s_entries` 换成 `1english.txt`，同时 `s_source_lang = 1`；再拿 `"Brightness"` 直查，得到 `"Brightness"`。

因为小纸条始终是英文原文，所以无论连续切 10 次还是 100 次语言，永远不会越翻越偏。

---

## 4. 为什么有 `TranslateUi` 和 `TranslateLiteral` 两个函数？

这是看代码时最容易疑惑的地方。其实它们底层调的是**同一个函数 `lm_translate(source, literal)`**（`language_manager.c:1080-1109`），唯一差别在于**当前是英文包（`s_source_lang == 1`）时怎么处理细节差异**：

```c
if(literal && s_source_lang && !entry->customized) {
    return source;
}
return entry->text;
```

具体对比：

| 场景 | 使用接口 | 英文包且客户未改词条时 | 英文包但客户手动改了 `1english.txt` | 中文/俄文等非英文包 |
|---|---|---|---|---|
| **顶层菜单行、页面标题**（如 `"Date"` 对应 `1english.txt` 里的 `Date and Time`） | `LanguageManager_TranslateUi` (`literal=0`) | 返回语言包词条值（`"Date and Time"`） | 返回客户修改后的值 | 返回对应语言译文 |
| **写死在界面里的字面量**（开关 `"ON"/"OFF"`、带手工换行的弹窗文本、子菜单行、回放按钮） | `LanguageManager_TranslateLiteral` (`literal=1`) | **原样返回 `source`**（保留 `"OFF"` 全大写、保留弹窗 `\n` 手工换行） | **返回客户定制值**（`customized == 1`） | 返回对应语言译文 |

### 怎么判断 `entry->customized`？

解析语言包 `lm_parse_pack()` 时，每读到一个 `key = value`，都会拿它和 `LanguageCatalog_DefaultText(key)`（编译期内置英文表）做一次 `strcmp`：
- 一致 → `customized = 0`（说明客户没动过这个英文词条，英文模式下按 UI 原样显示）；
- 不一致 → `customized = 1`（说明客户刻意在 `1english.txt` 里定制了文案，即使调用 `TranslateLiteral` 也尊重客户的修改）。

### 缺失词条怎么兜底？

语言包加载解析时，如果文件里漏写了某个 key（或把等号右边留空）：
- 内存 `s_entries` 会自动用 `s_default_entries[]` 里的内置英文补齐缺失词条；
- 所以就算语言包被删掉一半内容，界面也只会回退成英文，不会出现乱码、空白或空指针崩溃。

---

## 5. 带数字的动态文本与多语言复数（`FormatCount`）

像待机时长 `"1 minute"` / `"5 minutes"` / `"1 минута"` / `"2 минуты"` / `"5 минут"` 这种**带变量的文本**，没法把 1~60 分钟全部写死成 60 条静态词条，而是用 `LanguageManager_FormatCount`（`language_manager.c:1020-1069`）：

```c
char standby_buf[32];
LanguageManager_FormatCount(standby_buf, sizeof(standby_buf),
                            "standbyMinutesFormat", UI_STATE_STANDBY_MINUTES, "%d minutes");
lv_label_set_text(label, standby_buf);
```

内部做三件事：

1. **按语言语法选复数后缀**：
   - **斯拉夫语系**（俄语/乌克兰语/白俄罗斯语/塞尔维亚语/克罗地亚语/波斯尼亚语，含西里尔原生名识别）：
     - 个位为 1 且非 11 → `_one`（例：`standbyMinutesFormat_one = %d мин.`）
     - 个位为 2~4 且非 12~14 → `_few`
     - 其余 → `_many`
   - **其它语言**（英语/中文等）：
     - `abs(n) == 1` → `_one`（英语 `%d minute`）
     - 其余 → `_other`（英语 `%d minutes`）
2. **逐级回退找格式串**：`当前包(base+suffix)` → `当前包(base)` → `内置默认(base+suffix)` → `内置默认(base)` → 调用方传入的 `default_fmt`。
3. **安全格式串校验（`lm_is_safe_int_fmt`）**：强制检查外部语言包里的格式串必须**恰好包含 1 个整型占位符（`%d/%i/%u`）**，禁止 `%s/%n/%*d` 或多个占位符，防止客户手误写错语言包导致 `lv_snprintf` 读栈崩溃。

---

## 6. 三条完整触发链路（启动 / 按键切换 / 后台 IPC）

### 链路 A：开机启动加载（`ui_app.c:318-347`）

```
ui_init()
  1. ui_self_check_page_screen_init() / ui_main_page_screen_init()   // 创建基础屏幕
  2. ui_app_bind_dialogs()                                           // 登记所有弹窗/自检/坏点标签到 s_dialog_text[]
  3. 登记 6 个页面标题到 s_titles[]                                   // 抄下初始英文标题
  4. LanguageManager_Init(app_args.lang_path)                        // 扫描目录 *.txt -> 填 s_packs[] 与 g_app.ui.language_item.labels[]
  5. lang_index = LanguageManager_FindById(app_args.language_index)  // 把命令行 -l 的 langId 映射成数组下标
  6. LanguageManager_Load(lang_index)                                // 原子解析语言包 -> 建 s_entry_hash[1024]
  7. menu_top_build() / menu_sub_build_all()                         // 构建顶层菜单与子菜单（此时已按新语言写入）
  8. LanguageManager_SetRelocalize(ui_relocalize_ui)                 // 注册全局重译回调
  9. LanguageManager_Relocalize()                                    // 把第 2、3 步建好的弹窗和标题统一刷一遍
```

> **注意 `langId` 与扫描下标的区别**：  
> 设备持久化的是 `[meta]` 里的 `langId`（例如中文 0、英文 1、俄文 2）。即使目录里增删了某个语言包导致扫描排序后的下标变化，`LanguageManager_FindById(lang_id)` 也会先按 `langId` 精确匹配，不会把语言选错。

### 链路 B：用户在设置菜单切换语言（`settings_declination_editor.c:185-210`）

用户在“设置 → Language”按下确认键进入编辑态（`LV_STATE_USER_1`）后，按上/下键触发 `apply_language_switch(obj, +1 / -1)`：

```
1. 若语言包总数 count <= 1，直接返回（不发无意义的 IPC）
2. 计算循环下标：next_index = (UI_STATE_LANGUAGE.index + delta + count) % count
3. 【关键：先加载，后改状态】调用 LanguageManager_Load(next_index)
      • Load 内部先 malloc 临时缓冲 next_entries 解析文件
      • 如果文件损坏/读取失败：直接 free 临时缓冲并返回 -1，旧语言表和界面状态完好无损！
      • 解析成功后才替换 s_entries、重建哈希表、更新 s_current 与 s_source_lang
4. 更新 UI_STATE_LANGUAGE.index，并把“语言”这一行右侧文字设为新语言名（如 "Русский"）
5. 取出持久化 ID：pack_id = LanguageManager_PackId(index)，通过 IPC 发送 SaveLanguageConfigRequest 保存到主机
6. 调用 LanguageManager_Relocalize() ──► 触发 ui_relocalize_ui() ──► 全界面瞬间刷新为新语言
```

### 链路 C：后台 IPC 通知同步语言与目录

涉及两类后台通知：

1. **用户通用配置通知**（`ui/ipc/notifications/notification_system_device_handler.c:209`）：  
   收到主控发来的语言配置时，不再直接覆盖数组下标，而是调用 `LanguageManager_SelectById(config->language)`：
   - 记录期望的目标 `s_target_lang_id`；
   - 如果此时语言包已经扫描完，立即通过 `FindById` 同步 `g_app.ui.language_item.index`；
   - 如果资源路径通知还没到，等后面扫完目录后，`lm_publish_names()` 会自动按之前记住的 `s_target_lang_id` 对齐选中项。
2. **资源路径通知**（`ui/product/<product>/business/app/ui_ipc_adapter.c:522-531`）：  
   收到 `UI_IPC_PRODUCT_EVENT_RESOURCE_PATH` 后调用 `LanguageManager_SyncFromResources()`：
   - 如果启动命令行显式传了 `-L / --langpath`（`s_explicit_dir == 1`），则保持命令行目录不被覆盖；
   - 否则若目录发生变化，则重新扫描新目录；仅当目标下标与 `LanguageManager_Current()` 不一致时才重新 `Load` 并 `Relocalize`，避免重复刷屏。

---

## 7. `ui_relocalize_ui()` 到底刷新了屏幕上哪些地方？

每次切换语言，`LanguageManager_Relocalize()` 都会回调产品层的 `ui_relocalize_ui()`（`ui_app.c:284-297`），按模块把界面扫一遍：

| 顺序 | 调用函数 | 覆盖范围 | 英文原文存在哪？ | 翻译接口 |
|---|---|---|---|---|
| 1 | `ui_app_relocalize_dialogs()` | 确认弹窗、恢复出厂弹窗、信息弹窗、日期/时间确认键、数字输入确认/取消、坏点/亮点修复菜单、自检页标题与 7 项状态 | `s_dialog_text[80]`（`ui_app.c:140`，值拷贝保存） | `TranslateLiteral` |
| 2 | `ui_app_refresh_info()` | 系统信息页动态字段与带单位文本 | 业务格式化函数内现场生成 | `TranslateLiteral` / `FormatCount` |
| 3 | 遍历 `s_titles[6]` | 菜单第 1/2 页、设置页、分划板页、距离页、校准页共 6 个标题 | `s_titles[].source`（`ui_app.c:256`） | `TranslateUi` |
| 4 | `menu_top_relocalize()` | 顶层菜单所有行（文字行 + 开关 `ON/OFF`） | `s_rows[].item_source`（`builder.c:274`） | 文字用 `TranslateUi`，开关用 `TranslateLiteral` |
| 5 | `menu_sub_relocalize()` | 所有子菜单分组行（文字行 + 开关 `ON/OFF`） | 静态配置表 `row_desc->item`（`subuilder.c:137`） | 文字用 `TranslateLiteral`，开关用 `TranslateLiteral` |
| 6 | `playback_page_relocalize()` | 回放页筛选栏/操作按钮、返回/上下页、表头列、存储计数 | `s_button_sources[]`（`playback_page.c:85`）与 `pb_model_columns()` | `TranslateLiteral`（表头 `Time` 非英文时优先 `Date Created`） |

此外，在 `ui_app_apply_label_text()`（`ui_app.c:114-133`）里还顺手处理了**弹窗自动换行排版**：
- 英文模式下弹窗文案带有设计师写死的 `\n`，宽度设为 `LV_SIZE_CONTENT`；
- 非英文模式（中文/俄文字符宽度与断行位置不同）自动切为 `lv_pct(100)` + `LV_LABEL_LONG_WRAP`，防止俄语长句裁切或溢出弹窗边界。

---

## 8. 语言包文件格式规范

以 `ui/product/bs7535/lang/0chinese.txt` 为例：

```ini
[meta]
langId   = 0
language = 中文
langType = 中文

[video]
luma     = 亮度
contrast = 对比度
```

解析器规则（`language_manager.c`）：
- 编码：UTF-8（自动跳过 UTF-8 BOM）；兼容 Windows `CRLF` 与 Linux `LF` 换行。
- 注释与分组：`#`、`;`、`//` 开头视为注释，`[...]` 视为分组标题，自动忽略。
- 必填元信息：`language`（菜单显示名）与 `langType`（语言包类型名）缺一不可；`langId` 可选，缺失时自动从文件名开头的数字推断（如 `2russian.txt` → `2`）。
- 转义字符：支持 `\n`、`\r`、`\t`、`\\`、`\"`。
- 重复 key：后出现的覆盖先出现的（last-wins）；单文件最大 64 KB，单包最多 512 个词条，单目录最多加载 16 个语言包。

---

## 9. 日常开发速查（How-to & 排错）

### Q1：新增一条需要多语言翻译的界面文案，要改哪里？

按顺序做 4 步：
1. **语言包**：在 `bs7535/lang/*.txt` 和 `zk1756/lang/*.txt` 里加上对应的 `myNewKey = 译文`；
2. **目录表**：在 `ui/core/language_catalog.c` 的 `s_source_map[]` 加上 `{ "My New Text", "myNewKey" }`，在 `s_default_entries[]` 加上 `{ "myNewKey", "My New Text" }`；
3. **业务代码**：
   - 如果是菜单表行，把英文写进 `pages.c` / `subpages.c` 对应表项即可，`menu_top_relocalize` / `menu_sub_relocalize` 会自动接管；
   - 如果是弹窗或静态标签，用 `ui_app_set_text(label, "My New Text")` 注册；
   - 如果是带数字的动态文本，用 `LanguageManager_FormatCount`；
4. **运行测试**：执行下方回归测试确认词条覆盖、字体字形（Webnar+MiSans）和真 LVGL 渲染全部通过。

### Q2：想新增一种新语言（例如法语），需要改 C 代码吗？

**不需要改 C 代码**（除非需要全新字体字形或特殊复数规则）：
- 把翻译好的 `3french.txt`（`[meta]` 写好 `langId = 3`、`language = Français`、`langType = French`）放到语言包目录即可；
- 开机扫描会自动发现并加入设置菜单的“Language”切换列表（上限 16 个包）。

### Q3：切完语言后，发现某个控件的字没变，怎么排查？

按以下 4 点从上往下查，基本 1 分钟定位：
1. **有没有走登记/重译？** 直接调了 `lv_label_set_text(lbl, "Foo")` 而没用 `ui_app_set_text`、也没在 `ui_relocalize_ui()` 里刷新，切语言时当然不会变；
2. **`s_source_map` 里有没有这条英文？** 传给 `TranslateUi/Literal` 的英文必须与 `language_catalog.c` 里的 `s_source_map` 精确一致（含大小写、标点、换行）；
3. **语言包里有没有对应 key？** 检查目标 `.txt` 中是否存在该 key 且等号右侧非空；
4. **字体缺字？** 如果显示成方块/空白而不是英文，说明译文里的字符不在当前字体库内，跑 `language_packs` 测试会直接报出缺失的 Unicode 码点。

### Q4：怎么跑全套多语言回归测试？

在 `07_Code/UiCode` 目录下（Windows 建议使用 MSYS2 UCRT64 终端）：

```bash
# 1. 核心管理器单元测试（原子加载、哈希查找、复数、格式串安全、直查语义等）
bash tools/tests/language_manager/run.sh

# 2. 完整语言包与字形覆盖校验（bs7535 + zk1756）
python tools/tests/language_packs/run.py --cc gcc

# 3. 产品层多语言与聚焦写入检查（bs7535 + zk1756）
python tools/tests/product_language/run.py --cc gcc

# 4. BS7535 真实 LVGL 控件树集成测试（分别从语言 0/1/2 冷启动并切换验证）
python tools/tests/bs7535_language/run.py --cc gcc --build-dir <cmake-build-dir>
```
