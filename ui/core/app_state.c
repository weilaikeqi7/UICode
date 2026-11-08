#include "app_state.h"

static const app_state_t g_app_default_state = {
    .mag_state = {
        .sign = '+',
        .deg_hundreds = 0,
        .deg_tens = 0,
        .deg_ones = 0,
        .frac_tenths = 0,
        .frac_hundredths = 0,
        .value_deg = 0.0f,
    },
    .date_state = {0, 0, 0},
    .time_state = {0, 0, 0},
    .video = {
        .zoom = {.zoomValue = 1.0f, .precision = 0},
        .osd = {.all = 0, .datetime = 0},
        .device_switch = {.wifi = 0, .bluetooth = 0, .sle = 0},
        .freeze_on = 0,
        .rangefinder_on = 0,
        .mode = 0,
        .tilt = 1,
        .compass = 1,
    },
    .user_common = {
        .showDateTime = 1,
        .standbyTimeout = 300,
        .shutdownTimeout = 0,
        .distanceUnit = 0,
    },
    .user_media = {
        .burstCount = 0,
        .maxRecordDuration = 0,
        .recoilPreRecordSwitch = 0,
        .recoilPreRecordDuration = 0,
        .micSwitch = 0,
    },
    .ui = {
        .brightness = 4,
        .contrast = 4,
        .sharpness = 4,
        .standby_switch = 0,
        .standby_time_min = 5,
        .distance_unit_item = {
            .labels = {"M", "Y"},
            .count = 2,
            .index = 0,
        },
        .language_item = {
            .labels = {"Chinese", "English", "Russian"},
            .count = 3,
            /* 默认 1 = English，与界面源文本一致，避免启动即载入中文包 */
            .index = 1,
        },
    },
    .bad_point = {
        .threshold = 0,
        .bpnum = 0,
    },
};

app_state_t g_app;

void app_state_init_defaults(void)
{
    g_app = g_app_default_state;
}
