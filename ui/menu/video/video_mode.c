//
// Created by jinxing on 2026/1/8.
//

#include "menu/menu_view_port.h"
#include "menu/menu_nav.h"
#include "menu/video/menu_video_events.h"
#include "ui/core/app_state.h"
#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

static UiRequestAdjustInfraredPseudoColor infrared_pseudo_color;

void ui_event_lrf_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page2_title_set("Return");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_lrf_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_lrf_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_white_hot(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 0;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_black_hot(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 1;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_iron_red(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 2;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_desert_yellow(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 3;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_green_hot(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 4;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_red_hot(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 5;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_highlight(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 6;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_outline(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            infrared_pseudo_color.mode = 7;
            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &infrared_pseudo_color);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_image_mode_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_image_mode_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_image_mode_submenu();
            break;
        default:
            break;
        }
    }
}
