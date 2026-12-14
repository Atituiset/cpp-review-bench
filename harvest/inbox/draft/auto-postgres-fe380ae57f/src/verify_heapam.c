// AUTO-DRAFT from postgres/postgres PR #b194e239b3746d7902f12193f93f7c763ae322b6
		 * locks.
		 */
		stream_cb = block_range_read_stream_cb;
		stream_flags = READ_STREAM_SEQUENTIAL |  // <<< BUG ANCHOR
			READ_STREAM_FULL |
			READ_STREAM_USE_BATCHING;
		stream_data = &stream_skip_data.range;
