# auto-sqlite-9f55d3b9f9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#4952931f5002e1480b057a7a51b856e96d0bd9d0](https://github.com/sqlite/sqlite/commit/4952931f5002e1480b057a7a51b856e96d0bd9d0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4952931f5002e1480b057a7a51b856e96d0bd9d0 (https://github.com/sqlite/sqlite/commit/4952931f5002e1480b057a7a51b856e96d0bd9d0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 71；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4952931f5002e1480b057a7a51b856e96d0bd9d0 More aftershocks from the [fda1ef97ba5678a3] RETURNING trigger bug fix. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -64,26 +64,37 @@ Trigger *sqlite3TriggerList(Parse *pParse, Table *pTab){
   pList = pTab->pTrigger;
   while( p ){
     Trigger *pTrig = (Trigger *)sqliteHashData(p);
-    if( pTrig->bReturning && pTrig!=pRetTrig ){
-      /* Ignore a RETURNING trigger that belongs to some other statement,
-      ** such as an outer statement whose compile is still underway. */
+    if( pTrig->bReturning ){
+      /* RETURNING triggers are added below */
     }else if( pTrig->pTabSchema==pTab->pSchema
-     && pTrig->table
-     && 0==sqlite3StrICmp(pTrig->table, pTab->zName)
-     && (pTrig->pTabSchema!=pTmpSchema || pTrig->bReturning)
+     && 0==sqlite3_stricmp(pTrig->table, pTab->zName)
+     && pTrig->pTabSchema!=pTmpSchema
     ){
       pTrig->pNext = pList;
       pList = pTrig;
-    }else if( pTrig->op==TK_RETURNING ){
-      assert( pParse->bReturning );
+    }
+    p = sqliteHashNext(p);
+  }
+
+  /* Put the RETURNING trigger for this statement, if any, at the head of
+  ** the list.  TEMP triggers are shared by all statements on the connection,
+  ** so a TEMP trigger must never point to a RETURNING trigger, which is
+  ** private to one statement.  Otherwise a nested prepare on the same
+  ** table, such as from a virtual table xBestIndex method, could relink
+  ** the TEMP triggers and corrupt the list of this statement. */
+  if( pRetTrig ){
+    if( pRetTrig->op==TK_RETURNING ){
+      assert( pParse==pTop );
       assert( !pParse->isCreate );
-      assert( &(pParse->u1.d.pReturning->retTrig) == pTrig );
-      pTrig->table = pTab->zName;
-      pTrig->pTabSchema = pTab->pSchema;
-      pTrig->pNext = pList;
-      pList = pTrig;
-    }        
-    p = sqliteHashNext(p);    
+      pRetTrig->table = pTab->zName;
+      pRetTrig->pTabSchema = pTab->pSchema;
+    }
+    if( pRetTrig->pTabSchema==pTab->pSchema
+     && 0==sqlite3StrICmp(pRetTrig->table, pTab->zName)
+    ){
+      pRetTrig->pNext = pList;
+      pList = pRetTrig;
+    }
   }
 #if 0
   if( pList ){
@@ -1081,15 +1092,15 @@ static void codeReturningTrigger(
   } uSrc;
 
   assert( v!=0 );
-  if( !pParse->bReturning ){
+  if( NEVER(!pParse->bReturning) ){
     /* This RETURNING trigger must be for a different statement as
     ** this statement lacks a RETURNING clause. */
     return;
   }
   assert( db->pParse==pParse );
   assert( !pParse->isCreate );
   pReturning = pParse->u1.d.pReturning;
-  if( pTrigger != &(pReturning->retTrig) ){
+  if( NEVER(pTrigger != &(pReturning->retTrig)) ){
     /* This RETURNING trigger is for a different statement */
     return;
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3StrICmp`
- 外部函数：`sqliteHashData`
- 外部函数：`sqliteHashNext`
- 大写宏：`RETURNING`
- 大写宏：`TK_RETURNING`
- 外部类型：`Ignore`
- 外部类型：`This`
- 外部类型：`Trigger`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-sqlite-9f55d3b9f9` → 本草稿移入 `cases/defect/auto-sqlite-9f55d3b9f9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
