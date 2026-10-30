//
// 用户配置读写。
//

#include "request_sender.h"
#include "request_internal.h"

UI_IPC_DEFINE_EMPTY_REQUEST(GetUserCommonConfig, MSG_4_REQ_RES_GET_USER_COMMON_CONFIG)
UI_IPC_DEFINE_REQUEST(SetUserCommonConfig, MSG_4_REQ_RES_SET_USER_COMMON_CONFIG, UiRequestSetUserCommonConfig)
UI_IPC_DEFINE_EMPTY_REQUEST(GetUserMediaConfig, MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG)
UI_IPC_DEFINE_REQUEST(SetUserMediaConfig, MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG, UiRequestSetUserMediaConfig)
