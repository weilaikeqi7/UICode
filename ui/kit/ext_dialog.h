/*
 * ext_dialog —— 主控外部弹窗协议（MSG_4_NOTIFY_DIALOG_BOX_DISP, dialogType=CLOSE）的公共决策逻辑。
 * 纯函数、零 LVGL 依赖：产品层提供“当前是否有外部弹窗 / 自检层”，得到要关闭哪些层
 * 以及是否需要回发 EXIT_DIALOG_BOX。本地（菜单内）弹窗永远不在主控关闭范围内。
 */
#ifndef UI_KIT_EXT_DIALOG_H
#define UI_KIT_EXT_DIALOG_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool close_ext;       /* 关闭外部弹窗（关机/正在关机/测距未开） */
    bool close_self_test; /* 关闭自检层 */
    bool send_exit;       /* 关闭后回发 EXIT_DIALOG_BOX */
    bool bad_option;      /* option 非 TOP/ALL，调用方应记告警 */
} ui_ext_dialog_close_plan_t;

/* option: UI_DIALOG_CLOSE_TOP 关一层（外部弹窗优先于自检），UI_DIALOG_CLOSE_ALL 关全部外部层。 */
ui_ext_dialog_close_plan_t ui_ext_dialog_plan_close(bool has_ext, bool has_self_test, uint8_t option);

#endif /* UI_KIT_EXT_DIALOG_H */