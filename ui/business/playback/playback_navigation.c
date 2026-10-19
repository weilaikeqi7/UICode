//
// Created by jinxing on 2026/1/14.
//

#include "playback_controller.h"
#include "playback_internal.h"

#include <stdio.h>

void ui_event_playback_mode_play(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER:
            lv_obj_set_style_border_color(ui_playback_focus_list[7], lv_color_hex(0x37F6FA), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(ui_playback_focus_list[7], 255, LV_PART_MAIN | LV_STATE_DEFAULT);

            lv_obj_set_style_border_color(ui_playback_focus_list[8], lv_color_hex(0x708383), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(ui_playback_focus_list[8], 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            playlist_state.current_item_mode = PLAY_MODE;
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_mode_delete(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER:
            lv_obj_set_style_border_color(ui_playback_focus_list[8], lv_color_hex(0x37F6FA), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(ui_playback_focus_list[8], 255, LV_PART_MAIN | LV_STATE_DEFAULT);

            lv_obj_set_style_border_color(ui_playback_focus_list[7], lv_color_hex(0x708383), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(ui_playback_focus_list[7], 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            playlist_state.current_item_mode = DEL_MODE;
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_back(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER:
            hidden_play_page();
            UiIpcSendExitPlaybackListRequest(global_parameters.send_msg_queue_id);
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_prev_page(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER:
            playlist_state.req_type = 2;
            if(playlist_state.current_page_index > 1) {
                UiRequestGetMediaFileList get_media_file_list;
                ROE_U32 start_index = (ROE_U32)(playlist_state.current_page_index - 2) * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
                play_media_list_request_init(&get_media_file_list, start_index);
                UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &get_media_file_list);
                cur_focus_index = FOCUS_PREV;
            }
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_next_page(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER:
            playlist_state.req_type = 3;
            if(playlist_state.current_page_index < (int32_t)playlist_state.total_page_index) {
                UiRequestGetMediaFileList get_media_file_list;
                ROE_U32 start_index = (ROE_U32)playlist_state.current_page_index * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
                play_media_list_request_init(&get_media_file_list, start_index);
                UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &get_media_file_list);
                cur_focus_index = FOCUS_NEXT;
            }
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_item_activate(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER: {
            if(playlist_state.current_index >= (sizeof(ui_playback_focus_list) / sizeof(ui_playback_focus_list[0])) ||
               ui_playback_focus_list[playlist_state.current_index] == NULL) {
                LV_LOG_WARN("[MEDIA][UI] selected playlist item is unavailable index:%u",
                            (unsigned)playlist_state.current_index);
                break;
            }

            lv_obj_t * name_label = ui_comp_get_child(
                ui_playback_focus_list[playlist_state.current_index], UI_COMP_LISTITEM_1);
            if(name_label == NULL || lv_label_get_text(name_label) == NULL) {
                LV_LOG_WARN("[MEDIA][UI] selected playlist item name is unavailable");
                break;
            }

            char temp_buffer[256];
            lv_snprintf(temp_buffer, sizeof(temp_buffer), "%s", lv_label_get_text(name_label));
            if(playlist_state.current_item_mode == PLAY_MODE) {
                UiIpcSendPlayMediaFileRequest(global_parameters.send_msg_queue_id, (const ROE_S8 *)temp_buffer);
            } else {
                UiIpcSendDeleteMediaFileRequest(global_parameters.send_msg_queue_id, (const ROE_S8 *)temp_buffer);
                cur_focus_index = FOCUS_DEL;
            }
            break;
        }
        default:
            break;
        }
    }
}

void ui_event_playbar_key(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            UiIpcSendPlayAdjacentMediaFileRequest(global_parameters.send_msg_queue_id, 1);
            break;
        case LV_KEY_DOWN:
            UiIpcSendPlayAdjacentMediaFileRequest(global_parameters.send_msg_queue_id, 0);
            break;
        case LV_KEY_ENTER:
            UiIpcSendStopMediaFilePlayRequest(global_parameters.send_msg_queue_id);
            break;
        default:
            break;
        }
    }
}
