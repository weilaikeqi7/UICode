#include "ui.h"
#include "business/app/ui_app.h"
#include "ui/core/language_catalog.h"
#include "english_literals.inc"
#include "business/playback/playback_page.h"
#include "business/menu/events/event_internal.h"
#include "business/menu/internal/user_settings_internal.h"
#include "business/menu/model/subpages.h"
#include "platform/font.h"
#include "ui/core/language_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

AppArgs app_args;
GlobalParameters global_parameters;
static unsigned checks;
static uint32_t input_key;
static lv_indev_state_t input_state;
static void read_key(lv_indev_t * indev, lv_indev_data_t * data)
{
    (void)indev;
    data->key = input_key;
    data->state = input_state;
}
static void press_key(lv_indev_t * indev, uint32_t key)
{
    input_key = key;
    input_state = LV_INDEV_STATE_PRESSED;
    lv_indev_read(indev);
    input_state = LV_INDEV_STATE_RELEASED;
    lv_indev_read(indev);
}
#define CHECK(x) do { checks++; if(!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); exit(1); } } while(0)

static lv_obj_t * find_text(lv_obj_t * root, const char * text)
{
    if(lv_obj_check_type(root, &lv_label_class) && strcmp(lv_label_get_text(root), text) == 0) return root;
    for(uint32_t i = 0; i < lv_obj_get_child_count(root); i++) {
        lv_obj_t * result = find_text(lv_obj_get_child(root, i), text);
        if(result) return result;
    }
    return NULL;
}

static void check_button(pb_button_t * button, const char * text)
{
    CHECK(button && strcmp(lv_label_get_text(button->label), text) == 0);
    lv_obj_update_layout(button->root);
    const lv_font_t * font = lv_obj_get_style_text_font(button->label, LV_PART_MAIN);
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    int width = size.x;
    if(width > lv_obj_get_width(button->root) - 2) fprintf(stderr, "WIDTH %s: %d > %d\n", text, width, (int)lv_obj_get_width(button->root) - 2);
    CHECK(width <= lv_obj_get_width(button->root) - 2);
}

int main(int argc, char ** argv)
{
    CHECK(argc == 4);
    lv_init();
    lv_display_create(1280, 1024);
    app_args.fonts_path = argv[2];
    app_args.lang_path = argv[1];
    app_args.language_index = argc > 3 ? atoi(argv[3]) : 0;
    ui_init();
    CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL)),
                 app_args.language_index == 0 ? "0 分钟" : app_args.language_index == 2 ? "0 мин" : "0 minutes") == 0);
    lv_group_t * standby_group = lv_group_create();
    lv_obj_remove_flag(ui_submenu_standby, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(standby_group, ui_standby_row_time);
    lv_group_focus_obj(ui_standby_row_time);
    lv_indev_t * keyboard = lv_indev_create();
    lv_indev_set_type(keyboard, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(keyboard, read_key);
    lv_indev_set_group(keyboard, standby_group);
    unsigned missing = 0;
    for(int language = 0; language < 3; language++) {
        CHECK(LanguageManager_Load(language) == 0);
        for(int i = 0; i < s_english_literal_count; i++) {
            const char * source = s_english_literals[i];
            if(strpbrk(source, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") == NULL ||
               (strlen(source) == 2 && source[1] >= '0' && source[1] <= '9') ||
               strcmp(source, "m") == 0 || strcmp(source, "Y") == 0) continue;
            const char * key = LanguageCatalog_ResolveKey(source);
            const char * value = LanguageManager_TextOr(key, NULL);
            if(strcmp(value, key) == 0) fprintf(stderr, "COVERAGE missing: %s => %s language %d\n", source, key, language);
            if(strcmp(value, key) == 0 && language != 1) missing++;
        }
    }
    CHECK(missing == 0);
    printf("audited %d authored logical sources\n", s_english_literal_count);
    playback_page_destroy();
    for(int fresh = 0; fresh < 3; fresh++) {
        CHECK(LanguageManager_Load(fresh) == 0);
        LanguageManager_Relocalize();
        playback_page_init();
        const int cycle[] = {fresh, 0, 1, 2, 0, 2, 1, 0};
        pb_state()->paging.total_files = 37;
        pb_state()->paging.page = 2;
        pb_state()->paging.page_count = 4;
        pb_state()->mode = PB_MODE_DELETE;
        playback_page_update_storage(37);
        playback_page_update_pager();
        playback_page_refresh_mode_buttons();
        pb_spin_set_text(playback_page_spin(PB_FIELD_YEAR), "2099");
        for(unsigned n = 0; n < sizeof(cycle)/sizeof(cycle[0]); n++) {
            int lang = cycle[n];
            CHECK(LanguageManager_Load(lang) == 0);
            if(n != 0) LanguageManager_Relocalize();
            if(n > 0) {
                CHECK(UI_STATE_STANDBY_MINUTES == 5);
                CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL)), lang == 0 ? "5 分钟" : lang == 2 ? "5 мин" : "5 minutes") == 0);
            }
            for(int on = 0; on < 2; on++) {
                ui_rowswitch_set_checked(ui_standby_row_switch, on);
                lv_obj_t * switch_label = ui_comp_get_child(ui_standby_row_switch, UI_COMP_ROWSWITCH_CONTPILL_SWITCHLABEL);
                CHECK(switch_label != NULL);
                CHECK(strcmp(lv_label_get_text(switch_label), lang == 1 ? (on ? "ON" : "OFF") : lang == 0 ? (on ? "开" : "关") : (on ? "Вкл" : "Выкл")) == 0);
                lv_point_t size;
                lv_text_get_size(&size, lv_label_get_text(switch_label), lv_obj_get_style_text_font(switch_label, LV_PART_MAIN), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
                CHECK(size.x <= 68);
                lv_obj_update_layout(switch_label);
                lv_area_t label_box, pill_box;
                lv_obj_get_coords(switch_label, &label_box);
                lv_obj_get_coords(lv_obj_get_parent(switch_label), &pill_box);
                if(label_box.x2 > pill_box.x2) fprintf(stderr,"switch overflow lang=%d on=%d right=%d pill=%d\n",lang,on,(int)label_box.x2,(int)pill_box.x2);
                CHECK(label_box.x2 <= pill_box.x2);
            }
            lv_obj_t * standby_label = ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL);
            UI_STATE_USER_COMMON.standbyTimeout = 300;
            ui_apply_user_common_config();
            CHECK(UI_STATE_STANDBY_MINUTES == 5);
            CHECK(strcmp(lv_label_get_text(standby_label), lang == 0 ? "5 分钟" : lang == 2 ? "5 мин" : "5 minutes") == 0);
            lv_obj_add_state(ui_standby_row_time, LV_STATE_USER_1);
            press_key(keyboard, LV_KEY_UP);
            CHECK(UI_STATE_STANDBY_MINUTES == 10);
            CHECK(strcmp(lv_label_get_text(standby_label), lang == 0 ? "10 分钟" : lang == 2 ? "10 мин" : "10 minutes") == 0);
            press_key(keyboard, LV_KEY_DOWN);
            CHECK(UI_STATE_STANDBY_MINUTES == 5);
            CHECK(strcmp(lv_label_get_text(standby_label), lang == 0 ? "5 分钟" : lang == 2 ? "5 мин" : "5 minutes") == 0);
            menu_sub_relocalize();
            CHECK(UI_STATE_STANDBY_MINUTES == 5);
            CHECK(strcmp(lv_label_get_text(standby_label), lang == 0 ? "5 分钟" : lang == 2 ? "5 мин" : "5 minutes") == 0);
            ui_app_set_title(ui_menu_settings_title, "Language");
            CHECK(strcmp(lv_label_get_text(ui_menu_settings_title), LanguageManager_Text("languageMenu")) == 0);
            lv_obj_t * dialog = ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGTEXT_LABEL);
            CHECK(strcmp(lv_label_get_text(dialog), lang == 1 ? "Is the device powered off?" : LanguageManager_Text("powerOffQuestion")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_bad_pixel_repair_row, UI_COMP_ROWITEM_LABEL)), lang == 1 ? "Bad Pixel Repair" : LanguageManager_Text("Bad Pixel Repair")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_hot_pixel_repair_row, UI_COMP_ROWITEM_LABEL)), lang == 1 ? "Hot Pixel Repair" : LanguageManager_Text("Hot Pixel Repair")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_number_input_ok, UI_COMP_ROWITEM_LABEL)), lang == 1 ? "Save" : LanguageManager_Text("save")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_comp_get_child(ui_number_input_cancel, UI_COMP_ROWITEM_LABEL)), lang == 1 ? "Cancel" : LanguageManager_Text("cancel")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_self_check_title), lang == 1 ? "Information" : LanguageManager_Text("information")) == 0);
            CHECK(strcmp(lv_label_get_text(ui_self_check_item_labels[0]), lang == 1 ? "Self-check in progress" : LanguageManager_Text("tipSelfTesting")) == 0);
            lv_obj_t * dialogs[] = { ui_dialog_save_reticle, ui_dialog_save_changes, ui_dialog_power_off,
                                     ui_dialog_compass_calib, ui_dialog_pixel_clear, ui_dialog_format_sd };
            for(unsigned d = 0; d < sizeof(dialogs)/sizeof(dialogs[0]); d++) {
                lv_obj_remove_flag(dialogs[d], LV_OBJ_FLAG_HIDDEN);
                lv_obj_update_layout(dialogs[d]);
                lv_obj_t * label = ui_comp_get_child(dialogs[d], UI_COMP_DIALOGEG_DIALOGTEXT_LABEL);
                if(lv_obj_get_width(label) > lv_obj_get_content_width(lv_obj_get_parent(label)))
                    fprintf(stderr, "DIALOG overflow lang=%d index=%u %d > %d\n", lang, d, (int)lv_obj_get_width(label), (int)lv_obj_get_content_width(lv_obj_get_parent(label)));
                CHECK(lv_obj_get_width(label) <= lv_obj_get_content_width(lv_obj_get_parent(label)));
                lv_obj_add_flag(dialogs[d], LV_OBJ_FLAG_HIDDEN);
            }
            check_button(playback_page_button(PB_SLOT_SEARCH), lang == 1 ? "Search" : LanguageManager_Text("Search"));
            check_button(playback_page_button(PB_SLOT_MODE_PLAY), lang == 1 ? "Preview Mode" : LanguageManager_Text("Preview Mode"));
            check_button(playback_page_button(PB_SLOT_MODE_DELETE), lang == 1 ? "Delete Mode" : LanguageManager_Text("Delete Mode"));
            check_button(playback_page_btn_prev(), lang == 1 ? "Previous" : LanguageManager_Text("Previous"));
            char storage[128];
            snprintf(storage, sizeof(storage), "37 %s", lang == 1 ? "Storage Files" : LanguageManager_Text("Storage Files"));
            if(!find_text(playback_page_root(), storage)) fprintf(stderr, "storage missing fresh=%d n=%u lang=%d expected=%s\n", fresh, n, lang, storage);
            CHECK(find_text(playback_page_root(), storage));
            CHECK(find_text(playback_page_root(), lang == 1 ? "Name" : LanguageManager_Text("File Name")));
            CHECK(strcmp(lv_label_get_text(playback_page_indicator()->label), "2/4") == 0);
            CHECK(strcmp(lv_label_get_text(playback_page_spin(PB_FIELD_YEAR)->value), "2099") == 0);
            CHECK(pb_state()->mode == PB_MODE_DELETE);
            CHECK(playback_page_button(PB_SLOT_MODE_DELETE)->highlighted);
        }
        playback_page_destroy();

    }
    printf("%u real LVGL localization checks passed\n", checks);
    return 0;
}
