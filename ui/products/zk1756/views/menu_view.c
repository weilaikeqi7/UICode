/*
 * menu_view.c —— ZK1756 四级层叠菜单的 LVGL 构建与布局实现。
 *
 * 呈现内容：L1 主菜单（22 行 / 3 分页窗口，每页 8 行）、L2 各子菜单、L3 距离操作/
 *           坏点面板、L4 分划板校准，全部一次性预建、默认隐藏。
 * 交互关系：features/menu_nav.c 负责显隐与焦点导航，各 feature 控制器改写行内容；
 *           ipc/zk_ipc_bridge.c 在 IPC 通知到达时刷新 LRF/伪彩等动态行。
 * 生命周期：zk_views_init 调用本文件 init 构建；对象挂 main_screen，随主屏销毁；
 *           语言切换走 relocalize，只重译文案不重建对象。
 *
 * 布局机制：各层初始 X 只是占位，zk_menu_layout_apply() 在每次显隐变化后
 *           按"当前可见层"从左到右重新排开，并把弹框顶到最右层之后。
 */
#include "ui/products/zk1756/views/menu_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

/* 9 种伪彩模式语义 key，顺序与协议模式号一致（末尾为彩虹） */
static const char * const k_pseudo_keys[ZK_PSEUDO_COLOR_MAX] = {
    "pseudoColor1", "pseudoColor2", "pseudoColor3", "pseudoColor4",
    "pseudoColor5", "pseudoColor6", "highlight",    "pseudoColor8",
    "pseudoColor9",
};

const char * zk_pseudo_color_key(uint8_t mode)
{
    return (mode < ZK_PSEUDO_COLOR_MAX) ? k_pseudo_keys[mode] : k_pseudo_keys[0];
}

/* 层标题挂 main_screen 而非层容器内：容器高度 CONTENT 随行数变化，
 * 标题独立定位才能稳定悬在行区上方；CLIP 模式防长译文撑宽布局 */
static lv_obj_t * create_menu_title(lv_obj_t * main_screen, int32_t x, int32_t y)
{
    lv_obj_t * lbl = lv_label_create(main_screen);
    lv_obj_set_size(lbl, ZK_MENU_TITLE_W, LV_SIZE_CONTENT);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_align(lbl, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(lbl, x, y);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_opa(lbl, 255, 0);
    lv_obj_set_style_text_font(lbl, zk_fonts()->italic_24, 0);
    lv_label_set_text(lbl, "");
    lv_obj_set_hidden(lbl, true);
    return lbl;
}

/* 带标题层的三件套：外容器 + 独立标题 + 行底板；
 * 行底板下移 ROWS_Y 为标题留位，整层默认隐藏 */
static void create_titled_layer(lv_obj_t * main_screen,
                                int32_t x,
                                int32_t width,
                                int32_t rows_width,
                                lv_obj_t ** out_container,
                                lv_obj_t ** out_title,
                                lv_obj_t ** out_rows_box)
{
    lv_obj_t * cont = zk_panel_create(main_screen);
    lv_obj_set_size(cont, width, LV_SIZE_CONTENT);
    lv_obj_set_align(cont, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(cont, x, ZK_MENU_TOP_Y);
    lv_obj_set_hidden(cont, true);

    lv_obj_t * title = create_menu_title(main_screen, x, ZK_MENU_TOP_Y + ZK_MENU_TITLE_DY);

    lv_obj_t * rows = zk_menu_box_create(cont, rows_width);
    lv_obj_set_align(rows, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(rows, 0, ZK_MENU_ROWS_Y);

    *out_container = cont;
    *out_title = title;
    *out_rows_box = rows;
}

/* 用 image_recolor 给白色 PNG 图标染色，复用同一素材得到灰色/暗色变体 */
static void recolor_icon(lv_obj_t * icon, uint32_t hex_color, uint8_t opa)
{
    if(icon == NULL) return;
    lv_obj_set_style_image_recolor(icon, lv_color_hex(hex_color), 0);
    lv_obj_set_style_image_recolor_opa(icon, opa, 0);
}

/* title_key==src_buf 时跳过拷贝：relocalize 直接传自身缓冲重译，
 * 避免 snprintf 源/目标重叠的未定义行为 */
void zk_menu_view_set_title(lv_obj_t * title_lbl, char * src_buf, size_t buf_sz, const char * title_key)
{
    if(title_lbl == NULL || title_key == NULL) return;
    if(src_buf != NULL && buf_sz > 0U && src_buf != title_key) {
        snprintf(src_buf, buf_sz, "%s", title_key);
    }
    lv_label_set_text(title_lbl, ui_i18n_text(title_key));
}

void zk_menu_view_set_top_item(zk_menu_view_t * v, zk_top_row_id_t id, const char * value_key)
{
    if(v == NULL || value_key == NULL) return;
    if(id == ZK_TOP_LRF) {
        if(v->lrf_item_src != value_key) {
            snprintf(v->lrf_item_src, sizeof(v->lrf_item_src), "%s", value_key);
        }
        lv_label_set_text(v->row_lrf.label, ui_i18n_text(v->lrf_item_src));
    } else if(id == ZK_TOP_IMAGE_MODE) {
        if(v->image_mode_item_src != value_key) {
            snprintf(v->image_mode_item_src, sizeof(v->image_mode_item_src), "%s", value_key);
        }
        lv_label_set_text(v->row_image_mode.label, ui_i18n_text(v->image_mode_item_src));
    } else if(id == ZK_TOP_IMAGE_SCENE) {
        if(v->image_scene_item_src != value_key) {
            snprintf(v->image_scene_item_src, sizeof(v->image_scene_item_src), "%s", value_key);
        }
        lv_label_set_text(v->row_image_scene.label, ui_i18n_text(v->image_scene_item_src));
    }
}

void zk_menu_view_set_pseudo_color_count(zk_menu_view_t * v, uint8_t count)
{
    if(v == NULL) return;
    if(count < 1U) count = 1U;
    if(count > ZK_PSEUDO_COLOR_MAX) count = ZK_PSEUDO_COLOR_MAX;
    for(uint32_t i = 0; i < ZK_PSEUDO_COLOR_MAX; i++) {
        if(v->image_mode_rows[i].root != NULL) {
            lv_obj_set_hidden(v->image_mode_rows[i].root, i >= (uint32_t)count);
        }
    }
}

void zk_menu_view_refresh_standby_minutes(const zk_menu_view_t * v, int minutes)
{
    if(v == NULL || v->standby_time.label == NULL) return;
    char buf[32];
    ui_i18n_format_count(buf, sizeof(buf), "standbyMinutesFormat", minutes, "%d minutes");
    lv_label_set_text(v->standby_time.label, buf);
}

void zk_menu_view_set_datetime(zk_menu_view_t * v, const ui_datetime_t * dt)
{
    if(v == NULL || dt == NULL) return;
    if(v->settings_date.label != NULL) {
        lv_label_set_text_fmt(v->settings_date.label, "%02d/%02d/%02d",
                              dt->year % 100, dt->month, dt->day);
    }
    if(v->settings_time.label != NULL) {
        lv_label_set_text_fmt(v->settings_time.label, "%02d:%02d", dt->hour, dt->minute);
    }
}

bool zk_menu_view_is_top_open(const zk_menu_view_t * v)
{
    if(v == NULL) return false;
    for(int i = 0; i < 3; i++) {
        if(v->l1_windows[i] != NULL && !lv_obj_is_hidden(v->l1_windows[i])) {
            return true;
        }
    }
    return false;
}

/* 一次性预建全部 4 级层与行控件（含 20 个距离槽），初始全部隐藏；
 * 运行期控制器只做显隐/焦点/文本切换，菜单导航零 malloc。
 * 各层初始 X（210/400/590）仅为占位，实际位置由 zk_menu_layout_apply 重排 */
void zk_menu_view_init(zk_menu_view_t * v, lv_obj_t * main_screen, const zk_state_t * st)
{
    if(v == NULL || main_screen == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    v->main_screen = main_screen;

    /* ---- 1. 一级主菜单 (L1: 3 窗口 / 22 行，每页 8 行) ---- */
    v->l1_container = zk_panel_create(main_screen);
    lv_obj_set_size(v->l1_container, ZK_MENU_L1_W, ZK_MENU_L1_H);
    lv_obj_set_align(v->l1_container, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->l1_container, ZK_MENU_L1_X, ZK_MENU_TOP_Y);
    /* 允许子对象溢出容器：焦点高亮/滚动行不被 L1 固定高度裁剪 */
    lv_obj_set_overflow_visible(v->l1_container, true);

    v->l1_title = create_menu_title(main_screen, ZK_MENU_L1_X, ZK_MENU_TOP_Y + ZK_MENU_TITLE_DY);
    zk_menu_view_set_title(v->l1_title, v->l1_title_src, sizeof(v->l1_title_src), "rangefinder");
    lv_obj_set_hidden(v->l1_title, true);

    v->l1_rows_box = zk_panel_create(v->l1_container);
    lv_obj_set_size(v->l1_rows_box, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_align(v->l1_rows_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->l1_rows_box, 0, ZK_MENU_ROWS_Y);
    lv_obj_set_flex_flow(v->l1_rows_box, LV_FLEX_FLOW_COLUMN);

    for(int w = 0; w < 3; w++) {
        v->l1_windows[w] = zk_menu_box_create(v->l1_rows_box, ZK_MENU_L1_W);
        lv_obj_set_width(v->l1_windows[w], lv_pct(100));
        lv_obj_set_hidden(v->l1_windows[w], true);
    }

    /* Window 0 (Page 1: 0..7) */
    v->row_lrf = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "LRF.png",
                                     IMAGES_PATH "Enter2.png", ui_i18n_text("off"));
    zk_menu_view_set_top_item(v, ZK_TOP_LRF, "off");

    v->row_image_mode = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "ImageMode.png",
                                            IMAGES_PATH "Enter2.png",
                                            ui_i18n_text(zk_pseudo_color_key(st->pseudo_color)));
    zk_menu_view_set_top_item(v, ZK_TOP_IMAGE_MODE, zk_pseudo_color_key(st->pseudo_color));

    const char * scene_key = st->ir_scenario ? "sceneSharp" : "sceneSoft";
    v->row_image_scene = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "ImageMode.png",
                                             IMAGES_PATH "Dots.png", ui_i18n_text(scene_key));
    zk_menu_view_set_top_item(v, ZK_TOP_IMAGE_SCENE, scene_key);

    char num_buf[16];
    snprintf(num_buf, sizeof(num_buf), "%d", st->brightness);
    v->row_brightness = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "Brightness.png",
                                            IMAGES_PATH "Dots.png", num_buf);
    snprintf(num_buf, sizeof(num_buf), "%d", st->contrast);
    v->row_contrast = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "Contrast.png",
                                          IMAGES_PATH "Dots.png", num_buf);
    snprintf(num_buf, sizeof(num_buf), "%d", st->sharpness);
    v->row_sharpness = zk_row_label_create(v->l1_windows[0], IMAGES_PATH "Sharpness.png",
                                           IMAGES_PATH "Dots.png", num_buf);
    v->row_extend = zk_row_switch_create(v->l1_windows[0], IMAGES_PATH "Extend.png");
    v->row_pip = zk_row_switch_create(v->l1_windows[0], IMAGES_PATH "PIP.png");

    /* Window 1 (Page 2: 8..15) */
    v->row_wifi = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Wi-Fi.png");
    v->row_bluetooth = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Bluetooth.png");
    /* 蓝牙图标单独压到 60% 不透明度弱化显示（其余图标均全亮） */
    lv_obj_set_style_opa(v->row_bluetooth.icon, LV_OPA_60, LV_PART_MAIN);
    v->row_tilt = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Tilt.png");
    zk_row_switch_set_checked(&v->row_tilt, st->tilt_on);
    v->row_compass = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Compass.png");
    zk_row_switch_set_checked(&v->row_compass, st->compass_on);
    v->row_reticle = zk_row_enter_create(v->l1_windows[1], IMAGES_PATH "Reticle.png");
    v->row_ballistic = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Ballistic.png");
    v->row_mic = zk_row_switch_create(v->l1_windows[1], IMAGES_PATH "Microphone.png");

    /* Window 2 (Page 3: 16..21) */
    v->row_rav = zk_row_switch_create(v->l1_windows[2], IMAGES_PATH "RAVRecording.png");
    v->row_standby = zk_row_enter_create(v->l1_windows[2], IMAGES_PATH "StandbyTimer.png");
    v->row_compass_calib = zk_row_enter_create(v->l1_windows[2], IMAGES_PATH "CompassCalibration.png");
    v->row_dead_pixel = zk_row_enter_create(v->l1_windows[2], IMAGES_PATH "DeadPixelRepair.png");
    v->row_status_bar = zk_row_switch_create(v->l1_windows[2], IMAGES_PATH "StatusBar.png");
    zk_row_switch_set_checked(&v->row_status_bar, st->status_bar_on);
    v->row_playback = zk_row_enter_create(v->l1_windows[2], IMAGES_PATH "PlayBack.png");
    v->row_setting = zk_row_enter_create(v->l1_windows[2], IMAGES_PATH "Setting.png");

    v->top_roots[ZK_TOP_LRF]           = v->row_lrf.root;
    v->top_roots[ZK_TOP_IMAGE_MODE]    = v->row_image_mode.root;
    v->top_roots[ZK_TOP_IMAGE_SCENE]   = v->row_image_scene.root;
    v->top_roots[ZK_TOP_BRIGHTNESS]    = v->row_brightness.root;
    v->top_roots[ZK_TOP_CONTRAST]      = v->row_contrast.root;
    v->top_roots[ZK_TOP_SHARPNESS]     = v->row_sharpness.root;
    v->top_roots[ZK_TOP_EXTEND]        = v->row_extend.root;
    v->top_roots[ZK_TOP_PIP]           = v->row_pip.root;
    v->top_roots[ZK_TOP_WIFI]          = v->row_wifi.root;
    v->top_roots[ZK_TOP_BLUETOOTH]     = v->row_bluetooth.root;
    v->top_roots[ZK_TOP_TILT]          = v->row_tilt.root;
    v->top_roots[ZK_TOP_COMPASS]       = v->row_compass.root;
    v->top_roots[ZK_TOP_RETICLE]       = v->row_reticle.root;
    v->top_roots[ZK_TOP_BALLISTIC]     = v->row_ballistic.root;
    v->top_roots[ZK_TOP_MIC]           = v->row_mic.root;
    v->top_roots[ZK_TOP_RAV]           = v->row_rav.root;
    v->top_roots[ZK_TOP_STANDBY]       = v->row_standby.root;
    v->top_roots[ZK_TOP_COMPASS_CALIB] = v->row_compass_calib.root;
    v->top_roots[ZK_TOP_DEAD_PIXEL]    = v->row_dead_pixel.root;
    v->top_roots[ZK_TOP_STATUS_BAR]    = v->row_status_bar.root;
    v->top_roots[ZK_TOP_PLAYBACK]      = v->row_playback.root;
    v->top_roots[ZK_TOP_SETTING]       = v->row_setting.root;

    /* ---- 2. 二级 LRF (L2) ---- */
    create_titled_layer(main_screen, 210, ZK_MENU_L2_LRF_W, ZK_MENU_L2_LRF_W,
                        &v->lrf_container, &v->lrf_title, &v->lrf_rows_box);
    zk_menu_view_set_title(v->lrf_title, v->lrf_title_src, sizeof(v->lrf_title_src), "switch");

    v->lrf_switch = zk_row_switch_create(v->lrf_rows_box, IMAGES_PATH "menu1-1.png");
    v->lrf_single = zk_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-2.png",
                                        IMAGES_PATH "Dots.png", "");
    recolor_icon(v->lrf_single.icon, ZK_COLOR_ICON_GRAY, 255);
    v->lrf_continuous = zk_row_switch_create(v->lrf_rows_box, IMAGES_PATH "menu1-3.png");
    recolor_icon(v->lrf_continuous.icon, ZK_COLOR_ICON_GRAY, 255);
    v->lrf_unit = zk_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-4.png",
                                      IMAGES_PATH "Dots.png",
                                      st->distance_unit == 0U ? "M" : "Y");
    v->lrf_return = zk_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-5.png", NULL, "");

    /* ---- 3. 二级 图像模式 (L2) ---- */
    v->image_mode_box = zk_menu_box_create(main_screen, ZK_MENU_L2_STD_W);
    lv_obj_set_align(v->image_mode_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->image_mode_box, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->image_mode_box, true);
    for(uint32_t i = 0; i < ZK_PSEUDO_COLOR_MAX; i++) {
        v->image_mode_rows[i] = zk_row_item_create(v->image_mode_box,
                                                   ui_i18n_text(k_pseudo_keys[i]));
    }
    v->image_mode_rows[ZK_PSEUDO_COLOR_MAX] = zk_row_item_create(v->image_mode_box, ui_i18n_text("exit"));
    zk_menu_view_set_pseudo_color_count(v, st->pseudo_color_count);

    /* ---- 4. 二级 待机定时 (L2) ---- */
    v->standby_box = zk_menu_box_create(main_screen, ZK_MENU_L2_STD_W);
    lv_obj_set_align(v->standby_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->standby_box, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->standby_box, true);
    v->standby_switch = zk_row_switch_create(v->standby_box, IMAGES_PATH "StandbyTimer.png");
    zk_row_switch_set_checked(&v->standby_switch, st->standby_on);
    v->standby_time = zk_row_item1_create(v->standby_box, "5 minutes", true);
    zk_menu_view_refresh_standby_minutes(v, st->standby_min);
    v->standby_return = zk_row_item_create(v->standby_box, ui_i18n_text("exit"));

    /* ---- 5. 二级 罗盘校准 (L2) ---- */
    v->compass_calib_box = zk_menu_box_create(main_screen, ZK_MENU_L2_STD_W);
    lv_obj_set_align(v->compass_calib_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->compass_calib_box, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->compass_calib_box, true);
    v->compass_start = zk_row_item_create(v->compass_calib_box, ui_i18n_text("calibration"));
    v->compass_declination = zk_row_item_create(v->compass_calib_box, ui_i18n_text("magneticDeclination"));
    v->compass_return = zk_row_item_create(v->compass_calib_box, ui_i18n_text("exit"));

    /* ---- 6. 二级 设置 (L2) ---- */
    create_titled_layer(main_screen, 210, ZK_MENU_L2_SETTINGS_W, ZK_MENU_L2_SETTINGS_W,
                        &v->settings_container, &v->settings_title, &v->settings_rows_box);
    zk_menu_view_set_title(v->settings_title, v->settings_title_src, sizeof(v->settings_title_src), "dateTime");

    v->settings_date = zk_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem1.png",
                                           IMAGES_PATH "Dots.png", "");
    recolor_icon(v->settings_date.icon, ZK_COLOR_ICON_GRAY, 255);
    v->settings_time = zk_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem2.png",
                                           IMAGES_PATH "Dots.png", "");
    zk_menu_view_set_datetime(v, &st->now);
    v->settings_language = zk_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem3.png",
                                               IMAGES_PATH "Dots.png",
                                               ui_i18n_pack_lang_name(ui_i18n_current_index()));
    /* ZK1756 设置页暂不开放语言切换行（隐藏后 flex 自动折叠，保留句柄供 IPC 同步） */
    lv_obj_set_hidden(v->settings_language.root, true);
    v->settings_factory_reset = zk_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem4.png");
    v->settings_format_sd = zk_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem6.png");
    v->settings_system_info = zk_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem5.png");

    /* ---- 7. 二级 分划板 (L2: 8 固定行 + 20 距离行槽) ---- */
    create_titled_layer(main_screen, 210, ZK_MENU_L2_RETICLE_W, ZK_MENU_L2_RETICLE_W,
                        &v->reticle_container, &v->reticle_title, &v->reticle_rows_box);
    zk_menu_view_set_title(v->reticle_title, v->reticle_title_src, sizeof(v->reticle_title_src), "display");

    v->reticle_visible = zk_row_switch_create(v->reticle_rows_box, IMAGES_PATH "displayswitch.png");
    recolor_icon(v->reticle_visible.icon, ZK_COLOR_ICON_GRAY, 255);
    v->reticle_rotate = zk_row_switch_create(v->reticle_rows_box, IMAGES_PATH "rotationswitch.png");
    recolor_icon(v->reticle_rotate.icon, ZK_COLOR_ICON_GRAY, 255);
    v->reticle_profile = zk_row_label_create(v->reticle_rows_box, IMAGES_PATH "guntype.png",
                                             IMAGES_PATH "Dots.png", "G1");
    v->reticle_style = zk_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlestyle.png",
                                           IMAGES_PATH "Dots.png", "S1");
    v->reticle_color = zk_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlecolor.png",
                                           IMAGES_PATH "Dots.png", "C1");
    v->reticle_reset = zk_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlereset.png",
                                           IMAGES_PATH "Dots.png", "");
    v->reticle_add_dist = zk_row_enter_create(v->reticle_rows_box, IMAGES_PATH "adddistance.png");
    v->reticle_save = zk_row_label_create(v->reticle_rows_box, IMAGES_PATH "save.png",
                                          IMAGES_PATH "Dots.png", "");
    /* 保存图标染黑 40/255（≈16% recolor），与其他浅灰图标形成深浅区分 */
    recolor_icon(v->reticle_save.icon, 0x000000U, 40U);

    for(uint32_t i = 0; i < ZK_RETICLE_MAX_DIST_ITEMS; i++) {
        v->reticle_dist_rows[i] = zk_dist_row_create(v->reticle_rows_box, "100");
        /* 距离行超出可视区时，焦点移动自动滚动容器跟随（scroll_on_focus） */
        lv_obj_set_scroll_on_focus(v->reticle_dist_rows[i].root, true);
        lv_obj_set_hidden(v->reticle_dist_rows[i].root, true);
    }

    /* ---- 8. 二级 坏点修复入口 (L2) ---- */
    v->bad_pixel_menu_box = zk_menu_box_create(main_screen, ZK_MENU_L2_BADPIXEL_W);
    lv_obj_set_align(v->bad_pixel_menu_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->bad_pixel_menu_box, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->bad_pixel_menu_box, true);
    v->bad_pixel_repair_row = zk_row_item_create(v->bad_pixel_menu_box, ui_i18n_text("badPixelRepair"));
    v->hot_pixel_repair_row = zk_row_item_create(v->bad_pixel_menu_box, ui_i18n_text("hotPixelRepair"));
    v->bad_pixel_menu_return = zk_row_item_create(v->bad_pixel_menu_box, ui_i18n_text("exit"));

    /* ---- 9. 三级 分划板距离操作 (L3) ---- */
    create_titled_layer(main_screen, 400, ZK_MENU_L3_DIST_W, ZK_MENU_L3_DIST_ROWS_W,
                        &v->distance_container, &v->distance_title, &v->distance_rows_box);
    zk_menu_view_set_title(v->distance_title, v->distance_title_src,
                           sizeof(v->distance_title_src), "calibrationSetting");

    v->dist_calibration = zk_row_enter_create(v->distance_rows_box, IMAGES_PATH "CalibrationSetting.png");
    v->dist_set_primary = zk_row_label_create(v->distance_rows_box, IMAGES_PATH "SetPrimacyDistance.png",
                                              IMAGES_PATH "Dots.png", "");
    v->dist_modify = zk_row_enter_create(v->distance_rows_box, IMAGES_PATH "ModifyDistance.png");
    v->dist_delete = zk_row_label_create(v->distance_rows_box, IMAGES_PATH "DeleteDistance.png",
                                         IMAGES_PATH "Dots.png", "");

    /* ---- 10. 三级 坏点修复面板 (L3) ---- */
    v->bad_pixel_panel = zk_menu_box_create(main_screen, LV_SIZE_CONTENT);
    lv_obj_set_align(v->bad_pixel_panel, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->bad_pixel_panel, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->bad_pixel_panel, true);

    snprintf(num_buf, sizeof(num_buf), "%u", (unsigned)st->bad_pixel_threshold);
    v->bp_count = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("number"), "", false);
    v->bp_threshold = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("threshold"), num_buf, true);
    v->bp_clear = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("clear"), "", false);
    v->bp_restore = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("restore"), "", false);
    v->bp_save = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("save"), "", false);
    v->bp_return = zk_mc_row_create(v->bad_pixel_panel, ui_i18n_text("exit"), "", false);

    /* ---- 11. 三级 热像素修复面板 (L3) ---- */
    v->hot_pixel_panel = zk_menu_box_create(main_screen, LV_SIZE_CONTENT);
    lv_obj_set_align(v->hot_pixel_panel, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->hot_pixel_panel, 210, ZK_MENU_SUB_Y);
    lv_obj_set_hidden(v->hot_pixel_panel, true);

    snprintf(num_buf, sizeof(num_buf), "%u", (unsigned)st->hot_pixel_correction);
    v->hp_correction = zk_mc_row_create(v->hot_pixel_panel, ui_i18n_text("correction"), num_buf, false);
    v->hp_clear = zk_mc_row_create(v->hot_pixel_panel, ui_i18n_text("clear"), "", false);
    v->hp_restore = zk_mc_row_create(v->hot_pixel_panel, ui_i18n_text("restore"), "", false);
    v->hp_save = zk_mc_row_create(v->hot_pixel_panel, ui_i18n_text("save"), "", false);
    v->hp_return = zk_mc_row_create(v->hot_pixel_panel, ui_i18n_text("exit"), "", false);

    /* ---- 12. 四级 分划板校准 (L4) ---- */
    create_titled_layer(main_screen, 590, ZK_MENU_L4_CALIB_W, ZK_MENU_L4_CALIB_W,
                        &v->calibration_container, &v->calibration_title, &v->calibration_rows_box);
    zk_menu_view_set_title(v->calibration_title, v->calibration_title_src,
                           sizeof(v->calibration_title_src), "zeroModifyXTitle");

    v->cal_zero_x = zk_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow1.png",
                                        IMAGES_PATH "Dots.png", "0");
    v->cal_zero_y = zk_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow2.png",
                                        IMAGES_PATH "Dots.png", "0");
    v->cal_zero_clear = zk_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow3.png",
                                            IMAGES_PATH "Dots.png", "");
    v->cal_digital_zoom = zk_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow4.png",
                                              IMAGES_PATH "Dots.png", "1");
    v->cal_freeze = zk_row_switch_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow5.png");
}

/* 语言切换全量重译：标题用各 *_src 保存的语义 key（自拷贝被 set_title 跳过），
 * 开关只刷 ON/OFF 文案不改 CHECKED 位，动态行按 state 当前值重写 */
void zk_menu_view_relocalize(zk_menu_view_t * v, const zk_state_t * st)
{
    if(v == NULL || st == NULL) return;

    /* 1. 6 个菜单标题 */
    zk_menu_view_set_title(v->l1_title, v->l1_title_src, sizeof(v->l1_title_src), v->l1_title_src);
    zk_menu_view_set_title(v->lrf_title, v->lrf_title_src, sizeof(v->lrf_title_src), v->lrf_title_src);
    zk_menu_view_set_title(v->settings_title, v->settings_title_src,
                           sizeof(v->settings_title_src), v->settings_title_src);
    zk_menu_view_set_title(v->reticle_title, v->reticle_title_src,
                           sizeof(v->reticle_title_src), v->reticle_title_src);
    zk_menu_view_set_title(v->distance_title, v->distance_title_src,
                           sizeof(v->distance_title_src), v->distance_title_src);
    zk_menu_view_set_title(v->calibration_title, v->calibration_title_src,
                           sizeof(v->calibration_title_src), v->calibration_title_src);

    /* 2. 顶层动态行与全部开关 ON/OFF */
    zk_menu_view_set_top_item(v, ZK_TOP_LRF, v->lrf_item_src);
    zk_menu_view_set_top_item(v, ZK_TOP_IMAGE_MODE, v->image_mode_item_src);
    zk_menu_view_set_top_item(v, ZK_TOP_IMAGE_SCENE, v->image_scene_item_src);

    const zk_row_switch_t * switches[] = {
        &v->row_extend,      &v->row_pip,         &v->row_wifi,     &v->row_bluetooth,
        &v->row_tilt,        &v->row_compass,     &v->row_ballistic, &v->row_mic,
        &v->row_rav,         &v->row_status_bar,  &v->lrf_switch,   &v->lrf_continuous,
        &v->standby_switch,  &v->reticle_visible, &v->reticle_rotate, &v->cal_freeze,
    };
    for(size_t i = 0; i < sizeof(switches) / sizeof(switches[0]); i++) {
        zk_row_switch_refresh_text(switches[i]);
    }

    /* 3. 子菜单项 */
    for(uint32_t i = 0; i < ZK_PSEUDO_COLOR_MAX; i++) {
        lv_label_set_text(v->image_mode_rows[i].label, ui_i18n_text(k_pseudo_keys[i]));
    }
    lv_label_set_text(v->image_mode_rows[ZK_PSEUDO_COLOR_MAX].label, ui_i18n_text("exit"));
    zk_menu_view_set_pseudo_color_count(v, st->pseudo_color_count);

    zk_menu_view_refresh_standby_minutes(v, st->standby_min);
    lv_label_set_text(v->standby_return.label, ui_i18n_text("exit"));

    lv_label_set_text(v->compass_start.label, ui_i18n_text("calibration"));
    lv_label_set_text(v->compass_declination.label, ui_i18n_text("magneticDeclination"));
    lv_label_set_text(v->compass_return.label, ui_i18n_text("exit"));

    lv_label_set_text(v->lrf_unit.label, st->distance_unit == 0U ? "M" : "Y");
    lv_label_set_text(v->settings_language.label,
                      ui_i18n_pack_lang_name(ui_i18n_current_index()));

    lv_label_set_text(v->bad_pixel_repair_row.label, ui_i18n_text("badPixelRepair"));
    lv_label_set_text(v->hot_pixel_repair_row.label, ui_i18n_text("hotPixelRepair"));
    lv_label_set_text(v->bad_pixel_menu_return.label, ui_i18n_text("exit"));

    lv_label_set_text(v->bp_count.name_label, ui_i18n_text("number"));
    lv_label_set_text(v->bp_threshold.name_label, ui_i18n_text("threshold"));
    lv_label_set_text(v->bp_clear.name_label, ui_i18n_text("clear"));
    lv_label_set_text(v->bp_restore.name_label, ui_i18n_text("restore"));
    lv_label_set_text(v->bp_save.name_label, ui_i18n_text("save"));
    lv_label_set_text(v->bp_return.name_label, ui_i18n_text("exit"));

    lv_label_set_text(v->hp_correction.name_label, ui_i18n_text("correction"));
    lv_label_set_text(v->hp_clear.name_label, ui_i18n_text("clear"));
    lv_label_set_text(v->hp_restore.name_label, ui_i18n_text("restore"));
    lv_label_set_text(v->hp_save.name_label, ui_i18n_text("save"));
    lv_label_set_text(v->hp_return.name_label, ui_i18n_text("exit"));
}

static lv_obj_t * find_first_visible(lv_obj_t * const * objs, size_t count)
{
    for(size_t i = 0; i < count; i++) {
        if(objs[i] != NULL && !lv_obj_is_hidden(objs[i])) {
            return objs[i];
        }
    }
    return NULL;
}

/* 容器 → 标题映射：仅"带标题层"有独立标题，无标题面板返回 NULL */
static lv_obj_t * title_for_container(const zk_menu_view_t * v, lv_obj_t * container)
{
    if(container == v->l1_container) return v->l1_title;
    if(container == v->lrf_container) return v->lrf_title;
    if(container == v->settings_container) return v->settings_title;
    if(container == v->reticle_container) return v->reticle_title;
    if(container == v->distance_container) return v->distance_title;
    if(container == v->calibration_container) return v->calibration_title;
    return NULL;
}

/* 摆放一个菜单层：同层各候选互斥（至多一个可见），取第一个可见者
 * 排到游标右侧 GAP 处；先 update_layout 强制结算 CONTENT 尺寸，
 * 再取实际右边界推进游标，供下一层/弹框接续 */
static void position_layer(const zk_menu_view_t * v,
                           lv_obj_t * const * candidates,
                           size_t count,
                           int32_t * cursor_right)
{
    lv_obj_t * vis = find_first_visible(candidates, count);
    if(vis == NULL) return;

    int32_t x = *cursor_right + ZK_MENU_LAYER_GAP;
    lv_obj_set_x(vis, x);
    lv_obj_update_layout(vis);
    *cursor_right = lv_obj_get_x(vis) + lv_obj_get_width(vis);

    lv_obj_t * title = title_for_container(v, vis);
    if(title != NULL) {
        lv_obj_set_pos(title, x, lv_obj_get_y(vis) + ZK_MENU_TITLE_DY);
    }
}

/* 标题显隐跟随所属容器；L1 标题特殊：只看 3 个分页窗口是否有可见者 */
static void sync_all_titles(const zk_menu_view_t * v)
{
    bool top_open = zk_menu_view_is_top_open(v);
    lv_obj_set_hidden(v->l1_title, !top_open);
    lv_obj_set_hidden(v->lrf_title, lv_obj_is_hidden(v->lrf_container));
    lv_obj_set_hidden(v->settings_title, lv_obj_is_hidden(v->settings_container));
    lv_obj_set_hidden(v->reticle_title, lv_obj_is_hidden(v->reticle_container));
    lv_obj_set_hidden(v->distance_title, lv_obj_is_hidden(v->distance_container));
    lv_obj_set_hidden(v->calibration_title, lv_obj_is_hidden(v->calibration_container));
}

/* 层叠布局总入口（每次层显隐变化后由控制器调用）：
 * 1) L1 固定左侧；菜单打开时隐藏左侧 Roll 刻度避免与 L1 重叠（Pitch 在右侧不受影响）；
 * 2) 以 L1 右缘为游标，L2 → L3 → L4 依次把"当前可见层"向右排开；
 * 3) 可见弹框统一顶到最右层之后，形成 菜单→弹框 的连续级联；
 * 4) 同步各层标题显隐与位置 */
void zk_menu_layout_apply(zk_menu_view_t * v,
                          zk_dialogs_view_t * dlgs,
                          zk_attitude_view_t * att,
                          const zk_state_t * st)
{
    if(v == NULL || v->main_screen == NULL) return;

    lv_obj_set_width(v->l1_container, ZK_MENU_L1_W);
    lv_obj_set_x(v->l1_container, ZK_MENU_L1_X);
    lv_obj_set_pos(v->l1_title, ZK_MENU_L1_X, ZK_MENU_TOP_Y + ZK_MENU_TITLE_DY);

    bool top_open = zk_menu_view_is_top_open(v);
    if(att != NULL && st != NULL) {
        if(top_open) {
            zk_attitude_set_roll_visible(att, false);
        } else if(st->tilt_on) {
            zk_attitude_set_roll_visible(att, true);
        }
    }

    lv_obj_update_layout(v->main_screen);
    int32_t cursor_right = ZK_MENU_L1_X + ZK_MENU_L1_W;

    lv_obj_t * const layer2[] = {
        v->lrf_container,
        v->image_mode_box,
        v->standby_box,
        v->compass_calib_box,
        v->settings_container,
        v->reticle_container,
        v->bad_pixel_menu_box,
    };
    position_layer(v, layer2, sizeof(layer2) / sizeof(layer2[0]), &cursor_right);

    lv_obj_t * const layer3[] = {
        v->distance_container,
        v->bad_pixel_panel,
        v->hot_pixel_panel,
    };
    position_layer(v, layer3, sizeof(layer3) / sizeof(layer3[0]), &cursor_right);

    lv_obj_t * const layer4[] = {
        v->calibration_container,
    };
    position_layer(v, layer4, sizeof(layer4) / sizeof(layer4[0]), &cursor_right);

    if(dlgs != NULL) {
        /* 仅包含需跟随最右菜单层的弹框；不含 declination（固定 X=ZK_DLG_DECL_X）、
         * zero_action（屏幕居中）与 power_off（lv_layer_top() 居中模态弹窗） */
        lv_obj_t * const follow_dialogs[] = {
            dlgs->date_editor.root,
            dlgs->time_editor.root,
            dlgs->distance_editor.root,
            dlgs->save_reticle.root,
            dlgs->save_changes.root,
            dlgs->info.root,
            dlgs->factory_reset.root,
            dlgs->format_sd.root,
            dlgs->compass_calib.root,
        };
        /* 弹框只改 X 跟随最右层，Y 保持各自锚点；同屏至多一个弹框可见 */
        int32_t dlg_x = cursor_right + ZK_MENU_LAYER_GAP;
        for(size_t i = 0; i < sizeof(follow_dialogs) / sizeof(follow_dialogs[0]); i++) {
            if(follow_dialogs[i] != NULL && !lv_obj_is_hidden(follow_dialogs[i])) {
                lv_obj_set_x(follow_dialogs[i], dlg_x);
            }
        }
    }

    sync_all_titles(v);
}
