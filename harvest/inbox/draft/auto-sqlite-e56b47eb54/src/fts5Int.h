// AUTO-DRAFT from sqlite/sqlite PR #eb5e32b2a02b11be31aa2bd402ea500a65965ef8
typedef struct Fts5Index Fts5Index;
/* …（同文件无关代码省略）… */
int sqlite3Fts5IndexInit(sqlite3*);

int sqlite3Fts5IndexSetCookie(Fts5Index*, int);

/*
** Return the total number of entries read from the %_data table by 
