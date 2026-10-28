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

/* TJPGD 用于把缩略图整图解码到内存，再做精确缩放。 */
#include "tjpgd.h"

#define PB_DECODE_WORKBUF 4096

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

    /*
     * 上下箭头用透明度控制显隐，不能用 lv_obj_set_hidden()。
     * root 是 LV_SIZE_CONTENT 的 COLUMN flex 容器：hidden 的对象不占位，
     * 显示箭头后 root 会变高，父级 flex 重新居中，整行看起来向下跳。
     * 保持占位 + opa 0 可以让 row 的高度自始至终不变。
     */
    spin->up = lv_image_create(spin->root);
    lv_image_set_src(spin->up, IMAGES_PATH "imageup.png");
    lv_obj_set_style_opa(spin->up, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* 箭头显示时与聚焦态同色（青），recolor 只换 RGB，保留原 alpha 形状。 */
    lv_obj_set_style_image_recolor(spin->up, lv_color_hex(PB_COLOR_ACCENT),
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor_opa(spin->up, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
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
    lv_obj_set_style_opa(spin->down, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor(spin->down, lv_color_hex(PB_COLOR_ACCENT),
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor_opa(spin->down, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_clickable(spin->down, false);

    spin_apply_style(spin);
    lv_obj_add_event_cb(spin->value, spin_event_cb, LV_EVENT_ALL, spin);
    return spin;
}

void pb_spin_set_editing(pb_spin_t * spin, bool editing)
{
    if(spin == NULL) return;
    /* 用 opa 而非 hidden：两者始终占位，避免父级 flex 重新居中导致整行跳动。 */
    lv_opa_t opa = editing ? LV_OPA_COVER : LV_OPA_TRANSP;
    lv_obj_set_style_opa(spin->up, opa, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_opa(spin->down, opa, LV_PART_MAIN | LV_STATE_DEFAULT);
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

/* 卡片尺寸定义在 playback_model.h（布局层也要用），这里只做别名。 */
#define PB_THUMB_W PB_THUMB_CARD_W
#define PB_THUMB_H PB_THUMB_CARD_TOTAL_H
#define PB_THUMB_CARD_H PB_THUMB_CARD_IMG_H

/* Figma 原尺寸，用于把子元素坐标按比例映射到缩放后的卡片上。 */
#define PB_THUMB_SRC_W 340
#define PB_THUMB_SRC_H 228
#define PB_THUMB_SRC_CARD_H 192
#define PB_THUMB_SRC_ICON 64

/* 等比缩放系数（整数运算：坐标 * PB_THUMB_W / PB_THUMB_SRC_W）。 */
#define PB_THUMB_SCALE_X(v) ((v) * PB_THUMB_W / PB_THUMB_SRC_W)
#define PB_THUMB_SCALE_Y(v) ((v) * PB_THUMB_H / PB_THUMB_SRC_H)

static void thumb_apply_state(pb_thumb_t * thumb, bool focused)
{
    if(thumb == NULL || thumb->card == NULL) return;

    uint32_t border = focused ? PB_COLOR_ACCENT : PB_COLOR_LINE;
    lv_obj_set_style_border_color(thumb->card, lv_color_hex(border), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(thumb->card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 卡片下方文件名与右下角时长跟随卡片焦点一起变色。 */
    uint32_t text_color = focused ? PB_COLOR_ACCENT : PB_COLOR_TEXT;

    if(thumb->caption != NULL) {
        lv_obj_set_style_text_color(thumb->caption, lv_color_hex(text_color), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(thumb->caption, lv_color_hex(text_color), LV_PART_MAIN | LV_STATE_FOCUSED);
    }

    if(thumb->duration != NULL) {
        lv_obj_set_style_text_color(thumb->duration, lv_color_hex(text_color), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(thumb->duration, lv_color_hex(text_color), LV_PART_MAIN | LV_STATE_FOCUSED);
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

/* ------------------------------------------------------------------ */
/* 缩略图整图解码                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    lv_fs_file_t file;
    uint8_t * buffer;      /* RGB888 整图缓冲 */
    uint32_t width;
    uint32_t height;
} pb_jpeg_t;

static size_t jpeg_input(JDEC * jd, uint8_t * buff, size_t nbyte)
{
    pb_jpeg_t * ctx = (pb_jpeg_t *)jd->device;
    if(ctx == NULL) return 0;

    if(buff != NULL) {
        uint32_t read = 0;
        if(lv_fs_read(&ctx->file, buff, (uint32_t)nbyte, &read) != LV_FS_RES_OK) {
            return 0;
        }
        return read;
    }

    /* buff == NULL 表示跳过 nbyte 字节 */
    return lv_fs_seek(&ctx->file, (uint32_t)nbyte, LV_FS_SEEK_CUR) == LV_FS_RES_OK ? nbyte : 0;
}

static int jpeg_output(JDEC * jd, void * bitmap, JRECT * rect)
{
    pb_jpeg_t * ctx = (pb_jpeg_t *)jd->device;
    if(ctx == NULL || ctx->buffer == NULL || bitmap == NULL) return 0;

    const uint32_t bpp = 3; /* JD_FORMAT 0 = RGB888 */
    const uint8_t * src = (const uint8_t *)bitmap;
    uint32_t rect_w = (uint32_t)(rect->right - rect->left + 1);

    for(uint32_t y = rect->top; y <= rect->bottom; y++) {
        if(y >= ctx->height) break;

        uint32_t row_offset = y * ctx->width;
        for(uint32_t i = 0; i < rect_w; i++) {
            uint32_t x = rect->left + i;
            if(x >= ctx->width) break;

            uint8_t * dst = ctx->buffer + (row_offset + x) * bpp;
            dst[0] = src[i * bpp + 0];
            dst[1] = src[i * bpp + 1];
            dst[2] = src[i * bpp + 2];
        }
        src += rect_w * bpp;
    }
    return 1;
}

/*
 * 把 JPEG 整图解码到 RGB888 缓冲。
 * 与 LVGL 内置 TJPGD 解码器不同，这里走 jd_decomp() 一次性解出完整图像，
 * 因此之后可以自由缩放/裁切，不会出现 "Partially decoded" 警告。
 */
static bool jpeg_decode_full(const char * path, pb_jpeg_t * ctx)
{
    if(path == NULL || ctx == NULL) return false;

    memset(ctx, 0, sizeof(*ctx));

    if(lv_fs_open(&ctx->file, path, LV_FS_MODE_RD) != LV_FS_RES_OK) {
        return false;
    }

    uint8_t * workbuf = lv_malloc(PB_DECODE_WORKBUF);
    JDEC * jd = lv_malloc(sizeof(JDEC));
    if(workbuf == NULL || jd == NULL) {
        lv_free(workbuf);
        lv_free(jd);
        lv_fs_close(&ctx->file);
        return false;
    }

    bool ok = false;
    JRESULT rc = jd_prepare(jd, jpeg_input, workbuf, PB_DECODE_WORKBUF, ctx);
    if(rc == JDR_OK) {
        ctx->width = jd->width;
        ctx->height = jd->height;

        uint32_t size = ctx->width * ctx->height * 3;
        ctx->buffer = lv_malloc(size);
        if(ctx->buffer != NULL) {
            rc = jd_decomp(jd, jpeg_output, 0);
            if(rc == JDR_OK) {
                ok = true;
            } else {
                LV_LOG_WARN("[PLAYBACK] jd_decomp failed rc:%d", (int)rc);
            }
        }
    } else {
        LV_LOG_WARN("[PLAYBACK] jd_prepare failed rc:%d", (int)rc);
    }

    lv_free(workbuf);
    lv_free(jd);
    lv_fs_close(&ctx->file);

    if(!ok) {
        lv_free(ctx->buffer);
        ctx->buffer = NULL;
    }
    return ok;
}

static void jpeg_release(pb_thumb_t * thumb)
{
    if(thumb == NULL) return;
    if(thumb->image_data != NULL) {
        lv_free(thumb->image_data);
        thumb->image_data = NULL;
    }
    memset(&thumb->image, 0, sizeof(thumb->image));
    if(thumb->thumb != NULL) lv_obj_set_hidden(thumb->thumb, true);
}

/*
 * 加载缩略图：解码到内存后交给 LVGL 作为内存图像源。
 * LVGL 对内存图像可以正常做 STRETCH 缩放，因此能做到精确 184x105。
 */
static bool thumb_load_image(pb_thumb_t * thumb, const char * path)
{
    if(thumb == NULL || thumb->thumb == NULL) return false;
    if(path == NULL || path[0] == '\0') return false;

    jpeg_release(thumb);

    pb_jpeg_t ctx;
    if(!jpeg_decode_full(path, &ctx)) return false;

    thumb->image_data = ctx.buffer;
    thumb->image.header.magic = LV_IMAGE_HEADER_MAGIC;
    thumb->image.header.cf = LV_COLOR_FORMAT_RGB888;
    thumb->image.header.w = ctx.width;
    thumb->image.header.h = ctx.height;
    thumb->image.header.stride = ctx.width * 3;
    thumb->image.data_size = ctx.width * ctx.height * 3;
    thumb->image.data = ctx.buffer;

    lv_image_set_src(thumb->thumb, &thumb->image);
    lv_obj_set_hidden(thumb->thumb, false);
    return true;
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
    /* COVER 模式下图片会溢出卡片，必须裁切：
     * clip_corner 让裁切边界跟随 8px 圆角。 */
    lv_obj_set_overflow_visible(thumb->card, false);
    lv_obj_set_style_clip_corner(thumb->card, true, LV_PART_MAIN | LV_STATE_DEFAULT);

    /*
     * 缩略图铺满整张卡片（184x105），保持原始宽高比。
     *
     * LV_IMAGE_ALIGN_COVER：等比放大到覆盖整个控件区域，多余部分溢出；
     * 溢出像素由卡片上的 clip_corner 裁掉，因此不会变形也不会露白边。
     * （STRETCH 会把 X/Y 独立拉伸，非 16:9 的图会明显形变。）
     *
     * 没有图片时保持隐藏，露出卡片的 0x122128 背景，不使用占位图。
     */
    thumb->thumb = lv_image_create(thumb->card);
    lv_obj_set_size(thumb->thumb, PB_THUMB_W, PB_THUMB_CARD_H);
    lv_obj_set_pos(thumb->thumb, 0, 0);
    lv_image_set_inner_align(thumb->thumb, LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(thumb->thumb, false);
    lv_obj_set_hidden(thumb->thumb, true);

    /*
     * 卡片下方一行：完整文件名原样显示（原来显示格式化后的时间）。
     *
     * 文件名长度不可控（协议允许到 33 字节），所以整行宽度都给它：
     * 显式设宽度 + LV_LABEL_LONG_MODE_CLIP，超宽时按字符裁切而不是换行，
     * 保证卡片高度不被撑开、也不会溢出到相邻卡片。
     */
    thumb->caption = lv_label_create(thumb->root);
    lv_obj_set_pos(thumb->caption, 0, PB_THUMB_SCALE_Y(196));
    lv_obj_set_width(thumb->caption, PB_THUMB_W);
    lv_label_set_long_mode(thumb->caption, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(thumb->caption, ui_font_WebnarRegular13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(thumb->caption, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(thumb->caption, 204, LV_PART_MAIN | LV_STATE_DEFAULT);

    /*
     * 时长叠在缩略图右下角。
     *
     * 图片区就是 card 的内部区域，所以 duration 挂在 card 上、贴 BOTTOM_RIGHT，
     * 随卡片边界自动定位，不用按 Figma 坐标换算。
     * 宽度交给 LV_SIZE_CONTENT 自适应：时长文本长度可变（00:01:08 / 12:30:00），
     * 固定宽度在窄卡片上会裁掉前导 0。
     *
     * 底框透明，只显示白色文字：不加底色、不加内边距，文字直接压在图片上。
     */
    lv_coord_t badge_pad = (PB_THUMB_W * 6 + 96) / 192;
    thumb->duration = lv_label_create(thumb->card);
    lv_obj_set_size(thumb->duration, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(thumb->duration, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(thumb->duration, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(thumb->duration, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(thumb->duration, LV_ALIGN_BOTTOM_RIGHT, -badge_pad, -badge_pad);
    lv_label_set_long_mode(thumb->duration, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(thumb->duration, ui_font_WebnarRegular13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(thumb->duration, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);

    thumb_apply_state(thumb, false);
    lv_obj_add_event_cb(thumb->root, thumb_event_cb, LV_EVENT_ALL, thumb);
    return thumb;
}

void pb_thumb_set(pb_thumb_t * thumb,
                  const char * image_path,
                  const char * duration,
                  const char * file,
                  uint8_t media_type)
{
    if(thumb == NULL) return;

    if(file != NULL) {
        lv_snprintf(thumb->file, sizeof(thumb->file), "%s", file);
    } else {
        thumb->file[0] = '\0';
    }

    if(thumb->thumb != NULL) {
        if(image_path != NULL && image_path[0] != '\0') {
            /* 走整图解码路径，保证 COVER 等比缩放生效。 */
            if(!thumb_load_image(thumb, image_path)) {
                /* 解码失败：退回文件源，至少能显示（可能不缩放）。 */
                lv_image_set_src(thumb->thumb, image_path);
                lv_obj_set_hidden(thumb->thumb, false);
            }
        } else {
            /* 无缩略图：不显示占位图，直接露出卡片背景色。 */
            jpeg_release(thumb);
        }
    }

    /*
     * 照片没有时长，直接隐藏该标签（而不是显示 00:00:00）。
     * 视频/音频保留，音频同样有时长。
     */
    if(thumb->duration != NULL) {
        if(media_type == PB_MEDIA_PHOTO) {
            lv_label_set_text(thumb->duration, "");
            lv_obj_set_hidden(thumb->duration, true);
        } else {
            lv_label_set_text(thumb->duration, duration != NULL ? duration : "");
            lv_obj_set_hidden(thumb->duration, false);
        }
    }

    /* 卡片下方一行显示完整文件名原样（时间已不再展示）。 */
    if(thumb->caption != NULL) lv_label_set_text(thumb->caption, thumb->file);
}

void pb_thumb_free(pb_thumb_t * thumb)
{
    if(thumb == NULL) return;

    /* 先解除图像源引用，再释放解码缓冲，避免 LVGL 访问已释放内存。 */
    if(thumb->thumb != NULL && lv_obj_is_valid(thumb->thumb)) {
        lv_image_set_src(thumb->thumb, NULL);
    }
    jpeg_release(thumb);
    lv_free(thumb);
}

void pb_thumb_destroy(pb_thumb_t * thumb)
{
    if(thumb == NULL) return;

    lv_obj_t * root = thumb->root;
    thumb->root = NULL;
    thumb->thumb = NULL;
    thumb->card = NULL;
    thumb->duration = NULL;
    thumb->caption = NULL;

    pb_thumb_free(thumb);

    if(root != NULL) {
        lv_obj_del(root);
    }
}
