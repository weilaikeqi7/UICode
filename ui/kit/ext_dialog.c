#include "ui/kit/ext_dialog.h"
#include "ui/ipc/protocol/wire_notifications.h"

ui_ext_dialog_close_plan_t ui_ext_dialog_plan_close(bool has_ext, bool has_self_test, uint8_t option)
{
    ui_ext_dialog_close_plan_t p = {false, false, false, false};
    p.bad_option = (option != UI_DIALOG_CLOSE_TOP && option != UI_DIALOG_CLOSE_ALL);
    p.close_ext = has_ext;
    p.close_self_test = has_self_test && (option == UI_DIALOG_CLOSE_ALL || !has_ext);
    /* 只有确实关闭了外部层，且关闭后不再残留外部弹窗时才释放主控窗口锁 */
    p.send_exit = p.close_ext || p.close_self_test;
    return p;
}