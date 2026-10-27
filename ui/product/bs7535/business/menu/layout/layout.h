//
// 菜单横向布局
//
// 一级菜单宽度固定（MENU_L1_WIDTH），右侧各层菜单不再写死 x 坐标，
// 而是依次排在前一级可见菜单的右边缘 + MENU_LAYER_GAP 处。
//
// 之所以用「重新计算 x」而不是 lv_obj_align_to()：
//   菜单之间存在同级互斥（如 LRF / 图像模式 / 待机 / 罗盘校准 / 设置 /
//   分划板同属第二层，同一时刻只显示一个），且四级菜单显示时会隐藏
//   二、三级。align_to 依赖固定的参照对象，无法表达「前一个可见的层」。
//

#ifndef ZKSL_75_6LC_MENU_LAYOUT_H
#define ZKSL_75_6LC_MENU_LAYOUT_H

#include "generated/core/ui.h"

/* 一级菜单宽度（与 ui_main_page 创建时一致）。180 × 1.25 */
#define MENU_L1_WIDTH 225
/* 相邻层之间的水平间距。 */
#define MENU_LAYER_GAP 12
/* 一级菜单标题的最大宽度（需容纳 "Compass Calibration" 等最长文案）。 */
#define MENU_TITLE_WIDTH 375
/* 一级菜单左边距。 */
#define MENU_L1_X 25
/* 菜单顶边距。 */
#define MENU_TOP_Y 96

/*
 * 重新计算所有菜单容器的 x 坐标。
 * 每次显示/隐藏菜单后调用即可；隐藏的容器不参与链式计算，
 * 因此二级同级互斥、四级跳级显示都能得到正确结果。
 */
void menu_layout_apply(void);

#endif /* ZKSL_75_6LC_MENU_LAYOUT_H */
