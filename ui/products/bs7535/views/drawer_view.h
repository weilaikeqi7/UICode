/*
 * drawer_view.h —— BS7535 方案A 左侧单抽屉视图引擎 (400x860 @ x=24, y=82)。
 *
 * 16 个预分配可复用行槽支持 SUBMENU / TOGGLE / VALUE(含LOCK) / INFO / ACTION / DANGER 六种视觉形态。
 */
#ifndef BS7535_DRAWER_VIEW_H
#define BS7535_DRAWER_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BS_ROW_SUBMENU = 0, /* 图标 + 名称 + 可选摘要 + 绿色 ">" */
    BS_ROW_TOGGLE,      /* 图标 + 名称 + 胶囊开关 */
    BS_ROW_VALUE,       /* 图标 + 名称 + 当前值（LOCK态琥珀描边 + ◀ 值 ▶） */
    BS_ROW_INFO,        /* 图标 + 名称 + 只读展示值（不可进入 LOCK，按确认键无操作） */
    BS_ROW_ACTION,      /* 图标 + 名称 + 绿色动作胶囊（写入/保存/校准） */
    BS_ROW_DANGER,      /* 图标 + 名称 + 红底警示文案（复位/清空/格式化） */
} bs_row_kind_t;

typedef struct {
    lv_obj_t *  root;
    lv_obj_t *  icon;
    lv_obj_t *  label;
    lv_obj_t *  value_box;
    lv_obj_t *  left_arrow;
    lv_obj_t *  value_label;
    lv_obj_t *  right_arrow;
    bs_switch_t sw;
    lv_obj_t *  chevron;
    bs_pill_t   action_pill;
    uint8_t     slot_idx;
} bs_drawer_row_t;

typedef struct {
    lv_obj_t *      root;
    lv_obj_t *      hdr_icon;
    lv_obj_t *      hdr_title;
    lv_obj_t *      hdr_tag;
    lv_obj_t *      row_list;
    bs_drawer_row_t rows[BS_DRAWER_MAX_ROWS];
    uint8_t         visible_count;
} bs_drawer_view_t;

void bs_drawer_view_init(bs_drawer_view_t * v, lv_obj_t * main_screen);
void bs_drawer_view_deinit(bs_drawer_view_t * v);
void bs_drawer_set_visible(bs_drawer_view_t * v, bool visible);
void bs_drawer_set_header(bs_drawer_view_t * v, bs_icon_id_t icon,
                          const char * title, const char * tag);

/* 配置某行槽的显示形态、图标、标题、当前值、开关态、焦点/锁定与阶梯缩进状态 */
void bs_drawer_config_row(bs_drawer_view_t * v, uint8_t slot_idx,
                          bs_row_kind_t kind, bs_icon_id_t icon,
                          const char * label, const char * value_text,
                          bool sw_checked, bool focused, bool lock_edit,
                          bool indented);

void bs_drawer_set_visible_rows(bs_drawer_view_t * v, uint8_t count, uint8_t focus_slot);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_DRAWER_VIEW_H */
