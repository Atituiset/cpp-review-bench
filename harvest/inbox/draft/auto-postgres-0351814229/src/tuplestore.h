// AUTO-DRAFT from postgres/postgres PR #b7822f9992216f9aa85422337c15f1e7a8d6db72
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

typedef struct Tuplestorestate Tuplestorestate;
/* …（同文件无关代码省略）… */
extern bool tuplestore_skiptuples(Tuplestorestate *state,
								  int64 ntuples, bool forward);

extern int64 tuplestore_tuple_count(Tuplestorestate *state);

extern bool tuplestore_ateof(Tuplestorestate *state);
