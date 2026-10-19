//
// Created by jinxing on 2026/1/8.
//

#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include "reticle_model.h"

#include <stdbool.h>

static UiRequestSetCompassDeclination s_declination_request;

static float calculate_declination_value(void)
{
    int integer_part = UI_STATE_DECLINATION.deg_hundreds * 100 + UI_STATE_DECLINATION.deg_tens * 10 + UI_STATE_DECLINATION.deg_ones;
    int fractional_part = UI_STATE_DECLINATION.frac_tenths * 10 + UI_STATE_DECLINATION.frac_hundredths;
    float value = (float)integer_part + (float)fractional_part / 100.0f;

    if(UI_STATE_DECLINATION.sign == '-') value = -value;
    if(UI_STATE_DECLINATION.deg_hundreds == 0 && UI_STATE_DECLINATION.deg_tens == 0 && UI_STATE_DECLINATION.deg_ones == 0 && UI_STATE_DECLINATION.frac_tenths == 0 &&
       UI_STATE_DECLINATION.frac_hundredths == 0) {
        value = 0.0f;
    }
    return value;
}

static void send_declination_update(void)
{
    UI_STATE_DECLINATION.value_deg = calculate_declination_value();
    s_declination_request.declination = UI_STATE_DECLINATION.value_deg;
    UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &s_declination_request);
}

static void set_digit_arrows_hidden(lv_obj_t * parent, bool hidden)
{
    lv_obj_t * up_arrow = ui_comp_get_child(parent, UI_COMP_NUM_IMAGEUP);
    lv_obj_t * down_arrow = ui_comp_get_child(parent, UI_COMP_NUM_IMAGEDOWN);

    if(up_arrow != NULL) {
        if(hidden) lv_obj_set_hidden(up_arrow, true);
        else lv_obj_set_hidden(up_arrow, false);
    }
    if(down_arrow != NULL) {
        if(hidden) lv_obj_set_hidden(down_arrow, true);
        else lv_obj_set_hidden(down_arrow, false);
    }
}

static void handle_declination_digit_event(lv_event_t * event,
                                           int * digit,
                                           bool is_sign_digit)
{
    if(event == NULL) return;
    if(lv_event_get_code(event) != LV_EVENT_KEY) return;

    lv_obj_t * parent = lv_event_get_user_data(event);
    if(parent == NULL) return;

    lv_obj_t * edit_target = ui_comp_get_child(parent, UI_COMP_NUM_PANELNUM);
    lv_obj_t * value_label = ui_comp_get_child(parent, UI_COMP_NUM_PANELNUM_LABEL);
    if(edit_target == NULL || value_label == NULL) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    bool editing = lv_obj_has_state(edit_target, LV_STATE_USER_1);

    switch(key) {
    case LV_KEY_UP:
        if(!editing) {
            ui_focus_group_next();
        } else if(is_sign_digit) {
            UI_STATE_DECLINATION.sign = (UI_STATE_DECLINATION.sign == '+') ? '-' : '+';
            lv_label_set_text_fmt(value_label, "%c", UI_STATE_DECLINATION.sign);
            send_declination_update();
        } else {
            *digit = (*digit + 1) % 10;
            lv_label_set_text_fmt(value_label, "%d", *digit);
            send_declination_update();
        }
        break;
    case LV_KEY_DOWN:
        if(!editing) {
            ui_focus_group_prev();
        } else if(is_sign_digit) {
            UI_STATE_DECLINATION.sign = (UI_STATE_DECLINATION.sign == '+') ? '-' : '+';
            lv_label_set_text_fmt(value_label, "%c", UI_STATE_DECLINATION.sign);
            send_declination_update();
        } else {
            *digit = (*digit + 9) % 10;
            lv_label_set_text_fmt(value_label, "%d", *digit);
            send_declination_update();
        }
        break;
    case LV_KEY_ENTER:
        lv_obj_set_state(edit_target, LV_STATE_USER_1, !editing);
        set_digit_arrows_hidden(parent, editing);
        break;
    case LV_KEY_ESC:
        lv_obj_set_state(edit_target, LV_STATE_USER_1, false);
        hidden_menu_page3_item2_item2();
        restore_declination();
        break;
    default:
        break;
    }
}

void ui_event_number_input_digit1(lv_event_t * event)
{
    handle_declination_digit_event(event, NULL, true);
}

void ui_event_number_input_digit2(lv_event_t * event)
{
    handle_declination_digit_event(event, &UI_STATE_DECLINATION.deg_hundreds, false);
}

void ui_event_number_input_digit3(lv_event_t * event)
{
    handle_declination_digit_event(event, &UI_STATE_DECLINATION.deg_tens, false);
}

void ui_event_number_input_digit4(lv_event_t * event)
{
    handle_declination_digit_event(event, &UI_STATE_DECLINATION.deg_ones, false);
}

void ui_event_number_input_digit5(lv_event_t * event)
{
    handle_declination_digit_event(event, &UI_STATE_DECLINATION.frac_tenths, false);
}

void ui_event_number_input_digit6(lv_event_t * event)
{
    handle_declination_digit_event(event, &UI_STATE_DECLINATION.frac_hundredths, false);
}
