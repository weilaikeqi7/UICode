#include <math.h>
#include <time.h>

#include "ui_MenuContent.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui.h"
#include "ui/ipc/protocol/notification_types.h"
#include "ui_playlist.h"

#include "initial_internal.h"

/* 菜单图标说明标签（ui_IconExplanation）在 1024x768 设计稿里的中心 y。
 * 两种画布接法都用这个绝对位置，不随主界面高度变化。 */
#define UI_ICON_EXPLAIN_CENTER_Y 204

lv_timer_t* time_timer;

// build funtions

void
ui_Initial_interface_screen_init(void) {
    ui_Initial_interface_root = lv_obj_create(NULL);
    lv_obj_set_scrollable(ui_Initial_interface_root, false); /// Flags
    ui_object_set_themeable_style_property(ui_Initial_interface_root, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_Initial_interface_root, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);

    ui_Initial_interface = lv_obj_create(ui_Initial_interface_root);
    lv_obj_set_scrollable(ui_Initial_interface, false); /// Flags
    ui_object_set_themeable_style_property(ui_Initial_interface, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_Initial_interface, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_width(ui_Initial_interface, (int)args.set_w_res);
    if (args.res_is_same != 1) {
        lv_obj_set_height(ui_Initial_interface, (int)args.set_h_res - 48);
    }
    else {
        lv_obj_set_height(ui_Initial_interface, (int)args.set_h_res);
    }
    lv_obj_set_align(ui_Initial_interface, LV_ALIGN_TOP_MID);
    lv_obj_set_style_border_width(ui_Initial_interface, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Initial_interface, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Initial_interface, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Initial_interface, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Time = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Time, 241);
    lv_obj_set_height(ui_Time, 40);
    lv_obj_set_align(ui_Time, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Time, 10);
    lv_obj_set_y(ui_Time, 10);
    lv_obj_set_scrollable(ui_Time, false); /// Flags
    lv_obj_set_style_radius(ui_Time, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Time, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Time, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Time, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Time, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Time, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_TL1 = lv_label_create(ui_Time);
    lv_obj_set_width(ui_TL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_TL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_TL1, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_TL1, "2025-06-30  12:45:32");
    ui_object_set_themeable_style_property(ui_TL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_TL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_TL1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_TL1, ui_font_InterRegularttf20, LV_PART_MAIN | LV_STATE_DEFAULT);

    time_timer = lv_timer_create(update_time, 1000, ui_TL1);
    lv_timer_ready(time_timer);

    ui_MI = lv_image_create(ui_Initial_interface);
    lv_image_set_src(ui_MI, IMAGES_PATH "mode1.png");
    lv_obj_set_width(ui_MI, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_MI, LV_SIZE_CONTENT);         /// 1
    lv_obj_align_to(ui_MI, ui_Time, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_set_scrollable(ui_MI, false); /// Flags
    // lv_obj_set_hidden(ui_MI, true);

    ui_Dir = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Dir, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Dir, 40);
    lv_obj_set_align(ui_Dir, LV_ALIGN_TOP_MID);
    lv_obj_set_y(ui_Dir, 10);
    lv_obj_set_flex_flow(ui_Dir, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Dir, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollbar_mode(ui_Dir, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_radius(ui_Dir, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Dir, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Dir, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Dir, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Dir, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Dir, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Dir, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Dir, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Dir, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    static lv_style_t separator_style;
    lv_style_init(&separator_style);
    lv_style_set_text_color(&separator_style, lv_color_hex(0xffffff));
    lv_style_set_text_font(&separator_style, ui_font_InterMediumttf24);

    lv_obj_t* separator = lv_label_create(ui_Dir);
    lv_label_set_text(separator, " · ");
    lv_obj_add_style(separator, &separator_style, LV_PART_MAIN | LV_STATE_DEFAULT);

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        direction_labels[i] = lv_label_create(ui_Dir);
        lv_obj_set_style_text_font(direction_labels[i], ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);
        ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT,
                                               LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
        ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                               _ui_theme_alpha_text1);
        if (i < DISPLAY_COUNT) {
            lv_obj_t* separator_m = lv_label_create(ui_Dir);
            lv_label_set_text(separator_m, " · ");
            lv_obj_add_style(separator_m, &separator_style, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }

    ui_Azimuth = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Azimuth, 100);
    lv_obj_set_height(ui_Azimuth, 32);
    lv_obj_align_to(ui_Azimuth, ui_Dir, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_set_scrollable(ui_Azimuth, false); /// Flags
    lv_obj_set_style_radius(ui_Azimuth, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Azimuth, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Azimuth, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Azimuth, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Azimuth, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Azimuth, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Azimuth, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_AL1 = lv_label_create(ui_Azimuth);
    lv_obj_set_width(ui_AL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_AL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_AL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_AL1, "Y 0°");
    ui_object_set_themeable_style_property(ui_AL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_AL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_AL1, ui_font_InterMediumttf18, LV_PART_MAIN | LV_STATE_DEFAULT);

    update_compass_display(current_angle);

    ui_State = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_State, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_State, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_State, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_State, -10);
    lv_obj_set_y(ui_State, 10);
    lv_obj_set_flex_flow(ui_State, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_State, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_State, false); /// Flags
    lv_obj_set_style_radius(ui_State, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_State, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_State, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_State, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_State, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_State, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_State, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_State, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_State, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SI1 = lv_image_create(ui_State);
    lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-1.png");
    lv_obj_set_width(ui_SI1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_SI1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_SI1, false); /// Flags

    ui_SP1 = lv_obj_create(ui_State);
    lv_obj_set_width(ui_SP1, 1);
    lv_obj_set_height(ui_SP1, 30);
    lv_obj_set_scrollable(ui_SP1, false); /// Flags
    ui_object_set_themeable_style_property(ui_SP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_SP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);

    ui_SL1 = lv_label_create(ui_State);
    lv_obj_set_width(ui_SL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SL1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_SL1, "X1");
    ui_object_set_themeable_style_property(ui_SL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SL1, ui_font_InterRegularttf20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_SL1, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_SL1, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_SL1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_SL1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SP2 = lv_obj_create(ui_State);
    lv_obj_set_width(ui_SP2, 1);
    lv_obj_set_height(ui_SP2, 30);
    lv_obj_set_scrollable(ui_SP2, false); /// Flags
    ui_object_set_themeable_style_property(ui_SP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_SP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);

    ui_SI2 = lv_image_create(ui_State);
    lv_image_set_src(ui_SI2, IMAGES_PATH "gps.png");
    lv_obj_set_width(ui_SI2, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_SI2, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_SI2, false); /// Flags

    ui_SL2 = lv_label_create(ui_State);
    lv_obj_set_width(ui_SL2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SL2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text_fmt(ui_SL2, "%d", 0);
    ui_object_set_themeable_style_property(ui_SL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SL2, ui_font_InterRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_SL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_SL2, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_SL2, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_SL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SP3 = lv_obj_create(ui_State);
    lv_obj_set_width(ui_SP3, 1);
    lv_obj_set_height(ui_SP3, 30);
    lv_obj_set_scrollable(ui_SP3, false); /// Flags
    ui_object_set_themeable_style_property(ui_SP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_SP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);

    ui_SI3 = lv_image_create(ui_State);
    lv_image_set_src(ui_SI3, IMAGES_PATH "sd-1.png");
    lv_obj_set_width(ui_SI3, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_SI3, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_SI3, false); /// Flags

    ui_SL3 = lv_label_create(ui_State);
    lv_obj_set_width(ui_SL3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SL3, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_SL3, " ");
    ui_object_set_themeable_style_property(ui_SL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SL3, ui_font_InterRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_SL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_SL3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_SL3, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_SL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SI4 = lv_image_create(ui_State);
    lv_image_set_src(ui_SI4, IMAGES_PATH "bty-10.png");
    lv_obj_set_width(ui_SI4, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_SI4, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_SI4, false); /// Flags

    ui_Bty1 = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Bty1, 80);  /// 1
    lv_obj_set_height(ui_Bty1, 28); /// 1
    lv_obj_set_align(ui_Bty1, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_Bty1, -10);
    lv_obj_set_y(ui_Bty1, 60);
    lv_obj_set_flex_flow(ui_Bty1, LV_FLEX_FLOW_ROW);
    lv_obj_set_hidden(ui_Bty1, true);
    lv_obj_set_flex_align(ui_Bty1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(ui_Bty1, false); /// Flags
    lv_obj_set_style_radius(ui_Bty1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Bty1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Bty1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Bty1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Bty1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Bty1, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Bty1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Bty1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Bty1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_B1I1 = lv_image_create(ui_Bty1);
    lv_image_set_src(ui_B1I1, IMAGES_PATH "bty1.png");
    lv_obj_set_width(ui_B1I1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_B1I1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_B1I1, false); /// Flags

    ui_B1I2 = lv_image_create(ui_Bty1);
    lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-10.png");
    lv_obj_set_width(ui_B1I2, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_B1I2, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_B1I2, false); /// Flags

    ui_Bty2 = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Bty2, 80);  /// 1
    lv_obj_set_height(ui_Bty2, 28); /// 1
    lv_obj_set_align(ui_Bty2, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_Bty2, -10);
    lv_obj_set_y(ui_Bty2, 100);
    lv_obj_set_flex_flow(ui_Bty2, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Bty2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(ui_Bty2, false); /// Flags
    lv_obj_set_hidden(ui_Bty2, true);
    lv_obj_set_style_radius(ui_Bty2, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Bty2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Bty2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Bty2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Bty2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Bty2, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Bty2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Bty2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Bty2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_B2I1 = lv_image_create(ui_Bty2);
    lv_image_set_src(ui_B2I1, IMAGES_PATH "bty2.png");
    lv_obj_set_width(ui_B2I1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_B2I1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_B2I1, false); /// Flags

    ui_B2I2 = lv_image_create(ui_Bty2);
    lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-10.png");
    lv_obj_set_width(ui_B2I2, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_B2I2, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_B2I2, false); /// Flags

    ui_Record = lv_obj_create(lv_layer_top());
    lv_obj_set_width(ui_Record, 114);
    lv_obj_set_height(ui_Record, 30);
    lv_obj_set_align(ui_Record, LV_ALIGN_TOP_LEFT);
    if (args.res_is_same != 1) {
        lv_obj_set_x(ui_Record, 170);
        lv_obj_set_y(ui_Record, 71);
    }
    else {
        lv_obj_set_x(ui_Record, 10);
        lv_obj_set_y(ui_Record, 71);
    }
    lv_obj_set_flex_flow(ui_Record, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Record, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_Record, true);        /// Flags
    lv_obj_set_scrollable(ui_Record, false); /// Flags
    lv_obj_set_style_bg_opa(ui_Record, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Record, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Record, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Record, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Record, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_RI1 = lv_image_create(ui_Record);
    lv_image_set_src(ui_RI1, IMAGES_PATH "record-2.png");
    lv_obj_set_width(ui_RI1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_RI1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_RI1, false); /// Flags

    ui_RL1 = lv_label_create(ui_Record);
    lv_obj_set_width(ui_RL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_RL1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_RL1, "00:00:00");
    ui_object_set_themeable_style_property(ui_RL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_RL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_RL1, ui_font_InterRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Range_Icon = lv_image_create(ui_Initial_interface);
    lv_image_set_src(ui_Range_Icon, IMAGES_PATH "Rangefinderitem1.png");
    lv_obj_set_width(ui_Range_Icon, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_Range_Icon, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_Range_Icon, false); /// Flags
    lv_obj_set_hidden(ui_Range_Icon, true);        /// Flags
    lv_obj_set_align(ui_Range_Icon, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Range_Icon, 10);
    lv_obj_set_y(ui_Range_Icon, 131);

    ui_Range = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Range, 114);
    lv_obj_set_height(ui_Range, 30);
    lv_obj_set_align(ui_Range, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Range, 10);
    lv_obj_set_y(ui_Range, 131);
    lv_obj_set_flex_flow(ui_Range, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Range, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_Range, true);        /// Flags
    lv_obj_set_scrollable(ui_Range, false); /// Flags
    lv_obj_set_style_bg_opa(ui_Range, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Range, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Range, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Range, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Range, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_RAI1 = lv_image_create(ui_Range);
    lv_image_set_src(ui_RAI1, IMAGES_PATH "Rangefinderitem1.png");
    lv_obj_set_width(ui_RAI1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_RAI1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_scrollable(ui_RAI1, false); /// Flags

    ui_RAL1 = lv_label_create(ui_Range);
    lv_obj_set_width(ui_RAL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_RAL1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_RAL1, "00:00:00");
    ui_object_set_themeable_style_property(ui_RAL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_RAL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_RAL1, ui_font_InterRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SNAPI1 = lv_image_create(ui_Initial_interface);
    lv_image_set_src(ui_SNAPI1, IMAGES_PATH "record-2_1.png");
    lv_obj_set_width(ui_SNAPI1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SNAPI1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SNAPI1, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_SNAPI1, 10);
    lv_obj_set_y(ui_SNAPI1, 101);
    lv_obj_set_scrollable(ui_SNAPI1, false); /// Flags
    lv_obj_set_hidden(ui_SNAPI1, true);

    ui_Pitch = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Pitch, 120);  /// 1
    lv_obj_set_height(ui_Pitch, 392); /// 1
    lv_obj_set_align(ui_Pitch, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Pitch, 10);
    lv_obj_set_y(ui_Pitch, 184);
    lv_obj_set_scrollable(ui_Pitch, false); /// Flags
    lv_obj_set_style_bg_opa(ui_Pitch, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Pitch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Pitch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_PS1 = lv_scale_create(ui_Pitch);

    lv_obj_set_size(ui_PS1, 1125, 1125);
    lv_scale_set_label_show(ui_PS1, true);
    lv_scale_set_mode(ui_PS1, LV_SCALE_MODE_ROUND_INNER);
    lv_obj_align(ui_PS1, LV_ALIGN_LEFT_MID, 30, 0);

    lv_scale_set_total_tick_count(ui_PS1, 361);
    lv_scale_set_major_tick_every(ui_PS1, 10);
    lv_scale_set_range(ui_PS1, 0, 360);

    static const char* custom_labels1[] = {
        "  -170", "  -160", "  -150", "  -140", "  -130", "  -120", "  -110", "  -100", "  -90", "  -80",
        "  -70",  "  -60",  "  -50",  "  -40",  "  -30",  "  -20",  "  -10",  "  0",    "  10",  "  20",
        "  30",   "  40",   "  50",   "  60",   "  70",   "  80",   "  90",   "  100",  "  110", "  120",
        "  130",  "  140",  "  150",  "  160",  "  170",  "  180",  NULL};
    lv_scale_set_text_src(ui_PS1, custom_labels1);

    static lv_style_t indicator_style;
    lv_style_init(&indicator_style);

    /* Label style properties */
    lv_style_set_text_font(&indicator_style, ui_font_MiSansMediumttf12);
    lv_style_set_text_color(&indicator_style, lv_color_hex(0x37f6fa));

    /* Major tick properties */
    lv_style_set_line_color(&indicator_style, lv_color_hex(0x37f6fa));
    lv_style_set_line_opa(&indicator_style, LV_OPA_60);
    lv_style_set_length(&indicator_style, 15U);    /*Tick length*/
    lv_style_set_line_width(&indicator_style, 2U); /*Tick width*/
    lv_obj_add_style(ui_PS1, &indicator_style, LV_PART_INDICATOR);

    static lv_style_t minor_ticks_style;
    lv_style_init(&minor_ticks_style);
    lv_style_set_line_color(&minor_ticks_style, lv_color_hex(0x37f6fa));
    lv_style_set_line_opa(&minor_ticks_style, LV_OPA_60);
    lv_style_set_length(&minor_ticks_style, 7U);     /*Tick length*/
    lv_style_set_line_width(&minor_ticks_style, 2U); /*Tick width*/
    lv_obj_add_style(ui_PS1, &minor_ticks_style, LV_PART_ITEMS);

    static lv_style_t main_line_style;
    lv_style_init(&main_line_style);
    /* Main line properties */
    lv_style_set_arc_width(&main_line_style, 0U); /*Tick width*/
    lv_obj_add_style(ui_PS1, &main_line_style, LV_PART_MAIN);

    lv_scale_set_angle_range(ui_PS1, 360);
    lv_scale_set_rotation(ui_PS1, 10);

    lv_style_init(&section_label_style);
    // lv_style_init(&section_minor_tick_style);
    // lv_style_init(&section_main_line_style);

    lv_style_set_line_opa(&section_label_style, LV_OPA_100);
    lv_style_set_line_color(&section_label_style, lv_color_hex(0xff8c00));
    // lv_style_set_line_opa(&section_minor_tick_style, LV_OPA_100);
    // lv_style_set_arc_width(&section_main_line_style, 0U); /*Tick width*/

    section = lv_scale_add_section(ui_PS1);
    lv_scale_section_set_range(section, 0 + 170, 0 + 170);
    lv_scale_set_section_style_items(ui_PS1, section, &section_label_style);
    lv_scale_set_section_style_indicator(ui_PS1, section, &section_label_style);

    ui_PL1 = lv_label_create(ui_Initial_interface);
    lv_obj_set_width(ui_PL1, 130); /// 70
    lv_obj_set_height(ui_PL1, 32); /// 32
    lv_obj_align_to(ui_PL1, ui_Pitch, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 20);
    lv_label_set_text(ui_PL1, "R 0°");
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_align(ui_PL1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_PL1, ui_font_InterMediumttf18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_PL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_PL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_PL1, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_PL1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_PL1, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_PL1, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_PL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_PL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Partition = lv_image_create(ui_Initial_interface);
    //lv_image_set_src(ui_Partition, IMAGES_PATH "plate-1.png");
    //lv_image_set_src(ui_Partition, IMAGES_PATH "02_Reticle-Color-68.png");
    lv_obj_set_width(ui_Partition, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Partition, LV_SIZE_CONTENT); /// 1
    lv_obj_set_hidden(ui_Partition, true);
    //lv_obj_align(ui_Partition, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_center(ui_Partition);
    // lv_obj_set_style_image_recolor_opa(ui_Partition, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    // lv_image_set_scale(ui_Partition, 6);

    ui_Partition1 = lv_image_create(ui_Initial_interface);
    // lv_image_set_src(ui_Partition1, IMAGES_PATH "plate-1.png");
    lv_obj_set_width(ui_Partition1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Partition1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_hidden(ui_Partition1, true);
    lv_obj_align(ui_Partition1, LV_ALIGN_TOP_LEFT, 0, 0);

    ui_Plate1 = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Plate1, 300);              /// 1
    lv_obj_set_height(ui_Plate1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Plate1, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Plate1, 130);
    lv_obj_set_y(ui_Plate1, 71);
    lv_obj_set_hidden(ui_Plate1, true);        /// Flags
    lv_obj_set_scrollable(ui_Plate1, false); /// Flags
    lv_obj_set_flex_flow(ui_Plate1, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_Plate1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_bg_opa(ui_Plate1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Plate1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Plate1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Plate1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_fitst_label = lv_label_create(ui_Plate1);
    lv_obj_set_width(ui_fitst_label, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_fitst_label, LV_SIZE_CONTENT);
    lv_label_set_text(ui_fitst_label, _("首目标距离"));
    ui_object_set_themeable_style_property(ui_fitst_label, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_fitst_label, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_fitst_label, ui_font_MiSansSemiboldttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1L1 = lv_label_create(ui_Plate1);
    lv_obj_set_width(ui_P1L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1L1, "");
    ui_object_set_themeable_style_property(ui_P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_P1L1, ui_font_MiSansSemiboldttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P1 = lv_obj_create(ui_Plate1);
    lv_obj_set_width(ui_P1P1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P1P1, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P1P1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P1P1, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P1P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P1P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P1P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P1L1 = lv_label_create(ui_P1P1);
    lv_obj_set_width(ui_P1P1L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P1L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P1L1, _("海拔"));
    ui_object_set_themeable_style_property(ui_P1P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_P1P1L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P1L2 = lv_label_create(ui_P1P1);
    lv_obj_set_width(ui_P1P1L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P1L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P1L2, "100m");
    ui_object_set_themeable_style_property(ui_P1P1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_P1P1L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P2 = lv_obj_create(ui_Plate1);
    lv_obj_set_width(ui_P1P2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P1P2, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P1P2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P1P2, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P1P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P1P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P1P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P2L1 = lv_label_create(ui_P1P2);
    lv_obj_set_width(ui_P1P2L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P2L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P2L1, "30.5488°N ");
    ui_object_set_themeable_style_property(ui_P1P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P1P2L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P1P2L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P2L2 = lv_label_create(ui_P1P2);
    lv_obj_set_width(ui_P1P2L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P2L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P2L2, "3,358,901.67");
    ui_object_set_themeable_style_property(ui_P1P2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P1P2L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P1P2L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P3 = lv_obj_create(ui_Plate1);
    lv_obj_set_width(ui_P1P3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P1P3, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P1P3, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P1P3, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P1P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P1P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P1P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P3L1 = lv_label_create(ui_P1P3);
    lv_obj_set_width(ui_P1P3L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P3L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P3L1, "114.3012°E ");
    ui_object_set_themeable_style_property(ui_P1P3L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P3L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P1P3L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P1P3L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P1P3L2 = lv_label_create(ui_P1P3);
    lv_obj_set_width(ui_P1P3L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P1P3L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P1P3L2, "457,890.23");
    ui_object_set_themeable_style_property(ui_P1P3L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P1P3L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P1P3L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P1P3L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Plate2 = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Plate2, 300);              /// 1
    lv_obj_set_height(ui_Plate2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Plate2, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Plate2, 130);
    lv_obj_set_y(ui_Plate2, 170);
    lv_obj_set_hidden(ui_Plate2, true);        /// Flags
    lv_obj_set_scrollable(ui_Plate2, false); /// Flags
    lv_obj_set_flex_flow(ui_Plate2, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_Plate2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_bg_opa(ui_Plate2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Plate2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Plate2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Plate2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_last_label = lv_label_create(ui_Plate2);
    lv_obj_set_width(ui_last_label, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_last_label, LV_SIZE_CONTENT);
    lv_label_set_text(ui_last_label, _("末目标距离"));
    ui_object_set_themeable_style_property(ui_last_label, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_last_label, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_last_label, ui_font_MiSansSemiboldttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2L1 = lv_label_create(ui_Plate2);
    lv_obj_set_width(ui_P2L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2L1, "");
    ui_object_set_themeable_style_property(ui_P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_font(ui_P2L1, ui_font_MiSansSemiboldttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P1 = lv_obj_create(ui_Plate2);
    lv_obj_set_width(ui_P2P1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P2P1, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P2P1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P2P1, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P2P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P2P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P2P1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P1L1 = lv_label_create(ui_P2P1);
    lv_obj_set_width(ui_P2P1L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P1L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P1L1, _("海拔"));
    ui_object_set_themeable_style_property(ui_P2P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_P2P1L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P1L2 = lv_label_create(ui_P2P1);
    lv_obj_set_width(ui_P2P1L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P1L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P1L2, "100m");
    ui_object_set_themeable_style_property(ui_P2P1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_P2P1L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P2 = lv_obj_create(ui_Plate2);
    lv_obj_set_width(ui_P2P2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P2P2, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P2P2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P2P2, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P2P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P2P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P2P2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P2L1 = lv_label_create(ui_P2P2);
    lv_obj_set_width(ui_P2P2L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P2L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P2L1, "30.5488°N ");
    ui_object_set_themeable_style_property(ui_P2P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P2P2L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P2P2L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P2L2 = lv_label_create(ui_P2P2);
    lv_obj_set_width(ui_P2P2L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P2L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P2L2, "3,358,901.67");
    ui_object_set_themeable_style_property(ui_P2P2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P2P2L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P2P2L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P3 = lv_obj_create(ui_Plate2);
    lv_obj_set_width(ui_P2P3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_P2P3, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_P2P3, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_P2P3, false); /// Flags
    lv_obj_set_style_bg_opa(ui_P2P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_P2P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_P2P3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P3L1 = lv_label_create(ui_P2P3);
    lv_obj_set_width(ui_P2P3L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P3L1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P3L1, "114.3012°E ");
    ui_object_set_themeable_style_property(ui_P2P3L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P3L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P2P3L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P2P3L1, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_P2P3L2 = lv_label_create(ui_P2P3);
    lv_obj_set_width(ui_P2P3L2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_P2P3L2, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_P2P3L2, "457,890.23");
    ui_object_set_themeable_style_property(ui_P2P3L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_P2P3L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_P2P3L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_P2P3L2, ui_font_MiSansMediumttf12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Roll = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Roll, 120);  /// 1
    lv_obj_set_height(ui_Roll, 392); /// 1
    lv_obj_set_align(ui_Roll, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_Roll, -10);
    lv_obj_set_y(ui_Roll, 182);
    lv_obj_set_scrollable(ui_Roll, false); /// Flags
    lv_obj_set_style_radius(ui_Roll, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Roll, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Roll, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Roll, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_Roll, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_Roll, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Roll, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_RS1 = lv_scale_create(ui_Roll);
    lv_obj_set_size(ui_RS1, 35, 1690);
    lv_scale_set_label_show(ui_RS1, true);
    lv_scale_set_mode(ui_RS1, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_align(ui_RS1, LV_ALIGN_CENTER);

    lv_scale_set_range(ui_RS1, -90, 90);
    lv_scale_set_total_tick_count(ui_RS1, 181);
    lv_scale_set_major_tick_every(ui_RS1, 10);

    static const char* custom_labels[] = {"-90  ", "-80  ", "-70  ", "-60  ", "-50  ", "-40  ", "-30  ",
                                          "-20  ", "-10  ", "0  ",   "10  ",  "20  ",  "30  ",  "40  ",
                                          "50  ",  "60  ",  "70  ",  "80  ",  "90  ",  NULL};
    lv_scale_set_text_src(ui_RS1, custom_labels);

    static lv_style_t indicator_style_roll;
    lv_style_init(&indicator_style_roll);

    /* Label style properties */
    lv_style_set_text_font(&indicator_style_roll, ui_font_MiSansMediumttf12);
    lv_style_set_text_color(&indicator_style_roll, lv_color_hex(0x37f6fa));

    /* Major tick properties */
    lv_style_set_line_color(&indicator_style_roll, lv_color_hex(0x37f6fa));
    lv_style_set_line_opa(&indicator_style_roll, LV_OPA_60);
    lv_style_set_length(&indicator_style_roll, 15U);    /*Tick length*/
    lv_style_set_line_width(&indicator_style_roll, 2U); /*Tick width*/
    lv_obj_add_style(ui_RS1, &indicator_style_roll, LV_PART_INDICATOR);

    static lv_style_t minor_ticks_style_roll;
    lv_style_init(&minor_ticks_style_roll);
    lv_style_set_line_color(&minor_ticks_style_roll, lv_color_hex(0x37f6fa));
    lv_style_set_line_opa(&minor_ticks_style_roll, LV_OPA_60);
    lv_style_set_length(&minor_ticks_style_roll, 7U);     /*Tick length*/
    lv_style_set_line_width(&minor_ticks_style_roll, 2U); /*Tick width*/
    lv_obj_add_style(ui_RS1, &minor_ticks_style_roll, LV_PART_ITEMS);

    static lv_style_t main_line_style_roll;
    lv_style_init(&main_line_style_roll);
    /* Main line properties */
    lv_style_set_line_width(&main_line_style_roll, 0U); /*Tick width*/
    lv_obj_add_style(ui_RS1, &main_line_style_roll, LV_PART_MAIN);

    lv_style_init(&section_label_style_roll);
    // lv_style_init(&section_minor_tick_style_roll);
    // lv_style_init(&section_main_line_style_roll);

    lv_style_set_line_opa(&section_label_style_roll, LV_OPA_100);
    lv_style_set_line_color(&section_label_style_roll, lv_color_hex(0xff8c00));

    section_roll = lv_scale_add_section(ui_RS1);
    lv_scale_section_set_range(section_roll, 0, 0);
    lv_scale_set_section_style_items(ui_RS1, section_roll, &section_label_style_roll);
    lv_scale_set_section_style_indicator(ui_RS1, section_roll, &section_label_style_roll);

    ui_ROL1 = lv_label_create(ui_Initial_interface);
    lv_obj_set_width(ui_ROL1, 120); /// 1
    lv_obj_set_height(ui_ROL1, 32); /// 1
    lv_obj_align_to(ui_ROL1, ui_Roll, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_label_set_text(ui_ROL1, "P 0°");
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_align(ui_ROL1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ROL1, ui_font_InterMediumttf18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_ROL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_ROL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_ROL1, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_ROL1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_ROL1, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_ROL1, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_ROL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ROL1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LocalCoord = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_LocalCoord, 450);
    lv_obj_set_height(ui_LocalCoord, 60);
    lv_obj_set_align(ui_LocalCoord, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_x(ui_LocalCoord, 0);
    lv_obj_set_y(ui_LocalCoord, -10);
    lv_obj_set_scrollable(ui_LocalCoord, false); /// Flags
    lv_obj_set_hidden(ui_LocalCoord, true);
    lv_obj_set_style_radius(ui_LocalCoord, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_LocalCoord, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_LocalCoord, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_LocalCoord, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_LocalCoord, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_LocalCoord, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_LocalCoord, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_LocalCoord, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_LocalCoord, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_LocalCoord, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_LocalCoord, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP1 = lv_obj_create(ui_LocalCoord);
    lv_obj_set_width(ui_LCP1, 450);  /// 1
    lv_obj_set_height(ui_LCP1, 16); /// 1
    lv_obj_set_x(ui_LCP1, 10);
    lv_obj_set_y(ui_LCP1, 10);
    lv_obj_set_scrollable(ui_LCP1, false); /// Flags
    lv_obj_set_style_radius(ui_LCP1, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_LCP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_LCP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_style_border_width(ui_LCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_LCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_LCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_LCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP1L1 = lv_label_create(ui_LCP1);
    lv_obj_set_width(ui_LCP1L1, 150);  /// 1
    lv_obj_set_height(ui_LCP1L1, 16); /// 1
    lv_obj_set_x(ui_LCP1L1, 0);
    lv_label_set_text(ui_LCP1L1, "114°02'6.45\" E");
    ui_object_set_themeable_style_property(ui_LCP1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_LCP1L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_LCP1L1, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP1L2 = lv_label_create(ui_LCP1);
    lv_obj_set_width(ui_LCP1L2, 150);  /// 1
    lv_obj_set_height(ui_LCP1L2, 16); /// 1
    lv_label_set_text(ui_LCP1L2, "19 195226.98");
    lv_obj_set_x(ui_LCP1L2, 160);
    ui_object_set_themeable_style_property(ui_LCP1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP1L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_LCP1L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_LCP1L2, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP1L3 = lv_label_create(ui_LCP1);
    lv_obj_set_width(ui_LCP1L3, 40);  /// 1
    lv_obj_set_height(ui_LCP1L3, 16); /// 1
    lv_obj_set_x(ui_LCP1L3, 330);
    lv_label_set_text(ui_LCP1L3, _("海拔"));
    ui_object_set_themeable_style_property(ui_LCP1L3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP1L3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_LCP1L3, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP1L4 = lv_label_create(ui_LCP1);
    lv_obj_set_width(ui_LCP1L4, 100);  /// 1
    lv_obj_set_height(ui_LCP1L4, 16); /// 1
    lv_obj_set_x(ui_LCP1L4, 365);
    lv_label_set_text(ui_LCP1L4, "");
    ui_object_set_themeable_style_property(ui_LCP1L4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP1L4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_LCP1L4, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP2 = lv_obj_create(ui_LocalCoord);
    lv_obj_set_width(ui_LCP2, 450);  /// 1
    lv_obj_set_height(ui_LCP2, 16); /// 1
    lv_obj_set_x(ui_LCP2, 10);
    lv_obj_set_y(ui_LCP2, 32);
    lv_obj_set_scrollable(ui_LCP2, false); /// Flags
    lv_obj_set_style_radius(ui_LCP2, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_LCP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_LCP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_style_border_width(ui_LCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_LCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_LCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP2L1 = lv_label_create(ui_LCP2);
    lv_obj_set_width(ui_LCP2L1, 150);  /// 1
    lv_obj_set_height(ui_LCP2L1, 16); /// 1
    lv_obj_set_x(ui_LCP2L1, 0);
    lv_label_set_text(ui_LCP2L1, "22°40'50.44\" N");
    ui_object_set_themeable_style_property(ui_LCP2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP2L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_LCP2L1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_LCP2L1, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_LCP2L2 = lv_label_create(ui_LCP2);
    lv_obj_set_width(ui_LCP2L2, 150);  /// 1
    lv_obj_set_height(ui_LCP2L2, 16); /// 1
    lv_obj_set_x(ui_LCP2L2, 160);
    lv_label_set_text(ui_LCP2L2, "    2512217.70");
    ui_object_set_themeable_style_property(ui_LCP2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_LCP2L2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_letter_space(ui_LCP2L2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_LCP2L2, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Menu = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Menu, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Menu, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Menu, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_Menu, -10);
    lv_obj_set_y(ui_Menu, 125);
    lv_obj_set_flex_flow(ui_Menu, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_Menu, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_Menu, true);        /// Flags
    lv_obj_set_scrollable(ui_Menu, false); /// Flags
    lv_obj_set_style_bg_opa(ui_Menu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Menu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Menu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Menu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Menu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MIB1 = lv_imagebutton_create(ui_Menu);
    lv_imagebutton_set_src(ui_MIB1, LV_IMAGEBUTTON_STATE_RELEASED, NULL, IMAGES_PATH "menuup-1.png", NULL);
    lv_imagebutton_set_src(ui_MIB1, LV_IMAGEBUTTON_STATE_PRESSED, NULL, IMAGES_PATH "menuup-2.png", NULL);
    lv_obj_set_height(ui_MIB1, 48);
    lv_obj_set_width(ui_MIB1, 48);

    ui_MP1 = lv_obj_create(ui_Menu);
    lv_obj_set_height(ui_MP1, LV_SIZE_CONTENT);
    lv_obj_set_width(ui_MP1, LV_SIZE_CONTENT);
    lv_obj_set_scrollbar_mode(ui_MP1, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_radius(ui_MP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_MP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_MP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_MP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_MP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_MP1, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_MP1, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MIB2 = lv_imagebutton_create(ui_Menu);
    lv_imagebutton_set_src(ui_MIB2, LV_IMAGEBUTTON_STATE_RELEASED, NULL, IMAGES_PATH "menudown-1.png", NULL);
    lv_imagebutton_set_src(ui_MIB2, LV_IMAGEBUTTON_STATE_PRESSED, NULL, IMAGES_PATH "menudown-2.png", NULL);
    lv_obj_set_height(ui_MIB2, 48);
    lv_obj_set_width(ui_MIB2, 48);

    ui_IconExplanation = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_IconExplanation, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_IconExplanation, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_IconExplanation, LV_ALIGN_RIGHT_MID);
    lv_obj_set_x(ui_IconExplanation, -80);
    /* 标签位置以 1024x768 设计稿为准：中心落在 y=204，与菜单第一项同高。
     *
     * 注意不能照抄原来的 -180：RIGHT_MID 是相对**父容器中心**的，而菜单
     * ui_Menu 用 TOP_RIGHT + 固定 y=125，跟父容器高度无关。带边条接法下
     * 主界面只有 672 高（720 再让出底部 48 按键条），中心比 768 的画布高 48，
     * 写死 -180 会让标签跟着上移 48、和菜单项错开。按实际父高补偿后，
     * 两种接法下标签的绝对位置都与设计稿一致（全屏时正好退化为 -180）。 */
    {
        const lv_coord_t parent_h = (args.res_is_same != 1)
                                        ? (lv_coord_t)args.set_h_res - UI_TOP_BUTTON_BOTTOM_H
                                        : (lv_coord_t)args.set_h_res;
        lv_obj_set_y(ui_IconExplanation, UI_ICON_EXPLAIN_CENTER_Y - parent_h / 2);
    }
    lv_obj_set_hidden(ui_IconExplanation, true);        /// Flags
    lv_obj_set_scrollable(ui_IconExplanation, false); /// Flags
    lv_obj_set_style_radius(ui_IconExplanation, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_IconExplanation, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_IconExplanation, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_IconExplanation, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_IconExplanation, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_IconExplanation, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_IconExplanation, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_IconExplanation, 25, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_IconExplanation, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_IconExplanation, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_IEL1 = lv_label_create(ui_IconExplanation);
    lv_obj_set_width(ui_IEL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_IEL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_IEL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_IEL1, _("图像模式"));
    ui_object_set_themeable_style_property(ui_IEL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_IEL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_IEL1, ui_font_MiSansMediumttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MenuContent = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_MenuContent, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_MenuContent, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_MenuContent, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_MenuContent, -80);
    lv_obj_set_y(ui_MenuContent, 182);
    lv_obj_set_flex_flow(ui_MenuContent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_MenuContent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_MenuContent, true);        /// Flags
    lv_obj_set_scrollable(ui_MenuContent, false); /// Flags
    lv_obj_set_style_radius(ui_MenuContent, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_MenuContent, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_MenuContent, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_MenuContent, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_MenuContent, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_MenuContent, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_MenuContent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MCP1 = lv_obj_create(ui_MenuContent);
    lv_obj_set_width(ui_MCP1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_MCP1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_MCP1, LV_ALIGN_CENTER);
    lv_obj_set_scrollable(ui_MCP1, false); /// Flags
    lv_obj_set_style_radius(ui_MCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_MCP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg4);
    ui_object_set_themeable_style_property(ui_MCP1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg4);
    lv_obj_set_style_border_width(ui_MCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_MCP1, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_MCP1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_MCP1, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_MCP1, 10, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_pad_left(ui_MCP1, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_MCP1, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_MCP1, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_MCP1, 0, LV_PART_SCROLLBAR | LV_STATE_DEFAULT);

    ui_MCP1L1 = lv_label_create(ui_MCP1);
    lv_obj_set_width(ui_MCP1L1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_MCP1L1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_MCP1L1, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_MCP1L1, _("图像模式"));
    ui_object_set_themeable_style_property(ui_MCP1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_MCP1L1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_MCP1L1, ui_font_MiSansMediumttf16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MCP2 = lv_obj_create(ui_MenuContent);
    lv_obj_set_width(ui_MCP2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_MCP2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_MCP2, LV_ALIGN_RIGHT_MID);
    lv_obj_set_flex_flow(ui_MCP2, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_MCP2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_MCP2, false); /// Flags
    lv_obj_set_style_radius(ui_MCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_MCP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_Trans);
    ui_object_set_themeable_style_property(ui_MCP2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_Trans);
    lv_obj_set_style_border_width(ui_MCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_MCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_MCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_MCP2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MCP3 = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_MCP3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_MCP3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_hidden(ui_MCP3, true);
    lv_obj_set_flex_flow(ui_MCP3, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_MCP3, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_MCP3, false); /// Flags
    lv_obj_set_style_radius(ui_MCP3, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_MCP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_MCP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_MCP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                       _ui_theme_color_border1);
    ui_object_set_themeable_style_property(ui_MCP3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border1);
    lv_obj_set_style_border_width(ui_MCP3, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_MCP3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_MCP3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_MCP3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_window = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_window, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_window, LV_SIZE_CONTENT); /// 1
    lv_obj_set_flex_flow(ui_window, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_window, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_hidden(ui_window, true);
    lv_obj_set_scrollable(ui_window, false); /// Flags
    lv_obj_set_style_radius(ui_window, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_window, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_window, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_window, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_window, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_window, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_window, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_WL1 = lv_label_create(ui_window);
    lv_obj_set_width(ui_WL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_WL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_WL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_WL1, "确认格式化内置存储？");
    ui_object_set_themeable_style_property(ui_WL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_WL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_WL1, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_WL1, 55, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_WL1, 55, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_WL1, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_WL1, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_WL2 = lv_label_create(ui_window);
    lv_obj_set_width(ui_WL2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_WL2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_style_text_align(ui_WL2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_WL2, _("确定"));
    lv_obj_set_style_radius(ui_WL2, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_WL2, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    lv_obj_set_style_text_font(ui_WL2, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_WL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_WL2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_WL2, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_WL2, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_WL3 = lv_label_create(ui_window);
    lv_obj_set_width(ui_WL3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_WL3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_style_text_align(ui_WL3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(ui_WL3, _("取消"));
    lv_obj_set_style_radius(ui_WL3, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_WL3, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    lv_obj_set_style_text_font(ui_WL3, ui_font_MiSansRegularttf16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_WL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_WL3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_WL3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_WL3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Hint = lv_obj_create(lv_layer_top());
    lv_obj_set_width(ui_Hint, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Hint, LV_SIZE_CONTENT); /// 11
    lv_obj_set_flex_flow(ui_Hint, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Hint, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_Hint, false); /// Flags
    lv_obj_set_hidden(ui_Hint, true);
    lv_obj_set_style_radius(ui_Hint, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Hint, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg1);
    ui_object_set_themeable_style_property(ui_Hint, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg1);
    ui_object_set_themeable_style_property(ui_Hint, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_Hint, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_Hint, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_Hint, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_Hint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_Hint, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_Hint, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Hint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Hint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_HI1 = lv_image_create(ui_Hint);
    lv_image_set_src(ui_HI1, IMAGES_PATH "hint-04.png");
    lv_obj_set_width(ui_HI1, LV_SIZE_CONTENT);          /// 1
    lv_obj_set_height(ui_HI1, LV_SIZE_CONTENT);         /// 1
    lv_obj_set_clickable(ui_HI1, true);     /// Flags
    lv_obj_set_scrollable(ui_HI1, false); /// Flags
    lv_image_set_pivot(ui_HI1, 100, 1000);

    ui_HL1 = lv_label_create(ui_Hint);
    lv_obj_set_width(ui_HL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_HL1, LV_SIZE_CONTENT); /// 1
    lv_label_set_text(ui_HL1, "恭喜你，这是一条成功消息");
    ui_object_set_themeable_style_property(ui_HL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_HL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_HL1, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_HL1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_HL1, 60, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_HL1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_HL1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Setdate = lv_obj_create(ui_Initial_interface);
    lv_obj_set_width(ui_Setdate, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Setdate, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_Setdate, 298);
    lv_obj_set_y(ui_Setdate, 261);
    lv_obj_set_flex_flow(ui_Setdate, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_Setdate, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_Setdate, false); /// Flags
    lv_obj_set_hidden(ui_Setdate, true);
    lv_obj_set_style_radius(ui_Setdate, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_Setdate, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_Setdate, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_Setdate, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_Setdate, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_Setdate, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_Setdate, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_Setdate, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_Setdate, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_Setdate, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_Setdate, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_Setdate, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem, 0);
    lv_obj_set_y(ui_DateItem, 0);
    lv_obj_set_width(ui_comp_get_child(ui_DateItem, UI_COMP_DATEITEM_NUM), 60);

    ui_SDL1 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL1, "-");
    ui_object_set_themeable_style_property(ui_SDL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL1, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem1 = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem1, 0);
    lv_obj_set_y(ui_DateItem1, 0);
    lv_label_set_text(ui_comp_get_child(ui_DateItem1, UI_COMP_DATEITEM_NUM), "12");

    ui_SDL2 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL2, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL2, "-");
    ui_object_set_themeable_style_property(ui_SDL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL2, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem2 = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem2, 0);
    lv_obj_set_y(ui_DateItem2, 0);

    lv_label_set_text(ui_comp_get_child(ui_DateItem2, UI_COMP_DATEITEM_NUM), "30");

    ui_SDL3 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL3, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL3, " ");
    ui_object_set_themeable_style_property(ui_SDL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL3, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem3 = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem3, 0);
    lv_obj_set_y(ui_DateItem3, 0);

    lv_label_set_text(ui_comp_get_child(ui_DateItem3, UI_COMP_DATEITEM_NUM), "12");

    ui_SDL4 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL4, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL4, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL4, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL4, ":");
    ui_object_set_themeable_style_property(ui_SDL4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL4, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem4 = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem4, 0);
    lv_obj_set_y(ui_DateItem4, 0);

    lv_label_set_text(ui_comp_get_child(ui_DateItem4, UI_COMP_DATEITEM_NUM), "59");

    ui_SDL5 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL5, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL5, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL5, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL5, ":");
    ui_object_set_themeable_style_property(ui_SDL5, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL5, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL5, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_DateItem5 = ui_DateItem_create(ui_Setdate);
    lv_obj_set_x(ui_DateItem5, 0);
    lv_obj_set_y(ui_DateItem5, 0);

    lv_label_set_text(ui_comp_get_child(ui_DateItem5, UI_COMP_DATEITEM_NUM), "00");

    ui_SDL6 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL6, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL6, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL6, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL6, " ");
    ui_object_set_themeable_style_property(ui_SDL6, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL6, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL6, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SDL7 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL7, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL7, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL7, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL7, _("确定"));
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_align(ui_SDL7, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_SDL7, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_SDL7, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_board3);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_board3);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_SDL7, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_SDL7, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_SDL7, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_SDL7, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_SDL7, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_SDL7, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SDL8 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL8, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL8, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL8, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL8, " ");
    ui_object_set_themeable_style_property(ui_SDL8, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL8, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_font(ui_SDL8, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SDL9 = lv_label_create(ui_Setdate);
    lv_obj_set_width(ui_SDL9, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_SDL9, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_SDL9, LV_ALIGN_CENTER);
    lv_label_set_text(ui_SDL9, _("取消"));
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text2);
    lv_obj_set_style_text_align(ui_SDL9, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_SDL9, ui_font_MiSansRegularttf14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_SDL9, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg2);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg2);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg3);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg3);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_board3);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_board3);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_SDL9, LV_PART_MAIN | LV_STATE_FOCUSED, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    lv_obj_set_style_border_width(ui_SDL9, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_SDL9, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_SDL9, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_SDL9, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_SDL9, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_setDate[0] = ui_comp_get_child(ui_DateItem, UI_COMP_DATEITEM_NUM);
    ui_setDate[1] = ui_comp_get_child(ui_DateItem1, UI_COMP_DATEITEM_NUM);
    ui_setDate[2] = ui_comp_get_child(ui_DateItem2, UI_COMP_DATEITEM_NUM);
    ui_setDate[3] = ui_comp_get_child(ui_DateItem3, UI_COMP_DATEITEM_NUM);
    ui_setDate[4] = ui_comp_get_child(ui_DateItem4, UI_COMP_DATEITEM_NUM);
    ui_setDate[5] = ui_comp_get_child(ui_DateItem5, UI_COMP_DATEITEM_NUM);
    ui_setDate[6] = ui_SDL7;
    ui_setDate[7] = ui_SDL9;
}
