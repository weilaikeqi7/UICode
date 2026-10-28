//
// 播放页模拟数据（仅 Windows 模拟器）
//
// 真机上文件列表由主控通过 IPC 下发；模拟器没有对端，播放页始终是空的。
// 这里启动时填入 12 条假记录（4x3 满页），缩略图使用 mock_thumbs/ 下预置的 JPEG
// （尺寸与真机一致：ZK1756 160x120，BS7535 200x150）。
//
// 用 JPEG 而不是运行时生成图片，是为了走与真机完全相同的
// TJPGD 整图解码 + COVER 缩放路径。
//

#if defined(_WIN32)

#include "playback_mock.h"

#include "playback_page.h"
#include "business/playback/model/playback_model.h"

#include "lvgl.h"

#include <stdio.h>

#ifndef UI_SIMULATOR_MOCK_DIR
#error "UI_SIMULATOR_MOCK_DIR must be defined by CMake for the simulator build"
#endif

#define MOCK_COUNT 12

static const char * const kMockDurations[MOCK_COUNT] = {
    "00:01:08", "00:00:42", "00:12:30", "00:00:15", "00:03:57",
    "00:21:04", "00:00:33", "00:07:19", "00:02:46", "00:05:11",
    "00:09:38", "00:00:27",
};

static const char * const kMockDates[MOCK_COUNT] = {
    "2026-10-28 18:05:28", "2026-10-28 17:52:11", "2026-10-27 21:30:44",
    "2026-10-27 09:14:02", "2026-10-26 23:41:37", "2026-10-26 15:08:19",
    "2026-10-25 11:22:56", "2026-10-24 19:47:23", "2026-10-24 08:03:41",
    "2026-10-23 16:31:05", "2026-10-23 07:55:49", "2026-10-22 20:12:30",
};

void playback_mock_enter(void)
{
    static char paths[MOCK_COUNT][512];
    static char names[MOCK_COUNT][64];
    static char sizes[MOCK_COUNT][24];
    pb_item_t items[MOCK_COUNT];

    for(int i = 0; i < MOCK_COUNT; i++) {
        snprintf(names[i], sizeof(names[i]), "mock_%02d.mp4", i + 1);
        snprintf(paths[i], sizeof(paths[i]), "A:%s/mock_%02d.jpg", UI_SIMULATOR_MOCK_DIR, i + 1);
        snprintf(sizes[i], sizeof(sizes[i]), "%d.%02dMB", 1 + i, (i * 17) % 100);

        items[i].file = names[i];
        items[i].size = sizes[i];
        items[i].duration = kMockDurations[i];
        items[i].time = kMockDates[i];
        items[i].thumb_path = paths[i];
        /* 第 2、5 张做成照片，用来核对「照片不显示时长」。 */
        items[i].media_type = (i == 1 || i == 4) ? PB_MEDIA_PHOTO : PB_MEDIA_VIDEO;
    }

    /*
     * 只铺一页数据：表格视图 10 条，缩略图视图 12 条（4x3）。
     * 与真机的 requestCount 一致，避免表格视图塞进 12 行压到分页栏。
     */
    const uint16_t rows_per_page = pb_model_page_rows();
    const uint16_t count = (MOCK_COUNT < rows_per_page) ? MOCK_COUNT : rows_per_page;

    /* 分页条显示 1/1：mock 只提供第一页。 */
    pb_state_t * st = pb_state();
    st->paging.page = 1;
    st->paging.page_count = 1;
    st->paging.total_files = MOCK_COUNT;
    st->paging.item_count = count;

    playback_page_set_rows(items, count);
    playback_page_update_storage(MOCK_COUNT);
    playback_page_update_pager();
    playback_page_show();
}

#endif /* _WIN32 */
