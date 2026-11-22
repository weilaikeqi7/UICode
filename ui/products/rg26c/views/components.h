/*
 * components.h —— rg26c 视图层可复用小控件
 *
 * 提供四类积木供 menu_view / playback_view / osd_view / frame_bar_view / self_test_view 拼装：
 *  - rg_panel / rg_page_root：去样式的透明容器 / 页面根容器；
 *  - rg_mc_row_t：菜单行（图标+名称+左箭头+值+右箭头），入焦点组后
 *    靠 FOCUSED 样式出高亮底，选中态由 set_selected 额外染色；
 *  - rg_date_spin_t：日期/数值步进框（上箭头+数字+下箭头），编辑态显箭头；
 *  - rg_pb_btn_t：回放页按钮（lv_obj 容器 root 承载描边与焦点，内部居中子 label）。
 * 全部为被动视图组件：不含业务逻辑、不发 IPC、不处理按键语义。
 */
#ifndef RG26C_VIEWS_COMPONENTS_H
#define RG26C_VIEWS_COMPONENTS_H

#include "lvgl/lvgl.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 菜单行控件：has_icon/has_arrows 记录 configure 时的形态
 * （set_selected 按指针非空统一染色，未读取这两个标志） */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * name_label;
    lv_obj_t * left_arrow;
    lv_obj_t * value_label;
    lv_obj_t * right_arrow;
    bool       has_icon;
    bool       has_arrows;
} rg_mc_row_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * up_arrow;
    lv_obj_t * num_label;
    lv_obj_t * down_arrow;
} rg_date_spin_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    bool       highlighted;
} rg_pb_btn_t;

/* 透明裸容器：LV_SIZE_CONTENT + 零 padding/边框，仅作布局骨架 */
lv_obj_t * rg_panel_create(lv_obj_t * parent);
/* 页面根容器：固定 w×h、顶部水平居中（framed 形态下即视频内容区） */
lv_obj_t * rg_page_root_create(lv_obj_t * screen, int32_t w, int32_t h);

rg_mc_row_t rg_mc_row_create(lv_obj_t * parent);
/* 重配置一行（行对象复用，不重建）：icon_src=NULL 隐藏图标；
 * transparent_icon=true 用全透明图标占位保持列对齐；
 * show_arrows=false 时箭头用 opa 隐藏而非 hidden，保住值列宽度 */
void rg_mc_row_configure(rg_mc_row_t * row,
                         const char * icon_src,
                         bool transparent_icon,
                         const char * name_text,
                         const char * val_text,
                         bool show_arrows);
void rg_mc_row_set_selected(const rg_mc_row_t * row, bool selected);

/* 步进框：dark_bg6 选深底变体；keep_arrow_space=true 时箭头常驻占位
 * （放大 1.5x 透明显示），编辑态只切换透明度，布局不跳动 */
rg_date_spin_t rg_date_spin_create(lv_obj_t * parent,
                                   const char * init_text,
                                   int32_t box_w,
                                   bool dark_bg6,
                                   bool keep_arrow_space);
void rg_date_spin_set_editing(const rg_date_spin_t * spin, bool editing, bool keep_arrow_space);

/* 回放按钮：highlighted 是"模式激活"标记（如删除模式），与键盘焦点独立，
 * 两者任一成立都亮边框；有焦点时文字也染高亮色 */
void rg_pb_btn_init(rg_pb_btn_t * btn, lv_obj_t * parent, const char * text, int32_t w, int32_t h);
void rg_pb_btn_set_highlight(rg_pb_btn_t * btn, bool highlighted);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_COMPONENTS_H */
