// AUTO-DRAFT from redis/redis PR #16516
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdint.h>

typedef struct RedisModuleCtx RedisModuleCtx;
/* …（同文件无关代码省略）… */

typedef void (*RedisModuleTimerProc)(RedisModuleCtx *ctx, void *data);

/* The timer descriptor, stored as value in the radix tree. */
typedef struct RedisModuleTimer {
    RedisModule *module;                /* Module reference. */
/* …（同文件无关代码省略）… */
    }
    raxStop(&ri);

    /* Reschedule the next timer or cancel it. */
    if (next_period <= 0) next_period = 1;
    if (raxSize(Timers) > 0) {
        return next_period;
    } else {
/* …（同文件无关代码省略）… */
    timer->callback = callback;
    timer->data = data;
    timer->dbid = ctx->client ? ctx->client->db->id : 0;
    uint64_t expiretime = getMonotonicUs() + period * 1000;
    uint64_t key;
