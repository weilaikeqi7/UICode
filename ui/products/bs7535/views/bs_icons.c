/*
 * bs_icons.c —— LVGL 9 SW 绘制原语实现的 BS7535 矢量图标集。
 */
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <stdint.h>

/* 打包 icon_id (low byte)、level (byte 1) 到 user_data（纯指针整数转换免动态分配）；
 * 颜色存在 obj 的 style text_color 上，零额外内存分配且随 obj 销毁自动释放。 */
static uintptr_t pack_meta(bs_icon_id_t id, uint8_t level)
{
    return (uintptr_t)((uint32_t)id | ((uint32_t)level << 8));
}

static bs_icon_id_t unpack_id(const lv_obj_t * obj)
{
    return (bs_icon_id_t)((uintptr_t)lv_obj_get_user_data((lv_obj_t *)obj) & 0xFFU);
}

static uint8_t unpack_level(const lv_obj_t * obj)
{
    return (uint8_t)(((uintptr_t)lv_obj_get_user_data((lv_obj_t *)obj) >> 8) & 0xFFU);
}

static void draw_line(lv_layer_t * layer, float x1, float y1, float x2, float y2,
                      int32_t w, lv_color_t col)
{
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.p1.x = x1;
    dsc.p1.y = y1;
    dsc.p2.x = x2;
    dsc.p2.y = y2;
    dsc.width = w;
    dsc.color = col;
    dsc.opa = LV_OPA_COVER;
    dsc.round_start = 1;
    dsc.round_end = 1;
    lv_draw_line(layer, &dsc);
}

static void draw_rect(lv_layer_t * layer, int32_t x, int32_t y, int32_t w, int32_t h,
                      int32_t r, int32_t bw, lv_color_t border_col,
                      lv_color_t fill_col, lv_opa_t fill_opa)
{
    lv_area_t area = { x, y, x + w - 1, y + h - 1 };
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.radius = r;
    dsc.bg_color = fill_col;
    dsc.bg_opa = fill_opa;
    dsc.border_color = border_col;
    dsc.border_width = bw;
    dsc.border_opa = (bw > 0) ? LV_OPA_COVER : LV_OPA_TRANSP;
    lv_draw_rect(layer, &dsc, &area);
}

static void draw_circle_outline(lv_layer_t * layer, int32_t cx, int32_t cy,
                                uint16_t radius, int32_t w, lv_color_t col)
{
    lv_draw_arc_dsc_t dsc;
    lv_draw_arc_dsc_init(&dsc);
    dsc.center.x = cx;
    dsc.center.y = cy;
    dsc.radius = radius;
    dsc.start_angle = 0;
    dsc.end_angle = 360;
    dsc.width = w;
    dsc.color = col;
    dsc.opa = LV_OPA_COVER;
    lv_draw_arc(layer, &dsc);
}

static void draw_arc_seg(lv_layer_t * layer, int32_t cx, int32_t cy, uint16_t radius,
                         int32_t a1, int32_t a2, int32_t w, lv_color_t col)
{
    lv_draw_arc_dsc_t dsc;
    lv_draw_arc_dsc_init(&dsc);
    dsc.center.x = cx;
    dsc.center.y = cy;
    dsc.radius = radius;
    dsc.start_angle = a1;
    dsc.end_angle = a2;
    dsc.width = w;
    dsc.color = col;
    dsc.opa = LV_OPA_COVER;
    dsc.rounded = 1;
    lv_draw_arc(layer, &dsc);
}

static void on_icon_draw(lv_event_t * e)
{
    lv_obj_t * obj = lv_event_get_target_obj(e);
    lv_layer_t * layer = lv_event_get_layer(e);
    if(obj == NULL || layer == NULL) return;

    bs_icon_id_t id = unpack_id(obj);
    if(id == BS_ICON_NONE) return;

    lv_area_t c;
    lv_obj_get_coords(obj, &c);
    int32_t x = c.x1;
    int32_t y = c.y1;
    int32_t w = lv_area_get_width(&c);
    int32_t h = lv_area_get_height(&c);
    if(w <= 2 || h <= 2) return;

    int32_t cx = x + w / 2;
    int32_t cy = y + h / 2;
    int32_t s = (w < h) ? w : h;
    int32_t lw = (s >= 28) ? 2 : 2;
    lv_color_t col = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
    uint8_t lvl = unpack_level(obj);

    switch(id) {
        case BS_ICON_SD: {
            int32_t bx = x + w / 6;
            int32_t bw = (w * 2) / 3;
            int32_t by = y + h / 10;
            int32_t bh = (h * 4) / 5;
            draw_rect(layer, bx, by, bw, bh, 3, lw, col, col, LV_OPA_TRANSP);
            draw_line(layer, (float)(bx + bw / 3), (float)(by + 4),
                      (float)(bx + bw / 3), (float)(by + bh / 3), lw, col);
            draw_line(layer, (float)(bx + (bw * 2) / 3), (float)(by + 4),
                      (float)(bx + (bw * 2) / 3), (float)(by + bh / 3), lw, col);
            break;
        }
        case BS_ICON_BATTERY: {
            int32_t body_w = w - 6;
            int32_t body_h = (h * 7) / 10;
            int32_t by = y + (h - body_h) / 2;
            draw_rect(layer, x + 1, by, body_w, body_h, 3, lw, col, col, LV_OPA_TRANSP);
            draw_rect(layer, x + body_w + 1, cy - body_h / 4, 4, body_h / 2, 1, 0, col, col, LV_OPA_COVER);
            int32_t inner_max = body_w - 6;
            int32_t fill_w = (inner_max * (int32_t)lvl) / 100;
            if(fill_w < 2 && lvl > 0U) fill_w = 2;
            if(fill_w > 0) {
                lv_color_t fill_col = (lvl <= 15U) ? lv_color_hex(BS_COL_DANGER) : col;
                draw_rect(layer, x + 4, by + 3, fill_w, body_h - 6, 1, 0, fill_col, fill_col, LV_OPA_COVER);
            }
            break;
        }
        case BS_ICON_WIFI: {
            draw_rect(layer, cx - 2, y + h - 6, 4, 4, 2, 0, col, col, LV_OPA_COVER);
            draw_arc_seg(layer, cx, y + h - 4, (uint16_t)(s / 3), 225, 315, lw, col);
            draw_arc_seg(layer, cx, y + h - 4, (uint16_t)((s * 3) / 5), 220, 320, lw, col);
            break;
        }
        case BS_ICON_BT: {
            float tx = (float)cx;
            float r = (float)(s / 4);
            draw_line(layer, tx, (float)(y + 3), tx, (float)(y + h - 3), lw, col);
            draw_line(layer, tx, (float)(y + 3), tx + r, (float)cy - r * 0.6f, lw, col);
            draw_line(layer, tx + r, (float)cy - r * 0.6f, tx - r, (float)cy + r * 0.6f, lw, col);
            draw_line(layer, tx, (float)(y + h - 3), tx + r, (float)cy + r * 0.6f, lw, col);
            draw_line(layer, tx + r, (float)cy + r * 0.6f, tx - r, (float)cy - r * 0.6f, lw, col);
            break;
        }
        case BS_ICON_SLE: {
            float r = (float)(s / 3);
            draw_circle_outline(layer, cx, cy, (uint16_t)r, lw, col);
            draw_line(layer, (float)cx - r * 0.6f, (float)cy, (float)cx + r * 0.6f, (float)cy, lw, col);
            draw_line(layer, (float)cx, (float)cy - r * 0.6f, (float)cx, (float)cy + r * 0.6f, lw, col);
            break;
        }
        case BS_ICON_CAMERA: {
            int32_t bx = x + 2;
            int32_t bw = w - 4;
            int32_t top_h = (h * 2) / 10;
            int32_t body_y = y + top_h + 2;
            int32_t body_h = h - top_h - 4;
            draw_rect(layer, bx + bw / 3, y + 2, bw / 3, top_h + 2, 2, lw, col, col, LV_OPA_TRANSP);
            draw_rect(layer, bx, body_y, bw, body_h, 4, lw, col, col, LV_OPA_TRANSP);
            draw_circle_outline(layer, cx, body_y + body_h / 2, (uint16_t)(body_h / 3), lw, col);
            break;
        }
        case BS_ICON_RETICLE_RING:
        case BS_ICON_TARGET: {
            uint16_t r = (uint16_t)((s * 3) / 8);
            draw_circle_outline(layer, cx, cy, r, lw, col);
            draw_line(layer, (float)(cx - r - 3), (float)cy, (float)(cx - r / 3), (float)cy, lw, col);
            draw_line(layer, (float)(cx + r / 3), (float)cy, (float)(cx + r + 3), (float)cy, lw, col);
            draw_line(layer, (float)cx, (float)(cy - r - 3), (float)cx, (float)(cy - r / 3), lw, col);
            draw_line(layer, (float)cx, (float)(cy + r / 3), (float)cx, (float)(cy + r + 3), lw, col);
            break;
        }
        case BS_ICON_EYE: {
            draw_arc_seg(layer, cx, cy + s / 3, (uint16_t)(s / 2), 215, 325, lw, col);
            draw_arc_seg(layer, cx, cy - s / 3, (uint16_t)(s / 2), 35, 145, lw, col);
            draw_circle_outline(layer, cx, cy, (uint16_t)(s / 6), lw, col);
            break;
        }
        case BS_ICON_PALETTE: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 8), lw, col);
            draw_rect(layer, cx - 4, cy - 5, 3, 3, 2, 0, col, col, LV_OPA_COVER);
            draw_rect(layer, cx + 2, cy - 4, 3, 3, 2, 0, col, col, LV_OPA_COVER);
            draw_rect(layer, cx - 3, cy + 2, 3, 3, 2, 0, col, col, LV_OPA_COVER);
            break;
        }
        case BS_ICON_SUN: {
            uint16_t r = (uint16_t)(s / 4);
            draw_circle_outline(layer, cx, cy, r, lw, col);
            draw_line(layer, (float)cx, (float)(y + 2), (float)cx, (float)(y + 5), lw, col);
            draw_line(layer, (float)cx, (float)(y + h - 5), (float)cx, (float)(y + h - 2), lw, col);
            draw_line(layer, (float)(x + 2), (float)cy, (float)(x + 5), (float)cy, lw, col);
            draw_line(layer, (float)(x + w - 5), (float)cy, (float)(x + w - 2), (float)cy, lw, col);
            break;
        }
        case BS_ICON_CONTRAST: {
            uint16_t r = (uint16_t)((s * 3) / 8);
            draw_circle_outline(layer, cx, cy, r, lw, col);
            draw_arc_seg(layer, cx, cy, (uint16_t)(r - 2), 90, 270, (int32_t)(r / 2), col);
            break;
        }
        case BS_ICON_FLAME: {
            draw_arc_seg(layer, cx, cy + 2, (uint16_t)(s / 3), 0, 200, lw, col);
            draw_line(layer, (float)(cx - s / 3), (float)(cy + 2), (float)cx, (float)(y + 3), lw, col);
            draw_line(layer, (float)cx, (float)(y + 3), (float)(cx + s / 3), (float)(cy + 2), lw, col);
            break;
        }
        case BS_ICON_RULER: {
            draw_rect(layer, x + 2, cy - h / 5, w - 4, (h * 2) / 5, 2, lw, col, col, LV_OPA_TRANSP);
            draw_line(layer, (float)(x + w / 3), (float)(cy - h / 5), (float)(x + w / 3), (float)cy, lw, col);
            draw_line(layer, (float)cx, (float)(cy - h / 5), (float)cx, (float)(cy + 2), lw, col);
            draw_line(layer, (float)(x + (w * 2) / 3), (float)(cy - h / 5), (float)(x + (w * 2) / 3), (float)cy, lw, col);
            break;
        }
        case BS_ICON_COMPASS: {
            uint16_t r = (uint16_t)((s * 3) / 8);
            draw_circle_outline(layer, cx, cy, r, lw, col);
            draw_line(layer, (float)(cx - 3), (float)(cy + 3), (float)(cx + 4), (float)(cy - 4), lw, col);
            break;
        }
        case BS_ICON_PLAYBACK: {
            draw_rect(layer, x + 2, y + 3, w - 4, h - 6, 3, lw, col, col, LV_OPA_TRANSP);
            lv_draw_triangle_dsc_t tri;
            lv_draw_triangle_dsc_init(&tri);
            tri.color = col;
            tri.opa = LV_OPA_COVER;
            tri.p[0].x = (float)(cx - 3);
            tri.p[0].y = (float)(cy - 4);
            tri.p[1].x = (float)(cx + 5);
            tri.p[1].y = (float)cy;
            tri.p[2].x = (float)(cx - 3);
            tri.p[2].y = (float)(cy + 4);
            lv_draw_triangle(layer, &tri);
            break;
        }
        case BS_ICON_GEAR: {
            draw_circle_outline(layer, cx, cy, (uint16_t)(s / 3), lw, col);
            draw_circle_outline(layer, cx, cy, (uint16_t)(s / 7), lw, col);
            break;
        }
        case BS_ICON_DISPLAY:
        case BS_ICON_PIP: {
            draw_rect(layer, x + 2, y + 3, w - 4, h - 8, 3, lw, col, col, LV_OPA_TRANSP);
            if(id == BS_ICON_PIP) {
                draw_rect(layer, cx, cy - 1, w / 3, h / 3, 1, 0, col, col, LV_OPA_COVER);
            } else {
                draw_line(layer, (float)(cx - 4), (float)(y + h - 3), (float)(cx + 4), (float)(y + h - 3), lw, col);
            }
            break;
        }
        case BS_ICON_FREEZE: {
            draw_line(layer, (float)cx, (float)(y + 3), (float)cx, (float)(y + h - 3), lw, col);
            draw_line(layer, (float)(x + 3), (float)cy, (float)(x + w - 3), (float)cy, lw, col);
            draw_line(layer, (float)(x + 5), (float)(y + 5), (float)(x + w - 5), (float)(y + h - 5), lw, col);
            draw_line(layer, (float)(x + 5), (float)(y + h - 5), (float)(x + w - 5), (float)(y + 5), lw, col);
            break;
        }
        case BS_ICON_CLOCK: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 8), lw, col);
            draw_line(layer, (float)cx, (float)cy, (float)cx, (float)(cy - s / 5), lw, col);
            draw_line(layer, (float)cx, (float)cy, (float)(cx + s / 5), (float)cy, lw, col);
            break;
        }
        case BS_ICON_RECORD: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 8), lw, col);
            draw_rect(layer, cx - 3, cy - 3, 6, 6, 6, 0, col, col, LV_OPA_COVER);
            break;
        }
        case BS_ICON_REC_DOT: {
            draw_rect(layer, cx - s / 3, cy - s / 3, (s * 2) / 3, (s * 2) / 3,
                      s, 0, col, col, LV_OPA_COVER);
            break;
        }
        case BS_ICON_MIC: {
            draw_rect(layer, cx - 3, y + 3, 6, h / 2, 3, lw, col, col, LV_OPA_TRANSP);
            draw_line(layer, (float)cx, (float)(cy + h / 5), (float)cx, (float)(y + h - 3), lw, col);
            draw_line(layer, (float)(cx - 4), (float)(y + h - 3), (float)(cx + 4), (float)(y + h - 3), lw, col);
            break;
        }
        case BS_ICON_TRASH: {
            draw_line(layer, (float)(x + 4), (float)(y + 5), (float)(x + w - 4), (float)(y + 5), lw, col);
            draw_rect(layer, x + 5, y + 6, w - 10, h - 9, 2, lw, col, col, LV_OPA_TRANSP);
            break;
        }
        case BS_ICON_SAVE: {
            draw_rect(layer, x + 3, y + 3, w - 6, h - 6, 2, lw, col, col, LV_OPA_TRANSP);
            draw_rect(layer, x + 6, y + 3, w - 12, h / 3, 1, lw, col, col, LV_OPA_TRANSP);
            break;
        }
        case BS_ICON_RESET:
        case BS_ICON_REFRESH: {
            draw_arc_seg(layer, cx, cy, (uint16_t)(s / 3), 40, 320, lw, col);
            break;
        }
        case BS_ICON_FILTER: {
            draw_line(layer, (float)(x + 3), (float)(y + 4), (float)(x + w - 3), (float)(y + 4), lw, col);
            draw_line(layer, (float)(x + 3), (float)(y + 4), (float)cx, (float)(cy + 2), lw, col);
            draw_line(layer, (float)(x + w - 3), (float)(y + 4), (float)cx, (float)(cy + 2), lw, col);
            draw_line(layer, (float)cx, (float)(cy + 2), (float)cx, (float)(y + h - 3), lw, col);
            break;
        }
        case BS_ICON_SHIELD:
        case BS_ICON_INFO:
        case BS_ICON_WARN: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 8), lw, col);
            draw_line(layer, (float)cx, (float)(cy - 4), (float)cx, (float)(cy + 1), lw, col);
            draw_rect(layer, cx - 1, cy + 3, 2, 2, 1, 0, col, col, LV_OPA_COVER);
            break;
        }
        case BS_ICON_CHEVRON_R:
        case BS_ICON_ARROW_R: {
            draw_line(layer, (float)(cx - 3), (float)(cy - 5), (float)(cx + 3), (float)cy, lw, col);
            draw_line(layer, (float)(cx + 3), (float)cy, (float)(cx - 3), (float)(cy + 5), lw, col);
            break;
        }
        case BS_ICON_ARROW_L: {
            draw_line(layer, (float)(cx + 3), (float)(cy - 5), (float)(cx - 3), (float)cy, lw, col);
            draw_line(layer, (float)(cx - 3), (float)cy, (float)(cx + 3), (float)(cy + 5), lw, col);
            break;
        }
        case BS_ICON_CALIB_RING: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 8), lw, col);
            draw_circle_outline(layer, cx, cy, (uint16_t)(s / 6), lw, col);
            break;
        }
        case BS_ICON_CHECK: {
            draw_line(layer, (float)(cx - s / 4), (float)cy,
                      (float)(cx - s / 16), (float)(cy + s / 4), lw, col);
            draw_line(layer, (float)(cx - s / 16), (float)(cy + s / 4),
                      (float)(cx + s / 3), (float)(cy - s / 4), lw, col);
            break;
        }
        case BS_ICON_STEP_PLAY: {
            draw_rect(layer, x + 2, y + 2, w - 4, h - 4, 4, 0, col, col, 48U);
            draw_rect(layer, x + 2, y + 2, w - 4, h - 4, 4, 1, col, col, LV_OPA_TRANSP);
            lv_draw_triangle_dsc_t tri;
            lv_draw_triangle_dsc_init(&tri);
            tri.color = col;
            tri.opa = LV_OPA_COVER;
            tri.p[0].x = (float)(cx - 3);
            tri.p[0].y = (float)(cy - 5);
            tri.p[1].x = (float)(cx + 5);
            tri.p[1].y = (float)cy;
            tri.p[2].x = (float)(cx - 3);
            tri.p[2].y = (float)(cy + 5);
            lv_draw_triangle(layer, &tri);
            break;
        }
        case BS_ICON_CIRCLE: {
            draw_circle_outline(layer, cx, cy, (uint16_t)((s * 3) / 10), lw, col);
            break;
        }
        case BS_ICON_TRI_L: {
            lv_draw_triangle_dsc_t tri;
            lv_draw_triangle_dsc_init(&tri);
            tri.color = col;
            tri.opa = LV_OPA_COVER;
            tri.p[0].x = (float)(x + 2);
            tri.p[0].y = (float)cy;
            tri.p[1].x = (float)(x + w - 2);
            tri.p[1].y = (float)(cy - 5);
            tri.p[2].x = (float)(x + w - 2);
            tri.p[2].y = (float)(cy + 5);
            lv_draw_triangle(layer, &tri);
            break;
        }
        case BS_ICON_TRI_R: {
            lv_draw_triangle_dsc_t tri;
            lv_draw_triangle_dsc_init(&tri);
            tri.color = col;
            tri.opa = LV_OPA_COVER;
            tri.p[0].x = (float)(x + 2);
            tri.p[0].y = (float)(cy - 5);
            tri.p[1].x = (float)(x + w - 2);
            tri.p[1].y = (float)cy;
            tri.p[2].x = (float)(x + 2);
            tri.p[2].y = (float)(cy + 5);
            lv_draw_triangle(layer, &tri);
            break;
        }
        default:
            break;
    }
}

lv_obj_t * bs_icon_create(lv_obj_t * parent, bs_icon_id_t id, int32_t w, int32_t h, lv_color_t color)
{
    lv_obj_t * obj = lv_obj_create(parent);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
    lv_obj_set_user_data(obj, (void *)pack_meta(id, 80U));
    lv_obj_add_event_cb(obj, on_icon_draw, LV_EVENT_DRAW_MAIN, NULL);
    return obj;
}

void bs_icon_set_id(lv_obj_t * obj, bs_icon_id_t id)
{
    if(obj == NULL) return;
    lv_obj_set_user_data(obj, (void *)pack_meta(id, unpack_level(obj)));
    lv_obj_invalidate(obj);
}

void bs_icon_set_color(lv_obj_t * obj, lv_color_t color)
{
    if(obj == NULL) return;
    lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
    lv_obj_invalidate(obj);
}

void bs_icon_set_level(lv_obj_t * obj, uint8_t level_pct)
{
    if(obj == NULL) return;
    if(level_pct > 100U) level_pct = 100U;
    lv_obj_set_user_data(obj, (void *)pack_meta(unpack_id(obj), level_pct));
    lv_obj_invalidate(obj);
}
