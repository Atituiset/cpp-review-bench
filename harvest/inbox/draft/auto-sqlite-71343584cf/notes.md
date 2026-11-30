# auto-sqlite-71343584cf

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ae86a977684b748cbb95b763a4d6f097617569ac](https://github.com/sqlite/sqlite/commit/ae86a977684b748cbb95b763a4d6f097617569ac) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ae86a977684b748cbb95b763a4d6f097617569ac (https://github.com/sqlite/sqlite/commit/ae86a977684b748cbb95b763a4d6f097617569ac)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 3129；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ae86a977684b748cbb95b763a4d6f097617569ac Consider any fts3 record that represents that more than 2^48 bytes of data have been written to a segment to be corrupt. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3104,7 +3104,14 @@ void sqlite3Fts3SegReaderFinish(
 ** by one or more space (0x20) characters. In the first case, set *piEndBlock 
 ** to the integer value and *pnByte to zero before returning. In the second, 
 ** set *piEndBlock to the first value and *pnByte to the second.
+**
+** The second value is the number of bytes of leaf data in the segment. A
+** negative value means the segment is still under construction. If the
+** magnitude of this value is greater than 2^48 (maximum size of an SQLite
+** database), then it must be corrupt. In this case return SMALLEST_INT64
+** instead.
 */
+#define FTS3_MAX_LEAFDATA (((u64)1)<<48)
 static void fts3ReadEndBlockField(
   sqlite3_stmt *pStmt, 
   int iCol, 
@@ -3126,13 +3133,14 @@ static void fts3ReadEndBlockField(
       i++;
       iMul = -1;
     }
-    for(/* no-op */; zText[i]>='0' && zText[i]<='9'; i++){
+    for(/* no-op */; (zText[i]>='0' && zText[i]<='9'); i++){
       iVal = iVal*10 + (zText[i] - '0');
+      if( iVal>FTS3_MAX_LEAFDATA ){
+        /* The record is corrupt. */
+        *pnByte = SMALLEST_INT64;
+        return;
+      }
     }
-
-    /* This if() clause is just to avoid an integer overflow. The record is 
-    ** corrupt in this case.  */
-    if( (i64)iVal==SMALLEST_INT64 ) iMul = 1;
     *pnByte = ((i64)iVal * (i64)iMul);
   }
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fts3ReadEndBlockField`
- 外部函数：`sqlite3_column_text`
- 大写宏：`SMALLEST_INT64`
- 外部类型：`In`
- 外部类型：`The`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-71343584cf` → 本草稿移入 `cases/defect/auto-sqlite-71343584cf/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
