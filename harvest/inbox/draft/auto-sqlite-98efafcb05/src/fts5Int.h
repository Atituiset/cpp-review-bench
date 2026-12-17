// AUTO-DRAFT from sqlite/sqlite PR #2f98790dd224128726c92a5771334d50fbab5f3a
** field that occurs at the start of each leaf page (see fts5_index.c). */
#define FTS5_MAX_TOKEN_SIZE 32768

/*
** Maximum number of prefix indexes on single FTS5 table. This must be
** less than 32. If it is set to anything large than that, an #error
