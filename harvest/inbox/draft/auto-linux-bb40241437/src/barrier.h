// AUTO-DRAFT from torvalds/linux PR #a7074f67f842e58e67310f62c9c6cf7f575798ec
	__mask; })

#ifdef CONFIG_X86_CMOV
/* See ternary_nospec() */
static __always_inline unsigned long __ternary_nospec(unsigned long cond,
		unsigned long a, unsigned long b)
{
	asm("test %[cond],%[cond]\n\t"
	    "cmovne %[a],%[b]"
	    : [b] "+r" (b)
/* …（同文件无关代码省略）… */
static __always_inline unsigned long __ternary_nospec_eq(unsigned long x,
		unsigned long y, unsigned long eq, unsigned long ne)
{
	asm("cmp %[y],%[x]\n\t"
	    "cmove %[eq],%[ne]"
	    : [ne] "+r" (ne)
/* …（同文件无关代码省略）… */
#define __ternary_nospec_eq __ternary_nospec_eq
