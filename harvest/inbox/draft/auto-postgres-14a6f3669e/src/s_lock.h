// AUTO-DRAFT from postgres/postgres PR #51965055b6a9581cb3585585a858b29825b4030b
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdlib.h>

 *
 *	int TAS_SPIN(slock_t *lock)
 *		Like TAS(), but this version is used when waiting for a lock
 *		previously found to be contended.  By default, this is the
 *		same as TAS(), but on some architectures it's better to poll a
 *		contended lock using an unlocked instruction and retry the
 *		atomic test-and-set only when it appears free.
 *
 *	TAS() and TAS_SPIN() are NOT part of the API, and should never be called
 *	directly.  A platform must provide either S_LOCK() or a TAS() for the
/* …（同文件无关代码省略）… */
typedef unsigned char slock_t;

#define TAS(lock) tas(lock)

/*
 * On x86-64, it's a win to use a non-locking test before the xchg proper,
 * but only when spinning.  32-bit x86 uses the same approach, although it
 * has not been tested there.
 *
 * See also Implementing Scalable Atomic Locks for Multi-Core Intel(tm) EM64T
 * and IA32, by Michael Chynoweth and Mary R. Lee. As of this writing, it is
 * available at:
 * http://software.intel.com/en-us/articles/implementing-scalable-atomic-locks-for-multi-core-intel-em64t-and-ia32-architectures
 */
#define TAS_SPIN(lock)    (*(lock) ? 1 : TAS(lock))

static inline int
tas(volatile slock_t *lock)
{
	slock_t		_res = 1;

	__asm__ __volatile__(
		"	lock			\n"
		"	xchgb	%0,%1	\n"
:		"+q"(_res), "+m"(*lock)
:		/* no inputs */
:		"memory", "cc");
	return (int) _res;
}
/* …（同文件无关代码省略）… */
static inline void
spin_delay(void)
{
	/*
	 * "rep; nop" is the PAUSE instruction, i.e., a NOP that hints to the
	 * processor that we are in a spin-wait loop.
	 */
	__asm__ __volatile__(
		" rep; nop			\n");
}
/* …（同文件无关代码省略）… */
/*
 * For ARM/ARM64, we use the "no platform-specific knowledge" flavors below,
 * which use __sync_lock_test_and_set() and friends.  However, we do use a
 * custom TAS_SPIN() and SPIN_DELAY() for ARM64.
 */
#if defined(__aarch64__)

/*
 * On ARM64, it's a win to use a non-locking test before the TAS proper.  It
 * may be a win on 32-bit ARM, too, but nobody's tested it yet.
 */
#define TAS_SPIN(lock)	(*(lock) ? 1 : TAS(lock))

#define SPIN_DELAY() spin_delay()

static inline void
/* …（同文件无关代码省略）… */

#define TAS(lock) tas(lock)

/* On PPC, it's a win to use a non-locking test before the lwarx */
#define TAS_SPIN(lock)	(*(lock) ? 1 : TAS(lock))

/*
 * The second operand of addi can hold a constant zero or a register number,
 * hence constraint "=&b" to avoid allocating r0.  "b" stands for "address
/* …（同文件无关代码省略）… */
 * so we only provide a default when there is a TAS to base it on.
 */
#if !defined(TAS_SPIN) && defined(TAS)
#define TAS_SPIN(lock)	TAS(lock)
#endif	 /* ! TAS_SPIN && TAS */

