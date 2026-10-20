#include "ui_ipc_event_queue.h"

#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

typedef struct {
    UiIpcEvent items[UI_IPC_EVENT_QUEUE_CAPACITY];
    ROE_SIZE read_index;
    ROE_SIZE write_index;
    ROE_SIZE count;
    int stopped;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} UiIpcEventQueueState;

static UiIpcEventQueueState g_eventQueue = {
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .not_full = PTHREAD_COND_INITIALIZER,
    .not_empty = PTHREAD_COND_INITIALIZER,
};

ROE_S32 ui_ipc_event_queue_init(void)
{
    pthread_mutex_lock(&g_eventQueue.mutex);
    g_eventQueue.read_index = 0;
    g_eventQueue.write_index = 0;
    g_eventQueue.count = 0;
    g_eventQueue.stopped = 0;
    pthread_cond_broadcast(&g_eventQueue.not_full);
    pthread_cond_broadcast(&g_eventQueue.not_empty);
    pthread_mutex_unlock(&g_eventQueue.mutex);
    return ROE_SUCCESS;
}

void ui_ipc_event_queue_stop(void)
{
    pthread_mutex_lock(&g_eventQueue.mutex);
    g_eventQueue.stopped = 1;
    pthread_cond_broadcast(&g_eventQueue.not_full);
    pthread_cond_broadcast(&g_eventQueue.not_empty);
    pthread_mutex_unlock(&g_eventQueue.mutex);
}

ROE_S32 ui_ipc_event_queue_push(const UiIpcEvent * event)
{
    if(!event) return ROE_FAILURE;

    pthread_mutex_lock(&g_eventQueue.mutex);
    while(g_eventQueue.count == UI_IPC_EVENT_QUEUE_CAPACITY && !g_eventQueue.stopped) {
        pthread_cond_wait(&g_eventQueue.not_full, &g_eventQueue.mutex);
    }

    if(g_eventQueue.stopped) {
        pthread_mutex_unlock(&g_eventQueue.mutex);
        return ROE_FAILURE;
    }

    memcpy(&g_eventQueue.items[g_eventQueue.write_index], event, sizeof(*event));
    g_eventQueue.write_index = (g_eventQueue.write_index + 1U) % UI_IPC_EVENT_QUEUE_CAPACITY;
    g_eventQueue.count++;
    pthread_cond_signal(&g_eventQueue.not_empty);
    pthread_mutex_unlock(&g_eventQueue.mutex);
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_event_queue_pop(UiIpcEvent * event)
{
    if(!event) return ROE_FAILURE;

    pthread_mutex_lock(&g_eventQueue.mutex);
    if(g_eventQueue.count == 0U) {
        pthread_mutex_unlock(&g_eventQueue.mutex);
        return ROE_FAILURE;
    }

    memcpy(event, &g_eventQueue.items[g_eventQueue.read_index], sizeof(*event));
    g_eventQueue.read_index = (g_eventQueue.read_index + 1U) % UI_IPC_EVENT_QUEUE_CAPACITY;
    g_eventQueue.count--;
    pthread_cond_signal(&g_eventQueue.not_full);
    pthread_mutex_unlock(&g_eventQueue.mutex);
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_event_queue_wait(ROE_U32 timeout_ms)
{
    struct timespec timeout;
    int wait_result = 0;

    pthread_mutex_lock(&g_eventQueue.mutex);
    if(g_eventQueue.count == 0U && !g_eventQueue.stopped && timeout_ms > 0U) {
        if(clock_gettime(CLOCK_REALTIME, &timeout) != 0) {
            pthread_mutex_unlock(&g_eventQueue.mutex);
            return ROE_FAILURE;
        }

        timeout.tv_sec += timeout_ms / 1000U;
        timeout.tv_nsec += (long)(timeout_ms % 1000U) * 1000000L;
        if(timeout.tv_nsec >= 1000000000L) {
            timeout.tv_sec++;
            timeout.tv_nsec -= 1000000000L;
        }

        while(g_eventQueue.count == 0U && !g_eventQueue.stopped) {
            wait_result = pthread_cond_timedwait(&g_eventQueue.not_empty, &g_eventQueue.mutex, &timeout);
            if(wait_result == ETIMEDOUT) {
                break;
            }
            if(wait_result != 0) {
                pthread_mutex_unlock(&g_eventQueue.mutex);
                return ROE_FAILURE;
            }
        }
    }

    ROE_S32 result = (g_eventQueue.count > 0U) ? ROE_SUCCESS : ROE_FAILURE;
    pthread_mutex_unlock(&g_eventQueue.mutex);
    return result;
}
