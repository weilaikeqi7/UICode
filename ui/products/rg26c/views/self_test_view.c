/*
 * self_test_view.c —— 自检面板实现：一次性建 7 行，之后只换状态文本/颜色。
 * 中文文案即 i18n 源语言键，经 ui_i18n_tr 查表翻译。
 */
#include "ui/products/rg26c/views/self_test_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/components.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <string.h>

static const char * const k_self_icons[RG_SELF_TEST_ITEMS] = {
    IMAGES_PATH "selfItem1.png",
    IMAGES_PATH "selfItem2.png",
    IMAGES_PATH "selfItem3.png",
    IMAGES_PATH "selfItem4.png",
    IMAGES_PATH "selfItem5.png",
    IMAGES_PATH "selfItem6.png",
    IMAGES_PATH "selfItem7.png",
};

/* 7 项顺序必须与协议 selfItem[7] 严格一致；下标 2（存储卡）在 on_self_test 中联动 OSD 存储卡图标 */
static const char * const k_self_names[RG_SELF_TEST_ITEMS] = {
    "visible",
    "infrared",
    "storageCard",
    "WIFI",       /* 设备专有名词，四语言通用，无规范 i18n key；text() 缺失时原样返回 */
    "rangefinder",
    "compass",
    "gnss",
};

/* 状态文案表：下标即协议状态值 0/1/2 */
static const char * const k_self_states[3] = {
    "tipSelfTesting",
    "normal",
    "abnormal",
};

/* 建自检屏：透明底 + 居中面板；确定按钮初始隐藏，
 * 由 ipc/rg_ipc_bridge.c（on_self_test）在自检结束且有异常时点亮并入焦点组
 * （menu_ctrl.c 仅负责确认键回调与退出收尾） */
void rg_self_test_view_init(rg_self_test_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));

    v->screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->screen, false);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->screen, 0, 0);

    v->page = rg_page_root_create(v->screen, st->canvas_w, st->content_h);

    v->panel = rg_panel_create(v->page);
    lv_obj_set_size(v->panel, RG_SELF_PANEL_W, LV_SIZE_CONTENT);
    lv_obj_center(v->panel);
    lv_obj_set_flex_flow(v->panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_radius(v->panel, 4, 0);
    lv_obj_set_style_bg_color(v->panel, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->panel, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->panel, 1, 0);
    lv_obj_set_style_border_color(v->panel, lv_color_hex(RG_COLOR_BORDER2), 0);

    v->title_box = rg_panel_create(v->panel);
    lv_obj_set_size(v->title_box, lv_pct(100), RG_SELF_HEADER_H);
    lv_obj_set_style_bg_color(v->title_box, lv_color_hex(RG_COLOR_BG3), 0);
    lv_obj_set_style_bg_opa(v->title_box, RG_OPA_BG3, 0);

    v->title_label = lv_label_create(v->title_box);
    lv_obj_center(v->title_label);
    lv_obj_set_style_text_font(v->title_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->title_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->title_label, ui_i18n_text("information"));

    v->items_box = rg_panel_create(v->panel);
    lv_obj_set_size(v->items_box, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(v->items_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(v->items_box, RG_SELF_ITEM_PAD, 0);
    lv_obj_set_style_pad_row(v->items_box, RG_SELF_ITEM_GAP, 0);

    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        v->rows[i] = rg_panel_create(v->items_box);
        lv_obj_set_size(v->rows[i], lv_pct(100), RG_SELF_ITEM_H);

        lv_obj_t * icon = lv_image_create(v->rows[i]);
        lv_image_set_src(icon, k_self_icons[i]);
        lv_obj_align(icon, LV_ALIGN_LEFT_MID, 0, 0);

        v->name_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_align(v->name_labels[i], LV_ALIGN_LEFT_MID, RG_SELF_ITEM_NAME_X, 0);
        lv_obj_set_style_text_font(v->name_labels[i], rg_fonts()->misans_medium_16, 0);
        lv_obj_set_style_text_color(v->name_labels[i], lv_color_hex(RG_COLOR_TEXT1), 0);
        lv_label_set_text(v->name_labels[i], ui_i18n_text(k_self_names[i]));

        v->state_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_align(v->state_labels[i], LV_ALIGN_RIGHT_MID, 0, 0);
        lv_obj_set_style_text_font(v->state_labels[i], rg_fonts()->misans_medium_16, 0);
        lv_obj_set_style_text_color(v->state_labels[i], lv_color_hex(RG_COLOR_TEXT1), 0);
        lv_label_set_text(v->state_labels[i], ui_i18n_text(k_self_states[0]));
    }

    /* confirm_box 容器直接作为焦点目标入焦点组并挂确认键回调（而非内部 confirm_label） */
    v->confirm_box = rg_panel_create(v->panel);
    lv_obj_set_size(v->confirm_box, lv_pct(100), RG_SELF_HEADER_H);
    lv_obj_set_hidden(v->confirm_box, true);

    v->confirm_label = lv_label_create(v->confirm_box);
    lv_obj_center(v->confirm_label);
    lv_obj_set_style_text_font(v->confirm_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->confirm_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(v->confirm_label, ui_i18n_text("confirm"));
}

void rg_self_test_view_deinit(rg_self_test_view_t * v)
{
    if(v == NULL) return;
    if(v->screen != NULL) {
        lv_obj_delete(v->screen);
        v->screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 刷新 7 项状态：越界值兜底按"正在自检"；异常(2)标红 */
void rg_self_test_view_apply_states(rg_self_test_view_t * v, const uint8_t states[RG_SELF_TEST_ITEMS])
{
    if(v == NULL || states == NULL) return;
    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        uint8_t s = (states[i] < 3U) ? states[i] : 0U;
        if(v->state_labels[i] == NULL) continue;
        lv_label_set_text(v->state_labels[i], ui_i18n_text(k_self_states[s]));
        lv_obj_set_style_text_color(v->state_labels[i],
                                    lv_color_hex(s == 2U ? RG_COLOR_ERROR_RED : RG_COLOR_TEXT1),
                                    0);
    }
}

void rg_self_test_view_relocalize(rg_self_test_view_t * v, const rg_state_t * st)
{
    if(v == NULL) return;
    bool rtl = ui_i18n_is_rtl();
    lv_base_dir_t dir = rtl ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR;

    if(v->title_label != NULL) {
        lv_obj_set_style_base_dir(v->title_label, dir, 0);
        lv_label_set_text(v->title_label, ui_i18n_text("information"));
    }
    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        if(v->name_labels[i] != NULL) {
            lv_obj_set_style_base_dir(v->name_labels[i], dir, 0);
            lv_label_set_text(v->name_labels[i], ui_i18n_text(k_self_names[i]));
        }
        if(v->state_labels[i] != NULL) {
            lv_obj_set_style_base_dir(v->state_labels[i], dir, 0);
        }
    }
    if(st != NULL) {
        rg_self_test_view_apply_states(v, st->self_test_items);
    }
    if(v->confirm_label != NULL) {
        lv_obj_set_style_base_dir(v->confirm_label, dir, 0);
        lv_label_set_text(v->confirm_label, ui_i18n_text("confirm"));
    }
}
