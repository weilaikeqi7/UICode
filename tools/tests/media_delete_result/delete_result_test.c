#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "lvgl/lvgl.h"

/* lvgl 的日志出口：真实实现要整棵 lvgl，这里留空。 */
void lv_log_add(lv_log_level_t level, const char * file, int line,
                const char * func, const char * format, ...)
{
    (void)level; (void)file; (void)line; (void)func; (void)format;
}

#include "response_types.h"
#include "response_handler.h"
#include "ui/ipc/media_response_port.h"

static int g_deleted;
static int g_played;

static ROE_S32 fake_on_delete(UiResponseDeleteMediaFile * result)
{
    (void)result;
    g_deleted++;
    return ROE_SUCCESS;
}

static ROE_S32 fake_on_play(UiResponsePlayMediaFile * result)
{
    (void)result;
    g_played++;
    return ROE_SUCCESS;
}

int main(void)
{
    static const ui_ipc_media_response_ops_t ops = {
        NULL, fake_on_delete, fake_on_play, NULL
    };
    ui_ipc_media_response_register(&ops);

    int failed = 0;
    UiResponseDeleteMediaFile del;
    UiResponsePlayMediaFile play;
    memset(&del, 0, sizeof(del));
    memset(&play, 0, sizeof(play));

    /* 主控返回失败：产品侧必须不被调用。 */
    del.result = 1U;
    if(UiIpcHandleResponseDeleteMediaFile((ROE_U8 *)&del) == ROE_SUCCESS || g_deleted != 0) {
        printf("FAIL delete result=1: 失败报文被当成成功下发 (calls=%d)\n", g_deleted);
        failed++;
    }

    del.result = 0U;
    if(UiIpcHandleResponseDeleteMediaFile((ROE_U8 *)&del) != ROE_SUCCESS || g_deleted != 1) {
        printf("FAIL delete result=0: 成功报文未下发 (calls=%d)\n", g_deleted);
        failed++;
    }

    play.result = 1U;
    if(UiIpcHandleResponsePlayMediaFile((ROE_U8 *)&play) == ROE_SUCCESS || g_played != 0) {
        printf("FAIL play result=1: 失败报文被当成成功下发 (calls=%d)\n", g_played);
        failed++;
    }

    play.result = 0U;
    if(UiIpcHandleResponsePlayMediaFile((ROE_U8 *)&play) != ROE_SUCCESS || g_played != 1) {
        printf("FAIL play result=0: 成功报文未下发 (calls=%d)\n", g_played);
        failed++;
    }

    if(UiIpcHandleResponseDeleteMediaFile(NULL) == ROE_SUCCESS) {
        printf("FAIL delete NULL: 空报文返回成功\n");
        failed++;
    }

    if(failed != 0) {
        printf("media_delete_result: %d check(s) failed\n", failed);
        return 1;
    }
    printf("media_delete_result: delete/play 结果校验 ok\n");
    return 0;
}
