/*
 * i18n —— 统一多语言引擎（Layer 3 公共 UI 工具包，本目录最大组件）。
 *
 * 职责：管理语言包目录（外挂 lang/ 下的 .txt 语言包 + 产品内置回退包）、当前语言词表、
 * 按 key/源码原文取词、复数格式化与语言热切换通知。
 *
 * 语言目录优先级：explicit_dir（命令行显式指定，锁定）> IPC 下发的 translate
 * 目录（ui_i18n_sync_ipc_dir 动态重扫）> default_dir（产品默认 ./assets/lang/）。
 * 外部目录一个 txt 都没有时，整表回落产品内置语言包，保证裸固件可用。
 *
 * 取词回退链（ui_i18n_text_or）：
 *   当前词表（内置底包 + 外部 txt 覆盖）-> 内置「源语言」包 -> fallback/key 本身。
 * ui_i18n_tr 先把源码原文经 catalog->source_map 映射为规范 key 再走上述链；
 * ui_i18n_tr_literal 额外保证「源语言且未被外部 txt 定制」时字面量原样返回。
 *
 * 对外 API 概览：
 *   生命周期：init / sync_ipc_dir / deinit
 *   包查询：pack_count / current_index / current_lang_id / is_source_lang /
 *           directory / pack_*（按索引）/ find_by_lang_id
 *   切换：load_index / select_by_lang_id（记录 pending，目录未就绪时延迟生效）
 *   取词：text / text_or / tr / tr_literal / format_count（安全复数格式化）
 *   观察者：add_listener / clear_listeners / notify_listeners（热切换刷新界面）
 *
 * 产品层用法：product_descriptor 启动时以产品静态 catalog（内置包 + 原文映射表）
 * 调 init；ipc_bridge 收到语言设置/翻译目录通知时调 select_by_lang_id /
 * sync_ipc_dir，随后 notify_listeners 让各视图重取文本。
 * 所有权：catalog 及其字符串必须是静态/长生命周期，引擎只存指针不拷贝；
 * 取词返回的指针指向引擎内部词表或 catalog，调用方不得 free，
 * 且在下一次 load/deinit 后失效（不要长期缓存）。
 *
 * 线程约束：内部为无锁全局状态且走 lv_fs，只能在 UI 线程调用；
 * IPC 线程的语言/目录变更须经事件队列转投 UI 线程处理。
 */
#ifndef UI_KIT_I18N_H
#define UI_KIT_I18N_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_I18N_MAX_PACKS     16U  /* 语言包目录最多收录 16 种语言 */
#define UI_I18N_MAX_ENTRIES   512U /* 单语言词表上限（须 <=32767，哈希索引为 int16_t） */
#define UI_I18N_NAME_MAX      32U  /* 语言显示名/包名缓冲长度（含结尾 NUL） */
#define UI_I18N_MAX_LISTENERS 8U   /* 语言切换观察者槽位数 */

typedef enum {
    UI_I18N_PLURAL_OTHER  = 0, /* 中/日等无复数变形或简单回落 */
    UI_I18N_PLURAL_EN     = 1, /* 英语：n==1 -> _one，其余 _other */
    UI_I18N_PLURAL_SLAVIC = 2, /* 俄语：_one / _few / _many */
    UI_I18N_PLURAL_ARABIC = 3, /* 阿拉伯语：_zero / _one / _two / _few / _many / _other */
} ui_i18n_plural_rule_t;

typedef struct {
    const char * key;
    const char * text;
} ui_i18n_entry_kv_t;

typedef struct {
    const char * source;
    const char * key;
} ui_i18n_source_map_t;

typedef struct {
    int                        lang_id;
    const char *               lang_name;
    const char *               pack_name;
    ui_i18n_plural_rule_t      plural_rule;
    const ui_i18n_entry_kv_t * entries;
    size_t                     entry_count;
} ui_i18n_builtin_pack_t;

/* 产品词条目录：全部为静态只读数据，引擎只持有指针（见文件头所有权约定）。 */
typedef struct {
    int                            source_lang_id; /* 源语言 ID（zk/bs=1 英文，rg26c=0 中文） */
    const ui_i18n_source_map_t *   source_map;     /* 可选：源码原文 -> 规范 key 映射表 */
    size_t                         source_map_count;
    const ui_i18n_builtin_pack_t * builtin_packs;  /* 内置默认回退语言包列表 */
    size_t                         builtin_pack_count;
} ui_i18n_catalog_t;

typedef void (*ui_i18n_listener_cb_t)(void * ctx);

/*
 * 注册产品词条目录并扫描语言包元数据（explicit_dir 非空时优先且锁定目录，忽略后续 IPC 路径）。
 * 仅扫描包元数据不加载词条，除非未初始化前已通过 select_by_lang_id 预置了 pending 意向（扫描成功后自动加载）。
 * 成功返回 0，失败返回 -1。
 */
int ui_i18n_init(const ui_i18n_catalog_t * catalog, const char * explicit_dir, const char * default_dir);

/*
 * 未指定 explicit_dir 时，按 IPC 下发的 translate 目录重扫
 * （有外部 .txt 则仅以扫描到的包建表并用内置包打底词条，无 .txt 则整表回落内置包）。
 * 重扫优先应用尚未生效的语言 ID，其次保持当前语言。
 * 成功返回 0，失败返回 -1。
 */
int ui_i18n_sync_ipc_dir(const char * ipc_translate_dir);

void ui_i18n_deinit(void);

int ui_i18n_pack_count(void);
int ui_i18n_current_index(void);
int ui_i18n_current_lang_id(void);
bool ui_i18n_is_source_lang(void);
bool ui_i18n_is_rtl(void);
const char * ui_i18n_directory(void);

const char * ui_i18n_pack_lang_name(int index);
const char * ui_i18n_pack_name(int index);
const char * ui_i18n_pack_file(int index);
int ui_i18n_pack_lang_id(int index);

/* 按 lang_id 查找包索引；未命中时若 lang_id 在 [0, pack_count) 内则按数组下标回退兼容旧语义，找不到返回 -1。 */
int ui_i18n_find_by_lang_id(int lang_id);
/* 加载指定包并取消旧的待选语言；index 越界自动夹取；成功返回 0，失败返回 -1。 */
int ui_i18n_load_index(int index);
/* 记录语言意向并按需加载；包未就绪时意向保留待 init/重扫后兑现；
 * 成功返回包索引 >= 0，失败或包未就绪返回 -1（区别于 init/sync_ipc_dir/load_index 的 0/-1 返回值）。 */
int ui_i18n_select_by_lang_id(int lang_id);

/* 按规范 key 取词；缺失时依次查当前包 -> 内置默认源包 -> fallback/key。 */
const char * ui_i18n_text(const char * key);
const char * ui_i18n_text_or(const char * key, const char * fallback);

/* 按源码原文查词（经 source_map 解析规范 key 后查当前包；包值优先）。 */
const char * ui_i18n_tr(const char * source);

/* 字面量保真语义：当前为源语言且该词条未被外部 txt 定制时原样返回 source。 */
const char * ui_i18n_tr_literal(const char * source);

/* 安全复数格式化（对 %d/%i/%u 占位符严格校验，防止外部 txt 注入非法 printf 格式串）。
 * 仅查当前已加载词表（不走内置源语言包回退），依次尝试带复数后缀 key -> 裸 base_key -> default_fmt -> "%d"。 */
void ui_i18n_format_count(char * buf, size_t buf_size,
                          const char * base_key, int count,
                          const char * default_fmt);

/* 语言切换观察者（热切换时通知各界面刷新文本）；
 * add_listener 按 (cb, ctx) 幂等去重，最多注册 UI_I18N_MAX_LISTENERS（8）个，满或 cb==NULL 返回 false。 */
bool ui_i18n_add_listener(ui_i18n_listener_cb_t cb, void * ctx);
void ui_i18n_clear_listeners(void);
void ui_i18n_notify_listeners(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_I18N_H */
