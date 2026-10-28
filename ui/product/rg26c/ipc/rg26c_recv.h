/*
 * ipcMsgQue4UiRcvNotify.h
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UIRCVNOTIFY_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UIRCVNOTIFY_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ui/core/roe_types.h"
#include "rg26c_msgque.h"
ROE_S32 ParseNotifyAndResMsg(ROE_SL msgType, RoeIpcMsgQueRawData_st *rawData);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */


#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UIRCVNOTIFY_H_ */
