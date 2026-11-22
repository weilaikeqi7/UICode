/*
 * self_test_view.c —— BS7535 开机自检结果屏的 LVGL 构建/刷新实现。
 *
 * 界面构建：透明独立屏 + 居中 flex 纵排面板（标题 / 7 行结果 / Confirm）。
 * 状态刷新：bridge 的自检通知 → apply_states；本文件不读 IPC、不发 IPC。
 * 词条约定：k_self_names/k_self_states 存英文源串，兼作 i18n 查表 key，
 *           relocalize 时以源串重译并按 state 恢复结果。
 */
#include "ui/products/bs7535/views/self_test_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

/* 7 项外设图标，与 k_self_names 按下标一一对应 */
static const char * const k_self_icons[BS_SELF_TEST_ITEMS] = {
    IMAGES_PATH "selfItem1.png",
    IMAGES_PATH "selfItem2.png",
    IMAGES_PATH "selfItem3.png",
    IMAGES_PATH "selfItem4.png",
    IMAGES_PATH "selfItem5.png",
    IMAGES_PATH "selfItem6.png",
    IMAGES_PATH "selfItem7.png",
};

static const char * const k_self_names[BS_SELF_TEST_ITEMS] = {
    "Visible Light",
    "Infrared",
    "Memory Card",
    "WIFI",
    "Range Finder",
    "Electronic Compass",
    "Satellite Positioning",
};

/* 状态文案（英文源串=i18n key）：下标即协议状态值 0/1/2 */
static const char * const k_self_states[3] = {
    "Self-check in progress",
    "Normal",
    "Abnormal",
};

void bs_self_test_view_init(bs_self_test_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));

    /* 独立屏全透明：自检期间底层视频仍可见 */
    v->screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(BS_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->screen, 0, 0);

    v->panel = bs_panel_create(v->screen);
    lv_obj_set_align(v->panel, LV_ALIGN_CENTER);
    lv_obj_set_size(v->panel, BS_SELF_PANEL_W, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(v->panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(v->panel, 4, 0);
    lv_obj_set_style_border_width(v->panel, 1, 0);
    lv_obj_set_style_bg_color(v->panel, lv_color_hex(BS_COLOR_MENU_BG), 0);
    lv_obj_set_style_bg_opa(v->panel, BS_OPA_SELF_PANEL_BG, 0);
    lv_obj_set_style_border_color(v->panel, lv_color_hex(BS_COLOR_SELF_CYAN), 0);
    lv_obj_set_style_border_opa(v->panel, 255, 0);

    v->title = lv_label_create(v->panel);
    lv_obj_set_size(v->title, lv_pct(100), BS_SELF_HEADER_H);
    lv_obj_set_style_text_color(v->title, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->title, bs_fonts()->medium_15, 0);
    lv_obj_set_style_text_align(v->title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(v->title, 7, 0);
    lv_label_set_text(v->title, ui_i18n_tr_literal("Information"));

    v->items_box = bs_panel_create(v->panel);
    lv_obj_set_width(v->items_box, lv_pct(100));
    lv_obj_set_flex_flow(v->items_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->items_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(v->items_box, BS_SELF_ITEM_PAD, 0);
    lv_obj_set_style_pad_row(v->items_box, BS_SELF_ITEM_GAP, 0);

    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        v->rows[i] = bs_panel_create(v->items_box);
        lv_obj_set_size(v->rows[i], lv_pct(100), BS_SELF_ITEM_H);

        lv_obj_t * img = lv_image_create(v->rows[i]);
        lv_image_set_src(img, k_self_icons[i]);
        lv_obj_set_align(img, LV_ALIGN_LEFT_MID);

        v->name_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_set_size(v->name_labels[i], LV_SIZE_CONTENT, lv_pct(100));
        lv_obj_align(v->name_labels[i], LV_ALIGN_LEFT_MID, BS_SELF_ITEM_NAME_X, 0);
        lv_obj_set_style_text_color(v->name_labels[i], lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
        lv_obj_set_style_text_font(v->name_labels[i], bs_fonts()->medium_15, 0);
        lv_label_set_text(v->name_labels[i], ui_i18n_tr_literal(k_self_names[i]));

        v->state_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_set_size(v->state_labels[i], LV_SIZE_CONTENT, lv_pct(100));
        lv_obj_set_align(v->state_labels[i], LV_ALIGN_RIGHT_MID);
        lv_obj_set_style_text_color(v->state_labels[i], lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
        lv_obj_set_style_text_font(v->state_labels[i], bs_fonts()->medium_15, 0);
        lv_label_set_text(v->state_labels[i], ui_i18n_tr_literal(k_self_states[0]));
    }

    v->confirm_label = lv_label_create(v->panel);
    lv_obj_set_size(v->confirm_label, lv_pct(100), BS_SELF_HEADER_H);
    lv_obj_set_style_text_color(v->confirm_label, lv_color_hex(BS_COLOR_SELF_CYAN), 0);
    lv_obj_set_style_text_font(v->confirm_label, bs_fonts()->medium_15, 0);
    lv_obj_set_style_text_align(v->confirm_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(v->confirm_label, 7, 0);
    lv_label_set_text(v->confirm_label, ui_i18n_tr_literal("Confirm"));
    /* 默认隐藏：自检结束且存在异常项时才由 bridge 置显并压入弹窗栈 */
    lv_obj_set_hidden(v->confirm_label, true);

    /* 组装弹窗描述符：焦点组只含 Confirm，压栈后按键直达确认行 */
    v->popup.root = v->screen;
    v->popup.group = lv_group_create();
    if(v->popup.group != NULL) {
        lv_group_add_obj(v->popup.group, v->confirm_label);
    }
    v->popup.default_focus = v->confirm_label;
}

void bs_self_test_view_deinit(bs_self_test_view_t * v)
{
    if(v == NULL) return;
    /* 先删焦点组再删屏：组内对象随屏销毁，组本身需显式释放 */
    if(v->popup.group != NULL) {
        lv_group_delete(v->popup.group);
        v->popup.group = NULL;
    }
    if(v->screen != NULL) {
        lv_obj_delete(v->screen);
        v->screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 状态刷新：越界值兜底为"进行中"；仅异常(2)染红，其余白色。
 * 结果由 bridge 缓存于 state.self_test_items，供语言切换时恢复 */
void bs_self_test_view_apply_states(bs_self_test_view_t * v, const uint8_t states[BS_SELF_TEST_ITEMS])
{
    if(v == NULL || states == NULL) return;
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        uint8_t st = states[i] < 3U ? states[i] : 0U;
        if(v->state_labels[i] == NULL) continue;
        lv_label_set_text(v->state_labels[i], ui_i18n_tr_literal(k_self_states[st]));
        lv_obj_set_style_text_color(v->state_labels[i],
                                    lv_color_hex(st == 2U ? BS_COLOR_ERROR_RED : BS_COLOR_TEXT_WHITE),
                                    0);
    }
}

/* 语言切换：静态词条按英文源串重译；状态行复用 apply_states 从 state 恢复，
 * 避免重译把已出的自检结果抹回"进行中" */
void bs_self_test_view_relocalize(bs_self_test_view_t * v, const bs_state_t * st)
{
    if(v == NULL) return;
    if(v->title != NULL) {
        lv_label_set_text(v->title, ui_i18n_tr_literal("Information"));
    }
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        if(v->name_labels[i] != NULL) {
            lv_label_set_text(v->name_labels[i], ui_i18n_tr_literal(k_self_names[i]));
        }
    }
    if(st != NULL) {
        bs_self_test_view_apply_states(v, st->self_test_items);
    }
    if(v->confirm_label != NULL) {
        lv_label_set_text(v->confirm_label, ui_i18n_tr_literal("Confirm"));
    }
}
