// AUTO-DRAFT from sqlite/sqlite PR #624cd843d5bdff9aa4af2bda557d2b7366f96722
#define FTS5CSR_REQUIRE_DOCSIZE   0x04
/* …（同文件无关代码省略）… */
#define CsrFlagClear(pCsr, flag) ((pCsr)->csrflags &= ~(flag))
/* …（同文件无关代码省略）… */
        }
      }
    }
    CsrFlagClear(pCsr, FTS5CSR_REQUIRE_DOCSIZE);  // <<< BUG ANCHOR
  }
  if( iCol<0 ){
    int i;
