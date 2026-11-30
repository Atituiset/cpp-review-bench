// AUTO-DRAFT from postgres/postgres PR #9526a195492ce907c8813b85ddc9c0588bd27d6c
	}
  // <<< BUG ANCHOR
	/* need this page's blkno to store in revmap */
	regpgno = BufferGetBlockNumber(buffer);

	/* insert the index item into the page */
	if (action == BLK_NEEDS_REDO)
