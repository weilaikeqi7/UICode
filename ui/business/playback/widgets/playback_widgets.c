//
// 播放列表页 —— 控件实现
//
// 视觉规格来自 Figma 设计稿（1024x768）：
//   按钮   深底 #122128 + 1px 边框；聚焦青框 #2EEEFC + 青字，失焦浅框 #316671 + 白字
//   步进   28px 高方格，聚焦青框青字，失焦浅框白字；调整态显示上下箭头
//   列表行 984x46，底部 1px 分隔线；聚焦 40% 靛蓝底 + 青字，失焦无底 + 白字
//

#include "playback_widgets.h"
#include "ui.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* 通用                                                                */
/* ------------------------------------------------------------------ */

void pb_obj_set_focusable(lv_obj_t * obj, bool focusable)
{
    if(obj == NULL) return;
    lv_obj_set_clickable(obj, focusable);
}

/* ------------------------------------------------------------------ */
/* 按钮                                                                */
/* ------------------------------------------------------------------ */

static void button_apply_border(pb_button_t * btn)
{
    if(btn == NULL || btn->root == NULL) return;

    bool focused = lv_obj_has_state(btn->root, LV_STATE_FOCUSED);
    bool accent_border = focused || btn->highlighted;
    uint32_t border = accent_border ? PB_COLOR_ACCENT : PB_COLOR_LINE;
    /* 模式按钮的激活态只影响边框；文字只跟随焦点。 */
    uint32_t text = focused ? PB_COLOR_ACCENT : PB_COLOR_TEXT;

    lv_obj_set_style_border_color(btn->root, lv_color_hex(border), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(btn->root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    if(btn->label != NULL) {
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(btn->label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        /* 覆盖组件默认的聚焦文字色 */
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_text_opa(btn->label, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    }
}

static void button_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    pb_button_t * btn = lv_event_get_user_data(e);

    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        button_apply_border(btn);
    }
}

pb_button_t * pb_button_create(lv_obj_t * parent, const char * text, uint16_t width, uint16_t height)
{
    if(parent == NULL) return NULL;

    pb_button_t * btn = lv_malloc(sizeof(*btn));
    if(btn == NULL) return NULL;
    memset(btn, 0, sizeof(*btn));

    btn->root = lv_obj_create(parent);
    lv_obj_set_size(btn->root, width, height);
    lv_obj_set_scrollable(btn->root, false);
    lv_obj_set_style_radius(btn->root, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(PB_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn->root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn->root, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(btn->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    btn->label = lv_label_create(btn->root);
    lv_obj_set_align(btn->label, LV_ALIGN_CENTER);
    lv_label_set_text(btn->label, text != NULL ? text : "");
    lv_obj_set_style_text_font(btn->label, ui_font_WebnarRegular20, LV_PART_MAIN | LV_STATE_DEFAULT);

    button_apply_border(btn);
    lv_obj_add_event_cb(btn->root, button_event_cb, LV_EVENT_ALL, btn);
    return btn;
}

void pb_button_set_highlighted(pb_button_t * btn, bool highlighted)
{
    if(btn == NULL) return;
    btn->highlighted = highlighted ? 1 : 0;
    button_apply_border(btn);
}

void pb_button_set_text(pb_button_t * btn, const char * text)
{
    if(btn == NULL || btn->label == NULL || text == NULL) return;
    lv_label_set_text(btn->label, text);
}

/* ------------------------------------------------------------------ */
/* 数值步进                                                            */
/* ------------------------------------------------------------------ */

static void spin_apply_style(pb_spin_t * spin)
{
    if(spin == NULL || spin->value == NULL) return;

    bool focused = lv_obj_has_state(spin->value, LV_STATE_FOCUSED);
    uint32_t border = focused ? PB_COLOR_ACCENT : PB_COLOR_LINE;
    uint32_t text = focused ? PB_COLOR_ACCENT : PB_COLOR_TEXT;

    lv_obj_set_style_border_color(spin->value, lv_color_hex(border), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(spin->value, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(spin->value, lv_color_hex(text), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(spin->value, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(spin->value, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_opa(spin->value, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
}

static void spin_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    pb_spin_t * spin = lv_event_get_user_data(e);

    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        spin_apply_style(spin);
    }
}

pb_spin_t * pb_spin_create(lv_obj_t * parent, const char * value, uint16_t width, uint8_t field)
{
    if(parent == NULL) return NULL;

    pb_spin_t * spin = lv_malloc(sizeof(*spin));
    if(spin == NULL) return NULL;
    memset(spin, 0, sizeof(*spin));
    spin->field = field;

    /* 外层容器：列方向，容纳 箭头 + 数字 + 箭头 */
    spin->root = lv_obj_create(parent);
    lv_obj_set_size(spin->root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(spin->root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(spin->root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(spin->root, false);
    lv_obj_set_style_bg_opa(spin->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(spin->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(spin->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(spin->root, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

    spin->up = lv_image_create(spin->root);
    lv_image_set_src(spin->up, IMAGES_PATH "imageup.png");
    lv_obj_set_hidden(spin->up, true);
    lv_obj_set_clickable(spin->up, false);

    spin->value = lv_label_create(spin->root);
    lv_obj_set_width(spin->value, width);
    lv_obj_set_height(spin->value, 28);
    lv_label_set_text(spin->value, value != NULL ? value : "");
    lv_obj_set_style_text_align(spin->value, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(spin->value, ui_font_WebnarRegular15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(spin->value, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(spin->value, lv_color_hex(PB_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(spin->value, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(spin->value, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(spin->value, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    spin->down = lv_image_create(spin->root);
    lv_image_set_src(spin->down, IMAGES_PATH "imagedown.png");
    lv_obj_set_hidden(spin->down, true);
    lv_obj_set_clickable(spin->down, false);

    spin_apply_style(spin);
    lv_obj_add_event_cb(spin->value, spin_event_cb, LV_EVENT_ALL, spin);
    return spin;
}

void pb_spin_set_editing(pb_spin_t * spin, bool editing)
{
    if(spin == NULL) return;
    lv_obj_set_hidden(spin->up, !editing);
    lv_obj_set_hidden(spin->down, !editing);
}

bool pb_spin_is_editing(const pb_spin_t * spin)
{
    if(spin == NULL || spin->value == NULL) return false;
    return lv_obj_has_state(spin->value, LV_STATE_USER_1);
}

void pb_spin_set_text(pb_spin_t * spin, const char * text)
{
    if(spin == NULL || spin->value == NULL || text == NULL) return;
    lv_label_set_text(spin->value, text);
}

/* ------------------------------------------------------------------ */
/* 静态文本                                                            */
/* ------------------------------------------------------------------ */

lv_obj_t * pb_label_create(lv_obj_t * parent, const char * text, uint16_t width, bool accent)
{
    if(parent == NULL) return NULL;

    lv_obj_t * label = lv_label_create(parent);
    if(width > 0) lv_obj_set_width(label, width);
    lv_label_set_text(label, text != NULL ? text : "");
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(label, ui_font_WebnarRegular15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_hex(accent ? PB_COLOR_ACCENT : PB_COLOR_TEXT),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_clickable(label, false);
    return label;
}

/* ------------------------------------------------------------------ */
/* 列表行                                                              */
/* ------------------------------------------------------------------ */

static void list_row_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    pb_list_row_t * row = lv_event_get_user_data(e);
    if(row == NULL) return;

    if(code == LV_EVENT_FOCUSED) {
        /* 聚焦：40% 靛蓝底 + 四列青字 */
        lv_obj_set_style_bg_opa(row->root, 102, LV_PART_MAIN | LV_STATE_DEFAULT);
        for(uint32_t i = 0; i < 4; i++) {
            if(row->cells[i] == NULL) continue;
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(PB_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(PB_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
        }
    } else if(code == LV_EVENT_DEFOCUSED) {
        /* 失焦：无底色 + 四列白字 */
        lv_obj_set_style_bg_opa(row->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        for(uint32_t i = 0; i < 4; i++) {
            if(row->cells[i] == NULL) continue;
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_FOCUSED);
        }
    }
}

pb_list_row_t * pb_list_row_create(lv_obj_t * parent)
{
    if(parent == NULL) return NULL;

    pb_list_row_t * row = lv_malloc(sizeof(*row));
    if(row == NULL) return NULL;
    memset(row, 0, sizeof(*row));

    uint16_t column_count = 0;
    const pb_column_desc_t * columns = pb_model_columns(&column_count);
    if(column_count > 4) column_count = 4;

    row->root = lv_obj_create(parent);
    lv_obj_set_size(row->root, PB_LIST_W, PB_ROW_H);
    lv_obj_set_flex_flow(row->root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row->root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(row->root, false);
    lv_obj_set_style_radius(row->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(row->root, lv_color_hex(PB_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(row->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(row->root, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(row->root, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(row->root, lv_color_hex(PB_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(row->root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(row->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(row->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    for(uint16_t i = 0; i < column_count; i++) {
        lv_obj_t * cell = lv_label_create(row->root);
        lv_obj_set_width(cell, columns[i].width);
        lv_obj_set_height(cell, LV_SIZE_CONTENT);
        lv_label_set_text(cell, "");
        lv_obj_set_style_text_align(cell, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(cell, ui_font_WebnarRegular18, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(cell, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(cell, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_clickable(cell, false);
        row->cells[i] = cell;
    }

    lv_obj_add_event_cb(row->root, list_row_event_cb, LV_EVENT_ALL, row);
    return row;
}

void pb_list_row_set(pb_list_row_t * row, const char * file, const char * size, const char * duration, const char * time)
{
    if(row == NULL) return;

    /* 完整文件名单独保存，界面展示用同一份（LVGL 会按列宽裁剪显示）。 */
    if(file != NULL) {
        size_t len = strlen(file);
        if(len >= sizeof(row->file)) len = sizeof(row->file) - 1;
        memcpy(row->file, file, len);
        row->file[len] = '\0';
    } else {
        row->file[0] = '\0';
    }

    if(row->cells[0] != NULL) lv_label_set_text(row->cells[0], row->file);
    if(row->cells[1] != NULL) lv_label_set_text(row->cells[1], size != NULL ? size : "");
    if(row->cells[2] != NULL) lv_label_set_text(row->cells[2], duration != NULL ? duration : "");
    if(row->cells[3] != NULL) lv_label_set_text(row->cells[3], time != NULL ? time : "");
}

/* ------------------------------------------------------------------ */
/* 列表表头                                                            */
/* ------------------------------------------------------------------ */

lv_obj_t * pb_list_header_create(lv_obj_t * parent)
{
    if(parent == NULL) return NULL;

    uint16_t column_count = 0;
    const pb_column_desc_t * columns = pb_model_columns(&column_count);
    if(column_count > 4) column_count = 4;

    lv_obj_t * header = lv_obj_create(parent);
    lv_obj_set_size(header, PB_LIST_W, PB_HEADER_H);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(header, false);
    lv_obj_set_style_radius(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(header, lv_color_hex(PB_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(header, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(header, lv_color_hex(PB_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    for(uint16_t i = 0; i < column_count; i++) {
        lv_obj_t * cell = lv_label_create(header);
        lv_obj_set_width(cell, columns[i].width);
        lv_obj_set_height(cell, LV_SIZE_CONTENT);
        lv_label_set_text(cell, columns[i].title);
        lv_obj_set_style_text_align(cell, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(cell,
                                   columns[i].is_medium ? ui_font_WebnarMedium18 : ui_font_WebnarRegular18,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(cell, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(cell, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_clickable(cell, false);
    }

    return header;
}

/* ------------------------------------------------------------------ */
/* 缩略图卡片                                                          */
/* ------------------------------------------------------------------ */

#define PB_THUMB_W 184
#define PB_THUMB_H 129
#define PB_THUMB_CARD_H 105

static void thumb_apply_state(pb_thumb_t * thumb, bool focused)
{
    if(thumb == NULL || thumb->card == NULL) return;

    uint32_t border = focused ? PB_COLOR_ACCENT : PB_COLOR_LINE;
    lv_obj_set_style_border_color(thumb->card, lv_color_hex(border), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(thumb->card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    if(thumb->date != NULL) {
        uint32_t date_color = focused ? PB_COLOR_ACCENT : PB_COLOR_TEXT;
        lv_obj_set_style_text_color(thumb->date, lv_color_hex(date_color), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(thumb->date, lv_color_hex(date_color), LV_PART_MAIN | LV_STATE_FOCUSED);
    }
}

static void thumb_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    pb_thumb_t * thumb = lv_event_get_user_data(e);
    if(thumb == NULL) return;

    if(code == LV_EVENT_FOCUSED) {
        thumb_apply_state(thumb, true);
    } else if(code == LV_EVENT_DEFOCUSED) {
        thumb_apply_state(thumb, false);
    }
}

pb_thumb_t * pb_thumb_create(lv_obj_t * parent)
{
    if(parent == NULL) return NULL;

    pb_thumb_t * thumb = lv_malloc(sizeof(*thumb));
    if(thumb == NULL) return NULL;
    memset(thumb, 0, sizeof(*thumb));

    thumb->root = lv_obj_create(parent);
    lv_obj_set_size(thumb->root, PB_THUMB_W, PB_THUMB_H);
    lv_obj_set_scrollable(thumb->root, false);
    lv_obj_set_style_bg_opa(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    thumb->card = lv_obj_create(thumb->root);
    lv_obj_set_size(thumb->card, PB_THUMB_W, PB_THUMB_CARD_H);
    lv_obj_set_pos(thumb->card, 0, 0);
    lv_obj_set_scrollable(thumb->card, false);
    lv_obj_set_style_radius(thumb->card, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(thumb->card, lv_color_hex(PB_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(thumb->card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(thumb->card, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(thumb->card, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* 裁掉超出圆角的图片像素，保证缩略图不溢出卡片。 */
    lv_obj_set_style_clip_corner(thumb->card, true, LV_PART_MAIN | LV_STATE_DEFAULT);

    /*
     * 缩略图铺满整张卡片（184x105）。
     * LV_IMAGE_ALIGN_STRETCH 会把图像 X/Y 独立缩放到控件区域，
     * 因此任意比例的源图都能精确填满 184x105。
     * 没有图片时保持隐藏，露出卡片的 0x122128 背景，不使用占位图。
     */
    thumb->thumb = lv_image_create(thumb->card);
    lv_obj_set_size(thumb->thumb, PB_THUMB_W, PB_THUMB_CARD_H);
    lv_obj_set_pos(thumb->thumb, 0, 0);
    lv_image_set_inner_align(thumb->thumb, LV_IMAGE_ALIGN_STRETCH);
    lv_obj_set_clickable(thumb->thumb, false);
    lv_obj_set_hidden(thumb->thumb, true);

    /* 时长叠加在图片右下角（位于卡片内，避免被图片覆盖）。 */
    thumb->duration = lv_label_create(thumb->card);
    lv_obj_set_pos(thumb->duration, 119, 81);
    lv_obj_set_style_text_font(thumb->duration, ui_font_WebnarRegular15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(thumb->duration, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(thumb->duration, 204, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(thumb->duration, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_move_foreground(thumb->duration);

    /* 卡片下方日期 */
    thumb->date = lv_label_create(thumb->root);
    lv_obj_set_pos(thumb->date, 0, 107);
    lv_obj_set_style_text_font(thumb->date, ui_font_WebnarRegular18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(thumb->date, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(thumb->date, 204, LV_PART_MAIN | LV_STATE_DEFAULT);

    thumb_apply_state(thumb, false);
    lv_obj_add_event_cb(thumb->root, thumb_event_cb, LV_EVENT_ALL, thumb);
    return thumb;
}

void pb_thumb_set(pb_thumb_t * thumb,
                  const char * image_path,
                  const char * duration,
                  const char * date,
                  const char * file)
{
    if(thumb == NULL) return;

    if(file != NULL) {
        lv_snprintf(thumb->file, sizeof(thumb->file), "%s", file);
    } else {
        thumb->file[0] = '\0';
    }

    if(thumb->thumb != NULL) {
        if(image_path != NULL && image_path[0] != '\0') {
            lv_image_set_src(thumb->thumb, image_path);
            lv_obj_set_hidden(thumb->thumb, false);
            /* 图片在时长标签之下，重新置顶时长保证可读。 */
            if(thumb->duration != NULL) lv_obj_move_foreground(thumb->duration);
        } else {
            /* 无缩略图：不显示占位图，直接露出卡片背景色。 */
            lv_obj_set_hidden(thumb->thumb, true);
        }
    }

    if(thumb->duration != NULL) lv_label_set_text(thumb->duration, duration != NULL ? duration : "");
    if(thumb->date != NULL) lv_label_set_text(thumb->date, date != NULL ? date : "");
}
