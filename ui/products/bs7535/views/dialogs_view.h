/*
 * dialogs_view.h —— BS7535 全部模态弹框与数字编辑器视图。
 *
 * 呈现内容：关机确认（top 层跨屏）、罗盘校准/格式化/恢复出厂/保存分划板/
 *           保存修改/校零动作 6 个双按钮弹框、系统信息框（单按钮）、
 *           日期/时间/磁偏角/分划板距离 4 个编辑器。
 * 交互关系：12 个弹框/编辑器均在 init 创建即隐藏，且构建时已直接经 i18n 完成首帧
 *           翻译；其中仅 power_off 挂 lv_layer_top() 且在视图 init 自带焦点组、由
 *           ipc_bridge 压入 popup_stack，其余 11 个由 settings_ctrl /
 *           compass_badpixel_ctrl / reticle_ctrl 以隐藏切换 + ui_focus_set_list 管理；
 *           按键事件回调均注册在控制器侧。
 * 生命周期：bs_views_init 创建；power_off 挂 lv_layer_top() 不随主屏销毁，
 *           须在 deinit 显式释放，其余随 main_screen 删除。
 */
#ifndef BS7535_DIALOGS_VIEW_H
#define BS7535_DIALOGS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 系统信息框：75% 文本区 + 25% 单按钮区 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    bs_row_item_t ok_btn;
} bs_info_dialog_t;

/* 日期编辑器：年/月/日三个 spin 行 + Confirm */
typedef struct {
    lv_obj_t *     root;
    bs_row_item1_t year;
    bs_row_item1_t month;
    bs_row_item1_t day;
    bs_row_item_t  confirm;
} bs_date_editor_view_t;

/* 时间编辑器：时/分两个 spin 行 + Confirm */
typedef struct {
    lv_obj_t *     root;
    bs_row_item1_t hour;
    bs_row_item1_t minute;
    bs_row_item_t  confirm;
} bs_time_editor_view_t;

/*
 * 磁偏角 6 位编辑器：digits[0..5] 依次为 符号('+'/'-')、百位、十位、个位、
 * 十分位、百分位（digits[3] 与 digits[4] 间夹 decimal_point）；
 * 注意：焦点加入焦点链与按键事件回调均挂在 digits[i].box 上（而非 .root）。
 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    bs_num_cell_t digits[6];
    lv_obj_t *    decimal_point;
    bs_row_item_t ok_btn;
    bs_row_item_t cancel_btn;
} bs_declination_editor_view_t;

/*
 * 分划板距离 4 位编辑器：digits[0..3] 依次为 千位、百位、十位、个位（0..9999）；
 * 注意：焦点加入焦点链与按键事件回调均挂在 digits[i].box 上（而非 .root）。
 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    bs_num_cell_t digits[4];
    bs_row_item_t ok_btn;
    bs_row_item_t cancel_btn;
} bs_distance_editor_view_t;

typedef struct {
    /* lv_layer_top() 关机确认弹窗 */
    bs_dialog_box_t power_off;
    ui_popup_desc_t power_off_popup;

    /* 主屏通用双按钮弹框 */
    bs_dialog_box_t compass_calib;
    bs_dialog_box_t format_sd;
    bs_dialog_box_t factory_reset;
    bs_dialog_box_t save_reticle;
    bs_dialog_box_t save_changes;
    bs_dialog_box_t zero_action;

    /* 系统信息框（单按钮 Confirm） */
    bs_info_dialog_t info;

    /* 日期 / 时间 / 磁偏角 / 分划板距离编辑器 */
    bs_date_editor_view_t        date_editor;
    bs_time_editor_view_t        time_editor;
    bs_declination_editor_view_t declination;
    bs_distance_editor_view_t    distance_editor;
} bs_dialogs_view_t;

/* 创建全部 12 个弹框/编辑器（默认隐藏，首帧经 i18n 翻译），并为 power_off 建独立焦点组 */
void bs_dialogs_view_init(bs_dialogs_view_t * v, lv_obj_t * main_screen);
/* 显式销毁挂在 lv_layer_top() 的 power_off 控件及其焦点组（其余随 main_screen 释放） */
void bs_dialogs_view_deinit(bs_dialogs_view_t * v);
/* 语言切换后重刷全部弹框/按钮文案（罗盘校准按 st->compass_calib_step 三态重译；st 允许 NULL） */
void bs_dialogs_view_relocalize(bs_dialogs_view_t * v, const bs_state_t * st);
/* 按 st->info_has_wifi 刷新系统信息框正文（true 展示 WiFi 4 行，false 仅展示版本号） */
void bs_dialogs_refresh_info_text(bs_dialogs_view_t * v, const bs_state_t * st);
/* 将磁偏角草稿状态 dec 同步到 declination.digits[0..5] 的显示标签 */
void bs_dialogs_sync_declination_digits(bs_dialogs_view_t * v, const bs_declination_state_t * dec);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_DIALOGS_VIEW_H */
