//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include "menu_event_bind.h"

/*
 * 事件注册总入口（保留以兼容 ui_init 现有调用）。
 *
 * 各模块的事件绑定已下沉到模块自己：
 *   number_input_bind_events()  数字输入面板
 *   datetime_bind_events()      日期 / 时间编辑器
 *   menu_dialogs_bind_events()  通用弹框（含罗盘/坏点/关机）
 *   bad_pixel_bind_events()     坏点修复面板
 *   self_check_bind_events()    自检页
 *   reticle_feature_init()/bind_events()  分划板
 *   play_event_init()           播放页
 *
 * 顶层菜单行与子菜单行的事件已由 menu_top_build() / menu_sub_build_all()
 * 在数据表构建时自动绑定，此处不再重复注册。
 */
void add_event_of_menu(void)
{
    number_input_bind_events();
    datetime_bind_events();
    menu_dialogs_bind_events();
    bad_pixel_bind_events();
    self_check_bind_events();

    reticle_feature_init();
    reticle_feature_bind_events();
    play_event_init();
}
