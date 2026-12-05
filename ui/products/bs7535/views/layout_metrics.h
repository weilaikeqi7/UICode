/*
 * layout_metrics.h —— BS7535 (1280x1024) 全部几何度量单一真源。
 *
 * 坐标以 1280x1024 为基准，回放卡片按严格 5:4 (280x224) 设计，
 * 左侧抽屉 (24..424) 与右侧辅助卡片 (448..1256) 在水平方向物理隔离，零重叠。
 */
#ifndef BS7535_LAYOUT_METRICS_H
#define BS7535_LAYOUT_METRICS_H

#define BS_SCREEN_W               1280
#define BS_SCREEN_H               1024

/* ---- 顶部与底部统一 HUD 状态栏 (A01-A25) ---- */
#define BS_TOP_BAR_H              64
#define BS_BOT_BAR_H              64
#define BS_BOT_BAR_Y              (BS_SCREEN_H - BS_BOT_BAR_H) /* 960 */
#define BS_HUD_PAD_X              24

#define BS_HUD_MODE_PILL_W        116
#define BS_HUD_MODE_PILL_H        40
#define BS_HUD_COUNTDOWN_W        66
#define BS_HUD_COUNTDOWN_H        34
#define BS_HUD_HEADING_PILL_W     104
#define BS_HUD_HEADING_PILL_H     36
#define BS_HUD_CAM_ICON_W         36
#define BS_HUD_CAM_ICON_H         28

#define BS_HUD_FREEZE_W           104
#define BS_HUD_FREEZE_H           36
#define BS_HUD_BOTRIGHT_W         356 /* 容纳 100% / 19% ! 与日期时间，不裁切左端 */
#define BS_HUD_BOTRIGHT_H         36

/* ---- 左侧单抽屉系统 (A02-A25) ---- */
#define BS_DRAWER_X               24
#define BS_DRAWER_Y               82
#define BS_DRAWER_W               400
#define BS_DRAWER_H               860
#define BS_DRAWER_PAD_X           20
#define BS_DRAWER_HDR_H           56
#define BS_DRAWER_LIST_Y          72
#define BS_DRAWER_LIST_H          768
#define BS_DRAWER_ROW_W           360
#define BS_DRAWER_ROW_H           54
#define BS_DRAWER_ROW_GAP         6
#define BS_DRAWER_MAX_ROWS        21U /* 20 个分划距离槽 + 1 个新增行 */

#define BS_SW_W                   58
#define BS_SW_H                   28

/* ---- 右侧辅助浮层卡片 (零重叠避让左侧抽屉) ---- */
#define BS_AUX_CARD_X             448
#define BS_AUX_CARD_Y             82
#define BS_AUX_CARD_W             420
#define BS_AUX_INFO_W             520
#define BS_AUX_CALIB_X            24
#define BS_AUX_CALIB_Y            104
#define BS_AUX_CALIB_W            680
#define BS_AUX_CALIB_H            660
#define BS_AUX_CAL_SAVE_X         744
#define BS_AUX_CAL_SAVE_Y         280
#define BS_AUX_CAL_SAVE_W         490
#define BS_AUX_CAL_SAVE_H         280
#define BS_AUX_DIST_W             420
#define BS_AUX_DIST_H             210

/* ---- 回放中心面板（方案 5A：4列x2行，严格 5:4 纯缩略图网格，零列表模式） ---- */
#define BS_PB_PANEL_X             24
#define BS_PB_PANEL_Y             82
#define BS_PB_PANEL_W             1232
#define BS_PB_PANEL_H             862
#define BS_PB_PAD_X               24
#define BS_PB_INFO_Y              20
#define BS_PB_CTRL_Y              64
#define BS_PB_CTRL_H              46
#define BS_PB_GRID_Y              128
#define BS_PB_GRID_W              1184
#define BS_PB_GRID_H              628
#define BS_PB_FOOT_Y              792
#define BS_PB_FOOT_H              48

#define BS_PB_GRID_COLS           4U
#define BS_PB_GRID_ROWS           2U
#define BS_PB_PAGE_SIZE           8U  /* 4x2 <= 协议上限 12 */
#define BS_PB_CARD_W              280
#define BS_PB_CARD_H              300
#define BS_PB_THUMB_W             280 /* 严格 5:4 = 280 / 224 = 1.250 */
#define BS_PB_THUMB_H             224
#define BS_PB_CAPTION_H           76
#define BS_PB_COL_GAP             21  /* 4*280 + 3*21 = 1183 <= 1184 */
#define BS_PB_ROW_GAP             24  /* 2*300 + 24 = 624 <= 628 */

/* ---- 姿态标尺 (Roll_L / Pitch_R；顶部旧 Yaw 已并入 TopBar) ---- */
#define BS_ATT_ROLL_W             116
#define BS_ATT_ROLL_H             390
#define BS_ATT_ROLL_X             25
#define BS_ATT_ROLL_SCALE_BOX_W   98
#define BS_ATT_ROLL_SCALE_BOX_H   345
#define BS_ATT_ROLL_ARC_D         781
#define BS_ATT_ROLL_LABEL_X       18
#define BS_ATT_ROLL_ARROW_DX      (-6)

#define BS_ATT_PITCH_W            125
#define BS_ATT_PITCH_H            390
#define BS_ATT_PITCH_X            (-25)
#define BS_ATT_PITCH_SCALE_BOX_H  348
#define BS_ATT_PITCH_SCALE_W      29
#define BS_ATT_PITCH_SCALE_H      1175
#define BS_ATT_PITCH_ARROW_DX     6
#define BS_ATT_TICK_MAJOR         26
#define BS_ATT_TICK_MINOR         15
#define BS_ATT_LABEL_H            34
#define BS_ATT_BOX_RADIUS         6
#define BS_ATT_BOX_PAD            6

/* ---- 开机自检屏 (A00，6 项 [0..5]) ---- */
#define BS_SELF_PANEL_W           680
#define BS_SELF_PANEL_H           500
#define BS_SELF_ROW_H             52

/* ---- 全局确认弹框 / Toast / 低电横幅 (lv_layer_top) ---- */
#define BS_MODAL_W                480
#define BS_MODAL_H                248
#define BS_TOAST_Y                82
#define BS_LOWBAT_W               320
#define BS_LOWBAT_H               48

#endif /* BS7535_LAYOUT_METRICS_H */
