// AUTO-DRAFT from sqlite/sqlite PR #152da2a6123ffc311ffdf24a843fe0f3360a43c0
typedef unsigned char  u8;
typedef unsigned int   u32;
/* …（同文件无关代码省略）… */
typedef sqlite3_int64 i64;
/* …（同文件无关代码省略）… */
typedef struct Fts5Buffer Fts5Buffer;
/* …（同文件无关代码省略）… */
  int nSpace;
};
  // <<< BUG ANCHOR
int sqlite3Fts5BufferSize(int*, Fts5Buffer*, u32);
void sqlite3Fts5BufferAppendVarint(int*, Fts5Buffer*, i64);
void sqlite3Fts5BufferAppendBlob(int*, Fts5Buffer*, u32, const u8*);
void sqlite3Fts5BufferAppendString(int *, Fts5Buffer*, const char*);
