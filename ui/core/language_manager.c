//
// 多语言管理器实现（具体设计说明见 language_manager.h）
//
// 语言包读写统一走 LVGL 的 lv_fs 接口（LV_FS_STDIO 驱动，盘符 'A'），这样
// Linux 设备与 Windows 模拟器共用同一套目录/文件访问代码，不必在本模块里写
// dirent / FindFirstFile 的平台分支（rg26a 用的是 scandir，不可移植）。
//

#include "ui/core/language_manager.h"

#include "ui/core/app_state.h"
#include "lvgl.h"

#include <stdlib.h>
#include <string.h>

/* 语言包目录原生路径最大长度 */
#define LM_PATH_MAX   256
/* 单个词条 key / value 的最大长度（含结尾 0） */
#define LM_KEY_MAX    48
#define LM_TEXT_MAX   192
/* 单个语言包文件最大字节数（rg26a 的包约 7KB，留足余量） */
#define LM_FILE_MAX   32768
/* 一次扫描最多记录的文件名个数（仅用于排序后逐个校验） */
#define LM_SCAN_MAX   64
/* 文件名最大长度 */
#define LM_FILE_NAME_MAX 64

/* 未指定目录时的默认值，与 ./assets/fonts/ 同级 */
#ifdef UI_SIMULATOR_LANG_PATH
#define LM_DEFAULT_DIR UI_SIMULATOR_LANG_PATH
#else
#define LM_DEFAULT_DIR "./assets/lang/"
#endif

typedef struct {
    char key[LM_KEY_MAX];
    char text[LM_TEXT_MAX];
} lm_entry_t;

typedef struct {
    char path[LM_PATH_MAX];               /* lv_fs 可用的完整路径，如 A:./assets/lang/1english.txt */
    char file[LM_FILE_NAME_MAX];          /* 文件名 */
    char lang_name[LANGUAGE_MANAGER_NAME_MAX]; /* language 值：菜单显示名 */
    char pack_name[LANGUAGE_MANAGER_NAME_MAX]; /* langType 值：语言包名 */
} lm_pack_t;

/* 英文界面文本 -> 词条 key 的内置映射表。
 * 新 UI 里有大量写死的英文字面量（菜单标题、对话框标题等），语言包用的是
 * rg26a 的 key 命名，这里把两者对应起来。语言包里没有对应 key 的条目
 * （如 Sharpness / Bluetooth / Tilt 等新 UI 才有的词）不做映射，保持英文。 */
typedef struct {
    const char * en;
    const char * key;
} lm_ui_map_t;

static const lm_ui_map_t s_ui_map[] = {
    { "Yes",                 "yes" },
    { "No",                  "no" },
    { "Confirm",             "confirm" },
    { "Cancel",              "cancel" },
    { "Return",              "exit" },
    { "Information",         "information" },
    { "Warning",             "warning" },
    { "On",                  "on" },
    { "ON",                  "on" },
    { "Off",                 "off" },
    { "OFF",                 "off" },
    { "Save",                "save" },
    { "Mode",                "mode" },
    { "Status",              "status" },
    { "Type",                "type" },
    { "Color",               "color" },
    { "Threshold",           "threshold" },
    { "Duration",            "duration" },
    { "Distance",            "distance" },
    { "Altitude",            "altitude" },
    { "Adjustment",          "adjust" },
    { "Extend",              "extend" },
    { "PIP",                 "pip" },
    { "Image Mode",          "imageMode" },
    { "Brightness",          "luma" },
    { "Contrast",            "contrast" },
    { "Zoom",                "zoom" },
    { "Pseudocolor",         "pseudoColor" },
    { "White Hot",           "pseudoColor1" },
    { "Black Hot",           "pseudoColor2" },
    { "Iron Red",            "pseudoColor3" },
    { "Desert Yellow",       "pseudoColor4" },
    { "Green Hot",           "pseudoColor5" },
    { "Red Hot",             "pseudoColor6" },
    { "Sky",                 "pseudoColor7" },
    { "Contour",             "pseudoColor8" },
    { "Reticle",             "reticlePara" },
    { "Reticle Style",       "reticleStyle" },
    { "Reticle Color",       "reticleColor" },
    { "Reticle Rotation",    "reticleRotate" },
    { "LRF",                 "rangefinder" },
    { "Compass",             "compass" },
    { "Compass Calibration", "calibration" },
    { "Calibration",         "calibration" },
    { "Magnetic Declination","magneticDeclination" },
    { "Dead Pixel Repair",   "badPixelRemoval" },
    { "Playback",            "playBack" },
    { "Setting",             "setup" },
    { "Settings",            "setup" },
    { "Language",            "languageMenu" },
    { "Langauge",            "languageMenu" },
    { "Factory Reset",       "restoreFactorySetting" },
    { "System Info",         "version" },
    { "Format SD",           "formatDisk" },
    { "Formatting SD",       "formatDisk" },
    { "Date",                "dateTime" },
    { "Time",                "dateTime" },
    { "Wi-Fi",               "wifi" },
    { "WIFI",                "wifi" },
    { "GNSS",                "gnss" },
    { "Highlight", "highlight" },
    { "Sharpness", "sharpness" },
    { "Bluetooth", "bluetooth" },
    { "Tilt", "tilt" },
    { "Add Distance", "addDistance" },
    { "Ballistic", "ballistic" },
    { "Continuous Measure", "continuousMeasure" },
    { "Delete Distance", "deleteDistance" },
    { "Digtal Zoom", "digitalZoom" },
    { "Display switch", "displaySwitch" },
    { "Freeze", "freeze" },
    { "Microphone", "microphone" },
    { "Modify Distance", "modifyDistance" },
    { "Profile", "profile" },
    { "RAV Recording", "ravRecording" },
    { "Reticle Reset", "reticleReset" },
    { "Rotary switch", "rotarySwitch" },
    { "Set Primacy Distance", "primaryDistance" },
    { "Single Measure", "singleMeasure" },
    { "Standby Timer", "standbyTimer" },
    { "Status Bar", "statusBar" },
    { "Switch", "switch" },
    { "Unit", "unit" },
    { "Zero Clear/Reset", "zeroClearReset" },
    { "Zero Modify(X)", "zeroModifyX" },
    { "Zero Modify(Y)", "zeroModifyY" },
    { "Zeroing profile", "zeroingProfile" },
    { "Clear or Reset zero?", "zeroClearQuestion" },
    { "Clear", "clear" },
    { "Reset", "reset" },
    { "Confirm saving the result?", "saveCalibrationQuestion" },
    { "Are you sure you want to restore\nfactory settings ?", "factoryResetQuestion" },
    { "Save all the modifications related \nto the dividing lines ?", "saveReticleQuestion" },
    { "It has been detected that there \nare modification prompts to ask\nthe user whether to save ?", "saveChangesQuestion" },
    { "Is the device powered off?", "powerOffQuestion" },
    { "When performing Hot Pixel Repair, \nplease close objective lens cap", "pixelRepairInstruction" },
    { "Confirm formatting the SD card?", "formatQuestion" },
    { "Device name", "deviceName" },
    { "Password", "password" },
    { "Video URL", "videoUrl" },
    { "Version", "appVersion" },
    { "Outline", "pseudoColor8" },
    { "Declination", "magneticDeclination" },
    { "Start", "start" },
    { "Stop", "stop" },
    { "OK", "confirm" },
    { "Ok", "confirm" },
    { "Rotate 360° around the three \naxes(X, Y, Z) for three times each.", "tipCalibrationOperate4" },
};

static lm_pack_t s_packs[LANGUAGE_MANAGER_MAX_PACKS];
static int s_pack_count;
static char s_dir[LM_PATH_MAX];
static int s_explicit_dir;
static lm_entry_t * s_entries;
static int s_entry_count;
static int s_current = -1;
/*
 * 当前加载的语言包是否为“源语言”（英文）包：英文包里的词条值就是界面代码
 * 写死的英文原文，TranslateUi 必须原样返回，不能再被内置映射表改写
 * （否则 OFF→Off、Outline→Contour、Setting→Settings 这类英文漂移）。
 */
static int s_source_lang;
static language_manager_relocalize_cb_t s_relocalize_cb;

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

/* 去掉首尾空白（空格 / TAB / \r），返回新的起始位置 */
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
        } else if(n > 0 && tmp[n - 1] == '/') {
            lv_snprintf(out, out_size, "%s%s", tmp, file);
        } else {
            lv_snprintf(out, out_size, "%s/%s", tmp, file);
        }
        return;
    }

    n = strlen(tmp);
    if(n > 0 && tmp[n - 1] != '/') {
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

/*
 * 解析一份语言包。
 *   entries / cap / out_count：为 NULL 时只做校验（扫描阶段用）；
 *   lang_name / pack_name：language / langType 的值，任一缺失则认为文件不合法。
 * 返回 0 表示解析成功且具备 language 与 langType 两个关键字。
 */
static int lm_parse_pack(const char * fs_path,
                         lm_entry_t * entries, int cap, int * out_count,
                         char * lang_name, size_t lang_size,
                         char * pack_name, size_t pack_size)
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
        const char * key;
        const char * val;
        int found = -1;
        int i;

        if(nl != NULL) {
            *nl = '\0';
            cur = nl + 1;
        } else {
            cur += strlen(cur);
        }

        line = lm_trim(line);
        /* 空行与注释行跳过 */
        if(line[0] == '\0' || line[0] == ';' || line[0] == '#' || line[0] == '/') {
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

        if(strcmp(key, "language") == 0) {
            lm_copy(lang_name, lang_size, val);
            continue;
        }
        if(strcmp(key, "langType") == 0) {
            lm_copy(pack_name, pack_size, val);
            continue;
        }

        if(entries == NULL) {
            continue;
        }

        /* 重复 key 以最后一次出现为准（与 iniparser 的行为一致） */
        for(i = 0; i < count; i++) {
            if(strcmp(entries[i].key, key) == 0) {
                found = i;
                break;
            }
        }
        if(found >= 0) {
            lm_copy(entries[found].text, LM_TEXT_MAX, val);
            continue;
        }
        if(count >= cap) {
            continue;
        }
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
        lm_pack_t * pack;

        lm_fs_path(path, sizeof(path), s_dir, names[i]);

        /* 只为校验：language / langType 缺一不可 */
        if(lm_parse_pack(path, NULL, 0, NULL,
                         lang_name, sizeof(lang_name),
                         pack_name, sizeof(pack_name)) != 0) {
            LV_LOG_WARN("[LANG] skip invalid language pack %s", path);
            continue;
        }

        pack = &s_packs[s_pack_count];
        lm_copy(pack->path, sizeof(pack->path), path);
        lm_copy(pack->file, sizeof(pack->file), names[i]);
        lm_copy(pack->lang_name, sizeof(pack->lang_name), lang_name);
        lm_copy(pack->pack_name, sizeof(pack->pack_name), pack_name);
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
    s_current = -1;
    s_source_lang = 0;
    s_pack_count = 0;
    s_dir[0] = '\0';
    s_explicit_dir = 0;
}

static int lm_init_directory(const char * lang_dir)
{
    lm_copy(s_dir, sizeof(s_dir), lang_dir);
    s_entry_count = 0;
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
    int previous = s_current;
    int ret;

    s_entry_count = 0;
    s_current = -1;
    s_source_lang = 0;

    ret = lm_scan();
    if(ret != 0) {
        return ret;
    }
    if(previous >= 0) {
        if(previous >= s_pack_count) {
            previous = 0;
        }
        return LanguageManager_Load(previous);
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

int LanguageManager_Load(int index)
{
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

    if(s_entries == NULL) {
        s_entries = (lm_entry_t *)malloc(sizeof(lm_entry_t) * LANGUAGE_MANAGER_MAX_ENTRIES);
        if(s_entries == NULL) {
            LV_LOG_ERROR("[LANG] out of memory for language entries");
            return -1;
        }
    }

    s_entry_count = 0;
    if(lm_parse_pack(s_packs[index].path, s_entries, LANGUAGE_MANAGER_MAX_ENTRIES, &count,
                     NULL, 0, NULL, 0) != 0) {
        LV_LOG_ERROR("[LANG] load %s failed", s_packs[index].path);
        return -1;
    }

    s_entry_count = count;
    s_current = index;
    s_source_lang = lm_pack_is_source(&s_packs[index]);
    if(s_pack_count > 0) {
        g_app.ui.language_item.index = index;
    }

    LV_LOG_USER("[LANG] loaded %s (%d entries)", s_packs[index].path, count);
    return 0;
}

const char * LanguageManager_Text(const char * key)
{
    int i;

    if(key == NULL) {
        return "";
    }
    for(i = 0; i < s_entry_count; i++) {
        if(strcmp(s_entries[i].key, key) == 0) {
            return s_entries[i].text;
        }
    }
    return key;
}

const char * LanguageManager_TextOr(const char * key, const char * fallback)
{
    int i;

    if(key != NULL) {
        for(i = 0; i < s_entry_count; i++) {
            if(strcmp(s_entries[i].key, key) == 0) {
                return s_entries[i].text;
            }
        }
    }
    return (fallback != NULL) ? fallback : LanguageManager_Text(key);
}

/*----词条 / 译文缓存查询 ----*/

/* 按 key 查当前语言包的译文，查不到返回 NULL（与 LanguageManager_Text 不同：
 * 后者查不到会把 key 原样返回，直接写进标签会出现 "setup" 这种原始词条）。 */
static const char * lm_entry_text(const char * key)
{
    int i;

    if(key == NULL) {
        return NULL;
    }
    for(i = 0; i < s_entry_count; i++) {
        if(strcmp(s_entries[i].key, key) == 0) {
            return s_entries[i].text;
        }
    }
    return NULL;
}

/*
 * 译文缓存：记录本模块输出过的「译文 → 词条 key」。
 * 语言包只覆盖当前语言，界面上的旧译文无法反查回 key，
 * 靠这张表保证「中文 → 俄文」这类连续切换也能正确翻译。
 */
#define LM_CACHE_MAX 48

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
 * 子菜单行文字等），源语言（英文）包下必须原样返回，不能被内置映射表改写
 * （否则 OFF→Off、Outline→Contour 这类英文漂移会回到界面上）。
 * literal = 0：走语言包词条语义（标题、顶层列表行的显示文本以语言包为准）。
 * 两种模式都保留“反向查到的旧译文”的还原，保证切回英文时界面不会停在译文上。
 */
static const char * lm_translate(const char * text, int literal)
{
    size_t i;
    int j;
    const char * key = NULL;
    const char * translated = NULL;
    int known_translation = 0;

    if(text == NULL || text[0] == '\0' || s_entry_count <= 0) {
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

    /* 3) 按内置英文映射表反查（界面里大量是英文字面量） */
    if(key == NULL) {
        for(i = 0; i < sizeof(s_ui_map) / sizeof(s_ui_map[0]); i++) {
            if(strcmp(s_ui_map[i].en, text) == 0) {
                key = s_ui_map[i].key;
                break;
            }
        }
    }

    if(key == NULL) {
        return text; /* 未命中：原样返回，调用方据此跳过重设文本 */
    }

    /*
     * 源语言（英文）包 + 原文模式：经内置映射表命中的都是界面代码写死的英文原文，
     * 原文本就是该语言的显示文字，直接原样返回（含换行的对话框原文同样保留）；
     * 只有“反向查到的旧译文”（语言包值命中 / 译文缓存命中）才需要换回英文词条值，
     * 否则从其它语言切回英文时界面会停在译文上。
     */
    if(literal && s_source_lang && !known_translation) {
        return text;
    }

    translated = lm_entry_text(key);
    if(translated == NULL || translated == text) {
        return text; /* 当前语言包缺该词条：保持原文 */
    }

    lm_cache_store(translated, key);
    return translated;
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
