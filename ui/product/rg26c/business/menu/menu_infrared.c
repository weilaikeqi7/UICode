#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
void
ui_MenuContent_3_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            infraredParamMenu.brightness -= 1;
                            if (infraredParamMenu.brightness < 0) {
                                infraredParamMenu.brightness = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.brightness);
                            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredBrightness){.brightness = (uint8_t)((float)infraredParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            infraredParamMenu.contrast -= 1;
                            if (infraredParamMenu.contrast < 0) {
                                infraredParamMenu.contrast = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.contrast);
                            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredContrast){.contrast = (uint8_t)((float)infraredParamMenu.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            infraredParamMenu.brightness += 1;
                            if (infraredParamMenu.brightness > 8) {
                                infraredParamMenu.brightness = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.brightness);
                            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredBrightness){.brightness = (uint8_t)((float)infraredParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            infraredParamMenu.contrast += 1;
                            if (infraredParamMenu.contrast > 8) {
                                infraredParamMenu.contrast = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.contrast);
                            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredContrast){.contrast = (uint8_t)((float)infraredParamMenu.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (int i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I3);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                        if (menu_state.current_index == 2) {
                            set_ir_image_hint();
                        }
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }

                break;
            default: break;
        }
    }
}

void
ui_MenuContent_3(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 4;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("图像参数（红外）"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("亮度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2), "%d", infraredParamMenu.brightness);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("对比度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), "%d", infraredParamMenu.contrast);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem5.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("坏点清除"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_3_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 3;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I3, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodeir-2.png");
}

