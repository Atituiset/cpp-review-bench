// AUTO-DRAFT from sqlite/sqlite PR #b3b5265ebfea75a1eb01d50961ec234a430a9fd4
    }
#ifndef SQLITE_OMIT_VIRTUALTABLE
    case P4_VTAB: {
      sqlite3_vtab *pVtab = pOp->p4.pVtab->pVtab;  // <<< BUG ANCHOR
      sqlite3_str_appendf(&x, "vtab:%p", pVtab);
      break;
    }
#endif
