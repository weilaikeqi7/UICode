//
// 多语言管理器（LanguageManager）
//
// 把 rg26a 老工程里“ini/txt 语言包 + 索引目录”的多语言机制升级为增强型
// 架构（zk1756 / bs7535 共享）。本模块负责：扫描语言包目录、解析结构化语言包、
// 按 key（FNV-1a 哈希加速）取词、复数规则格式化、持久化 langId 映射，以及在
// 语言切换后触发产品层的界面文本刷新；它不依赖任何产品层代码。
//
// 设计要点：
//   1. 客户友好型纯文本语言包：UTF-8 编码，一行一个 "key = value"；
//      支持 [section] 分组标题（如 [meta]、[common]、[menu.top]）、
//      转义序列（\n、\r、\t、\\、\"）、可选双引号包裹值（保留首尾空格），
//      以及固定持久化 ID（langId = 0/1/2）。客户用记事本即可直接编辑或新增语言。
//   2. 单一权威词条目录（LanguageCatalog）：UI 英文字面量 -> 规范 key 的映射表
//      与编译期默认英文兜底表统一收敛在 language_catalog.{h,c}，避免多处重复维护。
//   3. LVGL 界面热更新：切换语言后由产品层注册的回调刷新现有 label
//      （见 LanguageManager_SetRelocalize / LanguageManager_Relocalize）。
//   4. 词条缺失时安全回退：LanguageManager_Text() 返回 key 本身，
//      LanguageManager_TextOr() 返回显式 fallback，LanguageManager_TranslateUi()
//      返回原文字面量，保证稀疏语言包或未翻译词条永远可用。
//   5. 源语言（英文）包智能定制：英文包下未定制词条保持 UI 原文（防止 OFF->Off 等
//      大小写漂移并保留多行换行），但若客户在 1english.txt 中主动修改了某条英文文案，
//      TranslateUi 与 TranslateLiteral 均会优先应用客户定制文案。
//
// 语言包目录的优先级（由高到低）：
//   a) 命令行 -L / --langpath 指定的目录；
//   b) 主控通过 IPC 下发的资源路径中的 translate 目录（g_app.resources.translate）；
//   c) 默认目录 ./assets/lang/（模拟器使用 UI_SIMULATOR_LANG_PATH）。
//

#ifndef UI_CORE_LANGUAGE_MANAGER_H
#define UI_CORE_LANGUAGE_MANAGER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 语言包数量上限（目录里超过该数量的包不会被索引） */
#define LANGUAGE_MANAGER_MAX_PACKS   16
/* 单个语言包可加载的词条数量上限（从 256 扩容至 512） */
#define LANGUAGE_MANAGER_MAX_ENTRIES 512
/* 语言显示名 / 语言包名的最大字节数（含结尾 0） */
#define LANGUAGE_MANAGER_NAME_MAX    24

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

/* 第 index 个语言包的持久化 ID（langId 值，未指定时等于扫描下标），越界返回 -1 */
int LanguageManager_PackId(int index);

/* 按持久化 lang_id 查找对应的语言包下标；未命中时若 lang_id 为有效下标则返回之，否则返回 -1 */
int LanguageManager_FindById(int lang_id);

/*
 * 按持久化 lang_id 选中目标语言并同步到 g_app.ui.language_item.index。
 * 若此时尚未完成目录扫描，会暂存该 lang_id，待后续扫描目录建立索引时自动映射。
 * 返回映射后的语言包下标；尚未索引或未命中时返回 -1。
 */
int LanguageManager_SelectById(int lang_id);

/* 当前已加载的语言包是否为源语言（英文）包（返回 1 表示是，0 表示否） */
int LanguageManager_IsSourceLanguage(void);

/*
 * 按数量复数规则格式化文本（支持斯拉夫语 _one / _few / _many 与英语等 _one / _other
 * 后缀词条，未配置复数后缀时自动回退到 base_key 或 default_fmt，并对格式串做安全校验）。
 */
void LanguageManager_FormatCount(char * buf, size_t buf_size,
                                 const char * base_key, int count,
                                 const char * default_fmt);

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
 * 按语言包语义直查翻译（入参为界面源码英文原文或规范 key）：
 *   经 LanguageCatalog_ResolveKey() 解析规范 key 后查当前语言包；
 *   英文包下仍返回语言包词条值（如 "Date" -> "Date and Time"、"OFF" -> "Off"）；
 *   未命中时原样返回入参指针。
 */
const char * LanguageManager_TranslateUi(const char * source);

/*
 * 按字面量保真语义直查翻译（入参为界面源码英文原文或规范 key，用于对话框、开关 ON/OFF、子菜单行等）：
 *   经 LanguageCatalog_ResolveKey() 解析规范 key 后查当前语言包；
 *   当前语言包是源语言（英文）且未在 1english.txt 中专门定制该词条时，原样返回入参
 *   （保留手工换行与原有大小写）；若客户在 1english.txt 中定制了该词条，则返回定制值。
 */
const char * LanguageManager_TranslateLiteral(const char * source);

/* 注册语言切换后的界面刷新回调（可为 NULL，表示不刷新） */
void LanguageManager_SetRelocalize(language_manager_relocalize_cb_t cb);

/* 触发一次界面刷新（语言加载完成后由产品层调用） */
void LanguageManager_Relocalize(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_CORE_LANGUAGE_MANAGER_H */
