# auto-sqlite-b9bf29fff9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#a31b4a7cd91139f71281b28f1da08e42d815137f](https://github.com/sqlite/sqlite/commit/a31b4a7cd91139f71281b28f1da08e42d815137f) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 64 |
| 编译错误数（gcc syntax-only） | 29（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a31b4a7cd91139f71281b28f1da08e42d815137f (https://github.com/sqlite/sqlite/commit/a31b4a7cd91139f71281b28f1da08e42d815137f)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 5523；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a31b4a7cd91139f71281b28f1da08e42d815137f Fix a problem in fts5 secure-delete mode triggered by deleting all entries for a term with a doclist-index when that ter :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -380,6 +380,7 @@ struct Fts5Index {
 
   sqlite3_stmt *pDeleteFromIdx;
   sqlite3_stmt *pIdxKeyUpdate;    /* UPDATE %_idx SET term WHERE (segid,pgno) */
+  sqlite3_stmt *pIdxClearDlidx;   /* UPDATE %_idx SET pgno=pgno&~1 WHERE ... */
 
   sqlite3_stmt *pDataVersion;
   i64 iStructVersion;             /* data_version when pStruct read */
@@ -5239,6 +5240,32 @@ static void fts5SecureUpdateIdxEntry(
   }
 }
 
+/*
+** Execute the SQL statement:
+**
+**    UPDATE %_idx SET pgno=(pgno & ~1) 
+**    WHERE (segid, (pgno/2)) = ($iSegid, $iPgno);
+*/
+static void fts5SecureClearDlidxFlag(
+  Fts5Index *p,                   /* FTS5 backend object */
+  int iSegid,                     /* Id of segment */
+  int iPgno                       /* Page number within segment */
+){
+  if( p->rc==SQLITE_OK && p->pIdxClearDlidx==0 ){
+    fts5IndexPrepareStmt(p, &p->pIdxClearDlidx, sqlite3_mprintf(
+        "UPDATE '%q'.'%q_idx' SET pgno=(pgno & ~1) "
+        "WHERE (segid, (pgno/2)) = (?1, ?2)",
+        p->pConfig->zDb, p->pConfig->zName
+    ));
+  }
+  if( p->rc==SQLITE_OK ){
+    sqlite3_bind_int(p->pIdxClearDlidx, 1, iSegid);
+    sqlite3_bind_int(p->pIdxClearDlidx, 2, iPgno);
+    sqlite3_step(p->pIdxClearDlidx);
+    p->rc = sqlite3_reset(p->pIdxClearDlidx);
+  }
+}
+
 /*
 ** This is called when a secure-delete operation removes a position-list
 ** that overflows onto segment page iPgno of segment pSeg. This function
@@ -5483,8 +5510,8 @@ static void fts5DoSecureDelete(
   if( pSeg->bDel==0 ){
     if( iNextOff!=iPgIdx ){
       /* Loop through the page-footer. If iNextOff (offset of the
-      ** entry following the one we are removing) is equal to the 
-      ** offset of a key on this page, then the entry is the last 
+      ** entry following the one we are removing) is equal to the
+      ** offset of a key on this page, then the entry is the last
       ** in its doclist. */
       int iKeyOff = 0;
       for(iIdx=0; iIdx<nIdx; /* no-op */){
@@ -5506,9 +5533,15 @@ static void fts5DoSecureDelete(
   }
 
   if( pSeg->bDel ){
+    /* This branch is taken if the position-list has the delete flag set. In
+    ** this case, instead of the entry being entirely removed, it is replaced
+    ** with an entry with the delete-flag set but no positions. 
+    */
     iOff += sqlite3Fts5PutVarint(&aPg[iOff], iDelta);
     aPg[iOff++] = bDetailNone ? 0x00 : 0x01;
   }else if( bLastInDoclist==0 ){
+    /* This position list is not the final one in its doclist. So it will 
+    ** simply be removed.  */
     if( iNextOff!=iPgIdx ){
       u64 iNextDelta = 0;
       iNextOff += fts5GetVarint(&aPg[iNextOff], &iNextDelta);
@@ -5519,12 +5552,13 @@ static void fts5DoSecureDelete(
       }
       iOff += sqlite3Fts5PutVarint(&aPg[iOff], iDelta + iNextDelta);
     }
-  }else if( 
-      pSeg->iLeafPgno==pSeg->iTermLeafPgno 
-   && iStart==pSeg->iTermLeafOffset 
+  }else if( pSeg->iLeafPgno==pSeg->iTermLeafPgno 
+         && iStart==pSeg->iTermLeafOffset
   ){
-    /* The entry being removed was the only position list in its
-    ** doclist. Therefore the term needs to be removed as well. */
+    /* This happens when this is the last entry in the doclist, and also
+    ** the first - since the position list is on the same page as the term and
+    ** immediately follows it. The term will be removed entirely. */
+
     int iKey = 0;
     int iKeyOff = 0;
 
@@ -5544,6 +5578,13 @@ static void fts5DoSecureDelete(
       return;
     }
 
+    /* If the term being removed has a doclist-index, it is the last term
+    ** on the page. Clear the doclist-index flag in the %_idx entry so
+    ** that the doclist-index is not used for the new last term. */
+    if( pSeg->pDlidx ){
+      fts5SecureClearDlidxFlag(p, iSegid, pSeg->iTermLeafPgno);
+    }
+
     /* Set iDelKeyOff to the value of the footer entry to remove from 
     ** the page. */
     iDelKeyOff = iOff = iKeyOff;
@@ -5623,6 +5664,10 @@ static void fts5DoSecureDelete(
       }
     }
   }else if( iStar
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_nc`
- 外部函数：`fts5DataXXX`
- 外部函数：`fts5GetVarint`
- 外部函数：`iNextOff`
- 外部函数：`memmove`
- 外部函数：`prepare`
- 外部函数：`sqlite3Fts5IndexSync`
- 外部函数：`sqlite3Fts5PutVarint`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_null`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v3`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 外部函数：`structure`
- 大写宏：`AND`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`FTS5`
- 大写宏：`FTS5_CURRENT_VERSION_SECUREDELETE`
- 大写宏：`INSERT`
- 大写宏：`INTO`
- 大写宏：`NULL`
- 大写宏：`REPLACE`
- 大写宏：`SET`
- 大写宏：`SQLITE_CORRUPT`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PREPARE_FROM_DDL`
- 大写宏：`SQLITE_PREPARE_NO_VTAB`
- 大写宏：`SQLITE_PREPARE_PERSISTENT`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Call`
- 外部类型：`Current`
- 外部类型：`Error`
- 外部类型：`Fts5Config`
- 外部类型：`Fts5Hash`
- 外部类型：`Fts5Index`
- 外部类型：`Fts5Structure`
- 外部类型：`Hash`
- 外部类型：`Id`
- 外部类型：`If`
- 外部类型：`Leaf`
- 外部类型：`Loop`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Page`
- 外部类型：`Rowid`
- 外部类型：`Set`
- 外部类型：`State`
- 外部类型：`The`
- 外部类型：`Therefore`
- 外部类型：`This`
- 外部类型：`Total`
- 外部类型：`True`
- 外部类型：`Variables`
- 外部类型：`Virtual`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-sqlite-b9bf29fff9` → 本草稿移入 `cases/defect/auto-sqlite-b9bf29fff9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
