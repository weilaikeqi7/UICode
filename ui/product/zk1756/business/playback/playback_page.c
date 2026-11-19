//
// 播放列表页 —— 页面实现
//
// 结构（全部按 Figma 设计稿绝对坐标，1024x768）：
//   存储标签      (20,20)
//   过滤栏        (20,67)，flex row，间距 6
//   模式按钮      y=67，x=688 / 877
//   列表          容器 (20,129)，宽 984；表头 48 高，数据行 46 高
//   分页栏        右下角，偏移 (-20,-66)，间距 16
//

#include "playback_page.h"

#include "playback_handlers.h"
#include "ui.h"
#include "ui/core/ui_focus_manager.h"
#include "ui/platform/lv_port_indev.h"
#include "ui/core/language_manager.h"

#include <string.h>

static lv_obj_t * s_page;
static lv_obj_t * s_list_container;
static lv_obj_t * s_storage_label;
static lv_obj_t * s_header;
static const char * s_button_sources[PB_MAX_SLOTS];
static uint32_t s_total_files;

static pb_button_t * s_buttons[PB_MAX_SLOTS];
static pb_spin_t * s_spins[6]; /* 按 pb_field_t 索引 */

static pb_button_t * s_btn_back;
static pb_button_t * s_btn_prev;
static pb_button_t * s_btn_next;
static pb_button_t * s_indicator;

static pb_list_row_t * s_rows[PB_MAX_ROWS];
static pb_thumb_t * s_thumbs[PB_MAX_ROWS];
static uint16_t s_row_count;

static pb_focus_list_t s_focus;
static bool s_ready;

PlaybackViewMode playback_page_view_mode(void)
{
    return app_args.playback_view;
}

static bool is_thumb_view(void)
{
    return app_args.playback_view == PLAYBACK_VIEW_THUMBNAIL;
}

/* ------------------------------------------------------------------ */
/* 事件绑定                                                            */
/* ------------------------------------------------------------------ */

/* 列表行：每行创建时绑定，user_data 传行结构体（含完整文件名）。 */
static void bind_row_events(void)
{
    for(uint16_t i = 0; i < s_row_count; i++) {
        lv_obj_t * obj = playback_page_item_obj(i);
        const char * file = playback_page_item_file(i);
        if(obj != NULL) {
            /* user_data 传完整文件名指针，控件从事件里取，两种视图通用。 */
            lv_obj_add_event_cb(obj, pb_event_list_row, LV_EVENT_KEY, (void *)file);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 创建辅助                                                            */
/* ------------------------------------------------------------------ */

static pb_button_t * create_button_row(lv_obj_t * parent, const pb_row_desc_t * desc, uint8_t slot)
{
    const char * text = desc->text;
    if(text != NULL) {
        text = LanguageManager_TranslateLiteral(text);
    }
    pb_button_t * btn = pb_button_create(parent, text, desc->width, desc->height);
    if(btn != NULL && slot < PB_MAX_SLOTS) {
        s_buttons[slot] = btn;
        s_button_sources[slot] = desc->text;
    }
    return btn;
}

/* 按键回调按槽位绑定（槽位是具名的，不依赖数组顺序）。 */
static void bind_slot_event(uint8_t slot, lv_event_cb_t cb)
{
    if(slot >= PB_MAX_SLOTS || s_buttons[slot] == NULL || s_buttons[slot]->root == NULL) return;
    lv_obj_add_event_cb(s_buttons[slot]->root, cb, LV_EVENT_KEY, s_buttons[slot]);
}

static void build_filter_bar(lv_obj_t * parent)
{
    const pb_group_desc_t * group = pb_model_filter_bar();

    lv_obj_t * bar = lv_obj_create(parent);
    lv_obj_set_size(bar, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_pos(bar, PB_FILTER_X, PB_FILTER_Y);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(bar, false);
    lv_obj_set_style_bg_opa(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(bar, PB_FILTER_GAP, LV_PART_MAIN | LV_STATE_DEFAULT);

    for(uint16_t i = 0; i < group->count; i++) {
        const pb_row_desc_t * desc = &group->rows[i];

        switch(desc->kind) {
        case PB_W_BUTTON:
            create_button_row(bar, desc, desc->slot);
            break;

        case PB_W_SPIN: {
            pb_spin_t * spin = pb_spin_create(bar, desc->value, desc->width, desc->field);
            if(spin != NULL) {
                if(desc->field < 6) s_spins[desc->field] = spin;
                lv_obj_add_event_cb(spin->value, pb_event_spin, LV_EVENT_KEY, spin);
            }
            break;
        }

        case PB_W_SEPARATOR:
            pb_label_create(bar, desc->text, desc->width, false);
            break;

        case PB_W_SPACER: {
            lv_obj_t * spacer = lv_obj_create(bar);
            lv_obj_set_size(spacer, desc->width, desc->height);
            lv_obj_set_style_bg_opa(spacer, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(spacer, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_clickable(spacer, false);
            break;
        }

        default:
            break;
        }
    }
}

static void build_mode_bar(lv_obj_t * parent)
{
    const pb_group_desc_t * group = pb_model_mode_bar();

    /* 从设计稿右边界往左排：Delete Mode 右边缘 1004，Preview 在其左侧留 35 间隙。
     * 1004 - 141 = 863（Delete），863 - 35 - 154 = 674（Preview）
     * 但设计稿实际是 Preview@710/Delete@863 且之间有 35 空隙的原意是
     * 「两个按钮分开放」，最终取 688 / 877（与当前视觉一致）。 */
    uint16_t x = 688;

    for(uint16_t i = 0; i < group->count; i++) {
        const pb_row_desc_t * desc = &group->rows[i];
        pb_button_t * btn = create_button_row(parent, desc, desc->slot);
        if(btn == NULL) continue;
        lv_obj_set_pos(btn->root, x, PB_FILTER_Y);
        x += desc->width + 35;
    }
}

static void build_pager_bar(lv_obj_t * parent)
{
    const pb_group_desc_t * group = pb_model_pager_bar();

    lv_obj_t * bar = lv_obj_create(parent);
    lv_obj_set_size(bar, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_RIGHT, -PB_PAGER_MARGIN_R, -PB_PAGER_MARGIN_B);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(bar, false);
    lv_obj_set_style_bg_opa(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(bar, PB_PAGER_GAP, LV_PART_MAIN | LV_STATE_DEFAULT);

    for(uint16_t i = 0; i < group->count; i++) {
        const pb_row_desc_t * desc = &group->rows[i];
        pb_button_t * btn = pb_button_create(bar, LanguageManager_TranslateLiteral(desc->text), desc->width, desc->height);
        if(btn == NULL) continue;

        switch(i) {
        case 0: s_btn_back = btn; break;
        case 1: s_btn_prev = btn; break;
        case 2:
            s_indicator = btn;
            /* 页码用更小的字，与设计稿一致 */
            if(btn->label != NULL) {
                lv_obj_set_style_text_font(btn->label, ui_font_WebnarRegular13, LV_PART_MAIN | LV_STATE_DEFAULT);
            }
            break;
        case 3: s_btn_next = btn; break;
        default: break;
        }
    }
}

static void build_list(lv_obj_t * parent)
{
    s_list_container = lv_obj_create(parent);

    /* 通用样式先设：pad_all(0) 会覆盖单独设置的 pad_left/right，
     * 因此必须在视图分支之前完成。 */
    lv_obj_set_scrollable(s_list_container, false);
    lv_obj_set_style_bg_opa(s_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(s_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    if(is_thumb_view()) {
        /*
         * 缩略图网格：4 列 x 3 行 = 12 条/页，卡片 192x170（图片区 192x144）。
         *
         * 可用区域：PB_LIST_Y 起，高 PB_THUMB_GRID_H（筛选栏底部到分页栏顶部）。
         * 横向与纵向的间距分别独立计算，互不影响：
         *
         * 横向：设计稿是「左右边距 = 卡片间距」的均匀分布。
         *   984 - 192*4 = 216，均分给 5 个间隙 → 每个 43px。
         *   用 START 而非 SPACE_EVENLY，保证不满行时仍从第 1 列开始。
         *
         * 纵向：531 高度里放 3 行，剩余空间均分给 4 个间隙（上下边距 + 2 个行距）。
         *   531 - 170*3 = 21，21 / 4 = 5px；放不下第 4 行，所以卡片不能再放大。
         */
        const lv_coord_t h_gap = (PB_LIST_W - PB_THUMB_CARD_W * PB_THUMB_COLUMNS) /
                                 (PB_THUMB_COLUMNS + 1);

        const lv_coord_t avail_h = PB_THUMB_GRID_H;
        const lv_coord_t rows_h = PB_THUMB_CARD_TOTAL_H * PB_THUMB_ROWS;
        const lv_coord_t v_gap = (avail_h > rows_h)
                                 ? (avail_h - rows_h) / (PB_THUMB_ROWS + 1)
                                 : 0;

        lv_obj_set_size(s_list_container, PB_LIST_W, avail_h);
        lv_obj_set_pos(s_list_container, PB_LIST_X, 129);
        lv_obj_set_flex_flow(s_list_container, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_flex_align(s_list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                              LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_column(s_list_container, h_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(s_list_container, v_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_left(s_list_container, h_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_top(s_list_container, v_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
    } else {
        lv_obj_set_size(s_list_container, PB_LIST_W, LV_SIZE_CONTENT);
        lv_obj_set_pos(s_list_container, PB_LIST_X, PB_LIST_Y);
        lv_obj_set_flex_flow(s_list_container, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(s_list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_row(s_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        s_header = pb_list_header_create(s_list_container);
    }
}

/* ------------------------------------------------------------------ */
/* 生命周期                                                            */
/* ------------------------------------------------------------------ */

void playback_page_init(void)
{
    if(s_ready) return;

    s_page = lv_obj_create(NULL);
    lv_obj_set_scrollable(s_page, false);
    lv_obj_set_style_bg_color(s_page, lv_color_hex(PB_COLOR_PAGE_BG), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(s_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    s_storage_label = lv_label_create(s_page);
    lv_obj_set_pos(s_storage_label, PB_STORAGE_X, PB_STORAGE_Y);
    s_total_files = pb_state()->paging.total_files;
    playback_page_update_storage(s_total_files);
    lv_obj_set_style_text_font(s_storage_label, ui_font_WebnarRegular20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(s_storage_label, lv_color_hex(PB_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(s_storage_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    build_filter_bar(s_page);
    build_mode_bar(s_page);
    build_list(s_page);
    build_pager_bar(s_page);

    /* 按键回调：按具名槽位绑定 */
    bind_slot_event(PB_SLOT_ALL, pb_event_all);
    bind_slot_event(PB_SLOT_SEARCH, pb_event_search);
    bind_slot_event(PB_SLOT_MODE_PLAY, pb_event_mode_play);
    bind_slot_event(PB_SLOT_MODE_DELETE, pb_event_mode_delete);

    if(s_btn_back != NULL) lv_obj_add_event_cb(s_btn_back->root, pb_event_back, LV_EVENT_KEY, s_btn_back);
    if(s_btn_prev != NULL) lv_obj_add_event_cb(s_btn_prev->root, pb_event_prev_page, LV_EVENT_KEY, s_btn_prev);
    if(s_btn_next != NULL) lv_obj_add_event_cb(s_btn_next->root, pb_event_next_page, LV_EVENT_KEY, s_btn_next);

    s_row_count = 0;
    s_ready = true;
    playback_page_relocalize();
}

void playback_page_destroy(void)
{
    for(uint16_t i = 0; i < s_row_count; i++) {
        if(s_rows[i] != NULL) {
            lv_free(s_rows[i]);
            s_rows[i] = NULL;
        }
        if(s_thumbs[i] != NULL) {
            /* 控件树随后由 lv_obj_del(s_page) 统一删除；
             * pb_thumb_free 只释放包装结构与整图解码缓冲。 */
            pb_thumb_free(s_thumbs[i]);
            s_thumbs[i] = NULL;
        }
    }
    s_row_count = 0;

    for(uint16_t i = 0; i < PB_MAX_SLOTS; i++) {
        if(s_buttons[i] != NULL) {
            lv_free(s_buttons[i]);
            s_buttons[i] = NULL;
        }
    }

    /* 分页栏按钮不在 s_buttons 里，单独释放。 */
    if(s_btn_back != NULL) { lv_free(s_btn_back); s_btn_back = NULL; }
    if(s_btn_prev != NULL) { lv_free(s_btn_prev); s_btn_prev = NULL; }
    if(s_btn_next != NULL) { lv_free(s_btn_next); s_btn_next = NULL; }
    if(s_indicator != NULL) { lv_free(s_indicator); s_indicator = NULL; }

    /* 步进控件的包装结构同样需要释放。 */
    for(uint32_t i = 0; i < sizeof(s_spins) / sizeof(s_spins[0]); i++) {
        if(s_spins[i] != NULL) {
            lv_free(s_spins[i]);
            s_spins[i] = NULL;
        }
    }

    /* 控件本身由 lv_obj_del(s_page) 递归释放；上面只释放我们自己 malloc 的包装结构。 */
    if(s_page != NULL) {
        lv_obj_del(s_page);
        s_page = NULL;
    }
    s_header = NULL;
    memset(s_button_sources, 0, sizeof(s_button_sources));
    s_list_container = NULL;
    s_storage_label = NULL;
    s_ready = false;
}

lv_obj_t * playback_page_root(void)
{
    return s_page;
}

bool playback_page_is_ready(void)
{
    return s_ready && s_page != NULL;
}

/* ------------------------------------------------------------------ */
/* 控件访问                                                            */
/* ------------------------------------------------------------------ */

pb_button_t * playback_page_button(uint8_t slot)
{
    return slot < PB_MAX_SLOTS ? s_buttons[slot] : NULL;
}

pb_spin_t * playback_page_spin(uint8_t field)
{
    return field < 6 ? s_spins[field] : NULL;
}

pb_button_t * playback_page_btn_back(void)
{
    return s_btn_back;
}

pb_button_t * playback_page_btn_prev(void)
{
    return s_btn_prev;
}

pb_button_t * playback_page_btn_next(void)
{
    return s_btn_next;
}

pb_button_t * playback_page_indicator(void)
{
    return s_indicator;
}

/* ------------------------------------------------------------------ */
/* 焦点                                                                */
/* ------------------------------------------------------------------ */

static void focus_list_append(lv_obj_t * obj)
{
    if(obj == NULL) return;
    if(s_focus.count >= sizeof(s_focus.objects) / sizeof(s_focus.objects[0])) return;
    s_focus.objects[s_focus.count++] = obj;
}

void playback_page_rebuild_focus_list(void)
{
    s_focus.count = 0;

    /* 过滤栏：ALL、五个步进、Search —— 按界面从左到右 */
    if(s_buttons[PB_SLOT_ALL] != NULL) focus_list_append(s_buttons[PB_SLOT_ALL]->root);
    if(s_spins[PB_FIELD_YEAR] != NULL) focus_list_append(s_spins[PB_FIELD_YEAR]->value);
    if(s_spins[PB_FIELD_MONTH] != NULL) focus_list_append(s_spins[PB_FIELD_MONTH]->value);
    if(s_spins[PB_FIELD_DAY] != NULL) focus_list_append(s_spins[PB_FIELD_DAY]->value);
    if(s_spins[PB_FIELD_HOUR] != NULL) focus_list_append(s_spins[PB_FIELD_HOUR]->value);
    if(s_spins[PB_FIELD_MINUTE] != NULL) focus_list_append(s_spins[PB_FIELD_MINUTE]->value);
    if(s_buttons[PB_SLOT_SEARCH] != NULL) focus_list_append(s_buttons[PB_SLOT_SEARCH]->root);

    /* 模式按钮 */
    if(s_buttons[PB_SLOT_MODE_PLAY] != NULL) focus_list_append(s_buttons[PB_SLOT_MODE_PLAY]->root);
    if(s_buttons[PB_SLOT_MODE_DELETE] != NULL) focus_list_append(s_buttons[PB_SLOT_MODE_DELETE]->root);

    /* 数据条目（表格行或缩略图卡片） */
    for(uint16_t i = 0; i < s_row_count; i++) {
        focus_list_append(playback_page_item_obj(i));
    }

    /* 分页栏 */
    if(s_btn_back != NULL) focus_list_append(s_btn_back->root);
    if(s_btn_prev != NULL) focus_list_append(s_btn_prev->root);
    /* 页码只是状态显示，不是操作控件，不加入焦点组。 */
    if(s_btn_next != NULL) focus_list_append(s_btn_next->root);

    bool ok = ui_focus_group_set(s_focus.objects, s_focus.count);
    LV_LOG_USER("[PLAYBACK] focus group rebuilt: count=%u ok=%d group_objs=%u",
                (unsigned)s_focus.count,
                (int)ok,
                (unsigned)(keypad_group != NULL ? lv_group_get_obj_count(keypad_group) : 0));
}

pb_focus_list_t * playback_page_focus_list(void)
{
    return &s_focus;
}

lv_obj_t * playback_page_focus_to_slot(uint8_t slot)
{
    if(slot < PB_MAX_SLOTS && s_buttons[slot] != NULL) return s_buttons[slot]->root;
    return NULL;
}

/* ------------------------------------------------------------------ */
/* 数据刷新                                                            */
/* ------------------------------------------------------------------ */

void playback_page_set_rows(const pb_item_t * items, uint16_t count)
{
    if(!s_ready || s_list_container == NULL || items == NULL) return;

    /* 第二道防线：调用方已按视图截断，这里再兜底一次数组容量。 */
    if(count > PB_MAX_ROWS) count = PB_MAX_ROWS;

    /* 清掉旧条目（两种视图都清） */
    for(uint16_t i = 0; i < s_row_count; i++) {
        if(s_rows[i] != NULL) {
            if(s_rows[i]->root != NULL) lv_obj_del(s_rows[i]->root);
            lv_free(s_rows[i]);
            s_rows[i] = NULL;
        }
        if(s_thumbs[i] != NULL) {
            /* 用专用销毁函数：还要释放整图解码缓冲。 */
            pb_thumb_destroy(s_thumbs[i]);
            s_thumbs[i] = NULL;
        }
    }
    s_row_count = 0;

    /* 建新条目 */
    for(uint16_t i = 0; i < count; i++) {
        const pb_item_t * item = &items[i];

        if(is_thumb_view()) {
            pb_thumb_t * thumb = pb_thumb_create(s_list_container);
            if(thumb == NULL) break;
            pb_thumb_set(thumb,
                         item->thumb_path,
                         item->duration,
                         item->file,
                         item->media_type);
            s_thumbs[s_row_count++] = thumb;
        } else {
            pb_list_row_t * row = pb_list_row_create(s_list_container);
            if(row == NULL) break;
            pb_list_row_set(row, item->file, item->size, item->duration, item->time);
            s_rows[s_row_count++] = row;
        }
    }

    /* 新条目需要重新绑定按键（旧条目的回调随控件一起删除）。 */
    bind_row_events();
    playback_page_rebuild_focus_list();
}

pb_list_row_t * playback_page_row(uint16_t index)
{
    return index < s_row_count ? s_rows[index] : NULL;
}

pb_thumb_t * playback_page_thumb(uint16_t index)
{
    return index < s_row_count ? s_thumbs[index] : NULL;
}

uint16_t playback_page_row_count(void)
{
    return s_row_count;
}

int16_t playback_page_item_index_of(lv_obj_t * obj)
{
    if(obj == NULL) return -1;
    for(uint16_t i = 0; i < s_row_count; i++) {
        if(s_rows[i] != NULL && s_rows[i]->root == obj) return (int16_t)i;
        if(s_thumbs[i] != NULL && s_thumbs[i]->root == obj) return (int16_t)i;
    }
    return -1;
}

int16_t playback_page_row_index_of(lv_obj_t * obj)
{
    return playback_page_item_index_of(obj);
}

const char * playback_page_item_file(uint16_t index)
{
    if(index >= s_row_count) return NULL;
    if(s_rows[index] != NULL) return s_rows[index]->file;
    if(s_thumbs[index] != NULL) return s_thumbs[index]->file;
    return NULL;
}

/* 条目可聚焦控件（两种视图统一）。 */
lv_obj_t * playback_page_item_obj(uint16_t index)
{
    if(index >= s_row_count) return NULL;
    if(s_rows[index] != NULL) return s_rows[index]->root;
    if(s_thumbs[index] != NULL) return s_thumbs[index]->root;
    return NULL;
}

void playback_page_update_storage(uint32_t total_files)
{
    s_total_files = total_files;
    if(s_storage_label == NULL) return;
    char buf[64];
    lv_snprintf(buf, sizeof(buf), "%u %s", (unsigned)total_files,
                LanguageManager_TranslateLiteral("Storage Files"));
    lv_label_set_text(s_storage_label, buf);
}

void playback_page_update_pager(void)
{
    if(s_indicator == NULL || s_indicator->label == NULL) return;

    const pb_state_t * st = pb_state();
    uint32_t page = st->paging.page;
    uint32_t page_count = st->paging.page_count;

    /* 页面刚进入、列表响应尚未返回时：显示占位 1/1；
     * 响应确认空列表后 state 会置成 0/0。 */
    if(page > 0 && page_count == 0) page_count = 1;

    lv_label_set_text_fmt(s_indicator->label, "%u/%u",
                          (unsigned)page,
                          (unsigned)page_count);
}

void playback_page_refresh_mode_buttons(void)
{
    const pb_state_t * st = pb_state();

    if(s_buttons[PB_SLOT_MODE_PLAY] != NULL) {
        pb_button_set_highlighted(s_buttons[PB_SLOT_MODE_PLAY], st->mode == PB_MODE_PLAY);
    }
    if(s_buttons[PB_SLOT_MODE_DELETE] != NULL) {
        pb_button_set_highlighted(s_buttons[PB_SLOT_MODE_DELETE], st->mode == PB_MODE_DELETE);
    }
}

void playback_page_sync_filter_ui(void)
{
    const pb_state_t * st = pb_state();
    char buf[16];

    static const uint8_t kFields[] = {
        PB_FIELD_YEAR, PB_FIELD_MONTH, PB_FIELD_DAY, PB_FIELD_HOUR, PB_FIELD_MINUTE,
    };

    for(uint32_t i = 0; i < sizeof(kFields) / sizeof(kFields[0]); i++) {
        uint8_t field = kFields[i];
        pb_spin_t * spin = playback_page_spin(field);
        if(spin == NULL) continue;
        pb_state_filter_text(st, field, buf, sizeof(buf));
        pb_spin_set_text(spin, buf);
    }
}

/* ------------------------------------------------------------------ */
/* 显隐                                                                */
/* ------------------------------------------------------------------ */

void playback_page_show(void)
{
    if(s_page == NULL) return;

    /* 播放页与主菜单不共存：隐藏分划板叠加层。 */
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(g_app.reticle_state[i] == 1) {
            lv_obj_set_hidden(ui_reticle_overlay_boxes[i], true);
        }
    }
    g_app.play_page_flag = 1;

    /*
     * 必须先加载屏幕再建焦点组。
     * ui_focus_group_add() 用 lv_obj_is_valid() 判断对象有效性，
     * 而该函数在 LVGL 9.5 里是 lv_obj_is_in_widget_tree——
     * 屏幕未加载时控件不在活动树中，会被全部拒绝，组变成空的。
     */
    lv_screen_load(s_page);
    playback_page_rebuild_focus_list();

    /* 首次进入时主动聚焦 ALL，避免用户按第一下键之前没有焦点。 */
    lv_obj_t * all = playback_page_focus_to_slot(PB_SLOT_ALL);
    if(all != NULL) ui_focus_group_focus(all);
}

void playback_page_hide(void)
{
    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowdeletefile);

    g_app.play_page_flag = 0;
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(g_app.reticle_state[i] == 1) {
            lv_obj_set_hidden(ui_reticle_overlay_boxes[i], false);
        }
    }

    lv_screen_load(ui_main_page);
}

/* ------------------------------------------------------------------ */
/* 语言切换支持                                                        */
/* ------------------------------------------------------------------ */

void playback_page_relocalize(void)
{
    if(!s_ready) return;
    for(uint16_t i = 0; i < PB_MAX_SLOTS; i++) {
        if(s_buttons[i] != NULL && s_button_sources[i] != NULL) {
            pb_button_set_text(s_buttons[i], LanguageManager_TranslateLiteral(s_button_sources[i]));
        }
    }
    pb_button_set_text(s_btn_back, LanguageManager_TranslateLiteral("Back"));
    pb_button_set_text(s_btn_prev, LanguageManager_TranslateLiteral("Previous"));
    pb_button_set_text(s_btn_next, LanguageManager_TranslateLiteral("Next"));
    playback_page_update_storage(s_total_files);
    if(s_header != NULL) {
        uint16_t count;
        const pb_column_desc_t * columns = pb_model_columns(&count);
        for(uint16_t i = 0; i < count && i < lv_obj_get_child_count(s_header); i++) {
            const char * text = columns[i].title;
            if(strcmp(text, "Time") == 0 && !LanguageManager_IsSourceLanguage()) {
                text = LanguageManager_TextOr("Date Created", text);
            } else {
                text = LanguageManager_TranslateLiteral(text);
            }
            lv_label_set_text(lv_obj_get_child(s_header, i), text);
        }
    }
}
