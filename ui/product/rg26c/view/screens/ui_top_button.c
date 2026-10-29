//
// Created by Administrator on 2025/12/24.
//

#include "ui.h"
#include "ui_top_button.h"

lv_obj_t* ui_Left_Button = NULL;
lv_obj_t* ui_Right_Button = NULL;
lv_obj_t* ui_Bottom_Button = NULL;
lv_obj_t* ui_Image1 = NULL;
lv_obj_t* ui_Image2 = NULL;
lv_obj_t* ui_Image3 = NULL;
lv_obj_t* ui_Image4 = NULL;
lv_obj_t* ui_Image5 = NULL;
lv_obj_t* ui_Image6 = NULL;
lv_obj_t* ui_Image7 = NULL;
lv_obj_t* ui_Image8 = NULL;
lv_obj_t* ui_Image9 = NULL;
lv_obj_t* ui_Image10 = NULL;
lv_obj_t* ui_Image11 = NULL;
lv_obj_t* ui_Image12 = NULL;
lv_obj_t* ui_ImageL1 = NULL;
lv_obj_t* ui_ImageL2 = NULL;
lv_obj_t* ui_ImageL3 = NULL;
lv_obj_t* ui_ImageL4 = NULL;
lv_obj_t* ui_ImageL5 = NULL;
lv_obj_t* ui_ImageL6 = NULL;

void ui_top_button_init(void) {
    /* Side bar width = half of the horizontal slack between framebuffer and canvas:
     *   1280 - 960 = 320 -> 160 per side, matching the value the old project hardcoded.
     * Derived instead of hardcoded so other canvas/fb combinations still line up. */
    int32_t side_w = ((int32_t)args.get_w_res - (int32_t)args.set_w_res) / 2;
    if (side_w <= 0) {
        side_w = 160;
    }
    ui_Left_Button = lv_obj_create(lv_layer_top());
    lv_obj_set_scrollable(ui_Left_Button, false);
    lv_obj_set_width(ui_Left_Button, side_w);
    // Was hardcoded 720; follow the canvas instead (framed mode canvas height = set_h_res).
    lv_obj_set_height(ui_Left_Button, (int)args.set_h_res);
    lv_obj_set_align(ui_Left_Button, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Left_Button, 0);
    lv_obj_set_y(ui_Left_Button, 0);
    ui_object_set_themeable_style_property(ui_Left_Button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                       _ui_theme_color_bg6);
    ui_object_set_themeable_style_property(ui_Left_Button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg6);
    lv_obj_set_style_radius(ui_Left_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Left_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Left_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Right_Button = lv_obj_create(lv_layer_top());
    lv_obj_set_scrollable(ui_Right_Button, false);
    lv_obj_set_width(ui_Right_Button, side_w);
    lv_obj_set_height(ui_Right_Button, (int)args.set_h_res);
    lv_obj_set_align(ui_Right_Button, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_Right_Button, 0);
    lv_obj_set_y(ui_Right_Button, 0);
    ui_object_set_themeable_style_property(ui_Right_Button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                       _ui_theme_color_bg6);
    ui_object_set_themeable_style_property(ui_Right_Button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg6);
    lv_obj_set_style_radius(ui_Right_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Right_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Right_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Bottom_Button = lv_obj_create(lv_layer_top());
    lv_obj_set_scrollable(ui_Bottom_Button, false);
    // Was hardcoded 960; follow the canvas. Height pairs with (set_h_res - 48) in the screens.
    lv_obj_set_width(ui_Bottom_Button, (int)args.set_w_res);
    lv_obj_set_height(ui_Bottom_Button, UI_TOP_BUTTON_BOTTOM_H);
    lv_obj_set_align(ui_Bottom_Button, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_x(ui_Bottom_Button, 0);
    lv_obj_set_y(ui_Bottom_Button, 0);

    ui_object_set_themeable_style_property(ui_Bottom_Button, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                       _ui_theme_color_bg6);
    lv_obj_set_style_bg_opa(ui_Bottom_Button, LV_OPA_30, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(ui_Bottom_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Bottom_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_Bottom_Button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image1 = lv_image_create(ui_Left_Button);
    lv_image_set_src(ui_Image1, IMAGES_PATH "imageRelease-01.png");
    lv_obj_set_width(ui_Image1, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image1, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image1, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image1, 0);
    lv_obj_set_y(ui_Image1, 145);

    ui_ImageL1 = lv_label_create(ui_Image1);
    lv_obj_set_width(ui_ImageL1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL1, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL1, "X");
    ui_object_set_themeable_style_property(ui_ImageL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL1, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL1, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image2= lv_image_create(ui_Left_Button);
    lv_image_set_src(ui_Image2, IMAGES_PATH "imageRelease-02.png");
    lv_obj_set_width(ui_Image2, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image2, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image2, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image2, 0);
    lv_obj_set_y(ui_Image2, 305);

    ui_ImageL2 = lv_label_create(ui_Image2);
    lv_obj_set_width(ui_ImageL2, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL2, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL2, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL2, "P");
    ui_object_set_themeable_style_property(ui_ImageL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL2, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL2, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image3 = lv_image_create(ui_Left_Button);
    lv_image_set_src(ui_Image3, IMAGES_PATH "imageRelease-03.png");
    lv_obj_set_width(ui_Image3, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image3, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image3, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image3, 0);
    lv_obj_set_y(ui_Image3, 530);

    ui_ImageL3 = lv_label_create(ui_Image3);
    lv_obj_set_width(ui_ImageL3, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL3, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL3, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL3, "R");
    ui_object_set_themeable_style_property(ui_ImageL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL3, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL3, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image4 = lv_image_create(ui_Right_Button);
    lv_image_set_src(ui_Image4, IMAGES_PATH "imageRelease-04.png");
    lv_obj_set_width(ui_Image4, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image4, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image4, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image4, 0);
    lv_obj_set_y(ui_Image4, 145);

    ui_ImageL4 = lv_label_create(ui_Image4);
    lv_obj_set_width(ui_ImageL4, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL4, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL4, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL4, "+");
    ui_object_set_themeable_style_property(ui_ImageL4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL4, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL4, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL4, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image5 = lv_image_create(ui_Right_Button);
    lv_image_set_src(ui_Image5, IMAGES_PATH "imageRelease-05.png");
    lv_obj_set_width(ui_Image5, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image5, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image5, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image5, 0);
    lv_obj_set_y(ui_Image5, 305);

    ui_ImageL5 = lv_label_create(ui_Image5);
    lv_obj_set_width(ui_ImageL5, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL5, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL5, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL5, "-");
    ui_object_set_themeable_style_property(ui_ImageL5, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL5, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL5, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL5, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image6 = lv_image_create(ui_Right_Button);
    lv_image_set_src(ui_Image6, IMAGES_PATH "imageRelease-06.png");
    lv_obj_set_width(ui_Image6, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image6, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image6, LV_ALIGN_TOP_MID);
    lv_obj_set_x(ui_Image6, 0);
    lv_obj_set_y(ui_Image6, 530);

    ui_ImageL6 = lv_label_create(ui_Image6);
    lv_obj_set_width(ui_ImageL6, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImageL6, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImageL6, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ImageL6, "M");
    ui_object_set_themeable_style_property(ui_ImageL6, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_ImageL6, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);
    lv_obj_set_style_text_align(ui_ImageL6, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ImageL6, ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Image7 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image7, IMAGES_PATH "terRightRelease.png");
    lv_obj_set_width(ui_Image7, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image7, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image7, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image7, 866);
    lv_obj_set_y(ui_Image7, 0);

    ui_Image8 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image8, IMAGES_PATH "terLeftRelease.png");
    lv_obj_set_width(ui_Image8, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image8, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image8, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image8, 704);
    lv_obj_set_y(ui_Image8, 0);

    ui_Image9 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image9, IMAGES_PATH "status1.png");
    lv_obj_set_width(ui_Image9, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image9, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image9, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image9, 380);
    lv_obj_set_y(ui_Image9, 0);

    ui_Image10 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image10, IMAGES_PATH "status1.png");
    lv_obj_set_width(ui_Image10, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image10, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image10, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image10, 542);
    lv_obj_set_y(ui_Image10, 0);

    ui_Image11 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image11, IMAGES_PATH "terDownRelease.png");
    lv_obj_set_width(ui_Image11, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image11, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image11, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image11, 218);
    lv_obj_set_y(ui_Image11, 0);

    ui_Image12 = lv_image_create(ui_Bottom_Button);
    lv_image_set_src(ui_Image12, IMAGES_PATH "terUpRelease.png");
    lv_obj_set_width(ui_Image12, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Image12, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Image12, LV_ALIGN_LEFT_MID);
    lv_obj_set_x(ui_Image12, 56);
    lv_obj_set_y(ui_Image12, 0);
}