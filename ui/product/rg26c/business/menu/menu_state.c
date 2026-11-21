#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"

MenuState menu_state = {.current_items = 0, .current_index = 0, .current_item_state = 0};
MenuState menu_state_3 = {.current_items = 0, .current_index = 0, .current_item_state = 0};

ImageModeMenu imageModeMenu = {.dayNight = {.des = {"白天", "黑夜"}, .count = 2, .index = 0},
                               .fusionMode = {.des = {"可见光", "红外", "融合"}, .count = 3, .index = 0},
                               .detectSwitch = {.des = {"开", "关"}, .count = 2, .index = 1}};

VisibleParamMenu visibleParamMenu = {
    .brightness = 4, .contrast = 4, .fogSwitch = {.des = {"开", "关"}, .count = 2, .index = 1}, .fogStrength = 4};

InfraredParamMenu infraredParamMenu = {.brightness = 4, .contrast = 4};

GpsMenu gpsMenu = {
    .power = {.des = {"开", "关"}, .count = 2, .index = 0},
    .mode = {.des = {"BD", "GPS", "GLONASS", "GNSS"}, .count = 4, .index = 0},
};

CompassMenu compassMenu = {
    .power = {.des = {"开", "关"}, .count = 2, .index = 0}, .total = 0, .ui_frac = 0, .ui_int = 0, .neg_zero = false};

SetMenu setMenu = {.language = {.des = {"中文", "英文", "俄文", "阿拉伯语"}, .count = 4, .index = 0},
                   .wifi = {.des = {"开", "关"}, .count = 2, .index = 1}};

PseudoMenu pseudoMenu = {
    .pseudo = {.des = {"白热", "黑热", "铁红", "沙漠黄", "绿热", "红热", "凸显", "勾边"}, .count = 8, .index = 0},
};

RangeMenu rangeMenu = {.power = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .frequency = {.des = {"单次", "1HZ"}, .count = 2, .index = 0},
                       .duration = {.des = {"单次", "10", "30", "60", "一直"}, .count = 5, .index = 0}};

DisplayMenu display = {.pipPower = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .expPower = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .zoom = {.des = {"x1", "x2", "x4", "x8"}, .count = 4, .index = 0},
                       .brightness = 4,
                       .contrast = 4};

Holder holder = {.up = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .down = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .left = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .right = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .horizontal = 8,
                 .vertical = 8};

BadPoint badPoint = {.threshold = 0, .bpnum = 0};
