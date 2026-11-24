/*
 * layout_metrics.h —— rg26c 全部布局坐标/尺寸的唯一定义处
 *
 * 坐标约定：均相对各屏 page 根容器（canvas_w × content_h，顶部居中），
 * 负值表示从右/下缘向内偏移（LV_ALIGN_*_RIGHT/BOTTOM 的 offset）。
 * *_FULL / *_FRAMED 成对宏对应两种画布形态；改布局只动这里，
 * 视图代码不写裸坐标（少量行内微调除外）。
 */
#ifndef RG26C_LAYOUT_METRICS_H
#define RG26C_LAYOUT_METRICS_H

/* RG26C 双画布 (默认全屏 1024x768 / 带边条 960x720@1280x720) 布局度量真源 */
#define RG_DEFAULT_W              1024
#define RG_DEFAULT_H              768
#define RG_FRAMED_CANVAS_W        960
#define RG_FRAMED_CANVAS_H        720
#define RG_FRAME_SIDE_W           160  /* (1280-960)/2：左右边条各 160px */
#define RG_FRAME_BOTTOM_H         48   /* 底部横条高，content_h = canvas_h - 48 */

/* ---- 状态栏与主屏 OSD ---- */
#define RG_TIME_X                 10
#define RG_TIME_Y                 10
#define RG_TIME_W                 224
#define RG_TIME_H                 40
#define RG_MODE_ICON_GAP          10
#define RG_DIR_Y                  10
#define RG_DIR_H                  40
#define RG_AZIMUTH_W              104
#define RG_AZIMUTH_H              32
#define RG_AZIMUTH_GAP_Y          10
#define RG_STATE_X                (-10)
#define RG_STATE_Y                10
#define RG_STATE_H                40
#define RG_STATE_SEP_H            30

#define RG_EXT_BAT_W              80
#define RG_EXT_BAT_H              28
#define RG_EXT_BAT1_Y             60
#define RG_EXT_BAT2_Y             100

#define RG_RECORD_W               114
#define RG_RECORD_H               30
#define RG_RECORD_X_FULL          10
#define RG_RECORD_X_FRAMED        170  /* 160 边条 + 10：录制盒在 layer_top 上按屏幕绝对坐标 */
#define RG_RECORD_Y               71
#define RG_SNAP_X                 10
#define RG_SNAP_Y                 101
#define RG_RANGE_ICON_X           10
#define RG_RANGE_ICON_Y           131

/* ---- 姿态刻度尺 ---- */
#define RG_ROLL_BOX_X             10
#define RG_ROLL_BOX_Y             182
#define RG_ROLL_BOX_W             120
#define RG_ROLL_BOX_H             392
#define RG_ROLL_ARC_D             1125 /* 大圆弧直径：只露左缘弧段近似竖直刻度带 */
#define RG_ROLL_ARC_X             30   /* 弧左缘相对裁剪窗的 X 偏移 */
#define RG_ROLL_LABEL_W           104
#define RG_ROLL_LABEL_H           32
#define RG_ROLL_LABEL_GAP_Y       20

#define RG_PITCH_BOX_X            (-10)
#define RG_PITCH_BOX_Y            182
#define RG_PITCH_BOX_W            120
#define RG_PITCH_BOX_H            392
#define RG_PITCH_SCALE_W          35
#define RG_PITCH_SCALE_H          1690 /* 竖尺总高：181 刻度(-90..90)，≈9px/度，平移滚尺 */
#define RG_PITCH_LABEL_W          104
#define RG_PITCH_LABEL_H          32
#define RG_PITCH_LABEL_GAP_Y      20

/* ---- 双目标测距卡与底部定位栏 ---- */
#define RG_PLATE_X                130
#define RG_PLATE1_Y               71
#define RG_PLATE2_Y               176
#define RG_PLATE_W                320

#define RG_LOCAL_COORD_W          450
#define RG_LOCAL_COORD_H          60
#define RG_LOCAL_COORD_Y          (-10)

/* ---- 右侧 7 槽环形主菜单与二/三级子菜单 ---- */
#define RG_MENU_X                 (-10)
#define RG_MENU_Y                 125
#define RG_MENU_ICON_SIZE         48
#define RG_MENU_ICON_GAP          8
#define RG_MENU_ICON_STEP         56   /* 图标 48 + 间隙 8：环形窗槽位步进 */
#define RG_MENU_VISIBLE_SLOTS     7    /* 顶层环形菜单可视槽数（域总数可达 12） */
#define RG_MENU_SLOTS_BOX_H       400
#define RG_MENU_TOOLTIP_X         (-80)
#define RG_MENU_TOOLTIP_ABS_CY    204  /* tooltip 期望的绝对中心 Y；视图换算成相对 RIGHT_MID 偏移 */

#define RG_SUBMENU_X              (-80)
#define RG_SUBMENU_Y              182
#define RG_MC_NAME_W              210
#define RG_MC_VAL_W               120
#define RG_MC_PAD_H               12
#define RG_MC_PAD_V               10

#define RG_HINT_OFFSET_X          (-20)
#define RG_HINT_CALIB_OFFSET_X    150
#define RG_HINT_OFFSET_Y          (-150)

/* ---- 自检页 ---- */
#define RG_SELF_PANEL_W           650
#define RG_SELF_HEADER_H          40
#define RG_SELF_ITEM_H            26
#define RG_SELF_ITEM_GAP          18
#define RG_SELF_ITEM_PAD          20
#define RG_SELF_ITEM_NAME_X       28

/* ---- 回放列表页与视频播放条 ---- */
#define RG_PB_MARGIN_X            16
#define RG_PB_FILTER_Y_FULL       28
#define RG_PB_FILTER_Y_FRAMED     16
#define RG_PB_FILTER_GAP          4
#define RG_PB_BTN_SMALL_W         72
#define RG_PB_BTN_MODE_W          176
#define RG_PB_BTN_BACK_W          100
#define RG_PB_BTN_H               36
#define RG_PB_SPIN_W              60
#define RG_PB_MODE_PLAY_X         (-200)
#define RG_PB_MODE_DEL_X          (-16)
#define RG_PB_GRID_Y_FULL         80
#define RG_PB_GRID_Y_FRAMED       68
#define RG_PB_PAGER_B_FULL        40
#define RG_PB_PAGER_B_FRAMED      12
#define RG_PB_PAGER_GAP           10

#define RG_PB_THUMB_COLS          4
#define RG_PB_THUMB_ROWS          3
#define RG_PB_THUMB_W             204
#define RG_PB_THUMB_IMG_H         153
#define RG_PB_THUMB_H             173
#define RG_PB_THUMB_V_GAP         6

#define RG_PB_TABLE_W             928
#define RG_PB_TABLE_HDR_H         36
#define RG_PB_TABLE_ROW_H         42
#define RG_PB_COL_NAME_W          300
#define RG_PB_COL_SIZE_W          199
#define RG_PB_COL_DUR_W           220
#define RG_PB_COL_TIME_W          209

#define RG_PLAYBAR_W              750
#define RG_PLAYBAR_H              96
#define RG_PLAYBAR_Y              (-20)

#endif /* RG26C_LAYOUT_METRICS_H */
