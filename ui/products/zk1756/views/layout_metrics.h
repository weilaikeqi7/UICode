/*
 * layout_metrics.h —— ZK1756 视图层全部几何度量（坐标/尺寸）的唯一真源。
 *
 * 呈现内容：不构建界面，为 menu/playback/status_bar/attitude/self_test/dialogs
 *           各视图与 components 组件提供布局常量。
 * 交互关系：纯常量头；视图构建时读取，运行期不改。
 * 生命周期：编译期常量。
 *
 * 镜像约定：BS7535(1280x1024) 与 ZK1756(1024x768) 各持一份本表，
 *           结构逐行对应，数值约为 1.25x 比例；改布局需两份同步。
 * 符号约定：负值偏移均相对 LVGL 对齐锚点向内收进（如 RIGHT_MID 配负 X 即距右缘留白）。
 */
#ifndef ZK1756_LAYOUT_METRICS_H
#define ZK1756_LAYOUT_METRICS_H

/* ZK1756 (1024x768) 全部几何度量唯一真源 */
#define ZK_SCREEN_W               1024
#define ZK_SCREEN_H               768

/* ---- 菜单版式 ---- */
/* L1 锚点固定在屏幕左侧；L2/L3/L4 的初始 X 只是占位，
 * 实际由 zk_menu_layout_apply() 按"当前可见层"从左到右动态排开 */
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
#define ZK_MENU_LAYER_GAP         10  /* 相邻菜单层之间的水平间隙 */
#define ZK_MENU_TITLE_W           300
#define ZK_MENU_TITLE_DY          15  /* 层标题相对层顶的 Y 偏移（标题悬在行区上方） */
#define ZK_MENU_ROWS_Y            50  /* 行底板相对层顶的 Y 偏移，为标题留出空间 */
#define ZK_MENU_SUB_Y             130 /* 无标题二级面板的起始 Y（与带标题层的行区大致对齐） */
#define ZK_MENU_TOP_ROWS_PER_PAGE 7   /* 21 项顶层菜单按每页 7 行切成 3 个窗口 */
#define ZK_MENU_TOP_ROW_COUNT     21

/* ---- 组件行尺寸 ---- */
/* ROW_H 是带图标的菜单行高；ROW_ITEM_H 是纯文本子项与带箭头 row_item1 行高（弹框按钮高由底部按钮区 lv_pct(100) 撑满） */
#define ZK_ROW_H                  54
#define ZK_ROW_ITEM_H             41
#define ZK_ROW_PAD_L              16
#define ZK_ROW_PAD_R              36  /* 右侧留白大于左侧，给值/开关区让位 */
#define ZK_ROW_PAD_V              10
#define ZK_ROW_PAD_COL            10  /* flex 行内子控件间距 */
#define ZK_SPACER_W               20  /* 图标与值之间的 Dots/Enter 间隔图宽度 */
#define ZK_SW_W                   54
#define ZK_SW_H                   22
/* 开关内 ON/OFF 文字 label 的 X 位置，随 CHECKED 状态二选一 */
#define ZK_SW_OFF_X               22
#define ZK_SW_ON_X                12
#define ZK_SW_LABEL_Y             (-1) /* ON/OFF 文字微调，光学垂直居中 */
/* ITEM1_*：左右箭头夹值行（待机时长/日期/时间编辑）的内部定位 */
#define ZK_ITEM1_LEFT_X           16
#define ZK_ITEM1_LABEL_X          30
#define ZK_ITEM1_LABEL_W          66
#define ZK_ITEM1_LABEL_H          21
#define ZK_ITEM1_RIGHT_X          96
#define ZK_STANDBY_LABEL_W        80
#define ZK_STANDBY_LABEL_H        27
#define ZK_STANDBY_RIGHT_X        110
#define ZK_DIST_PILL_SIZE         34  /* 分划板距离行左侧方形距离牌 */
/* MC_*：坏点/热像素面板行，名称列定宽保证多行值列纵向对齐 */
#define ZK_MC_L1_W                146
#define ZK_MC_L2_W                70
#define ZK_MC_PAD_H               12
#define ZK_MC_PAD_V               10

/* ---- 弹框与数字编辑器 ---- */
/*
 * DLG_Y 始终生效；zk_menu_layout_apply() 仅重排跟随弹框的 X；
 * distance_editor 直用 DLG_X / +DLG_MODIFY_DX，declination 固定 DLG_DECL_X，
 * zero_action / power_off 居中。
 */
#define ZK_DLG_W                  306
#define ZK_DLG_H                  133
#define ZK_DLG_X                  400
#define ZK_DLG_Y                  130
#define ZK_DLG_MODIFY_DX          190
#define ZK_DLG_INFO_W             430
#define ZK_DLG_INFO_H             210
#define ZK_DLG_DECL_W             360
#define ZK_DLG_DECL_X             380
/* NUM_*：数字编辑格（磁偏角/距离编辑器），外格含上下箭头，内盒显示数字 */
#define ZK_NUM_W                  36
#define ZK_NUM_H                  60
#define ZK_NUM_BOX_W              36
#define ZK_NUM_BOX_H              38
#define ZK_NUM_LABEL_DY           (-3) /* 数字上移少许，抵消字体基线造成的视觉偏下 */
#define ZK_NUM_PAD_COL            20

/* ---- 状态栏与 OSD ---- */
/* 状态栏贴屏幕底边；RANGE/RECORD 叠加在右上角，SNAP 提示在左上角 */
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
/* Yaw 罗盘横条贴顶边居中；Roll 左缘 / Pitch 右缘竖直刻度 */
#define ZK_ATT_YAW_W              222
#define ZK_ATT_YAW_H              44
#define ZK_ATT_YAW_ARROW_Y        2
#define ZK_ATT_YAW_SCALE_W        194
#define ZK_ATT_YAW_TICK_LEN       16
#define ZK_ATT_YAW_TICK_W         4
#define ZK_ATT_ROLL_W             93
#define ZK_ATT_ROLL_H             312
#define ZK_ATT_ROLL_X             20
#define ZK_ATT_ROLL_SCALE_BOX_W   78
#define ZK_ATT_ROLL_SCALE_BOX_H   276
/* Roll 用超大直径整圆刻度，只露出左缘一段弧（其余被小视口裁剪），
 * 直径越大弧线越平缓，近似竖直刻度观感 */
#define ZK_ATT_ROLL_ARC_D         625
#define ZK_ATT_ROLL_LABEL_X       14
#define ZK_ATT_ROLL_ARROW_DX      (-5)
#define ZK_ATT_PITCH_W            100
#define ZK_ATT_PITCH_H            312
#define ZK_ATT_PITCH_X            (-20)
#define ZK_ATT_PITCH_SCALE_BOX_H  278
#define ZK_ATT_PITCH_SCALE_W      23
/* Pitch 刻度条总高远大于视口：完整覆盖 -90..90 度，
 * 运行时按角度平移 Y，超出视口部分被裁剪，实现滚动刻度效果 */
#define ZK_ATT_PITCH_SCALE_H      940
#define ZK_ATT_PITCH_ARROW_DX     5
#define ZK_ATT_TICK_MAJOR         21
#define ZK_ATT_TICK_MINOR         12
#define ZK_ATT_LABEL_H            25
#define ZK_ATT_BOX_RADIUS         4
#define ZK_ATT_BOX_PAD            5
#define ZK_SIM_KEYS_OFFSET_Y      (-60) /* 模拟器按钮条上移 60px，避开底部 50px 状态栏 */

/* ---- 自检页与播放条 ---- */
/* 自检面板屏幕居中；播放条贴底边，PLAYBAR_Y 负值使其上浮留边 */
#define ZK_SELF_PANEL_W           650
#define ZK_SELF_HEADER_H          40
#define ZK_SELF_ITEM_H            20
#define ZK_SELF_ITEM_GAP          24
#define ZK_SELF_ITEM_PAD          12
#define ZK_SELF_ITEM_NAME_X       28
#define ZK_PLAYBAR_W              750
#define ZK_PLAYBAR_H              96
#define ZK_PLAYBAR_Y              (-20)
#define ZK_PLAYBAR_BTN_OFFSET     50  /* 上一曲/下一曲图标相对停止键的水平间距 */

/* ---- 回放列表页 ---- */
/* 页面纵向分区：存储计数(STORAGE_Y) → 过滤栏(FILTER_Y) → 列表(LIST_Y) → 底部分页栏 */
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
/* 表格四列宽度之和必须等于 LIST_W，否则行与表头错位 */
#define ZK_PB_COL_NAME_W          316
#define ZK_PB_COL_SIZE_W          203
#define ZK_PB_COL_DUR_W           240
#define ZK_PB_COL_TIME_W          225
/* 缩略图网格固定 4 列 x 3 行 = 每页 12 张；间距由剩余空间均分算出 */
#define ZK_PB_THUMB_GRID_H        531
#define ZK_PB_THUMB_COLS          4
#define ZK_PB_THUMB_ROWS          3
#define ZK_PB_THUMB_W             192
#define ZK_PB_THUMB_H             170
#define ZK_PB_THUMB_CARD_H        144 /* 图片卡高度（THUMB_H 还包含下方文件名条） */
#define ZK_PB_THUMB_CAPTION_Y     146 /* 文件名条位于图片卡下缘之外 */
#define ZK_PB_PAGER_Y             (-66) /* 分页栏相对底边上浮，避开屏幕最底缘 */
#define ZK_PB_PAGER_GAP           16
#define ZK_PB_BACK_W              100
#define ZK_PB_PREV_W              99
#define ZK_PB_PAGE_W              42
#define ZK_PB_NEXT_W              69

#endif /* ZK1756_LAYOUT_METRICS_H */
