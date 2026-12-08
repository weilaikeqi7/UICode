/*
 * components.c —— rg26c 可复用小控件实现
 *
 * 设计要点：
 *  - 所有控件预创建、configure/set_* 复用刷新，避免菜单翻页反复建删对象；
 *  - "隐藏但占位"统一用 opa=0 而非 hidden（箭头、透明图标），保证行列对齐；
 *  - 高亮双通道：LVGL FOCUSED 状态样式管键盘焦点底色，手动 recolor/描边
 *    管业务选中态（菜单行选中、回放模式激活），二者叠加互不覆盖。
 */
#include "ui/products/rg26c/views/components.h"
#include "ui/base/image_path.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <string.h>

/* 透明裸容器：抹掉 lv_obj 默认的背景/边框/padding/滚动，只留布局能力 */
lv_obj_t * rg_panel_create(lv_obj_t * parent)
{
    lv_obj_t * p = lv_obj_create(parent);
    lv_obj_set_size(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(p, false);
    lv_obj_set_style_radius(p, 0, 0);
    lv_obj_set_style_bg_color(p, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(p, RG_OPA_TRANSPARENT, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_set_style_pad_row(p, 0, 0);
    lv_obj_set_style_pad_column(p, 0, 0);
    return p;
}

lv_obj_t * rg_page_root_create(lv_obj_t * screen, int32_t w, int32_t h)
{
    lv_obj_t * page = rg_panel_create(screen);
    lv_obj_set_size(page, w, h);
    lv_obj_align(page, LV_ALIGN_TOP_MID, 0, 0);
    return page;
}

/* 菜单行骨架：横向 flex；名称/值列定宽保证多行纵向对齐；
 * FOCUSED 态底色即"当前焦点行"高亮（行 root 直接入焦点组） */
rg_mc_row_t rg_mc_row_create(lv_obj_t * parent)
{
    rg_mc_row_t out;
    memset(&out, 0, sizeof(out));

    out.root = lv_obj_create(parent);
    lv_obj_set_size(out.root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(out.root, false);
    lv_obj_set_flex_flow(out.root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(out.root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(out.root, 0, 0);
    lv_obj_set_style_border_width(out.root, 0, 0);
    lv_obj_set_style_bg_color(out.root, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(out.root, 0, 0);
    lv_obj_set_style_bg_color(out.root, lv_color_hex(RG_COLOR_BG5), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(out.root, RG_OPA_BG5, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_pad_hor(out.root, RG_MC_PAD_H, 0);
    lv_obj_set_style_pad_ver(out.root, RG_MC_PAD_V, 0);
    lv_obj_set_style_pad_column(out.root, 8, 0);

    out.icon = lv_image_create(out.root);
    out.name_label = lv_label_create(out.root);
    lv_obj_set_size(out.name_label, RG_MC_NAME_W, LV_SIZE_CONTENT);
    lv_label_set_long_mode(out.name_label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(out.name_label, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(out.name_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(out.name_label, "");

    out.left_arrow = lv_image_create(out.root);
    lv_image_set_src(out.left_arrow, IMAGES_PATH "menuitemleft-1.png");

    out.value_label = lv_label_create(out.root);
    lv_obj_set_size(out.value_label, RG_MC_VAL_W, LV_SIZE_CONTENT);
    lv_label_set_long_mode(out.value_label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(out.value_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(out.value_label, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(out.value_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(out.value_label, "");

    out.right_arrow = lv_image_create(out.root);
    lv_image_set_src(out.right_arrow, IMAGES_PATH "menuitemright-1.png");

    return out;
}

/* 复用行对象重配置内容；末尾统一清选中色——populate 后由控制器
 * 对当前焦点行重新 set_selected(true)，否则翻页会残留旧高亮 */
void rg_mc_row_configure(rg_mc_row_t * row,
                         const char * icon_src,
                         bool transparent_icon,
                         const char * name_text,
                         const char * val_text,
                         bool show_arrows)
{
    if(row == NULL || row->root == NULL) return;
    row->has_icon = (icon_src != NULL);
    row->has_arrows = show_arrows;

    if(icon_src != NULL) {
        lv_image_set_src(row->icon, icon_src);
        lv_obj_set_hidden(row->icon, false);
        /* 透明图标占位：无图标的行也保留图标列宽度，名称列不左串 */
        lv_obj_set_style_image_opa(row->icon, transparent_icon ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    } else {
        lv_obj_set_hidden(row->icon, true);
    }

    lv_label_set_text(row->name_label, name_text ? name_text : "");
    lv_label_set_text(row->value_label, val_text ? val_text : "");
    /* 箭头用 opa 隐藏而非 hidden：hidden 会让 flex 重排、值列位置跳动 */
    lv_obj_set_style_image_opa(row->left_arrow, show_arrows ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_image_opa(row->right_arrow, show_arrows ? LV_OPA_COVER : LV_OPA_TRANSP, 0);

    rg_mc_row_set_selected(row, false);
}

/* 业务选中态染色：文字换高亮色，图标/箭头用 recolor 整体罩色
 * （单色 PNG 无需备高亮版图片）；与 FOCUSED 底色高亮相互独立 */
void rg_mc_row_set_selected(const rg_mc_row_t * row, bool selected)
{
    if(row == NULL || row->root == NULL) return;
    uint32_t col = selected ? RG_COLOR_TEXT2 : RG_COLOR_TEXT1;
    lv_opa_t recolor_opa = selected ? LV_OPA_COVER : LV_OPA_0;

    lv_obj_set_style_text_color(row->name_label, lv_color_hex(col), 0);
    lv_obj_set_style_text_color(row->value_label, lv_color_hex(col), 0);

    if(row->icon != NULL) {
        lv_obj_set_style_image_recolor(row->icon, lv_color_hex(col), 0);
        lv_obj_set_style_image_recolor_opa(row->icon, recolor_opa, 0);
    }
    if(row->left_arrow != NULL) {
        lv_obj_set_style_image_recolor(row->left_arrow, lv_color_hex(col), 0);
        lv_obj_set_style_image_recolor_opa(row->left_arrow, recolor_opa, 0);
    }
    if(row->right_arrow != NULL) {
        lv_obj_set_style_image_recolor(row->right_arrow, lv_color_hex(col), 0);
        lv_obj_set_style_image_recolor_opa(row->right_arrow, recolor_opa, 0);
    }
}

/* 创建步进框（上箭头/数字/下箭头竖排）。数字用 label 而非 spinbox：
 * 入焦点组后由控制器在 SELECT 态用 UP/DOWN 改值，FOCUSED 样式即编辑高亮。
 * keep_arrow_space 变体：箭头放大 1.5x（scale 384，256=1x）后透明占位，
 * 使编辑/非编辑切换时整体高度不变（回放日期栏要求布局稳定）。 */
rg_date_spin_t rg_date_spin_create(lv_obj_t * parent,
                                   const char * init_text,
                                   int32_t box_w,
                                   bool dark_bg6,
                                   bool keep_arrow_space)
{
    rg_date_spin_t out;
    memset(&out, 0, sizeof(out));

    out.root = rg_panel_create(parent);
    lv_obj_set_size(out.root, LV_SIZE_CONTENT, keep_arrow_space ? LV_SIZE_CONTENT : 45);
    lv_obj_set_flex_flow(out.root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(out.root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(out.root, 2, 0);

    out.up_arrow = lv_image_create(out.root);
    lv_image_set_src(out.up_arrow, IMAGES_PATH "up-1.png");
    if(keep_arrow_space) {
        lv_image_set_scale(out.up_arrow, 384);
        lv_obj_set_style_opa(out.up_arrow, LV_OPA_TRANSP, 0);
    } else {
        lv_obj_set_hidden(out.up_arrow, true);
    }

    out.num_label = lv_label_create(out.root);
    lv_obj_set_size(out.num_label, box_w, LV_SIZE_CONTENT);
    lv_label_set_text(out.num_label, init_text ? init_text : "");
    lv_obj_set_style_text_align(out.num_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(out.num_label, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_radius(out.num_label, 4, 0);
    lv_obj_set_style_pad_hor(out.num_label, 6, 0);
    lv_obj_set_style_pad_ver(out.num_label, 5, 0);
    lv_obj_set_style_bg_color(out.num_label, lv_color_hex(dark_bg6 ? RG_COLOR_BG6 : RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(out.num_label, dark_bg6 ? RG_OPA_BG6 : RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(out.num_label, 1, 0);
    lv_obj_set_style_border_color(out.num_label, lv_color_hex(RG_COLOR_BORDER3), 0);
    lv_obj_set_style_text_color(out.num_label, lv_color_hex(RG_COLOR_TEXT1), 0);

    lv_obj_set_style_bg_color(out.num_label, lv_color_hex(dark_bg6 ? RG_COLOR_BG6 : RG_COLOR_BG3),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(out.num_label, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(out.num_label, lv_color_hex(RG_COLOR_BORDER2),
                                  LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(out.num_label, lv_color_hex(RG_COLOR_TEXT2),
                                LV_PART_MAIN | LV_STATE_FOCUSED);

    out.down_arrow = lv_image_create(out.root);
    lv_image_set_src(out.down_arrow, IMAGES_PATH "down-1.png");
    if(keep_arrow_space) {
        lv_image_set_scale(out.down_arrow, 384);
        lv_obj_set_style_opa(out.down_arrow, LV_OPA_TRANSP, 0);
    } else {
        lv_obj_set_hidden(out.down_arrow, true);
    }

    return out;
}

/* 编辑态切换箭头可见性：占位变体只切 opa（布局不动）；
 * 普通变体根高度固定 45px，隐藏箭头时仅内部子项在盒内重排居中 */
void rg_date_spin_set_editing(const rg_date_spin_t * spin, bool editing, bool keep_arrow_space)
{
    if(spin == NULL) return;
    if(keep_arrow_space) {
        lv_opa_t opa = editing ? LV_OPA_COVER : LV_OPA_TRANSP;
        if(spin->up_arrow != NULL) lv_obj_set_style_opa(spin->up_arrow, opa, 0);
        if(spin->down_arrow != NULL) lv_obj_set_style_opa(spin->down_arrow, opa, 0);
    } else {
        if(spin->up_arrow != NULL) lv_obj_set_hidden(spin->up_arrow, !editing);
        if(spin->down_arrow != NULL) lv_obj_set_hidden(spin->down_arrow, !editing);
    }
}

/* 回放按钮描边/文字色合成：边框 = 焦点或模式高亮任一成立即亮；
 * 文字只随焦点变。普通态与 FOCUSED 态都写一遍，防止 LVGL 状态样式
 * 覆盖手动设置导致失焦后颜色回不去 */
static void apply_pb_btn_style(rg_pb_btn_t * btn)
{
    if(btn == NULL || btn->root == NULL) return;
    bool focused = lv_obj_has_state(btn->root, LV_STATE_FOCUSED);
    uint32_t border = (focused || btn->highlighted) ? RG_COLOR_BORDER2 : RG_COLOR_BORDER3;
    uint32_t text = focused ? RG_COLOR_TEXT2 : RG_COLOR_TEXT1;

    lv_obj_set_style_border_color(btn->root, lv_color_hex(border), 0);
    lv_obj_set_style_border_color(btn->root, lv_color_hex(border), LV_PART_MAIN | LV_STATE_FOCUSED);
    if(btn->label != NULL) {
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), 0);
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
    }
}

/* 监听焦点得失事件重算样式（LV_EVENT_ALL 注册，只关心 FOCUSED/DEFOCUSED） */
static void pb_btn_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        apply_pb_btn_style((rg_pb_btn_t *)lv_event_get_user_data(e));
    }
}

void rg_pb_btn_init(rg_pb_btn_t * btn, lv_obj_t * parent, const char * text, int32_t w, int32_t h)
{
    if(btn == NULL) return;
    btn->highlighted = false;
    btn->root = rg_panel_create(parent);
    lv_obj_set_size(btn->root, w, h);
    lv_obj_set_style_radius(btn->root, 4, 0);
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(RG_COLOR_BG6), 0);
    lv_obj_set_style_bg_opa(btn->root, RG_OPA_BG6, 0);
    lv_obj_set_style_border_width(btn->root, 1, 0);

    btn->label = lv_label_create(btn->root);
    lv_obj_set_width(btn->label, w - 10);
    lv_label_set_long_mode(btn->label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(btn->label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(btn->label);
    lv_label_set_text(btn->label, text ? text : "");
    lv_obj_set_style_text_font(btn->label, rg_fonts()->misans_regular_14, 0);

    apply_pb_btn_style(btn);
    lv_obj_add_event_cb(btn->root, pb_btn_focus_cb, LV_EVENT_ALL, btn);
}

void rg_pb_btn_set_highlight(rg_pb_btn_t * btn, bool highlighted)
{
    if(btn == NULL) return;
    btn->highlighted = highlighted;
    apply_pb_btn_style(btn);
}
