// AUTO-DRAFT from torvalds/linux PR #3dbdc13bd4b313b3d94c0f719378a4641a39db46
	copy = iov_iter_alignment(iter) &
			blk_lim_dma_alignment_and_pad(&q->limits);

	if (blk_queue_pci_p2pdma(q))
		extraction_flags |= ITER_ALLOW_P2PDMA;
