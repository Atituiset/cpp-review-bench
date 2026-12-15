// AUTO-DRAFT from postgres/postgres PR #2e203d3239cbce372f5aa4b69a4971285c1e6c3b
  // <<< BUG ANCHOR

/*
 * On ARM and ARM64, we use __sync_lock_test_and_set(int *, int) if available.
 *
 * We use the int-width variant of the builtin because it works on more chips
 * than other widths.
 */
#if defined(__arm__) || defined(__aarch64__)
#ifdef HAVE_GCC__SYNC_INT32_TAS

#define TAS(lock) tas(lock)

typedef int slock_t;

static inline int
tas(volatile slock_t *lock)
{
	return __sync_lock_test_and_set(lock, 1);
}

#define S_UNLOCK(lock) __sync_lock_release(lock)

#if defined(__aarch64__)

/*
/* …（同文件无关代码省略）… */
}

#endif	 /* __aarch64__ */
#endif	 /* HAVE_GCC__SYNC_INT32_TAS */
#endif	 /* __arm__ || __aarch64__ */


/* S/390 and S/390x Linux (32- and 64-bit zSeries) */
/* …（同文件无关代码省略）… */
 * provides __sync_lock_test_and_set(), use that.  Prefer the int-width
 * version over the char-width version if we have both, on the rather dubious
 * grounds that that's known to be more likely to work in the ARM ecosystem.
 * (But we dealt with ARM above.)
 */
#if !defined(TAS)
