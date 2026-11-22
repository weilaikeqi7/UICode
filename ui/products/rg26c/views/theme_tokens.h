/*
 * theme_tokens.h —— rg26c 视觉 Token（产品层，仅本目录视图引用）
 *
 * 颜色以 0xRRGGBB 宏 + 配套 opa 宏成对定义（LVGL 的 bg_opa 与 bg_color
 * 分离，半透明底须两者同时设置）；同一色值按用途拆成多个 Token
 * （如 BG2 与 BG3/BG4、BG1 与 BG6 同色不同 opa），改主题时按语义批量调整。
 */
#ifndef RG26C_THEME_TOKENS_H
#define RG26C_THEME_TOKENS_H

/* RG26C 视觉色彩与不透明度 Token 唯一真源 */
#define RG_COLOR_BG1          0x122128U /* 状态栏/时间/罗盘/坐标/提示框/播放条深青黑底 */
#define RG_OPA_BG1            153U      /* 60% */

#define RG_COLOR_BG2          0x2E2D2FU /* 自检/二三级菜单/图标说明/弹窗灰黑底 */
#define RG_OPA_BG2            153U      /* 60% */

#define RG_COLOR_BG3          0x2E2D2FU /* 自检标题/弹窗聚焦按钮/回放根屏不透明底 */
#define RG_OPA_BG3            255U      /* 100% */

#define RG_COLOR_BG4          0x2E2D2FU /* 二级菜单标题栏底 */
#define RG_OPA_BG4            255U      /* 100% */

#define RG_COLOR_BG5          0xFFFFFFU /* 菜单行聚焦高亮底 */
#define RG_OPA_BG5            51U       /* 20% */

#define RG_COLOR_BG6          0x122128U /* 硬件边条/回放按钮/日期数字框/表头/缩略图底 */
#define RG_OPA_BG6            255U      /* 100% */
#define RG_OPA_BOTTOM_BAR     77U       /* 30% (LV_OPA_30) */

#define RG_COLOR_TRANSPARENT  0x000000U
#define RG_OPA_TRANSPARENT    0U

#define RG_COLOR_TEXT1        0xFFFFFFU /* 常规主文本 */
#define RG_COLOR_TEXT2        0x37F6FAU /* 强调/焦点/激活青色文本 */

#define RG_COLOR_BORDER1      0x3AACAEU /* 状态栏/时间/罗盘/坐标/菜单面板边框 */
#define RG_COLOR_BORDER2      0x37F6FAU /* 自检/弹窗/角标/聚焦按钮亮青边框 */
#define RG_COLOR_BORDER3      0x708383U /* 按钮/日期框/缩略图默认灰青边框 */

#define RG_COLOR_SCALE_ORANGE 0xFF8C00U /* 姿态刻度当前角度指示段高亮橙色 */
#define RG_COLOR_ERROR_RED    0xFF3B30U /* 自检异常红 */
#define RG_COLOR_ALERT_RED    0xFF0000U /* SD 容量 <10% 告警红 */
#define RG_COLOR_GPS_OFF_GRAY 0xADADADU /* 卫星定位关闭时图标置灰 */
#define RG_COLOR_SIM_BG       0x323232U /* Windows 模拟器底层背景 */

#endif /* RG26C_THEME_TOKENS_H */
