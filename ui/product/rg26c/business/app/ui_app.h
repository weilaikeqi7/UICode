//
// RG26C 应用级 UI 装配（业务层）
//
// 对应老工程 rg26cUi/ui/ui.c 里的 ui_init() / ui_destroy() / ui_relocalize()。
// 与共享层的衔接：
//   - 运行参数统一从共享 AppArgs（ui/core/types.h）取；
//   - IPC 收包由共享 receiver/event_queue 负责，本产品只需在 ui_init 里
//     把语义事件回调注册进去（ui_ipc_adapter_init），见 business/app/ui_ipc_adapter.c。
//

#ifndef RG26C_UI_APP_H
#define RG26C_UI_APP_H

#ifdef __cplusplus
extern "C" {
#endif

void ui_init(void);
void ui_destroy(void);
void ui_relocalize(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_UI_APP_H */
