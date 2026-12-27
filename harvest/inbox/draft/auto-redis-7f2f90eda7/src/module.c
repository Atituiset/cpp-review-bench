// AUTO-DRAFT from redis/redis PR #16543
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct RedisModuleCtx RedisModuleCtx;
/* …（同文件无关代码省略）… */
struct RedisModuleKey {
    RedisModuleCtx *ctx;
    redisDb *db;
    robj *key;      /* Key name object. */
    kvobj *kv;      /* Key-Value object, or NULL if the key was not found. */
    void *iter;     /* Iterator. */
    int mode;       /* Opening mode. */

    union {
        struct {
            /* List, use only if value->type == OBJ_LIST */
            listTypeEntry entry;   /* Current entry in iteration. */
            long index;            /* Current 0-based index in iteration. */
        } list;
        struct {
            /* Zset iterator, use only if value->type == OBJ_ZSET */
            uint32_t type;         /* REDISMODULE_ZSET_RANGE_* */
            zrangespec rs;         /* Score range. */
            zlexrangespec lrs;     /* Lex range. */
            uint32_t start;        /* Start pos for positional ranges. */
            uint32_t end;          /* End pos for positional ranges. */
            void *current;         /* Node, or B+ tree rank plus one. */
            int er;                /* Zset iterator end reached flag
                                       (true if end was reached). */
        } zset;
        struct {
            /* Stream, use only if value->type == OBJ_STREAM */
            streamID currentid;    /* Current entry while iterating. */
            int64_t numfieldsleft; /* Fields left to fetch for current entry. */
            int signalready;       /* Flag that signalKeyAsReady() is needed. */
        } stream;
    } u;
};
/* …（同文件无关代码省略）… */
#define REDISMODULE_ZSET_RANGE_NONE 0       /* This must always be 0. */
/* …（同文件无关代码省略）… */
int moduleCreateEmptyKey(RedisModuleKey *key, int type) {
    robj *obj;

    /* The key must be open for writing and non existing to proceed. */
    if (!(key->mode & REDISMODULE_WRITE) || key->kv)
        return REDISMODULE_ERR;

    switch(type) {
    case REDISMODULE_KEYTYPE_LIST:
        obj = createListListpackObject();
        break;
    case REDISMODULE_KEYTYPE_ZSET:
        obj = createZsetListpackObject();
        break;
    case REDISMODULE_KEYTYPE_HASH:
        obj = createHashObject();
        break;
    case REDISMODULE_KEYTYPE_STREAM:
        obj = createStreamObject();
        break;
    default: return REDISMODULE_ERR;
    }

    key->kv = dbAdd(key->db, key->key, &obj);
    if (type == REDISMODULE_KEYTYPE_STREAM)
        streamKeyLoaded(key->db, key->key, key->kv);
    moduleInitKeyTypeSpecific(key);
    return REDISMODULE_OK;
}
/* …（同文件无关代码省略）… */
static void moduleFreeKeyIterator(RedisModuleKey *key) {
    serverAssert(key->iter != NULL);
    switch (key->kv->type) {
    case OBJ_LIST:
        listTypeResetIterator(key->iter);
        zfree(key->iter);
        break;
    case OBJ_STREAM:
        streamIteratorStop(key->iter);
        zfree(key->iter);
        break;
    default: serverAssert(0); /* No key->iter for other types. */
    }
    key->iter = NULL;
}
/* …（同文件无关代码省略）… */
static void moduleFreeListIterator(void *data) {
    RedisModuleKey *key = (RedisModuleKey*)data;
    serverAssert(key->kv->type == OBJ_LIST);
    if (key->iter) moduleFreeKeyIterator(key);
}
/* …（同文件无关代码省略）… */
static void moduleInitKeyTypeSpecific(RedisModuleKey *key) {
    switch (key->kv->type) {
    case OBJ_ZSET: zsetKeyReset(key); break;
    case OBJ_STREAM: key->u.stream.signalready = 0; break;
    }
}
/* …（同文件无关代码省略）… */
int RM_ListPush(RedisModuleKey *key, int where, RedisModuleString *ele) {
    size_t oldsize = 0;
    if (!key || !ele) {
        errno = EINVAL;
        return REDISMODULE_ERR;
    } else if (key->kv != NULL && key->kv->type != OBJ_LIST) {
        errno = ENOTSUP;
        return REDISMODULE_ERR;
    } if (!(key->mode & REDISMODULE_WRITE)) {
        errno = EBADF;
        return REDISMODULE_ERR;
    }

    if (!(key->mode & REDISMODULE_WRITE)) return REDISMODULE_ERR;
    if (key->kv && key->kv->type != OBJ_LIST) return REDISMODULE_ERR;
    if (key->iter) moduleFreeKeyIterator(key);
    int existed = (key->kv != NULL);
    if (!existed) moduleCreateEmptyKey(key,REDISMODULE_KEYTYPE_LIST);
    if (server.memory_tracking_enabled)
        oldsize = kvobjAllocSize(key->kv);
    listTypeTryConversionAppend(key->kv, &ele, 0, 0, moduleFreeListIterator, key);
    listTypePush(key->kv, ele,
        (where == REDISMODULE_LIST_HEAD) ? LIST_HEAD : LIST_TAIL);
    int64_t l = listTypeLength(key->kv);
    updateKeysizesHist(key->db, OBJ_LIST, l-1, l);
    if (server.memory_tracking_enabled)
        updateSlotAllocSize(key->db, getKeySlot(key->key->ptr), key->kv, oldsize, kvobjAllocSize(key->kv));
    /* dbAdd() already signals a freshly created key; a push to a pre-existing
     * list must signal too (e.g. BLMOVEM EXACTLY waiting for more elements). */
    if (existed)
        signalKeyAsReadyNonEmptyList(key->db, key->key);
    return REDISMODULE_OK;
}
/* …（同文件无关代码省略）… */
        /* Insert before the first element => push head. */
        return RM_ListPush(key, REDISMODULE_LIST_HEAD, value);
    }
    if (server.memory_tracking_enabled)
        oldsize = kvobjAllocSize(key->kv);
    listTypeTryConversionAppend(key->kv, &value, 0, 0, moduleFreeListIterator, key);
/* …（同文件无关代码省略）… */
void zsetKeyReset(RedisModuleKey *key) {
    key->u.zset.type = REDISMODULE_ZSET_RANGE_NONE;
    key->u.zset.current = NULL;
    key->u.zset.er = 1;
}
