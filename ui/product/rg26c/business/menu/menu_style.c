#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
void
set_selected_item_style(lv_obj_t* item) {
    // 设置图像和文本为选中样式 (text2)
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text2);
}

void
set_navigation_item_style(lv_obj_t* item) {
    // 恢复图像和文本为默认样式 (text1)
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
}

void
group_add_menu_item(void) {
    menu_state.current_item_state = NAVIGATION_STATE;
    lv_group_remove_all_objs(keypad_group);
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
}
