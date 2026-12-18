/*
 * 【传输层｜环形事件队列实现】经典"互斥锁 + 双条件变量"有界缓冲区：
 *   - 生产者（sysv rx 线程/模拟器注入）：push，满时睡 not_full；
 *   - 消费者（UI 线程）：pop 非阻塞取件，wait 空时睡 not_empty；
 *   - 退出：stop 置 stopped 并【广播】两个条件变量，任何睡在队列上的
 *     线程都会醒来并观察到 stopped，从而结束阻塞——这是 Linux 三线程
 *     模型退出唤醒机制的一半（另一半是 runtime->quit 原子标志）。
 * 所有状态只在持有 mutex 时读写；条件变量用 while 循环防伪唤醒。
 */
#include "ui/ipc/transport/event_queue.h"

#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

typedef struct {
    ui_ipc_event_t  items[UI_IPC_EVENT_QUEUE_CAPACITY];
    ROE_SIZE        read_index;
    ROE_SIZE        write_index;
    ROE_SIZE        count;            /* 显式计数区分满/空（读写指针相等时二者皆可） */
    int             stopped;          /* 退出标志：置位后 push/wait 不再阻塞 */
    int             cond_initialized; /* not_empty 时钟惰性初始化只执行一次 */
    int             use_monotonic;    /* not_empty 实际绑定的时钟是否为 MONOTONIC */
    pthread_mutex_t mutex;
    pthread_cond_t  not_full;  /* 生产者等待队列：pop 腾出槽位后 signal */
    pthread_cond_t  not_empty; /* 消费者等待队列：push 入队/stop 后 signal/broadcast */
} event_queue_state_t;

/* 静态初始化保证 init 之前 mutex/cond 已可用（init 本身也要拿锁）。 */
static event_queue_state_t s_queue = {
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .not_full = PTHREAD_COND_INITIALIZER,
    .not_empty = PTHREAD_COND_INITIALIZER,
};

/*
 * 惰性把 not_empty 重建为 CLOCK_MONOTONIC 时钟（必须持 mutex 调用，
 * 函数名 _locked 后缀即此约定）。
 * WHY：wait 用 pthread_cond_timedwait 传"绝对时刻"，默认 REALTIME 时钟
 * 会被系统改时间/NTP 跳变影响（墙钟前拨则久睡不醒，后拨则立刻超时）；
 * MONOTONIC 不受改时间影响。只重建 not_empty——not_full 上是无超时
 * wait，与时钟无关。重建发生在 init（任何线程开始等待之前），因此
 * 对"正在使用中的 cond 重新 init"这一未定义行为是安全的；
 * setclock/init 任一步失败则退回 REALTIME（use_monotonic=0），
 * wait 侧据此选择匹配的 clock_gettime 时钟。
 */
static void ensure_cond_clock_locked(void)
{
    if(s_queue.cond_initialized) return;

#if defined(__linux__) && defined(CLOCK_MONOTONIC)
    pthread_condattr_t attr;
    if(pthread_condattr_init(&attr) == 0) {
        if(pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) == 0 &&
           pthread_cond_destroy(&s_queue.not_empty) == 0) {
            /* 先销毁静态初始化的 cond 再按 MONOTONIC 重建，避免对已初始化对象重复 init */
            if(pthread_cond_init(&s_queue.not_empty, &attr) == 0) {
                s_queue.use_monotonic = 1;
            } else {
                (void)pthread_cond_init(&s_queue.not_empty, NULL);
            }
        }
        pthread_condattr_destroy(&attr);
    }
#endif
    s_queue.cond_initialized = 1;
}

/* 初始化/复位（主线程）。broadcast 唤醒可能残留的旧等待者，
 * 让它们重新观察复位后的状态（重启场景）。 */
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

/* 退出唤醒核心（任意线程：信号线程/收包线程/主线程失败路径均可调）：
 * 持锁置 stopped 后【广播】两个条件变量——睡在 not_full 的生产者
 * 与睡在 not_empty 的 UI 线程都会醒来并在 while 条件里看到 stopped。 */
void ui_ipc_event_queue_stop(void)
{
    pthread_mutex_lock(&s_queue.mutex);
    s_queue.stopped = 1;
    pthread_cond_broadcast(&s_queue.not_full);
    pthread_cond_broadcast(&s_queue.not_empty);
    pthread_mutex_unlock(&s_queue.mutex);
}

/* 入队（生产者线程）。满时睡 not_full 形成背压；while 防伪唤醒；
 * stopped 优先于满判断，保证退出时不会卡死在满队列上。 */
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
    /* signal 即可：只需唤醒一个消费者（实际只有 UI 线程消费），
     * 同时这也是把 UI 线程从 wait 休眠中提前叫醒的路径。 */
    pthread_cond_signal(&s_queue.not_empty);
    pthread_mutex_unlock(&s_queue.mutex);
    return ROE_SUCCESS;
}

/* 非阻塞出队（UI 线程）：空则立即失败，绝不在此睡眠（见 wait）。 */
/* 非阻塞入队（生产者线程，高频周期通知专用）：满时覆盖最旧一条，
 * 保证 rx 线程永不因 UI 卡顿而阻塞；stopped 时返回失败。 */
ROE_S32 ui_ipc_event_queue_push_drop_oldest(const ui_ipc_event_t * event)
{
    if(event == NULL) return ROE_FAILURE;

    pthread_mutex_lock(&s_queue.mutex);
    if(s_queue.stopped) {
        pthread_mutex_unlock(&s_queue.mutex);
        return ROE_FAILURE;
    }
    if(s_queue.count == UI_IPC_EVENT_QUEUE_CAPACITY) {
        s_queue.read_index = (s_queue.read_index + 1U) % UI_IPC_EVENT_QUEUE_CAPACITY;
        s_queue.count--;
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

/*
 * UI 线程空闲休眠：队列空且未 stopped 时，在 not_empty 上
 * timedwait 至"当前时刻 + timeout_ms"的绝对期限。
 * 关键点：clock_gettime 用的时钟必须与 not_empty 绑定的时钟一致
 * （见 ensure_cond_clock_locked），否则绝对期限换算错误。
 * 醒来路径：push 的 signal（有新事件）、stop 的 broadcast（退出）、
 * 超时（继续跑 LVGL 定时器）。返回值只表示"队列是否非空"，不取元素。
 */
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
            if(rc == ETIMEDOUT) break; /* 到期：按当前队列状态返回 */
            if(rc != 0) {
                pthread_mutex_unlock(&s_queue.mutex);
                return ROE_FAILURE;
            }
            /* rc==0：可能是伪唤醒，回到 while 重新检查条件 */
        }
    }

    ROE_S32 result = (s_queue.count > 0U) ? ROE_SUCCESS : ROE_FAILURE;
    pthread_mutex_unlock(&s_queue.mutex);
    return result;
}
