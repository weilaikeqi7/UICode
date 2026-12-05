/*
 * dialogs_view.h —— ZK1756 全部模态弹框与数字编辑器视图。
 *
 * 呈现内容：关机确认（top 层跨屏）、罗盘校准/格式化/恢复出厂/保存分划板/
 *           保存修改/校零动作 6 个双按钮弹框、系统信息框（单按钮）、
 *           日期/时间/磁偏角/分划板距离 4 个编辑器。
 * 交互关系：12 个弹框/编辑器均在 init 创建即隐藏，且构建时已直接经 i18n 完成首帧
 *           翻译；其中仅 power_off 挂 lv_layer_top() 且在视图 init 自带焦点组、由
 *           ipc_bridge 压入 popup_stack，其余 11 个由 settings_ctrl /
 *           compass_badpixel_ctrl / reticle_ctrl 以隐藏切换 + ui_focus_set_list 管理；
 *           按键事件回调均注册在控制器侧。
 * 生命周期：zk_views_init 创建；power_off 挂 lv_layer_top() 不随主屏销毁，
 *           须在 deinit 显式释放，其余随 main_screen 删除。
 */
#ifndef ZK1756_DIALOGS_VIEW_H
#define ZK1756_DIALOGS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 系统信息框：75% 文本区 + 25% 单按钮区 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    zk_row_item_t ok_btn;
} zk_info_dialog_t;

/* 日期编辑器：年/月/日三个 spin 行 + Confirm */
typedef struct {
    lv_obj_t *     root;
    zk_row_item1_t year;
    zk_row_item1_t month;
    zk_row_item1_t day;
    zk_row_item_t  confirm;
} zk_date_editor_view_t;

/* 时间编辑器：时/分两个 spin 行 + Confirm */
typedef struct {
    lv_obj_t *     root;
    zk_row_item1_t hour;
    zk_row_item1_t minute;
    zk_row_item_t  confirm;
} zk_time_editor_view_t;

/*
 * 磁偏角 6 位编辑器：digits[0..5] 依次为 符号('+'/'-')、百位、十位、个位、
 * 十分位、百分位（digits[3] 与 digits[4] 间夹 decimal_point）；
 * 注意：焦点加入焦点链与按键事件回调均挂在 digits[i].box 上（而非 .root）。
 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    zk_num_cell_t digits[6];
    lv_obj_t *    decimal_point;
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_declination_editor_view_t;

/*
 * 分划板距离 4 位编辑器：digits[0..3] 依次为 千位、百位、十位、个位（0..9999）；
 * 注意：焦点加入焦点链与按键事件回调均挂在 digits[i].box 上（而非 .root）。
 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    zk_num_cell_t digits[4];
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_distance_editor_view_t;

typedef struct {
    /* lv_layer_top() 关机确认弹窗 */
    zk_dialog_box_t power_off;
    ui_popup_desc_t power_off_popup;

    /* 主屏通用双按钮弹框 */
    zk_dialog_box_t compass_calib;
    zk_dialog_box_t format_sd;
    zk_dialog_box_t factory_reset;
    zk_dialog_box_t save_reticle;
    zk_dialog_box_t save_changes;
    zk_dialog_box_t zero_action;

    /* 系统信息框（单按钮 Confirm） */
    zk_info_dialog_t info;

    /* 日期 / 时间 / 磁偏角 / 分划板距离编辑器 */
    zk_date_editor_view_t        date_editor;
    zk_time_editor_view_t        time_editor;
    zk_declination_editor_view_t declination;
    zk_distance_editor_view_t    distance_editor;
} zk_dialogs_view_t;

/* 创建全部 12 个弹框/编辑器（默认隐藏，首帧经 i18n 翻译），并为 power_off 建独立焦点组 */
void zk_dialogs_view_init(zk_dialogs_view_t * v, lv_obj_t * main_screen);
/* 显式销毁挂在 lv_layer_top() 的 power_off 控件及其焦点组（其余随 main_screen 释放） */
void zk_dialogs_view_deinit(zk_dialogs_view_t * v);
/* 语言切换后重刷全部弹框/按钮文案（罗盘校准按 st->compass_calib_step 三态重译；st 允许 NULL） */
void zk_dialogs_view_relocalize(zk_dialogs_view_t * v, const zk_state_t * st);
/* 按外置弹窗类型动态配置 lv_layer_top() 弹窗形态与焦点组（1=正在关机, 2=是否关机, 4=测距未打开） */
void zk_dialogs_configure_ext_dialog(zk_dialogs_view_t * v, zk_ext_dialog_t kind);
/* 按 st->info_has_wifi 刷新系统信息框正文（true 展示 WiFi 4 行，false 仅展示版本号） */
void zk_dialogs_refresh_info_text(zk_dialogs_view_t * v, const zk_state_t * st);
/* 将磁偏角草稿状态 dec 同步到 declination.digits[0..5] 的显示标签 */
void zk_dialogs_sync_declination_digits(zk_dialogs_view_t * v, const zk_declination_state_t * dec);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_DIALOGS_VIEW_H */
