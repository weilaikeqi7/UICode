#include <time.h>

#include "ui.h"

#include "initial_internal.h"

void
update_time(lv_timer_t* timer) {
    char buf[256];
    lv_obj_t* time_label = (lv_obj_t*)lv_timer_get_user_data(timer);
    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);

    strftime(buf, 256, "%Y-%m-%d  %H:%M:%S", timeinfo);
    lv_label_set_text(time_label, buf);
}
