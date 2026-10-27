//
// 播放列表页 —— 数据表
//
// 四张表：
//   kFilterRows  过滤栏（flex row，间距 6）
//   kModeRows    模式按钮（绝对定位，x 由 builder 从右往左排）
//   kPagerRows   分页栏（flex row，间距 20，右下对齐）
//   kColumns     列表表头/数据列宽
//
// 说明：过滤栏各控件的宽度按 Figma 设计稿取值；spacer/separator 的
// flexible=1 表示宽度只做最小占位，实际由 flex 布局吸收多余空间。
//

#include "playback_model.h"

#include <stddef.h>

#include "ui/core/types.h"

/* ---------------- 过滤栏 ---------------- */
/* ALL 83 | 5 | 年 69 | - | 月 54 | - | 日 54 | 5 | 时 54 | : | 分 54 | 5 | Search 114 */
static const pb_row_desc_t kFilterRows[] = {
    { .kind = PB_W_BUTTON, .text = "ALL", .width = 83, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_ALL, .field = PB_FIELD_NONE },

    { .kind = PB_W_SPACER, .width = 5, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_SPIN, .text = NULL, .value = "2025", .width = 69, .height = 35,
      .slot = PB_SLOT_YEAR, .field = PB_FIELD_YEAR },

    { .kind = PB_W_SEPARATOR, .text = "-", .width = 6, .height = 25,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "12", .width = 54, .height = 35,
      .slot = PB_SLOT_MONTH, .field = PB_FIELD_MONTH },

    { .kind = PB_W_SEPARATOR, .text = "-", .width = 6, .height = 25,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "30", .width = 54, .height = 35,
      .slot = PB_SLOT_DAY, .field = PB_FIELD_DAY },

    { .kind = PB_W_SPACER, .width = 5, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_SPIN, .value = "12", .width = 54, .height = 35,
      .slot = PB_SLOT_HOUR, .field = PB_FIELD_HOUR },

    { .kind = PB_W_SEPARATOR, .text = ":", .width = 4, .height = 25,
      .slot = PB_SLOT_NONE },

    { .kind = PB_W_SPIN, .value = "00", .width = 54, .height = 35,
      .slot = PB_SLOT_MINUTE, .field = PB_FIELD_MINUTE },

    { .kind = PB_W_SPACER, .width = 5, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE, .flexible = 1 },

    { .kind = PB_W_BUTTON, .text = "Search", .width = 114, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_SEARCH, .field = PB_FIELD_NONE },
};

static const pb_group_desc_t kFilterGroup = {
    .rows = kFilterRows,
    .count = (uint16_t)(sizeof(kFilterRows) / sizeof(kFilterRows[0])),
};

/* ---------------- 模式按钮 ---------------- */
/* Preview Mode 193、Delete Mode 176；间距由 builder 统一给（44） */
static const pb_row_desc_t kModeRows[] = {
    { .kind = PB_W_BUTTON, .text = "Preview Mode", .width = 193, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_MODE_PLAY },
    { .kind = PB_W_BUTTON, .text = "Delete Mode", .width = 176, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_MODE_DELETE },
};

static const pb_group_desc_t kModeGroup = {
    .rows = kModeRows,
    .count = (uint16_t)(sizeof(kModeRows) / sizeof(kModeRows[0])),
};

/* ---------------- 分页栏 ---------------- */
/* Back 125 | Previous 124 | 指示器 53 | Next 86，间距 20 */
static const pb_row_desc_t kPagerRows[] = {
    { .kind = PB_W_BUTTON, .text = "Back", .width = 125, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "Previous", .width = 124, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "1/1", .width = 53, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
    { .kind = PB_W_BUTTON, .text = "Next", .width = 86, .height = PB_ROW_BTN_H,
      .slot = PB_SLOT_NONE },
};

static const pb_group_desc_t kPagerGroup = {
    .rows = kPagerRows,
    .count = (uint16_t)(sizeof(kPagerRows) / sizeof(kPagerRows[0])),
};

/* ---------------- 列表列 ---------------- */
static const pb_column_desc_t kColumns[] = {
    { .title = "Name", .width = 395, .is_medium = 1 },
    { .title = "Size", .width = 254, .is_medium = 1 },
    { .title = "Duration", .width = 300, .is_medium = 1 },
    { .title = "Time", .width = 281, .is_medium = 1 },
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
