/*
 * attitude_view.h —— BS7535 姿态刻度视图（罗盘 Yaw / 横滚 Roll / 俯仰 Pitch）。
 *
 * 呈现内容：主屏顶部方位罗盘（±45° 滑动窗口 + 八方位字母）、左侧横滚圆弧
 *           刻度（超大直径整圆只露左缘弧）、右侧俯仰竖直刻度条（长条平移裁剪），
 *           Roll/Pitch 各带青底读数框与指示箭头。
 * 交互关系：IPC 姿态通知经 ipc/bs_ipc_bridge.c 调 bs_attitude_update 刷新；
 *           video_ctrl 负责罗盘/倾斜仪开关显隐，menu_view 在菜单开合时控 Roll 避让。
 * 生命周期：bs_views_init/deinit 创建销毁；lv_style_t 全部归属本结构体，
 *           deinit 时逐个 reset，避免重建泄漏。
 */
#ifndef BS7535_ATTITUDE_VIEW_H
#define BS7535_ATTITUDE_VIEW_H

#include "lvgl/lvgl.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * yaw_box;
    lv_obj_t * yaw_arrow;
    lv_obj_t * yaw_scale_box;
    lv_obj_t * yaw_scale;

    lv_obj_t * roll_box;
    lv_obj_t * roll_scale_box;
    lv_obj_t * roll_scale;
    lv_obj_t * roll_label_box;
    lv_obj_t * roll_label;
    lv_obj_t * roll_arrow;

    lv_obj_t * pitch_box;
    lv_obj_t * pitch_scale_box;
    lv_obj_t * pitch_scale;
    lv_obj_t * pitch_label_box;
    lv_obj_t * pitch_label;
    lv_obj_t * pitch_arrow;

    /* 样式归属结构体并在 deinit 时 reset，彻底消除 static lv_style_init 重建泄漏 */
    lv_style_t yaw_ind_style;
    lv_style_t yaw_minor_style;
    lv_style_t yaw_main_style;
    lv_style_t roll_ind_style;
    lv_style_t roll_minor_style;
    lv_style_t roll_main_style;
    lv_style_t pitch_ind_style;
    lv_style_t pitch_minor_style;
    lv_style_t pitch_main_style;
    bool       styles_inited;

    /* 罗盘 3 个主刻度标签（左/中/右）+ NULL 终止，随窗口滑动重算八方位字母 */
    const char * yaw_labels[4];
    /* 解卷绕累计角：原始 yaw 在 0/360 处跳变，按相邻差值(±180 判跨圈)累加，
     * 使窗口 range 连续平移不闪跳 */
    float        yaw_unwrapped;
    float        last_yaw_raw;
    bool         yaw_initialized;
    /* 俯仰刻度条实测像素/度：init 时 update_layout 后按实际高度换算，
     * update 据此把角度转成平移量 */
    float        pitch_px_per_deg;
    bool         pitch_initialized;
} bs_attitude_view_t;

void bs_attitude_view_init(bs_attitude_view_t * v, lv_obj_t * main_screen);
void bs_attitude_view_deinit(bs_attitude_view_t * v);

/*
 * 姿态刷新入口：bridge 收到 IPC 姿态通知后调用，一次更新三套刻度与读数。
 * 参数单位均为度（°）：yaw_deg 归一化至 [0, 360) 并解卷绕连续滑窗；
 * roll_deg 钳位至 [-180, 180]；pitch_deg 钳位至 [-90, 90]。
 */
void bs_attitude_update(bs_attitude_view_t * v, float yaw_deg, float roll_deg, float pitch_deg);
/* 罗盘开关（设置项） */
void bs_attitude_set_compass_visible(bs_attitude_view_t * v, bool visible);
/* 倾斜开关 + 菜单开合联动：菜单打开时 Roll 与左侧菜单重叠，需强制隐藏 */
void bs_attitude_set_tilt_visible(bs_attitude_view_t * v, bool visible, bool menu_open);
/* 单独控制 Roll 显隐 */
void bs_attitude_set_roll_visible(bs_attitude_view_t * v, bool visible);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_ATTITUDE_VIEW_H */
