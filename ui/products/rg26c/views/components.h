#ifndef RG26C_VIEWS_COMPONENTS_H
#define RG26C_VIEWS_COMPONENTS_H

#include "lvgl/lvgl.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * name_label;
    lv_obj_t * left_arrow;
    lv_obj_t * value_label;
    lv_obj_t * right_arrow;
    bool       has_icon;
    bool       has_arrows;
} rg_mc_row_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * up_arrow;
    lv_obj_t * num_label;
    lv_obj_t * down_arrow;
} rg_date_spin_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    bool       highlighted;
} rg_pb_btn_t;

lv_obj_t * rg_panel_create(lv_obj_t * parent);
lv_obj_t * rg_page_root_create(lv_obj_t * screen, int32_t w, int32_t h);

rg_mc_row_t rg_mc_row_create(lv_obj_t * parent);
void rg_mc_row_configure(rg_mc_row_t * row,
                         const char * icon_src,
                         bool transparent_icon,
                         const char * name_text,
                         const char * val_text,
                         bool show_arrows);
void rg_mc_row_set_selected(const rg_mc_row_t * row, bool selected);

rg_date_spin_t rg_date_spin_create(lv_obj_t * parent,
                                   const char * init_text,
                                   int32_t box_w,
                                   bool dark_bg6,
                                   bool keep_arrow_space);
void rg_date_spin_set_editing(const rg_date_spin_t * spin, bool editing, bool keep_arrow_space);

void rg_pb_btn_init(rg_pb_btn_t * btn, lv_obj_t * parent, const char * text, int32_t w, int32_t h);
void rg_pb_btn_set_highlight(rg_pb_btn_t * btn, bool highlighted);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_COMPONENTS_H */
