//
// 子菜单构建器（实现）
//

#include "menu_submodel.h"
#include "ui.h"

#include <stddef.h>

/* 组件子索引（与 ui_comp_*.h 一致）。 */
#define ROWLABEL_ICON  UI_COMP_ROWLABEL_IMGICON1
#define ROWLABEL_SPACER UI_COMP_ROWLABEL_SPACER1
#define ROWLABEL_ITEM  UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1
#define ROWSWITCH_ICON UI_COMP_ROWSWITCH_IMGICON
#define ROWSWITCH_SPACER UI_COMP_ROWSWITCH_SPACER
#define ROWENTER_ICON  UI_COMP_ROWENTER_IMGICON
#define ROWENTER_SPACER UI_COMP_ROWENTER_SPACER
#define ROWENTER_ARROW UI_COMP_ROWENTER_CONTPILL_IMAGE
#define ROWITEM_LABEL  UI_COMP_ROWITEM_LABEL
#define ROWITEM1_LABEL UI_COMP_ROWITEM1_LABEL
#define ROWITEM1_IMGRIGHT UI_COMP_ROWITEM1_IMAGERIGHT

static void set_icon(lv_obj_t * icon, const sm_row_t * r)
{
    if(icon == NULL || r->icon == NULL) return;
    lv_image_set_src(icon, r->icon);
    if(r->recolor_opa != 0) {
        lv_obj_set_style_image_recolor(icon, lv_color_hex(r->recolor), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_image_recolor_opa(icon, r->recolor_opa, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

/* 间隔图：rowlabel 的 spacer 宽度需与原生成代码一致（20px，Dots.png 实际宽 20）。 */
static void set_spacer(lv_obj_t * spacer)
{
    if(spacer == NULL) return;
    lv_image_set_src(spacer, IMAGES_PATH "Dots.png");
    lv_obj_set_width(spacer, 20);
    lv_obj_set_height(spacer, LV_SIZE_CONTENT);
}

static lv_obj_t * build_one(lv_obj_t * parent, const sm_row_t * r)
{
    lv_obj_t * row = NULL;

    switch(r->kind) {
    case SM_LABEL: {
        row = ui_rowlabel_create(parent);
        set_icon(ui_comp_get_child(row, ROWLABEL_ICON), r);
        lv_obj_t * sp = ui_comp_get_child(row, ROWLABEL_SPACER);
        set_spacer(sp);
        if(r->flags & SM_F_SPACER_HIDDEN) lv_obj_set_hidden(sp, true);
        if(r->item) lv_label_set_text(ui_comp_get_child(row, ROWLABEL_ITEM), r->item);
        break;
    }
    case SM_SWITCH: {
        row = ui_rowswitch_create(parent);
        set_icon(ui_comp_get_child(row, ROWSWITCH_ICON), r);
        set_spacer(ui_comp_get_child(row, ROWSWITCH_SPACER));
        break;
    }
    case SM_ENTER: {
        row = ui_rowenter_create(parent);
        set_icon(ui_comp_get_child(row, ROWENTER_ICON), r);
        set_spacer(ui_comp_get_child(row, ROWENTER_SPACER));
        lv_image_set_src(ui_comp_get_child(row, ROWENTER_ARROW), IMAGES_PATH "Enter2.png");
        break;
    }
    case SM_ITEM: {
        row = ui_rowitem_create(parent);
        if(r->item) lv_label_set_text(ui_comp_get_child(row, ROWITEM_LABEL), r->item);
        break;
    }
    case SM_ITEM1: {
        row = ui_rowitem1_create(parent);
        if(r->label_w > 0) lv_obj_set_width(ui_comp_get_child(row, ROWITEM1_LABEL), r->label_w);
        if(r->label_h > 0) lv_obj_set_height(ui_comp_get_child(row, ROWITEM1_LABEL), r->label_h);
        if(r->img_right_x > 0) lv_obj_set_x(ui_comp_get_child(row, ROWITEM1_IMGRIGHT), r->img_right_x);
        if(r->item) lv_label_set_text(ui_comp_get_child(row, ROWITEM1_LABEL), r->item);
        break;
    }
    }

    if(row == NULL) return NULL;
    if(r->pglobal) *r->pglobal = row;
    if(r->handler) lv_obj_add_event_cb(row, r->handler, LV_EVENT_ALL, row);
    return row;
}

void menu_sub_build(const sm_group_t * groups, uint32_t group_count)
{
    for(uint32_t g = 0; g < group_count; g++) {
        const sm_group_t * grp = &groups[g];
        if(grp->parent == NULL || grp->rows == NULL) continue;
        for(uint16_t i = 0; i < grp->count; i++) {
            build_one(grp->parent, &grp->rows[i]);
        }
    }
}
