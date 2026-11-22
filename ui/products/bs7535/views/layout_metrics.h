/*
 * layout_metrics.h —— BS7535 视图层全部几何度量（坐标/尺寸）的唯一真源。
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
#ifndef BS7535_LAYOUT_METRICS_H
#define BS7535_LAYOUT_METRICS_H

/* BS7535 (1280x1024, 1.25x) 全部几何度量唯一真源（含 4 处原漏缩放修复） */
#define BS_SCREEN_W               1280
#define BS_SCREEN_H               1024

/* ---- 菜单版式 ---- */
/* L1 锚点固定在屏幕左侧；L2/L3/L4 的初始 X 只是占位，
 * 实际由 bs_menu_layout_apply() 按"当前可见层"从左到右动态排开 */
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
#define BS_MENU_LAYER_GAP         12  /* 相邻菜单层之间的水平间隙 */
#define BS_MENU_TITLE_W           375
#define BS_MENU_TITLE_DY          19  /* 层标题相对层顶的 Y 偏移（标题悬在行区上方） */
#define BS_MENU_ROWS_Y            63  /* 行底板相对层顶的 Y 偏移，为标题留出空间 */
#define BS_MENU_SUB_Y             163 /* 无标题二级面板的起始 Y（与带标题层的行区大致对齐） */
#define BS_MENU_TOP_ROWS_PER_PAGE 7   /* 21 项顶层菜单按每页 7 行切成 3 个窗口 */
#define BS_MENU_TOP_ROW_COUNT     21

/* ---- 组件行尺寸 ---- */
/* ROW_H 是带图标的菜单行高；ROW_ITEM_H 是纯文本子项与带箭头 row_item1 行高（弹框按钮高由底部按钮区 lv_pct(100) 撑满） */
#define BS_ROW_H                  68
#define BS_ROW_ITEM_H             51
#define BS_ROW_PAD_L              20
#define BS_ROW_PAD_R              45  /* 右侧留白大于左侧，给值/开关区让位 */
#define BS_ROW_PAD_V              13
#define BS_ROW_PAD_COL            13  /* flex 行内子控件间距 */
#define BS_SPACER_W               25  /* 图标与值之间的 Dots/Enter 间隔图宽度 */
#define BS_SW_W                   68
#define BS_SW_H                   28
/* 修复 #3：68x28 开关内 ON/OFF 文字偏移 1.25x 缩放（原漏缩放为 12/22） */
/* 开关内 ON/OFF 文字 label 的 X 位置，随 CHECKED 状态二选一 */
#define BS_SW_OFF_X               28
#define BS_SW_ON_X                15
#define BS_SW_LABEL_Y             (-1) /* ON/OFF 文字微调，光学垂直居中 */
/* ITEM1_*：左右箭头夹值行（待机时长/日期/时间编辑）的内部定位 */
#define BS_ITEM1_LEFT_X           20
#define BS_ITEM1_LABEL_X          38
#define BS_ITEM1_LABEL_W          83
#define BS_ITEM1_LABEL_H          26
#define BS_ITEM1_RIGHT_X          120
#define BS_STANDBY_LABEL_W        100
#define BS_STANDBY_LABEL_H        34
#define BS_STANDBY_RIGHT_X        138
#define BS_DIST_PILL_SIZE         43  /* 分划板距离行左侧方形距离牌 */
/* MC_*：坏点/热像素面板行，名称列定宽保证多行值列纵向对齐 */
#define BS_MC_L1_W                183
#define BS_MC_L2_W                88
#define BS_MC_PAD_H               15
#define BS_MC_PAD_V               13

/* ---- 弹框与数字编辑器 ---- */
/*
 * DLG_Y 始终生效；bs_menu_layout_apply() 仅重排跟随弹框的 X；
 * distance_editor 直用 DLG_X / +DLG_MODIFY_DX，declination 固定 DLG_DECL_X，
 * zero_action / power_off 居中。
 */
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
/* NUM_*：数字编辑格（磁偏角/距离编辑器），外格含上下箭头，内盒显示数字 */
#define BS_NUM_W                  45
#define BS_NUM_H                  75
#define BS_NUM_BOX_W              45
#define BS_NUM_BOX_H              48
#define BS_NUM_LABEL_DY           (-4) /* 数字上移少许，抵消字体基线造成的视觉偏下 */
#define BS_NUM_PAD_COL            25

/* ---- 状态栏与 OSD ---- */
/* 状态栏贴屏幕底边；RANGE/RECORD 叠加在右上角，SNAP 提示在左上角 */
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
/* Yaw 罗盘横条贴顶边居中；Roll 左缘 / Pitch 右缘竖直刻度 */
#define BS_ATT_YAW_W              278
#define BS_ATT_YAW_H              55
#define BS_ATT_YAW_ARROW_Y        3
#define BS_ATT_YAW_SCALE_W        243
#define BS_ATT_YAW_TICK_LEN       20
#define BS_ATT_YAW_TICK_W         5
#define BS_ATT_ROLL_W             116
#define BS_ATT_ROLL_H             390
#define BS_ATT_ROLL_X             25
#define BS_ATT_ROLL_SCALE_BOX_W   98
#define BS_ATT_ROLL_SCALE_BOX_H   345
/* Roll 用超大直径整圆刻度，只露出左缘一段弧（其余被小视口裁剪），
 * 直径越大弧线越平缓，近似竖直刻度观感 */
#define BS_ATT_ROLL_ARC_D         781
#define BS_ATT_ROLL_LABEL_X       18
/* 修复 #4：Roll/Pitch 箭头偏移 1.25x 缩放（原漏缩放为 -5/5） */
#define BS_ATT_ROLL_ARROW_DX      (-6)
#define BS_ATT_PITCH_W            125
#define BS_ATT_PITCH_H            390
#define BS_ATT_PITCH_X            (-25)
#define BS_ATT_PITCH_SCALE_BOX_H  348
#define BS_ATT_PITCH_SCALE_W      29
/* Pitch 刻度条总高远大于视口：完整覆盖 -90..90 度，
 * 运行时按角度平移 Y，超出视口部分被裁剪，实现滚动刻度效果 */
#define BS_ATT_PITCH_SCALE_H      1175
#define BS_ATT_PITCH_ARROW_DX     6
#define BS_ATT_TICK_MAJOR         26
#define BS_ATT_TICK_MINOR         15
#define BS_ATT_LABEL_H            31
#define BS_ATT_BOX_RADIUS         5
#define BS_ATT_BOX_PAD            6
#define BS_SIM_KEYS_OFFSET_Y      (-72) /* 模拟器按钮条上移 72px，避开底部 62px 状态栏并留 10px 间距 */

/* ---- 自检页与播放条 ---- */
/* 自检面板屏幕居中；播放条贴底边，PLAYBAR_Y 负值使其上浮留边 */
#define BS_SELF_PANEL_W           813
#define BS_SELF_HEADER_H          50
#define BS_SELF_ITEM_H            25
#define BS_SELF_ITEM_GAP          30
#define BS_SELF_ITEM_PAD          15
#define BS_SELF_ITEM_NAME_X       35
#define BS_PLAYBAR_W              938
#define BS_PLAYBAR_H              120
#define BS_PLAYBAR_Y              (-25)
#define BS_PLAYBAR_BTN_OFFSET     63  /* 上一曲/下一曲图标相对停止键的水平间距 */

/* ---- 回放列表页 ---- */
/* 页面纵向分区：存储计数(STORAGE_Y) → 过滤栏(FILTER_Y) → 列表(LIST_Y) → 底部分页栏 */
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
/* 表格四列宽度之和必须等于 LIST_W，否则行与表头错位 */
#define BS_PB_COL_NAME_W          395
#define BS_PB_COL_SIZE_W          254
#define BS_PB_COL_DUR_W           300
#define BS_PB_COL_TIME_W          281
/* 缩略图网格固定 4 列 x 3 行 = 每页 12 张；间距由剩余空间均分算出。
 * 注意：BS_PB_THUMB_GRID_H=729 按 1024/768 高度空间放大（约 1.37x 而非 1.25x），切勿误按 1.25x 同步改动 */
#define BS_PB_THUMB_GRID_H        729
#define BS_PB_THUMB_COLS          4
#define BS_PB_THUMB_ROWS          3
#define BS_PB_THUMB_W             240
#define BS_PB_THUMB_H             212
#define BS_PB_THUMB_CARD_H        180 /* 图片卡高度（THUMB_H 还包含下方文件名条） */
#define BS_PB_THUMB_CAPTION_Y     183 /* 文件名条位于图片卡下缘之外 */
#define BS_PB_PAGER_Y             (-82) /* 分页栏相对底边上浮，避开屏幕最底缘 */
#define BS_PB_PAGER_GAP           20
#define BS_PB_BACK_W              125
#define BS_PB_PREV_W              124
#define BS_PB_PAGE_W              53
#define BS_PB_NEXT_W              86

#endif /* BS7535_LAYOUT_METRICS_H */
