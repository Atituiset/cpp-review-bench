// AUTO-DRAFT from sqlite/sqlite PR #691c35d794903a60e77974f4dfbc658cf2350452
    case 4:   /* p3 */
      sqlite3_result_int(ctx, pOp->p3);
      break;
    case 5:   /* p4 */  // <<< BUG ANCHOR
    case 7:   /* comment */
      char *zP4 = sqlite3VdbeDisplayP4(pVTab->db, pOp);
      if( i==5 ){
        sqlite3_result_text(ctx, zP4, -1, sqlite3_free);
/* …（同文件无关代码省略）… */
        sqlite3_free(zP4);
      }
      break;
    case 6:     /* p5 */
      sqlite3_result_int(ctx, pOp->p5);
      break;
