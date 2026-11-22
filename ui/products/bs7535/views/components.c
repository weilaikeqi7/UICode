/*
 * components.c —— BS7535 可复用组件的 LVGL 构建实现。
 *
 * 呈现内容：菜单行（文本/箭头值/开关/进入/距离）、数字编辑格、标准弹框、
 *           坏点面板行等控件的样式与布局。
 * 交互关系：被 menu_view.c / dialogs_view.c 在 init 阶段调用；
 *           运行期控制器经句柄调用 set_checked / set_editing 等刷新接口。
 * 生命周期：对象全部挂 parent 子树，随 parent 销毁；本文件无独立销毁逻辑。
 *
 * 样式约定：行级三态底色 = DEFAULT 透明 / FOCUSED 灰 30% / USER_1 编辑青 30%；
 *           所有尺寸取自 layout_metrics.h，颜色取自 theme_tokens.h。
 */
#include "ui/products/bs7535/views/components.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

/* 行级三态底色：焦点高亮靠背景色而非边框；USER_1 由控制器置位表示"编辑中" */
static void style_row_focus_and_edit(lv_obj_t * obj)
{
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BS_COLOR_TRANSPARENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BS_COLOR_FOCUS_GRAY), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(obj, BS_OPA_ROW_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BS_COLOR_ACCENT_CYAN), LV_PART_MAIN | LV_STATE_USER_1);
    lv_obj_set_style_bg_opa(obj, BS_OPA_ROW_EDIT, LV_PART_MAIN | LV_STATE_USER_1);
}

/* 带图标菜单行的统一 flex 横向布局：左图标、中间隔图、右值区 */
static void style_flex_menu_row(lv_obj_t * obj)
{
    lv_obj_set_width(obj, lv_pct(100));
    lv_obj_set_height(obj, BS_ROW_H);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    style_row_focus_and_edit(obj);
    lv_obj_set_style_pad_left(obj, BS_ROW_PAD_L, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(obj, BS_ROW_PAD_R, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(obj, BS_ROW_PAD_V, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(obj, BS_ROW_PAD_V, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(obj, BS_ROW_PAD_COL, LV_PART_MAIN | LV_STATE_DEFAULT);
}

/* 裸容器：LVGL 默认主题会给 lv_obj 加背景/边框/内边距，
 * 这里全部清零，否则子控件绝对坐标会被默认 pad 偏移 */
lv_obj_t * bs_panel_create(lv_obj_t * parent)
{
    lv_obj_t * p = lv_obj_create(parent);
    lv_obj_set_size(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(p, false);
    lv_obj_set_style_radius(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(p, lv_color_hex(BS_COLOR_TRANSPARENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    return p;
}

/* 半透明菜单底板：高度 CONTENT 随行数自适应，层叠布局据此取实际宽度 */
lv_obj_t * bs_menu_box_create(lv_obj_t * parent, int32_t width)
{
    lv_obj_t * box = bs_panel_create(parent);
    lv_obj_set_width(box, width);
    lv_obj_set_height(box, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(box, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(box, lv_color_hex(BS_COLOR_MENU_BG), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(box, BS_OPA_MENU_BG, LV_PART_MAIN | LV_STATE_DEFAULT);
    return box;
}

/* 纯文本行（子菜单项/弹框按钮）：label 绝对定位左对齐垂直居中，行本身无 flex */
bs_row_item_t bs_row_item_create(lv_obj_t * parent, const char * text)
{
    bs_row_item_t out;
    out.root = lv_obj_create(parent);
    lv_obj_set_width(out.root, lv_pct(100));
    lv_obj_set_height(out.root, BS_ROW_ITEM_H);
    style_row_focus_and_edit(out.root);
    lv_obj_set_style_pad_all(out.root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    out.label = lv_label_create(out.root);
    lv_obj_set_size(out.label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(out.label, LV_ALIGN_LEFT_MID, BS_ROW_PAD_L, 0);
    lv_label_set_text(out.label, text ? text : "");
    lv_obj_set_style_text_color(out.label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.label, bs_fonts()->medium_15, 0);
    return out;
}

/* 箭头夹值行：standby_wide=true 时用加宽 label 容纳 "xx minutes" 长文案 */
bs_row_item1_t bs_row_item1_create(lv_obj_t * parent, const char * initial_text, bool standby_wide)
{
    bs_row_item1_t out;
    out.root = lv_obj_create(parent);
    lv_obj_set_width(out.root, lv_pct(100));
    lv_obj_set_height(out.root, BS_ROW_ITEM_H);
    style_row_focus_and_edit(out.root);
    lv_obj_set_style_pad_all(out.root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    out.left_arrow = lv_image_create(out.root);
    lv_image_set_src(out.left_arrow, IMAGES_PATH "left.png");
    lv_obj_align(out.left_arrow, LV_ALIGN_LEFT_MID, BS_ITEM1_LEFT_X, 0);

    out.label = lv_label_create(out.root);
    lv_obj_set_width(out.label, standby_wide ? BS_STANDBY_LABEL_W : BS_ITEM1_LABEL_W);
    lv_obj_set_height(out.label, standby_wide ? BS_STANDBY_LABEL_H : BS_ITEM1_LABEL_H);
    lv_obj_align(out.label, LV_ALIGN_LEFT_MID, BS_ITEM1_LABEL_X, 0);
    lv_label_set_text(out.label, initial_text ? initial_text : "");
    lv_obj_set_style_text_color(out.label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_align(out.label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(out.label, bs_fonts()->medium_15, 0);

    out.right_arrow = lv_image_create(out.root);
    lv_image_set_src(out.right_arrow, IMAGES_PATH "right.png");
    lv_obj_align(out.right_arrow, LV_ALIGN_LEFT_MID,
                 standby_wide ? BS_STANDBY_RIGHT_X : BS_ITEM1_RIGHT_X, 0);
    return out;
}

/* 图标+值行：spacer_src 传 NULL 时隐藏间隔图（如 Return 行）；
 * 值文本放在 pill 裸容器内居中，与图标行 flex 排布解耦 */
bs_row_label_t bs_row_label_create(lv_obj_t * parent, const char * icon_src,
                                   const char * spacer_src, const char * initial_text)
{
    bs_row_label_t out;
    out.root = lv_obj_create(parent);
    style_flex_menu_row(out.root);

    out.icon = lv_image_create(out.root);
    if(icon_src != NULL) lv_image_set_src(out.icon, icon_src);

    out.spacer = lv_image_create(out.root);
    if(spacer_src != NULL) {
        lv_image_set_src(out.spacer, spacer_src);
        lv_obj_set_width(out.spacer, BS_SPACER_W);
    } else {
        lv_obj_set_hidden(out.spacer, true);
    }

    lv_obj_t * pill = bs_panel_create(out.root);
    out.label = lv_label_create(pill);
    lv_obj_center(out.label);
    lv_label_set_text(out.label, initial_text ? initial_text : "");
    lv_obj_set_style_text_color(out.label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.label, bs_fonts()->medium_15, 0);
    return out;
}

/* 按当前 CHECKED 位同步 ON/OFF 文案与文字 X 位置（文字是独立 label 叠在开关上） */
void bs_row_switch_refresh_text(const bs_row_switch_t * row)
{
    if(row == NULL || row->sw == NULL || row->sw_label == NULL) return;
    bool checked = lv_obj_has_state(row->sw, LV_STATE_CHECKED);
    lv_obj_set_x(row->sw_label, checked ? BS_SW_ON_X : BS_SW_OFF_X);
    lv_label_set_text(row->sw_label, ui_i18n_tr_literal(checked ? "ON" : "OFF"));
}

/* 用 lv_obj_set_state 直接置位而非模拟点击：不派发 VALUE_CHANGED 事件，
 * 避免 "IPC 通知 → 视图刷新 → 事件回调 → 再发 IPC" 的递归回写 */
void bs_row_switch_set_checked(const bs_row_switch_t * row, bool checked)
{
    if(row == NULL || row->sw == NULL) return;
    lv_obj_set_state(row->sw, LV_STATE_CHECKED, checked);
    bs_row_switch_refresh_text(row);
}

bool bs_row_switch_is_checked(const bs_row_switch_t * row)
{
    return (row != NULL && row->sw != NULL) ? lv_obj_has_state(row->sw, LV_STATE_CHECKED) : false;
}

/* 开关行：lv_switch 三个部件分别造型 —— MAIN=轨道、INDICATOR=开启填充、KNOB=旋钮；
 * 圆角给大值（LVGL 绘制时钳制到高度之半）形成胶囊形；
 * ON/OFF 文字 label 叠在最上层，创建末尾先按 OFF 同步一次 */
bs_row_switch_t bs_row_switch_create(lv_obj_t * parent, const char * icon_src)
{
    bs_row_switch_t out;
    out.root = lv_obj_create(parent);
    style_flex_menu_row(out.root);

    out.icon = lv_image_create(out.root);
    if(icon_src != NULL) lv_image_set_src(out.icon, icon_src);

    out.spacer = lv_image_create(out.root);
    lv_image_set_src(out.spacer, IMAGES_PATH "Dots.png");
    lv_obj_set_width(out.spacer, BS_SPACER_W);

    lv_obj_t * pill = bs_panel_create(out.root);

    out.sw = lv_switch_create(pill);
    lv_obj_set_size(out.sw, BS_SW_W, BS_SW_H);
    lv_obj_center(out.sw);

    lv_obj_set_style_radius(out.sw, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.sw, lv_color_hex(BS_COLOR_FOCUS_GRAY), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(out.sw, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(out.sw, lv_color_hex(BS_COLOR_SW_OFF_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(out.sw, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(out.sw, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(out.sw, 20, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.sw, lv_color_hex(BS_COLOR_FOCUS_GRAY), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(out.sw, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(out.sw, lv_color_hex(BS_COLOR_SW_OFF_BORDER), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(out.sw, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(out.sw, 1, LV_PART_INDICATOR | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(out.sw, 20, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(out.sw, lv_color_hex(BS_COLOR_ACCENT_CYAN), LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(out.sw, 255, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_border_color(out.sw, lv_color_hex(BS_COLOR_SW_ON_BORDER), LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_border_opa(out.sw, 255, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_border_width(out.sw, 1, LV_PART_INDICATOR | LV_STATE_CHECKED);

    lv_obj_set_style_radius(out.sw, 20, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.sw, lv_color_hex(BS_COLOR_TEXT_WHITE), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(out.sw, 255, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(out.sw, lv_color_hex(BS_COLOR_SW_KNOB_BDR), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(out.sw, 255, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(out.sw, 1, LV_PART_KNOB | LV_STATE_DEFAULT);

    out.sw_label = lv_label_create(pill);
    lv_obj_align(out.sw_label, LV_ALIGN_LEFT_MID, BS_SW_OFF_X, BS_SW_LABEL_Y);
    lv_obj_set_style_text_color(out.sw_label, lv_color_hex(BS_COLOR_SW_LABEL), 0);
    lv_obj_set_style_text_font(out.sw_label, bs_fonts()->semibold_12, 0);
    bs_row_switch_refresh_text(&out);
    return out;
}

/* 进入子菜单行：右侧 Enter 箭头提示"按 OK 进入下一级" */
bs_row_enter_t bs_row_enter_create(lv_obj_t * parent, const char * icon_src)
{
    bs_row_enter_t out;
    out.root = lv_obj_create(parent);
    style_flex_menu_row(out.root);

    out.icon = lv_image_create(out.root);
    if(icon_src != NULL) lv_image_set_src(out.icon, icon_src);

    out.spacer = lv_image_create(out.root);
    lv_image_set_src(out.spacer, IMAGES_PATH "Dots.png");
    lv_obj_set_width(out.spacer, BS_SPACER_W);

    lv_obj_t * pill = bs_panel_create(out.root);
    out.enter_icon = lv_image_create(pill);
    lv_image_set_src(out.enter_icon, IMAGES_PATH "Enter2.png");
    lv_obj_center(out.enter_icon);
    return out;
}

/* 距离行：USER_2=主距离金底。额外注册 USER_1|USER_2 组合态同色样式：
 * LVGL 样式级联中组合态优先级高于单态，保证"编辑中的主距离行"仍是金底而非青底 */
bs_dist_row_t bs_dist_row_create(lv_obj_t * parent, const char * initial_text)
{
    bs_dist_row_t out;
    out.root = lv_obj_create(parent);
    style_flex_menu_row(out.root);
    lv_obj_set_style_bg_color(out.root, lv_color_hex(BS_COLOR_PRIMARY_GOLD), LV_PART_MAIN | LV_STATE_USER_2);
    lv_obj_set_style_bg_opa(out.root, BS_OPA_PRIMARY_GOLD, LV_PART_MAIN | LV_STATE_USER_2);
    lv_obj_set_style_bg_color(out.root, lv_color_hex(BS_COLOR_PRIMARY_GOLD),
                              LV_PART_MAIN | LV_STATE_USER_1 | LV_STATE_USER_2);
    lv_obj_set_style_bg_opa(out.root, BS_OPA_PRIMARY_GOLD,
                            LV_PART_MAIN | LV_STATE_USER_1 | LV_STATE_USER_2);

    lv_obj_t * pill = bs_panel_create(out.root);
    lv_obj_set_size(pill, BS_DIST_PILL_SIZE, BS_DIST_PILL_SIZE);
    out.label = lv_label_create(pill);
    lv_obj_center(out.label);
    lv_label_set_text(out.label, initial_text ? initial_text : "100");
    lv_obj_set_style_text_color(out.label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.label, bs_fonts()->medium_15, 0);

    out.dots = lv_image_create(out.root);
    lv_image_set_src(out.dots, IMAGES_PATH "Dots.png");

    out.enter_icon = lv_image_create(out.root);
    lv_image_set_src(out.enter_icon, IMAGES_PATH "Enter2.png");
    return out;
}

/* 数字编辑格：上下箭头默认隐藏仅编辑态显示；内盒 FOCUSED 与 USER_1 同为青色，
 * 焦点落格即呈现编辑预览色；label 负 DY 做光学居中 */
bs_num_cell_t bs_num_cell_create(lv_obj_t * parent, const char * initial_text)
{
    bs_num_cell_t out;
    out.root = bs_panel_create(parent);
    lv_obj_set_size(out.root, BS_NUM_W, BS_NUM_H);

    out.up_arrow = lv_image_create(out.root);
    lv_image_set_src(out.up_arrow, IMAGES_PATH "imageup.png");
    lv_obj_align(out.up_arrow, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_hidden(out.up_arrow, true);

    out.box = bs_panel_create(out.root);
    lv_obj_set_size(out.box, BS_NUM_BOX_W, BS_NUM_BOX_H);
    lv_obj_center(out.box);
    lv_obj_set_style_radius(out.box, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.box, lv_color_hex(BS_COLOR_PANEL_DARK), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(out.box, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(out.box, lv_color_hex(BS_COLOR_BORDER_TEAL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(out.box, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(out.box, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.box, lv_color_hex(BS_COLOR_ACCENT_CYAN), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(out.box, BS_OPA_ROW_EDIT, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_color(out.box, lv_color_hex(BS_COLOR_ACCENT_CYAN), LV_PART_MAIN | LV_STATE_USER_1);
    lv_obj_set_style_bg_opa(out.box, BS_OPA_ROW_EDIT, LV_PART_MAIN | LV_STATE_USER_1);

    out.label = lv_label_create(out.box);
    lv_obj_align(out.label, LV_ALIGN_CENTER, 0, BS_NUM_LABEL_DY);
    lv_label_set_text(out.label, initial_text ? initial_text : "0");
    lv_obj_set_style_text_color(out.label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.label, bs_fonts()->regular_20, 0);

    out.down_arrow = lv_image_create(out.root);
    lv_image_set_src(out.down_arrow, IMAGES_PATH "imagedown.png");
    lv_obj_align(out.down_arrow, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_hidden(out.down_arrow, true);
    return out;
}

/* 编辑态记录在内盒的 USER_1 状态位上（不另设布尔字段），is_editing 据此查询 */
void bs_num_cell_set_editing(const bs_num_cell_t * cell, bool editing)
{
    if(cell == NULL || cell->box == NULL) return;
    lv_obj_set_state(cell->box, LV_STATE_USER_1, editing);
    if(cell->up_arrow != NULL) lv_obj_set_hidden(cell->up_arrow, !editing);
    if(cell->down_arrow != NULL) lv_obj_set_hidden(cell->down_arrow, !editing);
}

bool bs_num_cell_is_editing(const bs_num_cell_t * cell)
{
    return (cell != NULL && cell->box != NULL) ? lv_obj_has_state(cell->box, LV_STATE_USER_1) : false;
}

/* 标准弹框双按钮：各占 50% 宽、撑满按钮区高度，焦点态青底 */
static void style_dialog_button(const bs_row_item_t * btn)
{
    lv_obj_set_size(btn->root, lv_pct(50), lv_pct(100));
    lv_obj_set_style_border_color(btn->root, lv_color_hex(BS_COLOR_BORDER_TEAL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(btn->root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn->root, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(BS_COLOR_ACCENT_CYAN), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(btn->root, BS_OPA_ROW_EDIT, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_align(btn->label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(btn->label, bs_fonts()->regular_20, 0);
}

/* 标准弹框：上 65% 提示文本区 + 下 35% 按钮区；创建即隐藏，文案在内部统一走 i18n。
 * 显隐与焦点管理：仅 power_off 走 popup_stack，其余 6 个主屏弹框由控制器直接显隐和切换焦点组 */
bs_dialog_box_t bs_dialog_box_create(lv_obj_t * parent, int32_t w, int32_t h,
                                     const char * prompt, const char * ok_text,
                                     const char * cancel_text)
{
    bs_dialog_box_t out;
    out.root = bs_panel_create(parent);
    lv_obj_set_size(out.root, w, h);
    lv_obj_set_flex_flow(out.root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(out.root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(out.root, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(out.root, lv_color_hex(BS_COLOR_MENU_BG), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(out.root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(out.root, lv_color_hex(BS_COLOR_BORDER_TEAL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(out.root, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(out.root, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

    out.text_panel = bs_panel_create(out.root);
    lv_obj_set_size(out.text_panel, lv_pct(100), lv_pct(65));
    lv_obj_set_flex_flow(out.text_panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(out.text_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(out.text_panel, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    out.text_label = lv_label_create(out.text_panel);
    lv_obj_set_style_text_color(out.text_label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.text_label, bs_fonts()->regular_20, 0);
    lv_obj_set_style_text_align(out.text_label, LV_TEXT_ALIGN_CENTER, 0);
    bs_apply_dialog_text(out.text_label, prompt ? prompt : "");

    lv_obj_t * actions = bs_panel_create(out.root);
    lv_obj_set_size(actions, lv_pct(100), lv_pct(35));
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    out.ok_btn = bs_row_item_create(actions, ui_i18n_tr_literal(ok_text ? ok_text : "OK"));
    style_dialog_button(&out.ok_btn);

    out.cancel_btn = bs_row_item_create(actions, ui_i18n_tr_literal(cancel_text ? cancel_text : "Cancel"));
    style_dialog_button(&out.cancel_btn);

    lv_obj_set_hidden(out.root, true);
    return out;
}

/* 坏点/热像素面板行：名称列定宽使多行值列纵向对齐；
 * 只读行隐藏箭头（LVGL flex 布局中隐藏对象不占位，值列自动左移） */
bs_mc_row_t bs_mc_row_create(lv_obj_t * parent, const char * name,
                             const char * initial_value, bool show_arrows)
{
    bs_mc_row_t out;
    out.root = lv_obj_create(parent);
    lv_obj_set_size(out.root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(out.root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(out.root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    style_row_focus_and_edit(out.root);
    lv_obj_set_style_pad_hor(out.root, BS_MC_PAD_H, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_ver(out.root, BS_MC_PAD_V, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(out.root, BS_ROW_PAD_COL, LV_PART_MAIN | LV_STATE_DEFAULT);

    out.name_label = lv_label_create(out.root);
    lv_obj_set_width(out.name_label, BS_MC_L1_W);
    lv_label_set_text(out.name_label, name ? name : "");
    lv_obj_set_style_text_color(out.name_label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(out.name_label, bs_fonts()->medium_15, 0);

    out.left_arrow = lv_image_create(out.root);
    if(show_arrows) {
        lv_image_set_src(out.left_arrow, IMAGES_PATH "left.png");
    } else {
        lv_obj_set_hidden(out.left_arrow, true);
    }

    out.value_label = lv_label_create(out.root);
    lv_obj_set_width(out.value_label, BS_MC_L2_W);
    lv_label_set_text(out.value_label, initial_value ? initial_value : "");
    lv_obj_set_style_text_color(out.value_label, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_align(out.value_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(out.value_label, bs_fonts()->medium_15, 0);

    out.right_arrow = lv_image_create(out.root);
    if(show_arrows) {
        lv_image_set_src(out.right_arrow, IMAGES_PATH "right.png");
    } else {
        lv_obj_set_hidden(out.right_arrow, true);
    }
    return out;
}

/* 弹框文本自适应：源语言(英文)按内容自适应宽；非源语言译文普遍更长，
 * 强制占满父宽并换行，防止长译文溢出弹框边界 */
void bs_apply_dialog_text(lv_obj_t * label, const char * source_text)
{
    if(label == NULL) return;
    const char * translated = ui_i18n_tr_literal(source_text ? source_text : "");
    if(ui_i18n_is_source_lang()) {
        lv_obj_set_width(label, LV_SIZE_CONTENT);
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    } else {
        lv_obj_set_width(label, lv_pct(100));
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    }
    lv_label_set_text(label, translated);
}
