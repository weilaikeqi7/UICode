/*
 * Layer 3b 模拟器专用：控制面 op 实现。
 * 回复正文一律 JSON；GEO_DUMP 用静态 512KB 缓冲，避免在 LVGL 线程栈上开大数组。
 */
#include "ui/app/sim_host_control.h"

#include "ui/app/sim_host_bridge.h"
#include "ui/app/sim_geo_dump.h"
#include "ui/base/build_info.h"
#include "ui/base/log.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/protocol.h"

#include <stdio.h>
#include <string.h>

#define SIM_GEO_JSON_BYTES (512U * 1024U)

static char s_geo_buf[SIM_GEO_JSON_BYTES];
static char s_state_buf[32U * 1024U];

static const char * (*s_state_fn)(char * buf, size_t cap);

void ui_sim_host_control_set_state_fn(const char * (*fn)(char * buf, size_t cap))
{
    s_state_fn = fn;
}

static void reply_text(uint16_t op, uint32_t seq, int n)
{
    if(n < 0) {
        ui_sim_host_bridge_reply_error(op, seq, "format failed");
        return;
    }
    ui_sim_host_bridge_reply(op, seq, s_geo_buf, (size_t)n);
}

static void handle_hello(uint16_t op, uint32_t seq)
{
    const ui_product_descriptor_t * desc = ui_sim_host_bridge_descriptor();
    const ui_app_args_t * args = ui_sim_host_bridge_args();
    const char * product = (desc != NULL && desc->id != NULL) ? desc->id : "unknown";
    const char * display = (desc != NULL && desc->display_name != NULL) ? desc->display_name : "unknown";
    const char * build = ui_build_time() != NULL ? ui_build_time() : "unknown";
    int n = snprintf(s_geo_buf, sizeof(s_geo_buf),
        "{\"ok\":true,\"role\":\"sim\",\"product\":\"%s\",\"display_name\":\"%s\","
        "\"canvas_w\":%d,\"canvas_h\":%d,\"fb_w\":%d,\"fb_h\":%d,"
        "\"language\":%d,\"build_time\":\"%s\","
        "\"geo\":true,\"state\":%s,"
        "\"msg_version\":%d,\"max_data_len\":%u,"
        "\"tx_drop\":%u,\"rx_reject\":%u}",
        product, display,
        args != NULL ? args->canvas_w : 0, args != NULL ? args->canvas_h : 0,
        args != NULL ? args->fb_w : 0, args != NULL ? args->fb_h : 0,
        args != NULL ? args->language_index : 0, build,
        s_state_fn != NULL ? "true" : "false",
        (int)UI_IPC_MESSAGE_VERSION, (unsigned)MAX_ROE_IPC_DATA_LENGTH,
        ui_sim_host_bridge_tx_drop_count(), ui_sim_host_bridge_rx_reject_count());
    reply_text(op, seq, n);
}

static void handle_geo(uint16_t op, uint32_t seq)
{
    size_t len = ui_sim_geo_dump_json(s_geo_buf, sizeof(s_geo_buf));
    if(len == 0U) {
        ui_sim_host_bridge_reply_error(op, seq, "geo dump failed");
        return;
    }
    ui_sim_host_bridge_reply(op, seq, s_geo_buf, len);
}

static void handle_state(uint16_t op, uint32_t seq)
{
    if(s_state_fn == NULL) {
        const ui_product_descriptor_t * desc = ui_sim_host_bridge_descriptor();
        const ui_sim_hooks_t * hooks = desc != NULL ? desc->sim_hooks : NULL;
        if(hooks != NULL && hooks->state_json != NULL) s_state_fn = hooks->state_json;
    }
    if(s_state_fn == NULL) {
        ui_sim_host_bridge_reply_error(op, seq, "no state hook");
        return;
    }
    const char * text = s_state_fn(s_state_buf, sizeof(s_state_buf));
    if(text == NULL) {
        ui_sim_host_bridge_reply_error(op, seq, "state hook returned null");
        return;
    }
    ui_sim_host_bridge_reply(op, seq, text, strlen(text));
}

static void handle_ping(uint16_t op, uint32_t seq)
{
    int n = snprintf(s_geo_buf, sizeof(s_geo_buf),
                     "{\"ok\":true,\"pong\":%lu,\"port\":%d}",
                     (unsigned long)seq, ui_sim_host_bridge_port());
    reply_text(op, seq, n);
}

void ui_sim_host_control_handle(uint16_t op, uint32_t seq, const uint8_t * payload, uint32_t len)
{
    (void)payload;
    (void)len;
    switch(op) {
    case UI_SIM_HOST_OP_HELLO:
        handle_hello(op, seq);
        break;
    case UI_SIM_HOST_OP_GEO_DUMP:
        handle_geo(op, seq);
        break;
    case UI_SIM_HOST_OP_STATE_DUMP:
        handle_state(op, seq);
        break;
    case UI_SIM_HOST_OP_PING:
        handle_ping(op, seq);
        break;
    case UI_SIM_HOST_OP_QUIT:
        ui_sim_host_bridge_reply(op, seq, "{\"ok\":true,\"quitting\":true}", 26U);
        ui_sim_host_bridge_request_quit();
        UI_LOG_USER("[SIM][HOST] quit requested by controller");
        break;
    default:
        ui_sim_host_bridge_reply_error(op, seq, "unknown op");
        break;
    }
}
