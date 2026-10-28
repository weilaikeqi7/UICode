/*
 * ipcMsgQue4UiTransmission.h
 *
 *  Created on: 2025年8月5日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITRANSMISSION_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITRANSMISSION_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ui/core/roe_types.h"
#include "ipcMsgQue4UiTypeCommon.h"

#define UI_MSG_VERSION 0
#define UI_MAX(x,y) ((x) > (y) ? (x) : (y))
#define UI_MAX_EXTEND_STRING_NUM        UI_MAX(UI_MAX_MEDIA_FILE_NUM_ONE_PAGE, UI_RETICLE_NUM)

typedef struct
{
	ROE_U8 stringNum;
	ROE_S8 *pStringList[UI_MAX_EXTEND_STRING_NUM];
} StringData_st;

typedef struct
{
	ROE_S32              version;
	ROE_S32              concreteType;
	void                 *pFormatParam;
	ROE_S32              formatParamSize;
	StringData_st        strData;
} ParamOfMsg4Ui_st;

ROE_S32 SendMsg4UiConcreteType(ROE_S32 msgQueId, ROE_S32 msgType, ROE_S32 msgTypeInit, void *arg, ROE_S32 argSize, void *pStrData);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */


#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITRANSMISSION_H_ */
