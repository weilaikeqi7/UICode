//
// Created by Administrator on 2025/12/24.
//

#ifndef RG26CUIAARCH64V01C01GLIBC_UI_TOP_BUTTON_H
#define RG26CUIAARCH64V01C01GLIBC_UI_TOP_BUTTON_H

/* 底部硬件按键条的高度。
 *
 * 带边条接法（960x720 画布 + 1280x720 底层）下，垂直方向没有多余像素：
 * 1280-960=320 全在左右两条竖边上，底部这条只能叠在画布最下面 48px 上
 * （layer_top + BOTTOM_MID）。所以内容区高度必须是 set_h_res - 48，
 * 主界面/自检/视频播放三页一直这么写，播放列表也照这个来。 */
#define UI_TOP_BUTTON_BOTTOM_H 48

void ui_top_button_init(void);

extern lv_obj_t* ui_Left_Button;
extern lv_obj_t* ui_Right_Button;
extern lv_obj_t* ui_Bottom_Button;
extern lv_obj_t* ui_Image1;
extern lv_obj_t* ui_Image2;
extern lv_obj_t* ui_Image3;
extern lv_obj_t* ui_Image4;
extern lv_obj_t* ui_Image5;
extern lv_obj_t* ui_Image6;
extern lv_obj_t* ui_Image7;
extern lv_obj_t* ui_Image8;
extern lv_obj_t* ui_Image9;
extern lv_obj_t* ui_Image10;
extern lv_obj_t* ui_Image11;
extern lv_obj_t* ui_Image12;
extern lv_obj_t* ui_ImageL1;
extern lv_obj_t* ui_ImageL2;
extern lv_obj_t* ui_ImageL3;
extern lv_obj_t* ui_ImageL4;
extern lv_obj_t* ui_ImageL5;
extern lv_obj_t* ui_ImageL6;
#endif //RG26CUIAARCH64V01C01GLIBC_UI_TOP_BUTTON_H
