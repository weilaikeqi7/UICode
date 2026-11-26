/*
 * theme_tokens.h —— BS7535 方案A + 高可读调色板（Scheme 1 Clarity）单一真源。
 *
 * 评审后只需修改本文件宏值即可全局调整配色、透明度、圆角与描边宽度。
 */
#ifndef BS7535_THEME_TOKENS_H
#define BS7535_THEME_TOKENS_H

#include <stdint.h>

/* ---- 基础层与模拟器底色 ---- */
#define BS_COLOR_TRANSPARENT    0x000000U
#define BS_COLOR_SIM_BG         0x18251FU /* 模拟器下模拟双光热像背景，真机为全透明 */

/* ---- 语义强调色 ---- */
#define BS_COL_ACCENT           0x22E584U /* 战术主绿：焦点边框、激活徽章、ON开关、确认态 */
#define BS_COL_AMBER            0xF5B82EU /* 琥珀金：行内 LOCK 编辑态、测距倒计时、测距读数 */
#define BS_COL_DANGER           0xFF4D4FU /* 警示红：删除模式、复位/格式化/恢复出厂、异常/低电 */
#define BS_COL_CYAN             0x38BDF8U /* 冻结青：画面冻结 FREEZE 状态徽章 */

/* ---- 文字与图标色（Scheme 1 高对比清晰方案） ---- */
#define BS_COL_TEXT_PRIMARY     0xFFFFFFU /* 纯白：HUD 主数值、菜单项标题/当前值、弹框正文 */
#define BS_COL_TEXT_SECONDARY   0xCFE8DAU /* 浅薄荷白：页脚提示、层级标签、未激活图标、关闭态开关滑块 */
#define BS_COL_TEXT_MUTED       0x94B5A3U /* 柔和灰绿：禁用项、次级分隔说明 */
#define BS_COL_TEXT_DARK        0x06140CU /* 深绿黑：浅绿高亮徽章内部文字 */

/* ---- 玻璃面板与控件底色 ---- */
#define BS_COL_HUD_BG           0x08130EU /* TopBar / BottomBar 深绿玻璃底 */
#define BS_COL_DRAWER_BG        0x0A1711U /* 左侧菜单抽屉底 */
#define BS_COL_CARD_BG          0x0C1C15U /* 浮层卡片/弹框/回放容器底 */
#define BS_COL_SURFACE_DARK     0x06100BU /* 缩略图无图底 / 输入格底 / OFF 开关轨道 */
#define BS_COL_BORDER_SUBTLE    0x1E4631U /* 静态弱描边 */
#define BS_COL_DIVIDER          0x1B3B2BU /* 行分隔线 */
#define BS_COL_ARROW_BTN_BG     0x234252U /* LOCK 编辑左右微调箭头方块底 */

/* ---- 兼容旧标识别名（便于模块渐进引用） ---- */
#define BS_COLOR_TEXT_WHITE     BS_COL_TEXT_PRIMARY
#define BS_COLOR_ATT_BORDER     BS_COL_TEXT_SECONDARY

/* ---- 不透明度（LVGL 0..255） ---- */
#define BS_OPA_HUD_BG           180U /* ~70% TopBar/BottomBar */
#define BS_OPA_DRAWER_BG        232U /* ~91% 左侧抽屉 */
#define BS_OPA_CARD_BG          236U /* ~92% 辅助卡片/模态框 */
#define BS_OPA_PILL_BG          180U
#define BS_OPA_BORDER_IDLE      90U  /* 静态边框 ~35% */
#define BS_OPA_ROW_FOCUS        42U  /* 普通焦点行 ~16% 主绿底 */
#define BS_OPA_ROW_LOCK         48U  /* LOCK 编辑 ~19% 琥珀底 */
#define BS_OPA_ROW_DANGER       42U  /* 危险操作 ~16% 红色底 */
#define BS_OPA_ATT_BOX_BG       200U /* 姿态读数胶囊 */
#define BS_OPA_FULLSCREEN_BAR   190U /* A05 全屏回放顶/底条 */

/* ---- 圆角与线宽 ---- */
#define BS_RADIUS_PANEL         12
#define BS_RADIUS_CARD          10
#define BS_RADIUS_ROW           8
#define BS_RADIUS_PILL          6
#define BS_BORDER_THIN          1
#define BS_BORDER_FOCUS         2

#endif /* BS7535_THEME_TOKENS_H */
