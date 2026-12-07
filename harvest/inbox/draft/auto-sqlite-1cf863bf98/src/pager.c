// AUTO-DRAFT from sqlite/sqlite PR #9651e49bf81bdfb1b82a835327fd0c7af5a8346e
    }
    sqlite3OsFileControlHint(pPager->fd, SQLITE_FCNTL_MMAP_SIZE, &sz);
  }
#endif
}
