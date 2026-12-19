// AUTO-DRAFT from sqlite/sqlite PR #152da2a6123ffc311ffdf24a843fe0f3360a43c0
typedef struct PrefixMerger PrefixMerger;
/* …（同文件无关代码省略）… */
#define FTS5_MERGE_NLIST 16
  PrefixMerger aMerger[FTS5_MERGE_NLIST];
  PrefixMerger *pHead = 0;
  int i;
  int nOut = 0;  // <<< BUG ANCHOR
  Fts5Buffer out = {0, 0, 0};
  Fts5Buffer tmp = {0, 0, 0};
  i64 iLastRowid = 0;
