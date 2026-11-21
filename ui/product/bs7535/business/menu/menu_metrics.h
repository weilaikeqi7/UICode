//
// 菜单版式参数（产品相关）
//
// 两套界面只有这些像素值不同（BS7535 面板按 1.25 倍整体放大），菜单逻辑完全共用，
// 所以字面量集中在这里，layout/builder/subpages 等代码里不再出现魔数。
// 改版式只改本文件；确认过同一数值被多处使用时，务必从这里取。
//

#ifndef UI_MENU_METRICS_H
#define UI_MENU_METRICS_H

/* 一级菜单宽度（与 ui_main_page 创建时一致）。 */
#define MENU_L1_WIDTH 225
/* 相邻层之间的水平间距。 */
#define MENU_LAYER_GAP 12
/* 一级菜单标题的最大宽度（需容纳 "Compass Calibration" 等最长文案）。 */
#define MENU_TITLE_WIDTH 375
/* 一级菜单左边距。 */
#define MENU_L1_X 25
/* 菜单顶边距。 */
#define MENU_TOP_Y 96
/* 菜单标题相对容器顶边的偏移（标题挂在 ui_main_page 下，需手工对齐）。 */
#define MENU_TITLE_DY 19
/* 行尾间隔图（Dots.png / Enter2.png）的宽度，需与生成代码一致。 */
#define MENU_SPACER_W 25
/* 「待机定时」行：时间标签的宽高与其右侧图标的 x 偏移。 */
#define MENU_ITEM1_LABEL_W 100
#define MENU_ITEM1_LABEL_H 34
#define MENU_ITEM1_IMG_RIGHT_X 138

#endif /* UI_MENU_METRICS_H */
