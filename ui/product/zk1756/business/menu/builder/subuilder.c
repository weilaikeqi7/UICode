//
// 子菜单构建器（实现）
//

#include "submodel.h"
#include "ui.h"
#include "menu_metrics.h"
#include "ui/core/language_manager.h"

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

static void set_icon(lv_obj_t * icon, const sm_row_t * row_desc)
{
    if(icon == NULL || row_desc->icon == NULL) return;
    lv_image_set_src(icon, row_desc->icon);
    if(row_desc->recolor_opa != 0) {
        lv_obj_set_style_image_recolor(icon, lv_color_hex(row_desc->recolor), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_image_recolor_opa(icon, row_desc->recolor_opa, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

/* 间隔图：rowlabel 的 spacer 宽度需与原生成代码一致（MENU_SPACER_W，Dots.png 实际宽同值）。 */
static void set_spacer(lv_obj_t * spacer)
{
    if(spacer == NULL) return;
    lv_image_set_src(spacer, IMAGES_PATH "Dots.png");
    lv_obj_set_width(spacer, MENU_SPACER_W);
    lv_obj_set_height(spacer, LV_SIZE_CONTENT);
}

static lv_obj_t * build_one(lv_obj_t * parent, const sm_row_t * row_desc)
{
    lv_obj_t * row = NULL;

    switch(row_desc->kind) {
    case SM_LABEL: {
        row = ui_rowlabel_create(parent);
        set_icon(ui_comp_get_child(row, ROWLABEL_ICON), row_desc);
        lv_obj_t * spacer = ui_comp_get_child(row, ROWLABEL_SPACER);
        set_spacer(spacer);
        if(row_desc->flags & SM_F_SPACER_HIDDEN) lv_obj_set_hidden(spacer, true);
        if(row_desc->item) lv_label_set_text(ui_comp_get_child(row, ROWLABEL_ITEM), row_desc->item);
        break;
    }
    case SM_SWITCH: {
        row = ui_rowswitch_create(parent);
        ui_app_bind_switch(row);
        set_icon(ui_comp_get_child(row, ROWSWITCH_ICON), row_desc);
        set_spacer(ui_comp_get_child(row, ROWSWITCH_SPACER));
        break;
    }
    case SM_ENTER: {
        row = ui_rowenter_create(parent);
        set_icon(ui_comp_get_child(row, ROWENTER_ICON), row_desc);
        set_spacer(ui_comp_get_child(row, ROWENTER_SPACER));
        lv_image_set_src(ui_comp_get_child(row, ROWENTER_ARROW), IMAGES_PATH "Enter2.png");
        break;
    }
    case SM_ITEM: {
        row = ui_rowitem_create(parent);
        if(row_desc->item) lv_label_set_text(ui_comp_get_child(row, ROWITEM_LABEL), row_desc->item);
        break;
    }
    case SM_ITEM1: {
        row = ui_rowitem1_create(parent);
        if(row_desc->label_w > 0) lv_obj_set_width(ui_comp_get_child(row, ROWITEM1_LABEL), row_desc->label_w);
        if(row_desc->label_h > 0) lv_obj_set_height(ui_comp_get_child(row, ROWITEM1_LABEL), row_desc->label_h);
        if(row_desc->img_right_x > 0) lv_obj_set_x(ui_comp_get_child(row, ROWITEM1_IMGRIGHT), row_desc->img_right_x);
        if(row_desc->item) lv_label_set_text(ui_comp_get_child(row, ROWITEM1_LABEL), row_desc->item);
        break;
    }
    }

    if(row == NULL) return NULL;
    if(row_desc->pglobal) *row_desc->pglobal = row;
    if(row_desc->handler) lv_obj_add_event_cb(row, row_desc->handler, LV_EVENT_ALL, row);
    return row;
}

void menu_sub_build(const sm_group_t * groups, uint32_t group_count)
{
    for(uint32_t group_idx = 0; group_idx < group_count; group_idx++) {
        const sm_group_t * grp = &groups[group_idx];
        if(grp->parent == NULL || grp->rows == NULL) continue;
        for(uint16_t i = 0; i < grp->count; i++) {
            build_one(grp->parent, &grp->rows[i]);
        }
    }
}

/* 取行内用于显示 item 文字的标签（与 build_one 里的组件子索引一致）。 */
static lv_obj_t * row_item_label(lv_obj_t * row, sm_kind_t kind)
{
    switch(kind) {
    case SM_LABEL:
        return ui_comp_get_child(row, ROWLABEL_ITEM);
    case SM_ITEM:
        return ui_comp_get_child(row, ROWITEM_LABEL);
    case SM_ITEM1:
        return ui_comp_get_child(row, ROWITEM1_LABEL);
    default:
        return NULL;
    }
}

void menu_sub_apply_text(const sm_group_t * groups, uint32_t group_count)
{
    for(uint32_t group_idx = 0; group_idx < group_count; group_idx++) {
        const sm_group_t * grp = &groups[group_idx];
        if(grp->rows == NULL) continue;
        for(uint16_t i = 0; i < grp->count; i++) {
            const sm_row_t * row_desc = &grp->rows[i];
            lv_obj_t * row = (row_desc->pglobal != NULL) ? *row_desc->pglobal : NULL;
            if(row == NULL) continue;
            if(row_desc->kind == SM_SWITCH) {
                ui_app_refresh_switch(row);
                continue;
            }
            if(row_desc->item == NULL || row_desc->kind == SM_LABEL) continue;

            /*
             * 子菜单文字同样是界面代码里的原文：源语言（英文）下原样显示，
             * 其它语言按语言包翻译。
             */
            const char * text = LanguageManager_TranslateLiteral(row_desc->item);
            lv_obj_t * lbl = row_item_label(row, row_desc->kind);
            ui_app_apply_label_text(lbl, text);
        }
    }
}
