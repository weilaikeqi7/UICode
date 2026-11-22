/*
 * theme_tokens.h —— BS7535 视图层主题设计令牌（颜色 + 不透明度）。
 *
 * 呈现内容：不直接构建界面，为 views/ 下所有视图提供统一色板与透明度常量。
 * 交互关系：纯常量头，无控制器依赖；颜色值以 0xRRGGBB 形式传给 lv_color_hex()。
 * 生命周期：编译期常量，无创建/销毁；语言切换(relocalize)只改文案不改颜色。
 *
 * 语义约定：
 *   - ACCENT_CYAN 是全局"焦点/编辑"高亮色（行编辑态 USER_1、回放焦点边框等）；
 *   - FOCUS_GRAY 是菜单行普通焦点底色（与编辑态青色区分）；
 *   - PRIMARY_GOLD 仅用于分划板"主距离"行（USER_2 状态）；
 *   - MENU_BG / PANEL_DARK 在半透明菜单/播放条搭配下方 OPA 令牌使用，
 *     在弹框/回放卡片等处也以全不透明(255)直接使用。
 */
#ifndef BS7535_THEME_TOKENS_H
#define BS7535_THEME_TOKENS_H

#include <stdint.h>

/* BS7535 主题色板常量（完全替代历史 207 行 ui_theme_manager 链表引擎） */
/* TRANSPARENT 只是占位色：使用处同时把 bg_opa 置 0，实际颜色值不参与显示 */
#define BS_COLOR_TRANSPARENT   0x000000U
/* SIM_BG 仅 Windows 模拟器用作 lv_layer_bottom 底色；真机底层透明以透出视频层 */
#define BS_COLOR_SIM_BG        0x323232U
#define BS_COLOR_TEXT_WHITE    0xFFFFFFU
#define BS_COLOR_ATT_BORDER    0xFAFBFDU /* 姿态角度读数框描边（近白） */
#define BS_COLOR_ACCENT_CYAN   0x2EEEFCU
#define BS_COLOR_SELF_CYAN     0x37F6FAU /* 自检页专用青（边框/Confirm 文字），与焦点青略不同 */
#define BS_COLOR_MENU_BG       0x2E2D2FU
#define BS_COLOR_PANEL_DARK    0x122128U /* 数字编辑格/回放按钮/播放条的深底 */
#define BS_COLOR_BORDER_TEAL   0x316671U /* 默认（未焦点）边框青灰 */
#define BS_COLOR_FOCUS_GRAY    0xC9C9C9U
/* SW_* 四项分别对应 lv_switch 的关闭描边 / 开启描边 / 旋钮描边 / ON-OFF 文字色 */
#define BS_COLOR_SW_OFF_BORDER 0x808080U
#define BS_COLOR_SW_ON_BORDER  0x317170U
#define BS_COLOR_SW_KNOB_BDR   0xE2E6F5U
#define BS_COLOR_SW_LABEL      0xF2F4FBU
#define BS_COLOR_PRIMARY_GOLD  0xFFE08AU
#define BS_COLOR_ICON_GRAY     0xD9D9D9U /* 白色 PNG 图标经 image_recolor 染成的浅灰 */
#define BS_COLOR_ERROR_RED     0xFF3B30U /* 自检"异常"结果文字 */

/* 不透明度令牌：LVGL 0..255 标度（255=不透明），括号内为对应百分比 */
#define BS_OPA_MENU_BG         102U /* 40% */
#define BS_OPA_ROW_FOCUS       76U  /* 30% */
#define BS_OPA_ROW_EDIT        76U  /* 30% */
#define BS_OPA_PRIMARY_GOLD    110U /* ~43% */
#define BS_OPA_ATT_BOX_BG      128U /* 50% */
#define BS_OPA_SELF_PANEL_BG   153U /* 60% (LV_OPA_60) */
#define BS_OPA_PLAYBAR_BG      204U /* 80% */
#define BS_OPA_CAPTION_IDLE    204U /* 80% */

#endif /* BS7535_THEME_TOKENS_H */
