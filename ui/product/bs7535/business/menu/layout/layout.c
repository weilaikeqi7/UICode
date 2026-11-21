//
// 菜单横向布局（实现）
//

#include "layout.h"

#include <stddef.h>

/* 一层里的所有候选容器（同级互斥，同一时刻至多一个可见）。 */
typedef struct {
    lv_obj_t * const * objs;
    uint8_t count;
} layer_desc_t;

/* 返回该层当前显示的第一个容器；没有则返回 NULL。 */
static lv_obj_t * layer_visible(lv_obj_t * const * objs, uint8_t count)
{
    for(uint8_t i = 0; i < count; i++) {
        lv_obj_t * obj = objs[i];
        if(obj == NULL || lv_obj_is_hidden(obj)) continue;
        return obj;
    }
    return NULL;
}

/* 某个菜单容器的标题（父容器 -> 标题 label）。没有标题的容器返回 NULL。 */
static lv_obj_t * menu_title_of(lv_obj_t * container)
{
    if(container == ui_menu_page1) return ui_menu_page1_title;
    if(container == ui_menu_page2) return ui_menu_page2_title;
    if(container == ui_menu_settings) return ui_menu_settings_title;
    if(container == ui_menu_reticle) return ui_menu_reticle_title;
    if(container == ui_menu_distance) return ui_menu_distance_title;
    if(container == ui_menu_calibration) return ui_menu_calibration_title;
    return NULL;
}

/*
 * 标题原本是菜单容器的子对象，而菜单宽度只有 160~230，
 * "Compass Calibration" / "Continuous Measure" 这类长文案会被父容器
 * 边界裁掉。这里把标题挂到 ui_main_page 下（脱离菜单宽度约束），
 * 并跟随菜单容器的位置。
 */
static void reparent_title(lv_obj_t * container, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * title = menu_title_of(container);
    if(title == NULL) return;

    if(lv_obj_get_parent(title) != ui_main_page) {
        lv_obj_set_parent(title, ui_main_page);
    }
    lv_obj_set_width(title, MENU_TITLE_WIDTH);
    lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_align(title, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(title, x);
    lv_obj_set_y(title, y);
    /*
     * 标题原先随父容器一起隐藏；迁到 ui_main_page 后必须手动同步，
     * 否则菜单关闭后标题会残留在屏幕上。
     */
    lv_obj_set_hidden(title, lv_obj_is_hidden(container));
}

static void apply_layer(lv_obj_t * const * objs, uint8_t count, lv_coord_t * cursor_right)
{
    lv_obj_t * obj = layer_visible(objs, count);
    if(obj == NULL) return;

    lv_coord_t x = *cursor_right + MENU_LAYER_GAP;
    lv_obj_set_x(obj, x);
    lv_obj_update_layout(obj);
    *cursor_right = lv_obj_get_x(obj) + lv_obj_get_width(obj);

    /* 标题跟随容器，但坐标系已换成 ui_main_page。 */
    reparent_title(obj, x, lv_obj_get_y(obj) + MENU_TITLE_DY);
}

/* 同步所有菜单标题的显隐（标题已脱离容器，需手动跟随）。 */
static void sync_all_title_visibility(void)
{
    struct {
        lv_obj_t * container;
        lv_obj_t * title;
    } const pairs[] = {
        {ui_menu_page1, ui_menu_page1_title},
        {ui_menu_page2, ui_menu_page2_title},
        {ui_menu_settings, ui_menu_settings_title},
        {ui_menu_reticle, ui_menu_reticle_title},
        {ui_menu_distance, ui_menu_distance_title},
        {ui_menu_calibration, ui_menu_calibration_title},
    };

    for(uint32_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
        if(pairs[i].container == NULL || pairs[i].title == NULL) continue;

        bool visible = !lv_obj_is_hidden(pairs[i].container);

        /*
         * 一级菜单是通过隐藏三个 window 子对象来整体隐藏的，
         * 容器本身始终可见，因此还要检查 window 状态。
         */
        if(visible && pairs[i].container == ui_menu_page1) {
            visible = !lv_obj_is_hidden(ui_menu_page1_window1) ||
                      !lv_obj_is_hidden(ui_menu_page1_window2) ||
                      !lv_obj_is_hidden(ui_menu_page1_window3);
        }
        lv_obj_set_hidden(pairs[i].title, !visible);
    }
}

void menu_layout_apply(void)
{
    if(ui_main_page == NULL || ui_menu_page1 == NULL) return;

    /*
     * 一级菜单：固定宽度/左边距。
     *
     * 标题（ui_menu_page1_title）是 LV_SIZE_CONTENT，像
     * "Compass Calibration" 这类长标题会超出容器宽度。若加宽容器，右侧会
     * 留白过多；因此保持原宽度，仅允许标题溢出显示（不裁剪）。
     */
    lv_obj_set_width(ui_menu_page1, MENU_L1_WIDTH);
    lv_obj_set_x(ui_menu_page1, MENU_L1_X);
    lv_obj_set_overflow_visible(ui_menu_page1, true);

    /* 一级标题：脱离菜单宽度约束，独立挂在 ui_main_page 下。 */
    reparent_title(ui_menu_page1, MENU_L1_X, MENU_TOP_Y + MENU_TITLE_DY);

    /*
     * 横滚角条与一级菜单同处 x=20，菜单打开时必然重叠。
     * 这里统一按「菜单是否打开」管理，不依赖调用方是否判断过 tilt：
     *   - 菜单打开：强制隐藏
     *   - 菜单关闭：按 tilt 状态恢复
     * 关闭菜单的路径有多条（menu_hide_top_pageN / menu_hide_all 等），
     * 集中在这里处理可避免遗漏。
     */
    bool menu_open = !lv_obj_is_hidden(ui_menu_page1_window1) ||
                     !lv_obj_is_hidden(ui_menu_page1_window2) ||
                     !lv_obj_is_hidden(ui_menu_page1_window3);
    if(menu_open) {
        lv_obj_set_hidden(ui_attitude_roll, true);
    } else if(g_app.video.tilt == ON) {
        lv_obj_set_hidden(ui_attitude_roll, false);
    }

    /* 未显示一级菜单时不必排布右侧各层，但仍需同步标题显隐。 */
    if(lv_obj_is_hidden(ui_menu_page1)) {
        sync_all_title_visibility();
        return;
    }

    /* 先整体刷新一次：部分容器宽度是 LV_SIZE_CONTENT，需要布局后才能取到真实宽度。 */
    lv_obj_update_layout(ui_main_page);

    lv_coord_t cursor_right = MENU_L1_X + MENU_L1_WIDTH;

    /* 第二层：同一时刻只显示一个。 */
    lv_obj_t * const layer2[] = {
        ui_menu_page2,             /* LRF */
        ui_submenu_image_mode,     /* 图像模式 */
        ui_submenu_standby,        /* 待机定时 */
        ui_submenu_compass_calib,  /* 罗盘校准 */
        ui_menu_settings,          /* 设置 */
        ui_menu_reticle,           /* 分划板 */
        ui_bad_pixel_menu,         /* 坏点修复 */
    };
    apply_layer(layer2, (uint8_t)(sizeof(layer2) / sizeof(layer2[0])), &cursor_right);

    /* 第三层：分划板 - 距离 / 坏点修复面板（同一时刻只显示一个）。 */
    lv_obj_t * const layer3[] = {
        ui_menu_distance,          /* 分划板 - 距离 */
        ui_bad_pixel_panel,        /* 坏点修复 - 操作面板 */
        ui_hot_pixel_panel,        /* 热像素修复 - 操作面板 */
    };
    apply_layer(layer3, (uint8_t)(sizeof(layer3) / sizeof(layer3[0])), &cursor_right);

    /* 第四层：分划板 - 校准（显示时二、三层已隐藏，故紧跟一级）。 */
    lv_obj_t * const layer4[] = {ui_menu_calibration};
    apply_layer(layer4, (uint8_t)(sizeof(layer4) / sizeof(layer4[0])), &cursor_right);

    /* 弹框贴着当前最右侧菜单。 */
    lv_obj_t * const dialogs[] = {
        ui_date_editor,
        ui_time_editor,
        ui_reticle_distance_editor,
        ui_dialog_save_reticle,
        ui_dialog_save_changes,
        ui_dialog_info,
        ui_dialog_factory_reset,
        ui_dialog_format_sd,
        ui_dialog_compass_calib,
        ui_dialog_pixel_clear,
    };
    lv_coord_t dialog_x = cursor_right + MENU_LAYER_GAP;
    for(uint32_t i = 0; i < sizeof(dialogs) / sizeof(dialogs[0]); i++) {
        if(dialogs[i] == NULL || lv_obj_is_hidden(dialogs[i])) continue;
        lv_obj_set_x(dialogs[i], dialog_x);
    }

    /* 所有标题的显隐跟随各自菜单容器。 */
    sync_all_title_visibility();
}
