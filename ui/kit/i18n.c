#include "ui/kit/i18n.h"
#include "ui/base/log.h"

#include "lvgl/lvgl.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define I18N_PATH_MAX      256U
#define I18N_KEY_MAX       128U
#define I18N_TEXT_MAX      256U
#define I18N_FILE_MAX      65536U
#define I18N_SCAN_MAX      64U
#define I18N_FILE_NAME_MAX 64U
#define I18N_HASH_SIZE     1024U
#define I18N_HASH_MASK     (I18N_HASH_SIZE - 1U)

typedef struct {
    uint32_t key_hash;
    uint8_t  customized;
    char     key[I18N_KEY_MAX];
    char     text[I18N_TEXT_MAX];
} i18n_entry_t;

typedef struct {
    char                  path[I18N_PATH_MAX]; /* 空串表示纯内置语言包 */
    char                  file[I18N_FILE_NAME_MAX];
    char                  lang_name[UI_I18N_NAME_MAX];
    char                  pack_name[UI_I18N_NAME_MAX];
    int                   lang_id;
    ui_i18n_plural_rule_t plural_rule;
    int                   builtin_index; /* >=0 关联内置回退包索引，-1 无内置 */
} i18n_pack_t;

typedef struct {
    ui_i18n_listener_cb_t cb;
    void *                ctx;
} i18n_listener_t;

static const ui_i18n_catalog_t * s_catalog;
static i18n_pack_t s_packs[UI_I18N_MAX_PACKS];
static int s_pack_count;
static char s_dir[I18N_PATH_MAX];
static char s_default_dir[I18N_PATH_MAX];
static int s_explicit_dir;

static i18n_entry_t * s_entries;
static int s_entry_count;
static int16_t s_hash[I18N_HASH_SIZE];
static int s_current = -1;
static int s_pending_lang_id = -1;
static bool s_is_source_lang;

static i18n_listener_t s_listeners[UI_I18N_MAX_LISTENERS];
static size_t s_listener_count;

/* ---- 基础字符串与哈希工具 ---- */

static uint32_t fnv1a_hash(const char * s)
{
    uint32_t h = 2166136261U;
    for(const unsigned char * p = (const unsigned char *)s; *p != '\0'; p++) {
        h ^= (uint32_t)*p;
        h *= 16777619U;
    }
    return h;
}

static void str_copy(char * dst, size_t cap, const char * src)
{
    if(dst == NULL || cap == 0U) return;
    if(src == NULL) {
        dst[0] = '\0';
        return;
    }
    size_t n = strlen(src);
    if(n >= cap) n = cap - 1U;
    if(n > 0U) memcpy(dst, src, n);
    dst[n] = '\0';
}

static void hash_rebuild(const i18n_entry_t * entries, int count)
{
    for(size_t i = 0; i < I18N_HASH_SIZE; i++) s_hash[i] = -1;
    if(entries == NULL || count <= 0) return;
    for(int i = 0; i < count; i++) {
        uint32_t slot = entries[i].key_hash & I18N_HASH_MASK;
        while(s_hash[slot] >= 0) slot = (slot + 1U) & I18N_HASH_MASK;
        s_hash[slot] = (int16_t)i;
    }
}

static const i18n_entry_t * find_loaded_entry(const char * key)
{
    if(s_entries == NULL || s_entry_count <= 0 || key == NULL || key[0] == '\0') return NULL;
    uint32_t h = fnv1a_hash(key);
    uint32_t slot = h & I18N_HASH_MASK;
    for(size_t probe = 0; probe < I18N_HASH_SIZE; probe++) {
        int16_t idx = s_hash[slot];
        if(idx < 0) return NULL;
        if(s_entries[idx].key_hash == h && strcmp(s_entries[idx].key, key) == 0) {
            return &s_entries[idx];
        }
        slot = (slot + 1U) & I18N_HASH_MASK;
    }
    return NULL;
}

static const char * lookup_builtin_pack_entry(int builtin_idx, const char * key)
{
    if(s_catalog == NULL || builtin_idx < 0 ||
       (size_t)builtin_idx >= s_catalog->builtin_pack_count || key == NULL) {
        return NULL;
    }
    const ui_i18n_builtin_pack_t * bp = &s_catalog->builtin_packs[builtin_idx];
    for(size_t i = 0; i < bp->entry_count; i++) {
        if(strcmp(bp->entries[i].key, key) == 0) return bp->entries[i].text;
    }
    return NULL;
}

static int find_builtin_by_lang_id(int lang_id)
{
    if(s_catalog == NULL) return -1;
    for(size_t i = 0; i < s_catalog->builtin_pack_count; i++) {
        if(s_catalog->builtin_packs[i].lang_id == lang_id) return (int)i;
    }
    return -1;
}

static const char * resolve_canonical_key(const char * source)
{
    if(source == NULL || source[0] == '\0' || s_catalog == NULL || s_catalog->source_map == NULL) {
        return source;
    }
    for(size_t i = 0; i < s_catalog->source_map_count; i++) {
        if(strcmp(s_catalog->source_map[i].source, source) == 0) {
            return s_catalog->source_map[i].key;
        }
    }
    return source;
}

/* ---- 文本语言包解析器（UTF-8 BOM / [section] / 转义 / 引号） ---- */

static char * trim_inplace(char * s)
{
    while(*s != '\0' && (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')) s++;
    size_t len = strlen(s);
    while(len > 0U && (s[len - 1U] == ' ' || s[len - 1U] == '\t' || s[len - 1U] == '\r' ||
                       s[len - 1U] == '\n')) {
        s[--len] = '\0';
    }
    return s;
}

static void unescape_value(const char * src, char * dst, size_t cap)
{
    size_t out = 0U;
    size_t len = strlen(src);
    size_t start = 0U;
    size_t end = len;

    if(len >= 2U && src[0] == '"' && src[len - 1U] == '"') {
        start = 1U;
        end = len - 1U;
    }

    for(size_t i = start; i < end && out + 1U < cap; i++) {
        if(src[i] == '\\' && i + 1U < end) {
            char next = src[++i];
            switch(next) {
            case 'n': dst[out++] = '\n'; break;
            case 'r': dst[out++] = '\r'; break;
            case 't': dst[out++] = '\t'; break;
            case '\\': dst[out++] = '\\'; break;
            case '"': dst[out++] = '"'; break;
            default:
                if(out + 2U < cap) {
                    dst[out++] = '\\';
                    dst[out++] = next;
                }
                break;
            }
        } else {
            dst[out++] = src[i];
        }
    }
    dst[out] = '\0';
}

static bool read_file_bytes(const char * lv_path, char ** out_buf, size_t * out_len)
{
    lv_fs_file_t f;
    if(lv_fs_open(&f, lv_path, LV_FS_MODE_RD) != LV_FS_RES_OK) return false;

    char * buf = (char *)malloc(I18N_FILE_MAX + 1U);
    if(buf == NULL) {
        lv_fs_close(&f);
        return false;
    }

    size_t total = 0U;
    while(total < I18N_FILE_MAX) {
        uint32_t got = 0U;
        lv_fs_res_t res = lv_fs_read(&f, buf + total, (uint32_t)(I18N_FILE_MAX - total), &got);
        if(res != LV_FS_RES_OK) {
            free(buf);
            lv_fs_close(&f);
            return false;
        }
        if(got == 0U) break;
        total += got;
    }
    lv_fs_close(&f);
    buf[total] = '\0';
    *out_buf = buf;
    *out_len = total;
    return true;
}

static bool has_txt_ext(const char * name)
{
    size_t len = strlen(name);
    if(len < 4U) return false;
    const char * ext = name + len - 4U;
    return (ext[0] == '.' && (ext[1] == 't' || ext[1] == 'T') &&
            (ext[2] == 'x' || ext[2] == 'X') && (ext[3] == 't' || ext[3] == 'T'));
}

static ui_i18n_plural_rule_t infer_plural_rule(int lang_id, const char * lang_name)
{
    if(lang_id == 2) return UI_I18N_PLURAL_SLAVIC;
    if(lang_id == 3) return UI_I18N_PLURAL_ARABIC;
    if(lang_name != NULL) {
        if(strstr(lang_name, "Рус") != NULL || strstr(lang_name, "Rus") != NULL) {
            return UI_I18N_PLURAL_SLAVIC;
        }
        if(strstr(lang_name, "العرب") != NULL || strstr(lang_name, "Arab") != NULL) {
            return UI_I18N_PLURAL_ARABIC;
        }
        if(strstr(lang_name, "Eng") != NULL) return UI_I18N_PLURAL_EN;
    }
    return (lang_id == 1) ? UI_I18N_PLURAL_EN : UI_I18N_PLURAL_OTHER;
}

static int parse_pack_meta(const char * lv_path, const char * filename, i18n_pack_t * out_pack, int fallback_id)
{
    char * buf = NULL;
    size_t len = 0U;
    if(!read_file_bytes(lv_path, &buf, &len)) return -1;

    memset(out_pack, 0, sizeof(*out_pack));
    str_copy(out_pack->path, sizeof(out_pack->path), lv_path);
    str_copy(out_pack->file, sizeof(out_pack->file), filename);
    out_pack->lang_id = fallback_id;
    out_pack->builtin_index = -1;

    char * p = buf;
    if(len >= 3U && (unsigned char)p[0] == 0xEFU && (unsigned char)p[1] == 0xBBU &&
       (unsigned char)p[2] == 0xBFU) {
        p += 3;
    }

    int has_any_kv = 0;
    while(*p != '\0') {
        char * line = p;
        char * nl = strchr(p, '\n');
        if(nl != NULL) {
            *nl = '\0';
            p = nl + 1;
        } else {
            p += strlen(p);
        }
        char * trimmed = trim_inplace(line);
        if(trimmed[0] == '\0' || trimmed[0] == '#' || trimmed[0] == ';' ||
           (trimmed[0] == '/' && trimmed[1] == '/') || trimmed[0] == '[') {
            continue;
        }
        char * eq = strchr(trimmed, '=');
        if(eq == NULL) continue;
        *eq = '\0';
        char * k = trim_inplace(trimmed);
        char * v = trim_inplace(eq + 1);
        if(k[0] == '\0') continue;

        char val[I18N_TEXT_MAX];
        unescape_value(v, val, sizeof(val));
        has_any_kv = 1;

        if(strcmp(k, "langId") == 0) {
            char * endptr = NULL;
            long id = strtol(val, &endptr, 10);
            if(endptr != val && *endptr == '\0' && id >= 0 && id <= 255) {
                out_pack->lang_id = (int)id;
            }
        } else if(strcmp(k, "language") == 0) {
            str_copy(out_pack->lang_name, sizeof(out_pack->lang_name), val);
        } else if(strcmp(k, "langType") == 0) {
            str_copy(out_pack->pack_name, sizeof(out_pack->pack_name), val);
        }
    }

    free(buf);
    if(!has_any_kv) return -1;
    if(out_pack->lang_name[0] == '\0') {
        str_copy(out_pack->lang_name, sizeof(out_pack->lang_name),
                 out_pack->pack_name[0] != '\0' ? out_pack->pack_name : filename);
    }
    if(out_pack->pack_name[0] == '\0') {
        str_copy(out_pack->pack_name, sizeof(out_pack->pack_name), out_pack->lang_name);
    }
    out_pack->builtin_index = find_builtin_by_lang_id(out_pack->lang_id);
    if(out_pack->builtin_index >= 0) {
        out_pack->plural_rule = s_catalog->builtin_packs[out_pack->builtin_index].plural_rule;
    } else {
        out_pack->plural_rule = infer_plural_rule(out_pack->lang_id, out_pack->lang_name);
    }
    return 0;
}

static int cmp_str_ptr(const void * a, const void * b)
{
    return strcmp((const char *)a, (const char *)b);
}

static void normalize_dir(const char * src, char * dst, size_t cap)
{
    if(src == NULL || src[0] == '\0') {
        dst[0] = '\0';
        return;
    }
    /* 剥离可能已有的 "A:" 前缀存储原生目录 */
    if((src[0] == 'A' || src[0] == 'a') && src[1] == ':') src += 2;
    str_copy(dst, cap, src);
    size_t len = strlen(dst);
    if(len > 0U && dst[len - 1U] != '/' && dst[len - 1U] != '\\' && len + 1U < cap) {
        dst[len] = '/';
        dst[len + 1U] = '\0';
    }
}

static int scan_directory_and_merge_builtins(const char * native_dir)
{
    i18n_pack_t scanned[UI_I18N_MAX_PACKS];
    int scanned_count = 0;

    if(native_dir != NULL && native_dir[0] != '\0') {
        char lv_dir[I18N_PATH_MAX + 4U];
        int dir_n = snprintf(lv_dir, sizeof(lv_dir), "A:%.*s",
                             (int)(I18N_PATH_MAX - 1U), native_dir);
        if(dir_n < 0 || (size_t)dir_n >= sizeof(lv_dir)) {
            lv_dir[0] = '\0';
        }
        /* 去掉末尾斜杠供 lv_fs_dir_open */
        size_t l = strlen(lv_dir);
        if(l > 3U && (lv_dir[l - 1U] == '/' || lv_dir[l - 1U] == '\\')) lv_dir[l - 1U] = '\0';

        lv_fs_dir_t dir;
        if(lv_dir[0] != '\0' && lv_fs_dir_open(&dir, lv_dir) == LV_FS_RES_OK) {
            char names[I18N_SCAN_MAX][I18N_FILE_NAME_MAX];
            size_t name_count = 0U;
            char entry[256];
            while(lv_fs_dir_read(&dir, entry, sizeof(entry)) == LV_FS_RES_OK) {
                if(entry[0] == '\0') break;
                if(entry[0] == '.' || entry[0] == '/') continue;
                if(!has_txt_ext(entry)) continue;
                if(name_count < I18N_SCAN_MAX) {
                    str_copy(names[name_count++], I18N_FILE_NAME_MAX, entry);
                }
            }
            lv_fs_dir_close(&dir);

            if(name_count > 1U) {
                qsort(names, name_count, I18N_FILE_NAME_MAX, cmp_str_ptr);
            }

            for(size_t i = 0; i < name_count && scanned_count < (int)UI_I18N_MAX_PACKS; i++) {
                char full_lv[I18N_PATH_MAX + 80U];
                int full_n = snprintf(full_lv, sizeof(full_lv), "A:%.*s%.*s",
                                      (int)(I18N_PATH_MAX - 1U), native_dir,
                                      (int)(I18N_FILE_NAME_MAX - 1U), names[i]);
                if(full_n < 0 || (size_t)full_n >= sizeof(full_lv)) continue;
                if(parse_pack_meta(full_lv, names[i], &scanned[scanned_count], scanned_count) == 0) {
                    scanned_count++;
                }
            }
        }
    }

    /* 若外部目录未扫描到任何包，则回落使用全部内置语言包（保障无外部 txt 的固件照常工作）。 */
    if(scanned_count == 0 && s_catalog != NULL && s_catalog->builtin_pack_count > 0U) {
        for(size_t i = 0; i < s_catalog->builtin_pack_count && scanned_count < (int)UI_I18N_MAX_PACKS; i++) {
            const ui_i18n_builtin_pack_t * bp = &s_catalog->builtin_packs[i];
            i18n_pack_t * dst = &scanned[scanned_count++];
            memset(dst, 0, sizeof(*dst));
            dst->lang_id = bp->lang_id;
            dst->plural_rule = bp->plural_rule;
            dst->builtin_index = (int)i;
            str_copy(dst->lang_name, sizeof(dst->lang_name), bp->lang_name);
            str_copy(dst->pack_name, sizeof(dst->pack_name), bp->pack_name);
        }
    }

    if(scanned_count == 0) return -1;

    memcpy(s_packs, scanned, (size_t)scanned_count * sizeof(i18n_pack_t));
    s_pack_count = scanned_count;
    str_copy(s_dir, sizeof(s_dir), native_dir ? native_dir : "");
    return 0;
}

static void upsert_entry(i18n_entry_t * arr, int * count, const char * key,
                         const char * text, uint8_t customized)
{
    uint32_t h = fnv1a_hash(key);
    for(int i = 0; i < *count; i++) {
        if(arr[i].key_hash == h && strcmp(arr[i].key, key) == 0) {
            str_copy(arr[i].text, sizeof(arr[i].text), text);
            arr[i].customized = customized;
            return;
        }
    }
    if(*count >= (int)UI_I18N_MAX_ENTRIES) return;
    i18n_entry_t * e = &arr[(*count)++];
    e->key_hash = h;
    e->customized = customized;
    str_copy(e->key, sizeof(e->key), key);
    str_copy(e->text, sizeof(e->text), text);
}

int ui_i18n_load_index(int index)
{
    if(s_pack_count <= 0) return -1;
    if(index < 0) index = 0;
    if(index >= s_pack_count) index = s_pack_count - 1;

    const i18n_pack_t * pack = &s_packs[index];
    i18n_entry_t * next_entries = (i18n_entry_t *)calloc(UI_I18N_MAX_ENTRIES, sizeof(i18n_entry_t));
    if(next_entries == NULL) return -1;
    int next_count = 0;

    bool is_source = (s_catalog != NULL && pack->lang_id == s_catalog->source_lang_id);

    /* 先加载对应内置默认词条（确保稀疏外部包缺失词条安全回落）。 */
    if(pack->builtin_index >= 0 && s_catalog != NULL) {
        const ui_i18n_builtin_pack_t * bp = &s_catalog->builtin_packs[pack->builtin_index];
        for(size_t i = 0; i < bp->entry_count; i++) {
            upsert_entry(next_entries, &next_count, bp->entries[i].key, bp->entries[i].text, 0U);
        }
    }

    /* 再叠加解析外部 txt 词条（若存在）；若读取失败则原子中止，不破坏旧表。 */
    if(pack->path[0] != '\0') {
        char * buf = NULL;
        size_t len = 0U;
        if(!read_file_bytes(pack->path, &buf, &len)) {
            free(next_entries);
            return -1;
        }

        char * p = buf;
        if(len >= 3U && (unsigned char)p[0] == 0xEFU && (unsigned char)p[1] == 0xBBU &&
           (unsigned char)p[2] == 0xBFU) {
            p += 3;
        }

        while(*p != '\0') {
            char * line = p;
            char * nl = strchr(p, '\n');
            if(nl != NULL) {
                *nl = '\0';
                p = nl + 1;
            } else {
                p += strlen(p);
            }
            char * trimmed = trim_inplace(line);
            if(trimmed[0] == '\0' || trimmed[0] == '#' || trimmed[0] == ';' ||
               (trimmed[0] == '/' && trimmed[1] == '/') || trimmed[0] == '[') {
                continue;
            }
            char * eq = strchr(trimmed, '=');
            if(eq == NULL) continue;
            *eq = '\0';
            char * k = trim_inplace(trimmed);
            char * v = trim_inplace(eq + 1);
            if(k[0] == '\0') continue;
            if(strcmp(k, "langId") == 0 || strcmp(k, "language") == 0 || strcmp(k, "langType") == 0) {
                continue;
            }

            char val[I18N_TEXT_MAX];
            unescape_value(v, val, sizeof(val));
            if(val[0] == '\0') continue;

            uint8_t customized = 1U;
            if(is_source) {
                const char * def_val = lookup_builtin_pack_entry(pack->builtin_index, k);
                if(def_val != NULL && strcmp(def_val, val) == 0) {
                    customized = 0U;
                }
            }
            upsert_entry(next_entries, &next_count, k, val, customized);
        }
        free(buf);
    }

    /* 原子提交新词表 */
    free(s_entries);
    s_entries = next_entries;
    s_entry_count = next_count;
    s_current = index;
    s_is_source_lang = is_source;
    hash_rebuild(s_entries, s_entry_count);
    return 0;
}

int ui_i18n_init(const ui_i18n_catalog_t * catalog, const char * explicit_dir, const char * default_dir)
{
    ui_i18n_deinit();
    s_catalog = catalog;
    normalize_dir(default_dir != NULL ? default_dir : "./assets/lang/", s_default_dir, sizeof(s_default_dir));

    char target_dir[I18N_PATH_MAX];
    if(explicit_dir != NULL && explicit_dir[0] != '\0') {
        s_explicit_dir = 1;
        normalize_dir(explicit_dir, target_dir, sizeof(target_dir));
    } else {
        s_explicit_dir = 0;
        str_copy(target_dir, sizeof(target_dir), s_default_dir);
    }

    int rc = scan_directory_and_merge_builtins(target_dir);
    if(rc == 0 && s_pending_lang_id >= 0) {
        int idx = ui_i18n_find_by_lang_id(s_pending_lang_id);
        if(idx >= 0) (void)ui_i18n_load_index(idx);
    }
    return rc;
}

int ui_i18n_sync_ipc_dir(const char * ipc_translate_dir)
{
    if(s_explicit_dir) return s_pack_count > 0 ? 0 : -1;

    char target[I18N_PATH_MAX];
    if(ipc_translate_dir != NULL && ipc_translate_dir[0] != '\0') {
        normalize_dir(ipc_translate_dir, target, sizeof(target));
    } else {
        str_copy(target, sizeof(target), s_default_dir);
    }

    if(s_pack_count > 0 && strcmp(s_dir, target) == 0) {
        return 0;
    }

    int keep_lang_id = ui_i18n_current_lang_id();
    if(keep_lang_id < 0) keep_lang_id = s_pending_lang_id;
    int rc = scan_directory_and_merge_builtins(target);
    if(rc == 0 && keep_lang_id >= 0) {
        int idx = ui_i18n_find_by_lang_id(keep_lang_id);
        if(idx >= 0) (void)ui_i18n_load_index(idx);
    }
    return rc;
}

void ui_i18n_deinit(void)
{
    free(s_entries);
    s_entries = NULL;
    s_entry_count = 0;
    for(size_t i = 0; i < I18N_HASH_SIZE; i++) s_hash[i] = -1;
    memset(s_packs, 0, sizeof(s_packs));
    s_pack_count = 0;
    s_current = -1;
    s_pending_lang_id = -1;
    s_is_source_lang = false;
    s_explicit_dir = 0;
    s_dir[0] = '\0';
    s_default_dir[0] = '\0';
    s_listener_count = 0U;
}

int ui_i18n_pack_count(void) { return s_pack_count; }
int ui_i18n_current_index(void) { return s_current; }
int ui_i18n_current_lang_id(void)
{
    return (s_current >= 0 && s_current < s_pack_count) ? s_packs[s_current].lang_id : -1;
}
bool ui_i18n_is_source_lang(void) { return s_is_source_lang; }
const char * ui_i18n_directory(void) { return s_dir; }

const char * ui_i18n_pack_lang_name(int index)
{
    return (index >= 0 && index < s_pack_count) ? s_packs[index].lang_name : NULL;
}

const char * ui_i18n_pack_name(int index)
{
    return (index >= 0 && index < s_pack_count) ? s_packs[index].pack_name : NULL;
}

const char * ui_i18n_pack_file(int index)
{
    return (index >= 0 && index < s_pack_count) ? s_packs[index].file : NULL;
}

int ui_i18n_pack_lang_id(int index)
{
    return (index >= 0 && index < s_pack_count) ? s_packs[index].lang_id : -1;
}

int ui_i18n_find_by_lang_id(int lang_id)
{
    if(s_pack_count <= 0 || lang_id < 0) return -1;
    for(int i = 0; i < s_pack_count; i++) {
        if(s_packs[i].lang_id == lang_id) return i;
    }
    if(lang_id < s_pack_count) return lang_id;
    return -1;
}

int ui_i18n_select_by_lang_id(int lang_id)
{
    s_pending_lang_id = lang_id;
    int idx = ui_i18n_find_by_lang_id(lang_id);
    if(idx < 0) return -1;
    if(ui_i18n_load_index(idx) != 0) return -1;
    return idx;
}

static const char * lookup_default_fallback(const char * key)
{
    if(s_catalog == NULL) return NULL;
    int src_bi = find_builtin_by_lang_id(s_catalog->source_lang_id);
    return lookup_builtin_pack_entry(src_bi, key);
}

const char * ui_i18n_text_or(const char * key, const char * fallback)
{
    if(key == NULL || key[0] == '\0') return fallback != NULL ? fallback : "";
    const i18n_entry_t * e = find_loaded_entry(key);
    if(e != NULL && e->text[0] != '\0') return e->text;
    const char * def = lookup_default_fallback(key);
    if(def != NULL && def[0] != '\0') return def;
    return fallback != NULL ? fallback : key;
}

const char * ui_i18n_text(const char * key)
{
    return ui_i18n_text_or(key, key);
}

const char * ui_i18n_tr(const char * source)
{
    if(source == NULL || source[0] == '\0') return "";
    const char * key = resolve_canonical_key(source);
    return ui_i18n_text_or(key, source);
}

const char * ui_i18n_tr_literal(const char * source)
{
    if(source == NULL || source[0] == '\0') return "";
    const char * key = resolve_canonical_key(source);
    const i18n_entry_t * e = find_loaded_entry(key);
    if(s_is_source_lang) {
        if(e != NULL && e->customized && e->text[0] != '\0') return e->text;
        return source;
    }
    if(e != NULL && e->text[0] != '\0') return e->text;
    const char * def = lookup_default_fallback(key);
    if(def != NULL && def[0] != '\0') return def;
    return source;
}

static bool is_safe_int_format(const char * fmt)
{
    if(fmt == NULL) return false;
    int int_specs = 0;
    for(const char * p = fmt; *p != '\0'; p++) {
        if(*p != '%') continue;
        p++;
        if(*p == '%') continue;
        if(*p == '\0') return false;
        while(*p == '-' || *p == '+' || *p == ' ' || *p == '0') p++;
        while(isdigit((unsigned char)*p)) p++;
        if(*p != 'd' && *p != 'i' && *p != 'u') return false;
        int_specs++;
        if(int_specs > 1) return false;
    }
    return int_specs == 1;
}

static const char * plural_suffix(ui_i18n_plural_rule_t rule, int n)
{
    int abs_n = n < 0 ? -n : n;
    int mod10 = abs_n % 10;
    int mod100 = abs_n % 100;

    switch(rule) {
    case UI_I18N_PLURAL_SLAVIC:
        if(mod10 == 1 && mod100 != 11) return "_one";
        if(mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14)) return "_few";
        return "_many";
    case UI_I18N_PLURAL_ARABIC:
        if(abs_n == 0) return "_zero";
        if(abs_n == 1) return "_one";
        if(abs_n == 2) return "_two";
        if(mod100 >= 3 && mod100 <= 10) return "_few";
        if(mod100 >= 11 && mod100 <= 99) return "_many";
        return "_other";
    case UI_I18N_PLURAL_EN:
        return (abs_n == 1) ? "_one" : "_other";
    case UI_I18N_PLURAL_OTHER:
    default:
        return "_other";
    }
}

void ui_i18n_format_count(char * buf, size_t buf_size,
                          const char * base_key, int count,
                          const char * default_fmt)
{
    if(buf == NULL || buf_size == 0U) return;
    const char * fallback = (default_fmt != NULL && is_safe_int_format(default_fmt)) ? default_fmt : "%d";
    const char * chosen = NULL;

    if(base_key != NULL && base_key[0] != '\0') {
        ui_i18n_plural_rule_t rule = UI_I18N_PLURAL_EN;
        if(s_current >= 0 && s_current < s_pack_count) {
            rule = s_packs[s_current].plural_rule;
        }

        char suffixed[I18N_KEY_MAX];
        int suf_n = snprintf(suffixed, sizeof(suffixed), "%.*s%s",
                             (int)(sizeof(suffixed) - 8U), base_key, plural_suffix(rule, count));
        const i18n_entry_t * e = (suf_n > 0 && (size_t)suf_n < sizeof(suffixed))
                                 ? find_loaded_entry(suffixed)
                                 : NULL;
        if(e != NULL && is_safe_int_format(e->text)) {
            chosen = e->text;
        } else {
            e = find_loaded_entry(base_key);
            if(e != NULL && is_safe_int_format(e->text)) {
                chosen = e->text;
            }
        }
    }

    if(chosen == NULL) chosen = fallback;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
    snprintf(buf, buf_size, chosen, count);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

bool ui_i18n_add_listener(ui_i18n_listener_cb_t cb, void * ctx)
{
    if(cb == NULL) return false;
    for(size_t i = 0; i < s_listener_count; i++) {
        if(s_listeners[i].cb == cb && s_listeners[i].ctx == ctx) return true;
    }
    if(s_listener_count >= UI_I18N_MAX_LISTENERS) return false;
    s_listeners[s_listener_count].cb = cb;
    s_listeners[s_listener_count].ctx = ctx;
    s_listener_count++;
    return true;
}

void ui_i18n_clear_listeners(void)
{
    s_listener_count = 0U;
}

void ui_i18n_notify_listeners(void)
{
    for(size_t i = 0; i < s_listener_count; i++) {
        if(s_listeners[i].cb != NULL) {
            s_listeners[i].cb(s_listeners[i].ctx);
        }
    }
}
