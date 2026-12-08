/*
 * components.h —— BS7535 方案A 可复用 LVGL 9 战术 UI 原语组件库。
 */
#ifndef BS7535_COMPONENTS_H
#define BS7535_COMPONENTS_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/views/bs_icons.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
} bs_pill_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * knob;
    bool       checked;
} bs_switch_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
} bs_button_t;

/* 裸容器（清零默认 padding / border / bg / scroll）。 */
lv_obj_t * bs_panel_create(lv_obj_t * parent);

/* 玻璃质感主面板/卡片（深绿半透明底 + 圆角 + 细绿色边框）。 */
lv_obj_t * bs_glass_box_create(lv_obj_t * parent, int32_t w, int32_t h,
                               uint32_t bg_hex, lv_opa_t bg_opa, int32_t radius);

/* 胶囊徽章（如 ModePill / FreezePill / CountdownBadge / HeadingPill）。 */
bs_pill_t bs_pill_create(lv_obj_t * parent, int32_t w, int32_t h,
                         uint32_t bg_hex, lv_opa_t bg_opa,
                         uint32_t border_hex, lv_opa_t border_opa,
                         const char * text, const lv_font_t * font, uint32_t text_hex);

/* 现代滑块开关（ON: 绿底 + 深色滑块右置；OFF: 深底 + #CFE8DA 滑块左置）。 */
bs_switch_t bs_switch_create(lv_obj_t * parent);
bs_switch_t bs_switch_create_sized(lv_obj_t * parent, int32_t w, int32_t h);
void bs_switch_set_checked(bs_switch_t * sw, bool checked);

/* 焦点按钮（支持普通/成功/危险色调 + LV_STATE_FOCUSED 边框高亮）。 */
bs_button_t bs_button_create(lv_obj_t * parent, int32_t w, int32_t h,
                             const char * text, bool danger_style);
void bs_button_set_danger(bs_button_t * btn, bool danger_style);
void bs_button_set_primary(bs_button_t * btn, bool primary_style);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_COMPONENTS_H */
