#include "ui/base/image_path.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/font_loader.h"
#include "ui/kit/i18n.h"
#include "ui/kit/media_browser/media_paging.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/kit/popup_stack.h"

#include "lvgl/lvgl.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_media_paging(void)
{
    assert(ui_media_days_in_month(2024, 2) == 29);
    assert(ui_media_days_in_month(2025, 2) == 28);
    assert(ui_media_days_in_month(2000, 2) == 29);
    assert(ui_media_days_in_month(1900, 2) == 28);
    assert(ui_media_days_in_month(2026, 4) == 30);

    ui_media_browser_state_t st;
    ui_media_state_init(&st, 12U);
    st.filter_enabled = true;
    ui_media_adjust_filter_field(&st, UI_MEDIA_FIELD_YEAR, 1); /* 2025 */
    assert(st.filter.year == 2025);
    ui_media_adjust_filter_field(&st, UI_MEDIA_FIELD_MONTH, 2); /* Feb */
    ui_media_adjust_filter_field(&st, UI_MEDIA_FIELD_DAY, -1);  /* wraps to 28 */
    assert(st.filter.day == 28);

    /* Leap-year clamp: 2024-02-29 -> switch year to 2025 -> day clamps to 28 */
    st.filter.year = 2024;
    st.filter.month = 2;
    st.filter.day = 29;
    ui_media_adjust_filter_field(&st, UI_MEDIA_FIELD_YEAR, 1);
    assert(st.filter.year == 2025 && st.filter.day == 28);

    UiRequestGetMediaFileList req;
    ui_media_build_list_request(&st, 0U, &req);
    assert(req.year == 2025 && req.month == 2 && req.day == 28 && req.hour == -1);
    assert(req.requestCount == 12U);

    /* Paging response consumes pending_req so duplicate response doesn't double-advance */
    ui_media_apply_page_response(&st, 30U, 12U);
    assert(st.paging.page == 1U && st.paging.page_count == 3U);
    st.pending_req = UI_MEDIA_REQ_NEXT;
    ui_media_apply_page_response(&st, 30U, 12U);
    assert(st.paging.page == 2U && st.pending_req == UI_MEDIA_REQ_INITIAL);
    ui_media_apply_page_response(&st, 30U, 12U);
    assert(st.paging.page == 2U); /* NOT 3! */

    /* Delete on last page with 1 item backs up to page 2 */
    int32_t next_page = 3;
    uint32_t start = ui_media_delete_start_index(3, 12U, 1U, &next_page);
    assert(next_page == 2 && start == 12U);

    /* Delete on page 1 with 1 item never underflows */
    next_page = 1;
    start = ui_media_delete_start_index(1, 12U, 1U, &next_page);
    assert(next_page == 1 && start == 0U);
}

static int s_listener_hits = 0;
static void on_lang_changed(void * ctx)
{
    int * p = (int *)ctx;
    (*p)++;
}

static void test_i18n(const char * zk_lang_dir)
{
    /* 1. Built-in 4-lang fallback (no external dir) */
    static const ui_i18n_entry_kv_t zh_kv[] = {{"hello", "你好"}, {"files_other", "%d 个文件"}};
    static const ui_i18n_entry_kv_t en_kv[] = {{"hello", "Hello"}, {"files_one", "%d file"}, {"files_other", "%d files"}};
    static const ui_i18n_entry_kv_t ru_kv[] = {{"hello", "Привет"}, {"files_one", "%d файл"}, {"files_few", "%d файла"}, {"files_many", "%d файлов"}};
    static const ui_i18n_entry_kv_t ar_kv[] = {{"hello", "مرحبا"}, {"files_zero", "0 ملف"}, {"files_two", "%d ملفان"}, {"files_other", "%d ملف"}};
    static const ui_i18n_builtin_pack_t builtins[] = {
        {0, "中文", "中文", UI_I18N_PLURAL_OTHER, zh_kv, 2},
        {1, "English", "English", UI_I18N_PLURAL_EN, en_kv, 3},
        {2, "Русский", "Русский", UI_I18N_PLURAL_SLAVIC, ru_kv, 4},
        {3, "العربية", "العربية", UI_I18N_PLURAL_ARABIC, ar_kv, 4},
    };
    static const ui_i18n_source_map_t smap[] = {{"你好", "hello"}};
    static const ui_i18n_catalog_t cat = {
        .source_lang_id = 0,
        .source_map = smap,
        .source_map_count = 1,
        .builtin_packs = builtins,
        .builtin_pack_count = 4,
    };

    assert(ui_i18n_init(&cat, "/nonexistent/path/xyz", NULL) == 0);
    assert(ui_i18n_pack_count() == 4);
    assert(ui_i18n_select_by_lang_id(3) == 3);
    assert(strcmp(ui_i18n_tr("你好"), "مرحبا") == 0);

    char fbuf[64];
    ui_i18n_format_count(fbuf, sizeof(fbuf), "files", 2, "%d items");
    assert(strcmp(fbuf, "2 ملفان") == 0);

    assert(ui_i18n_select_by_lang_id(2) == 2);
    ui_i18n_format_count(fbuf, sizeof(fbuf), "files", 21, "%d items");
    assert(strcmp(fbuf, "21 файл") == 0);
    ui_i18n_format_count(fbuf, sizeof(fbuf), "files", 23, "%d items");
    assert(strcmp(fbuf, "23 файла") == 0);
    ui_i18n_format_count(fbuf, sizeof(fbuf), "files", 11, "%d items");
    assert(strcmp(fbuf, "11 файлов") == 0);

    /* Listener notification */
    s_listener_hits = 0;
    assert(ui_i18n_add_listener(on_lang_changed, &s_listener_hits));
    ui_i18n_notify_listeners();
    assert(s_listener_hits == 1);

    /* 2. External .txt packs from real zk1756/lang directory */
    static const ui_i18n_catalog_t empty_cat = {.source_lang_id = 1};
    assert(ui_i18n_init(&empty_cat, zk_lang_dir, NULL) == 0);
    assert(ui_i18n_pack_count() == 3);
    assert(ui_i18n_select_by_lang_id(0) == 0);
    assert(strcmp(ui_i18n_text("confirm"), "确定") == 0);
    assert(ui_i18n_select_by_lang_id(1) == 1);
    assert(ui_i18n_is_source_lang() == true);
    assert(ui_i18n_select_by_lang_id(2) == 2);
    assert(strlen(ui_i18n_text("confirm")) > 0U);

    ui_i18n_deinit();
}

static void test_lvgl_kit(const char * rg_font_dir, const char * mock_dir)
{
    /* Headless dummy LVGL display */
    static uint8_t buf[320 * 240 * 4];
    lv_display_t * disp = lv_display_create(320, 240);
    lv_display_set_buffers(disp, buf, NULL, sizeof(buf), LV_DISPLAY_RENDER_MODE_DIRECT);

    /* Keypad + focus_mgr + popup_stack */
    static const ui_keypad_key_t keys[] = {
        {0, LV_KEY_UP, "UP"},
        {1, LV_KEY_ENTER, "OK"},
        {2, LV_KEY_DOWN, "DN"},
    };
    static const uint8_t ipc_slots[] = {0, 2, UI_KEYPAD_SLOT_NONE, UI_KEYPAD_SLOT_NONE, 1};
    static const ui_keypad_config_t km = {keys, 3, ipc_slots, 5};
    ui_keypad_set_config(&km);
    ui_keypad_init();

    lv_obj_t * scr = lv_screen_active();
    lv_obj_t * b1 = lv_button_create(scr);
    lv_obj_t * b2 = lv_button_create(scr);
    lv_obj_t * objs[2] = {b1, b2};
    assert(ui_focus_set_list(objs, 2, b1));
    assert(ui_focus_get_focused() == b1);
    assert(ui_focus_next());
    assert(ui_focus_get_focused() == b2);

    ui_popup_stack_t stack;
    ui_popup_stack_init(&stack, ui_keypad_get_indev());
    lv_obj_t * p1_root = lv_obj_create(lv_layer_top());
    lv_obj_set_hidden(p1_root, true);
    lv_group_t * p1_grp = lv_group_create();
    lv_obj_t * p1_btn = lv_button_create(p1_root);
    lv_group_add_obj(p1_grp, p1_btn);
    ui_popup_desc_t p1 = {p1_root, p1_grp, p1_btn};

    lv_obj_t * p2_root = lv_obj_create(lv_layer_top());
    lv_obj_set_hidden(p2_root, true);
    lv_group_t * p2_grp = lv_group_create();
    lv_obj_t * p2_btn = lv_button_create(p2_root);
    lv_group_add_obj(p2_grp, p2_btn);
    ui_popup_desc_t p2 = {p2_root, p2_grp, p2_btn};

    assert(ui_popup_stack_push(&stack, &p1));
    assert(ui_popup_stack_push(&stack, &p2));
    assert(ui_popup_stack_depth(&stack) == 2U);
    /* Remove bottom layer p1 while p2 stays on top, then pop p2 -> restores b2! */
    assert(ui_popup_stack_remove(&stack, &p1));
    assert(ui_popup_stack_depth(&stack) == 1U);
    assert(ui_popup_stack_pop(&stack));
    assert(ui_popup_stack_depth(&stack) == 0U);
    assert(ui_focus_get_focused() == b2);

    ui_popup_stack_deinit(&stack);
    lv_group_delete(p1_grp);
    lv_group_delete(p2_grp);

    /* Font loader multi-level fallback chain (Inter -> MiSans -> MiSansArabic) */
    lv_font_t * f_chain = NULL;
    lv_font_t * f_missing = NULL;
    ui_font_spec_t specs[] = {
        {&f_chain, "Inter-Regular.ttf", "MiSans-Regular.ttf", "MiSansArabic-Regular.ttf", 16},
        {&f_missing, "does-not-exist.ttf", NULL, NULL, 16},
    };
    ui_font_loader_init(rg_font_dir, specs, 2U);
    assert(f_chain != NULL && f_chain != LV_FONT_DEFAULT);
    assert(f_chain->fallback != NULL);
    assert(f_chain->fallback->fallback != NULL);
    assert(f_missing == LV_FONT_DEFAULT);
    ui_font_loader_deinit(specs, 2U);
    assert(f_chain == NULL && f_missing == NULL);

    /* Clock */
    ui_datetime_t dt = {0};
    assert(ui_clock_now(&dt));
    assert(dt.year >= 2020 && dt.month >= 1 && dt.month <= 12);

    /* Thumb loader single-scan index + TJPGD full RGB888 decode */
    char lv_mock[UI_THUMB_PATH_MAX];
    assert(ui_thumb_build_dir(mock_dir, "", lv_mock, sizeof(lv_mock)));
    ui_thumb_dir_index_t idx;
    assert(ui_thumb_dir_index_build(&idx, lv_mock));
    assert(idx.count >= 1U);
    char resolved[UI_THUMB_PATH_MAX];
    assert(ui_thumb_resolve_path(&idx, "mock_01.mp4", resolved, sizeof(resolved)));
    assert(strstr(resolved, "mock_01.jpg") != NULL);

    lv_obj_t * img = lv_image_create(scr);
    ui_thumb_image_t slot;
    memset(&slot, 0, sizeof(slot));
    assert(ui_thumb_load_to_image(img, &slot, resolved));
    assert(slot.pixels != NULL && slot.dsc.header.w > 0U && slot.dsc.header.h > 0U);
    ui_thumb_release(img, &slot);
    assert(slot.pixels == NULL);
    ui_thumb_dir_index_free(&idx);

    ui_keypad_deinit();
    lv_display_delete(disp);
}

int main(int argc, char * argv[])
{
    assert(argc >= 4);
    test_media_paging();
    lv_init();
    test_i18n(argv[1]);
    test_lvgl_kit(argv[2], argv[3]);
    lv_deinit();
    printf("ALL UI KIT TESTS PASSED (media_paging, i18n, font_loader, focus_mgr, popup_stack, clock_timer, thumb_loader).\n");
    return 0;
}
