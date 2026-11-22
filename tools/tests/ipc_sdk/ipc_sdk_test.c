#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/codec/validator.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/ipc/protocol/protocol_static_asserts.h"
#include "ui/ipc/transport/event_queue.h"
#include "ui/ipc/transport/transport.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int                count;
    UiIpcMessageBuffer last_msg;
    ROE_SIZE           last_bytes;
} tx_capture_t;

static void on_tx(const UiIpcMessageBuffer * msg, ROE_SIZE bytes, void * ctx)
{
    tx_capture_t * cap = (tx_capture_t *)ctx;
    cap->count++;
    cap->last_msg = *msg;
    cap->last_bytes = bytes;
}

typedef struct {
    int                     res_path_hits;
    ui_ipc_resource_paths_t last_paths;
    int                     reticle_hits;
    ui_ipc_reticle_update_t last_reticle;
    int                     version_hits;
    ui_ipc_version_info_t   last_version;
    int                     wifi_hits;
    ui_ipc_wifi_info_t      last_wifi;
    int                     media_list_hits;
    ui_ipc_media_list_t     last_media;
    int                     user_common_hits;
    ROE_U8                  last_battery_level;
    int                     range_op_hits;
    ROE_S8                  last_range_result;
    int                     stop_media_hits;
    ROE_U8                  last_stop_result;
    int                     compass_hits;
    ROE_FLOAT               last_yaw;
} rx_capture_t;

static void on_res_path(void * ctx, const ui_ipc_resource_paths_t * paths)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->res_path_hits++;
    r->last_paths = *paths;
}

static void on_reticle(void * ctx, const ui_ipc_reticle_update_t * update)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->reticle_hits++;
    r->last_reticle = *update;
}

static void on_version(void * ctx, const ui_ipc_version_info_t * info)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->version_hits++;
    r->last_version = *info;
}

static void on_wifi(void * ctx, const ui_ipc_wifi_info_t * info)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->wifi_hits++;
    r->last_wifi = *info;
}

static void on_media_list(void * ctx, const ui_ipc_media_list_t * list)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->media_list_hits++;
    r->last_media = *list;
}

static void on_user_common(void * ctx, const UiResponseGetUserCommonConfig * res)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->user_common_hits++;
    r->last_battery_level = res->batteryLevel;
}

static void on_range_op(void * ctx, const UiResponseRangeFinderOperate * res)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->range_op_hits++;
    r->last_range_result = res->result;
}

static void on_stop_media(void * ctx, const UiResponseStopMediaFilePlay * res)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->stop_media_hits++;
    r->last_stop_result = res->result;
}

static void on_compass(void * ctx, const UiNotificationCompassData * msg)
{
    rx_capture_t * r = (rx_capture_t *)ctx;
    r->compass_hits++;
    r->last_yaw = msg->yaw;
}

static void test_request_table(void)
{
    assert(UI_IPC_REQ_ID_COUNT == 93);
    int n_fixed = 0, n_empty = 0, n_var = 0, n_validated = 0;

    for(int i = 0; i < UI_IPC_REQ_ID_COUNT; i++) {
        const ui_ipc_req_desc_t * d = ui_ipc_request_desc((ui_ipc_req_id_t)i);
        assert(d != NULL);
        assert(d->name != NULL);
        assert(d->msg_type >= MSG_4_REQ_RES_INIT && d->msg_type < MSG_4_REQ_RES_BUTT);
        if(d->kind == UI_IPC_REQ_FIXED) {
            assert(d->payload_size > 0U);
            n_fixed++;
        } else if(d->kind == UI_IPC_REQ_EMPTY) {
            assert(d->payload_size == 0U);
            n_empty++;
        } else if(d->kind == UI_IPC_REQ_VAR) {
            assert(d->payload_size == 0U);
            n_var++;
        } else {
            assert(0);
        }
        if(d->flags & UI_IPC_REQF_VALIDATE) {
            assert(d->validator != NULL);
            n_validated++;
        }
        for(int j = i + 1; j < UI_IPC_REQ_ID_COUNT; j++) {
            const ui_ipc_req_desc_t * other = ui_ipc_request_desc((ui_ipc_req_id_t)j);
            assert(d->msg_type != other->msg_type);
        }
    }
    assert(n_fixed == 60);
    assert(n_empty == 31);
    assert(n_var == 2);
    assert(n_validated == 5);
}

static void test_outbound_encoding_and_validators(void)
{
    tx_capture_t cap = {0};
    ui_ipc_sim_transport_init();
    ui_ipc_sim_set_tx_observer(on_tx, &cap);

    /* 空请求 */
    assert(ui_ipc_send_exit_menu() == ROE_SUCCESS);
    assert(cap.count == 1);
    assert(cap.last_msg.msgType == MSG_4_REQ_RES_EXIT_MENU_MODE);
    assert(cap.last_bytes == 4U + 18U);
    const UiIpcRawData * raw = (const UiIpcRawData *)cap.last_msg.msgData;
    assert(raw->dataLength == 18);
    const UiIpcMessageHeader * hdr = (const UiIpcMessageHeader *)raw->data;
    assert(hdr->version == UI_IPC_MESSAGE_VERSION);
    assert(hdr->concreteMsgType == ui_ipc_concrete_type(MSG_4_REQ_RES_EXIT_MENU_MODE));

    /* 修正后的 1B PlayAdjacentMediaFile */
    const UiRequestPlayAdjacentMediaFile adj = {.direction = 1U};
    assert(ui_ipc_send_play_adjacent_media_file(&adj) == ROE_SUCCESS);
    assert(cap.last_bytes == 4U + 18U + 1U);
    assert(raw->dataLength == 19);
    assert(raw->data[18] == 1U);

    /* 变长文件名：普通、空串、254B、255B 拒绝 */
    assert(ui_ipc_send_delete_media_file("a.jpg") == ROE_SUCCESS);
    assert(raw->dataLength == 18 + 1 + 6);
    assert(raw->data[18] == 6U);
    assert(memcmp(&raw->data[19], "a.jpg\0", 6U) == 0);

    assert(ui_ipc_send_play_media_file("") == ROE_SUCCESS);
    assert(raw->dataLength == 18 + 1 + 1);
    assert(raw->data[18] == 1U && raw->data[19] == 0U);

    char max_ok[255];
    memset(max_ok, 'x', 254U);
    max_ok[254] = '\0';
    assert(ui_ipc_send_delete_media_file(max_ok) == ROE_SUCCESS);
    assert(raw->data[18] == 255U);

    char too_long[256];
    memset(too_long, 'y', 255U);
    too_long[255] = '\0';
    int before = cap.count;
    assert(ui_ipc_send_delete_media_file(too_long) == ROE_FAILURE);
    assert(cap.count == before);

    /* 校验器：具名与表驱动 ui_ipc_request 均须拦截非法输入 */
    UiRequestRecordMediaFile bad_rec = {.recordSwitch = 2U};
    assert(ui_ipc_send_record_media_file(&bad_rec) == ROE_FAILURE);
    assert(ui_ipc_request(UI_IPC_REQ_ID_RecordMediaFile, &bad_rec) == ROE_FAILURE);
    UiRequestGetMediaFileList bad_list = {.requestCount = 13U};
    assert(ui_ipc_request(UI_IPC_REQ_ID_GetMediaFileList, &bad_list) == ROE_FAILURE);
    assert(cap.count == before);

    UiRequestGetMediaFileList ok_list = {.year = 2026, .requestCount = 12U, .requestedFileType = -1};
    assert(ui_ipc_request(UI_IPC_REQ_ID_GetMediaFileList, &ok_list) == ROE_SUCCESS);
    assert(cap.count == before + 1);
}

static void build_wire_frame(ROE_SL msg_type, const void * body_after_hdr, ROE_SIZE body_len,
                             UiIpcRawData * out_raw, ROE_SIZE * out_bytes)
{
    memset(out_raw, 0, sizeof(*out_raw));
    UiIpcMessageHeader hdr = {
        .version = UI_IPC_MESSAGE_VERSION,
        .concreteMsgType = ui_ipc_concrete_type(msg_type),
        .timestamp = {123456, 789},
    };
    memcpy(out_raw->data, &hdr, sizeof(hdr));
    if(body_len > 0U && body_after_hdr != NULL) {
        memcpy(out_raw->data + sizeof(hdr), body_after_hdr, body_len);
    }
    out_raw->dataLength = (ROE_S32)(sizeof(hdr) + body_len);
    *out_bytes = sizeof(out_raw->dataLength) + (ROE_SIZE)out_raw->dataLength;
}

static void test_inbound_decode_and_dispatch(void)
{
    assert(ui_ipc_event_queue_init() == ROE_SUCCESS);
    rx_capture_t rx = {0};
    ui_ipc_handlers_t handlers;
    memset(&handlers, 0, sizeof(handlers));
    handlers.notify.on_resource_path = on_res_path;
    handlers.notify.on_reticle_info_update = on_reticle;
    handlers.notify.on_compass_data = on_compass;
    handlers.response.on_get_app_version = on_version;
    handlers.response.on_get_wifi_info = on_wifi;
    handlers.response.on_get_media_list = on_media_list;
    handlers.response.on_get_user_common_config = on_user_common;
    handlers.response.on_range_finder_operate = on_range_op;
    handlers.response.on_stop_media_play = on_stop_media;
    ui_ipc_register_handlers(&handlers, &rx);

    UiIpcRawData raw;
    ROE_SIZE bytes = 0U;

    /* 1. ResourcePath (4 length-prefixed strings) */
    const char * rp_strs[4] = {"/mnt/DCIM", ".thumbs", "/run/ret", "/assets/lang"};
    assert(ui_ipc_sim_push_frame(MSG_4_NOTIFY_RESOURCE_PATH_INFO, NULL, 0U, rp_strs, 4U) == ROE_SUCCESS);

    /* 2. ReticleInfoUpdate (2 entries) */
    ROE_U8 ret_buf[128];
    ROE_SIZE off = 0U;
    ret_buf[off++] = 2U;
    for(int i = 0; i < 2; i++) {
        UiReticleEntry e = {.state = (ROE_S8)i, .width = 100, .height = 100, .displayX = 10, .displayY = 20,
                            .cuttingX = 1, .cuttingY = 2, .cuttingWidth = 50, .cuttingHeight = 60, .nameLength = 5};
        memcpy(ret_buf + off, &e, sizeof(e));
        off += sizeof(e);
        memcpy(ret_buf + off, i == 0 ? "r0.bm" : "r1.bm", 5U);
        off += 5U;
    }
    build_wire_frame(MSG_4_NOTIFY_RETICLE_INFO_UPDATING, ret_buf, off, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_NOTIFY_RETICLE_INFO_UPDATING, &raw, bytes) == ROE_SUCCESS);

    /* 3. GetAppVersion */
    ROE_U8 ver_buf[32];
    ver_buf[0] = 0U;
    ver_buf[1] = 5U;
    memcpy(ver_buf + 2, "1.2.3", 5U);
    build_wire_frame(MSG_4_REQ_RES_GET_VERSION_INFO, ver_buf, 7U, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_REQ_RES_GET_VERSION_INFO, &raw, bytes) == ROE_SUCCESS);

    /* 4. GetWifiInfo (result + 3 strings) */
    const ROE_U8 ok = 0U;
    const char * wifi_strs[3] = {"MyAP", "Pass123", "rtsp://10.0.0.1/live"};
    assert(ui_ipc_sim_push_frame(MSG_4_REQ_RES_GET_WIFI_INFO, &ok, 1U, wifi_strs, 3U) == ROE_SUCCESS);

    /* 5. GetMediaFileList (full 12-item page) */
    ROE_U8 ml_buf[620];
    ROE_SIZE moff = 0U;
    ml_buf[moff++] = 0U; /* result */
    ROE_U32 total = 25U;
    memcpy(ml_buf + moff, &total, 4U);
    moff += 4U;
    ml_buf[moff++] = 12U; /* fileCount */
    for(int i = 0; i < 12; i++) {
        char fname[32];
        int flen = snprintf(fname, sizeof(fname), "snap_20260101_%02d.jpg", i);
        UiMediaFileInfo info = {
            .type = (ROE_U8)(i % 2),
            .size = 1024 * (i + 1),
            .duration = i * 5,
            .createTime = 1700000000U + (ROE_U32)i,
            .nameLength = (ROE_U8)flen,
        };
        memcpy(ml_buf + moff, &info, sizeof(info));
        moff += sizeof(info);
        memcpy(ml_buf + moff, fname, (size_t)flen);
        moff += (size_t)flen;
    }
    build_wire_frame(MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, ml_buf, moff, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, &raw, bytes) == ROE_SUCCESS);

    /* 6. GetUserCommonConfig (verifies batteryLevel preserved!) */
    ROE_U8 uc_buf[8] = {0, 1, 60, 0, 120, 0, 1, 1}; /* batteryLevel = 1 */
    build_wire_frame(MSG_4_REQ_RES_GET_USER_COMMON_CONFIG, uc_buf, sizeof(uc_buf), &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_REQ_RES_GET_USER_COMMON_CONFIG, &raw, bytes) == ROE_SUCCESS);

    /* 7. RangeFinderOperate signed result = -3 */
    ROE_S8 rf_res = -3;
    build_wire_frame(MSG_4_REQ_RES_RANGE_FINDER_OPERATE, &rf_res, 1U, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_REQ_RES_RANGE_FINDER_OPERATE, &raw, bytes) == ROE_SUCCESS);

    /* 8. StopMediaFilePlay with non-zero result = 2 */
    ROE_U8 stop_res = 2U;
    build_wire_frame(MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY, &stop_res, 1U, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY, &raw, bytes) == ROE_SUCCESS);

    /* 9. Unsubscribed notification (PanTiltOperate) -> silently ignored! */
    ROE_U8 pt_buf[2] = {1U, 2U};
    build_wire_frame(MSG_4_NOTIFY_PANTILT_OPERATE_INFO, pt_buf, 2U, &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_NOTIFY_PANTILT_OPERATE_INFO, &raw, bytes) == ROE_SUCCESS);

    /* 10. Compass notify */
    ROE_FLOAT c_buf[3] = {123.5f, 1.0f, -2.0f};
    build_wire_frame(MSG_4_NOTIFY_COMPASS_DATA, c_buf, sizeof(c_buf), &raw, &bytes);
    assert(ui_ipc_sim_push_raw(MSG_4_NOTIFY_COMPASS_DATA, &raw, bytes) == ROE_SUCCESS);

    /* Process 2 ticks (8 + 2 = 10 events) */
    assert(ui_ipc_process_pending_events() == 8U);
    assert(ui_ipc_process_pending_events() == 2U);
    assert(ui_ipc_process_pending_events() == 0U);

    assert(rx.res_path_hits == 1);
    assert(strcmp(rx.last_paths.album, "/mnt/DCIM") == 0);
    assert(strcmp(rx.last_paths.thumbnail, ".thumbs") == 0);
    assert(strcmp(rx.last_paths.translate, "/assets/lang") == 0);

    assert(rx.reticle_hits == 1);
    assert(rx.last_reticle.count == 2U);
    assert(strcmp(rx.last_reticle.entries[1].name, "r1.bm") == 0);

    assert(rx.version_hits == 1);
    assert(strcmp(rx.last_version.version, "1.2.3") == 0);

    assert(rx.wifi_hits == 1);
    assert(strcmp(rx.last_wifi.ssid, "MyAP") == 0);
    assert(strcmp(rx.last_wifi.video_url, "rtsp://10.0.0.1/live") == 0);

    assert(rx.media_list_hits == 1);
    assert(rx.last_media.total_count == 25U);
    assert(rx.last_media.count == 12U);
    assert(strcmp(rx.last_media.items[11].filename, "snap_20260101_11.jpg") == 0);

    assert(rx.user_common_hits == 1 && rx.last_battery_level == 1U);
    assert(rx.range_op_hits == 1 && rx.last_range_result == -3);
    assert(rx.stop_media_hits == 1 && rx.last_stop_result == 2U);
    assert(rx.compass_hits == 1 && rx.last_yaw > 123.0f && rx.last_yaw < 124.0f);

    /* Invalid frames rejected */
    build_wire_frame(MSG_4_NOTIFY_COMPASS_DATA, c_buf, sizeof(c_buf), &raw, &bytes);
    raw.data[0] = 99U; /* bad version */
    assert(ui_ipc_dispatch_frame(MSG_4_NOTIFY_COMPASS_DATA, &raw, bytes) == ROE_FAILURE);

    build_wire_frame(MSG_4_NOTIFY_COMPASS_DATA, c_buf, sizeof(c_buf), &raw, &bytes);
    raw.data[1] ^= 0x01U; /* bad concreteMsgType */
    assert(ui_ipc_dispatch_frame(MSG_4_NOTIFY_COMPASS_DATA, &raw, bytes) == ROE_FAILURE);

    /* Wait timeout returns ROE_FAILURE on empty queue */
    assert(ui_ipc_event_queue_wait(5U) == ROE_FAILURE);
    ui_ipc_event_queue_stop();
}

int main(void)
{
    test_request_table();
    test_outbound_encoding_and_validators();
    test_inbound_decode_and_dispatch();
    printf("ALL IPC SDK TESTS PASSED (93 reqs, 40 notifies, 93 responses, 5 var decoders, static asserts).\n");
    return 0;
}
