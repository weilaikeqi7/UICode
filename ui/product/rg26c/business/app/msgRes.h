//
// Created by Administrator on 2025/8/5.
//

#ifndef MSGRES_H
#define MSGRES_H

#include "ui.h"
#include "ipcMsgQue4UiTypeResponse.h"
#include "ipc/rg26c_ipc.h"

void set_del_ok(void);
void set_play_ok(void);
void set_exit_play_ok(void);
void set_wifi_switch(ROE_S8 result);
void set_wifi_info(ROE_S8** wifi_info);
void set_version_info(const ROE_S8* version_info);
void set_range_power(void);
void set_reset_res(ROE_S8 result);
void set_format_res(ROE_S8 result);
void set_pantilt_Response(MoveControlResponse_t* res);
void set_PseudcolorModeAdjust(ResponseSuccOrFail_st* result);
#endif //MSGRES_H
