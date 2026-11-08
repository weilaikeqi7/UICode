//
// 子菜单数据模型
//
// 用数据表描述各「子菜单」（弹出列表/设置页/reticle 二三四级等）的行，替代原先
// 每行手写 create + 事件绑定。子菜单不做分页（无越界问题），每行沿用既有
// ui_event_* / ev_* 处理器负责 ENTER/ESC/焦点移动等业务。
//

#ifndef UI_MENU_SUBMODEL_H
#define UI_MENU_SUBMODEL_H

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 行类型 —— 决定用哪个组件工厂及子对象布局 */
typedef enum {
    SM_LABEL,  /* rowlabel：图标 + 间隔图(Dots) + 文字值              */
    SM_SWITCH, /* rowswitch：图标 + 间隔图(Dots) + 开关              */
    SM_ENTER,  /* rowenter：图标 + 间隔图(Dots) + 右箭头(Enter2)     */
    SM_ITEM,   /* rowitem：单行文字                                    */
    SM_ITEM1,  /* rowitem1：左箭头 + 文字 + 右箭头                     */
} sm_kind_t;

/* 行标志 */
#define SM_F_SPACER_HIDDEN 0x01u /* 隐藏间隔图（如 menu1row5 / reticlerow8） */

struct sm_row;
typedef struct sm_row sm_row_t;

struct sm_row {
    sm_kind_t kind;
    const char * icon;      /* 图标路径字面量（含 IMAGES_PATH 前缀），NULL = 不设 */
    const char * item;      /* 文字，NULL = 保留组件默认 */
    uint32_t recolor;       /* 图标染色 0xRRGGBB（recolor_opa 非 0 时生效） */
    uint8_t recolor_opa;    /* 染色不透明度；0 = 不染色（允许 0x000000 + 40 这类） */
    uint8_t flags;          /* SM_F_* */
    /* 可选几何覆盖（SM_ITEM1：0 = 用组件默认值），仅 ui_standby_row_time(待机分钟) 用到 */
    int16_t label_w;
    int16_t label_h;
    int16_t img_right_x;
    lv_event_cb_t handler;  /* 行事件处理器（可为 NULL） */
    lv_obj_t ** pglobal;    /* 创建后回写到该全局变量（可为 NULL） */
};

typedef struct {
    lv_obj_t * parent;         /* 行容器的父对象 */
    const sm_row_t * rows;
    uint16_t count;
} sm_group_t;

/* 构建若干组子菜单行（创建 + 图标/文字/染色 + 绑处理器 + 回写全局变量）。 */
void menu_sub_build(const sm_group_t * groups, uint32_t group_count);

/*
 * 语言切换后重新写入各组行文字：把数据表里的英文原文交给 LanguageManager
 * 翻译后写回标签（词条缺失时保持原文）。
 */
void menu_sub_apply_text(const sm_group_t * groups, uint32_t group_count);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_MENU_SUBMODEL_H */
