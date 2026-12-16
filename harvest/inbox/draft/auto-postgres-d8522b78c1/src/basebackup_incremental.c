// AUTO-DRAFT from postgres/postgres PR #248ecaffc879230b40498ad5016c8a312887a691
	BlockNumber limit_block;
	BlockNumber start_blkno;
	BlockNumber stop_blkno;
	RelFileLocator rlocator;
	BlockRefTableEntry *brtentry;
	unsigned	i;
/* …（同文件无关代码省略）… */
								segno, size));
  // <<< BUG ANCHOR
	/*
	 * This will write *absolute* block numbers into the output array, but
	 * we'll transpose them below.
	 */
	nblocks = BlockRefTableEntryGetBlocks(brtentry, start_blkno, stop_blkno,
										  relative_block_numbers, RELSEG_SIZE);
	Assert(nblocks <= RELSEG_SIZE);

	/*
/* …（同文件无关代码省略）… */
		 * treat blocks from older backups as valid current contents even if
		 * they were subsequently truncated away.
		 */
		if (*truncation_block_length < relative_limit)
			*truncation_block_length = relative_limit;

		/*
		 * We also can't set a truncation_block_length in excess of the
		 * segment size, since the reconstructed file can't be larger than
		 * that.
		 */
		if (*truncation_block_length > RELSEG_SIZE)
			*truncation_block_length = RELSEG_SIZE;
	}

	/* Send it incrementally. */
	return BACK_UP_FILE_INCREMENTALLY;
}
