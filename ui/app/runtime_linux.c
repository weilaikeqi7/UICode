/*
 * Linux/ARM 运行时：三线程模型。
 *   - ui_thread：LVGL 主循环 + IPC 事件派发（LVGL 非线程安全，只能在此线程调用）；
 *   - rx_thread：SysV 消息队列收包，解析后压入事件队列；
 *   - signal_thread：sigwait 同步接收进程信号，转成退出/挂起动作。
 * 线程间通过 runtime->quit（原子标志）+ 事件队列的 stop 广播协作退出。
 */
#include "ui/app/product_descriptor.h"
#include "ui/base/log.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/ipc/transport/event_queue.h"
#include "ui/ipc/transport/transport.h"

#include "lvgl/lvgl.h"

#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <unistd.h>

/* UI 线程启动参数：产品描述符 + 运行时上下文，生命周期由调用方保证覆盖整个线程运行期。 */
typedef struct {
    const ui_product_descriptor_t * desc;
    ui_runtime_ctx_t *              runtime;
} ui_thread_arg_t;

/* UI 主循环线程：处理 IPC 事件 + 驱动 LVGL，空闲时休眠等待事件唤醒。 */
static void * ui_thread_main(void * arg)
{
    ui_thread_arg_t * ctx = (ui_thread_arg_t *)arg;
    ui_runtime_ctx_t * runtime = ctx->runtime;

    /* IPC 通道就绪后的产品级初始化钩子（如上报注册、拉取初始状态）。 */
    if(ctx->desc != NULL && ctx->desc->on_ipc_ready != NULL) {
        ctx->desc->on_ipc_ready();
    }

    while(!atomic_load(&runtime->quit)) {
        (void)ui_ipc_process_pending_events();

        /* 按 LVGL 下一个定时器的到期时间休眠；钳位到 [1,1000]ms，
         * 避免 0 导致忙轮询、LV_NO_TIMER_READY 的超大值导致睡死。 */
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == 0U) idle_ms = 1U;
        if(idle_ms > 1000U) idle_ms = 1000U;
        /* 有 IPC 事件入队或 stop 广播时提前唤醒，否则超时后继续跑 LVGL。 */
        (void)ui_ipc_event_queue_wait(idle_ms);
    }
    return NULL;
}

/* 信号处理线程：SIGINT/SIGTSTP/SIGTERM 已在 linux_main.c 中用 pthread_sigmask
 * 全线程屏蔽，这里用 sigwait 同步接收，避免异步信号处理函数的重入限制。 */
static void * signal_thread_main(void * arg)
{
    ui_runtime_ctx_t * runtime = (ui_runtime_ctx_t *)arg;
    sigset_t set;
    int signo = 0;

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTSTP);
    sigaddset(&set, SIGTERM);

    while(sigwait(&set, &signo) == 0) {
        switch(signo) {
        case SIGINT:
        case SIGTERM:
            /* Ctrl+C / kill：置退出标志并广播 stop，唤醒 UI 线程走正常退出流程。 */
            atomic_store(&runtime->quit, 1);
            ui_ipc_event_queue_stop();
            return NULL;
        case SIGTSTP:
            /* Ctrl+Z：转成 SIGSTOP 挂起整个进程（恢复运行由 SIGCONT 完成）。 */
            raise(SIGSTOP);
            break;
        default:
            break;
        }
    }
    return NULL;
}

/*
 * Linux 运行时入口：建立 IPC 通道 -> 启动三线程 -> 阻塞等待退出 -> 按序回收。
 * 成功返回 ROE_SUCCESS；参数非法、通道打开失败或任一线程创建失败返回 ROE_FAILURE。
 */
ROE_S32 ui_runtime_run_linux(const ui_product_descriptor_t * desc,
                             const ui_app_args_t * args,
                             ui_runtime_ctx_t * runtime)
{
    if(desc == NULL || args == NULL || runtime == NULL) return ROE_FAILURE;

    UI_LOG_USER("[APP][INIT] starting Linux UI runtime (%s)", desc->display_name);
    (void)ui_ipc_event_queue_init();

    /* 打开 SysV 收发通道并向对端注册；失败则清理事件队列后直接退出。 */
    if(ui_ipc_sysv_open(runtime, args->send_key, args->recv_key) != ROE_SUCCESS) {
        atomic_store(&runtime->quit, 1);
        ui_ipc_event_queue_stop();
        return ROE_FAILURE;
    }

    pthread_t sig_tid;
    pthread_t rx_tid;
    pthread_t ui_tid;
    int sig_ok = (pthread_create(&sig_tid, NULL, signal_thread_main, runtime) == 0);
    int rx_ok = (pthread_create(&rx_tid, NULL, ui_ipc_sysv_receiver_thread, runtime) == 0);
    ui_thread_arg_t ui_arg = {.desc = desc, .runtime = runtime};
    /* 收包线程创建失败时不再启动 UI 线程，避免界面运行在无数据来源的状态。 */
    int ui_ok = (rx_ok && pthread_create(&ui_tid, NULL, ui_thread_main, &ui_arg) == 0);

    if(!sig_ok || !rx_ok || !ui_ok) {
        UI_LOG_ERROR("[APP][INIT] failed to start runtime threads");
        atomic_store(&runtime->quit, 1);
        ui_ipc_event_queue_stop();
    }

    /*
     * 无死锁且无竞态的严格退出顺序：
     *   1) 先等待 ui_thread 退出（或 rx_thread 出错置 quit+stop 唤醒 ui_thread）；
     *   2) 置 quit 并调 ui_ipc_event_queue_stop() 唤醒可能阻塞在满队列 push 的 rx_thread 并停队列；
     *   3) ui_thread 停止后再调 ui_ipc_sysv_unregister() 发 Register(0)，彻底消除退出态业务发包竞态，随后 join rx_thread；
     *   4) 最后回收 signal_thread。
     */
    if(ui_ok) pthread_join(ui_tid, NULL);

    atomic_store(&runtime->quit, 1);
    ui_ipc_event_queue_stop();
    ui_ipc_sysv_unregister(runtime);

    if(rx_ok) pthread_join(rx_tid, NULL);
    if(sig_ok) {
        /* sigwait 是取消点，pthread_cancel 可让阻塞等信号的线程安全退出。 */
        pthread_cancel(sig_tid);
        pthread_join(sig_tid, NULL);
    }

    UI_LOG_USER("[APP][EXIT] Linux UI runtime stopped");
    return (sig_ok && rx_ok && ui_ok) ? ROE_SUCCESS : ROE_FAILURE;
}
