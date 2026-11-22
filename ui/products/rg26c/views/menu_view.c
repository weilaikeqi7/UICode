#include "ui/products/rg26c/views/menu_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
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
    lv_obj_align(v->tooltip_box, LV_ALIGN_RIGHT_MID,
                 RG_MENU_TOOLTIP_X, RG_MENU_TOOLTIP_ABS_CY - st->content_h / 2);
    lv_obj_set_style_radius(v->tooltip_box, 4, 0);
    lv_obj_set_style_bg_color(v->tooltip_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->tooltip_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->tooltip_box, 1, 0);
    lv_obj_set_style_border_color(v->tooltip_box, lv_color_hex(RG_COLOR_BORDER1), 0);
    lv_obj_set_style_pad_left(v->tooltip_box, 10, 0);
    lv_obj_set_style_pad_right(v->tooltip_box, 25, 0);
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
    lv_obj_set_style_pad_left(v->submenu_title_box, 12, 0);
    lv_obj_set_style_pad_ver(v->submenu_title_box, 10, 0);

    v->submenu_title_label = lv_label_create(v->submenu_title_box);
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

    /* ---- 4. 菜单通用确认/信息弹窗 (ui_window) ---- */
    v->window_box = rg_panel_create(main_page);
    lv_obj_set_flex_flow(v->window_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->window_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->window_box, 4, 0);
    lv_obj_set_style_bg_color(v->window_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->window_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->window_box, 1, 0);
    lv_obj_set_style_border_color(v->window_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_hidden(v->window_box, true);

    v->window_text = lv_label_create(v->window_box);
    lv_obj_set_style_text_font(v->window_text, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(v->window_text, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->window_text, 55, 0);
    lv_obj_set_style_pad_ver(v->window_text, 12, 0);
    lv_label_set_text(v->window_text, "");

    v->window_ok = create_window_btn(v->window_box, ui_i18n_tr("确定"));
    v->window_cancel = create_window_btn(v->window_box, ui_i18n_tr("取消"));

    /* ---- 5. 日期时间设置弹窗 (ui_Setdate) ---- */
    v->date_box = rg_panel_create(main_page);
    lv_obj_set_flex_flow(v->date_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->date_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->date_box, 4, 0);
    lv_obj_set_style_bg_color(v->date_box, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->date_box, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->date_box, 1, 0);
    lv_obj_set_style_border_color(v->date_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_style_pad_all(v->date_box, 10, 0);
    lv_obj_set_style_pad_column(v->date_box, 5, 0);
    lv_obj_set_hidden(v->date_box, true);

    v->date_spins[0] = rg_date_spin_create(v->date_box, "2026", 60, false, false);
    create_date_sep(v->date_box, "-");
    v->date_spins[1] = rg_date_spin_create(v->date_box, "01", 40, false, false);
    create_date_sep(v->date_box, "-");
    v->date_spins[2] = rg_date_spin_create(v->date_box, "01", 40, false, false);
    create_date_sep(v->date_box, " ");
    v->date_spins[3] = rg_date_spin_create(v->date_box, "00", 40, false, false);
    create_date_sep(v->date_box, ":");
    v->date_spins[4] = rg_date_spin_create(v->date_box, "00", 40, false, false);
    create_date_sep(v->date_box, ":");
    v->date_spins[5] = rg_date_spin_create(v->date_box, "00", 40, false, false);
    create_date_sep(v->date_box, " ");
    v->date_ok = create_date_btn(v->date_box, ui_i18n_tr("确定"));
    create_date_sep(v->date_box, " ");
    v->date_cancel = create_date_btn(v->date_box, ui_i18n_tr("取消"));

    /* ---- 6. 全局关机确认弹窗 (lv_layer_top()) ---- */
    v->dialog_box = rg_panel_create(lv_layer_top());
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
    lv_obj_set_style_text_font(v->dialog_text, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(v->dialog_text, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->dialog_text, 55, 0);
    lv_obj_set_style_pad_ver(v->dialog_text, 12, 0);
    lv_label_set_text(v->dialog_text, ui_i18n_tr("确定关机？"));

    v->dialog_ok = create_window_btn(v->dialog_box, ui_i18n_tr("确定"));
    v->dialog_cancel = create_window_btn(v->dialog_box, ui_i18n_tr("取消"));

    /* ---- 7. 全局顶部轻提示条 (lv_layer_top()) ---- */
    v->hint_box = rg_panel_create(lv_layer_top());
    lv_obj_align(v->hint_box, LV_ALIGN_TOP_MID, 0, 100);
    lv_obj_set_flex_flow(v->hint_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->hint_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->hint_box, 4, 0);
    lv_obj_set_style_bg_color(v->hint_box, lv_color_hex(RG_COLOR_BG1), 0);
    lv_obj_set_style_bg_opa(v->hint_box, RG_OPA_BG1, 0);
    lv_obj_set_style_border_width(v->hint_box, 1, 0);
    lv_obj_set_style_border_color(v->hint_box, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_style_pad_left(v->hint_box, 6, 0);
    lv_obj_set_style_pad_ver(v->hint_box, 4, 0);
    lv_obj_set_hidden(v->hint_box, true);

    v->hint_icon = lv_image_create(v->hint_box);
    lv_image_set_src(v->hint_icon, IMAGES_PATH "hint-02.png");

    v->hint_label = lv_label_create(v->hint_box);
    lv_obj_set_style_text_font(v->hint_label, rg_fonts()->misans_regular_14, 0);
    lv_obj_set_style_text_color(v->hint_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_left(v->hint_label, 2, 0);
    lv_obj_set_style_pad_right(v->hint_label, 60, 0);
    lv_label_set_text(v->hint_label, "");

    rg_menu_view_rebuild_top_icons(v, st);
}

void rg_menu_view_deinit(rg_menu_view_t * v)
{
    if(v == NULL) return;
    if(v->dialog_box != NULL) lv_obj_delete(v->dialog_box);
    if(v->hint_box != NULL) lv_obj_delete(v->hint_box);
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

static void setup_submenu_row(rg_menu_view_t * v,
                              uint8_t idx,
                              const char * icon_src,
                              bool transparent_icon,
                              const char * name_zh,
                              const char * val_str,
                              bool show_arrows)
{
    if(idx >= RG_MAX_SUBMENU_ROWS) return;
    rg_mc_row_t * r = &v->submenu_rows[idx];
    lv_obj_set_hidden(r->root, false);
    rg_mc_row_configure(r,
                        icon_src,
                        transparent_icon,
                        (name_zh && name_zh[0] != '\0') ? ui_i18n_tr(name_zh) : "",
                        val_str,
                        show_arrows);
}

void rg_menu_view_populate_submenu(rg_menu_view_t * v, const rg_state_t * st, rg_menu_domain_t domain)
{
    if(v == NULL || st == NULL) return;
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        lv_obj_set_hidden(v->submenu_rows[i].root, true);
    }
    lv_label_set_text(v->submenu_title_label, ui_i18n_tr(rg_menu_domain_title_zh(domain)));

    char buf1[32];
    char buf2[32];
    static const char * const k_on_off[2] = { "开", "关" };
    static const char * const k_day_night[2] = { "白天", "黑夜" };
    static const char * const k_fusion[3] = { "可见光", "红外", "融合" };
    static const char * const k_gnss_sys[4] = { "BD", "GPS", "GLONASS", "GNSS" };
    static const char * const k_langs[4] = { "中文", "英文", "俄文", "阿拉伯语" };
    static const char * const k_pseudos[8] = {
        "白热", "黑热", "铁红", "沙漠黄", "绿热", "红热", "凸显", "勾边"
    };
    static const char * const k_rf_freq[2] = { "单次", "1HZ" };
    static const char * const k_rf_dur[5] = { "单次", "10", "30", "60", "一直" };
    static const char * const k_ptz_act[2] = { "停止", "开始" };

    switch(domain) {
    case RG_MENU_IMAGE_MODE:
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeitem1.png", false, "日夜切换",
                          ui_i18n_tr(k_day_night[st->day_night_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeitem2.png", false, "模式切换",
                          ui_i18n_tr(k_fusion[st->fusion_mode_idx % 3U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeitem3.png", false, "目标识别",
                          ui_i18n_tr(k_on_off[st->detect_sw_idx & 1U]), true);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_VISIBLE_PAR:
        snprintf(buf1, sizeof(buf1), "%d", st->vis_brightness);
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeiritem2.png", false, "亮度", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->vis_contrast);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeiritem3.png", false, "对比度", buf1, true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem4.png", false, "透雾开关",
                          ui_i18n_tr(k_on_off[st->vis_fog_sw_idx & 1U]), true);
        snprintf(buf1, sizeof(buf1), "%d", st->vis_fog_strength);
        setup_submenu_row(v, 3, IMAGES_PATH "imagemodeiritem4.png", false, "透雾强度", buf1, true);
        setup_submenu_row(v, 4, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_INFRARED_PAR:
        snprintf(buf1, sizeof(buf1), "%d", st->ir_brightness);
        setup_submenu_row(v, 0, IMAGES_PATH "imagemodeiritem2.png", false, "亮度", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->ir_contrast);
        setup_submenu_row(v, 1, IMAGES_PATH "imagemodeiritem3.png", false, "对比度", buf1, true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem5.png", false, "坏点清除", "", false);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_GNSS:
        setup_submenu_row(v, 0, IMAGES_PATH "modegpsitem2.png", false, "开关",
                          ui_i18n_tr(k_on_off[st->gnss_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "modegpsitem3.png", false, "定位系统",
                          k_gnss_sys[st->gnss_sys_idx & 3U], true);
        setup_submenu_row(v, 2, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_COMPASS:
        rg_state_format_declination(st->declination_total, buf1, sizeof(buf1), buf2, sizeof(buf2));
        setup_submenu_row(v, 0, IMAGES_PATH "modecompassitem1.png", false, "开关",
                          ui_i18n_tr(k_on_off[st->compass_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "modecompassitem2.png", false, "校正", "", false);
        setup_submenu_row(v, 2, IMAGES_PATH "modecompassitem3.png", false, "磁偏角补偿", buf1, true);
        setup_submenu_row(v, 3, IMAGES_PATH "modecompassitem3.png", true, "", buf2, true);
        setup_submenu_row(v, 4, IMAGES_PATH "modecompassitem4.png", false, "保存", "", false);
        setup_submenu_row(v, 5, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_SETTINGS:
        setup_submenu_row(v, 0, IMAGES_PATH "modesetitem1.png", false, "语言",
                          ui_i18n_tr(k_langs[st->lang_idx & 3U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "modesetitem2.png", false, "恢复出厂设置", "", false);
        setup_submenu_row(v, 2, IMAGES_PATH "modesetitem3.png", false, "格式化", "", false);
        setup_submenu_row(v, 3, IMAGES_PATH "modesetitem4.png", false, "日期时间设置", "", false);
        setup_submenu_row(v, 4, IMAGES_PATH "modesetitem5.png", false, "WIFI开关",
                          ui_i18n_tr(k_on_off[st->wifi_sw_idx & 1U]), true);
        setup_submenu_row(v, 5, IMAGES_PATH "modesetitem6.png", false, "WIFI信息显示", "", false);
        setup_submenu_row(v, 6, IMAGES_PATH "modesetitem7.png", false, "版本", "", false);
        setup_submenu_row(v, 7, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_PSEUDOCOLOR:
        setup_submenu_row(v, 0, IMAGES_PATH "modepseudoitem2.png", false, "类型",
                          ui_i18n_tr(k_pseudos[st->pseudo_idx & 7U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_RANGEFINDER: {
        const char * freq_t = (st->range_freq_idx == 0U) ? ui_i18n_tr(k_rf_freq[0]) : k_rf_freq[1];
        const char * dur_raw = k_rf_dur[st->range_dur_idx % 5U];
        const char * dur_t = (st->range_dur_idx == 0U || st->range_dur_idx == 4U)
                                 ? ui_i18n_tr(dur_raw)
                                 : dur_raw;
        setup_submenu_row(v, 0, IMAGES_PATH "Rangefinderitem1.png", false, "开关",
                          ui_i18n_tr(k_on_off[st->range_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "Rangefinderitem2.png", false, "测距频率", freq_t, true);
        setup_submenu_row(v, 2, IMAGES_PATH "Rangefinderitem3.png", false, "测距时长（分钟）", dur_t, true);
        setup_submenu_row(v, 3, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;
    }

    case RG_MENU_DISPLAY:
        snprintf(buf1, sizeof(buf1), "x%.*f", (int)st->zoom_precision, (double)st->zoom_value);
        setup_submenu_row(v, 0, IMAGES_PATH "displayitem1.png", false, "画中画",
                          ui_i18n_tr(k_on_off[st->pip_power_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "displayitem2.png", false, "扩展",
                          ui_i18n_tr(k_on_off[st->exp_power_idx & 1U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "imagemodeiritem1.png", false, "放大倍率", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->disp_brightness);
        setup_submenu_row(v, 3, IMAGES_PATH "imagemodeiritem2.png", false, "亮度", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->disp_contrast);
        setup_submenu_row(v, 4, IMAGES_PATH "imagemodeiritem3.png", false, "对比度", buf1, true);
        setup_submenu_row(v, 5, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    case RG_MENU_PANTILT:
        setup_submenu_row(v, 0, IMAGES_PATH "holderitem1.png", false, "上",
                          ui_i18n_tr(k_ptz_act[st->ptz_up_idx & 1U]), true);
        setup_submenu_row(v, 1, IMAGES_PATH "holderitem2.png", false, "下",
                          ui_i18n_tr(k_ptz_act[st->ptz_down_idx & 1U]), true);
        setup_submenu_row(v, 2, IMAGES_PATH "holderitem3.png", false, "左",
                          ui_i18n_tr(k_ptz_act[st->ptz_left_idx & 1U]), true);
        setup_submenu_row(v, 3, IMAGES_PATH "holderitem4.png", false, "右",
                          ui_i18n_tr(k_ptz_act[st->ptz_right_idx & 1U]), true);
        snprintf(buf1, sizeof(buf1), "%d", st->ptz_h_speed);
        setup_submenu_row(v, 4, IMAGES_PATH "holderitem5.png", false, "水平速度", buf1, true);
        snprintf(buf1, sizeof(buf1), "%d", st->ptz_v_speed);
        setup_submenu_row(v, 5, IMAGES_PATH "holderitem6.png", false, "垂直速度", buf1, true);
        setup_submenu_row(v, 6, IMAGES_PATH "menuitenback1.png", false, "返回", "", false);
        break;

    default:
        break;
    }
}

void rg_menu_view_populate_badpixel(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    char cnt_buf[32];
    char th_buf[32];
    snprintf(cnt_buf, sizeof(cnt_buf), "%u", (unsigned)st->bp_count);
    snprintf(th_buf, sizeof(th_buf), "%u", (unsigned)st->bp_threshold);

    rg_mc_row_configure(&v->badpixel_rows[0], NULL, false, ui_i18n_tr("坏点数量"), cnt_buf, false);
    rg_mc_row_configure(&v->badpixel_rows[1], NULL, false, ui_i18n_tr("阈值"), th_buf, true);
    rg_mc_row_configure(&v->badpixel_rows[2], NULL, false, ui_i18n_tr("清除"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[3], NULL, false, ui_i18n_tr("恢复"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[4], NULL, false, ui_i18n_tr("保存"), "", false);
    rg_mc_row_configure(&v->badpixel_rows[5], NULL, false, ui_i18n_tr("返回"), "", false);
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
    lv_obj_update_layout(v->window_box);
    lv_obj_align_to(v->window_box, v->submenu_box, LV_ALIGN_OUT_LEFT_MID, offset_x, RG_HINT_OFFSET_Y);
}

void rg_menu_view_hide_window(rg_menu_view_t * v)
{
    if(v == NULL || v->window_box == NULL) return;
    lv_obj_set_hidden(v->window_box, true);
}

void rg_menu_view_relocalize(rg_menu_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    if(st->top_current_slot < st->top_icon_count) {
        rg_menu_domain_t dom = st->top_domains[st->top_current_slot];
        lv_label_set_text(v->tooltip_label, ui_i18n_tr(rg_menu_domain_title_zh(dom)));
    }
    if(st->current_menu_state != RG_MENU_NONE) {
        rg_menu_view_populate_submenu(v, st, st->current_menu_state);
        if(st->submenu_item_state == RG_ITEM_SELECT_STATE &&
           st->submenu_index < RG_MAX_SUBMENU_ROWS) {
            rg_mc_row_set_selected(&v->submenu_rows[st->submenu_index], true);
        }
    }
    if(st->badpixel_open) {
        rg_menu_view_populate_badpixel(v, st);
        if(st->badpixel_item_state == RG_ITEM_SELECT_STATE &&
           st->badpixel_index < RG_BADPIXEL_ROWS) {
            rg_mc_row_set_selected(&v->badpixel_rows[st->badpixel_index], true);
        }
    }
    lv_label_set_text(v->window_ok, ui_i18n_tr("确定"));
    lv_label_set_text(v->window_cancel, ui_i18n_tr("取消"));
    lv_label_set_text(v->date_ok, ui_i18n_tr("确定"));
    lv_label_set_text(v->date_cancel, ui_i18n_tr("取消"));
    lv_label_set_text(v->dialog_text, ui_i18n_tr("确定关机？"));
    lv_label_set_text(v->dialog_ok, ui_i18n_tr("确定"));
    lv_label_set_text(v->dialog_cancel, ui_i18n_tr("取消"));
}
