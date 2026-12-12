// AUTO-DRAFT from torvalds/linux PR #017ef5d393833a8c12d45881a114330320984c28
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
extern int do_raw_write_trylock(rwlock_t *lock) __cond_acquires(true, lock);
 extern void do_raw_write_unlock(rwlock_t *lock) __releases(lock);
#else
# define do_raw_read_lock(rwlock)	do {__acquire_shared(lock); arch_read_lock(&(rwlock)->raw_lock); } while (0)
static inline int do_raw_read_trylock(rwlock_t *rwlock)
	__cond_acquires_shared(true, rwlock)
	__no_context_analysis
{
	return arch_read_trylock(&(rwlock)->raw_lock);
}
# define do_raw_read_unlock(rwlock)	do {arch_read_unlock(&(rwlock)->raw_lock); __release_shared(lock); } while (0)
# define do_raw_write_lock(rwlock)	do {__acquire(lock); arch_write_lock(&(rwlock)->raw_lock); } while (0)
static inline int do_raw_write_trylock(rwlock_t *rwlock)
	__cond_acquires(true, rwlock)
	__no_context_analysis
{
	return arch_write_trylock(&(rwlock)->raw_lock);
}
# define do_raw_write_unlock(rwlock)	do {arch_write_unlock(&(rwlock)->raw_lock); __release(lock); } while (0)
#endif

/*
