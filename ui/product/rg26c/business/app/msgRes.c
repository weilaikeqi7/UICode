//
// Created by Administrator on 2025/8/5.
//

#include <stdio.h>

#include "msgRes.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui_Hint.h"
#include "ui_MenuContent.h"
#include "ui_playlist.h"
#include "playlist_paging.h"

extern FindDateTime findDateTime;
extern Holder holder;

void
set_play_ok(void) {
    _ui_screen_change(&ui_Video_playback_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_Video_playback_screen_init);
    lv_group_remove_all_objs(keypad_group);
    lv_group_add_obj(keypad_group, ui_Video_playback);
}

void
set_exit_play_ok(void) {
    _ui_screen_change(&ui_Playback_list_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_Playback_list_screen_init);
    lv_group_remove_all_objs(keypad_group);
    for (int i = 0; i < (int)playlist_state.current_items; i++) {
        lv_group_add_obj(keypad_group, ui_PlayList[i]);
    }
    lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
}

void
set_wifi_switch(ROE_S8 result) {}

void
set_wifi_info(ROE_S8** wifi_info) {
    char tempBuffer[512];
    sprintf(tempBuffer, "%s%s\n%s%s\n%s%s", _("热点名称："), (char*)wifi_info[0], _("密码："), (char*)wifi_info[1],
            _("视频地址："), (char*)wifi_info[2]);
    lv_label_set_text(ui_WL1, tempBuffer);
    set_wifi_hint();
}

void
set_version_info(const ROE_S8* version_info) {
    lv_label_set_text(ui_WL1, (const char*)version_info);
    set_version_hint();
}

void
set_range_power(void) {}

void
set_reset_res(ROE_S8 result) {
    if (!result) {
        lv_label_set_text(ui_WL1, _("恢复出厂设置完成"));
    } else {
        lv_label_set_text(ui_WL1, _("恢复出厂设置失败"));
    }
    hint_state.current_item_state = 1;
    lv_group_add_obj(keypad_group, ui_WL2);
}

void
set_format_res(ROE_S8 result) {
    if (!result) {
        lv_label_set_text(ui_WL1, _("SD卡格式化完成"));
    } else {
        lv_label_set_text(ui_WL1, _("SD卡格式化失败"));
    }
    hint_state.current_item_state = 1;
    lv_obj_set_hidden(ui_WL2, false);
    lv_group_add_obj(keypad_group, ui_WL2);
}

void
set_del_ok(void) {
    LV_LOG_USER("del cur page:%d, total page:%d", playlist_state.current_page_index, playlist_state.total_page_index);
    LV_LOG_USER("playlist_state.find_type = %d", playlist_state.find_type);
    UiRequestGetMediaFileList FileList;
    FileList.requestedFileType = -1;
    if (playlist_state.find_type == 1) {
        FileList.year = 2024;
        FileList.month = 0;
        FileList.day = 0;
        FileList.hour = -1;
        FileList.minute = -1;
        FileList.second = -1;
        if (findDateTime.year == 2024) {
        } else if (findDateTime.month == 0) {
            FileList.year = findDateTime.year;
        } else if (findDateTime.day == 0) {
            FileList.year = findDateTime.year;
            FileList.month = findDateTime.month;
        } else if (findDateTime.hour == -1) {
            FileList.year = findDateTime.year;
            FileList.month = findDateTime.month;
            FileList.day = findDateTime.day;
        } else if (findDateTime.minute == -1) {
            FileList.year = findDateTime.year;
            FileList.month = findDateTime.month;
            FileList.day = findDateTime.day;
            FileList.hour = findDateTime.hour;
        } else {
            FileList.year = findDateTime.year;
            FileList.month = findDateTime.month;
            FileList.day = findDateTime.day;
            FileList.hour = findDateTime.hour;
            FileList.minute = findDateTime.minute;
        }
    } else if (playlist_state.find_type == 2) {
        FileList.year = 2024;
        FileList.month = 0;
        FileList.day = 0;
        FileList.hour = -1;
        FileList.minute = -1;
        FileList.second = -1;
    }
    /* 本页只剩一条且不在第 1 页时退回上一页；序号按有符号算，不再
     * 参与无符号提升（第 1 页原先会算成 -rows 再回绕成巨大值）。 */
    const uint32_t rows = media_page_rows();
    FileList.startIndex = playlist_delete_start_index(playlist_state.current_page_index,
                                                      rows,
                                                      playlist_state.current_play_list,
                                                      &playlist_state.current_page_index);
    LV_LOG_USER("fileNo %u", (unsigned)FileList.startIndex);
    FileList.requestCount = (ROE_U8)rows;
    playlist_state.req_type = 1;
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
}

void set_PseudcolorModeAdjust(ROE_S8 result) {
    LV_LOG_USER("set_PseudcolorModeAdjust result = %d", result);
    if (result == 0) {
        lv_label_set_text(
            ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
            _(pseudoMenu.pseudo.des[pseudoMenu.pseudo.index]));
    }
    else {
         pseudoMenu.pseudo.index = pseudoMenu.pre_index;
    }
}