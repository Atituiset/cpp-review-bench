// AUTO-DRAFT from sqlite/sqlite PR #18d88a276c203d0f28f8bcbeeb53b1ee73616b5e
** before it is finished by passing the sqlite3_recover handle to
** sqlite3_recover_finish(). This is not an error, but the final state
** of the output database, or the results of running the partial script
** delivered to the SQL callback, are undefined.
*/

#ifndef _SQLITE_RECOVER_H
#define _SQLITE_RECOVER_H
/* …（同文件无关代码省略）… */
typedef struct sqlite3_recover sqlite3_recover;
/* …（同文件无关代码省略）… */
** passed to this function are undefined.
**
** This function returns the same value as sqlite3_recover_errcode().
*/
int sqlite3_recover_finish(sqlite3_recover*);
