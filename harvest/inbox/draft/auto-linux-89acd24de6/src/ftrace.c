// AUTO-DRAFT from torvalds/linux PR #93204efc930bd7e1d6c4ac323e77b7d1bd856023
		limit--;

		if (is_ra_save_ins(insn))
			*ra_off = -((1 << 12) - insn->reg2i12_format.immediate);

	} while (!is_stack_alloc_ins(insn) && limit);
