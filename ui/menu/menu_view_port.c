//
// 菜单共享层 → 产品视图的端口注册与 NULL 安全包装。
//

#include "menu_view_port.h"

static const menu_view_port_t * s_port;

void menu_view_port_register(const menu_view_port_t * port)
{
    s_port = port;
}

const menu_view_port_t * menu_view_port(void)
{
    return s_port;
}

lv_obj_t * menu_view_page1_title(void)
{
    return (s_port != NULL && s_port->page1_title != NULL) ? s_port->page1_title() : NULL;
}

lv_obj_t * menu_view_page2_title(void)
{
    return (s_port != NULL && s_port->page2_title != NULL) ? s_port->page2_title() : NULL;
}

void menu_view_page1_title_set(const char * source)
{
    if(s_port != NULL && s_port->set_page1_title != NULL) s_port->set_page1_title(source);
}

void menu_view_page2_title_set(const char * source)
{
    if(s_port != NULL && s_port->set_page2_title != NULL) s_port->set_page2_title(source);
}

bool menu_view_page1_title_hidden(void)
{
    lv_obj_t * title = menu_view_page1_title();

    return (title == NULL) ? true : lv_obj_is_hidden(title);
}

lv_obj_t * menu_view_row(menu_row_id_t id)
{
    return (s_port != NULL && s_port->row != NULL) ? s_port->row(id) : NULL;
}

lv_obj_t * menu_view_row_switch(lv_obj_t * row)
{
    if(s_port != NULL && s_port->row_switch != NULL) return s_port->row_switch(row);

    return row;
}

lv_obj_t * menu_view_row_label(lv_obj_t * row)
{
    if(s_port != NULL && s_port->row_label != NULL) return s_port->row_label(row);

    return row;
}

void menu_view_row_set_checked(lv_obj_t * row, ROE_U8 checked)
{
    if(s_port != NULL && s_port->set_row_checked != NULL) s_port->set_row_checked(row, checked);
}

void menu_view_attitude_show(menu_attitude_axis_t axis, bool visible)
{
    if(s_port != NULL && s_port->attitude_show != NULL) s_port->attitude_show(axis, visible);
}

void menu_view_status_bar_show(bool visible)
{
    if(s_port != NULL && s_port->status_bar_show != NULL) s_port->status_bar_show(visible);
}

void menu_view_focus_next(void)
{
    if(s_port != NULL && s_port->focus_next != NULL) s_port->focus_next();
}

void menu_view_focus_prev(void)
{
    if(s_port != NULL && s_port->focus_prev != NULL) s_port->focus_prev();
}

void menu_view_playback_enter(void)
{
    if(s_port != NULL && s_port->playback_enter != NULL) s_port->playback_enter();
}
