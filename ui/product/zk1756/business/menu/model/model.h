//
// 菜单数据模型
//
// 用「数据表」描述菜单行，替代原先每行手写 create + 焦点组 + 事件回调的
// 三重复制。顶层的「菜单页」实际是一条**循环列表**：UP = 下一行，
// DOWN = 上一行，光标到窗口边界时整页切换（由 menu_builder 统一处理）。
//
// 增删/移动一行：只改本文件的表 + 对应 *_pages.c 里的数据表即可。
//

#ifndef UI_MENU_MODEL_H
#define UI_MENU_MODEL_H

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 行类型：决定用哪个组件工厂，以及子对象布局 */
typedef enum {
    MENU_ROW_LABEL,        /* rowlabel：图标 + 文字值（中间 Dots） */
    MENU_ROW_LABEL_ENTER,  /* rowlabel：图标 + 文字值（中间 Enter2 箭头） */
    MENU_ROW_SWITCH,       /* rowswitch：图标 + 开关 */
    MENU_ROW_ENTER,        /* rowenter：图标 + 右箭头（进入子页） */
    MENU_ROW_ENTER_SWITCH, /* rowswitch：图标 + 开关，ENTER 派发自定义 action（不自动翻转） */
} menu_row_kind_t;

/* 业务标识：用于按 id 定位/刷新某一行 */
enum {
    MENU_ID_NONE = 0,
    /* 第一层 */
    MENU_ID_LRF,
    MENU_ID_IMGMODE,
    MENU_ID_BRIGHT,
    MENU_ID_CONTRAST,
    MENU_ID_SHARP,
    MENU_ID_EXPAND,
    MENU_ID_PIP,
    /* 第二层 */
    MENU_ID_WIFI,
    MENU_ID_BLUETOOTH,
    MENU_ID_TILT,
    MENU_ID_COMPASS,
    MENU_ID_RETICLE,
    MENU_ID_BALLISTIC,
    MENU_ID_MIC,
    /* 第三层 */
    MENU_ID_RAV,
    MENU_ID_STANDBY,
    MENU_ID_CCALIB,
    MENU_ID_DEADPIXEL,
    MENU_ID_STATUSBAR,
    MENU_ID_PLAYBACK,
    MENU_ID_SETTING,
};

struct menu_row_desc;
typedef struct menu_row_desc menu_row_desc_t;

struct menu_row_desc {
    const char * icon;         /* 图标路径字面量，如 IMAGES_PATH "LRF.png" */
    const char * item;         /* 行内文字（rowlabel 的 itemlabel / rowenter 初始值），可为 NULL */
    menu_row_kind_t kind;
    uint8_t id;                /* MENU_ID_xxx */
    const char * title;        /* 聚焦时 ui_menu_page1_title 显示的标题；NULL = 保持当前标题不变 */
    /*
     * 行事件回调（即现有的 ui_event_xxx）。构建器负责创建行、设置图标/文字、
     * 处理"循环导航 + 自动分页"（接管未进入调整态时的 UP/DOWN），其余
     * （ENTER/ESC/调整态 UP/DOWN/标题刷新）仍由该回调处理，业务逻辑保持不变。
     * 以行控件作为 user_data（与现有处理器 lv_event_get_user_data(e) 约定一致）。
     */
    lv_event_cb_t handler;
};

typedef struct {
    const menu_row_desc_t * rows;
    uint16_t count;
} menu_page_desc_t;

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_MENU_MODEL_H */
