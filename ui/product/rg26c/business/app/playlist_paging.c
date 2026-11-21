#include "playlist_paging.h"

ROE_U32 playlist_delete_start_index(int32_t page, uint32_t rows, uint32_t items, int32_t * page_io)
{
    int32_t target = page;

    if(items <= 1U && target > 1) {
        target--;
    }

    int32_t index = (target - 1) * (int32_t)rows;
    if(index < 0) {
        index = 0;
    }

    if(page_io != NULL) {
        *page_io = target;
    }

    return (ROE_U32)index;
}
