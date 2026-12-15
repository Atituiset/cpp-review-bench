// AUTO-DRAFT from postgres/postgres PR #adf981f7f6be8c23f39a6f04895d86285d0e6d64
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
			 */
			relative_blkno = incremental_blocks[ibindex++];
			cnt = read_file_data_into_buffer(sink, readfilename, fd,
											 relative_blkno * BLCKSZ,
											 BLCKSZ,
											 relative_blkno + segno * RELSEG_SIZE,
											 verify_checksum,
/* …（同文件无关代码省略）… */
static off_t
read_file_data_into_buffer(bbsink *sink, const char *readfilename, int fd,
						   off_t offset, size_t length, BlockNumber blkno,
						   bool verify_checksum, int *checksum_failures)
{
	off_t		cnt;
	int			i;
	char	   *page;

	/*
	 * When verifying checksums, try to read whole blocks, because we cannot
	 * verify checksums on partial blocks.
	 */
	Assert(sink->bbs_buffer_length >= BLCKSZ);
	length = Min(length, sink->bbs_buffer_length);
	if (verify_checksum && length > BLCKSZ)
		length -= length % BLCKSZ;

	/* Try to read some more data. */
	cnt = basebackup_read_file(fd, sink->bbs_buffer,
							   length, offset, readfilename);

	if (!verify_checksum)
		return cnt;

	/* Verify checksum for each whole block. */
	for (i = 0; i < cnt / BLCKSZ; i++)
	{
		size_t		reread_cnt;
		uint16		expected_checksum;

		/*
		 * The data checksum state can change at any point, so we need to
		 * re-check before each page.
		 */
		if (!backup_checksums_verifiable(sink->bbs_state->startptr))
			return cnt;

		page = sink->bbs_buffer + BLCKSZ * i;

		/* If the page is OK, go on to the next one. */
		if (verify_page_checksum(page, sink->bbs_state->startptr, blkno + i,
								 &expected_checksum))
			continue;

		/*
		 * Retry the block on the first failure.  It's possible that we read
		 * the first 4K page of the block just before postgres updated the
		 * entire block so it ends up looking torn to us. If, before we retry
		 * the read, the concurrent write of the block finishes, the page LSN
		 * will be updated and we'll realize that we should ignore this block.
		 *
		 * There's no guarantee that this will actually happen, though: the
		 * torn write could take an arbitrarily long time to complete.
		 * Retrying multiple times wouldn't fix this problem, either, though
		 * it would reduce the chances of it happening in practice. The only
		 * real fix here seems to be to have some kind of interlock that
		 * allows us to wait until we can be certain that no write to the
		 * block is in progress. Since we don't have any such thing right now,
		 * we just do this and hope for the best.
		 *
		 * The data checksum state may also have changed concurrently so check
		 * again.
		 */
		if (!backup_checksums_verifiable(sink->bbs_state->startptr))
			return cnt;
		reread_cnt =
			basebackup_read_file(fd, sink->bbs_buffer + BLCKSZ * i,
								 BLCKSZ, offset + BLCKSZ * i,
								 readfilename);
		if (reread_cnt != BLCKSZ)
		{
			/*
			 * If we hit end-of-file, a concurrent truncation must have
			 * occurred, so reduce cnt to reflect only the blocks already
			 * processed (with whatever part of this block we could still
			 * read), and break out of this loop.
			 */
			cnt = BLCKSZ * i + reread_cnt;
			break;
		}

		/* If the page now looks OK, go on to the next one. */
		if (verify_page_checksum(page, sink->bbs_state->startptr, blkno + i,
								 &expected_checksum))
			continue;

		/* Handle checksum failure. */
		(*checksum_failures)++;
		if (*checksum_failures <= 5)
			ereport(WARNING,
					(errmsg("checksum verification failed in "
							"file \"%s\", block %u: calculated "
							"%X but expected %X",
							readfilename, blkno + i, expected_checksum,
							((PageHeader) page)->pd_checksum)));
		if (*checksum_failures == 5)
			ereport(WARNING,
					(errmsg("further checksum verification "
							"failures in file \"%s\" will not "
							"be reported", readfilename)));
	}

	return cnt;
}
/* …（同文件无关代码省略）… */
static bool
backup_checksums_verifiable(XLogRecPtr start_lsn)
{
	return DataChecksumsNeedVerify() &&
		GetLastChecksumChangeRecPtr() <= start_lsn;
}
/* …（同文件无关代码省略）… */
static bool
verify_page_checksum(Page page, XLogRecPtr start_lsn, BlockNumber blkno,
					 uint16 *expected_checksum)
{
	PageHeader	phdr;
	uint16		checksum;

	/*
	 * Only check pages which have not been modified since the start of the
	 * base backup. Otherwise, they might have been written only halfway and
	 * the checksum would not be valid.  However, replaying WAL would
	 * reinstate the correct page in this case. We also skip completely new
	 * pages, since they don't have a checksum yet.
	 */
	if (PageIsNew(page) || PageGetLSN(page) >= start_lsn)
		return true;

	if (!backup_checksums_verifiable(start_lsn))
		return true;

	/* Perform the actual checksum calculation. */
	checksum = pg_checksum_page(page, blkno);

#ifdef USE_INJECTION_POINTS
	{
		/*
		 * Make it possible to test checksum verification failure without
		 * having to destroy data on disk.  There is cap on how many times we
		 * want to cause verification failure to make tests more interesting
		 * and less log intensive.  This makes it easy to test pg_basebackup
		 * with the command_checks_all test function.
		 */
		static int	hit = 0;

		if (IS_INJECTION_POINT_ATTACHED("basebackup-fail-checksum-verification"))
		{
			if (hit++ < 5)
			{
				checksum = 0;
				INJECTION_POINT_CACHED("basebackup-fail-checksum-verification",
									   NULL);
			}
		}
	}
#endif

	/* See whether it matches the value from the page. */
	phdr = (PageHeader) page;
	if (phdr->pd_checksum == checksum)
		return true;
	*expected_checksum = checksum;
	return false;
}
/* …（同文件无关代码省略）… */
static size_t
basebackup_read_file(int fd, char *buf, size_t nbytes, off_t offset,
					 const char *filename)
{
	size_t		transferred = 0;

	while (transferred < nbytes)
	{
		ssize_t		rc;

		pgstat_report_wait_start(WAIT_EVENT_BASEBACKUP_READ);
		rc = pg_pread(fd, buf + transferred, nbytes - transferred,
					  offset + transferred);
		pgstat_report_wait_end();

#ifdef SIMULAT
