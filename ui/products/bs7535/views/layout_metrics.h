#ifndef BS7535_LAYOUT_METRICS_H
#define BS7535_LAYOUT_METRICS_H

/* BS7535 (1280x1024, 1.25x) 全部几何度量唯一真源（含 4 处原漏缩放修复） */
#define BS_SCREEN_W               1280
#define BS_SCREEN_H               1024

/* ---- 菜单版式 ---- */
#define BS_MENU_L1_X              25
#define BS_MENU_TOP_Y             96
#define BS_MENU_L1_W              225
#define BS_MENU_L1_H              535
#define BS_MENU_L2_LRF_W          200
#define BS_MENU_L2_STD_W          200
#define BS_MENU_L2_SETTINGS_W     219
#define BS_MENU_L2_RETICLE_W      225
#define BS_MENU_L2_BADPIXEL_W     219
#define BS_MENU_L3_DIST_W         288
#define BS_MENU_L3_DIST_ROWS_W    225
#define BS_MENU_L4_CALIB_W        225
#define BS_MENU_LAYER_GAP         12
#define BS_MENU_TITLE_W           375
#define BS_MENU_TITLE_DY          19
#define BS_MENU_ROWS_Y            63
#define BS_MENU_SUB_Y             163
#define BS_MENU_TOP_ROWS_PER_PAGE 7
#define BS_MENU_TOP_ROW_COUNT     21

/* ---- 组件行尺寸 ---- */
#define BS_ROW_H                  68
#define BS_ROW_ITEM_H             51
#define BS_ROW_PAD_L              20
#define BS_ROW_PAD_R              45
#define BS_ROW_PAD_V              13
#define BS_ROW_PAD_COL            13
#define BS_SPACER_W               25
#define BS_SW_W                   68
#define BS_SW_H                   28
/* 修复 #3：68x28 开关内 ON/OFF 文字偏移 1.25x 缩放（原漏缩放为 12/22） */
#define BS_SW_OFF_X               28
#define BS_SW_ON_X                15
#define BS_SW_LABEL_Y             (-1)
#define BS_ITEM1_LEFT_X           20
#define BS_ITEM1_LABEL_X          38
#define BS_ITEM1_LABEL_W          83
#define BS_ITEM1_LABEL_H          26
#define BS_ITEM1_RIGHT_X          120
#define BS_STANDBY_LABEL_W        100
#define BS_STANDBY_LABEL_H        34
#define BS_STANDBY_RIGHT_X        138
#define BS_DIST_PILL_SIZE         43
#define BS_MC_L1_W                183
#define BS_MC_L2_W                88
#define BS_MC_PAD_H               15
#define BS_MC_PAD_V               13

/* ---- 弹框与数字编辑器 ---- */
#define BS_DLG_W                  383
#define BS_DLG_H                  166
#define BS_DLG_X                  500
#define BS_DLG_Y                  163
/* 修复 #1：L3 Modify 距离编辑框相对偏移 1.25x 缩放（原漏缩放为 190 导致压住三级菜单） */
#define BS_DLG_MODIFY_DX          237
#define BS_DLG_INFO_W             538
#define BS_DLG_INFO_H             263
#define BS_DLG_DECL_W             450
#define BS_DLG_DECL_X             475
#define BS_NUM_W                  45
#define BS_NUM_H                  75
#define BS_NUM_BOX_W              45
#define BS_NUM_BOX_H              48
#define BS_NUM_LABEL_DY           (-4)
#define BS_NUM_PAD_COL            25

/* ---- 状态栏与 OSD ---- */
#define BS_STATUS_BAR_H           63
#define BS_STATUS_PAD_L           23
#define BS_STATUS_PAD_COL         30
#define BS_STATUS_ZOOM_W          81
#define BS_STATUS_ZOOM_BOX        35
#define BS_STATUS_ZOOM_BOX_X      44
#define BS_STATUS_BAT_PAD_R       (-13)
#define BS_RANGE_BOX_W            150
#define BS_RANGE_BOX_H            50
#define BS_RANGE_BOX_X            (-25)
#define BS_RANGE_BOX_Y            50
#define BS_RECORD_X               (-25)
#define BS_RECORD_Y               13
#define BS_SNAP_X                 13
#define BS_SNAP_Y                 89

/* ---- 姿态刻度 ---- */
#define BS_ATT_YAW_W              278
#define BS_ATT_YAW_H              55
#define BS_ATT_YAW_SCALE_W        243
#define BS_ATT_YAW_TICK_LEN       20
#define BS_ATT_YAW_TICK_W         5
#define BS_ATT_ROLL_W             116
#define BS_ATT_ROLL_H             390
#define BS_ATT_ROLL_X             25
#define BS_ATT_ROLL_SCALE_BOX_W   98
#define BS_ATT_ROLL_SCALE_BOX_H   345
#define BS_ATT_ROLL_ARC_D         781
#define BS_ATT_ROLL_LABEL_X       18
/* 修复 #4：Roll/Pitch 箭头偏移 1.25x 缩放（原漏缩放为 -5/5） */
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
#define BS_ATT_LABEL_H            31

/* ---- 自检页与播放条 ---- */
#define BS_SELF_PANEL_W           813
#define BS_SELF_HEADER_H          50
#define BS_SELF_ITEM_H            25
#define BS_SELF_ITEM_GAP          30
#define BS_SELF_ITEM_PAD          15
#define BS_SELF_ITEM_NAME_X       35
#define BS_PLAYBAR_W              938
#define BS_PLAYBAR_H              120
#define BS_PLAYBAR_Y              (-25)
#define BS_PLAYBAR_BTN_OFFSET     63

/* ---- 回放列表页 ---- */
#define BS_PB_MARGIN_X            25
#define BS_PB_STORAGE_Y           25
#define BS_PB_FILTER_Y            84
#define BS_PB_FILTER_GAP          8
#define BS_PB_BTN_H               52
/* 修复 #2：回放过滤数字框高度 1.25x 缩放为 35（原漏缩放为 28 导致 19px 字号拥挤） */
#define BS_PB_SPIN_H              35
#define BS_PB_ALL_W               83
#define BS_PB_YEAR_W              69
#define BS_PB_FIELD_W             54
#define BS_PB_SEARCH_W            114
#define BS_PB_PREVIEW_X           860
#define BS_PB_PREVIEW_W           193
#define BS_PB_DELETE_X            1096
#define BS_PB_DELETE_W            176
#define BS_PB_LIST_Y              161
#define BS_PB_LIST_W              1230
#define BS_PB_TABLE_HDR_H         60
#define BS_PB_TABLE_ROW_H         58
#define BS_PB_COL_NAME_W          395
#define BS_PB_COL_SIZE_W          254
#define BS_PB_COL_DUR_W           300
#define BS_PB_COL_TIME_W          281
#define BS_PB_THUMB_GRID_H        729
#define BS_PB_THUMB_COLS          4
#define BS_PB_THUMB_ROWS          3
#define BS_PB_THUMB_W             240
#define BS_PB_THUMB_H             212
#define BS_PB_THUMB_CARD_H        180
#define BS_PB_THUMB_CAPTION_Y     183
#define BS_PB_PAGER_Y             (-82)
#define BS_PB_PAGER_GAP           20
#define BS_PB_BACK_W              125
#define BS_PB_PREV_W              124
#define BS_PB_PAGE_W              53
#define BS_PB_NEXT_W              86

#endif /* BS7535_LAYOUT_METRICS_H */
