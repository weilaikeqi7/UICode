//
// 多语言管理器（LanguageManager）
//
// 把 rg26a 老工程里“ini/txt 语言包 + 索引目录”的多语言机制搬到了新 UI
// （zk1756 / bs7535）。本模块只负责：扫描语言包目录、加载语言包、按 key 取词、
// 以及在语言切换后触发产品层的界面文本刷新；它不依赖任何产品层代码，也不关心
// 具体界面上有多少控件。
//
// 设计要点：
//   1. 语言包是运行期资源（和 fonts / images 一样部署在文件系统上），不做编译期
//      代码生成；新增或修改语言只需替换 txt 文件，不必重新编译 UI。
//   2. 语言包格式沿用 rg26a：纯 UTF-8 文本，一行一个 "key = value"；
//      其中 language 是该语言的显示名（菜单里显示的名字），langType 是语言包名，
//      其余全部是界面词条。空行、以 ; # / 开头的行会被忽略。
//   3. LVGL 没有“文本热更新”机制：切换语言后必须由产品层把界面上已有的 label
//      重新写一遍（见 LanguageManager_SetRelocalize / LanguageManager_Relocalize），
//      这与 rg26a 的 setupMenuLanguage() 重建菜单是同一思路。
//   4. 词条缺失时回退：LanguageManager_Text() 返回 key 本身，
//      LanguageManager_TranslateUi() 返回传入的原文指针，因此未翻译的界面文本
//      仍然可用（例如后续新增、语言包里还没有的条目）。
//   5. 源语言（英文）包特殊处理：英文包（langType=English，或文件名带 english
//      的包，如 1english.txt）里的词条值就是界面代码里写死的英文原文。若英文也走
//      “英文原文 → key → 词条值”的映射，界面会出现 OFF→Off、Outline→Contour、
//      Setting→Settings 这类英文漂移，还会丢掉原文里的换行。因此加载英文包时
//      TranslateUi 对原文一律原样返回；只有反向查到的旧译文（其他语言的显示文本）
//      才换回英文词条值，保证“其它语言 → 英文”切换仍然有效。
//
// 语言包目录的优先级（由高到低）：
//   a) 命令行 -L / --langpath 指定的目录；
//   b) 主控通过 IPC 下发的资源路径中的 translate 目录（g_app.resources.translate）；
//   c) 默认目录 ./assets/lang/（模拟器使用 UI_SIMULATOR_LANG_PATH）。
//

#ifndef UI_CORE_LANGUAGE_MANAGER_H
#define UI_CORE_LANGUAGE_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 语言包数量上限（目录里超过该数量的包不会被索引） */
#define LANGUAGE_MANAGER_MAX_PACKS 16
/* 单个语言包可加载的词条数量上限 */
#define LANGUAGE_MANAGER_MAX_ENTRIES 256
/* 语言显示名 / 语言包名的最大字节数（含结尾 0） */
#define LANGUAGE_MANAGER_NAME_MAX  24

/* 语言切换后的界面刷新回调（由产品层注册） */
typedef void (* language_manager_relocalize_cb_t)(void);

/*
 * 初始化：扫描 lang_dir 下的 *.txt 语言包并建立索引。
 * lang_dir 为非空串时作为显式目录，优先于后续 IPC 路径（即使命令行目录无效）。
 * lang_dir 为 NULL 或空串时使用默认目录，允许后续 IPC 路径替换。
 * 返回值：0 = 至少找到一个可用语言包；-1 = 目录无效或没有可用语言包。
 * 注意：初始化成功时会把语言名同步到 g_app.ui.language_item（供菜单显示）。
 */
int LanguageManager_Init(const char * lang_dir);

/*
 * 未指定显式目录时，同步 IPC 翻译资源目录；IPC 路径为空时使用默认目录。
 * 路径改变时重建索引，调用方随后按 language_item.index 加载语言包。
 * 同一有效路径的重复通知保留已加载语言；上次扫描失败时允许重试。
 * 返回值：0 = 已有/已成功建立索引；-1 = 当前选定目录没有可用语言包。
 */
int LanguageManager_SyncFromResources(void);

/* 释放已加载的词条表（索引里的目录/文件名会清空） */
void LanguageManager_Deinit(void);

/* 重新扫描当前目录；若之前已选中某个语言包，会重新加载它（越界时回退到第 0 个） */
int LanguageManager_Reload(void);

/* 当前使用的语言包目录（原生路径）。未初始化时为空串。 */
const char * LanguageManager_Directory(void);

/* 已索引的语言包个数 */
int LanguageManager_Count(void);

/* 当前已加载的语言包下标，未加载时为 -1 */
int LanguageManager_Current(void);

/* 第 index 个语言包的显示名（语言包里的 language 值），越界返回 NULL */
const char * LanguageManager_PackLangName(int index);

/* 第 index 个语言包的名字（语言包里的 langType 值），越界返回 NULL */
const char * LanguageManager_PackName(int index);

/* 第 index 个语言包的文件名（不含目录），越界返回 NULL */
const char * LanguageManager_PackFile(int index);

/*
 * 加载第 index 个语言包。index 越界时自动收敛到有效范围。
 * 返回值：0 = 成功；-1 = 没有可用语言包或读取失败。
 */
int LanguageManager_Load(int index);

/*
 * 按 key 取词。key 不存在或未加载时返回 key 本身（保证不会返回 NULL）。
 */
const char * LanguageManager_Text(const char * key);

/*
 * 按 key 取词，缺失时返回 fallback（fallback 为 NULL 时等同于 Text）。
 */
const char * LanguageManager_TextOr(const char * key, const char * fallback);

/*
 * 把界面上已有的文本翻译成当前语言：
 *   1) 先按“当前语言包中某条词条的译文”反查（支持连续切换语言时替换上一次的译文）；
 *   2) 再按内置英文映射表反查（界面代码里存在大量英文字面量）；
 *   3) 都没有命中时原样返回入参指针 —— 调用方可以据此判断“无需重设文本”。
 * 当前语言包是源语言（英文）包时，只有 1)/2) 反查到的旧译文会被换成英文词条值，
 * 3) 命中的界面原文原样返回（见 language_manager.c 里的 s_source_lang）。
 */
const char * LanguageManager_TranslateUi(const char * text);

/*
 * 把界面代码里写死的原文翻译成当前语言（对话框、开关 ON/OFF、子菜单行等）。
 * 当前语言包是源语言（英文）时原文一律原样返回（保留手工换行与
 * 原有大小写）；其它语言下行为与 TranslateUi 一致。
 */
const char * LanguageManager_TranslateLiteral(const char * text);

/* 注册语言切换后的界面刷新回调（可为 NULL，表示不刷新） */
void LanguageManager_SetRelocalize(language_manager_relocalize_cb_t cb);

/* 触发一次界面刷新（语言加载完成后由产品层调用） */
void LanguageManager_Relocalize(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_CORE_LANGUAGE_MANAGER_H */
