// reticle_distance_mgr_ui.c
#include "reticle_distance_mgr.h"
#include "ui.h"
#include "menu_event_registry.h"

static lv_obj_t * calibration_label(lv_obj_t * row)
{
    if(row == NULL) return NULL;
    return ui_comp_get_child(row, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
}

static lv_obj_t * calibration_freeze_switch(void)
{
    if(ui_calibration_row_freeze == NULL) return NULL;
    return ui_comp_get_child(ui_calibration_row_freeze, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
}

void reticle_distance_mgr_refresh_calibration_ui(uint8_t entry_idx)
{
    reticle_distance_entry_t * entry = reticle_distance_mgr_entry(entry_idx);
    if(!entry) return;
    reticle_zero_pos_t * zero = &entry->zero;

    lv_obj_t * x_label = calibration_label(ui_calibration_row_zero_x);
    lv_obj_t * y_label = calibration_label(ui_calibration_row_zero_y);
    lv_obj_t * zoom_label = calibration_label(ui_calibration_row_digital_zoom);
    if(x_label != NULL) lv_label_set_text_fmt(x_label, "%d", (int)zero->rel_x);
    if(y_label != NULL) lv_label_set_text_fmt(y_label, "%d", (int)zero->rel_y);
    if(zoom_label != NULL) {
        lv_label_set_text_fmt(zoom_label, "%.*f", UI_STATE_ZOOM.precision, UI_STATE_ZOOM.zoomValue);
    }

    lv_obj_t * switch_obj = calibration_freeze_switch();
    if(switch_obj == NULL) return;
    if(UI_STATE_FREEZE_ON) {
        lv_obj_add_state(switch_obj, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(switch_obj, LV_STATE_CHECKED);
    }
    lv_obj_send_event(switch_obj, LV_EVENT_VALUE_CHANGED, NULL);
}

void reticle_distance_mgr_refresh_calib_x_ui(uint8_t entry_idx)
{
    reticle_distance_entry_t * entry = reticle_distance_mgr_entry(entry_idx);
    if(!entry) return;
    reticle_zero_pos_t * zero = &entry->zero;
    lv_obj_t * label = calibration_label(ui_calibration_row_zero_x);
    if(label != NULL) lv_label_set_text_fmt(label, "%d", (int)zero->rel_x);
}

void reticle_distance_mgr_refresh_calib_y_ui(uint8_t entry_idx)
{
    reticle_distance_entry_t * entry = reticle_distance_mgr_entry(entry_idx);
    if(!entry) return;
    reticle_zero_pos_t * zero = &entry->zero;
    lv_obj_t * label = calibration_label(ui_calibration_row_zero_y);
    if(label != NULL) lv_label_set_text_fmt(label, "%d", (int)zero->rel_y);
}

void reticle_distance_mgr_refresh_calib_zoom_ui(uint8_t entry_idx)
{
    LV_UNUSED(entry_idx);

    lv_obj_t * label = calibration_label(ui_calibration_row_digital_zoom);
    if(label != NULL) {
        lv_label_set_text_fmt(label, "%.*f", UI_STATE_ZOOM.precision, UI_STATE_ZOOM.zoomValue);
    }
}

void reticle_distance_mgr_refresh_calib_freeze_ui(uint8_t entry_idx)
{
    LV_UNUSED(entry_idx);

    lv_obj_t * switch_obj = calibration_freeze_switch();
    if(switch_obj == NULL) return;
    if(UI_STATE_FREEZE_ON) {
        lv_obj_add_state(switch_obj, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(switch_obj, LV_STATE_CHECKED);
    }
    lv_obj_send_event(switch_obj, LV_EVENT_VALUE_CHANGED, NULL);
}
