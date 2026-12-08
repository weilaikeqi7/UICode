/*
 * bs_icons.h —— BS7535 纯矢量图形图标库（LVGL 9 SW 绘制回调实现，零 PNG 依赖）。
 */
#ifndef BS7535_ICONS_H
#define BS7535_ICONS_H

#include "lvgl/lvgl.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BS_ICON_NONE = 0,
    BS_ICON_SD,
    BS_ICON_BATTERY,
    BS_ICON_WIFI,
    BS_ICON_BT,
    BS_ICON_SLE,
    BS_ICON_CAMERA,
    BS_ICON_RETICLE_RING,
    BS_ICON_EYE,
    BS_ICON_PALETTE,
    BS_ICON_SUN,
    BS_ICON_CONTRAST,
    BS_ICON_FLAME,
    BS_ICON_TARGET,
    BS_ICON_RULER,
    BS_ICON_COMPASS,
    BS_ICON_PLAYBACK,
    BS_ICON_GEAR,
    BS_ICON_DISPLAY,
    BS_ICON_PIP,
    BS_ICON_FREEZE,
    BS_ICON_CLOCK,
    BS_ICON_RECORD,
    BS_ICON_MIC,
    BS_ICON_TRASH,
    BS_ICON_SAVE,
    BS_ICON_RESET,
    BS_ICON_FILTER,
    BS_ICON_REFRESH,
    BS_ICON_SHIELD,
    BS_ICON_INFO,
    BS_ICON_WARN,
    BS_ICON_CHEVRON_R,
    BS_ICON_ARROW_L,
    BS_ICON_ARROW_R,
    BS_ICON_REC_DOT,
    BS_ICON_CALIB_RING,
    BS_ICON_CHECK,
    BS_ICON_STEP_PLAY,
    BS_ICON_CIRCLE,
    BS_ICON_TRI_L,
    BS_ICON_TRI_R,
} bs_icon_id_t;

/* 创建矢量图标控件（宽 w × 高 h），内部通过 LV_EVENT_DRAW_MAIN 使用 lv_draw_* 绘制。 */
lv_obj_t * bs_icon_create(lv_obj_t * parent, bs_icon_id_t id, int32_t w, int32_t h, lv_color_t color);
void bs_icon_set_id(lv_obj_t * obj, bs_icon_id_t id);
void bs_icon_set_color(lv_obj_t * obj, lv_color_t color);
void bs_icon_set_level(lv_obj_t * obj, uint8_t level_pct);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_ICONS_H */
