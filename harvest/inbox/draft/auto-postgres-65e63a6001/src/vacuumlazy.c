// AUTO-DRAFT from postgres/postgres PR #1ed5efcde5882fd8b4f9ae66fbc20be155912620
		 * Count an eagerly scanned page as a failure or a success.
		 *
		 * Only lazy_scan_prune() freezes pages, so if we didn't get the
		 * cleanup lock, we won't have frozen the page. If we did get the lock,
		 * count it as a failure unless we newly set the page all-frozen in the VM.
		 *
		 * We could gather more information from lazy_scan_noprune() about
		 * whether or not there were tuples with XIDs or MXIDs older than the
