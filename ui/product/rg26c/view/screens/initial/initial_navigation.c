#include <math.h>
#include <time.h>

#include "ui_MenuContent.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui.h"
#include "ui/ipc/protocol/notification_types.h"
#include "ui_playlist.h"

#include "initial_internal.h"

static int current_index = 0;
extern UiNotificationDeviceAbility peripheralsStatus;
// 更新图片位置和焦点样式
void
update_images_position(void) {
    // 计算当前显示范围
    int start_index = current_index;

    // 设置图片位置和样式
    for (int i = 0; i < IMAGE_COUNT; i++) {
        // 计算图片在容器中的位置
        int position = (i - start_index + IMAGE_COUNT) % IMAGE_COUNT;

        if (position < VISIBLE_COUNT) {
            // 在可见区域内
            lv_obj_set_hidden(ui_MP1I[i], false);
            lv_obj_set_y(ui_MP1I[i], position * (IMAGE_HEIGHT + IMAGE_MARGIN));
        } else {
            // 隐藏不可见的图片
            lv_obj_set_hidden(ui_MP1I[i], true);
        }
    }
}

// event funtions
void
ui_event_MP1I1(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I1, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemode-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I1, LV_OPA_10, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("图像模式"));
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I1, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemode-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I1, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_DOWN:
                if (imageModeMenu.fusionMode.index == 1 && display.pipPower.index != 0) {
                    current_index = (current_index + 2) % IMAGE_COUNT;
                } else {
                    current_index = (current_index + 1) % IMAGE_COUNT;
                }
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_ENTER: ui_MenuContent_1(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I2(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I2, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodelight-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I2, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("图像参数（可见光）"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I2, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodelight-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I2, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_DOWN:
                if (imageModeMenu.fusionMode.index == 0 && display.pipPower.index != 0) {
                    current_index = (current_index + 2) % IMAGE_COUNT;
                } else {
                    current_index = (current_index + 1) % IMAGE_COUNT;
                }
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_ENTER: ui_MenuContent_2(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I3(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I3, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodeir-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I3, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("图像参数（红外）"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I3, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodeir-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I3, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (imageModeMenu.fusionMode.index == 2 || display.pipPower.index == 0) {
                    current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                } else {
                    current_index = (current_index - 2 + IMAGE_COUNT) % IMAGE_COUNT;
                }
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_ENTER: ui_MenuContent_3(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I4(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I4, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modegps-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I4, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("卫星定位"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I4, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modegps-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I4, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (imageModeMenu.fusionMode.index == 0 && display.pipPower.index != 0) {
                    current_index = (current_index - 2 + IMAGE_COUNT) % IMAGE_COUNT;
                } else {
                    current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                }
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                update_images_position();
                lv_group_focus_obj(ui_MP1I[current_index]);
                break;
            case LV_KEY_ENTER: ui_MenuContent_4(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I5(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I5, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modecompass-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I5, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("电子罗盘"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I5, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modecompass-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I5, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (peripheralsStatus.gnssCount == 1) {
                    current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                }
                else {
                    if (imageModeMenu.fusionMode.index == 0 && display.pipPower.index != 0) {
                        current_index = (current_index - 2 + IMAGE_COUNT) % IMAGE_COUNT;
                    } else {
                        current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                    }
                }
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_5(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I7(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I7, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeset-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I7, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("设置"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I7, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeset-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I7, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_7(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I9(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I9, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modePseudo-color-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I9, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("伪彩"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I9, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modePseudo-color-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I9, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_9(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I10(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I10, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeReplay-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I10, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("回放"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I10, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeReplay-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I10, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_10(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I11(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I11, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeRangefinder-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I11, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("测距机"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I11, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeRangefinder-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I11, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_11(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I12(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I12, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeDisplay-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I12, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("显示"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I12, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeDisplay-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I12, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_12(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I13(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I13, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeholder-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I13, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("云台"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I13, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeholder-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I13, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER: ui_MenuContent_13(); break;
            default: break;
        }
    }
}

void
ui_event_MP1I14(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_FOCUSED) {
        _ui_image_set_property(ui_MP1I14, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeback-2.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I14, LV_OPA_10, LV_PART_MAIN);
        _ui_label_set_property(ui_IEL1, _UI_LABEL_PROPERTY_TEXT, _("返回"));
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if (event_code == LV_EVENT_DEFOCUSED) {
        _ui_image_set_property(ui_MP1I14, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeback-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I14, LV_OPA_0, LV_PART_MAIN);
        _ui_flag_modify(ui_IconExplanation, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                current_index = (current_index - 1 + IMAGE_COUNT) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_DOWN:
                current_index = (current_index + 1) % IMAGE_COUNT;
                lv_group_focus_obj(ui_MP1I[current_index]);
                update_images_position();
                break;
            case LV_KEY_ENTER:
                lv_obj_set_hidden(ui_Menu, true);
                if (compassMenu.power.index == 0) {
                    lv_obj_set_hidden(ui_Roll, false);
                    lv_obj_set_hidden(ui_ROL1, false);
                }
                lv_group_remove_all_objs(keypad_group);
                UiIpcSendExitMenuRequest(global_parameters.send_msg_queue_id);
                break;
            default: break;
        }
    }
}

void
ui_display_menu(void) {
    current_index = 0;
    update_images_position();
    lv_obj_set_hidden(ui_Roll, true);
    lv_obj_set_hidden(ui_ROL1, true);
    lv_obj_set_hidden(ui_Menu, false);
    lv_group_remove_all_objs(keypad_group);

    for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
        lv_group_add_obj(keypad_group, ui_MP1I[i]);
    }
    if (display.pipPower.index != 0) {
        /* 这里 [1]/[2] 在两套外设映射下都是「可见光」/「红外」，改用控件指针
         * 只为和别处统一，语义不变。 */
        if (imageModeMenu.fusionMode.index == 0) {
            lv_group_remove_obj(ui_MP1I3);
        } else if (imageModeMenu.fusionMode.index == 1) {
            lv_group_remove_obj(ui_MP1I2);
        }
    }
}

void
ui_hidden_menu(void) {
    lv_obj_set_hidden(ui_Menu, true);
    lv_obj_set_hidden(ui_MenuContent, true);
    lv_obj_set_hidden(ui_window, true);
    lv_obj_set_hidden(ui_Setdate, true);
    lv_obj_set_hidden(ui_MCP3, true);
    if (compassMenu.power.index == 0) {
        lv_obj_set_hidden(ui_Roll, false);
        lv_obj_set_hidden(ui_ROL1, false);
    }
    menu_state.current_menu_state = 0;
    lv_obj_invalidate(ui_Menu);
    lv_group_remove_all_objs(keypad_group);
    _ui_image_set_property(ui_MP1I1, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemode-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I1, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I2, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodelight-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I2, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I3, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodeir-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I3, LV_OPA_0, LV_PART_MAIN);
    if (peripheralsStatus.gnssCount == 1) {
        _ui_image_set_property(ui_MP1I4, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modegps-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I4, LV_OPA_0, LV_PART_MAIN);
    }
    _ui_image_set_property(ui_MP1I5, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modecompass-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I5, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I7, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeset-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I7, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I9, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modePseudo-color-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I9, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I10, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeReplay-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I10, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I11, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeRangefinder-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I11, LV_OPA_0, LV_PART_MAIN);
    _ui_image_set_property(ui_MP1I12, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeDisplay-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I12, LV_OPA_0, LV_PART_MAIN);
    if (peripheralsStatus.panTiltCount == 1) {
        _ui_image_set_property(ui_MP1I13, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeholder-1.png");
        lv_obj_set_style_image_recolor_opa(ui_MP1I13, LV_OPA_0, LV_PART_MAIN);
    }
    _ui_image_set_property(ui_MP1I14, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeback-1.png");
    lv_obj_set_style_image_recolor_opa(ui_MP1I14, LV_OPA_0, LV_PART_MAIN);
}
