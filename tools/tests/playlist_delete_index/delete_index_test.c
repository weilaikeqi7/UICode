#include <stdio.h>
#include "playlist_paging.h"

typedef struct {
    int32_t page;
    uint32_t rows;
    uint32_t items;
    int32_t exp_page;
    ROE_U32 exp_index;
    const char * why;
} Case;

int main(void)
{
    static const Case cases[] = {
        { 1, 12, 1,  1,  0U, "第 1 页删唯一一条：页码不动，序号 0（旧码会算成 -rows 回绕）" },
        { 2, 12, 1,  1,  0U, "第 2 页删唯一一条：退回第 1 页" },
        { 2, 12, 0,  1,  0U, "空列表重取：退回第 1 页" },
        { 0, 12, 0,  0,  0U, "页码 0：不得产生负序号" },
        { 3, 12, 5,  3, 24U, "本页还有多条：页码与序号不变" },
        { 5, 10, 12, 5, 40U, "满页：序号 = (page-1)*rows" },
        { 4, 12, 2,  4, 36U, "两条：不退页" },
    };

    int failed = 0;
    for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        int32_t page = cases[i].page;
        ROE_U32 index = playlist_delete_start_index(cases[i].page, cases[i].rows, cases[i].items, &page);
        if(page != cases[i].exp_page || index != cases[i].exp_index) {
            printf("FAIL [%zu] page=%d rows=%u items=%u -> page=%d index=%u, want page=%d index=%u (%s)\n",
                   i, (int)cases[i].page, (unsigned)cases[i].rows, (unsigned)cases[i].items,
                   (int)page, (unsigned)index,
                   (int)cases[i].exp_page, (unsigned)cases[i].exp_index, cases[i].why);
            failed++;
        }
    }

    ROE_U32 no_out = playlist_delete_start_index(2, 12, 1, NULL);
    if(no_out != 0U) {
        printf("FAIL page_io=NULL: index=%u, want 0\n", (unsigned)no_out);
        failed++;
    }

    if(failed != 0) {
        printf("playlist_delete_index: %d case(s) failed\n", failed);
        return 1;
    }
    printf("playlist_delete_index: %zu cases + null-out ok\n", sizeof(cases) / sizeof(cases[0]));
    return 0;
}
