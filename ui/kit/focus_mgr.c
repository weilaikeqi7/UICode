#include "ui/kit/focus_mgr.h"
#include "ui/base/keypad_indev.h"

void ui_focus_clear(void)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group != NULL) {
        lv_group_remove_all_objs(group);
    }
}

bool ui_focus_add(lv_obj_t * obj)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group == NULL || obj == NULL || !lv_obj_is_valid(obj)) return false;

    uint32_t count = lv_group_get_obj_count(group);
    for(uint32_t i = 0; i < count; i++) {
        if(lv_group_get_obj_by_index(group, i) == obj) return true;
    }
    lv_group_add_obj(group, obj);
    return true;
}

bool ui_focus_set_list(lv_obj_t * const * objs, uint32_t count, lv_obj_t * focus_target)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group == NULL) return false;

    ui_focus_clear();
    bool ok = true;
    if(objs != NULL) {
        for(uint32_t i = 0; i < count; i++) {
            if(objs[i] == NULL) continue;
            if(!ui_focus_add(objs[i])) ok = false;
        }
    }
    if(focus_target != NULL && lv_obj_is_valid(focus_target)) {
        lv_group_focus_obj(focus_target);
    }
    return ok;
}

bool ui_focus_obj(lv_obj_t * obj)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group == NULL || obj == NULL || !lv_obj_is_valid(obj)) return false;
    lv_group_focus_obj(obj);
    return true;
}

bool ui_focus_next(void)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group == NULL) return false;
    lv_group_focus_next(group);
    return true;
}

bool ui_focus_prev(void)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group == NULL) return false;
    lv_group_focus_prev(group);
    return true;
}

lv_obj_t * ui_focus_get_focused(void)
{
    lv_group_t * group = ui_keypad_get_group();
    return group != NULL ? lv_group_get_focused(group) : NULL;
}
