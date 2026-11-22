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

typedef struct {
    const ui_product_descriptor_t * desc;
    ui_runtime_ctx_t *              runtime;
} ui_thread_arg_t;

static void * ui_thread_main(void * arg)
{
    ui_thread_arg_t * ctx = (ui_thread_arg_t *)arg;
    ui_runtime_ctx_t * runtime = ctx->runtime;

    if(ctx->desc != NULL && ctx->desc->on_ipc_ready != NULL) {
        ctx->desc->on_ipc_ready();
    }

    while(!atomic_load(&runtime->quit)) {
        (void)ui_ipc_process_pending_events();

        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == 0U) idle_ms = 1U;
        if(idle_ms > 1000U) idle_ms = 1000U;
        (void)ui_ipc_event_queue_wait(idle_ms);
    }
    return NULL;
}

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
            atomic_store(&runtime->quit, 1);
            ui_ipc_event_queue_stop();
            return NULL;
        case SIGTSTP:
            raise(SIGSTOP);
            break;
        default:
            break;
        }
    }
    return NULL;
}

ROE_S32 ui_runtime_run_linux(const ui_product_descriptor_t * desc,
                             const ui_app_args_t * args,
                             ui_runtime_ctx_t * runtime)
{
    if(desc == NULL || args == NULL || runtime == NULL) return ROE_FAILURE;

    UI_LOG_USER("[APP][INIT] starting Linux UI runtime (%s)", desc->display_name);
    (void)ui_ipc_event_queue_init();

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
    int ui_ok = (rx_ok && pthread_create(&ui_tid, NULL, ui_thread_main, &ui_arg) == 0);

    if(!sig_ok || !rx_ok || !ui_ok) {
        UI_LOG_ERROR("[APP][INIT] failed to start runtime threads");
        atomic_store(&runtime->quit, 1);
        ui_ipc_event_queue_stop();
    }

    /*
     * 无死锁且无竞态的严格退出顺序：
     *   1) 先等待 ui_thread 退出（或 rx_thread 出错置 quit+stop 唤醒 ui_thread）；
     *   2) ui_thread 停止后再发 Register(0)，彻底消除退出态业务发包竞态；
     *   3) 再 stop_queue 唤醒可能阻塞在满队列 push 的 rx_thread 并 join；
     *   4) 最后回收 signal_thread。
     */
    if(ui_ok) pthread_join(ui_tid, NULL);

    atomic_store(&runtime->quit, 1);
    ui_ipc_event_queue_stop();
    ui_ipc_sysv_unregister(runtime);

    if(rx_ok) pthread_join(rx_tid, NULL);
    if(sig_ok) {
        pthread_cancel(sig_tid);
        pthread_join(sig_tid, NULL);
    }

    UI_LOG_USER("[APP][EXIT] Linux UI runtime stopped");
    return (sig_ok && rx_ok && ui_ok) ? ROE_SUCCESS : ROE_FAILURE;
}
