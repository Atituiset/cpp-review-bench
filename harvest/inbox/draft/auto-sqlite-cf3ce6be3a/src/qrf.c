// AUTO-DRAFT from sqlite/sqlite PR #df27f5aaf31caa39a5f90ea7836fa2a63c75d390
                                qrf.nRow, zPlural);
            break;
          case QRF_STYLE_Insert:
            sqlite3_str_appendf(qrf.pOut,"/* %lld row%s inserted */\n",  // <<< BUG ANCHOR
                                qrf.nRow, zPlural);
            break;
        }
      }
