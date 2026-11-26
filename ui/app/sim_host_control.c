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
#include "ui/ipc/dispatch/dispatcher.h"

#include "lvgl/lvgl.h"

#include <stdio.h>
#include <string.h>

#define SIM_GEO_JSON_BYTES (512U * 1024U)
#define SIM_FRAME_BUF_BYTES (3U * 1024U * 1024U)

static char s_geo_buf[SIM_GEO_JSON_BYTES];
static char s_state_buf[32U * 1024U];
static uint8_t s_frame_buf[SIM_FRAME_BUF_BYTES];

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
        "\"geo\":true,\"frame\":true,\"state\":%s,"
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

static void drain_pending_ipc(void)
{
    /* 确保同一 rx_pull 循环内刚 ACK 的入站 IPC 在读状态/几何/截帧前已消费完毕 */
    for(int i = 0; i < 4 && ui_ipc_process_pending_events() > 0U; i++) {
    }
}

static void handle_geo(uint16_t op, uint32_t seq)
{
    drain_pending_ipc();
    size_t len = ui_sim_geo_dump_json(s_geo_buf, sizeof(s_geo_buf));
    if(len == 0U) {
        ui_sim_host_bridge_reply_error(op, seq, "geo dump failed");
        return;
    }
    ui_sim_host_bridge_reply(op, seq, s_geo_buf, len);
}

static void handle_state(uint16_t op, uint32_t seq)
{
    drain_pending_ipc();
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

static void decode_fb_pixel(const uint8_t * row, int32_t sx, lv_color_format_t cf,
                            uint8_t * r, uint8_t * g, uint8_t * b)
{
    switch(cf) {
    case LV_COLOR_FORMAT_XRGB8888: {
        const uint8_t * p = row + (size_t)sx * 4U;
        *b = p[0];
        *g = p[1];
        *r = p[2];
        break;
    }
    case LV_COLOR_FORMAT_ARGB8888: {
        const uint8_t * p = row + (size_t)sx * 4U;
        uint32_t a = p[3];
        if(a >= 255U) {
            *b = p[0];
            *g = p[1];
            *r = p[2];
        } else if(a == 0U) {
            *r = *g = *b = 0U;
        } else {
            /* 与 SDL_BLENDMODE_BLEND 在黑底上合成保持一致 */
            *b = (uint8_t)((p[0] * a + 127U) / 255U);
            *g = (uint8_t)((p[1] * a + 127U) / 255U);
            *r = (uint8_t)((p[2] * a + 127U) / 255U);
        }
        break;
    }
    case LV_COLOR_FORMAT_RGB888: {
        const uint8_t * p = row + (size_t)sx * 3U;
        *b = p[0];
        *g = p[1];
        *r = p[2];
        break;
    }
    case LV_COLOR_FORMAT_RGB565: {
        uint16_t v = (uint16_t)row[(size_t)sx * 2U] | ((uint16_t)row[(size_t)sx * 2U + 1U] << 8);
        uint8_t r5 = (uint8_t)((v >> 11) & 0x1FU);
        uint8_t g6 = (uint8_t)((v >> 5) & 0x3FU);
        uint8_t b5 = (uint8_t)(v & 0x1FU);
        *r = (uint8_t)((r5 << 3) | (r5 >> 2));
        *g = (uint8_t)((g6 << 2) | (g6 >> 4));
        *b = (uint8_t)((b5 << 3) | (b5 >> 2));
        break;
    }
    default:
        *r = *g = *b = 0U;
        break;
    }
}

static void handle_frame(uint16_t op, uint32_t seq, const uint8_t * payload, uint32_t len)
{
    drain_pending_ipc();
    lv_display_t * disp = lv_display_get_default();
    if(disp == NULL) {
        ui_sim_host_bridge_reply_error(op, seq, "no default display");
        return;
    }

    lv_refr_now(disp);
    lv_draw_buf_t * buf = lv_display_get_buf_active(disp);
    if(buf == NULL || buf->data == NULL) {
        ui_sim_host_bridge_reply_error(op, seq, "no active framebuffer");
        return;
    }

    int32_t src_w = (int32_t)buf->header.w;
    int32_t src_h = (int32_t)buf->header.h;
    if(src_w <= 0 || src_h <= 0) {
        ui_sim_host_bridge_reply_error(op, seq, "invalid framebuffer size");
        return;
    }

    lv_color_format_t cf = (lv_color_format_t)buf->header.cf;
    uint32_t stride = buf->header.stride;
    if(stride == 0U) {
        stride = lv_draw_buf_width_to_stride((uint32_t)src_w, cf);
    }

    int32_t dst_w = src_w;
    int32_t dst_h = src_h;
    if(payload != NULL && len >= 4U) {
        uint16_t req_w = (uint16_t)payload[0] | ((uint16_t)payload[1] << 8);
        uint16_t req_h = (uint16_t)payload[2] | ((uint16_t)payload[3] << 8);
        if(req_w > 0U && req_h > 0U) {
            dst_w = (int32_t)req_w;
            dst_h = (int32_t)req_h;
        }
    }
    if(dst_w < 64) dst_w = src_w < 64 ? src_w : 64;
    if(dst_h < 64) dst_h = src_h < 64 ? src_h : 64;
    if(dst_w > src_w) dst_w = src_w;
    if(dst_h > src_h) dst_h = src_h;
    if((size_t)dst_w * (size_t)dst_h * 3U + 64U > sizeof(s_frame_buf)) {
        ui_sim_host_bridge_reply_error(op, seq, "frame buffer too small");
        return;
    }

    int hdr_len = snprintf((char *)s_frame_buf, 64U, "P6\n%d %d\n255\n", (int)dst_w, (int)dst_h);
    if(hdr_len <= 0) {
        ui_sim_host_bridge_reply_error(op, seq, "ppm header format failed");
        return;
    }

    uint8_t * dst = s_frame_buf + (size_t)hdr_len;
    const uint8_t * src_base = (const uint8_t *)buf->data;

    if(dst_w == src_w && dst_h == src_h) {
        for(int32_t dy = 0; dy < dst_h; dy++) {
            const uint8_t * row = src_base + (size_t)dy * stride;
            for(int32_t dx = 0; dx < dst_w; dx++) {
                decode_fb_pixel(row, dx, cf, dst, dst + 1, dst + 2);
                dst += 3;
            }
        }
    } else {
        /* 面积框均值采样，保证缩小后 1px 细边框与小号字仍清晰可见 */
        for(int32_t dy = 0; dy < dst_h; dy++) {
            int32_t sy0 = (int32_t)(((int64_t)dy * src_h) / dst_h);
            int32_t sy1 = (int32_t)(((int64_t)(dy + 1) * src_h + dst_h - 1) / dst_h);
            if(sy1 <= sy0) sy1 = sy0 + 1;
            if(sy1 > src_h) sy1 = src_h;
            for(int32_t dx = 0; dx < dst_w; dx++) {
                int32_t sx0 = (int32_t)(((int64_t)dx * src_w) / dst_w);
                int32_t sx1 = (int32_t)(((int64_t)(dx + 1) * src_w + dst_w - 1) / dst_w);
                if(sx1 <= sx0) sx1 = sx0 + 1;
                if(sx1 > src_w) sx1 = src_w;
                uint32_t sr = 0U, sg = 0U, sb = 0U, cnt = 0U;
                for(int32_t sy = sy0; sy < sy1; sy++) {
                    const uint8_t * row = src_base + (size_t)sy * stride;
                    for(int32_t sx = sx0; sx < sx1; sx++) {
                        uint8_t pr, pg, pb;
                        decode_fb_pixel(row, sx, cf, &pr, &pg, &pb);
                        sr += pr;
                        sg += pg;
                        sb += pb;
                        cnt++;
                    }
                }
                dst[0] = (uint8_t)(sr / cnt);
                dst[1] = (uint8_t)(sg / cnt);
                dst[2] = (uint8_t)(sb / cnt);
                dst += 3;
            }
        }
    }

    size_t total_len = (size_t)hdr_len + (size_t)dst_w * (size_t)dst_h * 3U;
    ui_sim_host_bridge_reply(op, seq, (const char *)s_frame_buf, total_len);
}

void ui_sim_host_control_handle(uint16_t op, uint32_t seq, const uint8_t * payload, uint32_t len)
{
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
    case UI_SIM_HOST_OP_FRAME_DUMP:
        handle_frame(op, seq, payload, len);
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
