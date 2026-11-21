#include <math.h>

#include "ui.h"

#include "initial_internal.h"

const char* directions[] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW",
};
#define DIRECTION_COUNT (sizeof(directions) / sizeof(directions[0]))
lv_obj_t* direction_labels[DISPLAY_COUNT];
float current_angle = 0.0f;

int
get_direction_index(float angle) {
    angle = fmodf(angle, 360.0f);
    if (angle < 0.0f) {
        angle += 360.0f;
    }

    int index = (int)((angle + 11.25f) / 22.5f) % DIRECTION_COUNT;
    return index;
}

void
update_compass_display(float angle) {
    current_angle = angle;
    int center_index = get_direction_index(current_angle);

    int display_indices[DISPLAY_COUNT];
    for (int i = 0; i < DISPLAY_COUNT; i++) {
        int offset = i - (DISPLAY_COUNT / 2);
        display_indices[i] = (center_index + offset + DIRECTION_COUNT) % DIRECTION_COUNT;
    }

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        lv_label_set_text(direction_labels[i], directions[display_indices[i]]);
        if (i == DISPLAY_COUNT / 2) {
            lv_obj_set_style_text_font(direction_labels[i], ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);
            ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                   LV_STYLE_TEXT_COLOR, _ui_theme_color_text2);
            ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                   LV_STYLE_TEXT_OPA, _ui_theme_alpha_text2);
        } else {
            lv_obj_set_style_text_font(direction_labels[i], ui_font_InterMediumttf24, LV_PART_MAIN | LV_STATE_DEFAULT);
            ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                   LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
            ui_object_set_themeable_style_property(direction_labels[i], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                   LV_STYLE_TEXT_OPA, _ui_theme_alpha_text1);
        }
    }

    lv_obj_update_layout(ui_Dir);
    lv_obj_align_to(ui_Azimuth, ui_Dir, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
}
