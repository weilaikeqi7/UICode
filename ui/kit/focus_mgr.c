/*
 * focus_mgr 实现：全部操作代理到 keypad_indev 的全局 lv_group。
 * 焦点转移规则与线程约束见 focus_mgr.h 文件头。
 * 无内部状态；group 生命周期归 ui/base/keypad_indev 管理，本模块只增删成员。
 */
#include "ui/kit/focus_mgr.h"
#include "ui/base/keypad_indev.h"

void ui_focus_clear(void)
{
    lv_group_t * group = ui_keypad_get_group();
    if(group != NULL) {
        lv_group_remove_all_objs(group);
    }
}

/* 幂等入组：先线性查重再加。lv_obj_is_valid 防视图销毁后残留的悬空指针入组。 */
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

/* 事务式重建：清空 -> 按数组顺序入组（顺序即按键循环顺序）-> 聚焦指定目标。
 * 单个对象无效只置 ok=false 并跳过，不中断整批重建。 */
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
        lv_group_focus_obj(focus_target); /* LVGL 9 中 lv_group_focus_obj 对不在任何组内的对象会直接静默忽略（不会隐式 add），因此目标对象须已加入当前焦点组 */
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
