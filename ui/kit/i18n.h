#ifndef UI_KIT_I18N_H
#define UI_KIT_I18N_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_I18N_MAX_PACKS     16U
#define UI_I18N_MAX_ENTRIES   512U
#define UI_I18N_NAME_MAX      32U
#define UI_I18N_MAX_LISTENERS 8U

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

typedef struct {
    int                            source_lang_id; /* 源语言 ID（zk/bs=1 英文，rg26c=0 中文） */
    const ui_i18n_source_map_t *   source_map;     /* 可选：源码原文 -> 规范 key 映射表 */
    size_t                         source_map_count;
    const ui_i18n_builtin_pack_t * builtin_packs;  /* 内置默认回退语言包列表 */
    size_t                         builtin_pack_count;
} ui_i18n_catalog_t;

typedef void (*ui_i18n_listener_cb_t)(void * ctx);

/* 注册产品词条目录并扫描语言包目录（explicit_dir 非空时优先于后续 IPC 路径）。 */
int ui_i18n_init(const ui_i18n_catalog_t * catalog, const char * explicit_dir, const char * default_dir);

/* 未指定 explicit_dir 时，按 IPC 下发的 translate 目录重扫并保留/合并内置语言包。 */
int ui_i18n_sync_ipc_dir(const char * ipc_translate_dir);

void ui_i18n_deinit(void);

int ui_i18n_pack_count(void);
int ui_i18n_current_index(void);
int ui_i18n_current_lang_id(void);
bool ui_i18n_is_source_lang(void);
const char * ui_i18n_directory(void);

const char * ui_i18n_pack_lang_name(int index);
const char * ui_i18n_pack_name(int index);
const char * ui_i18n_pack_file(int index);
int ui_i18n_pack_lang_id(int index);

int ui_i18n_find_by_lang_id(int lang_id);
int ui_i18n_load_index(int index);
int ui_i18n_select_by_lang_id(int lang_id);

/* 按规范 key 取词；缺失时依次查当前包 -> 内置默认源包 -> fallback/key。 */
const char * ui_i18n_text(const char * key);
const char * ui_i18n_text_or(const char * key, const char * fallback);

/* 按源码原文查词（经 source_map 解析规范 key 后查当前包；包值优先）。 */
const char * ui_i18n_tr(const char * source);

/* 字面量保真语义：当前为源语言且该词条未被外部 txt 定制时原样返回 source。 */
const char * ui_i18n_tr_literal(const char * source);

/* 安全复数格式化（对 %d/%i/%u 占位符严格校验，防止外部 txt 注入非法 printf 格式串）。 */
void ui_i18n_format_count(char * buf, size_t buf_size,
                          const char * base_key, int count,
                          const char * default_fmt);

/* 语言切换观察者（热切换时通知各界面刷新文本）。 */
bool ui_i18n_add_listener(ui_i18n_listener_cb_t cb, void * ctx);
void ui_i18n_clear_listeners(void);
void ui_i18n_notify_listeners(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_I18N_H */
