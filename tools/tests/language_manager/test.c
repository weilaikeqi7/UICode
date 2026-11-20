#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"

test_app_state_t g_app;
static int checks;
static int refreshes;
static int directory_opens;

#ifdef UI_SIMULATOR_LANG_PATH
#define TEST_DEFAULT_DIR UI_SIMULATOR_LANG_PATH
#else
#define TEST_DEFAULT_DIR "./assets/lang/"
#endif

#define CHECK(expression) do { checks++; if(!(expression)) { \
    printf("FAIL %s:%d: %s\n", __func__, __LINE__, #expression); return 1; \
} } while(0)

static const char * native_path(const char * path)
{
    return path[0] == 'A' && path[1] == ':' ? path + 2 : path;
}

int lv_fs_open(lv_fs_file_t * file, const char * path, int mode)
{
    (void)mode;
    *file = fopen(native_path(path), "rb");
    return *file != NULL ? 0 : -1;
}

int lv_fs_close(lv_fs_file_t * file)
{
    return fclose(*file);
}

int lv_fs_read(lv_fs_file_t * file, void * buffer, uint32_t amount, uint32_t * read_bytes)
{
    *read_bytes = (uint32_t)fread(buffer, 1, amount, *file);
    return ferror(*file) ? -1 : 0;
}

int lv_fs_dir_open(lv_fs_dir_t * directory, const char * path)
{
    directory_opens++;
    *directory = opendir(native_path(path));
    return *directory != NULL ? 0 : -1;
}

int lv_fs_dir_read(lv_fs_dir_t * directory, char * name, uint32_t size)
{
    struct dirent * entry = readdir(*directory);
    snprintf(name, size, "%s", entry != NULL ? entry->d_name : "");
    return 0;
}

int lv_fs_dir_close(lv_fs_dir_t * directory)
{
    return closedir(*directory);
}

static void reset_manager(void)
{
    LanguageManager_Deinit();
    memset(&g_app, 0, sizeof(g_app));
    directory_opens = 0;
}

static void resource_path(const char * path)
{
    snprintf(g_app.resources.translate, sizeof(g_app.resources.translate), "%s", path);
}

static int test_priority(void)
{
    int previous_opens;

    reset_manager();
    g_app.ui.language_item.index = 1;
    CHECK(LanguageManager_Init(NULL) == 0);
    CHECK(LanguageManager_Load(1) == 0);
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(LanguageManager_Current() == 1);
    resource_path("ipc");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), "ipc") == 0);
    CHECK(g_app.ui.language_item.index == 1);
    CHECK(LanguageManager_Load(g_app.ui.language_item.index) == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "ipc1 Settings") == 0);
    previous_opens = directory_opens;
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(directory_opens == previous_opens);
    CHECK(LanguageManager_Current() == 1);
    CHECK(strcmp(LanguageManager_Text("setup"), "ipc1 Settings") == 0);
    resource_path("changed");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), "changed") == 0);
    CHECK(LanguageManager_Current() == -1);
    CHECK(LanguageManager_Load(g_app.ui.language_item.index) == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "changed1 Settings") == 0);
    resource_path("");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), TEST_DEFAULT_DIR) == 0);
    CHECK(LanguageManager_Load(g_app.ui.language_item.index) == 0);
    CHECK(LanguageManager_Current() == 1);
    CHECK(strcmp(LanguageManager_Text("setup"), "assets/lang1 Settings") == 0);

    reset_manager();
    CHECK(LanguageManager_Init("") == 0);
    resource_path(TEST_DEFAULT_DIR);
    CHECK(LanguageManager_Load(1) == 0);
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(LanguageManager_Current() == 1);
    resource_path("ipc");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), "ipc") == 0);
    return 0;
}

static int test_explicit(void)
{
    reset_manager();
    CHECK(LanguageManager_Init(TEST_DEFAULT_DIR) == 0);
    CHECK(LanguageManager_Load(1) == 0);
    resource_path("ipc");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), TEST_DEFAULT_DIR) == 0);
    CHECK(LanguageManager_Current() == 1);
    resource_path("");
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(LanguageManager_Current() == 1);
    CHECK(LanguageManager_Init("empty") == -1);
    resource_path("ipc");
    CHECK(LanguageManager_SyncFromResources() == -1);
    CHECK(strcmp(LanguageManager_Directory(), "empty") == 0);
    CHECK(LanguageManager_Count() == 0);
    LanguageManager_Deinit();
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(strcmp(LanguageManager_Directory(), "ipc") == 0);
    return 0;
}

static int test_retry(void)
{
    FILE * pack;
    int previous_opens;

    reset_manager();
    CHECK(LanguageManager_Init(NULL) == 0);
    resource_path("empty");
    CHECK(LanguageManager_SyncFromResources() == -1);
    CHECK(strcmp(LanguageManager_Directory(), "empty") == 0);
    CHECK(LanguageManager_Current() == -1);
    pack = fopen("empty/recovered.txt", "wb");
    CHECK(pack != NULL);
    CHECK(fputs("language = Recovered\nlangType = Recovered\nsetup = Recovered Settings\n", pack) >= 0);
    CHECK(fclose(pack) == 0);
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(LanguageManager_Load(0) == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "Recovered Settings") == 0);
    previous_opens = directory_opens;
    CHECK(LanguageManager_SyncFromResources() == 0);
    CHECK(directory_opens == previous_opens);
    CHECK(LanguageManager_Current() == 0);
    CHECK(remove("empty/recovered.txt") == 0);
    return 0;
}

static void refresh_callback(void)
{
    refreshes++;
}

static int test_parser(void)
{
    char fmt_buf[64];
    reset_manager();
    CHECK(LanguageManager_Init("parser") == 0);
    CHECK(LanguageManager_Count() == 2);
    CHECK(LanguageManager_Current() == -1);
    CHECK(g_app.ui.language_item.count == 2);
    CHECK(strcmp(LanguageManager_PackFile(0), "0valid.txt") == 0);
    CHECK(LanguageManager_PackName(-1) == NULL);
    CHECK(LanguageManager_Load(-99) == 0);
    CHECK(LanguageManager_Current() == 0);
    CHECK(g_app.ui.language_item.index == 0);
    CHECK(LanguageManager_PackId(0) == 10);
    CHECK(LanguageManager_FindById(10) == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "New=Value") == 0);
    CHECK(strcmp(LanguageManager_Text("multiline"), "Line1\nLine2") == 0);
    CHECK(strcmp(LanguageManager_Text("quoted"), "Quoted\tText") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "standbyMinutesFormat", 1, "%d min");
    CHECK(strcmp(fmt_buf, "1 min_one") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "standbyMinutesFormat", 5, "%d min");
    CHECK(strcmp(fmt_buf, "5 min_many") == 0);
    CHECK(strcmp(LanguageManager_Text("final"), "Last Line") == 0);
    CHECK(strcmp(LanguageManager_Text("ignored"), "ignored") == 0);
    CHECK(strcmp(LanguageManager_Text("missing"), "missing") == 0);
    CHECK(strcmp(LanguageManager_TextOr("missing", "fallback"), "fallback") == 0);
    CHECK(strcmp(LanguageManager_Text(NULL), "") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Settings"), "New=Value") == 0);
    CHECK(LanguageManager_TranslateUi(NULL) == NULL);
    CHECK(LanguageManager_Load(99) == 0);
    CHECK(LanguageManager_Current() == 1);
    CHECK(strcmp(LanguageManager_Text("setup"), "Second Settings") == 0);
    CHECK(LanguageManager_Reload() == 0);
    CHECK(LanguageManager_Current() == 1);
    CHECK(strcmp(LanguageManager_Text("setup"), "Second Settings") == 0);
    LanguageManager_SetRelocalize(refresh_callback);
    LanguageManager_Relocalize();
    CHECK(refreshes == 1);
    LanguageManager_Deinit();
    CHECK(LanguageManager_Count() == 0);
    CHECK(LanguageManager_Current() == -1);
    CHECK(strcmp(LanguageManager_Directory(), "") == 0);
    LanguageManager_SetRelocalize(NULL);
    return 0;
}

static int test_source_language(void)
{
    reset_manager();
    CHECK(LanguageManager_Init("source") == 0);
    CHECK(LanguageManager_Count() == 3);

    /* 英文是源语言。走语言包语义（TranslateUi）时，别名表照样生效，界面得到
       语言包里的英文值，这与旧版本一致（Date -> Date and Time、OFF -> Off）。 */
    CHECK(LanguageManager_Load(0) == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("OFF"), "Off") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("ON"), "On") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Outline"), "Contour") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Setting"), "Settings") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("White Hot"), "White Hot") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Saving\nnow ?"), "Saving\nnow ?") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("unknown literal"), "unknown literal") == 0);

    /* 走源码字面量语义（TranslateLiteral）时，源语言必须原样返回：大小写、
       多行换行、旧英文包的不同措辞都不能改。 */
    CHECK(strcmp(LanguageManager_TranslateLiteral("OFF"), "OFF") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("ON"), "ON") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("Outline"), "Outline") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("Setting"), "Setting") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("White Hot"), "White Hot") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("Saving\nnow ?"), "Saving\nnow ?") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("unknown literal"), "unknown literal") == 0);

    /* 换成译文语言时两种语义都翻译。 */
    CHECK(LanguageManager_Load(1) == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("OFF"), "OffTranslated") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("ON"), "OnTranslated") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Setting"), "SettingsTranslated") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("OFF"), "OffTranslated") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("Outline"), "ContourTranslated") == 0);

    /* 切回英文：调用方传入英文原文，按双语义直查恢复；不再对旧译文做反查/缓存。 */
    CHECK(LanguageManager_Load(0) == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("OFF"), "Off") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("ON"), "On") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("Setting"), "Settings") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("OFF"), "OFF") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("Outline"), "Outline") == 0);
    /* 旧译文不再被反查转换，未命中时原样返回。 */
    CHECK(strcmp(LanguageManager_TranslateUi("OffTranslated"), "OffTranslated") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("OffTranslated"), "OffTranslated") == 0);

    /* 文件名带 english 的包，即使 langType 被改过，也按源语言处理。 */
    CHECK(LanguageManager_Load(2) == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("OFF"), "Off") == 0);
    CHECK(strcmp(LanguageManager_TranslateLiteral("OFF"), "OFF") == 0);

    LanguageManager_Deinit();
    return 0;
}

static int test_hardening(void)
{
    char fmt_buf[64];
    FILE * f;

    /* 1. Atomic LanguageManager_Load + empty value skip + direct key lookup + FormatCount safety */
    reset_manager();
    f = fopen("empty/0first.txt", "wb");
    CHECK(f != NULL);
    CHECK(fputs("language = First\nlangType = First\nlangId = 5\nsetup = First Setup\nstandby = First Standby\nemptyKey =   \n"
                "badFmt = %s %n\nmultiFmt = %d %d\nsafeFmt = %d units\n", f) >= 0);
    CHECK(fclose(f) == 0);

    f = fopen("empty/1second.txt", "wb");
    CHECK(f != NULL);
    CHECK(fputs("language = Second\nlangType = Second\nlangId = 10\nsetup = Second Setup\n", f) >= 0);
    CHECK(fclose(f) == 0);

    CHECK(LanguageManager_Init("empty") == 0);
    CHECK(LanguageManager_Count() == 2);
    CHECK(LanguageManager_SelectById(10) == 1);
    CHECK(LanguageManager_Load(0) == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "First Setup") == 0);
    CHECK(strcmp(LanguageManager_TextOr("emptyKey", "Fallback"), "Fallback") == 0);
    CHECK(strcmp(LanguageManager_TranslateUi("standby"), "First Standby") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "badFmt", 7, "%d min");
    CHECK(strcmp(fmt_buf, "7 min") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "multiFmt", 7, "%d min");
    CHECK(strcmp(fmt_buf, "7 min") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "safeFmt", 1, "%d min");
    CHECK(strcmp(fmt_buf, "1 units") == 0);
    LanguageManager_FormatCount(fmt_buf, sizeof(fmt_buf), "safeFmt", -2147483647 - 1, "%d min");
    CHECK(strstr(fmt_buf, "units") != NULL);

    CHECK(remove("empty/1second.txt") == 0);
    CHECK(LanguageManager_Load(1) == -1);
    CHECK(LanguageManager_Current() == 0);
    CHECK(strcmp(LanguageManager_Text("setup"), "First Setup") == 0);

    /* 2. LanguageManager_Reload restores by langId even when a new lower-sorted pack appears */
    f = fopen("empty/1second.txt", "wb");
    CHECK(f != NULL);
    CHECK(fputs("language = Second\nlangType = Second\nlangId = 10\nsetup = Second Setup\n", f) >= 0);
    CHECK(fclose(f) == 0);
    CHECK(LanguageManager_Reload() == 0);
    CHECK(LanguageManager_Load(LanguageManager_FindById(10)) == 0);
    CHECK(LanguageManager_Current() == 1);
    CHECK(LanguageManager_PackId(LanguageManager_Current()) == 10);

    f = fopen("empty/00inserted.txt", "wb");
    CHECK(f != NULL);
    CHECK(fputs("language = Inserted\nlangType = Inserted\nlangId = 99\nsetup = Inserted Setup\n", f) >= 0);
    CHECK(fclose(f) == 0);
    CHECK(LanguageManager_Reload() == 0);
    CHECK(LanguageManager_Count() == 3);
    CHECK(LanguageManager_Current() == 2);
    CHECK(LanguageManager_PackId(LanguageManager_Current()) == 10);
    CHECK(strcmp(LanguageManager_Text("setup"), "Second Setup") == 0);

    /* 3. >10 language packs (12 packs) sync cleanly to g_app.ui.language_item.labels[16] */
    char fname[64];
    for(int i = 0; i < 9; i++) {
        snprintf(fname, sizeof(fname), "empty/2extra%d.txt", i);
        f = fopen(fname, "wb");
        CHECK(f != NULL);
        fprintf(f, "language = Extra%d\nlangType = Extra%d\nlangId = %d\nsetup = S%d\n", i, i, 20 + i, i);
        CHECK(fclose(f) == 0);
    }
    CHECK(LanguageManager_Reload() == 0);
    CHECK(LanguageManager_Count() == 12);
    CHECK(g_app.ui.language_item.count == 12);
    CHECK(strcmp(g_app.ui.language_item.labels[11], "Extra8") == 0);

    /* 4. Cleanup temporary test packs */
    CHECK(remove("empty/00inserted.txt") == 0);
    CHECK(remove("empty/0first.txt") == 0);
    CHECK(remove("empty/1second.txt") == 0);
    for(int i = 0; i < 9; i++) {
        snprintf(fname, sizeof(fname), "empty/2extra%d.txt", i);
        CHECK(remove(fname) == 0);
    }

    LanguageManager_Deinit();
    return 0;
}

int main(int argc, char ** argv)
{
    int failures = 0;
    const char * suite = argc > 1 ? argv[1] : "all";

    if(strcmp(suite, "all") == 0) {
        failures += test_priority();
        failures += test_explicit();
        failures += test_retry();
    }
    failures += test_parser();
    failures += test_source_language();
    failures += test_hardening();
    LanguageManager_Deinit();
    printf("LANGUAGE_MANAGER_CHECKS=%d FAILURES=%d\n", checks, failures);
    return failures != 0;
}
