#ifndef ZK1756_LAYOUT_METRICS_H
#define ZK1756_LAYOUT_METRICS_H

/* ZK1756 (1024x768) 全部几何度量唯一真源 */
#define ZK_SCREEN_W               1024
#define ZK_SCREEN_H               768

/* ---- 菜单版式 ---- */
#define ZK_MENU_L1_X              20
#define ZK_MENU_TOP_Y             77
#define ZK_MENU_L1_W              180
#define ZK_MENU_L1_H              428
#define ZK_MENU_L2_LRF_W          160
#define ZK_MENU_L2_STD_W          160
#define ZK_MENU_L2_SETTINGS_W     175
#define ZK_MENU_L2_RETICLE_W      180
#define ZK_MENU_L2_BADPIXEL_W     175
#define ZK_MENU_L3_DIST_W         230
#define ZK_MENU_L3_DIST_ROWS_W    180
#define ZK_MENU_L4_CALIB_W        180
#define ZK_MENU_LAYER_GAP         10
#define ZK_MENU_TITLE_W           300
#define ZK_MENU_TITLE_DY          15
#define ZK_MENU_ROWS_Y            50
#define ZK_MENU_SUB_Y             130
#define ZK_MENU_TOP_ROWS_PER_PAGE 7
#define ZK_MENU_TOP_ROW_COUNT     21

/* ---- 组件行尺寸 ---- */
#define ZK_ROW_H                  54
#define ZK_ROW_ITEM_H             41
#define ZK_ROW_PAD_L              16
#define ZK_ROW_PAD_R              36
#define ZK_ROW_PAD_V              10
#define ZK_ROW_PAD_COL            10
#define ZK_SPACER_W               20
#define ZK_SW_W                   54
#define ZK_SW_H                   22
#define ZK_SW_OFF_X               22
#define ZK_SW_ON_X                12
#define ZK_SW_LABEL_Y             (-1)
#define ZK_ITEM1_LEFT_X           16
#define ZK_ITEM1_LABEL_X          30
#define ZK_ITEM1_LABEL_W          66
#define ZK_ITEM1_LABEL_H          21
#define ZK_ITEM1_RIGHT_X          96
#define ZK_STANDBY_LABEL_W        80
#define ZK_STANDBY_LABEL_H        27
#define ZK_STANDBY_RIGHT_X        110
#define ZK_DIST_PILL_SIZE         34
#define ZK_MC_L1_W                146
#define ZK_MC_L2_W                70
#define ZK_MC_PAD_H               12
#define ZK_MC_PAD_V               10

/* ---- 弹框与数字编辑器 ---- */
#define ZK_DLG_W                  306
#define ZK_DLG_H                  133
#define ZK_DLG_X                  400
#define ZK_DLG_Y                  130
#define ZK_DLG_MODIFY_DX          190
#define ZK_DLG_INFO_W             430
#define ZK_DLG_INFO_H             210
#define ZK_DLG_DECL_W             360
#define ZK_DLG_DECL_X             380
#define ZK_NUM_W                  36
#define ZK_NUM_H                  60
#define ZK_NUM_BOX_W              36
#define ZK_NUM_BOX_H              38
#define ZK_NUM_LABEL_DY           (-3)
#define ZK_NUM_PAD_COL            20

/* ---- 状态栏与 OSD ---- */
#define ZK_STATUS_BAR_H           50
#define ZK_STATUS_PAD_L           18
#define ZK_STATUS_PAD_COL         24
#define ZK_STATUS_ZOOM_W          65
#define ZK_STATUS_ZOOM_BOX        28
#define ZK_STATUS_ZOOM_BOX_X      35
#define ZK_STATUS_BAT_PAD_R       (-10)
#define ZK_RANGE_BOX_W            120
#define ZK_RANGE_BOX_H            40
#define ZK_RANGE_BOX_X            (-20)
#define ZK_RANGE_BOX_Y            40
#define ZK_RECORD_X               (-20)
#define ZK_RECORD_Y               10
#define ZK_SNAP_X                 10
#define ZK_SNAP_Y                 71

/* ---- 姿态刻度 ---- */
#define ZK_ATT_YAW_W              222
#define ZK_ATT_YAW_H              44
#define ZK_ATT_YAW_SCALE_W        194
#define ZK_ATT_YAW_TICK_LEN       16
#define ZK_ATT_YAW_TICK_W         4
#define ZK_ATT_ROLL_W             93
#define ZK_ATT_ROLL_H             312
#define ZK_ATT_ROLL_X             20
#define ZK_ATT_ROLL_SCALE_BOX_W   78
#define ZK_ATT_ROLL_SCALE_BOX_H   276
#define ZK_ATT_ROLL_ARC_D         625
#define ZK_ATT_ROLL_LABEL_X       14
#define ZK_ATT_ROLL_ARROW_DX      (-5)
#define ZK_ATT_PITCH_W            100
#define ZK_ATT_PITCH_H            312
#define ZK_ATT_PITCH_X            (-20)
#define ZK_ATT_PITCH_SCALE_BOX_H  278
#define ZK_ATT_PITCH_SCALE_W      23
#define ZK_ATT_PITCH_SCALE_H      940
#define ZK_ATT_PITCH_ARROW_DX     5
#define ZK_ATT_TICK_MAJOR         21
#define ZK_ATT_TICK_MINOR         12
#define ZK_ATT_LABEL_H            25

/* ---- 自检页与播放条 ---- */
#define ZK_SELF_PANEL_W           650
#define ZK_SELF_HEADER_H          40
#define ZK_SELF_ITEM_H            20
#define ZK_SELF_ITEM_GAP          24
#define ZK_SELF_ITEM_PAD          12
#define ZK_SELF_ITEM_NAME_X       28
#define ZK_PLAYBAR_W              750
#define ZK_PLAYBAR_H              96
#define ZK_PLAYBAR_Y              (-20)
#define ZK_PLAYBAR_BTN_OFFSET     50

/* ---- 回放列表页 ---- */
#define ZK_PB_MARGIN_X            20
#define ZK_PB_STORAGE_Y           20
#define ZK_PB_FILTER_Y            67
#define ZK_PB_FILTER_GAP          6
#define ZK_PB_BTN_H               42
#define ZK_PB_SPIN_H              28
#define ZK_PB_ALL_W               66
#define ZK_PB_YEAR_W              55
#define ZK_PB_FIELD_W             43
#define ZK_PB_SEARCH_W            91
#define ZK_PB_PREVIEW_X           688
#define ZK_PB_PREVIEW_W           154
#define ZK_PB_DELETE_X            877
#define ZK_PB_DELETE_W            141
#define ZK_PB_LIST_Y              129
#define ZK_PB_LIST_W              984
#define ZK_PB_TABLE_HDR_H         48
#define ZK_PB_TABLE_ROW_H         46
#define ZK_PB_COL_NAME_W          316
#define ZK_PB_COL_SIZE_W          203
#define ZK_PB_COL_DUR_W           240
#define ZK_PB_COL_TIME_W          225
#define ZK_PB_THUMB_GRID_H        531
#define ZK_PB_THUMB_COLS          4
#define ZK_PB_THUMB_ROWS          3
#define ZK_PB_THUMB_W             192
#define ZK_PB_THUMB_H             170
#define ZK_PB_THUMB_CARD_H        144
#define ZK_PB_THUMB_CAPTION_Y     146
#define ZK_PB_PAGER_Y             (-66)
#define ZK_PB_PAGER_GAP           16
#define ZK_PB_BACK_W              100
#define ZK_PB_PREV_W              99
#define ZK_PB_PAGE_W              42
#define ZK_PB_NEXT_W              69

#endif /* ZK1756_LAYOUT_METRICS_H */
