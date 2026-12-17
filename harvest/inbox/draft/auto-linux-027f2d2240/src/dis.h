// AUTO-DRAFT from torvalds/linux PR #0f2b538a0e6998c94dc02dcd241df4fd668255a5
  // <<< BUG ANCHOR
#include <asm/dis-defs.h>

static inline int insn_length(unsigned char code)
{
	return ((((int) code + 64) >> 7) + 1) << 1;
}
