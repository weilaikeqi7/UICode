#include "ui_runtime.h"

#include "lvgl/lvgl.h"
#include "ui_ipc_event_queue.h"
#include "ui_ipc_receiver.h"
#include "ui_ipc_message.h"

#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <unistd.h>

static void * ui_thread_main(void * arg)
{
    GlobalParameters * parameters = arg;

    while(!atomic_load(&parameters->g_quit)) {
        ui_ipc_process_pending_events();

        uint32_t idle_time = lv_timer_handler();
        if(idle_time == 0U) idle_time = 1U;
        if(idle_time > 1000U) idle_time = 1000U;
        ui_ipc_event_queue_wait(idle_time);
    }

    return NULL;
}

static void * signal_thread_main(void * arg)
{
    GlobalParameters * parameters = arg;
    sigset_t signal_set;
    int signal_number;

    sigemptyset(&signal_set);
    sigaddset(&signal_set, SIGINT);
    sigaddset(&signal_set, SIGTSTP);
    sigaddset(&signal_set, SIGTERM);

    while(sigwait(&signal_set, &signal_number) == 0) {
        switch(signal_number) {
        case SIGINT:
        case SIGTERM:
            atomic_store(&parameters->g_quit, 1);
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

ROE_S32 ui_runtime_run_linux(GlobalParameters * parameters)
{
    pthread_t receiver_thread;
    pthread_t ui_thread;
    pthread_t signal_thread;
    int signal_thread_created;
    int receiver_thread_created;
    int ui_thread_created = 0;

    if(!parameters) return ROE_FAILURE;

    LV_LOG_USER("[APP][INIT] starting Linux UI runtime");
    ui_ipc_event_queue_init();
    signal_thread_created = pthread_create(&signal_thread, NULL, signal_thread_main, parameters) == 0;
    receiver_thread_created = pthread_create(&receiver_thread, NULL, ui_ipc_receiver_thread, parameters) == 0;

    while(receiver_thread_created && !atomic_load(&parameters->g_quit) &&
          !atomic_load(&parameters->ipc_ready)) {
        usleep(1000);
    }

    if(receiver_thread_created && atomic_load(&parameters->ipc_ready) &&
       !atomic_load(&parameters->g_quit)) {
        ui_thread_created = pthread_create(&ui_thread, NULL, ui_thread_main, parameters) == 0;
    }

    if(!signal_thread_created || !receiver_thread_created || !ui_thread_created) {
        LV_LOG_ERROR("[APP][INIT] failed to create application thread");
        atomic_store(&parameters->g_quit, 1);
        ui_ipc_event_queue_stop();
    }

    if(receiver_thread_created) pthread_join(receiver_thread, NULL);
    if(ui_thread_created) pthread_join(ui_thread, NULL);

    ui_ipc_event_queue_stop();
    if(signal_thread_created) {
        pthread_cancel(signal_thread);
        pthread_join(signal_thread, NULL);
    }

    LV_LOG_USER("[APP][EXIT] Linux UI runtime stopped");
    return (!signal_thread_created || !receiver_thread_created || !ui_thread_created) ? ROE_FAILURE : ROE_SUCCESS;
}
