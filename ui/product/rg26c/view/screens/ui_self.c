//
// Created by Administrator on 2025/8/12.
//

#include <stdio.h>
#include "ui.h"

lv_obj_t* ui_self_root = NULL;
lv_obj_t* ui_self = NULL;
lv_obj_t* ui_panel = NULL;
lv_obj_t* ui_panel_title = NULL;
lv_obj_t* ui_title = NULL;
lv_obj_t* ui_panelItemAll;
lv_obj_t* ui_panelItem[7];
lv_obj_t* ui_panelItemI1[7];
lv_obj_t* ui_panelItemL1[7];
lv_obj_t* ui_panelItemL2[7];
lv_obj_t* ui_panel_button = NULL;
lv_obj_t* ui_button = NULL;
lv_obj_t* ui_DialogBox = NULL;
lv_obj_t* ui_DBL1 = NULL;
lv_obj_t* ui_DBL2 = NULL;
lv_obj_t* ui_DBL3 = NULL;

static char* self_info[] = {"正在自检", "正常", "异常"};

static void
self_timer_cb(lv_timer_t* timer) {
    static int count = 0;
    for (int i = 0; i < 7; i++) {
        lv_label_set_text(ui_panelItemL2[i], _(self_info[count]));
    }
    count++;
    if (count == 3) {
        count = 0;
    }
}

static char* selfImgItem[] = {"selfItem1.png", "selfItem2.png", "selfItem3.png", "selfItem4.png",
                              "selfItem5.png", "selfItem6.png", "selfItem7.png"};
static char* selfItem[] = {"可见光", "红外", "存储卡", "WIFI", "测距机", "电子罗盘", "卫星定位"};

void
ui_self_screen_init(void) {
    ui_self_root = lv_obj_create(NULL);
    lv_obj_set_scrollable(ui_self_root, false);
    ui_object_set_themeable_style_property(ui_self_root, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_self_root, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);

    ui_self = lv_obj_create(ui_self_root);
    lv_obj_set_scrollable(ui_self, false); /// Flags
    ui_object_set_themeable_style_property(ui_self, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_self, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_width(ui_self, (int)args.set_w_res);
    if (args.res_is_same != 1) {
        lv_obj_set_height(ui_self, (int)args.set_h_res - 48);
    }
    else {
        lv_obj_set_height(ui_self, (int)args.set_h_res);
    }
    lv_obj_set_align(ui_self, LV_ALIGN_TOP_MID);
    lv_obj_set_style_border_width(ui_self, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_self, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_self, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_self, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_panel = lv_obj_create(ui_self);
    lv_obj_set_align(ui_panel, LV_ALIGN_CENTER);
    lv_obj_set_width(ui_panel, 650);
    lv_obj_set_height(ui_panel, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(ui_panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_panel, false); /// Flags
    lv_obj_set_style_radius(ui_panel, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_panel, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_panel, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_panel, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_panel, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_panel, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_panel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_panel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_panel, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_panel_title = lv_obj_create(ui_panel);
    lv_obj_set_width(ui_panel_title, lv_pct(100));
    lv_obj_set_height(ui_panel_title, 40);
    lv_obj_set_scrollable(ui_panel_title, false); /// Flags
    lv_obj_set_style_radius(ui_panel_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_panel_title, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_panel_title, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    lv_obj_set_style_border_width(ui_panel_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_panel_title, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);

    ui_title = lv_label_create(ui_panel_title);
    lv_obj_set_width(ui_title, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_title, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_title, LV_ALIGN_CENTER);
    lv_label_set_text(ui_title, _("信息"));
    ui_object_set_themeable_style_property(ui_title, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_title, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_title, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_panelItemAll = lv_obj_create(ui_panel);
    lv_obj_set_width(ui_panelItemAll, lv_pct(100));
    lv_obj_set_height(ui_panelItemAll, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(ui_panelItemAll, false); /// Flags
    lv_obj_set_flex_flow(ui_panelItemAll, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_panelItemAll, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(ui_panelItemAll, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_panelItemAll, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_panelItemAll, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);

    lv_obj_set_style_border_width(ui_panelItemAll, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_panelItemAll, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_panelItemAll, 24, LV_PART_MAIN | LV_STATE_DEFAULT);

    for (uint8_t i = 0; i < 7; i++) {
        ui_panelItem[i] = lv_obj_create(ui_panelItemAll);
        lv_obj_set_scrollable(ui_panelItem[i], false);
        lv_obj_set_width(ui_panelItem[i], lv_pct(100)); /// 1
        lv_obj_set_height(ui_panelItem[i], 20);
        lv_obj_set_style_border_width(ui_panelItem[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        ui_object_set_themeable_style_property(ui_panelItem[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                               _ui_theme_color_Trans);
        ui_object_set_themeable_style_property(ui_panelItem[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                               _ui_theme_alpha_Trans);
        lv_obj_set_style_pad_all(ui_panelItem[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);

        char buf[256] = {0};
        sprintf(buf, "%s%s", IMAGES_PATH, selfImgItem[i]);
        ui_panelItemI1[i] = lv_image_create(ui_panelItem[i]);
        lv_image_set_src(ui_panelItemI1[i], buf);
        lv_obj_set_width(ui_panelItemI1[i], LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_panelItemI1[i], LV_SIZE_CONTENT); /// 1
        lv_obj_set_align(ui_panelItemI1[i], LV_ALIGN_LEFT_MID);

        ui_panelItemL1[i] = lv_label_create(ui_panelItem[i]);
        lv_obj_set_width(ui_panelItemL1[i], LV_SIZE_CONTENT); /// 1
        lv_obj_set_height(ui_panelItemL1[i], 20);
        lv_obj_set_align(ui_panelItemL1[i], LV_ALIGN_LEFT_MID);
        lv_obj_set_x(ui_panelItemL1[i], 28);
        ui_object_set_themeable_style_property(ui_panelItemL1[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                               _ui_theme_color_text1);
        ui_object_set_themeable_style_property(ui_panelItemL1[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                               _ui_theme_alpha_text1);
        lv_obj_set_style_text_font(ui_panelItemL1[i], ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_panelItemL1[i], _(selfItem[i]));

        ui_panelItemL2[i] = lv_label_create(ui_panelItem[i]);
        lv_obj_set_width(ui_panelItemL2[i], LV_SIZE_CONTENT); /// 1
        lv_obj_set_height(ui_panelItemL2[i], 20);
        lv_obj_set_align(ui_panelItemL2[i], LV_ALIGN_RIGHT_MID);
        ui_object_set_themeable_style_property(ui_panelItemL2[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                               _ui_theme_color_text1);
        ui_object_set_themeable_style_property(ui_panelItemL2[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                               _ui_theme_alpha_text1);
        lv_obj_set_style_text_font(ui_panelItemL2[i], ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_panelItemL2[i], _("正在自检"));
    }

    ui_panel_button = lv_obj_create(ui_panel);
    lv_obj_set_width(ui_panel_button, lv_pct(100));
    lv_obj_set_height(ui_panel_button, 40);
    lv_obj_set_scrollable(ui_panel_button, false); /// Flags
    lv_obj_set_hidden(ui_panel_button, true);
    lv_obj_set_style_radius(ui_panel_button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_panel_button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_panel_button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_style_border_width(ui_panel_button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_panel_button, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);

    ui_button = lv_label_create(ui_panel_button);
    lv_obj_set_width(ui_button, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_button, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_button, LV_ALIGN_CENTER);
    lv_label_set_text(ui_button, _("确定"));
    ui_object_set_themeable_style_property(ui_button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_button, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DialogBox = lv_obj_create(lv_layer_top());
    lv_obj_set_width(ui_DialogBox, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_DialogBox, LV_SIZE_CONTENT); /// 1
    lv_obj_center(ui_DialogBox);
    lv_obj_set_flex_flow(ui_DialogBox, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_DialogBox, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_DialogBox, true);
    lv_obj_set_scrollable(ui_DialogBox, false); /// Flags
    lv_obj_set_style_radius(ui_DialogBox, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_DialogBox, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_DialogBox, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_DialogBox, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_DialogBox, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_DialogBox, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_DialogBox, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_DialogBox, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_DialogBox, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DBL1 = lv_label_create(ui_DialogBox);
    lv_obj_set_width(ui_DBL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_DBL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_DBL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_DBL1, "");
    ui_object_set_themeable_style_property(ui_DBL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_DBL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_DBL1, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_DBL1, 55, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_DBL1, 55, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_DBL1, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_DBL1, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DBL2 = lv_label_create(ui_DialogBox);
    lv_obj_set_width(ui_DBL2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_DBL2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_style_text_align(ui_DBL2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_DBL2, _("确定"));
    lv_obj_set_style_radius(ui_DBL2, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_DBL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    lv_obj_set_style_text_font(ui_DBL2, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_DBL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_DBL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_DBL2, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_DBL2, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DBL3 = lv_label_create(ui_DialogBox);
    lv_obj_set_width(ui_DBL3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_DBL3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_style_text_align(ui_DBL3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_DBL3, _("取消"));
    lv_obj_set_style_radius(ui_DBL3, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_DBL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    lv_obj_set_style_text_font(ui_DBL3, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_DBL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_DBL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_DBL3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_DBL3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    //lv_timer_create(self_timer_cb, 1000, NULL);
}

void
ui_self_screen_relocalize(void) {
    // label widgets on screen
    if ((ui_title) && lv_obj_is_valid(ui_title)) {
        if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
            lv_obj_set_style_text_font(ui_title, ui_font_MiSansArabicMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        else
            lv_obj_set_style_text_font(ui_title, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_title, _("信息"));
    }
    for (int i = 0 ; i < 7; i++) {
        if (ui_panelItemL1[i] && lv_obj_is_valid(ui_panelItemL1[i])) {
            if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
                lv_obj_set_style_text_font(ui_panelItemL1[i], ui_font_MiSansArabicMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
            else
                lv_obj_set_style_text_font(ui_panelItemL1[i], ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(ui_panelItemL1[i], _(selfItem[i]));
        }

        if (ui_panelItemL2[i] && lv_obj_is_valid(ui_panelItemL2[i])) {
            if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
                lv_obj_set_style_text_font(ui_panelItemL2[i], ui_font_MiSansArabicMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
            else
                lv_obj_set_style_text_font(ui_panelItemL2[i], ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(ui_panelItemL2[i], _("正在自检"));
        }

    }

    if ((ui_button) && lv_obj_is_valid(ui_button)) {
        if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
            lv_obj_set_style_text_font(ui_button, ui_font_MiSansArabicMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        else
            lv_obj_set_style_text_font(ui_button, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_button, _("确定"));
    }

    if ((ui_DBL1) && lv_obj_is_valid(ui_DBL1)) {
        if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
            lv_obj_set_style_text_font(ui_DBL1, ui_font_MiSansArabicRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        else
            lv_obj_set_style_text_font(ui_DBL1, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    if ((ui_DBL2) && lv_obj_is_valid(ui_DBL2)) {
        if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
            lv_obj_set_style_text_font(ui_DBL2, ui_font_MiSansArabicRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        else
            lv_obj_set_style_text_font(ui_DBL2, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_DBL2, _("确定"));
    }

    if ((ui_DBL3) && lv_obj_is_valid(ui_DBL3)) {
        if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0)
            lv_obj_set_style_text_font(ui_DBL3, ui_font_MiSansArabicRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        else
            lv_obj_set_style_text_font(ui_DBL3, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_DBL3, _("取消"));
    }
}