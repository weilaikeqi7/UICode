//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"

void add_event_of_menu(void)
{
    /* 子菜单行（menu1row* / rowitem2* / rowswitch1 / rowitem1-5 / settingrow* /
     * reticlerow* / distancerow* / calibrationrow*）的事件已在 menu_sub_build()
     * 内随创建一并绑定（见 ui/business/menu/menu_subpages.c），此处不再重复注册。 */
    lv_obj_add_event_cb(ui_comp_get_child(ui_num1, UI_COMP_NUM_PANELNUM), ui_event_num1, LV_EVENT_ALL, ui_num1);
    lv_obj_add_event_cb(ui_comp_get_child(ui_num2, UI_COMP_NUM_PANELNUM), ui_event_num2, LV_EVENT_ALL, ui_num2);
    lv_obj_add_event_cb(ui_comp_get_child(ui_num3, UI_COMP_NUM_PANELNUM), ui_event_num3, LV_EVENT_ALL, ui_num3);
    lv_obj_add_event_cb(ui_comp_get_child(ui_num4, UI_COMP_NUM_PANELNUM), ui_event_num4, LV_EVENT_ALL, ui_num4);
    lv_obj_add_event_cb(ui_comp_get_child(ui_num5, UI_COMP_NUM_PANELNUM), ui_event_num5, LV_EVENT_ALL, ui_num5);
    lv_obj_add_event_cb(ui_comp_get_child(ui_num6, UI_COMP_NUM_PANELNUM), ui_event_num6, LV_EVENT_ALL, ui_num6);
    lv_obj_add_event_cb(ui_rowitemOK, ui_event_rowitemOK, LV_EVENT_ALL, ui_rowitemOK);
    lv_obj_add_event_cb(ui_rowitemCANCEL, ui_event_rowitemCANCEL, LV_EVENT_ALL, ui_rowitemCANCEL);
    lv_obj_add_event_cb(ui_rowitemyear, ui_event_rowitemyear, LV_EVENT_ALL, ui_rowitemyear);
    lv_obj_add_event_cb(ui_rowitemmonth, ui_event_rowitemmonth, LV_EVENT_ALL, ui_rowitemmonth);
    lv_obj_add_event_cb(ui_rowitemday, ui_event_rowitemday, LV_EVENT_ALL, ui_rowitemday);
    lv_obj_add_event_cb(ui_rowitemdateback, ui_event_rowitemback, LV_EVENT_ALL, ui_rowitemdateback);
    lv_obj_add_event_cb(ui_rowitemhour, ui_event_rowitemhour, LV_EVENT_ALL, ui_rowitemhour);
    lv_obj_add_event_cb(ui_rowitemmin, ui_event_rowitemmin, LV_EVENT_ALL, ui_rowitemmin);
    lv_obj_add_event_cb(ui_rowitemtimeback, ui_event_rowitemtimeback, LV_EVENT_ALL, ui_rowitemtimeback);
    lv_obj_add_event_cb(ui_resetOK, ui_event_resetOK, LV_EVENT_ALL, ui_resetOK);
    lv_obj_add_event_cb(ui_resetCANCEL, ui_event_resetCANCEL, LV_EVENT_ALL, ui_resetCANCEL);
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogFormattingSd, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_DialogFormattingSdOk,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogFormattingSd, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogFormattingSd, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_DialogFormattingSdCancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogFormattingSd, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_infoOK, ui_event_infoOK, LV_EVENT_ALL, ui_infoOK);
    reticle_feature_init();
    reticle_feature_bind_events();
    play_event_init();
    lv_obj_add_event_cb(
        ui_comp_get_child(ui_poweroff, UI_COMP_DIALOGEG_DIALOGOK),
        ui_event_powerOffOK,
        LV_EVENT_ALL,
        NULL);
    lv_obj_add_event_cb(
        ui_comp_get_child(ui_poweroff, UI_COMP_DIALOGEG_DIALOGCANCEL),
        ui_event_powerOffCancel,
        LV_EVENT_ALL,
        NULL);
    lv_obj_add_event_cb(ui_bad_pixel, ui_event_bad_pixel, LV_EVENT_ALL, ui_bad_pixel);
    lv_obj_add_event_cb(ui_pixel_return, ui_event_pixel_return, LV_EVENT_ALL, ui_pixel_return);
    lv_obj_add_event_cb(ui_bad_pixel_item2, ui_event_pixel_item2, LV_EVENT_ALL, ui_bad_pixel_item2);
    lv_obj_add_event_cb(ui_bad_pixel_item3, ui_event_pixel_item3, LV_EVENT_ALL, ui_bad_pixel_item3);
    lv_obj_add_event_cb(ui_bad_pixel_item4, ui_event_pixel_item4, LV_EVENT_ALL, ui_bad_pixel_item4);
    lv_obj_add_event_cb(ui_bad_pixel_item5, ui_event_pixel_item5, LV_EVENT_ALL, ui_bad_pixel_item5);
    lv_obj_add_event_cb(ui_bad_pixel_item6, ui_event_pixel_item6, LV_EVENT_ALL, ui_bad_pixel_item6);
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogCompass, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_CompassStart,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogCompass, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogCompass, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_CompassCancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogCompass, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogPixelClear, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_DialogPixelClearOk,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogPixelClear, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_DialogPixelClear, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_DialogPixelClearCancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_DialogPixelClear, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_self_button_label, ui_event_self_button, LV_EVENT_ALL, ui_self_button_label);
}
