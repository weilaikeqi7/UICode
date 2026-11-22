/*
 * frame_bar_view.c —— framed 边条实现
 *
 * 左/右/底三条 bar 挂 lv_layer_top() 跨屏常驻；按键与云台图标用
 * "按下/释放两套 PNG 换图"表达状态（无动画）。非 framed 形态下
 * init 直接返回，所有 set_* 因 enabled=false 变成空操作。
 */
#include "ui/products/rg26c/views/frame_bar_view.h"
#include "ui/base/image_path.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/components.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <string.h>

static const char * const k_key_release_imgs[6] = {
    IMAGES_PATH "imageRelease-01.png",
    IMAGES_PATH "imageRelease-02.png",
    IMAGES_PATH "imageRelease-03.png",
    IMAGES_PATH "imageRelease-04.png",
    IMAGES_PATH "imageRelease-05.png",
    IMAGES_PATH "imageRelease-06.png",
};

static const char * const k_key_press_imgs[6] = {
    IMAGES_PATH "imagePress-01.png",
    IMAGES_PATH "imagePress-02.png",
    IMAGES_PATH "imagePress-03.png",
    IMAGES_PATH "imagePress-04.png",
    IMAGES_PATH "imagePress-05.png",
    IMAGES_PATH "imagePress-06.png",
};

/* 6 键字母与三档 Y 坐标：左条 X/P/R、右条 +/-/M 共用同一组高度 */
static const char * const k_key_texts[6] = { "X", "P", "R", "+", "-", "M" };
static const int32_t k_key_ys[3] = { 145, 305, 530 };

/* 仅 framed 形态创建边条；边条宽按实际屏宽与画布宽之差均分
 * （1280-960)/2=160，取不到屏宽时退回宏默认值 */
void rg_frame_bar_view_init(rg_frame_bar_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    if(!st->framed_mode) return;
    v->enabled = true;

    int32_t disp_w = (int32_t)lv_display_get_horizontal_resolution(lv_display_get_default());
    int32_t side_w = (disp_w > st->canvas_w) ? ((disp_w - st->canvas_w) / 2) : RG_FRAME_SIDE_W;
    if(side_w <= 0) side_w = RG_FRAME_SIDE_W;

    /* 1. 左竖边条 */
    v->left_bar = rg_panel_create(lv_layer_top());
    lv_obj_set_size(v->left_bar, side_w, st->canvas_h);
    lv_obj_align(v->left_bar, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(v->left_bar, lv_color_hex(RG_COLOR_BG6), 0);
    lv_obj_set_style_bg_opa(v->left_bar, RG_OPA_BG6, 0);

    /* 2. 右竖边条 */
    v->right_bar = rg_panel_create(lv_layer_top());
    lv_obj_set_size(v->right_bar, side_w, st->canvas_h);
    lv_obj_align(v->right_bar, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(v->right_bar, lv_color_hex(RG_COLOR_BG6), 0);
    lv_obj_set_style_bg_opa(v->right_bar, RG_OPA_BG6, 0);

    for(int i = 0; i < 6; i++) {
        lv_obj_t * parent = (i < 3) ? v->left_bar : v->right_bar;
        v->key_images[i] = lv_image_create(parent);
        lv_image_set_src(v->key_images[i], k_key_release_imgs[i]);
        lv_obj_align(v->key_images[i], LV_ALIGN_TOP_MID, 0, k_key_ys[i % 3]);

        v->key_labels[i] = lv_label_create(v->key_images[i]);
        lv_obj_center(v->key_labels[i]);
        lv_label_set_text(v->key_labels[i], k_key_texts[i]);
        lv_obj_set_style_text_font(v->key_labels[i], rg_fonts()->inter_medium_24, 0);
        lv_obj_set_style_text_color(v->key_labels[i], lv_color_hex(RG_COLOR_TEXT1), 0);
    }

    /* 3. 底部 48px 横条 */
    v->bottom_bar = rg_panel_create(lv_layer_top());
    lv_obj_set_size(v->bottom_bar, st->canvas_w, RG_FRAME_BOTTOM_H);
    lv_obj_align(v->bottom_bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(v->bottom_bar, lv_color_hex(RG_COLOR_BG6), 0);
    lv_obj_set_style_bg_opa(v->bottom_bar, RG_OPA_BOTTOM_BAR, 0);

    /* 底条 6 图标按 162px 步进水平均布（x=56, 218, 380, 542, 704, 866） */
    v->ptz_up = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->ptz_up, IMAGES_PATH "terUpRelease.png");
    lv_obj_align(v->ptz_up, LV_ALIGN_LEFT_MID, 56, 0);

    v->ptz_down = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->ptz_down, IMAGES_PATH "terDownRelease.png");
    lv_obj_align(v->ptz_down, LV_ALIGN_LEFT_MID, 218, 0);

    v->oled_left = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->oled_left, IMAGES_PATH "status1.png");
    lv_obj_align(v->oled_left, LV_ALIGN_LEFT_MID, 380, 0);

    v->oled_right = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->oled_right, IMAGES_PATH "status1.png");
    lv_obj_align(v->oled_right, LV_ALIGN_LEFT_MID, 542, 0);

    v->ptz_left = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->ptz_left, IMAGES_PATH "terLeftRelease.png");
    lv_obj_align(v->ptz_left, LV_ALIGN_LEFT_MID, 704, 0);

    v->ptz_right = lv_image_create(v->bottom_bar);
    lv_image_set_src(v->ptz_right, IMAGES_PATH "terRightRelease.png");
    lv_obj_align(v->ptz_right, LV_ALIGN_LEFT_MID, 866, 0);
}

/* 三条 bar 在 layer_top 上不随任何 screen 级联删除，须逐一手动删 */
void rg_frame_bar_view_deinit(rg_frame_bar_view_t * v)
{
    if(v == NULL) return;
    if(v->left_bar != NULL) lv_obj_delete(v->left_bar);
    if(v->right_bar != NULL) lv_obj_delete(v->right_bar);
    if(v->bottom_bar != NULL) lv_obj_delete(v->bottom_bar);
    memset(v, 0, sizeof(*v));
}

/* 协议键码→边条图标下标映射（键码与图标序号不一致，须查表）：
 * 其中 0(+)/1(-)/4(M) 对应 product_descriptor.c 的 k_rg_ipc_slots（分别映到
 * UP/DOWN/ENTER 槽）；2(R)/3(P) 在 k_rg_ipc_slots 中为 NONE，6(X) 超出其表长，
 * 仅在非菜单态由此处刷边条图标。key_event 1=按下换 Press 图，其余一律按释放处理 */
void rg_frame_bar_set_key_status(rg_frame_bar_view_t * v, uint8_t key_code, uint8_t key_event)
{
    if(v == NULL || !v->enabled) return;
    int idx = -1;
    switch(key_code) {
    case 6U: idx = 0; break; /* X -> Image1 */
    case 3U: idx = 1; break; /* P -> Image2 */
    case 2U: idx = 2; break; /* R -> Image3 */
    case 0U: idx = 3; break; /* + -> Image4 */
    case 1U: idx = 4; break; /* - -> Image5 */
    case 4U: idx = 5; break; /* M -> Image6 */
    default: return;
    }
    if(v->key_images[idx] != NULL) {
        lv_image_set_src(v->key_images[idx],
                         (key_event == 1U) ? k_key_press_imgs[idx] : k_key_release_imgs[idx]);
    }
}

void rg_frame_bar_set_gimbal_status(rg_frame_bar_view_t * v, uint8_t direction, uint8_t state)
{
    if(v == NULL || !v->enabled) return;
    bool pressed = (state == 1U);
    switch(direction) {
    case 0U:
        if(v->ptz_up != NULL)
            lv_image_set_src(v->ptz_up, pressed ? IMAGES_PATH "terUpPress.png" : IMAGES_PATH "terUpRelease.png");
        break;
    case 1U:
        if(v->ptz_down != NULL)
            lv_image_set_src(v->ptz_down, pressed ? IMAGES_PATH "terDownPress.png" : IMAGES_PATH "terDownRelease.png");
        break;
    case 2U:
        if(v->ptz_left != NULL)
            lv_image_set_src(v->ptz_left, pressed ? IMAGES_PATH "terLeftPress.png" : IMAGES_PATH "terLeftRelease.png");
        break;
    case 3U:
        if(v->ptz_right != NULL)
            lv_image_set_src(v->ptz_right, pressed ? IMAGES_PATH "terRightPress.png" : IMAGES_PATH "terRightRelease.png");
        break;
    default:
        break;
    }
}

void rg_frame_bar_set_oled_status(rg_frame_bar_view_t * v, uint8_t state)
{
    if(v == NULL || !v->enabled) return;
    const char * src = (state == 1U) ? IMAGES_PATH "status2.png" : IMAGES_PATH "status1.png";
    if(v->oled_left != NULL) lv_image_set_src(v->oled_left, src);
    if(v->oled_right != NULL) lv_image_set_src(v->oled_right, src);
}
