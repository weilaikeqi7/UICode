#include "ui/ipc/transport/event_queue.h"

#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

typedef struct {
    ui_ipc_event_t  items[UI_IPC_EVENT_QUEUE_CAPACITY];
    ROE_SIZE        read_index;
    ROE_SIZE        write_index;
    ROE_SIZE        count;
    int             stopped;
    int             cond_initialized;
    int             use_monotonic;
    pthread_mutex_t mutex;
    pthread_cond_t  not_full;
    pthread_cond_t  not_empty;
} event_queue_state_t;

static event_queue_state_t s_queue = {
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .not_full = PTHREAD_COND_INITIALIZER,
    .not_empty = PTHREAD_COND_INITIALIZER,
};

static void ensure_cond_clock_locked(void)
{
    if(s_queue.cond_initialized) return;

#if defined(__linux__) && defined(CLOCK_MONOTONIC)
    pthread_condattr_t attr;
    if(pthread_condattr_init(&attr) == 0) {
        if(pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) == 0 &&
           pthread_cond_init(&s_queue.not_empty, &attr) == 0) {
            s_queue.use_monotonic = 1;
        }
        pthread_condattr_destroy(&attr);
    }
#endif
    s_queue.cond_initialized = 1;
}

ROE_S32 ui_ipc_event_queue_init(void)
{
    pthread_mutex_lock(&s_queue.mutex);
    ensure_cond_clock_locked();
    s_queue.read_index = 0U;
    s_queue.write_index = 0U;
    s_queue.count = 0U;
    s_queue.stopped = 0;
    pthread_cond_broadcast(&s_queue.not_full);
    pthread_cond_broadcast(&s_queue.not_empty);
    pthread_mutex_unlock(&s_queue.mutex);
    return ROE_SUCCESS;
}

void ui_ipc_event_queue_stop(void)
{
    pthread_mutex_lock(&s_queue.mutex);
    s_queue.stopped = 1;
    pthread_cond_broadcast(&s_queue.not_full);
    pthread_cond_broadcast(&s_queue.not_empty);
    pthread_mutex_unlock(&s_queue.mutex);
}

ROE_S32 ui_ipc_event_queue_push(const ui_ipc_event_t * event)
{
    if(event == NULL) return ROE_FAILURE;

    pthread_mutex_lock(&s_queue.mutex);
    while(s_queue.count == UI_IPC_EVENT_QUEUE_CAPACITY && !s_queue.stopped) {
        pthread_cond_wait(&s_queue.not_full, &s_queue.mutex);
    }
    if(s_queue.stopped) {
        pthread_mutex_unlock(&s_queue.mutex);
        return ROE_FAILURE;
    }

    memcpy(&s_queue.items[s_queue.write_index], event, sizeof(*event));
    s_queue.write_index = (s_queue.write_index + 1U) % UI_IPC_EVENT_QUEUE_CAPACITY;
    s_queue.count++;
    pthread_cond_signal(&s_queue.not_empty);
    pthread_mutex_unlock(&s_queue.mutex);
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_event_queue_pop(ui_ipc_event_t * event)
{
    if(event == NULL) return ROE_FAILURE;

    pthread_mutex_lock(&s_queue.mutex);
    if(s_queue.count == 0U) {
        pthread_mutex_unlock(&s_queue.mutex);
        return ROE_FAILURE;
    }

    memcpy(event, &s_queue.items[s_queue.read_index], sizeof(*event));
    s_queue.read_index = (s_queue.read_index + 1U) % UI_IPC_EVENT_QUEUE_CAPACITY;
    s_queue.count--;
    pthread_cond_signal(&s_queue.not_full);
    pthread_mutex_unlock(&s_queue.mutex);
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_event_queue_wait(ROE_U32 timeout_ms)
{
    struct timespec timeout;
    pthread_mutex_lock(&s_queue.mutex);
    ensure_cond_clock_locked();

    if(s_queue.count == 0U && !s_queue.stopped && timeout_ms > 0U) {
#if defined(__linux__) && defined(CLOCK_MONOTONIC)
        clockid_t clk = s_queue.use_monotonic ? CLOCK_MONOTONIC : CLOCK_REALTIME;
#else
        clockid_t clk = CLOCK_REALTIME;
#endif
        if(clock_gettime(clk, &timeout) != 0) {
            pthread_mutex_unlock(&s_queue.mutex);
            return ROE_FAILURE;
        }
        timeout.tv_sec += (time_t)(timeout_ms / 1000U);
        timeout.tv_nsec += (long)(timeout_ms % 1000U) * 1000000L;
        if(timeout.tv_nsec >= 1000000000L) {
            timeout.tv_sec++;
            timeout.tv_nsec -= 1000000000L;
        }

        while(s_queue.count == 0U && !s_queue.stopped) {
            int rc = pthread_cond_timedwait(&s_queue.not_empty, &s_queue.mutex, &timeout);
            if(rc == ETIMEDOUT) break;
            if(rc != 0) {
                pthread_mutex_unlock(&s_queue.mutex);
                return ROE_FAILURE;
            }
        }
    }

    ROE_S32 result = (s_queue.count > 0U) ? ROE_SUCCESS : ROE_FAILURE;
    pthread_mutex_unlock(&s_queue.mutex);
    return result;
}
