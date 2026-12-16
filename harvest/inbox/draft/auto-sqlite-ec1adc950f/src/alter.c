// AUTO-DRAFT from sqlite/sqlite PR #b0bd9841a570a7548fe027cecb06ade67664dafd
  // <<< BUG ANCHOR
  /* figure out how many UTF-8 characters are in zName */
  zTabName = pTab->zName;
  nTabName = sqlite3Utf8CharLen(zTabName, -1);

  /* Rewrite all CREATE TABLE, INDEX, TRIGGER or VIEW statements in
  ** the schema to use the new table name, and update the tbl_name and
