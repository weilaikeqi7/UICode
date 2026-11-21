//
// 菜单共享层端口回归：包装函数在端口未注册 / 端口缺钩子 / 端口完整三种状态下的行为。
// 只编译 ui/menu/menu_view_port.c，用最小 lvgl/roe_types 桩，不连 LVGL、不连消息队列。
//

#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "menu_view_port.h"

static int g_fail;
static int g_checks;

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_checks++;                                                       \
        if(!(cond)) {                                                     \
            g_fail++;                                                     \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                 \
    } while(0)

bool lv_obj_is_hidden(lv_obj_t * obj)
{
    return (obj != NULL && obj->hidden != 0) ? true : false;
}

static lv_obj_t s_page1;
static lv_obj_t s_page2;
static lv_obj_t s_row;
static lv_obj_t s_switch;
static lv_obj_t s_label;

static int g_page1_calls;
static int g_page2_calls;
static int g_set1_calls;
static int g_set2_calls;
static int g_row_calls;
static int g_switch_calls;
static int g_label_calls;
static int g_checked_calls;
static int g_attitude_calls;
static int g_bar_calls;
static int g_focus_next_calls;
static int g_focus_prev_calls;
static int g_playback_calls;

static const char * g_title;
static menu_row_id_t g_row_id;
static lv_obj_t * g_arg_row;
static ROE_U8 g_checked;
static menu_attitude_axis_t g_axis;
static bool g_visible;
static bool g_bar_visible;

static lv_obj_t * port_page1(void) { g_page1_calls++; return &s_page1; }
static lv_obj_t * port_page2(void) { g_page2_calls++; return &s_page2; }
static void port_set1(const char * source) { g_set1_calls++; g_title = source; }
static void port_set2(const char * source) { g_set2_calls++; g_title = source; }
static lv_obj_t * port_row(menu_row_id_t id) { g_row_calls++; g_row_id = id; return &s_row; }
static lv_obj_t * port_switch(lv_obj_t * row) { g_switch_calls++; g_arg_row = row; return &s_switch; }
static lv_obj_t * port_label(lv_obj_t * row) { g_label_calls++; g_arg_row = row; return &s_label; }
static void port_checked(lv_obj_t * row, ROE_U8 checked)
{
    g_checked_calls++;
    g_arg_row = row;
    g_checked = checked;
}
static void port_attitude(menu_attitude_axis_t axis, bool visible)
{
    g_attitude_calls++;
    g_axis = axis;
    g_visible = visible;
}
static void port_bar(bool visible) { g_bar_calls++; g_bar_visible = visible; }
static void port_next(void) { g_focus_next_calls++; }
static void port_prev(void) { g_focus_prev_calls++; }
static void port_playback(void) { g_playback_calls++; }

static const menu_view_port_t k_full_port = {
    port_page1,
    port_page2,
    port_set1,
    port_set2,
    port_switch,
    port_label,
    port_row,
    port_checked,
    port_attitude,
    port_bar,
    port_next,
    port_prev,
    port_playback,
};

static void reset_counters(void)
{
    g_page1_calls = g_page2_calls = g_set1_calls = g_set2_calls = 0;
    g_row_calls = g_switch_calls = g_label_calls = g_checked_calls = 0;
    g_attitude_calls = g_bar_calls = g_focus_next_calls = g_focus_prev_calls = 0;
    g_playback_calls = 0;
    g_title = NULL;
    g_arg_row = NULL;
    g_checked = 0xFF;
    g_visible = false;
    g_bar_visible = false;
}

/* 1. 端口没注册：取值返回 NULL，写值不崩，行取子对象回落成行本身。 */
static void test_unregistered(void)
{
    reset_counters();

    CHECK(menu_view_port() == NULL);
    CHECK(menu_view_page1_title() == NULL);
    CHECK(menu_view_page2_title() == NULL);
    CHECK(menu_view_row(MENU_ROW_CONTRAST) == NULL);
    CHECK(menu_view_row_switch(&s_row) == &s_row);
    CHECK(menu_view_row_label(&s_row) == &s_row);
    /* 标题对象取不到，按“隐藏”处理，调用方不会因此去改不可见的控件。 */
    CHECK(menu_view_page1_title_hidden() == true);

    menu_view_page1_title_set("Brightness");
    menu_view_page2_title_set("Image Mode");
    menu_view_row_set_checked(&s_row, 1);
    menu_view_attitude_show(MENU_ATTITUDE_ROLL, true);
    menu_view_status_bar_show(true);
    menu_view_focus_next();
    menu_view_focus_prev();
    menu_view_playback_enter();

    CHECK(menu_view_port() == NULL);
}

/* 2. 完整端口：每个包装都按参数转给钩子。 */
static void test_full_port(void)
{
    reset_counters();
    menu_view_port_register(&k_full_port);
    CHECK(menu_view_port() == &k_full_port);

    CHECK(menu_view_page1_title() == &s_page1);
    CHECK(g_page1_calls == 1);
    CHECK(menu_view_page2_title() == &s_page2);
    CHECK(g_page2_calls == 1);

    menu_view_page1_title_set("Brightness");
    CHECK(g_set1_calls == 1);
    CHECK(g_title != NULL && strcmp(g_title, "Brightness") == 0);
    menu_view_page2_title_set("Image Mode");
    CHECK(g_set2_calls == 1);
    CHECK(g_title != NULL && strcmp(g_title, "Image Mode") == 0);

    CHECK(menu_view_row(MENU_ROW_SHARPNESS) == &s_row);
    CHECK(g_row_id == MENU_ROW_SHARPNESS);

    CHECK(menu_view_row_switch(&s_row) == &s_switch);
    CHECK(g_arg_row == &s_row);
    CHECK(menu_view_row_label(&s_row) == &s_label);
    CHECK(g_arg_row == &s_row);

    menu_view_row_set_checked(&s_row, 1);
    CHECK(g_checked_calls == 1);
    CHECK(g_checked == 1);
    CHECK(g_arg_row == &s_row);

    /* page1 标题可见 / 隐藏，决定调用方是否翻转开关。 */
    s_page1.hidden = 0;
    CHECK(menu_view_page1_title_hidden() == false);
    s_page1.hidden = 1;
    CHECK(menu_view_page1_title_hidden() == true);
    s_page1.hidden = 0;

    menu_view_attitude_show(MENU_ATTITUDE_YAW, true);
    CHECK(g_attitude_calls == 1);
    CHECK(g_axis == MENU_ATTITUDE_YAW);
    CHECK(g_visible == true);

    menu_view_status_bar_show(false);
    CHECK(g_bar_calls == 1);
    CHECK(g_bar_visible == false);

    menu_view_focus_next();
    CHECK(g_focus_next_calls == 1);
    menu_view_focus_prev();
    CHECK(g_focus_prev_calls == 1);
    menu_view_playback_enter();
    CHECK(g_playback_calls == 1);
}

/* 3. 只注册了部分钩子：缺的那几项按未注册处理，其余照常。 */
static void test_partial_port(void)
{
    static const menu_view_port_t k_partial_port = {
        NULL,
        NULL,
        NULL,
        NULL,
        port_switch,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        port_next,
        NULL,
        NULL,
    };

    reset_counters();
    menu_view_port_register(&k_partial_port);

    CHECK(menu_view_page1_title() == NULL);
    CHECK(menu_view_page1_title_hidden() == true);
    CHECK(menu_view_row(MENU_ROW_BRIGHTNESS) == NULL);
    CHECK(menu_view_row_label(&s_row) == &s_row);
    CHECK(menu_view_row_switch(&s_row) == &s_switch);
    CHECK(g_switch_calls == 1);

    menu_view_row_set_checked(&s_row, 1);
    menu_view_attitude_show(MENU_ATTITUDE_PITCH, true);
    menu_view_status_bar_show(true);
    menu_view_focus_prev();
    menu_view_playback_enter();
    CHECK(g_checked_calls == 0);
    CHECK(g_attitude_calls == 0);
    CHECK(g_bar_calls == 0);
    CHECK(g_focus_prev_calls == 0);
    CHECK(g_playback_calls == 0);

    menu_view_focus_next();
    CHECK(g_focus_next_calls == 1);

    /* 重复注册以最后一次为准：换回完整端口后立刻生效。 */
    menu_view_port_register(&k_full_port);
    CHECK(menu_view_page1_title() == &s_page1);
}

int main(void)
{
    printf("menu_view_port: %s\n", "start");
    test_unregistered();
    test_full_port();
    test_partial_port();

    if(g_fail != 0) {
        printf("menu_view_port: %d/%d checks failed\n", g_fail, g_checks);
        return 1;
    }

    printf("menu_view_port: ok (%d checks)\n", g_checks);
    return 0;
}
