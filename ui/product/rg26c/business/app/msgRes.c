//
// Created by Administrator on 2025/8/5.
//

#include <stdio.h>

#include "msgRes.h"
#include "ui_Hint.h"
#include "ui_MenuContent.h"
#include "ui_playlist.h"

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
    RequestFileList_st FileList;
    FileList.reqFileType = -1;
    if (playlist_state.find_type == 1) {
        FileList.timeInfo.year = 2024;
        FileList.timeInfo.month = 0;
        FileList.timeInfo.day = 0;
        FileList.timeInfo.hour = -1;
        FileList.timeInfo.minute = -1;
        FileList.timeInfo.second = -1;
        if (findDateTime.year == 2024) {
        } else if (findDateTime.month == 0) {
            FileList.timeInfo.year = findDateTime.year;
        } else if (findDateTime.day == 0) {
            FileList.timeInfo.year = findDateTime.year;
            FileList.timeInfo.month = findDateTime.month;
        } else if (findDateTime.hour == -1) {
            FileList.timeInfo.year = findDateTime.year;
            FileList.timeInfo.month = findDateTime.month;
            FileList.timeInfo.day = findDateTime.day;
        } else if (findDateTime.minute == -1) {
            FileList.timeInfo.year = findDateTime.year;
            FileList.timeInfo.month = findDateTime.month;
            FileList.timeInfo.day = findDateTime.day;
            FileList.timeInfo.hour = findDateTime.hour;
        } else {
            FileList.timeInfo.year = findDateTime.year;
            FileList.timeInfo.month = findDateTime.month;
            FileList.timeInfo.day = findDateTime.day;
            FileList.timeInfo.hour = findDateTime.hour;
            FileList.timeInfo.minute = findDateTime.minute;
        }
    } else if (playlist_state.find_type == 2) {
        FileList.timeInfo.year = 2024;
        FileList.timeInfo.month = 0;
        FileList.timeInfo.day = 0;
        FileList.timeInfo.hour = -1;
        FileList.timeInfo.minute = -1;
        FileList.timeInfo.second = -1;
    }
    if (playlist_state.current_items == 13) {
        FileList.fileNo =
            (playlist_state.current_page_index - 1) * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE - UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
        playlist_state.current_page_index--;
    } else {
        FileList.fileNo = (playlist_state.current_page_index - 1) * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
    }
    LV_LOG_USER("fileNo %d", FileList.fileNo);
    FileList.fileNum = 10;
    playlist_state.req_type = 1;
    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
}

void
set_pantilt_Response(MoveControlResponse_t* res) {
    if (res->dir == 0) {
        if (res->type == 0) {
            if (res->result == 0) {
                holder.left.index = 0;
                holder.right.index = 0;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.left.des[holder.left.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.right.des[holder.right.index]));
            } else {
            }
        } else if (res->type == 1) {
            if (res->result == 0) {
                holder.left.index = 1;
                holder.right.index = 0;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.left.des[holder.left.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.right.des[holder.right.index]));
            }
        } else if (res->type == 2) {
            if (res->result == 0) {
                holder.left.index = 0;
                holder.right.index = 1;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.left.des[holder.left.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.right.des[holder.right.index]));
            }
        }
    } else if (res->dir == 1) {
        if (res->type == 0) {
            if (res->result == 0) {
                holder.up.index = 0;
                holder.down.index = 0;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.up.des[holder.up.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.down.des[holder.down.index]));
            } else {
            }
        } else if (res->type == 1) {
            if (res->result == 0) {
                holder.up.index = 0;
                holder.down.index = 1;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.up.des[holder.up.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.down.des[holder.down.index]));
            }
        } else if (res->type == 2) {
            if (res->result == 0) {
                holder.up.index = 1;
                holder.down.index = 0;
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.up.des[holder.up.index]));
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.down.des[holder.down.index]));
            }
        }
    }
}

void set_PseudcolorModeAdjust(ResponseSuccOrFail_st* result) {
    LV_LOG_USER("set_PseudcolorModeAdjust result = %d", result->result);
    if (result->result == 0) {
        lv_label_set_text(
            ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
            _(pseudoMenu.pseudo.des[pseudoMenu.pseudo.index]));
    }
    else {
         pseudoMenu.pseudo.index = pseudoMenu.pre_index;
    }
}