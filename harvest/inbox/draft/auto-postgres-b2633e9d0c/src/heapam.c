// AUTO-DRAFT from postgres/postgres PR #b194e239b3746d7902f12193f93f7c763ae322b6
			 * ---
			 */
			scan->rs_read_stream =
				read_stream_begin_relation(READ_STREAM_SEQUENTIAL |  // <<< BUG ANCHOR
										   READ_STREAM_USE_BATCHING,
										   scan->rs_strategy,
										   scan->rs_base.rs_rd,
