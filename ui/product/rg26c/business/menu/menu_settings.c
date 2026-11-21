#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
void
ui_MenuContent_7_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        UiRequestSaveLanguageConfig request_type;

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {

                            setMenu.language.index =
                                (setMenu.language.index - 1 + setMenu.language.count) % setMenu.language.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.language.des[setMenu.language.index]));
                            if (setMenu.language.index == 0) {
                                lv_i18n_set_locale("zh");
                                request_type.langType = 0;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 1) {
                                lv_i18n_set_locale("en");
                                request_type.langType = 1;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 2) {
                                lv_i18n_set_locale("ru");
                                request_type.langType = 2;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 3) {
                                lv_i18n_set_locale("ar");
                                request_type.langType = 3;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            }
                            ui_self_screen_relocalize();
                            ui_Initial_interface_screen_relocalize();
                            ui_Playback_list_screen_relocalize();
                            ui_Video_playback_screen_relocalize();
                            for (int i = 0; i < (int)menu_state.current_items; i++) {
                                if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0) {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                } else {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                            lv_label_set_text(ui_MCP1L1, _("设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.language.des[setMenu.language.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1),
                                              _("恢复出厂设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));

                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1),
                                              _("日期时间设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.wifi.des[setMenu.wifi.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1),
                                              _("WIFI信息显示"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));
                        } break;
                        case 4: {
                            setMenu.wifi.index = (setMenu.wifi.index - 1 + setMenu.wifi.count) % setMenu.wifi.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.wifi.des[setMenu.wifi.index]));
                            UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustWifiSwitch){.sw = !setMenu.wifi.index});
                            if (setMenu.wifi.index == 1) {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-1.png");
                            } else {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-2.png");
                            }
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
                            setMenu.language.index = (setMenu.language.index + 1) % setMenu.language.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.language.des[setMenu.language.index]));
                            if (setMenu.language.index == 0) {
                                lv_i18n_set_locale("zh");
                                request_type.langType = 0;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 1) {
                                lv_i18n_set_locale("en");
                                request_type.langType = 1;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 2) {
                                lv_i18n_set_locale("ru");
                                request_type.langType = 2;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 3) {
                                lv_i18n_set_locale("ar");
                                request_type.langType = 3;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            }
                            ui_self_screen_relocalize();
                            ui_Initial_interface_screen_relocalize();
                            ui_Playback_list_screen_relocalize();
                            ui_Video_playback_screen_relocalize();
                            for (int i = 0; i < (int)menu_state.current_items; i++) {
                                if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0) {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                } else {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                            lv_label_set_text(ui_MCP1L1, _("设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.language.des[setMenu.language.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1),
                                              _("恢复出厂设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1),
                                              _("日期时间设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.wifi.des[setMenu.wifi.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1),
                                              _("WIFI信息显示"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));
                        } break;
                        case 4: {
                            setMenu.wifi.index = (setMenu.wifi.index + 1) % setMenu.wifi.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.wifi.des[setMenu.wifi.index]));
                            UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustWifiSwitch){.sw = !setMenu.wifi.index});
                            if (setMenu.wifi.index == 1) {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-1.png");
                            } else {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-2.png");
                            }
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
                        lv_obj_invalidate(ui_MenuContent);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I7);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);

                        switch (menu_state.current_index) {
                            case 1: set_restore_hint(); break;
                            case 2: set_format_hint(); break;
                            case 3: set_date_hint(); break;
                            case 5: UiIpcSendGetWifiInfoRequest(global_parameters.send_msg_queue_id); break;
                            case 6: UiIpcSendGetAppVersionRequest(global_parameters.send_msg_queue_id); break;
                            default: break;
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
ui_MenuContent_7(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 8;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("设置"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(setMenu.language.des[setMenu.language.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("恢复出厂设置"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("日期时间设置"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem5.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), _(setMenu.wifi.des[setMenu.wifi.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem6.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1), _("WIFI信息显示"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem7.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_7_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 7;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I7, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeset-2.png");
}

