//
// 播放列表页 —— 数据表
//
// 四张表：
//   kFilterRows  过滤栏（flex row，间距 6）
//   kModeRows    模式按钮（绝对定位，x 由 builder 从右往左排）
//   kPagerRows   分页栏（flex row，间距 16，右下对齐）
//   kColumns     列表表头/数据列宽
//
// 说明：过滤栏各控件的宽度按 Figma 设计稿取值；spacer/separator 的
// flexible=1 表示宽度只做最小占位，实际由 flex 布局吸收多余空间。
//

#include "playback_model.h"

#include <stddef.h>

#include "ui/core/types.h"

/* ---------------- 过滤栏 ---------------- */
/* ALL 66 | 4 | 年 55 | - | 月 43 | - | 日 43 | 4 | 时 43 | : | 分 43 | 4 | Search 91 */
static const pb_row_desc_t kFilterRows[] = {
    { .kind = PB_W_BUTTON, .text = "ALL", .width = 66, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_ALL, .field = PB_FIELD_NONE },

    { .kind = PB_W_SPACER, .width = 4, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_SPIN, .text = NULL, .value = "2025", .width = 55, .height = 28,
      .slot = PB_SLOT_YEAR, .field = PB_FIELD_YEAR },

    { .kind = PB_W_SEPARATOR, .text = "-", .width = 5, .height = 20,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "12", .width = 43, .height = 28,
      .slot = PB_SLOT_MONTH, .field = PB_FIELD_MONTH },

    { .kind = PB_W_SEPARATOR, .text = "-", .width = 5, .height = 20,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "30", .width = 43, .height = 28,
      .slot = PB_SLOT_DAY, .field = PB_FIELD_DAY },

    { .kind = PB_W_SPACER, .width = 4, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_SPIN, .value = "12", .width = 43, .height = 28,
      .slot = PB_SLOT_HOUR, .field = PB_FIELD_HOUR },

    { .kind = PB_W_SEPARATOR, .text = ":", .width = 3, .height = 20,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "00", .width = 43, .height = 28,
      .slot = PB_SLOT_MINUTE, .field = PB_FIELD_MINUTE },

    { .kind = PB_W_SPACER, .width = 4, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_BUTTON, .text = "Search", .width = 91, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_SEARCH, .field = PB_FIELD_NONE },
};

static const pb_group_desc_t kFilterGroup = {
    .rows = kFilterRows,
    .count = (uint16_t)(sizeof(kFilterRows) / sizeof(kFilterRows[0])),
};

/* ---------------- 模式按钮 ---------------- */
/* Preview Mode 154、Delete Mode 141；间距由 builder 统一给（35） */
static const pb_row_desc_t kModeRows[] = {
    { .kind = PB_W_BUTTON, .text = "Preview Mode", .width = 154, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_MODE_PLAY },
    { .kind = PB_W_BUTTON, .text = "Delete Mode", .width = 141, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_MODE_DELETE },
};

static const pb_group_desc_t kModeGroup = {
    .rows = kModeRows,
    .count = (uint16_t)(sizeof(kModeRows) / sizeof(kModeRows[0])),
};

/* ---------------- 分页栏 ---------------- */
/* Back 100 | Previous 99 | 指示器 42 | Next 69，间距 16 */
static const pb_row_desc_t kPagerRows[] = {
    { .kind = PB_W_BUTTON, .text = "Back", .width = 100, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "Previous", .width = 99, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "1/1", .width = 42, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "Next", .width = 69, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
};

static const pb_group_desc_t kPagerGroup = {
    .rows = kPagerRows,
    .count = (uint16_t)(sizeof(kPagerRows) / sizeof(kPagerRows[0])),
};

/* ---------------- 列表列 ---------------- */
static const pb_column_desc_t kColumns[] = {
    { .title = "Name", .width = 316, .is_medium = 1 },
    { .title = "Size", .width = 203, .is_medium = 1 },
    { .title = "Duration", .width = 240, .is_medium = 1 },
    { .title = "Time", .width = 225, .is_medium = 1 },
};

const pb_group_desc_t * pb_model_filter_bar(void)
{
    return &kFilterGroup;
}

const pb_group_desc_t * pb_model_mode_bar(void)
{
    return &kModeGroup;
}

const pb_group_desc_t * pb_model_pager_bar(void)
{
    return &kPagerGroup;
}

const pb_column_desc_t * pb_model_columns(uint16_t * count)
{
    if(count != NULL) {
        *count = (uint16_t)(sizeof(kColumns) / sizeof(kColumns[0]));
    }
    return kColumns;
}

const pb_row_desc_t * pb_model_find_by_slot(const pb_group_desc_t * group, uint8_t slot)
{
    if(group == NULL || slot == PB_SLOT_NONE) return NULL;
    for(uint16_t i = 0; i < group->count; i++) {
        if(group->rows[i].slot == slot) return &group->rows[i];
    }
    return NULL;
}

uint16_t pb_model_page_rows(void)
{
    return (app_args.playback_view == PLAYBACK_VIEW_THUMBNAIL) ? PB_THUMB_PAGE_ROWS : PB_TABLE_PAGE_ROWS;
}
