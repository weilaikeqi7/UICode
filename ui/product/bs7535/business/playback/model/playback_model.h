//
// 播放列表页 —— 数据模型
//
// 与 menu 模块的 model 同构：这里只描述「页面由哪些控件组成」，
// 不创建控件、不引用 LVGL 对象、不写事件逻辑。
// 增删/移动一个控件：只改本文件的数据表 + builder 里的 kind 分派。
//
// 布局基准：1280x1024（1024x768 设计稿 ×1.25）
//

#ifndef UI_PLAYBACK_MODEL_H
#define UI_PLAYBACK_MODEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 容量 ---- */

/*
 * 一页最多显示的文件数，两种视图不同：
 *   表格视图    每行一条，沿用协议上限 10 条/页
 *   缩略图视图  4 列 x 3 行 = 12 条/页（4x3 铺满可用区域）
 *
 * PB_MAX_ROWS 是两者上限，用于静态数组容量；
 * 实际每页条数与请求参数按当前视图取 PB_TABLE_PAGE_ROWS / PB_THUMB_PAGE_ROWS。
 */
#define PB_TABLE_PAGE_ROWS 10
#define PB_THUMB_COLUMNS 4
#define PB_THUMB_ROWS 3
#define PB_THUMB_PAGE_ROWS (PB_THUMB_COLUMNS * PB_THUMB_ROWS)
#define PB_MAX_ROWS ((PB_TABLE_PAGE_ROWS > PB_THUMB_PAGE_ROWS) ? PB_TABLE_PAGE_ROWS : PB_THUMB_PAGE_ROWS)

/*
 * 缩略图网格可用高度：筛选栏底部到分页栏顶部（Y161 ~ Y890）。
 * 分页栏顶 = 1024 - margin_b(82) - btn_h(52)。
 */
#define PB_THUMB_GRID_H 729

/*
 * 缩略图卡片尺寸。
 *
 * BS7535 的缩略图源图为 200x150（4:3，即 ZK1756 的 160x120 ×1.25）。
 *   图片区 240x180 正好 4:3，图片区/卡片与 ZK1756 保持 1.25 倍关系
 *   卡片高 = 180 + 文字条 32 = 212
 *
 * 高度校核：3×212 + 4×23 = 728 ≤ 729（网格可用高）
 * 宽度校核：4×240 + 5×54 = 1230（精确铺满）
 * 卡片不能再放大：3 行已经吃满 729 的高度预算。
 */
#define PB_THUMB_CARD_W 240
#define PB_THUMB_CARD_TOTAL_H 212
#define PB_THUMB_CARD_IMG_H 180
#define PB_THUMB_CARD_GAP 20

/* 当前视图每页条数。由 playback_page.c 依据 --playview 决定。 */
uint16_t pb_model_page_rows(void);

/* 文件完整路径/名称缓冲。列表展示会截断，但删除/播放必须用完整名。 */
#define PB_FILE_NAME_MAX 256

/* 固定槽位（过滤栏 + 模式按钮）总数。
 * 必须 >= pb_slot_t 的枚举个数（PB_SLOT_ALL .. PB_SLOT_MODE_DELETE 共 9 个）。 */
#define PB_MAX_SLOTS 9

/* ---- 配色（Figma 设计稿） ---- */
#define PB_COLOR_TEXT 0xFFFFFF
#define PB_COLOR_ACCENT 0x2EEEFC
#define PB_COLOR_PANEL 0x122128
#define PB_COLOR_LINE 0x316671
#define PB_COLOR_PAGE_BG 0x2E2D2F

/* ---- 布局常量（设计稿坐标 ×1.25） ---- */
#define PB_SCREEN_W 1280
#define PB_SCREEN_H 1024

#define PB_STORAGE_X 25
#define PB_STORAGE_Y 25

#define PB_FILTER_X 25
#define PB_FILTER_Y 84
#define PB_FILTER_GAP 8

#define PB_LIST_X 25
#define PB_LIST_Y 161
#define PB_LIST_W 1230
#define PB_HEADER_H 60
#define PB_ROW_H 58

#define PB_PAGER_MARGIN_R 25
#define PB_PAGER_MARGIN_B 82
#define PB_PAGER_GAP 20

#define PB_ROW_BTN_H 52

/* ---- 控件种类：决定用哪个工厂函数 ---- */
typedef enum {
    PB_W_BUTTON,    /* 按钮：深底 + 边框，聚焦青框青字 */
    PB_W_SPIN,      /* 数值步进：数字 + 上下箭头（调整态可见） */
    PB_W_SEPARATOR, /* 静态分隔符 "-" / ":" */
    PB_W_SPACER,    /* 纯占位，不显示内容 */
} pb_widget_kind_t;

/* ---- 具名槽位：取代原来的数组下标 ---- */
typedef enum {
    PB_SLOT_ALL = 0,     /* ALL 按钮 */
    PB_SLOT_YEAR,        /* 年 */
    PB_SLOT_MONTH,       /* 月 */
    PB_SLOT_DAY,         /* 日 */
    PB_SLOT_HOUR,        /* 时 */
    PB_SLOT_MINUTE,      /* 分 */
    PB_SLOT_SEARCH,      /* Search 按钮 */
    PB_SLOT_MODE_PLAY,   /* Preview Mode 按钮 */
    PB_SLOT_MODE_DELETE, /* Delete Mode 按钮 */
    PB_SLOT_NONE = 0xFF, /* 不参与焦点 */
} pb_slot_t;

/* 数值步进对应的过滤字段，替代 switch(current_index)。 */
typedef enum {
    PB_FIELD_NONE = 0,
    PB_FIELD_YEAR,
    PB_FIELD_MONTH,
    PB_FIELD_DAY,
    PB_FIELD_HOUR,
    PB_FIELD_MINUTE,
} pb_field_t;

/* ---- 行描述：一条 = 一个控件 ---- */
typedef struct pb_row_desc {
    pb_widget_kind_t kind;
    const char * text;  /* 按钮/分隔符文字；NULL = 不设 */
    const char * value; /* 步进初值；NULL = 用默认 */
    uint16_t width;
    uint16_t height;
    uint8_t slot;    /* pb_slot_t；PB_SLOT_NONE 表示不参与焦点 */
    uint8_t field;   /* pb_field_t；仅 PB_W_SPIN 有意义 */
    uint8_t flexible; /* 1 = 由布局决定宽度（filter 栏的 spacer/separator） */
    struct pb_row_desc * next; /* 运行期由 builder 填充：同组的下一个控件 */
} pb_row_desc_t;

/* ---- 页描述：一组控件挂到同一个父容器 ---- */
typedef struct {
    const pb_row_desc_t * rows;
    uint16_t count;
} pb_group_desc_t;

/* ---- 列表列 ---- */
typedef struct {
    const char * title;
    uint16_t width;
    uint8_t is_medium; /* 1 = Medium18（表头），0 = Regular18（数据） */
} pb_column_desc_t;

/* ---- 对外查询 ---- */

/* 过滤栏（ALL / 年-月-日 时:分 / Search），9 项，挂 flex row。 */
const pb_group_desc_t * pb_model_filter_bar(void);

/* 模式按钮（Preview Mode / Delete Mode），2 项，绝对定位。 */
const pb_group_desc_t * pb_model_mode_bar(void);

/* 底部分页栏（Back / Previous / 页码 / Next），4 项。 */
const pb_group_desc_t * pb_model_pager_bar(void);

/* 列表四列，宽度之和 = PB_LIST_W。 */
const pb_column_desc_t * pb_model_columns(uint16_t * count);

/* 按 slot 取描述，供事件处理器判断身份。 */
const pb_row_desc_t * pb_model_find_by_slot(const pb_group_desc_t * group, uint8_t slot);

/* 编译期保证槽位数组够大，避免再加槽位时静默越界。 */
_Static_assert(PB_SLOT_MODE_DELETE < PB_MAX_SLOTS, "PB_MAX_SLOTS must cover every pb_slot_t");

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_MODEL_H */
