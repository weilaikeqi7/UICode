//
// 菜单构建器 / 导航（实现）
//
// 设计：
//  顶层三页 ui_menu_page1_window1/2/3 是**同一条循环列表**的三个「窗口」，每个窗口
//  最多 MENU_TOP_ROWS_PER_PAGE 行。构建器按数据表创建全部行到对应窗口，并：
//    - 每行添加一个「导航」回调（本文件），注册在业务回调**之前**；
//    - 上下键在整条列表上循环（UP = 下一行，DOWN = 上一行），到窗口边界
//      自动显示下一/上一窗口并聚焦目标行；导航键会 stop_processing，
//      避免与业务回调里的焦点移动重复。
//    - 其余按键（ENTER/ESC）与「进入调整态(USER_1)后的上下键」仍交给既有
//      ui_event_* 处理，业务逻辑一字不改。
//
//  这样：行数任意；中间插入一行后，后续行自动后移并落入下一个窗口，
//  无需再手工把行在三页之间搬运。
//

#include "builder.h"
#include "pages.h"
#include "menu_metrics.h"
#include "ui.h"
#include "ui/core/ui_focus_manager.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"
#include "lvgl.h"

#include <stdint.h>
#include <stddef.h>

#define MENU_TOP_MAX_ROWS 64

typedef struct {
    lv_obj_t * row;
    const menu_row_desc_t * row_desc;
    uint8_t window;
    char item_source[32];
} menu_row_rec_t;

static menu_row_rec_t s_rows[MENU_TOP_MAX_ROWS];
static uint16_t s_row_count;
static lv_obj_t * s_windows[8];
static uint8_t s_window_count;
static bool s_built;

static void focus_window(uint8_t window_idx);

/*---- 内部：取行内子对象 ----*/
static lv_obj_t * row_item_label(lv_obj_t * row, menu_row_kind_t kind)
{
    switch(kind) {
    case MENU_ROW_LABEL:
    case MENU_ROW_LABEL_ENTER:
        return ui_comp_get_child(row, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    case MENU_ROW_SWITCH:
    case MENU_ROW_ENTER_SWITCH:
        return ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCHLABEL);
    default:
        return NULL;
    }
}

static lv_obj_t * row_switch(lv_obj_t * row, menu_row_kind_t kind)
{
    switch(kind) {
    case MENU_ROW_SWITCH:
    case MENU_ROW_ENTER_SWITCH:
        return ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    default:
        return NULL;
    }
}

/*---- 内部：创建行并设置图标/文字 ----*/
static lv_obj_t * build_row(lv_obj_t * parent, const menu_row_desc_t * row_desc)
{
    lv_obj_t * row = NULL;

    switch(row_desc->kind) {
    case MENU_ROW_LABEL:
    case MENU_ROW_LABEL_ENTER: {
        row = ui_rowlabel_create(parent);
        lv_image_set_src(ui_comp_get_child(row, UI_COMP_ROWLABEL_IMGICON1), row_desc->icon);
        lv_obj_t * spacer = ui_comp_get_child(row, UI_COMP_ROWLABEL_SPACER1);
        if(row_desc->kind == MENU_ROW_LABEL_ENTER) {
            lv_image_set_src(spacer, IMAGES_PATH "Enter2.png");
            lv_obj_set_width(spacer, MENU_SPACER_W);
        }
        else {
            lv_image_set_src(spacer, IMAGES_PATH "Dots.png");
        }
        if(row_desc->item) {
            lv_label_set_text(ui_comp_get_child(row, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1), row_desc->item);
        }
        break;
    }
    case MENU_ROW_SWITCH:
    case MENU_ROW_ENTER_SWITCH: {
        row = ui_rowswitch_create(parent);
        ui_app_bind_switch(row);
        lv_obj_t * icon = ui_comp_get_child(row, UI_COMP_ROWSWITCH_IMGICON);
        lv_image_set_src(icon, row_desc->icon);
        /* 蓝牙图标设置 60% 不透明度 */
        if(row_desc->id == MENU_ID_BLUETOOTH) {
            lv_obj_set_style_opa(icon, LV_OPA_60, LV_PART_MAIN);
        }
        lv_image_set_src(ui_comp_get_child(row, UI_COMP_ROWSWITCH_SPACER), IMAGES_PATH "Dots.png");
        break;
    }
    case MENU_ROW_ENTER: {
        row = ui_rowenter_create(parent);
        lv_image_set_src(ui_comp_get_child(row, UI_COMP_ROWENTER_IMGICON), row_desc->icon);
        lv_image_set_src(ui_comp_get_child(row, UI_COMP_ROWENTER_SPACER), IMAGES_PATH "Dots.png");
        lv_image_set_src(ui_comp_get_child(row, UI_COMP_ROWENTER_CONTPILL_IMAGE), IMAGES_PATH "Enter2.png");
        break;
    }
    }
    return row;
}

/*---- 内部：显示某个窗口，其余隐藏 ----*/
static void show_window(uint8_t window_idx)
{
    if(window_idx >= s_window_count) return;
    for(uint8_t i = 0; i < s_window_count; i++) {
        if(s_windows[i] == NULL) continue;
        lv_obj_set_hidden(s_windows[i], i != window_idx);
    }
}

/*---- 内部：导航回调（UP = 下一行 / DOWN = 上一行，整条列表循环） ----*/
static void top_nav_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uintptr_t row_idx = (uintptr_t)lv_event_get_user_data(e);
    if(row_idx >= s_row_count) return;

    /* 调整态（USER_1）下上下键用于改值/被忽略，交给业务回调。 */
    lv_obj_t * row = lv_event_get_current_target(e);
    if(lv_obj_has_state(row, LV_STATE_USER_1)) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    int32_t row_total = (int32_t)s_row_count;
    int32_t target_idx = (key == LV_KEY_UP) ? (int32_t)row_idx + 1 : (int32_t)row_idx - 1;
    if(target_idx < 0) target_idx = row_total - 1;
    if(target_idx >= row_total) target_idx = 0;

    /* 切到目标行所在窗口（焦点组只含当前窗口的行，切换窗口需重建）。 */
    show_window(s_rows[target_idx].window);
    /* 与 menu_show_top_pageN() 保持一致：恢复标题，并隐藏与菜单重叠的横滚条。 */
    lv_obj_set_hidden(ui_menu_page1_title, false);
    lv_obj_set_hidden(ui_attitude_roll, true);
    focus_window(s_rows[target_idx].window);
    lv_group_focus_obj(s_rows[target_idx].row);
    lv_event_stop_processing(e);
}

/*---- 内部：把某窗口的行装入焦点组并聚焦首个 ----*/
static void focus_window(uint8_t window_idx)
{
    static lv_obj_t * window_objs[MENU_TOP_MAX_ROWS];
    uint32_t window_count = 0;
    for(uint16_t i = 0; i < s_row_count && window_count < MENU_TOP_MAX_ROWS; i++) {
        if(s_rows[i].window == window_idx) window_objs[window_count++] = s_rows[i].row;
    }
    if(window_count > 0) ui_focus_group_set(window_objs, window_count);
}

/*---- 构建 ----*/
void menu_top_build(void)
{
    if(s_built) return;

    s_windows[0] = ui_menu_page1_window1;
    s_windows[1] = ui_menu_page1_window2;
    s_windows[2] = ui_menu_page1_window3;
    s_window_count = 3;

    const menu_page_desc_t * menu = menu_top_menu();
    uint16_t row_total = menu->count;
    if(row_total > MENU_TOP_MAX_ROWS) row_total = MENU_TOP_MAX_ROWS;
    s_row_count = row_total;

    lv_group_set_wrap(keypad_group, true);

    for(uint16_t i = 0; i < row_total; i++) {
        const menu_row_desc_t * row_desc = &menu->rows[i];
        uint8_t window_idx = (uint8_t)(i / MENU_TOP_ROWS_PER_PAGE);
        if(window_idx >= s_window_count) window_idx = s_window_count - 1;

        lv_obj_t * row = build_row(s_windows[window_idx], row_desc);
        if(row == NULL) continue;

        s_rows[i].row = row;
        s_rows[i].row_desc = row_desc;
        s_rows[i].window = window_idx;
        lv_snprintf(s_rows[i].item_source, sizeof(s_rows[i].item_source), "%s",
                    row_desc->item != NULL ? row_desc->item : "");

        /* 回填到既有 ui_row* 全局变量（业务代码仍在引用）。 */
        menu_bind_row_global(row_desc->id, row);

        /*
         * 导航回调以 PREPROCESS 注册：LVGL 保证预处理回调一定先于普通回调
         * 执行（与注册先后无关），因此不依赖注册顺序即可优先处理上下键；
         * 处理时 stop_processing 会同时挡掉类默认处理与下面的业务回调。
         */
        lv_obj_add_event_cb(row, top_nav_cb, LV_EVENT_KEY | LV_EVENT_PREPROCESS, (void *)(uintptr_t)i);
        /* 业务回调：ENTER/ESC/调整态上下键/标题等，沿用既有 ui_event_*。 */
        if(row_desc->handler) lv_obj_add_event_cb(row, row_desc->handler, LV_EVENT_ALL, row);
    }

    s_built = true;

    /* 应用初始状态（数值/开关勾选等，原先写在生成代码的行创建之后）。 */
    menu_top_apply_initial_state();
}

/*---- 显示 / 隐藏 ----*/
void menu_top_show_page(uint8_t page_idx)
{
    if(page_idx >= s_window_count) return;

    for(uint8_t i = 0; i < s_window_count; i++) {
        if(s_windows[i]) lv_obj_set_hidden(s_windows[i], i != page_idx);
    }
    focus_window(page_idx);
}

void menu_top_hide(void)
{
    for(uint8_t i = 0; i < s_window_count; i++) {
        if(s_windows[i]) lv_obj_set_hidden(s_windows[i], true);
    }
    ui_focus_group_clear();
}

bool menu_top_is_visible(void)
{
    for(uint8_t i = 0; i < s_window_count; i++) {
        if(s_windows[i] && !lv_obj_is_hidden(s_windows[i])) return true;
    }
    return false;
}

uint8_t menu_top_page_count(void)
{
    if(!s_built || s_row_count == 0) return 0;
    return (uint8_t)((s_row_count + MENU_TOP_ROWS_PER_PAGE - 1) / MENU_TOP_ROWS_PER_PAGE);
}

/*---- 查询 / 刷新 ----*/
static menu_row_rec_t * find_rec(uint8_t id)
{
    for(uint16_t i = 0; i < s_row_count; i++) {
        if(s_rows[i].row_desc && s_rows[i].row_desc->id == id) return &s_rows[i];
    }
    return NULL;
}

lv_obj_t * menu_find_row(uint8_t id)
{
    menu_row_rec_t * rec = find_rec(id);
    return rec ? rec->row : NULL;
}

void menu_row_set_item(uint8_t id, const char * item)
{
    menu_row_rec_t * rec = find_rec(id);
    if(!rec || item == NULL || rec->row_desc == NULL) return;
    lv_obj_t * lbl = row_item_label(rec->row, rec->row_desc->kind);
    if(rec->row_desc->item != NULL) {
        lv_snprintf(rec->item_source, sizeof(rec->item_source), "%s", item);
        item = LanguageManager_TranslateUi(rec->item_source);
    }
    ui_app_apply_label_text(lbl, item);
}

void menu_row_set_checked(uint8_t id, bool checked)
{
    menu_row_rec_t * rec = find_rec(id);
    if(!rec || rec->row_desc == NULL) return;
    lv_obj_t * switch_obj = row_switch(rec->row, rec->row_desc->kind);
    if(switch_obj) lv_obj_set_state(switch_obj, LV_STATE_CHECKED, checked);
    if(switch_obj) ui_app_refresh_switch(rec->row);
}

bool menu_row_get_checked(uint8_t id)
{
    menu_row_rec_t * rec = find_rec(id);
    if(!rec || rec->row_desc == NULL) return false;
    lv_obj_t * switch_obj = row_switch(rec->row, rec->row_desc->kind);
    return switch_obj ? lv_obj_has_state(switch_obj, LV_STATE_CHECKED) : false;
}

void menu_row_refresh_switch(uint8_t id, bool checked)
{
    menu_row_rec_t * rec = find_rec(id);
    if(!rec || rec->row_desc == NULL) return;
    lv_obj_t * switch_obj = row_switch(rec->row, rec->row_desc->kind);
    if(switch_obj == NULL) return;
    lv_obj_set_state(switch_obj, LV_STATE_CHECKED, checked);
    lv_obj_send_event(switch_obj, LV_EVENT_VALUE_CHANGED, NULL);
}

/*---- 多语言：按当前语言重写数据表里的行文字 ----*/
void menu_top_relocalize(void)
{
    for(uint16_t i = 0; i < s_row_count; i++) {
        const menu_row_desc_t * desc = s_rows[i].row_desc;
        if(desc != NULL && (desc->kind == MENU_ROW_SWITCH || desc->kind == MENU_ROW_ENTER_SWITCH)) {
            ui_app_refresh_switch(s_rows[i].row);
            continue;
        }
        if(desc == NULL || desc->item == NULL) continue;

        const char * text = LanguageManager_TranslateUi(s_rows[i].item_source);
        ui_app_apply_label_text(row_item_label(s_rows[i].row, desc->kind), text);
    }
}
