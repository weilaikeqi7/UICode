//
// 本产品对共享菜单层的视图端口实现。
//
// 共享菜单代码（ui/menu/）只认 menu_view_port_t，产品符号集中在这一个文件里；
// BS7535 与 ZK7535 界面暂时同源，两份实现内容一致，界面改版时各改各的。
//

#include "menu/menu_view_port.h"
// ui.h（生成头）已经把 ui_app.h 与 playback_bridge.h 带进来。
#include "ui.h"
#include "ui_comp_rowswitch.h"
#include "ui_comp_rowlabel.h"
#include "user_settings_internal.h"

static lv_obj_t * port_page1_title(void)
{
    return ui_menu_page1_title;
}

static lv_obj_t * port_page2_title(void)
{
    return ui_menu_page2_title;
}

static void port_set_page1_title(const char * source)
{
    ui_app_set_title(ui_menu_page1_title, source);
}

static void port_set_page2_title(const char * source)
{
    ui_app_set_title(ui_menu_page2_title, source);
}

static lv_obj_t * port_row_switch(lv_obj_t * row)
{
    return ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
}

static lv_obj_t * port_row_label(lv_obj_t * row)
{
    return ui_comp_get_child(row, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
}

static lv_obj_t * port_row(menu_row_id_t id)
{
    switch(id) {
        case MENU_ROW_BRIGHTNESS: return ui_rowbrightness;
        case MENU_ROW_CONTRAST: return ui_rowcontrast;
        case MENU_ROW_SHARPNESS: return ui_rowsharpness;
        default: return NULL;
    }
}

static void port_set_row_checked(lv_obj_t * row, ROE_U8 checked)
{
    ui_rowswitch_set_checked(row, checked);
}

static void port_attitude_show(menu_attitude_axis_t axis, bool visible)
{
    lv_obj_t * target = NULL;

    switch(axis) {
        case MENU_ATTITUDE_ROLL: target = ui_attitude_roll; break;
        case MENU_ATTITUDE_PITCH: target = ui_attitude_pitch; break;
        case MENU_ATTITUDE_YAW: target = ui_attitude_yaw; break;
        default: return;
    }

    lv_obj_set_hidden(target, visible);
}

static void port_status_bar_show(bool visible)
{
    lv_obj_set_hidden(ui_status_bar, visible);
}

static void port_focus_next(void)
{
    lv_group_focus_next(keypad_group);
}

static void port_focus_prev(void)
{
    lv_group_focus_prev(keypad_group);
}

static void port_playback_enter(void)
{
    playback_bridge_enter();
}

static const menu_view_port_t s_port = {
    .page1_title = port_page1_title,
    .page2_title = port_page2_title,
    .set_page1_title = port_set_page1_title,
    .set_page2_title = port_set_page2_title,
    .row_switch = port_row_switch,
    .row_label = port_row_label,
    .row = port_row,
    .set_row_checked = port_set_row_checked,
    .attitude_show = port_attitude_show,
    .status_bar_show = port_status_bar_show,
    .focus_next = port_focus_next,
    .focus_prev = port_focus_prev,
    .playback_enter = port_playback_enter,
};

const menu_view_port_t * menu_view_port_default(void)
{
    return &s_port;
}
