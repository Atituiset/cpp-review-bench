// AUTO-DRAFT from sqlite/sqlite PR #ddce6cc07a7ef0e507f6832c4b9611af4f8ff224
  if( schemaChange ){
    sqlite3ExpirePreparedStatements(db, 0);
    sqlite3ResetAllSchemasOfConnection(db);
  }
  sqlite3BtreeLeaveAll(db);
