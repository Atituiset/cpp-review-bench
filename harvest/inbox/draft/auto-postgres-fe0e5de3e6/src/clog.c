// AUTO-DRAFT from postgres/postgres PR #65ac47ad684fa498e4a73f260acf816e689f0253
#define XactCtl (&XactSlruDesc)
/* …（同文件无关代码省略）… */

		AdvanceOldestClogXid(xlrec.oldestXact);

		SimpleLruTruncate(XactCtl, xlrec.pageno);
	}
	else
