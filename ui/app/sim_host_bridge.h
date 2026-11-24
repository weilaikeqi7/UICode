/*
 * Layer 3b 模拟器专用：控制器（主控替身）桥接头。
 * ---------------------------------------------------------------------------
 * 只服务 Windows/Linux 宿主的 SDL2 模拟器，ARM 目标二进制不含本文件
 * （见 ui/sources/platform_sim.txt）。
 *
 * 设计要点：
 *   1) 单线程、非阻塞：全部收发都在 sim_main.c 的主循环里由 pump() 推动，
 *      与 LVGL / IPC 派发同线程，因此本模块对 UI 状态零加锁。
 *   2) 与 9341 协议解耦：自有 24B 信封 + 分片，payload 内再承载
 *      「u32 msgType | u32 dataLength | data[]」的原始 IPC 帧。
 *      入站帧交给 ui_ipc_validate_message 预检后走 ui_ipc_sim_push_raw，
 *      与真机收包路径完全一致；出站帧由 tx 观察者原样转出，不改协议。
 *   3) 绝不阻塞 UI 线程：出站先进 64KB 流缓冲，满了就丢帧+计数；
 *      入站每 tick 最多推 8 帧，保证事件队列（32 槽、push 阻塞背压）
 *      在同一次循环里紧接着被 ui_ipc_process_pending_events 消费掉。
 */
#ifndef UI_APP_SIM_HOST_BRIDGE_H
#define UI_APP_SIM_HOST_BRIDGE_H

#include "ui/base/app_args.h"
#include "ui/app/product_descriptor.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 信封常量（控制器侧 Python 实现必须与此逐字一致）。 */
#define UI_SIM_HOST_HDR_BYTES      24U
#define UI_SIM_HOST_MAGIC          "UIBG"
#define UI_SIM_HOST_MAX_PAYLOAD    4096U
#define UI_SIM_HOST_KIND_CONTROL   1U
#define UI_SIM_HOST_KIND_TX_IPC    2U   /* UI -> 主控（观察者转出） */
#define UI_SIM_HOST_KIND_RX_IPC    3U   /* 主控 -> UI（注入派发） */
#define UI_SIM_HOST_FLAG_REPLY     0x01U
#define UI_SIM_HOST_OP_REPLY_BIT   0x8000U

/* 控制 op（kind=1）。 */
#define UI_SIM_HOST_OP_HELLO       1U
#define UI_SIM_HOST_OP_GEO_DUMP    2U
#define UI_SIM_HOST_OP_STATE_DUMP  3U
#define UI_SIM_HOST_OP_PING        4U
#define UI_SIM_HOST_OP_QUIT        5U
/* 入站 IPC 的回执 op：payload 首字节 1=已入队，0=被拒（后跟原因文本）。
 * 与主控侧 link.py 的 kind=3 + seq 匹配，不作为可发起的控制命令。 */
#define UI_SIM_HOST_OP_RX_IPC      6U

/* 启动监听：port<=0 表示不启用（返回 0）。端口被占用时向后顺延最多 16 个，
 * 实际端口用 ui_sim_host_bridge_port() 取，并通过 stdout
 * 「[SIM][HOST] listening on 127.0.0.1:<port>」告知控制器。 */
int ui_sim_host_bridge_start(int port, const ui_app_args_t * args,
                             const ui_product_descriptor_t * desc);

/* 主循环每帧调用一次：accept / flush 出站 / 收帧分发。非阻塞。 */
void ui_sim_host_bridge_pump(void);

/* 控制器请求退出（QUIT op）。 */
bool ui_sim_host_bridge_quit_requested(void);

/* 实际监听端口（未启动返回 0）。 */
int ui_sim_host_bridge_port(void);

/* 控制面需要读取的产品描述符与启动参数（start 时绑定的借用指针）。 */
const ui_product_descriptor_t * ui_sim_host_bridge_descriptor(void);
const ui_app_args_t * ui_sim_host_bridge_args(void);

/* 信封序号自增（出站 IPC 帧用）。 */
uint32_t ui_sim_host_bridge_next_seq(void);

/* 出站因缓冲满/无连接而丢弃的帧数（STATE_DUMP 会带出该计数）。 */
unsigned ui_sim_host_bridge_tx_drop_count(void);

/* 入站已注入但被 validator 拒绝的帧数。 */
unsigned ui_sim_host_bridge_rx_reject_count(void);

/* 供 sim_host_control.c 使用：回包与请求退出。 */
void ui_sim_host_bridge_reply(uint16_t op, uint32_t seq, const char * body, size_t len);
void ui_sim_host_bridge_reply_error(uint16_t op, uint32_t seq, const char * reason);
void ui_sim_host_bridge_request_quit(void);

void ui_sim_host_bridge_stop(void);

/* 离线自检：不建 socket，进程内走一遍控制面（HELLO/GEO/STATE/PING/QUIT + 拒收坏帧）。
 * 返回 0 全部通过，-1 有失败项；结果同时以 [SIM][SELFTEST] 行打到日志。 */
int ui_sim_host_bridge_selftest(const ui_app_args_t * args,
                               const ui_product_descriptor_t * desc);

#ifdef __cplusplus
}
#endif

#endif /* UI_APP_SIM_HOST_BRIDGE_H */
