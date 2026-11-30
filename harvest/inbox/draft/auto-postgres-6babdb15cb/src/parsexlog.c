// AUTO-DRAFT from postgres/postgres PR #e6671a7489e933d5e8a5e0380a9e4fb0602d9141
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
  // <<< BUG ANCHOR
		if (xlogreader->seg.ws_tli != current_tli ||
			xlogreader->seg.ws_segno != current_segno)
		{
			char		xlogfname[MAXFNAMELEN];

			snprintf(xlogfname, MAXFNAMELEN, XLOGDIR "/");

			/* update current values */
			current_tli = xlogreader->seg.ws_tli;
			current_segno = xlogreader->seg.ws_segno;

			XLogFileName(xlogfname + sizeof(XLOGDIR),
						 current_tli, current_segno, WalSegSz);

			/* Track this filename as one to not remove */
			keepwal_add_entry(xlogfname);
