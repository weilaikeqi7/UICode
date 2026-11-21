//
// 菜单显隐（导航）入口的共享声明。
//
// 实现目前还在产品侧 business/menu/navigation/visibility.c：它要直接操作生成的
// 屏幕对象（ui_menu_page1、ui_submenu_image_mode 等），属于还没迁入共享层的导航域。
// 共享菜单代码只经这些函数进出菜单，不碰生成对象；导航域迁入 ui/menu/ 后本头不变，
// 只换实现文件。
//

#ifndef UI_MENU_NAV_H
#define UI_MENU_NAV_H

void menu_show_top_page1(void);

void menu_hide_top_page1(void);

void menu_show_lrf_submenu(void);

void menu_hide_lrf_submenu(void);

void menu_show_image_mode_submenu(void);

void menu_hide_image_mode_submenu(void);

void menu_hide_top_page2(void);

void menu_hide_top_page3(void);

void menu_show_standby_submenu(void);

void menu_hide_standby_submenu(void);

void menu_show_compass_submenu(void);

void menu_hide_compass_submenu(void);

void menu_show_declination_editor(void);

void menu_hide_declination_editor(void);

void menu_show_settings_submenu(void);

void menu_hide_settings_submenu(void);

void menu_show_date_editor(void);

void menu_hide_date_editor(void);

void menu_show_time_editor(void);

void menu_hide_time_editor(void);

void menu_show_factory_reset_dialog(void);

void menu_hide_factory_reset_dialog(void);

void menu_show_info_dialog(void);

void menu_hide_info_dialog(void);

void menu_show_format_sd_dialog(void);

void menu_hide_format_sd_dialog(void);

void menu_show_bad_pixel_submenu(void);

void menu_hide_bad_pixel_submenu(void);

void menu_show_bad_pixel_panel(void);

void menu_hide_bad_pixel_panel(void);

void menu_show_compass_calib_dialog(void);

void menu_hide_compass_calib_dialog(void);

void menu_hide_all(void);

#endif /* UI_MENU_NAV_H */
