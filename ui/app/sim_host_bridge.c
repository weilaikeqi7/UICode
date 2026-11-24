/*
 * Layer 3b 模拟器专用：控制器 TCP 桥接实现（单线程、非阻塞）。
 * ---------------------------------------------------------------------------
 * 协议与线程约定见 sim_host_bridge.h；这里只做字节搬运与信封编解码。
 *
 * 三条不变量：
 *   1) UI 线程永不阻塞：出站整帧入 64KB 流缓冲，满则丢帧计数；
 *      入站每 tick 最多推 8 帧，保证紧随其后的 event 派发能消化掉。
 *   2) 收发全部在 pump() 里推进，与 LVGL 同线程，UI 状态零加锁。
 *   3) 入站 IPC 必须过 ui_ipc_validate_message，与真机收包路径一致。
 */
#include "ui/app/sim_host_bridge.h"

#include "ui/app/sim_host_control.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/validator.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/transport/transport.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sim_sock_t;
#define SIM_SOCK_INVALID INVALID_SOCKET
#define sim_close_sock closesocket
#define SIM_SOCK_WOULDBLOCK(e) ((e) == WSAEWOULDBLOCK)
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sim_sock_t;
#define SIM_SOCK_INVALID (-1)
#define sim_close_sock close
#define SIM_SOCK_WOULDBLOCK(e) ((e) == EAGAIN || (e) == EWOULDBLOCK)
#endif

#define SIM_HOST_TXBUF_BYTES (64U * 1024U)
#define SIM_HOST_RXBUF_BYTES (24U * 1024U)
#define SIM_HOST_MAX_PUSH_PER_TICK 8U
#define SIM_HOST_PORT_TRIES 16

static sim_sock_t s_listen = SIM_SOCK_INVALID;
static sim_sock_t s_client = SIM_SOCK_INVALID;
static int s_port;
static bool s_quit;
/* --host-selftest 用：不建 socket，出站直接留在 s_txbuf 里当"已发出的字节"。 */
static bool s_loopback;

static uint8_t s_txbuf[SIM_HOST_TXBUF_BYTES];
static size_t s_txlen;
static size_t s_txoff;

static uint8_t s_rxbuf[SIM_HOST_RXBUF_BYTES];
static size_t s_rxlen;

static unsigned s_tx_drop;
static unsigned s_rx_reject;
static uint32_t s_seq;
static unsigned s_push_budget;

static const ui_app_args_t * s_args;
static const ui_product_descriptor_t * s_desc;

/* 信封多字节字段一律小端（控制器侧 struct 用 "<" 前缀）。 */
static void put_u16(uint8_t * p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
}

static void put_u32(uint8_t * p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static uint16_t get_u16(const uint8_t * p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_u32(const uint8_t * p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int set_nonblocking(sim_sock_t s)
{
#if defined(_WIN32)
    u_long mode = 1UL;
    return ioctlsocket(s, FIONBIO, &mode) == 0 ? 0 : -1;
#else
    int fl = fcntl(s, F_GETFL, 0);
    if(fl < 0) return -1;
    return fcntl(s, F_SETFL, fl | O_NONBLOCK) == 0 ? 0 : -1;
#endif
}

static bool tx_enqueue(const uint8_t * frame, size_t len)
{
    if(!s_loopback && s_client == SIM_SOCK_INVALID) {
        s_tx_drop++;
        return false;
    }
    if(s_txoff > 0U) {
        size_t rest = s_txlen - s_txoff;
        if(rest > 0U) memmove(s_txbuf, s_txbuf + s_txoff, rest);
        s_txlen = rest;
        s_txoff = 0U;
    }
    if(s_txlen + len > sizeof(s_txbuf)) {
        s_tx_drop++;
        return false;
    }
    memcpy(s_txbuf + s_txlen, frame, len);
    s_txlen += len;
    return true;
}

static void tx_flush(void)
{
    while(s_client != SIM_SOCK_INVALID && s_txoff < s_txlen) {
        int rc = (int)send(s_client, (const char *)(s_txbuf + s_txoff), (int)(s_txlen - s_txoff), 0);
        if(rc > 0) {
            s_txoff += (size_t)rc;
            continue;
        }
#if defined(_WIN32)
        int err = WSAGetLastError();
#else
        int err = errno;
#endif
        if(rc < 0 && SIM_SOCK_WOULDBLOCK(err)) break;
        sim_close_sock(s_client);
        s_client = SIM_SOCK_INVALID;
        s_txoff = s_txlen = 0U;
        return;
    }
    if(s_txoff == s_txlen) {
        s_txoff = 0U;
        s_txlen = 0U;
    }
}

/* 把一段连续 payload 切片发出（单帧总长 ≤ 24+4096）。 */
static void send_envelope(uint8_t kind, uint8_t flags, uint16_t op, uint32_t seq,
                          const uint8_t * payload, size_t len)
{
    size_t chunk_max = (size_t)UI_SIM_HOST_MAX_PAYLOAD;
    uint32_t total_chunks = len == 0U ? 1U : (uint32_t)((len + chunk_max - 1U) / chunk_max);
    size_t off = 0U;
    for(uint32_t index = 0U; index < total_chunks; index++) {
        size_t take = len - off;
        if(take > chunk_max) take = chunk_max;
        uint8_t frame[UI_SIM_HOST_HDR_BYTES + UI_SIM_HOST_MAX_PAYLOAD];
        memcpy(frame, UI_SIM_HOST_MAGIC, 4U);
        frame[4] = kind;
        frame[5] = flags;
        put_u16(frame + 6, op);
        put_u32(frame + 8, seq);
        put_u32(frame + 12, (uint32_t)take);
        put_u32(frame + 16, total_chunks);
        put_u32(frame + 20, index);
        if(take > 0U) memcpy(frame + UI_SIM_HOST_HDR_BYTES, payload + off, take);
        (void)tx_enqueue(frame, (size_t)UI_SIM_HOST_HDR_BYTES + take);
        off += take;
    }
}

void ui_sim_host_bridge_reply(uint16_t op, uint32_t seq, const char * body, size_t len)
{
    const char * text = body != NULL ? body : "{}";
    size_t text_len = body != NULL ? len : 2U;
    send_envelope(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_FLAG_REPLY,
                  (uint16_t)(op | UI_SIM_HOST_OP_REPLY_BIT), seq,
                  (const uint8_t *)text, text_len);
}

void ui_sim_host_bridge_reply_error(uint16_t op, uint32_t seq, const char * reason)
{
    char buf[192];
    int n = snprintf(buf, sizeof(buf), "{\"ok\":false,\"reason\":\"%s\"}",
                     reason != NULL ? reason : "error");
    if(n < 0) return;
    size_t len = (size_t)n < sizeof(buf) ? (size_t)n : sizeof(buf) - 1U;
    ui_sim_host_bridge_reply(op, seq, buf, len);
}

void ui_sim_host_bridge_request_quit(void)
{
    s_quit = true;
}

unsigned ui_sim_host_bridge_tx_drop_count(void)
{
    return s_tx_drop;
}

unsigned ui_sim_host_bridge_rx_reject_count(void)
{
    return s_rx_reject;
}

uint32_t ui_sim_host_bridge_next_seq(void)
{
    return ++s_seq;
}

const ui_product_descriptor_t * ui_sim_host_bridge_descriptor(void)
{
    return s_desc;
}

const ui_app_args_t * ui_sim_host_bridge_args(void)
{
    return s_args;
}

/* UI 发出的每条请求帧原样转给控制器（kind=2）。 */
static void tx_observer(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx)
{
    (void)ctx;
    if(msg == NULL || message_bytes == 0U) return;
    if(message_bytes > MAX_ROE_IPC_MSG_LENGTH) message_bytes = MAX_ROE_IPC_MSG_LENGTH;
    uint8_t payload[4 + MAX_ROE_IPC_MSG_LENGTH];
    put_u32(payload, (uint32_t)msg->msgType);
    memcpy(payload + 4, msg->msgData, (size_t)message_bytes);
    send_envelope(UI_SIM_HOST_KIND_TX_IPC, 0U, 0U, ui_sim_host_bridge_next_seq(),
                  payload, 4U + (size_t)message_bytes);
}

/* 入站 IPC：payload = u32 msgType | u32 dataLength | data[]。 */
static void handle_rx_ipc(const uint8_t * payload, uint32_t len, uint32_t seq)
{
    if(len < 8U) {
        s_rx_reject++;
        ui_sim_host_bridge_reply_error(UI_SIM_HOST_OP_RX_IPC, seq, "short ipc payload");
        return;
    }
    ROE_SL msg_type = (ROE_SL)get_u32(payload);
    uint32_t data_len = get_u32(payload + 4);
    if(data_len > MAX_ROE_IPC_DATA_LENGTH || data_len + 4U > len - 4U) {
        s_rx_reject++;
        ui_sim_host_bridge_reply_error(UI_SIM_HOST_OP_RX_IPC, seq, "bad dataLength");
        return;
    }
    const UiIpcRawData * raw = (const UiIpcRawData *)(payload + 4);
    ROE_SIZE frame_bytes = (ROE_SIZE)(data_len + 4U);
    if(ui_ipc_validate_message(msg_type, raw, frame_bytes) != ROE_SUCCESS) {
        s_rx_reject++;
        UI_LOG_WARN("[SIM][HOST] validator rejected msgType:%ld bytes:%u", (long)msg_type,
                    (unsigned)frame_bytes);
        ui_sim_host_bridge_reply_error(UI_SIM_HOST_OP_RX_IPC, seq, "validator rejected");
        return;
    }
    if(s_push_budget == 0U) {
        /* 单 tick 限流：让主控稍后重发，别静默吞掉 */
        ui_sim_host_bridge_reply_error(UI_SIM_HOST_OP_RX_IPC, seq, "push budget exhausted");
        return;
    }
    s_push_budget--;
    if(ui_ipc_sim_push_raw(msg_type, raw, frame_bytes) != ROE_SUCCESS) {
        s_rx_reject++;
        ui_sim_host_bridge_reply_error(UI_SIM_HOST_OP_RX_IPC, seq, "push failed");
        return;
    }
    /* 成功也要回执：主控据此确认该帧已进事件队列（validator 通过 + push 成功） */
    ui_sim_host_bridge_reply(UI_SIM_HOST_OP_RX_IPC, seq, "\x01", 1U);
}

static void dispatch_frame(const uint8_t * hdr, const uint8_t * payload)
{
    uint8_t kind = hdr[4];
    uint16_t op = get_u16(hdr + 6);
    uint32_t seq = get_u32(hdr + 8);
    uint32_t len = get_u32(hdr + 12);
    uint32_t total = get_u32(hdr + 16);
    uint32_t index = get_u32(hdr + 20);

    if(total != 1U || index != 0U) {
        ui_sim_host_bridge_reply_error(op, seq, "fragmented inbound not supported");
        return;
    }
    if(kind == UI_SIM_HOST_KIND_RX_IPC) {
        handle_rx_ipc(payload, len, seq);
    } else if(kind == UI_SIM_HOST_KIND_CONTROL) {
        ui_sim_host_control_handle(op, seq, payload, len);
    } else {
        ui_sim_host_bridge_reply_error(op, seq, "unknown kind");
    }
}

static void rx_parse(void)
{
    size_t off = 0U;
    while(s_rxlen - off >= UI_SIM_HOST_HDR_BYTES) {
        const uint8_t * hdr = s_rxbuf + off;
        if(memcmp(hdr, UI_SIM_HOST_MAGIC, 4U) != 0) {
            UI_LOG_WARN("[SIM][HOST] bad magic, dropping %u buffered bytes", (unsigned)s_rxlen);
            s_rx_reject++;
            s_rxlen = 0U;
            return;
        }
        uint32_t len = get_u32(hdr + 12);
        if(len > UI_SIM_HOST_MAX_PAYLOAD) {
            UI_LOG_WARN("[SIM][HOST] payload too large (%u), dropping buffer", (unsigned)len);
            s_rx_reject++;
            s_rxlen = 0U;
            return;
        }
        if(s_rxlen - off < UI_SIM_HOST_HDR_BYTES + (size_t)len) break;
        dispatch_frame(hdr, hdr + UI_SIM_HOST_HDR_BYTES);
        off += UI_SIM_HOST_HDR_BYTES + (size_t)len;
    }
    if(off > 0U) {
        memmove(s_rxbuf, s_rxbuf + off, s_rxlen - off);
        s_rxlen -= off;
    }
}

static void rx_pull(void)
{
    if(s_client == SIM_SOCK_INVALID) return;
    for(;;) {
        if(s_rxlen >= sizeof(s_rxbuf)) {
            UI_LOG_WARN("[SIM][HOST] rx buffer full, dropping");
            s_rxlen = 0U;
        }
        int rc = (int)recv(s_client, (char *)(s_rxbuf + s_rxlen), (int)(sizeof(s_rxbuf) - s_rxlen), 0);
        if(rc > 0) {
            s_rxlen += (size_t)rc;
            rx_parse();
            continue;
        }
        if(rc == 0) {
            UI_LOG_USER("[SIM][HOST] controller disconnected");
            sim_close_sock(s_client);
            s_client = SIM_SOCK_INVALID;
            s_rxlen = 0U;
            return;
        }
#if defined(_WIN32)
        int err = WSAGetLastError();
#else
        int err = errno;
#endif
        if(SIM_SOCK_WOULDBLOCK(err)) return;
        UI_LOG_WARN("[SIM][HOST] recv error, closing controller link");
        sim_close_sock(s_client);
        s_client = SIM_SOCK_INVALID;
        s_rxlen = 0U;
        return;
    }
}

static void try_accept(void)
{
    if(s_listen == SIM_SOCK_INVALID || s_client != SIM_SOCK_INVALID) return;
    struct sockaddr_in peer;
#if defined(_WIN32)
    int plen = (int)sizeof(peer);
#else
    socklen_t plen = (socklen_t)sizeof(peer);
#endif
    sim_sock_t c = accept(s_listen, (struct sockaddr *)&peer, &plen);
    if(c == SIM_SOCK_INVALID) return;
    if(set_nonblocking(c) != 0) {
        sim_close_sock(c);
        return;
    }
    s_client = c;
    s_rxlen = 0U;
    s_txoff = s_txlen = 0U;
    UI_LOG_USER("[SIM][HOST] controller connected");
}

static sim_sock_t open_listener(int * port_io)
{
    for(int i = 0; i < SIM_HOST_PORT_TRIES; i++) {
        int port = *port_io + i;
        sim_sock_t s = socket(AF_INET, SOCK_STREAM, 0);
        if(s == SIM_SOCK_INVALID) return SIM_SOCK_INVALID;
        int yes = 1;
        (void)setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, (int)sizeof(yes));
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons((unsigned short)port);
        if(bind(s, (struct sockaddr *)&addr, (int)sizeof(addr)) == 0 && listen(s, 4) == 0) {
            if(set_nonblocking(s) != 0) {
                sim_close_sock(s);
                return SIM_SOCK_INVALID;
            }
            *port_io = port;
            return s;
        }
        sim_close_sock(s);
    }
    return SIM_SOCK_INVALID;
}

int ui_sim_host_bridge_start(int port, const ui_app_args_t * args,
                             const ui_product_descriptor_t * desc)
{
    if(port <= 0) return 0;
    s_args = args;
    s_desc = desc;
    s_quit = false;
    s_tx_drop = 0U;
    s_rx_reject = 0U;
    s_seq = 0U;
    s_txlen = s_txoff = 0U;
    s_rxlen = 0U;

#if defined(_WIN32)
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        UI_LOG_ERROR("[SIM][HOST] WSAStartup failed");
        return -1;
    }
#endif

    int want = port;
    s_listen = open_listener(&want);
    if(s_listen == SIM_SOCK_INVALID) {
        UI_LOG_ERROR("[SIM][HOST] cannot listen on 127.0.0.1:%d (+%d)", port, SIM_HOST_PORT_TRIES);
        return -1;
    }
    s_port = want;

    /* 接管出站观察者：UI 的每条请求都转给控制器。 */
    ui_ipc_sim_set_tx_observer(tx_observer, NULL);

    UI_LOG_USER("[SIM][HOST] listening on 127.0.0.1:%d", s_port);
    return 1;
}

void ui_sim_host_bridge_pump(void)
{
    if(s_listen == SIM_SOCK_INVALID) return;
    s_push_budget = SIM_HOST_MAX_PUSH_PER_TICK;
    try_accept();
    tx_flush();
    rx_pull();
    tx_flush();
}

bool ui_sim_host_bridge_quit_requested(void)
{
    return s_quit;
}

int ui_sim_host_bridge_port(void)
{
    return s_port;
}

void ui_sim_host_bridge_stop(void)
{
    if(s_client != SIM_SOCK_INVALID) {
        sim_close_sock(s_client);
        s_client = SIM_SOCK_INVALID;
    }
    if(s_listen != SIM_SOCK_INVALID) {
        sim_close_sock(s_listen);
        s_listen = SIM_SOCK_INVALID;
    }
    s_txlen = s_txoff = 0U;
    s_rxlen = 0U;
#if defined(_WIN32)
    WSACleanup();
#endif
}

/* ---------------------------------------------------------------------------
 * 离线自检（--host-selftest）
 * ---------------------------------------------------------------------------
 * 与 TCP 路径共用 dispatch_frame / send_envelope，唯一差别是字节不走 socket：
 * 入站直接摆进 s_rxbuf 由 rx_parse 解析，出站留在 s_txbuf 里当已发送数据读回。
 * 目的：在没有回环网络（bind 被策略拒绝）的构建机上仍能验证信封编解码、
 * 控制面应答文案、几何/状态导出是否真的产出内容。
 */
static bool selftest_has(const char * hay, const char * needle)
{
    return hay != NULL && needle != NULL && strstr(hay, needle) != NULL;
}

/* 造一个入站信封塞进 s_rxbuf 并立刻解析；返回本次产生的出站字节数。 */
static size_t selftest_inject(uint8_t kind, uint16_t op, uint32_t seq,
                              const void * payload, size_t len)
{
    if(len > sizeof(s_rxbuf) - UI_SIM_HOST_HDR_BYTES) return 0U;
    size_t before = s_txlen;
    memcpy(s_rxbuf, UI_SIM_HOST_MAGIC, 4U);
    s_rxbuf[4] = kind;
    s_rxbuf[5] = 0U;
    put_u16(s_rxbuf + 6, op);
    put_u32(s_rxbuf + 8, seq);
    put_u32(s_rxbuf + 12, (uint32_t)len);
    put_u32(s_rxbuf + 16, 1U);
    put_u32(s_rxbuf + 20, 0U);
    if(len > 0U && payload != NULL) memcpy(s_rxbuf + UI_SIM_HOST_HDR_BYTES, payload, len);
    s_rxlen = UI_SIM_HOST_HDR_BYTES + len;
    s_push_budget = SIM_HOST_MAX_PUSH_PER_TICK;
    rx_parse();
    return s_txlen - before;
}

/* 从 s_txbuf 里切出 expect_op 的回复（多片时取最后一片），返回 payload 长度。 */
static size_t selftest_take_reply(uint16_t expect_op, char * out, size_t cap, unsigned * frames_out)
{
    size_t off = 0U;
    size_t last = 0U;
    unsigned frames = 0U;
    if(out == NULL || cap == 0U) return 0U;
    out[0] = '\0';
    while(s_txlen - off >= UI_SIM_HOST_HDR_BYTES) {
        const uint8_t * hdr = s_txbuf + off;
        if(memcmp(hdr, UI_SIM_HOST_MAGIC, 4U) != 0) break;
        uint32_t len = get_u32(hdr + 12);
        if(s_txlen - off < UI_SIM_HOST_HDR_BYTES + (size_t)len) break;
        if(get_u16(hdr + 6) == (uint16_t)(expect_op | UI_SIM_HOST_OP_REPLY_BIT)) {
            size_t take = (size_t)len < cap - 1U ? (size_t)len : cap - 1U;
            memcpy(out, hdr + UI_SIM_HOST_HDR_BYTES, take);
            out[take] = '\0';
            last = take;
        }
        frames++;
        off += UI_SIM_HOST_HDR_BYTES + (size_t)len;
    }
    if(off > 0U) {
        memmove(s_txbuf, s_txbuf + off, s_txlen - off);
        s_txlen -= off;
    }
    s_txoff = 0U;
    if(frames_out != NULL) *frames_out = frames;
    return last;
}

/* 从回复 JSON 里抠 "key":数字，抠不到返回 -1。 */
static long selftest_number(const char * json, const char * key)
{
    char pattern[48];
    int n = snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    if(n <= 0) return -1;
    const char * p = strstr(json, pattern);
    if(p == NULL) return -1;
    return strtol(p + (size_t)n, NULL, 10);
}

int ui_sim_host_bridge_selftest(const ui_app_args_t * args,
                                const ui_product_descriptor_t * desc)
{
    s_args = args;
    s_desc = desc;
    s_loopback = true;
    s_quit = false;
    s_txlen = s_txoff = 0U;
    s_rxlen = 0U;
    s_tx_drop = 0U;
    s_rx_reject = 0U;

    char body[UI_SIM_HOST_MAX_PAYLOAD + 1];
    int hello_ok = 0;
    int geo_ok = 0;
    int state_ok = 0;
    int ping_ok = 0;
    int quit_ok = 0;
    int reject_ok = 0;
    long nodes = -1;

    if(selftest_inject(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_OP_HELLO, 100U, NULL, 0U) > 0U &&
       selftest_take_reply(UI_SIM_HOST_OP_HELLO, body, sizeof(body), NULL) > 0U) {
        hello_ok = selftest_has(body, "\"ok\":true") && selftest_has(body, "\"geo\":true") ? 1 : 0;
    }

    /* 几何 JSON 远超单片 4096B，回复必然多片：只断言末片能读到 nodes_used 且至少切出 1 片。
     * 多片重组由控制器侧负责，自检这里只证明导出真的产出了内容。 */
    unsigned geo_chunks = 0U;
    selftest_inject(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_OP_GEO_DUMP, 101U, NULL, 0U);
    if(selftest_take_reply(UI_SIM_HOST_OP_GEO_DUMP, body, sizeof(body), &geo_chunks) > 0U) {
        nodes = selftest_number(body, "nodes_used");
        geo_ok = (nodes > 0 && geo_chunks > 0U) ? 1 : 0;
    }

    selftest_inject(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_OP_STATE_DUMP, 102U, NULL, 0U);
    if(selftest_take_reply(UI_SIM_HOST_OP_STATE_DUMP, body, sizeof(body), NULL) > 0U) {
        state_ok = selftest_has(body, "\"ok\":true") ? 1 : 0;
    }

    selftest_inject(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_OP_PING, 103U, NULL, 0U);
    if(selftest_take_reply(UI_SIM_HOST_OP_PING, body, sizeof(body), NULL) > 0U) {
        ping_ok = selftest_number(body, "pong") == 103 ? 1 : 0;
    }

    selftest_inject(UI_SIM_HOST_KIND_CONTROL, UI_SIM_HOST_OP_QUIT, 104U, NULL, 0U);
    if(selftest_take_reply(UI_SIM_HOST_OP_QUIT, body, sizeof(body), NULL) > 0U) {
        quit_ok = (s_quit && selftest_has(body, "\"ok\":true")) ? 1 : 0;
    }

    /* 坏 magic 必须被整段丢弃并计数，不能把后面的有效帧带歪。 */
    memset(s_rxbuf, 0, UI_SIM_HOST_HDR_BYTES);
    s_rxlen = UI_SIM_HOST_HDR_BYTES;
    rx_parse();
    reject_ok = s_rx_reject > 0U ? 1 : 0;

    UI_LOG_USER("[SIM][SELFTEST] host hello:%d geo:%d nodes:%ld chunks:%u state:%d ping:%d quit:%d reject:%d drop:%u",
                hello_ok, geo_ok, nodes, geo_chunks, state_ok, ping_ok, quit_ok, reject_ok,
                ui_sim_host_bridge_tx_drop_count());

    int failures = (!hello_ok) + (!geo_ok) + (!state_ok) + (!ping_ok) + (!quit_ok) + (!reject_ok);
    if(failures != 0) {
        UI_LOG_ERROR("[SIM][SELFTEST] failed items:%d", failures);
        return -1;
    }
    return 0;
}
