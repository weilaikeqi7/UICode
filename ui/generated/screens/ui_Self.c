#include "ui.h"
#include "ui/business/app/ui_app.h"
#include <stdio.h>

lv_obj_t * ui_self_check_page = NULL;
lv_obj_t * ui_self_check_panel = NULL;
lv_obj_t * ui_self_check_title = NULL;
lv_obj_t * ui_self_check_items = NULL;
lv_obj_t * ui_self_check_item_rows[SELF_ITEM_NUM];
lv_obj_t * ui_self_check_item_labels[SELF_ITEM_NUM];
lv_obj_t * ui_self_check_confirm_label = NULL;

static char * selfImgItem[] = {"selfItem1.png",
                               "selfItem2.png",
                               "selfItem3.png",
                               "selfItem4.png",
                               "selfItem5.png",
                               "selfItem6.png",
                               "selfItem7.png"};

static char * selfItem[] = {
    "Visible Light", "Infrared", "Memory Card", "WIFI", "Range Finder", "Electronic Compass", "Satellite Positioning"};

char * self_info[] = {"Self-check in progress", "Normal", "Abnormal"};

void ui_self_check_page_screen_init(void)
{
    ui_self_check_page = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(ui_self_check_page, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_self_check_page, LV_OPA_0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_self_check_panel = ui_panel_create(ui_self_check_page);
    lv_obj_set_align(ui_self_check_panel, LV_ALIGN_CENTER);
    lv_obj_set_width(ui_self_check_panel, 650);
    lv_obj_set_height(ui_self_check_panel, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(ui_self_check_panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_self_check_panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(ui_self_check_panel, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_self_check_panel, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_self_check_panel, lv_color_hex(0x2E2D2F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_self_check_panel, LV_OPA_60, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_self_check_panel, lv_color_hex(0x37F6FA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_self_check_panel, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_self_check_panel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_self_check_panel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_self_check_title = lv_label_create(ui_self_check_panel);
    lv_obj_set_width(ui_self_check_title, lv_pct(100));
    lv_obj_set_height(ui_self_check_title, 40);
    lv_obj_set_style_text_color(ui_self_check_title, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_self_check_title, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_self_check_title, ui_font_WebnarMedium15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_self_check_title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_self_check_title, 7, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_self_check_title, "Information");

    ui_self_check_items = ui_panel_create(ui_self_check_panel);
    lv_obj_set_width(ui_self_check_items, lv_pct(100));
    lv_obj_set_flex_flow(ui_self_check_items, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_self_check_items, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(ui_self_check_items, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_self_check_items, 24, LV_PART_MAIN | LV_STATE_DEFAULT);

    for(int i = 0; i < SELF_ITEM_NUM; i++) {
        ui_self_check_item_rows[i] = ui_panel_create(ui_self_check_items);
        lv_obj_set_width(ui_self_check_item_rows[i], lv_pct(100));
        lv_obj_set_height(ui_self_check_item_rows[i], 20);

        char buf[256] = {0};
        int path_len = snprintf(buf, sizeof(buf), "%s%s", IMAGES_PATH, selfImgItem[i]);
        lv_obj_t * ui_self_image = lv_image_create(ui_self_check_item_rows[i]);
        if(path_len < 0 || (size_t)path_len >= sizeof(buf)) {
            LV_LOG_ERROR("[SELF][INIT] image path is too long index:%d", i);
        } else {
            lv_image_set_src(ui_self_image, buf);
        }
        lv_obj_set_width(ui_self_image, LV_SIZE_CONTENT); /// 1
        lv_obj_set_height(ui_self_image, LV_SIZE_CONTENT); /// 1
        lv_obj_set_align(ui_self_image, LV_ALIGN_LEFT_MID);

        lv_obj_t * ui_self_label = lv_label_create(ui_self_check_item_rows[i]);
        lv_obj_set_width(ui_self_label, LV_SIZE_CONTENT); /// 1
        lv_obj_set_height(ui_self_label, lv_pct(100));
        lv_obj_set_align(ui_self_label, LV_ALIGN_LEFT_MID);
        lv_obj_set_x(ui_self_label, 28);
        lv_obj_set_style_text_color(ui_self_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(ui_self_label, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(ui_self_label, ui_font_WebnarMedium15, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_self_label, selfItem[i]);

        ui_self_check_item_labels[i] = lv_label_create(ui_self_check_item_rows[i]);
        lv_obj_set_width(ui_self_check_item_labels[i], LV_SIZE_CONTENT); /// 1
        lv_obj_set_height(ui_self_check_item_labels[i], lv_pct(100));
        lv_obj_set_align(ui_self_check_item_labels[i], LV_ALIGN_RIGHT_MID);
        lv_obj_set_style_text_color(ui_self_check_item_labels[i], lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(ui_self_check_item_labels[i], LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(ui_self_check_item_labels[i], ui_font_WebnarMedium15, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_self_check_item_labels[i], self_info[0]);
    }

    ui_self_check_confirm_label = lv_label_create(ui_self_check_panel);
    lv_obj_set_width(ui_self_check_confirm_label, lv_pct(100));
    lv_obj_set_height(ui_self_check_confirm_label, 40);
    lv_obj_set_style_text_color(ui_self_check_confirm_label, lv_color_hex(0x37F6FA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_self_check_confirm_label, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_self_check_confirm_label, ui_font_WebnarMedium15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_self_check_confirm_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_self_check_confirm_label, 7, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_self_check_confirm_label, "Confirm");
    lv_obj_set_hidden(ui_self_check_confirm_label, true);
    /* 焦点组与弹窗描述符由 ui_app_link_popups() 统一装配（见 business/app/ui_app.c）。 */
}

void ui_self_check_page_screen_destroy(void)
{
    /* 焦点组由 ui_destroy() 统一释放（原生成代码在此处理 g_popup_self.group）。 */
    if(ui_self_check_page) {
        lv_obj_del(ui_self_check_page);
    }
    ui_self_check_page = NULL;
    ui_self_check_panel = NULL;
    ui_self_check_title = NULL;
    ui_self_check_items = NULL;
    for(int i = 0; i < SELF_ITEM_NUM; i++) {
        ui_self_check_item_rows[i] = NULL;
        ui_self_check_item_labels[i] = NULL;
    }
    ui_self_check_confirm_label = NULL;
}
