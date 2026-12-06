// AUTO-DRAFT from torvalds/linux PR #b95a6d4916b4ac6812a0d7b848b04d3bff185d83

	if (bio_flagged(bio, BIO_TRACE_COMPLETION))
		bio_set_flag(split, BIO_TRACE_COMPLETION);

	return split;
}
