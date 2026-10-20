#ifndef ZKSL_75_6LC_UI_IPC_DISPATCH_H
#define ZKSL_75_6LC_UI_IPC_DISPATCH_H

#include "message.h"

ROE_S32 UiIpcDispatchNotification(ROE_SL msgType, const UiIpcRawData * raw_data);
ROE_S32 UiIpcDispatchResponse(ROE_SL msgType, const UiIpcRawData * raw_data);

#endif // ZKSL_75_6LC_UI_IPC_DISPATCH_H
