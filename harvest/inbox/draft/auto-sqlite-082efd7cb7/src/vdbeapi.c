// AUTO-DRAFT from sqlite/sqlite PR #09d7113481079077a2f2e6cc3959f0ebbb908848
        v->rc = rc = sqlite3ApiExit(db, rc);
      } else {
        v->zErrMsg = 0;
        v->rc = rc = SQLITE_NOMEM_BKPT;  // <<< BUG ANCHOR
      }
      break;
    }
/* …（同文件无关代码省略）… */
    rc = sqlite3Reprepare(v);
    if( rc ){
      v->explain = savedMode;
    }else{
      v->haveEqpOps = eMode==2;
    }
