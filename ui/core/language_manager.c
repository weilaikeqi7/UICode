//
// 多语言管理器实现（具体设计说明见 language_manager.h）
//
// 语言包读写统一走 LVGL 的 lv_fs 接口（LV_FS_STDIO 驱动，盘符 'A'），这样
// Linux 设备与 Windows 模拟器共用同一套目录/文件访问代码，不必在本模块里写
// dirent / FindFirstFile 的平台分支。
//

#include "ui/core/language_manager.h"
#include "ui/core/language_catalog.h"
#include "ui/core/app_state.h"
#include "lvgl.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* 语言包目录原生路径最大长度 */
#define LM_PATH_MAX      256
/* 单个词条 key / value 的最大长度（含结尾 0） */
#define LM_KEY_MAX       64
#define LM_TEXT_MAX      256
/* 单个语言包文件最大字节数（64KB，留足扩容余量） */
#define LM_FILE_MAX      65536
/* 一次扫描最多记录的文件名个数（仅用于排序后逐个校验） */
#define LM_SCAN_MAX      64
/* 文件名最大长度 */
#define LM_FILE_NAME_MAX 64
/* 开放寻址哈希桶数量（2 的幂且 >= 2 * LANGUAGE_MANAGER_MAX_ENTRIES，保证 O(1) 查词） */
#define LM_HASH_SIZE     1024
#define LM_HASH_MASK     (LM_HASH_SIZE - 1)

/* 未指定目录时的默认值，与 ./assets/fonts/ 同级 */
#ifdef UI_SIMULATOR_LANG_PATH
#define LM_DEFAULT_DIR UI_SIMULATOR_LANG_PATH
#else
#define LM_DEFAULT_DIR "./assets/lang/"
#endif

typedef struct {
    uint32_t key_hash;
    uint8_t  customized; /* 源语言（英文）包下该词条是否相对默认内置值发生过客户修改 */
    char     key[LM_KEY_MAX];
    char     text[LM_TEXT_MAX];
} lm_entry_t;

typedef struct {
    char path[LM_PATH_MAX];                    /* lv_fs 可用的完整路径，如 A:./assets/lang/1english.txt */
    char file[LM_FILE_NAME_MAX];               /* 文件名 */
    char lang_name[LANGUAGE_MANAGER_NAME_MAX]; /* language 值：菜单显示名 */
    char pack_name[LANGUAGE_MANAGER_NAME_MAX]; /* langType 值：语言包名 */
    int  lang_id;                              /* langId 值：持久化语言 ID */
} lm_pack_t;

static lm_pack_t s_packs[LANGUAGE_MANAGER_MAX_PACKS];
static int s_pack_count;
static char s_dir[LM_PATH_MAX];
static int s_explicit_dir;
static lm_entry_t * s_entries;
static int s_entry_count;
static int16_t s_entry_hash[LM_HASH_SIZE];
static int s_hash_ready;
static int s_current = -1;
static int s_target_lang_id = -1;
/*
 * 当前加载的语言包是否为“源语言”（英文）包：英文包里的默认词条值对应界面代码
 * 写死的英文原文，未定制时 TranslateLiteral 原样返回，避免 OFF->Off、Outline->Contour
 * 等大小写或同义词漂移；若客户在英文包中主动修改了词条值，则 marked customized=1 并生效。
 */
static int s_source_lang;
static language_manager_relocalize_cb_t s_relocalize_cb;

static void lm_hash_clear(void)
{
    int i;

    for(i = 0; i < LM_HASH_SIZE; i++) {
        s_entry_hash[i] = -1;
    }
    s_hash_ready = 1;
}

static void lm_hash_rebuild(const lm_entry_t * entries, int count)
{
    int i;

    lm_hash_clear();
    if(entries == NULL || count <= 0) {
        return;
    }
    for(i = 0; i < count; i++) {
        uint32_t slot = entries[i].key_hash & LM_HASH_MASK;
        while(s_entry_hash[slot] >= 0) {
            slot = (slot + 1U) & LM_HASH_MASK;
        }
        s_entry_hash[slot] = (int16_t)i;
    }
}

/*--------------------------------------------------------------------------
 * 基础工具
 *------------------------------------------------------------------------*/

static void lm_copy(char * dst, size_t dst_size, const char * src)
{
    size_t n;

    if(dst == NULL || dst_size == 0) {
        return;
    }
    if(src == NULL) {
        dst[0] = '\0';
        return;
    }

    n = strlen(src);
    if(n >= dst_size) {
        n = dst_size - 1;
    }
    if(n > 0) {
        memcpy(dst, src, n);
    }
    dst[n] = '\0';
}

/* ASCII 大小写无关比较：语言包名/文件名与 "english" 的比对不需要 locale。 */
static int lm_char_lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
}

static int lm_name_equals(const char * a, const char * b)
{
    if(a == NULL || b == NULL) {
        return 0;
    }
    while(*a != '\0' && *b != '\0') {
        if(lm_char_lower((unsigned char)*a) != lm_char_lower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

/* haystack 里是否包含 needle（ASCII 大小写无关） */
static int lm_name_contains(const char * haystack, const char * needle)
{
    size_t n;

    if(haystack == NULL || needle == NULL) {
        return 0;
    }
    n = strlen(needle);
    if(n == 0) {
        return 1;
    }
    while(*haystack != '\0') {
        size_t i = 0;
        while(i < n && haystack[i] != '\0' &&
              lm_char_lower((unsigned char)haystack[i]) == lm_char_lower((unsigned char)needle[i])) {
            i++;
        }
        if(i == n) {
            return 1;
        }
        haystack++;
    }
    return 0;
}

/* 去掉首尾空白（空格 / TAB / \r / \n），返回新的起始位置 */
static char * lm_trim(char * s)
{
    size_t n;

    while(*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') {
        s++;
    }

    n = strlen(s);
    while(n > 0) {
        char c = s[n - 1];
        if(c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            s[--n] = '\0';
        } else {
            break;
        }
    }
    return s;
}

/*
 * 处理可选的双引号包裹与转义序列（\n, \r, \t, \\, \"）：
 *   1. 若首尾均为 '"'，剥离外层双引号（保留引号内部的首尾空格）；
 *   2. 原地将 \n -> LF, \r -> CR, \t -> TAB, \\ -> \, \" -> "。
 */
static void lm_unescape_value(char * val)
{
    size_t len;
    char * src;
    char * dst;

    if(val == NULL || val[0] == '\0') {
        return;
    }

    len = strlen(val);
    if(len >= 2 && val[0] == '"' && val[len - 1] == '"') {
        val[len - 1] = '\0';
        memmove(val, val + 1, len - 1);
    }

    src = val;
    dst = val;
    while(*src != '\0') {
        if(*src == '\\' && src[1] != '\0') {
            char next = src[1];
            if(next == 'n') {
                *dst++ = '\n';
                src += 2;
                continue;
            }
            if(next == 'r') {
                *dst++ = '\r';
                src += 2;
                continue;
            }
            if(next == 't') {
                *dst++ = '\t';
                src += 2;
                continue;
            }
            if(next == '\\' || next == '"' || next == '\'') {
                *dst++ = next;
                src += 2;
                continue;
            }
        }
        *dst++ = *src++;
    }
    *dst = '\0';
}

/* 判断是否为 [section] 段落头行（如 [meta]、[menu.top]） */
static int lm_is_section_header(const char * line)
{
    size_t len;

    if(line == NULL || line[0] != '[') {
        return 0;
    }
    len = strlen(line);
    return (len >= 2 && line[len - 1] == ']') ? 1 : 0;
}

static int lm_is_txt(const char * name)
{
    size_t n = strlen(name);

    if(n < 5) {
        return 0;
    }
    const char * ext = name + n - 4;
    if(ext[0] != '.') {
        return 0;
    }
    if((ext[1] != 't' && ext[1] != 'T') || (ext[2] != 'x' && ext[2] != 'X') ||
       (ext[3] != 't' && ext[3] != 'T')) {
        return 0;
    }
    return 1;
}

static int lm_name_cmp(const void * a, const void * b)
{
    return strcmp((const char *)a, (const char *)b);
}

/* 从文件名起始数字推断默认 langId（如 "0chinese.txt" -> 0），无数字前缀时返回 fallback_id */
static int lm_infer_file_id(const char * file, int fallback_id)
{
    int id = 0;
    int has_digit = 0;

    if(file != NULL) {
        while(*file >= '0' && *file <= '9') {
            id = id * 10 + (*file - '0');
            has_digit = 1;
            file++;
        }
    }
    return has_digit ? id : fallback_id;
}

/*
 * 把原生目录（如 ./assets/lang/ 或 /mnt/data/app/assets/lang/）转换成 lv_fs 路径。
 * LVGL 的文件系统驱动要求带盘符前缀，这里统一补上 LV_FS_STDIO_LETTER。
 * file 为 NULL 时只返回目录路径。
 */
static void lm_fs_path(char * out, size_t out_size, const char * dir, const char * file)
{
    char tmp[LM_PATH_MAX];
    size_t n;

    if(out == NULL || out_size == 0) {
        return;
    }

    lm_copy(tmp, sizeof(tmp), (dir != NULL) ? dir : "");

    /*
     * 只有已经带 LVGL 驱动前缀（如 "A:"）的路径才原样使用。Windows 盘符
     * "D:/..." 会被 lv_fs 当成驱动字母 'D'，必须再补一层 "A:" 前缀。
     */
    if(tmp[0] == LV_FS_STDIO_LETTER && tmp[1] == ':') {
        n = strlen(tmp);
        if(file == NULL) {
            lv_snprintf(out, out_size, "%s", tmp);
        } else if(n > 0 && (tmp[n - 1] == '/' || tmp[n - 1] == '\\')) {
            lv_snprintf(out, out_size, "%s%s", tmp, file);
        } else {
            lv_snprintf(out, out_size, "%s/%s", tmp, file);
        }
        return;
    }

    n = strlen(tmp);
    if(n > 0 && tmp[n - 1] != '/' && tmp[n - 1] != '\\') {
        if(n + 1 < sizeof(tmp)) {
            tmp[n] = '/';
            tmp[n + 1] = '\0';
        }
    }

    lv_snprintf(out, out_size, "%c:%s%s", LV_FS_STDIO_LETTER, tmp, (file != NULL) ? file : "");
}

/*--------------------------------------------------------------------------
 * 语言包解析
 *------------------------------------------------------------------------*/

/*
 * 读取整份语言包到内存（结尾补 0）。成功返回 0，调用方负责 free(*out_buf)。
 */
static int lm_read_all(const char * fs_path, char ** out_buf, size_t * out_len)
{
    lv_fs_file_t file;
    char * buf;
    uint32_t total = 0;

    if(fs_path == NULL || out_buf == NULL || out_len == NULL) {
        return -1;
    }
    *out_buf = NULL;
    *out_len = 0;

    if(lv_fs_open(&file, fs_path, LV_FS_MODE_RD) != LV_FS_RES_OK) {
        return -1;
    }

    buf = (char *)malloc(LM_FILE_MAX + 1);
    if(buf == NULL) {
        lv_fs_close(&file);
        LV_LOG_ERROR("[LANG] out of memory while reading %s", fs_path);
        return -1;
    }

    while(total < LM_FILE_MAX) {
        uint32_t br = 0;
        if(lv_fs_read(&file, buf + total, LM_FILE_MAX - total, &br) != LV_FS_RES_OK || br == 0) {
            break;
        }
        total += br;
    }
    lv_fs_close(&file);

    buf[total] = '\0';
    *out_buf = buf;
    *out_len = (size_t)total;
    return 0;
}

static uint8_t lm_check_customized(const char * key, const char * val)
{
    const char * def_en = LanguageCatalog_DefaultText(key);
    if(def_en == NULL) {
        return 1; /* 不在默认字典中的新词条视为客户自定义词条 */
    }
    return (strcmp(def_en, val) != 0) ? 1 : 0;
}

/*
 * 解析一份语言包。
 *   entries / cap / out_count：为 NULL 时只做校验（扫描阶段用）；
 *   lang_name / pack_name：language / langType 的值，任一缺失则认为文件不合法；
 *   out_lang_id：可选输出 langId（未配置时保持为 -1）。
 * 返回 0 表示解析成功且具备 language 与 langType 两个关键字。
 */
static int lm_parse_pack(const char * fs_path,
                         lm_entry_t * entries, int cap, int * out_count,
                         char * lang_name, size_t lang_size,
                         char * pack_name, size_t pack_size,
                         int * out_lang_id)
{
    char * buf = NULL;
    size_t len = 0;
    char * cur;
    int count = 0;

    if(out_count != NULL) {
        *out_count = 0;
    }
    if(lang_name != NULL && lang_size > 0) {
        lang_name[0] = '\0';
    }
    if(pack_name != NULL && pack_size > 0) {
        pack_name[0] = '\0';
    }
    if(out_lang_id != NULL) {
        *out_lang_id = -1;
    }

    if(lm_read_all(fs_path, &buf, &len) != 0) {
        return -1;
    }
    if(len == 0) {
        free(buf);
        return -1;
    }

    cur = buf;
    /* 去掉 UTF-8 BOM，否则第一行的 key 会带上 BOM 而永远匹配不到 */
    if(len >= 3 && (unsigned char)cur[0] == 0xEF && (unsigned char)cur[1] == 0xBB &&
       (unsigned char)cur[2] == 0xBF) {
        cur += 3;
    }

    while(*cur != '\0') {
        char * line = cur;
        char * nl = strchr(cur, '\n');
        char * eq;
        char * key;
        char * val;
        uint32_t khash;
        int found = -1;
        int i;

        if(nl != NULL) {
            *nl = '\0';
            cur = nl + 1;
        } else {
            cur += strlen(cur);
        }

        line = lm_trim(line);
        /* 空行、注释行与 [section] 标题行跳过 */
        if(line[0] == '\0' || line[0] == ';' || line[0] == '#' || line[0] == '/' ||
           lm_is_section_header(line)) {
            continue;
        }

        eq = strchr(line, '=');
        if(eq == NULL) {
            continue;
        }
        *eq = '\0';
        key = lm_trim(line);
        val = lm_trim(eq + 1);
        if(key[0] == '\0') {
            continue;
        }

        lm_unescape_value(val);

        if(strcmp(key, "language") == 0) {
            lm_copy(lang_name, lang_size, val);
            continue;
        }
        if(strcmp(key, "langType") == 0) {
            lm_copy(pack_name, pack_size, val);
            continue;
        }
        if(strcmp(key, "langId") == 0) {
            if(out_lang_id != NULL && val[0] != '\0') {
                char * endp = NULL;
                long parsed_id = strtol(val, &endp, 10);
                if(endp != val && *endp == '\0' && parsed_id >= 0 && parsed_id <= 255) {
                    *out_lang_id = (int)parsed_id;
                }
            }
            continue;
        }

        if(entries == NULL) {
            continue;
        }

        khash = LanguageCatalog_Hash(key);

        /* 重复 key 以最后一次出现为准（与 iniparser 的行为一致） */
        for(i = 0; i < count; i++) {
            if(entries[i].key_hash == khash && strcmp(entries[i].key, key) == 0) {
                found = i;
                break;
            }
        }
        /* 留空词条按语言包规范自动忽略（若先前定义过同名 key 则一并移除），走内置英文回退 */
        if(val[0] == '\0') {
            if(found >= 0) {
                if(found < count - 1) {
                    entries[found] = entries[count - 1];
                }
                count--;
            }
            continue;
        }
        if(found >= 0) {
            lm_copy(entries[found].text, LM_TEXT_MAX, val);
            entries[found].customized = lm_check_customized(key, val);
            continue;
        }
        if(count >= cap) {
            continue;
        }
        entries[count].key_hash = khash;
        entries[count].customized = lm_check_customized(key, val);
        lm_copy(entries[count].key, LM_KEY_MAX, key);
        lm_copy(entries[count].text, LM_TEXT_MAX, val);
        count++;
    }

    free(buf);

    if(out_count != NULL) {
        *out_count = count;
    }
    if(lang_name != NULL && lang_name[0] == '\0') {
        return -1;
    }
    if(pack_name != NULL && pack_name[0] == '\0') {
        return -1;
    }
    return 0;
}

/* 把索引到的语言显示名同步给 app_state，供设置菜单显示 */
static void lm_publish_names(void)
{
    app_item_t * item = &g_app.ui.language_item;
    int label_cap = (int)(sizeof(item->labels) / sizeof(item->labels[0]));
    int n = s_pack_count;
    int i;

    if(n <= 0) {
        return;
    }
    if(n > label_cap) {
        n = label_cap;
    }
    for(i = 0; i < n; i++) {
        item->labels[i] = s_packs[i].lang_name;
    }
    item->count = n;
    if(s_target_lang_id >= 0) {
        int resolved = LanguageManager_FindById(s_target_lang_id);
        if(resolved >= 0 && resolved < n) {
            item->index = resolved;
            return;
        }
    }
    if(item->index < 0 || item->index >= n) {
        item->index = 0;
    }
}

/*--------------------------------------------------------------------------
 * 目录扫描
 *------------------------------------------------------------------------*/

static int lm_scan(void)
{
    static char names[LM_SCAN_MAX][LM_FILE_NAME_MAX];
    char fs_dir[LM_PATH_MAX];
    char fn[LM_FILE_NAME_MAX];
    lv_fs_dir_t dh;
    int name_count = 0;
    int i;

    s_pack_count = 0;

    if(s_dir[0] == '\0') {
        return -1;
    }

    lm_fs_path(fs_dir, sizeof(fs_dir), s_dir, NULL);
    if(lv_fs_dir_open(&dh, fs_dir) != LV_FS_RES_OK) {
        LV_LOG_WARN("[LANG] cannot open language dir %s", fs_dir);
        return -1;
    }

    while(name_count < LM_SCAN_MAX) {
        fn[0] = '\0';
        if(lv_fs_dir_read(&dh, fn, sizeof(fn)) != LV_FS_RES_OK) {
            break;
        }
        if(fn[0] == '\0') {
            break; /* 目录读完了 */
        }
        if(fn[0] == '/') {
            continue; /* 子目录 */
        }
        if(!lm_is_txt(fn)) {
            continue;
        }
        lm_copy(names[name_count], LM_FILE_NAME_MAX, fn);
        name_count++;
    }
    lv_fs_dir_close(&dh);

    if(name_count > 1) {
        qsort(names, (size_t)name_count, LM_FILE_NAME_MAX, lm_name_cmp);
    }

    for(i = 0; i < name_count && s_pack_count < LANGUAGE_MANAGER_MAX_PACKS; i++) {
        char path[LM_PATH_MAX];
        char lang_name[LANGUAGE_MANAGER_NAME_MAX];
        char pack_name[LANGUAGE_MANAGER_NAME_MAX];
        int lang_id = -1;
        lm_pack_t * pack;

        lm_fs_path(path, sizeof(path), s_dir, names[i]);

        /* 校验：language / langType 缺一不可，同时提取可选的 langId */
        if(lm_parse_pack(path, NULL, 0, NULL,
                         lang_name, sizeof(lang_name),
                         pack_name, sizeof(pack_name),
                         &lang_id) != 0) {
            LV_LOG_WARN("[LANG] skip invalid language pack %s", path);
            continue;
        }

        pack = &s_packs[s_pack_count];
        lm_copy(pack->path, sizeof(pack->path), path);
        lm_copy(pack->file, sizeof(pack->file), names[i]);
        lm_copy(pack->lang_name, sizeof(pack->lang_name), lang_name);
        lm_copy(pack->pack_name, sizeof(pack->pack_name), pack_name);
        pack->lang_id = (lang_id >= 0) ? lang_id : lm_infer_file_id(names[i], s_pack_count);
        s_pack_count++;
    }

    lm_publish_names();
    LV_LOG_USER("[LANG] dir %s, %d language pack(s) indexed", s_dir, s_pack_count);

    return (s_pack_count > 0) ? 0 : -1;
}

/*--------------------------------------------------------------------------
 * 对外接口
 *------------------------------------------------------------------------*/

/* 译文缓存定义在文件末尾（TranslateUi 附近），这里先声明。 */
static void lm_cache_clear(void);

void LanguageManager_Deinit(void)
{
    lm_cache_clear();
    memset(s_packs, 0, sizeof(s_packs));
    if(s_entries != NULL) {
        free(s_entries);
        s_entries = NULL;
    }
    s_entry_count = 0;
    lm_hash_clear();
    s_current = -1;
    s_target_lang_id = -1;
    s_source_lang = 0;
    s_pack_count = 0;
    s_dir[0] = '\0';
    s_explicit_dir = 0;
}

static int lm_init_directory(const char * lang_dir)
{
    lm_copy(s_dir, sizeof(s_dir), lang_dir);
    s_entry_count = 0;
    lm_hash_clear();
    s_current = -1;
    s_source_lang = 0;

    return lm_scan();
}

int LanguageManager_Init(const char * lang_dir)
{
    s_explicit_dir = lang_dir != NULL && lang_dir[0] != '\0';
    return lm_init_directory(s_explicit_dir ? lang_dir : LM_DEFAULT_DIR);
}

int LanguageManager_SyncFromResources(void)
{
    char dir[LM_PATH_MAX];

    if(s_explicit_dir) {
        return s_pack_count > 0 ? 0 : -1;
    }
    lm_copy(dir, sizeof(dir), g_app.resources.translate[0] != '\0' ?
            g_app.resources.translate : LM_DEFAULT_DIR);
    if(strcmp(s_dir, dir) == 0 && s_pack_count > 0) {
        return 0;
    }
    return lm_init_directory(dir);
}

int LanguageManager_Reload(void)
{
    int previous_index = s_current;
    int previous_id = (s_current >= 0 && s_current < s_pack_count) ? s_packs[s_current].lang_id : -1;
    int ret;

    s_entry_count = 0;
    lm_hash_clear();
    s_current = -1;
    s_source_lang = 0;

    ret = lm_scan();
    if(ret != 0) {
        return ret;
    }
    if(previous_index >= 0) {
        int target = (previous_id >= 0) ? LanguageManager_FindById(previous_id) : -1;
        if(target < 0) {
            target = (previous_index < s_pack_count) ? previous_index : 0;
        }
        return LanguageManager_Load(target);
    }
    return 0;
}

const char * LanguageManager_Directory(void)
{
    return s_dir;
}

int LanguageManager_Count(void)
{
    return s_pack_count;
}

int LanguageManager_Current(void)
{
    return s_current;
}

const char * LanguageManager_PackLangName(int index)
{
    if(index < 0 || index >= s_pack_count) {
        return NULL;
    }
    return s_packs[index].lang_name;
}

const char * LanguageManager_PackName(int index)
{
    if(index < 0 || index >= s_pack_count) {
        return NULL;
    }
    return s_packs[index].pack_name;
}

const char * LanguageManager_PackFile(int index)
{
    if(index < 0 || index >= s_pack_count) {
        return NULL;
    }
    return s_packs[index].file;
}

int LanguageManager_PackId(int index)
{
    if(index < 0 || index >= s_pack_count) {
        return -1;
    }
    return s_packs[index].lang_id;
}

int LanguageManager_FindById(int lang_id)
{
    int i;

    if(s_pack_count <= 0) {
        return -1;
    }
    for(i = 0; i < s_pack_count; i++) {
        if(s_packs[i].lang_id == lang_id) {
            return i;
        }
    }
    if(lang_id >= 0 && lang_id < s_pack_count) {
        return lang_id;
    }
    return -1;
}

int LanguageManager_SelectById(int lang_id)
{
    app_item_t * item = &g_app.ui.language_item;
    int label_cap = (int)(sizeof(item->labels) / sizeof(item->labels[0]));

    if(lang_id < 0) {
        return -1;
    }
    s_target_lang_id = lang_id;

    if(s_pack_count > 0) {
        int resolved = LanguageManager_FindById(lang_id);
        if(resolved >= 0 && resolved < item->count && resolved < label_cap) {
            item->index = resolved;
            return resolved;
        }
        return -1;
    }

    /* 兼容未启用 LanguageManager 的产品（如 RG26C） */
    if(lang_id < item->count && lang_id < label_cap) {
        item->index = lang_id;
        return lang_id;
    }
    return -1;
}

int LanguageManager_IsSourceLanguage(void)
{
    return s_source_lang != 0 ? 1 : 0;
}

/* 语言包是否为源语言（英文）包：langType 为 English，或文件名带 english
 * （如部署用的 1english.txt），语言包被改名时仍能识别。 */
static int lm_pack_is_source(const lm_pack_t * pack)
{
    if(pack == NULL) {
        return 0;
    }
    if(lm_name_equals(pack->pack_name, "english") || lm_name_equals(pack->lang_name, "english")) {
        return 1;
    }
    return lm_name_contains(pack->file, "english");
}

static int lm_pack_is_slavic(const lm_pack_t * pack)
{
    static const char * const kSlavicAscii[] = {
        "russian", "ukrainian", "belarusian", "serbian", "croatian", "bosnian"
    };
    static const char * const kSlavicNative[] = {
        "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9", /* Русский */
        "\xD0\xA3\xD0\xBA\xD1\x80\xD0\xB0\xD1\x97\xD0\xBD\xD1\x81\xD1\x8C\xD0\xBA\xD0\xB0", /* Українська */
        "\xD0\x91\xD0\xB5\xD0\xBB\xD0\xB0\xD1\x80\xD1\x83\xD1\x81\xD0\xBA\xD0\xB0\xD1\x8F", /* Беларуская */
        "\xD0\xA1\xD1\x80\xD0\xBF\xD1\x81\xD0\xBA\xD0\xB8" /* Српски */
    };
    size_t i;

    if(pack == NULL) {
        return 0;
    }
    for(i = 0; i < sizeof(kSlavicAscii) / sizeof(kSlavicAscii[0]); i++) {
        if(lm_name_equals(pack->pack_name, kSlavicAscii[i]) ||
           lm_name_equals(pack->lang_name, kSlavicAscii[i]) ||
           lm_name_contains(pack->file, kSlavicAscii[i])) {
            return 1;
        }
    }
    for(i = 0; i < sizeof(kSlavicNative) / sizeof(kSlavicNative[0]); i++) {
        if(strcmp(pack->pack_name, kSlavicNative[i]) == 0 ||
           strcmp(pack->lang_name, kSlavicNative[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int LanguageManager_Load(int index)
{
    lm_entry_t * next_entries;
    int label_cap = (int)(sizeof(g_app.ui.language_item.labels) / sizeof(g_app.ui.language_item.labels[0]));
    int count = 0;

    if(s_pack_count <= 0) {
        return -1;
    }
    if(index < 0) {
        index = 0;
    }
    if(index >= s_pack_count) {
        index = s_pack_count - 1;
    }

    /* 先在独立缓冲完成解析，失败时保持原有已加载语言表完好无损 */
    next_entries = (lm_entry_t *)malloc(sizeof(lm_entry_t) * LANGUAGE_MANAGER_MAX_ENTRIES);
    if(next_entries == NULL) {
        LV_LOG_ERROR("[LANG] out of memory for language entries");
        return -1;
    }

    if(lm_parse_pack(s_packs[index].path, next_entries, LANGUAGE_MANAGER_MAX_ENTRIES, &count,
                     NULL, 0, NULL, 0, NULL) != 0) {
        free(next_entries);
        LV_LOG_ERROR("[LANG] load %s failed", s_packs[index].path);
        return -1;
    }

    if(s_entries != NULL) {
        free(s_entries);
    }
    s_entries = next_entries;
    s_entry_count = count;
    lm_hash_rebuild(s_entries, s_entry_count);
    s_current = index;
    s_source_lang = lm_pack_is_source(&s_packs[index]);
    if(index < label_cap && (g_app.ui.language_item.count <= 0 || index < g_app.ui.language_item.count)) {
        g_app.ui.language_item.index = index;
    }

    LV_LOG_USER("[LANG] loaded %s (%d entries)", s_packs[index].path, count);
    return 0;
}

/*----词条 / 译文缓存查询 ----*/

static const lm_entry_t * lm_find_entry(const char * key)
{
    uint32_t khash;
    uint32_t slot;
    int probes;

    if(key == NULL || key[0] == '\0' || s_entries == NULL || s_entry_count <= 0) {
        return NULL;
    }
    if(!s_hash_ready) {
        lm_hash_rebuild(s_entries, s_entry_count);
    }
    khash = LanguageCatalog_Hash(key);
    slot = khash & LM_HASH_MASK;
    for(probes = 0; probes < LM_HASH_SIZE; probes++) {
        int16_t idx = s_entry_hash[slot];
        if(idx < 0) {
            return NULL;
        }
        if(s_entries[idx].key_hash == khash && strcmp(s_entries[idx].key, key) == 0) {
            return &s_entries[idx];
        }
        slot = (slot + 1U) & LM_HASH_MASK;
    }
    return NULL;
}

/* 按 key 查当前语言包的译文，查不到返回 NULL（与 LanguageManager_Text 不同：
 * 后者查不到会把 key 原样返回，直接写进标签会出现 "setup" 这种原始词条）。 */
static const char * lm_entry_text(const char * key)
{
    const lm_entry_t * entry = lm_find_entry(key);
    return (entry != NULL) ? entry->text : NULL;
}

const char * LanguageManager_Text(const char * key)
{
    const lm_entry_t * entry;

    if(key == NULL) {
        return "";
    }
    entry = lm_find_entry(key);
    return (entry != NULL) ? entry->text : key;
}

const char * LanguageManager_TextOr(const char * key, const char * fallback)
{
    const lm_entry_t * entry = lm_find_entry(key);

    if(entry != NULL) {
        return entry->text;
    }
    return (fallback != NULL) ? fallback : LanguageManager_Text(key);
}

/* 校验外部语言包中的计数格式串：仅允许恰好 1 个整型占位符（%d/%i/%u）及 %% 转义，
 * 防止客户误写 %s/%n 或多个占位符导致 lv_snprintf 越界读栈/崩溃。 */
static int lm_is_safe_int_fmt(const char * fmt)
{
    int spec_count = 0;
    const char * p;

    if(fmt == NULL) {
        return 0;
    }
    for(p = fmt; *p != '\0'; p++) {
        if(*p != '%') {
            continue;
        }
        p++;
        if(*p == '%') {
            continue;
        }
        /* 允许可选标志 */
        while(*p == '-' || *p == '+' || *p == ' ' || *p == '0') {
            p++;
        }
        /* 允许可选数字宽度（禁止 '*' 动态宽度） */
        while(*p >= '0' && *p <= '9') {
            p++;
        }
        if(*p != 'd' && *p != 'i' && *p != 'u') {
            return 0;
        }
        spec_count++;
        if(spec_count > 1) {
            return 0;
        }
    }
    return spec_count == 1 ? 1 : 0;
}

void LanguageManager_FormatCount(char * buf, size_t buf_size,
                                 const char * base_key, int count,
                                 const char * default_fmt)
{
    const char * fmt = NULL;
    unsigned int abs_n = (count < 0) ? ((unsigned int)(-(count + 1)) + 1U) : (unsigned int)count;

    if(buf == NULL || buf_size == 0) {
        return;
    }

    if(base_key != NULL && base_key[0] != '\0') {
        const char * suffix = NULL;
        char plural_key[LM_KEY_MAX];

        if(s_current >= 0 && s_current < s_pack_count && lm_pack_is_slavic(&s_packs[s_current])) {
            unsigned int mod10 = abs_n % 10U;
            unsigned int mod100 = abs_n % 100U;
            if(mod10 == 1U && mod100 != 11U) {
                suffix = "_one";
            } else if(mod10 >= 2U && mod10 <= 4U && (mod100 < 12U || mod100 > 14U)) {
                suffix = "_few";
            } else {
                suffix = "_many";
            }
        } else if(s_current >= 0 && s_current < s_pack_count) {
            suffix = (abs_n == 1U) ? "_one" : "_other";
        }

        if(suffix != NULL) {
            lv_snprintf(plural_key, sizeof(plural_key), "%s%s", base_key, suffix);
            fmt = lm_entry_text(plural_key);
        }
        if(fmt == NULL) {
            fmt = lm_entry_text(base_key);
        }
        if(fmt == NULL && suffix != NULL) {
            lv_snprintf(plural_key, sizeof(plural_key), "%s%s", base_key, suffix);
            fmt = LanguageCatalog_DefaultText(plural_key);
        }
        if(fmt == NULL) {
            fmt = LanguageCatalog_DefaultText(base_key);
        }
    }

    if(!lm_is_safe_int_fmt(fmt)) {
        fmt = lm_is_safe_int_fmt(default_fmt) ? default_fmt : "%d";
    }
    lv_snprintf(buf, buf_size, fmt, count);
}

/*
 * 译文缓存：记录本模块输出过的「译文 → 词条 key」。
 * 语言包只覆盖当前语言，界面上的旧译文无法反查回 key，
 * 靠这张表保证「中文 → 俄文」这类连续切换也能正确翻译。
 */
#define LM_CACHE_MAX 64

typedef struct {
    char text[LM_TEXT_MAX];
    char key[LM_KEY_MAX];
} lm_cache_t;

static lm_cache_t s_cache[LM_CACHE_MAX];
static int s_cache_count;
static int s_cache_next;

static const char * lm_cache_lookup(const char * text)
{
    int i;

    for(i = 0; i < s_cache_count; i++) {
        if(strcmp(s_cache[i].text, text) == 0) {
            return s_cache[i].key;
        }
    }
    return NULL;
}

static void lm_cache_store(const char * text, const char * key)
{
    int slot;

    if(text == NULL || key == NULL || text[0] == '\0') {
        return;
    }
    if(lm_cache_lookup(text) != NULL) {
        return; /* 已有该译文的 key，无需重复记录 */
    }
    slot = (s_cache_count < LM_CACHE_MAX) ? s_cache_count++ : (s_cache_next++ % LM_CACHE_MAX);
    lm_copy(s_cache[slot].text, sizeof(s_cache[slot].text), text);
    lm_copy(s_cache[slot].key, sizeof(s_cache[slot].key), key);
}

static void lm_cache_clear(void)
{
    s_cache_count = 0;
    s_cache_next = 0;
    memset(s_cache, 0, sizeof(s_cache));
}

/*----对外：界面文字就地翻译 ----*/

/*
 * 翻译实现。literal = 1：入参是界面代码里写死的原文（对话框、ON/OFF、
 * 子菜单行文字等），源语言（英文）包下若客户未定制该词条则原样返回，不能被内置映射表改写
 * （否则 OFF→Off、Outline→Contour 这类英文漂移会回到界面上）；若客户在英文包中主动修改了
 * 词条值（entry->customized == 1），则返回客户修改后的值。
 * literal = 0：走语言包词条语义（标题、顶层列表行的显示文本以语言包为准）。
 * 两种模式都保留“反向查到的旧译文”的还原，保证切回英文时界面不会停在译文上。
 */
static const char * lm_translate(const char * text, int literal)
{
    int j;
    const char * key = NULL;
    const lm_entry_t * entry = NULL;
    int known_translation = 0;

    if(text == NULL || text[0] == '\0' || s_current < 0) {
        return text;
    }

    /* 1) 按当前语言包的译文反查：连续切换语言时，界面上的旧译文也能被替换 */
    for(j = 0; j < s_entry_count; j++) {
        if(strcmp(s_entries[j].text, text) == 0) {
            key = s_entries[j].key;
            known_translation = 1;
            break;
        }
    }

    /* 2) 命中译文缓存：上一次本模块输出过的译文可以还原成 key */
    if(key == NULL) {
        key = lm_cache_lookup(text);
        if(key != NULL) {
            known_translation = 1;
        }
    }

    /* 3) 按统一内置英文映射表反查（界面里大量是英文字面量） */
    if(key == NULL) {
        key = LanguageCatalog_KeyFromSource(text);
    }

    /* 4) 直接作为词条 key 查找（支持调用方直传规范 key） */
    if(key == NULL && (lm_find_entry(text) != NULL || LanguageCatalog_DefaultText(text) != NULL)) {
        key = text;
    }

    if(key == NULL) {
        return text; /* 未命中：原样返回，调用方据此跳过重设文本 */
    }

    entry = lm_find_entry(key);
    if(entry == NULL) {
        /* 稀疏语言包缺该词条：若入参是上一语言的旧译文，则回退到内置英文默认表，避免残留旧译文 */
        if(known_translation) {
            const char * def_en = LanguageCatalog_DefaultText(key);
            if(def_en != NULL) {
                return def_en;
            }
        }
        return text;
    }
    if(entry->text == text) {
        return text;
    }

    /*
     * 源语言（英文）包 + 原文模式：经内置映射表命中的都是界面代码写死的英文原文，
     * 若客户未在 1english.txt 中专门修改该词条（!entry->customized），直接原样返回
     * （含换行的对话框原文和 OFF/Outline 原样保留）；若客户主动定制了该英文词条，
     * 或当前入参是反向查到的旧译文（known_translation），则返回语言包中的词条值。
     */
    if(literal && s_source_lang && !known_translation && !entry->customized) {
        return text;
    }

    lm_cache_store(entry->text, key);
    return entry->text;
}

const char * LanguageManager_TranslateUi(const char * text)
{
    return lm_translate(text, 0);
}

const char * LanguageManager_TranslateLiteral(const char * text)
{
    return lm_translate(text, 1);
}

void LanguageManager_SetRelocalize(language_manager_relocalize_cb_t cb)
{
    s_relocalize_cb = cb;
}

void LanguageManager_Relocalize(void)
{
    if(s_relocalize_cb != NULL) {
        s_relocalize_cb();
    }
}
