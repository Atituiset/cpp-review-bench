// AUTO-DRAFT from sqlite/sqlite PR #002a9ab0b6f5e3c3fb9c49832db6d914e476540d
double sqlite3VdbeRealValue(Mem*);
int sqlite3MemRealValueRC(Mem*, double*);
int sqlite3VdbeBooleanValue(Mem*, int ifNull);
void sqlite3VdbeIntegerAffinity(Mem*,int bFromText);  // <<< BUG ANCHOR
int sqlite3VdbeMemRealify(Mem*);
int sqlite3VdbeMemNumerify(Mem*);
int sqlite3VdbeMemCast(Mem*,u8,u8);
