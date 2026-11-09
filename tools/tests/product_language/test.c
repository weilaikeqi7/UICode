#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"

test_app_state_t g_app;
static int checks;

#define CHECK(expression) do { checks++; if(!(expression)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression); exit(1); \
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

typedef struct { char text[256]; } lv_obj_t;
typedef struct { uint8_t id; const char * item; int kind; } menu_row_desc_t;
typedef enum { SM_LABEL, SM_ITEM, SM_SWITCH } sm_kind_t;
typedef struct { lv_obj_t ** pglobal; const char * item; sm_kind_t kind; } sm_row_t;
typedef struct { const sm_row_t * rows; uint16_t count; } sm_group_t;

#define MENU_TOP_MAX_ROWS 64
#define MENU_ROW_SWITCH 2
#define MENU_ROW_ENTER_SWITCH 3

static void ui_app_fit_label(lv_obj_t * label) { (void)label; }
static void ui_app_refresh_switch(lv_obj_t * row) { (void)row; }
static void ui_app_relocalize_dialogs(void) {}
static void ui_app_refresh_info(void) {}

static lv_obj_t title_widgets[6];
static lv_obj_t * ui_menu_page1_title = &title_widgets[0];
static lv_obj_t * ui_menu_page2_title = &title_widgets[1];
static lv_obj_t * ui_menu_settings_title = &title_widgets[2];
static lv_obj_t * ui_menu_reticle_title = &title_widgets[3];
static lv_obj_t * ui_menu_distance_title = &title_widgets[4];
static lv_obj_t * ui_menu_calibration_title = &title_widgets[5];
static sm_group_t submenu;

static void lv_label_set_text(lv_obj_t * label, const char * text)
{
    snprintf(label->text, sizeof(label->text), "%s", text);
}

static const char * lv_label_get_text(lv_obj_t * label)
{
    return label->text;
}

static void ui_app_apply_label_text(lv_obj_t * label, const char * text)
{
    if(label != NULL && text != NULL) lv_label_set_text(label, text);
    ui_app_fit_label(label);
}

static lv_obj_t * row_item_label(lv_obj_t * row, int kind)
{
    (void)kind;
    return row;
}

static lv_obj_t * sub_row_item_label(lv_obj_t * row, sm_kind_t kind)
{
    (void)kind;
    return row;
}

void menu_sub_apply_text(const sm_group_t * groups, uint32_t group_count);

static void menu_sub_relocalize(void)
{
    menu_sub_apply_text(&submenu, 1);
}

#include "product_functions.inc"
#include "english_literals.inc"

/* UTF-8 里阿拉伯文（U+0600..U+06FF）的首字节是 0xD8..0xDB。 */
static int has_foreign_script(const char * text)
{
    for(; *text != '\0'; text++) {
        unsigned char byte = (unsigned char)*text;
        if(byte >= 0xD8 && byte <= 0xDB) return 1;
    }
    return 0;
}

/*
 * 英文包是"源语言"：源码里的 UI 文案必须原样显示（否则 OFF 会变 Off、
 * Outline 会变 Contour、多行对话框文案会丢换行）。切到阿拉伯语必须真的
 * 翻译；再从阿拉伯语切回英文时，界面上的旧译文要能回到英文，不能残留阿拉伯文。
 */
static void check_english_pack_identity(void)
{
    static char roundtrip[16][128];
    int index, translated_count = 0;

    CHECK(s_english_literal_count >= 60);
    CHECK(LanguageManager_Load(1) == 0);
    for(index = 0; index < s_english_literal_count; index++) {
        const char * literal = s_english_literals[index];
        const char * text = LanguageManager_TranslateLiteral(literal);
        if(strcmp(text, literal) != 0) {
            fprintf(stderr, "english identity drift: \"%s\" -> \"%s\"\n", literal, text);
        }
        CHECK(strcmp(text, literal) == 0);
    }
    for(index = 0; index < s_english_literal_count; index += 16) {
        int chunk_end = index + 16 < s_english_literal_count ? index + 16 : s_english_literal_count;
        int count = 0, cursor;
        CHECK(LanguageManager_Load(2) == 0);
        for(cursor = index; cursor < chunk_end; cursor++) {
            const char * literal = s_english_literals[cursor];
            const char * text = LanguageManager_TranslateLiteral(literal);
            CHECK(text != NULL && text[0] != '\0');
            if(strcmp(text, literal) == 0) continue;
            translated_count++;
            snprintf(roundtrip[count], sizeof(roundtrip[count]), "%s", text);
            count++;
        }
        CHECK(LanguageManager_Load(1) == 0);
        for(cursor = 0; cursor < count; cursor++) {
            const char * text = LanguageManager_TranslateUi(roundtrip[cursor]);
            CHECK(text != NULL && text[0] != '\0');
            if(has_foreign_script(text)) {
                fprintf(stderr, "translated text survived the switch back to english: \"%s\"\n", text);
            }
            CHECK(!has_foreign_script(text));
        }
    }
    /* 俄语包缺 41 个新增键，这些文案回退英文；仍有 30 条以上必须真的被翻译。 */
    CHECK(translated_count >= 30);
    printf("english pack identity: %d logical sources, %d translations, round-trip clean\n",
           s_english_literal_count, translated_count);
}

int main(int argument_count, char ** arguments)
{
    CHECK(argument_count == 3);
    lv_obj_t lrf = {0}, mode = {0}, brightness = {0};
    lv_obj_t option = {0}, profile = {0}, numeric = {0};
    lv_obj_t * option_row = &option;
    lv_obj_t * profile_row = &profile;
    lv_obj_t * numeric_row = &numeric;
    menu_row_desc_t descriptors[] = {{1, "OFF", 0}, {2, "White Hot", 0}, {3, NULL, 0}};
    sm_row_t subrows[] = {{&option_row, "Black Hot", SM_ITEM},
                         {&profile_row, "G1", SM_LABEL}, {&numeric_row, "-512", SM_LABEL}};
    submenu.rows = subrows;
    submenu.count = 3;
    s_row_count = 3;
    s_rows[0].row = &lrf;
    s_rows[1].row = &mode;
    s_rows[2].row = &brightness;
    for(uint16_t index = 0; index < s_row_count; index++) s_rows[index].row_desc = &descriptors[index];
    CHECK(LanguageManager_Init(arguments[1]) == 0);
    CHECK(LanguageManager_Count() == 3);
    check_english_pack_identity();
    CHECK(LanguageManager_Load(1) == 0);
    menu_row_set_item(1, "ON");
    menu_row_set_item(2, "Black Hot");
    menu_row_set_item(3, "9");
    lv_label_set_text(&profile, "G4");
    lv_label_set_text(&numeric, "123");
    ui_app_set_title(ui_menu_page1_title, "Image Mode");
    ui_app_set_title(ui_menu_settings_title, "Setting");
    LanguageManager_SetRelocalize(ui_relocalize_ui);
    LanguageManager_Relocalize();
    CHECK(strcmp(lrf.text, LanguageManager_TranslateUi("ON")) == 0);
    CHECK(strcmp(mode.text, "Black Hot") == 0);
    CHECK(strcmp(brightness.text, "9") == 0);
    CHECK(LanguageManager_Load(0) == 0);
    LanguageManager_Relocalize();
    CHECK(strcmp(lrf.text, "开") == 0);
    CHECK(strcmp(mode.text, "黑热") == 0);
    CHECK(strcmp(option.text, "黑热") == 0);
    CHECK(strcmp(ui_menu_page1_title->text, "图像模式") == 0);
    check_focus_writers();
    ui_app_set_title(ui_menu_page1_title, "Image Mode");
    ui_app_set_title(ui_menu_settings_title, "Setting");
    const int translated_languages[] = { 2 };
    for(unsigned language_index = 0; language_index < sizeof(translated_languages) / sizeof(translated_languages[0]); language_index++) {
        int language = translated_languages[language_index];
        CHECK(LanguageManager_Load(language) == 0);
        LanguageManager_Relocalize();
        CHECK(strcmp(lrf.text, LanguageManager_TranslateUi("ON")) == 0);
        CHECK(strcmp(mode.text, LanguageManager_TranslateUi("Black Hot")) == 0);
        CHECK(strcmp(option.text, LanguageManager_TranslateUi("Black Hot")) == 0);
        CHECK(strcmp(ui_menu_page1_title->text, LanguageManager_TranslateUi("Image Mode")) == 0);
        CHECK(strcmp(ui_menu_settings_title->text, LanguageManager_TranslateUi("Setting")) == 0);
        CHECK(strcmp(brightness.text, "9") == 0);
        CHECK(strcmp(profile.text, "G4") == 0);
        CHECK(strcmp(numeric.text, "123") == 0);
        check_focus_writers();
        ui_app_set_title(ui_menu_page1_title, "Image Mode");
        ui_app_set_title(ui_menu_settings_title, "Setting");
    }
    CHECK(LanguageManager_Load(0) == 0);
    menu_row_set_item(1, "OFF");
    menu_row_set_item(2, "White Hot");
    CHECK(strcmp(lrf.text, "关") == 0);
    CHECK(strcmp(mode.text, "白热") == 0);
    CHECK(LanguageManager_Load(2) == 0);
    LanguageManager_Relocalize();
    CHECK(strcmp(mode.text, LanguageManager_TranslateUi("White Hot")) == 0);
    CHECK(strcmp(lrf.text, LanguageManager_TranslateUi("OFF")) == 0);
    CHECK(strcmp(lv_label_get_text(&numeric), "123") == 0);
    LanguageManager_Deinit();
    CHECK(LanguageManager_Init(arguments[2]) == 0);
    CHECK(LanguageManager_Count() == 2);
    CHECK(LanguageManager_Load(0) == 0);
    menu_row_set_item(1, "ON");
    menu_row_set_item(2, "Black Hot");
    ui_app_set_title(ui_menu_page1_title, "Image Mode");
    ui_app_set_title(ui_menu_settings_title, "Setting");
    LanguageManager_SetRelocalize(ui_relocalize_ui);
    LanguageManager_Relocalize();
    CHECK(strcmp(lrf.text, "开") == 0);
    CHECK(strcmp(mode.text, "黑热") == 0);
    CHECK(strcmp(option.text, "黑热") == 0);
    CHECK(strcmp(ui_menu_page1_title->text, "图像模式") == 0);
    CHECK(LanguageManager_Load(1) == 0);
    LanguageManager_Relocalize();
    CHECK(strcmp(lrf.text, "ON") == 0);
    CHECK(strcmp(mode.text, "Black Hot") == 0);
    CHECK(strcmp(option.text, "Black Hot") == 0);
    CHECK(strcmp(ui_menu_page1_title->text, "Image Mode") == 0);
    CHECK(strcmp(ui_menu_settings_title->text, "Setting") == 0);
    CHECK(strcmp(brightness.text, "9") == 0);
    CHECK(strcmp(profile.text, "G4") == 0);
    CHECK(strcmp(numeric.text, "123") == 0);
    check_focus_writers();
    LanguageManager_Deinit();
    printf("%d product checks passed: live values, sparse fallback, focus writers, numeric/profile preservation\n", checks);
    return 0;
}
