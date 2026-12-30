// AUTO-DRAFT from redis/redis PR #16351
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
static inline int streamReplyMaxsizeReached(client *c, long long maxsize, size_t emitted) {
    return maxsize && emitted > 0 && c->net_output_bytes_curr_cmd >= (size_t)maxsize;
}

/* Send the stream items in the specified range to the client 'c'. The range
 * the client will receive is between start and end inclusive, if 'count' is
 * non zero, no more than 'count' elements are sent.
/* …（同文件无关代码省略）… */
            /* Capture next pointer BEFORE modifications (pelListUpdate may reorder) */
            streamNACK *next = nack->pel_next;
            
            uint64_t idle = cmd_time_snapshot - nack->delivery_time;
            if (idle < (uint64_t)min_idle_time) break;

            if (streamReplyMaxsizeReached(c, maxsize, emitted_before + arraylen))
/* …（同文件无关代码省略）… */
                        min_pel_delivery_time = nack->delivery_time;
                    }

                    uint64_t idle = commandTimeSnapshot() - nack->delivery_time;
                    if (idle >= (uint64_t)min_idle_time) {
                        serve_claimed = 1;
                    }
/* …（同文件无关代码省略）… */
        while(count && raxNext(&ri) && memcmp(ri.key,endkey,ri.key_len) <= 0) {
            streamNACK *nack = ri.data;

            if (nack->consumer && minidle) {
                mstime_t this_idle = now - nack->delivery_time;
                if (this_idle < minidle) continue;
            }
/* …（同文件无关代码省略）… */

            /* Milliseconds elapsed since last delivery (-1 if unowned / NACKed). */
            mstime_t elapsed;
            if (nack->consumer) {
                elapsed = now - nack->delivery_time;
                if (elapsed < 0) elapsed = 0;
            } else {
                elapsed = -1;
/* …（同文件无关代码省略）… */
            j++;
            if (getLongLongFromObjectOrReply(c,c->argv[j],&deliverytime,
                "Invalid IDLE option argument for XCLAIM")
                != C_OK) goto cleanup;
            deliverytime = now - deliverytime;
        } else if (!strcasecmp(opt,"TIME") && moreargs) {
            j++;
/* …（同文件无关代码省略）… */
             * Note that the nack could be created by FORCE, in this
             * case there was no pre-existing entry and minidle should
             * be ignored, but in that case nack->consumer is NULL. */
            if (nack->consumer && minidle) {
                mstime_t this_idle = now - nack->delivery_time;
                if (this_idle < minidle) continue;
            }
/* …（同文件无关代码省略）… */
            continue;
        }

        if (nack->consumer && minidle) {
            mstime_t this_idle = now - nack->delivery_time;
            if (this_idle < minidle)
                continue;
/* …（同文件无关代码省略）… */
        raxSeek(&ri,"^",NULL,0);
        mstime_t now = commandTimeSnapshot();
        while(raxNext(&ri)) {
            streamConsumer *consumer = ri.data;
            mstime_t inactive = consumer->active_time != -1 ? now - consumer->active_time : consumer->active_time;
            mstime_t idle = now - consumer->seen_time;
            if (idle < 0) idle = 0;

            addReplyMapLen(c,4);
