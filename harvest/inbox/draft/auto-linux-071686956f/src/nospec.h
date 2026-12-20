// AUTO-DRAFT from torvalds/linux PR #d36794e015336c3d3a3778e05a34d58dc3a0ebf6
static inline unsigned long array_index_mask_nospec(unsigned long index,
						    unsigned long size)
{
	/*
	 * Always calculate and emit the mask even if the compiler
	 * thinks the mask is not needed. The compiler does not take
	 * into account the value of @index under speculation.
	 */
	OPTIMIZER_HIDE_VAR(index);
	return ~(long)(index | (size - 1UL - index)) >> (BITS_PER_LONG - 1);  // <<< BUG ANCHOR
}
#endif
