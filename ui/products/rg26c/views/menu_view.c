/*
 * RG26C 产品层——菜单视图实现。
 * 创建右侧环形主菜单、L2/L3 面板、确认/日期弹窗与全局弹窗/提示条，
 * 并提供按状态填充文本的 populate 系列函数。样式色值/不透明度统一取自
 * theme_tokens.h，坐标尺寸统一取自 layout_metrics.h（双画布真源）。
 * 所有中文文案都是 i18n 源语言键：先查 resources/i18n_catalog.c 的
 * source_map 得到 kXXX，再按当前语言取内置/外挂语言包译文。
 */
#include "ui/products/rg26c/views/menu_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

const char * rg_menu_domain_title_zh(rg_menu_domain_t domain)
{
    switch(domain) {
    case RG_MENU_IMAGE_MODE:   return "图像模式";
    case RG_MENU_VISIBLE_PAR:  return "图像参数（可见光）";
    case RG_MENU_INFRARED_PAR: return "图像参数（红外）";
    case RG_MENU_GNSS:         return "卫星定位";
    case RG_MENU_COMPASS:      return "电子罗盘";
    case RG_MENU_SETTINGS:     return "设置";
    case RG_MENU_PSEUDOCOLOR:  return "伪彩";
    case RG_MENU_PLAYBACK:     return "回放";
    case RG_MENU_RANGEFINDER:  return "测距机";
    case RG_MENU_DISPLAY:      return "显示";
    case RG_MENU_PANTILT:      return "云台";
    case RG_MENU_RETURN:       return "返回";
    default:                   return "";
    }
}

const char * rg_menu_domain_title_key(rg_menu_domain_t domain)
{
    switch(domain) {
    case RG_MENU_IMAGE_MODE:   return "imageMode";
    case RG_MENU_VISIBLE_PAR:  return "imageParaVisible";
    case RG_MENU_INFRARED_PAR: return "imageParaInfrared";
    case RG_MENU_GNSS:         return "gnss";
    case RG_MENU_COMPASS:      return "compass";
    case RG_MENU_SETTINGS:     return "setup";
    case RG_MENU_PSEUDOCOLOR:  return "pseudoColor";
    case RG_MENU_PLAYBACK:     return "playBack";
    case RG_MENU_RANGEFINDER:  return "rangefinder";
    case RG_MENU_DISPLAY:      return "display";
    case RG_MENU_PANTILT:      return "panTilt";
    case RG_MENU_RETURN:       return "exit";
    default:                   return "";
    }
}

const char * rg_menu_domain_icon_normal(rg_menu_domain_t domain)
{
    switch(domain) {
    case RG_MENU_IMAGE_MODE:   return IMAGES_PATH "Imagemode-1.png";
    case RG_MENU_VISIBLE_PAR:  return IMAGES_PATH "Imagemodelight-1.png";
    case RG_MENU_INFRARED_PAR: return IMAGES_PATH "Imagemodeir-1.png";
    case RG_MENU_GNSS:         return IMAGES_PATH "modegps-1.png";
    case RG_MENU_COMPASS:      return IMAGES_PATH "modecompass-1.png";
    case RG_MENU_SETTINGS:     return IMAGES_PATH "modeset-1.png";
    case RG_MENU_PSEUDOCOLOR:  return IMAGES_PATH "modePseudo-color-1.png";
    case RG_MENU_PLAYBACK:     return IMAGES_PATH "modeReplay-1.png";
    case RG_MENU_RANGEFINDER:  return IMAGES_PATH "modeRangefinder-1.png";
    case RG_MENU_DISPLAY:      return IMAGES_PATH "modeDisplay-1.png";
    case RG_MENU_PANTILT:      return IMAGES_PATH "modeholder-1.png";
    case RG_MENU_RETURN:       return IMAGES_PATH "modeback-1.png";
    default:                   return IMAGES_PATH "modeback-1.png";
    }
}

const char * rg_menu_domain_icon_focused(rg_menu_domain_t domain)
{
    switch(domain) {
    case RG_MENU_IMAGE_MODE:   return IMAGES_PATH "Imagemode-2.png";
    case RG_MENU_VISIBLE_PAR:  return IMAGES_PATH "Imagemodelight-2.png";
    case RG_MENU_INFRARED_PAR: return IMAGES_PATH "Imagemodeir-2.png";
    case RG_MENU_GNSS:         return IMAGES_PATH "modegps-2.png";
    case RG_MENU_COMPASS:      return IMAGES_PATH "modecompass-2.png";
    case RG_MENU_SETTINGS:     return IMAGES_PATH "modeset-2.png";
    case RG_MENU_PSEUDOCOLOR:  return IMAGES_PATH "modePseudo-color-2.png";
    case RG_MENU_PLAYBACK:     return IMAGES_PATH "modeReplay-2.png";
    case RG_MENU_RANGEFINDER:  return IMAGES_PATH "modeRangefinder-2.png";
    case RG_MENU_DISPLAY:      return IMAGES_PATH "modeDisplay-2.png";
    case RG_MENU_PANTILT:      return IMAGES_PATH "modeholder-2.png";
    case RG_MENU_RETURN:       return IMAGES_PATH "modeback-2.png";
    default:                   return IMAGES_PATH "modeback-2.png";
    }
}

/* 弹窗按钮：直接用 label 充当按钮——LVGL 的 label 可入焦点组并响应
 * LV_STATE_FOCUSED 样式（聚焦底色/青字），无需 lv_button 额外开销 */
static lv_obj_t * create_window_btn(lv_obj_t * parent, const char * text)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_obj_set_size(lbl, lv_pct(100), LV_SIZE_CONTENT);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lbl, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_radius(lbl, 4, 0);
    lv_obj_set_style_pad_ver(lbl, 12, 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(lbl, 0, 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_BG3), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(lbl, RG_OPA_BG3, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT2), LV_PART_MAIN | LV_STATE_FOCUSED);
    return lbl;
}

static lv_obj_t * create_date_btn(lv_obj_t * parent, const char * text)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_radius(lbl, 4, 0);
    lv_obj_set_style_pad_hor(lbl, 10, 0);
    lv_obj_set_style_pad_ver(lbl, 5, 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(lbl, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(lbl, 1, 0);
    lv_obj_set_style_border_color(lbl, lv_color_hex(RG_COLOR_BORDER3), 0);

    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_BG3), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(lbl, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(lbl, lv_color_hex(RG_COLOR_BORDER2), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT2), LV_PART_MAIN | LV_STATE_FOCUSED);
    return lbl;
}

static void create_date_sep(lv_obj_t * parent, const char * text)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT1), 0);
}

/* 创建全部菜单对象（初始全部隐藏，由控制器按导航状态显隐）。
 * main_page 为 OSD 主屏内容根，菜单内面板都挂它；全局弹窗/提示条挂 layer_top。 */
void rg_menu_view_init(rg_menu_view_t * v, lv_obj_t * main_page, const rg_state_t * st)
{
    if(v == NULL || main_page == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    v->main_page = main_page;

    /* ---- 1. 右侧 7 槽位环形主菜单 ---- */
    v->menu_box = rg_panel_create(main_page);
    lv_obj_align(v->menu_box, LV_ALIGN_TOP_RIGHT, RG_MENU_X, RG_MENU_Y);
    lv_obj_set_flex_flow(v->menu_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->menu_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_hidden(v->menu_box, true);

    v->up_btn = lv_image_create(v->menu_box);
    lv_image_set_src(v->up_btn, IMAGES_PATH "menuup-1.png");

    v->slots_box = rg_panel_create(v->menu_box);
    /* SLOTS_BOX_H=400 由来：7 个可见槽按 56px 步进（6*56+48=384px）+ 上下 pad_ver 各 8px */
    lv_obj_set_size(v->slots_box, RG_MENU_ICON_SIZE, RG_MENU_SLOTS_BOX_H);
    lv_obj_set_style_pad_ver(v->slots_box, 8, 0);

    for(uint32_t i = 0; i < RG_MAX_TOP_ICONS; i++) {
        v->top_icons[i] = lv_image_create(v->slots_box);
        lv_obj_set_size(v->top_icons[i], RG_MENU_ICON_SIZE, RG_MENU_ICON_SIZE);
        lv_obj_set_style_image_recolor(v->top_icons[i], lv_color_hex(RG_COLOR_TEXT2), 0);
        lv_obj_set_style_image_recolor_opa(v->top_icons[i], LV_OPA_0, 0);
        lv_obj_set_hidden(v->top_icons[i], true);
    }

    v->down_btn = lv_image_create(v->menu_box);
    lv_image_set_src(v->down_btn, IMAGES_PATH "menudown-1.png");

    v->tooltip_box = rg_panel_create(main_page);
    /* 设计稿给出的是绝对 Y（RG_MENU_TOOLTIP_ABS_CY），而 RIGHT_MID 对齐原点在
     * 垂直中心，故减去 content_h/2 换算成相对偏移 */
    lv_obj_align(v->tooltip_box, LV_ALIGN_RIGHT_MID,
                 RG_MENU_TOOLTIP_X, RG_MENU_TOOLTIP_ABS_CY - st->content_h / 2);
    lv_obj_set_style_radius(v->tooltip_box, 4, 0);
    lv_obj_set_style_bg_color(v->tooltip_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->tooltip_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->tooltip_box, 1, 0);
    lv_obj_set_style_border_color(v->tooltip_box, lv_color_hex(RG_COLOR_BORDER1), 0);
    lv_obj_set_style_pad_hor(v->tooltip_box, 14, 0);
    lv_obj_set_style_pad_ver(v->tooltip_box, 8, 0);
    lv_obj_set_hidden(v->tooltip_box, true);

    v->tooltip_label = lv_label_create(v->tooltip_box);
    lv_obj_set_style_text_font(v->tooltip_label, rg_fonts()->misans_medium_14, 0);
    lv_obj_set_style_text_color(v->tooltip_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->tooltip_label, "");

    /* ---- 2. 二级子菜单容器 (8 行池) ---- */
    v->submenu_box = rg_panel_create(main_page);
    lv_obj_align(v->submenu_box, LV_ALIGN_TOP_RIGHT, RG_SUBMENU_X, RG_SUBMENU_Y);
    lv_obj_set_flex_flow(v->submenu_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_radius(v->submenu_box, 4, 0);
    lv_obj_set_style_bg_color(v->submenu_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->submenu_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->submenu_box, 1, 0);
    lv_obj_set_style_border_color(v->submenu_box, lv_color_hex(RG_COLOR_BORDER1), 0);
    lv_obj_set_hidden(v->submenu_box, true);

    v->submenu_title_box = rg_panel_create(v->submenu_box);
    lv_obj_set_size(v->submenu_title_box, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(v->submenu_title_box, lv_color_hex(RG_COLOR_BG4), 0);
    lv_obj_set_style_bg_opa(v->submenu_title_box, RG_OPA_BG4, 0);
    lv_obj_set_style_pad_hor(v->submenu_title_box, 12, 0);
    lv_obj_set_style_pad_ver(v->submenu_title_box, 10, 0);

    v->submenu_title_label = lv_label_create(v->submenu_title_box);
    lv_obj_set_width(v->submenu_title_label, lv_pct(100));
    lv_label_set_long_mode(v->submenu_title_label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(v->submenu_title_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->submenu_title_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->submenu_title_label, "");

    v->submenu_rows_box = rg_panel_create(v->submenu_box);
    lv_obj_set_flex_flow(v->submenu_rows_box, LV_FLEX_FLOW_COLUMN);
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        v->submenu_rows[i] = rg_mc_row_create(v->submenu_rows_box);
        lv_obj_set_hidden(v->submenu_rows[i].root, true);
    }

    /* ---- 3. 三级坏点子菜单容器 (6 行池) ---- */
    v->badpixel_box = rg_panel_create(main_page);
    lv_obj_set_flex_flow(v->badpixel_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_radius(v->badpixel_box, 4, 0);
    lv_obj_set_style_bg_color(v->badpixel_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->badpixel_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->badpixel_box, 1, 0);
    lv_obj_set_style_border_color(v->badpixel_box, lv_color_hex(RG_COLOR_BORDER1), 0);
    lv_obj_set_hidden(v->badpixel_box, true);
    for(uint32_t i = 0; i < RG_BADPIXEL_ROWS; i++) {
        v->badpixel_rows[i] = rg_mc_row_create(v->badpixel_box);
    }

    /* ---- 4. 菜单通用确认/信息弹窗（window_box，对应原工程 ui_window） ---- */
    v->window_box = rg_panel_create(main_page);
    lv_obj_set_style_min_width(v->window_box, 280, 0);
    lv_obj_set_style_max_width(v->window_box, 400, 0);
    lv_obj_set_flex_flow(v->window_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->window_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->window_box, 4, 0);
    lv_obj_set_style_bg_color(v->window_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->window_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->window_box, 1, 0);
    lv_obj_set_style_border_color(v->window_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_hidden(v->window_box, true);

    v->window_text = lv_label_create(v->window_box);
    lv_obj_set_style_max_width(v->window_text, 396, 0);
    lv_label_set_long_mode(v->window_text, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->window_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->window_text, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(v->window_text, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->window_text, 20, 0);
    lv_obj_set_style_pad_ver(v->window_text, 16, 0);
    lv_label_set_text(v->window_text, "");

    v->window_ok = create_window_btn(v->window_box, ui_i18n_text("confirm"));
    v->window_cancel = create_window_btn(v->window_box, ui_i18n_text("cancel"));

    /* window_popup: 校准/恢复出厂/格式化/WiFi/版本 等弹窗的 popup 描述符 */
    v->window_popup.root = v->window_box;
    v->window_popup.group = lv_group_create();
    if(v->window_popup.group != NULL) {
        lv_group_add_obj(v->window_popup.group, v->window_ok);
        lv_group_add_obj(v->window_popup.group, v->window_cancel);
    }
    v->window_popup.default_focus = v->window_cancel;

    /* ---- 5. 日期时间设置弹窗（date_box，对应原工程 ui_Setdate） ---- */
    v->date_box = rg_panel_create(main_page);
    lv_obj_set_flex_flow(v->date_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->date_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_max_width(v->date_box, 400, 0);
    lv_obj_set_style_radius(v->date_box, 4, 0);
    lv_obj_set_style_bg_color(v->date_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->date_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->date_box, 1, 0);
    lv_obj_set_style_border_color(v->date_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_style_pad_hor(v->date_box, 14, 0);
    lv_obj_set_style_pad_ver(v->date_box, 12, 0);
    lv_obj_set_style_pad_row(v->date_box, 10, 0);
    lv_obj_set_hidden(v->date_box, true);

    lv_obj_t * date_fields_row = rg_panel_create(v->date_box);
    lv_obj_set_flex_flow(date_fields_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(date_fields_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(date_fields_row, 4, 0);
    lv_obj_set_style_base_dir(date_fields_row, LV_BASE_DIR_LTR, 0);

    /* 日期 6 槽宽：年为 4 位数字取 60px，月/日/时/分/秒各为 2 位数字取 40px */
    v->date_spins[0] = rg_date_spin_create(date_fields_row, "2026", 60, false, false);
    create_date_sep(date_fields_row, "-");
    v->date_spins[1] = rg_date_spin_create(date_fields_row, "01", 40, false, false);
    create_date_sep(date_fields_row, "-");
    v->date_spins[2] = rg_date_spin_create(date_fields_row, "01", 40, false, false);
    create_date_sep(date_fields_row, " ");
    v->date_spins[3] = rg_date_spin_create(date_fields_row, "00", 40, false, false);
    create_date_sep(date_fields_row, ":");
    v->date_spins[4] = rg_date_spin_create(date_fields_row, "00", 40, false, false);
    create_date_sep(date_fields_row, ":");
    v->date_spins[5] = rg_date_spin_create(date_fields_row, "00", 40, false, false);

    lv_obj_t * date_btn_row = rg_panel_create(v->date_box);
    lv_obj_set_flex_flow(date_btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(date_btn_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(date_btn_row, 20, 0);

    v->date_ok = create_date_btn(date_btn_row, ui_i18n_text("confirm"));
    v->date_cancel = create_date_btn(date_btn_row, ui_i18n_text("cancel"));

    /* ---- 6. 全局关机确认弹窗 (lv_layer_top()) ---- */
    v->dialog_box = rg_panel_create(lv_layer_top());
    lv_obj_set_style_min_width(v->dialog_box, 280, 0);
    lv_obj_set_style_max_width(v->dialog_box, 560, 0);
    lv_obj_center(v->dialog_box);
    lv_obj_set_flex_flow(v->dialog_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->dialog_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->dialog_box, 4, 0);
    lv_obj_set_style_bg_color(v->dialog_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->dialog_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->dialog_box, 1, 0);
    lv_obj_set_style_border_color(v->dialog_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_hidden(v->dialog_box, true);

    v->dialog_text = lv_label_create(v->dialog_box);
    lv_obj_set_style_max_width(v->dialog_text, 556, 0);
    lv_label_set_long_mode(v->dialog_text, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->dialog_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->dialog_text, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(v->dialog_text, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->dialog_text, 28, 0);
    lv_obj_set_style_pad_ver(v->dialog_text, 16, 0);
    lv_label_set_text(v->dialog_text, ui_i18n_text("confirmShutDown"));

    v->dialog_ok = create_window_btn(v->dialog_box, ui_i18n_text("confirm"));
    v->dialog_cancel = create_window_btn(v->dialog_box, ui_i18n_text("cancel"));

    /* dialog_popup: 关机/测距/关机中 弹窗的 popup 描述符 */
    v->dialog_popup.root = v->dialog_box;
    v->dialog_popup.group = lv_group_create();
    if(v->dialog_popup.group != NULL) {
        lv_group_add_obj(v->dialog_popup.group, v->dialog_ok);
        lv_group_add_obj(v->dialog_popup.group, v->dialog_cancel);
    }
    v->dialog_popup.default_focus = v->dialog_cancel;

    /* ---- 7. 全局顶部轻提示条 (lv_layer_top()) ---- */
    v->hint_box = rg_panel_create(lv_layer_top());
    lv_obj_set_style_max_width(v->hint_box, 760, 0);
    lv_obj_align(v->hint_box, LV_ALIGN_TOP_MID, 0, 100);
    lv_obj_set_flex_flow(v->hint_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->hint_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->hint_box, 4, 0);
    lv_obj_set_style_bg_color(v->hint_box, lv_color_hex(RG_COLOR_BG1), 0);
    lv_obj_set_style_bg_opa(v->hint_box, RG_OPA_BG1, 0);
    lv_obj_set_style_border_width(v->hint_box, 1, 0);
    lv_obj_set_style_border_color(v->hint_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_style_pad_hor(v->hint_box, 14, 0);
    lv_obj_set_style_pad_ver(v->hint_box, 8, 0);
    lv_obj_set_style_pad_column(v->hint_box, 8, 0);
    lv_obj_set_hidden(v->hint_box, true);

    v->hint_icon = lv_image_create(v->hint_box);
    lv_image_set_src(v->hint_icon, IMAGES_PATH "hint-02.png");

    v->hint_label = lv_label_create(v->hint_box);
    lv_obj_set_style_max_width(v->hint_label, 690, 0);
    lv_label_set_long_mode(v->hint_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->hint_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->hint_label, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(v->hint_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->hint_label, "");

    /* hint_popup: 测距提示/关机中提示 的 popup 描述符（无交互按钮） */
    v->hint_popup.root = v->hint_box;
    v->hint_popup.group = NULL;
    v->hint_popup.default_focus = NULL;

    rg_menu_view_rebuild_top_icons(v, st);
}

/* 仅释放 layer_top 上的全局对象；main_page 子对象随 osd 主屏删除一并销毁 */
void rg_menu_view_deinit(rg_menu_view_t * v)
{
    if(v == NULL) return;
    if(v->dialog_box != NULL) lv_obj_delete(v->dialog_box);
    if(v->hint_box != NULL) lv_obj_delete(v->hint_box);
    if(v->dialog_popup.group != NULL) lv_group_delete(v->dialog_popup.group);
    if(v->hint_popup.group != NULL) lv_group_delete(v->hint_popup.group);
    if(v->window_popup.group != NULL) lv_group_delete(v->window_popup.group);
    memset(v, 0, sizeof(*v));
}

int rg_menu_view_find_domain_slot(const rg_state_t * st, rg_menu_domain_t domain)
{
    if(st == NULL) return -1;
    for(uint8_t i = 0; i < st->top_icon_count; i++) {
        if(st->top_domains[i] == domain) return (int)i;
    }
    return -1;
}

/* 高亮切换：换 *-2.png 源图并叠加 10% 青色 recolor（轻微着色提示焦点） */
void rg_menu_view_set_top_icon_hot(rg_menu_view_t * v, const rg_state_t * st, uint8_t slot, bool hot)
{
    if(v == NULL || st == NULL || slot >= st->top_icon_count || v->top_icons[slot] == NULL) return;
    rg_menu_domain_t dom = st->top_domains[slot];
    v->top_icon_hot[slot] = hot;
    lv_image_set_src(v->top_icons[slot],
                     hot ? rg_menu_domain_icon_focused(dom) : rg_menu_domain_icon_normal(dom));
    lv_obj_set_style_image_recolor_opa(v->top_icons[slot], hot ? LV_OPA_10 : LV_OPA_0, 0);
}

void rg_menu_view_rebuild_top_icons(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    for(uint8_t i = 0; i < RG_MAX_TOP_ICONS; i++) {
        if(i < st->top_icon_count) {
            rg_menu_view_set_top_icon_hot(v, st, i, false);
        } else if(v->top_icons[i] != NULL) {
            v->top_icon_hot[i] = false;
            lv_obj_set_hidden(v->top_icons[i], true);
        }
    }
    rg_menu_view_update_ring_positions(v, st);
}

/* 环形窗口布局：pos=(i-当前槽+count)%count 即图标相对当前槽的环形距离，
 * 前 7 个按 56px 步进纵排（绝对定位，非 flex），其余隐藏——
 * 视觉上当前项恒在顶端，上下键移动时整列图标"滚动"。 */
void rg_menu_view_update_ring_positions(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL || st->top_icon_count == 0U) return;
    int count = (int)st->top_icon_count;
    int start = (int)st->top_current_slot;
    for(int i = 0; i < count; i++) {
        int pos = (i - start + count) % count;
        if(pos < RG_MENU_VISIBLE_SLOTS) {
            lv_obj_set_hidden(v->top_icons[i], false);
            lv_obj_set_pos(v->top_icons[i], 0, pos * RG_MENU_ICON_STEP);
        } else {
            lv_obj_set_hidden(v->top_icons[i], true);
        }
    }
}

/* 纯 ASCII 数值/代号（磁偏角 -12 / .05、倍率 x4.0、亮度、制式等）在阿语 RTL 下保持 LTR，
 * 避免 BiDi 翻转负号/小数点顺序；含非 ASCII 字符的译文才跟随 RTL。 */
static bool is_ascii_value(const char * s)
{
    if(s == NULL || s[0] == '\0') return false;
    for(const unsigned char * p = (const unsigned char *)s; *p != '\0'; p++) {
        if(*p >= 0x80U) return false;
    }
    return true;
}

/* 配置单行：名称走 i18n 翻译，值串原样显示（数字/型号等不翻译） */
static void setup_submenu_row(rg_menu_view_t * v,
                              uint8_t idx,
                              const char * icon_src,
                              bool transparent_icon,
                               const char * name_key,
                              const char * val_str,
                              bool show_arrows)
{
    if(idx >= RG_MAX_SUBMENU_ROWS) return;
    rg_mc_row_t * r = &v->submenu_rows[idx];
    lv_obj_set_hidden(r->root, false);
    rg_mc_row_configure(r,
                        icon_src,
                        transparent_icon,
                         (name_key && name_key[0] != '\0') ? ui_i18n_text(name_key) : "",
                        val_str,
                        show_arrows);
    if(r->value_label != NULL) {
        lv_base_dir_t vdir = (ui_i18n_is_rtl() && !is_ascii_value(val_str))
                                 ? LV_BASE_DIR_RTL
                                 : LV_BASE_DIR_LTR;
        lv_obj_set_style_base_dir(r->value_label, vdir, 0);
    }
}

/* 按功能域填充 L2：先隐藏全部 8 行池再点亮所需行，行数必须与
 * menu_ctrl.c 的 submenu_row_count_for 一致；且各域行序与 menu_ctrl.c
 * 的 idx 分支以及 rg_ipc_bridge.c（如显示域下标 2 放大倍率直写
 * submenu_rows[2]）按裸索引强耦合，改序须同步检查三处。
 * 静态字符串表均为 i18n 源键；纯数字/协议代号（BD、GPS、1HZ、10/30/60）刻意不翻译。 */
void rg_menu_view_populate_submenu(rg_menu_view_t * v, const rg_state_t * st, rg_menu_domain_t domain)
{
    if(v == NULL || st == NULL) return;
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        lv_obj_set_hidden(v->submenu_rows[i].root, true);
    }
    lv_label_set_text(v->submenu_title_label, ui_i18n_text(rg_menu_domain_title_key(domain)));

    char buf1[32];
    char buf2[32];
    static const char * const k_on_off[2] = { "on", "off" };
    static const char * const k_day_night[2] = { "daytime", "night" };
    static const char * const k_fusion[3] = { "visible", "infrared", "fusion" };
    static const char * const k_gnss_sys[4] = { "BD", "GPS", "GLONASS", "GNSS" };
    static const char * const k_pseudos[8] = {
        "pseudoColor1", "pseudoColor2", "pseudoColor3", "pseudoColor4", "pseudoColor5", "pseudoColor6", "pseudoColor7", "pseudoColor8"
    };
    static const char * const k_rf_freq[2] = { "once", "continuous" };
    static const char * const k_rf_dur[5] = { "once", "10", "30", "60", "always" };
    static const char * const k_ptz_act[2] = { "stop", "start" };

    switch(domain) {
    case RG_MENU_IMAGE_MODE:
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeitem1.png", false, "dayNightSwitch",
                          ui_i18n_text(k_day_night[st->day_night_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeitem2.png", false, "modeSwitch",
                          ui_i18n_text(k_fusion[st->fusion_mode_idx % 3U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeitem3.png", false, "targetRecognition",
                          ui_i18n_text(k_on_off[st->detect_sw_idx & 1U]), true);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_VISIBLE_PAR:
        snprintf(buf1, sizeof(buf1), "%d", st->vis_brightness);
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeiritem2.png", false, "luma", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->vis_contrast);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeiritem3.png", false, "contrast", buf1, true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem4.png", false, "dehazeSwitch",
                          ui_i18n_text(k_on_off[st->vis_fog_sw_idx & 1U]), true);
        snprintf(buf1, sizeof(buf1), "%d", st->vis_fog_strength);
        setup_submenu_row(v, 3, IMAGES_PATH "imagemodeiritem4.png", false, "dehazeStrength", buf1, true);
        setup_submenu_row(v, 4, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_INFRARED_PAR:
        snprintf(buf1, sizeof(buf1), "%d", st->ir_brightness);
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeiritem2.png", false, "luma", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->ir_contrast);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeiritem3.png", false, "contrast", buf1, true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem5.png", false, "badPixelRemoval", "", false);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_GNSS:
        setup_submenu_row(v, 0, IMAGES_PATH "modegpsitem2.png", false, "switch",
                          ui_i18n_text(k_on_off[st->gnss_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "modegpsitem3.png", false, "positionSystem",
                          k_gnss_sys[st->gnss_sys_idx & 3U], true);
        setup_submenu_row(v, 2, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_COMPASS:
        /* 磁偏角拆两行显示：row2 整数段、row3 小数段；
         * row3 用透明图标占位保持与上行对齐 */
        rg_state_format_declination(st->declination_total, buf1, sizeof(buf1), buf2, sizeof(buf2));
        setup_submenu_row(v, 0, IMAGES_PATH "modecompassitem1.png", false, "switch",
                          ui_i18n_text(k_on_off[st->compass_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "modecompassitem2.png", false, "calibration", "", false);
        setup_submenu_row(v, 2, IMAGES_PATH "modecompassitem3.png", false, "magneticDeclination", buf1, true);
        setup_submenu_row(v, 3, IMAGES_PATH "modecompassitem3.png", true, "", buf2, true);
        setup_submenu_row(v, 4, IMAGES_PATH "modecompassitem4.png", false, "save", "", false);
        setup_submenu_row(v, 5, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_SETTINGS: {
        const char * lang_name = ui_i18n_pack_lang_name(ui_i18n_current_index());
        setup_submenu_row(v, 0, IMAGES_PATH "modesetitem1.png", false, "languageMenu",
                          (lang_name != NULL) ? lang_name : "", true);
        setup_submenu_row(v, 1, IMAGES_PATH "modesetitem2.png", false, "restoreFactorySetting", "", false);
        setup_submenu_row(v, 2, IMAGES_PATH "modesetitem3.png", false, "formatDisk", "", false);
        setup_submenu_row(v, 3, IMAGES_PATH "modesetitem4.png", false, "dateTimeSetting", "", false);
        setup_submenu_row(v, 4, IMAGES_PATH "modesetitem5.png", false, "wifiSwitch",
                          ui_i18n_text(k_on_off[st->wifi_sw_idx & 1U]), true);
        setup_submenu_row(v, 5, IMAGES_PATH "modesetitem6.png", false, "wifiInfoDisplay", "", false);
        setup_submenu_row(v, 6, IMAGES_PATH "modesetitem7.png", false, "version", "", false);
        setup_submenu_row(v, 7, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;
    }

    case RG_MENU_PSEUDOCOLOR:
        setup_submenu_row(v, 0, IMAGES_PATH "modepseudoitem2.png", false, "type",
                          ui_i18n_text(k_pseudos[st->pseudo_idx & 7U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_RANGEFINDER: {
        const char * freq_t = (st->range_freq_idx == 0U) ? ui_i18n_text(k_rf_freq[0]) : k_rf_freq[1];
        const char * dur_raw = k_rf_dur[st->range_dur_idx % 5U];
        const char * dur_t = (st->range_dur_idx == 0U || st->range_dur_idx == 4U)
                                 ? ui_i18n_text(dur_raw)
                                 : dur_raw;
        setup_submenu_row(v, 0, IMAGES_PATH "Rangefinderitem1.png", false, "switch",
                          ui_i18n_text(k_on_off[st->range_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "Rangefinderitem2.png", false, "rangeFrequency", freq_t, true);
        setup_submenu_row(v, 2, IMAGES_PATH "Rangefinderitem3.png", false, "rangeDurationMin", dur_t, true);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;
    }

    case RG_MENU_DISPLAY:
        snprintf(buf1, sizeof(buf1), "x%.*f", (int)st->zoom_precision, (double)st->zoom_value);
        setup_submenu_row(v, 0, IMAGES_PATH "displayitem1.png", false, "pip",
                          ui_i18n_text(k_on_off[st->pip_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "displayitem2.png", false, "extend",
                          ui_i18n_text(k_on_off[st->exp_power_idx & 1U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem1.png", false, "zoomFactor", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->disp_brightness);
        setup_submenu_row(v, 3, IMAGES_PATH "imagemodeiritem2.png", false, "luma", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->disp_contrast);
        setup_submenu_row(v, 4, IMAGES_PATH "imagemodeiritem3.png", false, "contrast", buf1, true);
        setup_submenu_row(v, 5, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    case RG_MENU_PANTILT:
        setup_submenu_row(v, 0, IMAGES_PATH "holderitem1.png", false, "up",
                          ui_i18n_text(k_ptz_act[st->ptz_up_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "holderitem2.png", false, "down",
                          ui_i18n_text(k_ptz_act[st->ptz_down_idx & 1U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "holderitem3.png", false, "left",
                          ui_i18n_text(k_ptz_act[st->ptz_left_idx & 1U]), true);
        setup_submenu_row(v, 3, IMAGES_PATH "holderitem4.png", false, "right",
                          ui_i18n_text(k_ptz_act[st->ptz_right_idx & 1U]), true);
        snprintf(buf1, sizeof(buf1), "%d", st->ptz_h_speed);
        setup_submenu_row(v, 4, IMAGES_PATH "holderitem5.png", false, "horizontalSpeed", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->ptz_v_speed);
        setup_submenu_row(v, 5, IMAGES_PATH "holderitem6.png", false, "verticalSpeed", buf1, true);
        setup_submenu_row(v, 6, IMAGES_PATH "menuitenback1.png", false, "exit", "", false);
        break;

    default:
        break;
    }

    if(st->current_menu_state == domain &&
       st->submenu_item_state == RG_ITEM_SELECT_STATE &&
       st->submenu_index < RG_MAX_SUBMENU_ROWS &&
       !lv_obj_is_hidden(v->submenu_rows[st->submenu_index].root)) {
        rg_mc_row_set_selected(&v->submenu_rows[st->submenu_index], true);
    }
}

/* L3 坏点面板固定 6 行：row0 数量只读（无箭头），row1 阈值可调，
 * row2..4 清除/恢复/保存动作行，row5 返回 */
void rg_menu_view_populate_badpixel(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    char cnt_buf[32];
    char th_buf[32];
    snprintf(cnt_buf, sizeof(cnt_buf), "%u", (unsigned)st->bp_count);
    snprintf(th_buf, sizeof(th_buf), "%u", (unsigned)st->bp_threshold);

    rg_mc_row_configure(&v->badpixel_rows[0], NULL, false, ui_i18n_text("badPixelCount"), cnt_buf, false);
    rg_mc_row_configure(&v->badpixel_rows[1], NULL, false, ui_i18n_text("threshold"), th_buf, true);
    rg_mc_row_configure(&v->badpixel_rows[2], NULL, false, ui_i18n_text("clear"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[3], NULL, false, ui_i18n_text("restore"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[4], NULL, false, ui_i18n_text("save"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[5], NULL, false, ui_i18n_text("exit"), "", false);
    if(v->badpixel_rows[0].value_label != NULL) {
        lv_obj_set_style_base_dir(v->badpixel_rows[0].value_label, LV_BASE_DIR_LTR, 0);
    }
    if(v->badpixel_rows[1].value_label != NULL) {
        lv_obj_set_style_base_dir(v->badpixel_rows[1].value_label, LV_BASE_DIR_LTR, 0);
    }

    if(st->badpixel_open &&
       st->badpixel_item_state == RG_ITEM_SELECT_STATE &&
       st->badpixel_index < RG_BADPIXEL_ROWS) {
        rg_mc_row_set_selected(&v->badpixel_rows[st->badpixel_index], true);
    }
}

void rg_menu_view_sync_date_spins(rg_menu_view_t * v, const ui_datetime_t * dt)
{
    if(v == NULL || dt == NULL) return;
    lv_label_set_text_fmt(v->date_spins[0].num_label, "%04d", dt->year);
    lv_label_set_text_fmt(v->date_spins[1].num_label, "%02d", dt->month);
    lv_label_set_text_fmt(v->date_spins[2].num_label, "%02d", dt->day);
    lv_label_set_text_fmt(v->date_spins[3].num_label, "%02d", dt->hour);
    lv_label_set_text_fmt(v->date_spins[4].num_label, "%02d", dt->minute);
    lv_label_set_text_fmt(v->date_spins[5].num_label, "%02d", dt->second);
}

void rg_menu_view_show_window(rg_menu_view_t * v,
                              const char * text,
                              bool show_ok,
                              bool show_cancel,
                              int32_t offset_x)
{
    if(v == NULL || v->window_box == NULL) return;
    lv_label_set_text(v->window_text, text ? text : "");
    lv_obj_set_hidden(v->window_ok, !show_ok);
    lv_obj_set_hidden(v->window_cancel, !show_cancel);
    lv_obj_set_hidden(v->window_box, false);
    /* LVGL 坑：文本变化后尺寸未重算，须先 update_layout 再 OUT_LEFT_MID 对齐，
     * 否则弹窗按旧尺寸定位导致偏移 */
    lv_obj_update_layout(v->window_box);
    lv_obj_align_to(v->window_box, v->submenu_box, LV_ALIGN_OUT_LEFT_MID, offset_x, RG_HINT_OFFSET_Y);
}

void rg_menu_view_hide_window(rg_menu_view_t * v)
{
    if(v == NULL || v->window_box == NULL) return;
    lv_obj_set_hidden(v->window_box, true);
}

/* 语言切换后重翻译所有可见固定文案与 L2/L3 菜单（populate 内部自动保留当前选中行的高亮样式），
 * 并同步阿拉伯语 RTL 文本方向与对齐。 */
void rg_menu_view_relocalize(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    bool rtl = ui_i18n_is_rtl();
    lv_base_dir_t dir = rtl ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR;
    lv_text_align_t name_align = rtl ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_LEFT;

    if(v->tooltip_label != NULL) {
        lv_obj_set_style_base_dir(v->tooltip_label, dir, 0);
        lv_obj_set_style_text_align(v->tooltip_label, name_align, 0);
    }
    if(v->submenu_title_label != NULL) {
        lv_obj_set_style_base_dir(v->submenu_title_label, dir, 0);
        lv_obj_set_style_text_align(v->submenu_title_label, name_align, 0);
    }
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        if(v->submenu_rows[i].name_label != NULL) {
            lv_obj_set_style_base_dir(v->submenu_rows[i].name_label, dir, 0);
            lv_obj_set_style_text_align(v->submenu_rows[i].name_label, name_align, 0);
        }
        if(v->submenu_rows[i].value_label != NULL) {
            const char * val = lv_label_get_text(v->submenu_rows[i].value_label);
            lv_base_dir_t vdir = (rtl && !is_ascii_value(val)) ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR;
            lv_obj_set_style_base_dir(v->submenu_rows[i].value_label, vdir, 0);
        }
    }
    for(uint32_t i = 0; i < RG_BADPIXEL_ROWS; i++) {
        if(v->badpixel_rows[i].name_label != NULL) {
            lv_obj_set_style_base_dir(v->badpixel_rows[i].name_label, dir, 0);
            lv_obj_set_style_text_align(v->badpixel_rows[i].name_label, name_align, 0);
        }
        if(v->badpixel_rows[i].value_label != NULL) {
            lv_obj_set_style_base_dir(v->badpixel_rows[i].value_label, LV_BASE_DIR_LTR, 0);
        }
    }

    lv_obj_t * const center_labels[] = {
        v->window_text, v->window_ok, v->window_cancel,
        v->date_ok, v->date_cancel,
        v->dialog_text, v->dialog_ok, v->dialog_cancel,
        v->hint_label,
    };
    for(size_t i = 0; i < sizeof(center_labels) / sizeof(center_labels[0]); i++) {
        if(center_labels[i] != NULL) {
            lv_obj_set_style_base_dir(center_labels[i], dir, 0);
        }
    }

    if(st->top_current_slot < st->top_icon_count) {
        rg_menu_domain_t dom = st->top_domains[st->top_current_slot];
        lv_label_set_text(v->tooltip_label, ui_i18n_text(rg_menu_domain_title_key(dom)));
    }
    if(st->current_menu_state != RG_MENU_NONE) {
        rg_menu_view_populate_submenu(v, st, st->current_menu_state);
    }
    if(st->badpixel_open) {
        rg_menu_view_populate_badpixel(v, st);
    }
    lv_label_set_text(v->window_ok, ui_i18n_text("confirm"));
    lv_label_set_text(v->window_cancel, ui_i18n_text("cancel"));
    lv_label_set_text(v->date_ok, ui_i18n_text("confirm"));
    lv_label_set_text(v->date_cancel, ui_i18n_text("cancel"));
    lv_label_set_text(v->dialog_text, ui_i18n_text("confirmShutDown"));
    lv_label_set_text(v->dialog_ok, ui_i18n_text("confirm"));
    lv_label_set_text(v->dialog_cancel, ui_i18n_text("cancel"));
    if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) {
        lv_label_set_text(v->hint_label, ui_i18n_text("warningShuttingDown"));
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
        lv_label_set_text(v->hint_label, ui_i18n_text("tipTurnOnRangefinder"));
    }
}
