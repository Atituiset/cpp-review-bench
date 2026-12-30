# auto-sqlite-f802c40da1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#6e5e94761d9cd2e2a6dfb90ef4a85f780f3db4d1](https://github.com/sqlite/sqlite/commit/6e5e94761d9cd2e2a6dfb90ef4a85f780f3db4d1) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 46 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6e5e94761d9cd2e2a6dfb90ef4a85f780f3db4d1 (https://github.com/sqlite/sqlite/commit/6e5e94761d9cd2e2a6dfb90ef4a85f780f3db4d1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2151；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6e5e94761d9cd2e2a6dfb90ef4a85f780f3db4d1 RBU: honor a collation specified in the PRIMARY KEY of a WITHOUT ROWID table. Formerly an update or vacuum could corrupt :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2112,11 +2112,12 @@ static char *rbuObjIterGetBindlist(sqlite3rbu *p, int nBind){
 ** declaration for the corresponding imposter table. For example,
 ** if the iterator points to a table created as:
 **
-**   CREATE TABLE t1(a, b, c, PRIMARY KEY(b, a DESC)) WITHOUT ROWID
+**   CREATE TABLE t1(a, b, c, PRIMARY KEY(b COLLATE nocase, a DESC))
+**       WITHOUT ROWID
 **
 ** this function returns:
 **
-**   PRIMARY KEY("b", "a" DESC)
+**   PRIMARY KEY("b" COLLATE 'nocase', "a" COLLATE 'BINARY' DESC)
 */
 static char *rbuWithoutRowidPK(sqlite3rbu *p, RbuObjIter *pIter){
   char *z = 0;
@@ -2148,7 +2149,10 @@ static char *rbuWithoutRowidPK(sqlite3rbu *p, RbuObjIter *pIter){
         /* int iCid = sqlite3_column_int(pXInfo, 0); */
         const char *zCol = (const char*)sqlite3_column_text(pXInfo, 2);
         const char *zDesc = sqlite3_column_int(pXInfo, 3) ? " DESC" : "";
-        z = rbuMPrintf(p, "%z%s\"%w\"%s", z, zSep, zCol, zDesc);
+        const char *zCollate = (const char*)sqlite3_column_text(pXInfo, 4);
+        z = rbuMPrintf(p, "%z%s\"%w\" COLLATE %Q%s",
+            z, zSep, zCol, zCollate, zDesc
+        );
         zSep = ", ";
       }
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`db`
- 外部函数：`int`
- 外部函数：`rbuSetupCheckpoint`
- 外部函数：`rbuWithoutRowidPK`
- 外部函数：`rbu_step`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`stage`
- 外部函数：`state`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`CREATE`
- 大写宏：`DESC`
- 大写宏：`KEY`
- 大写宏：`NULL`
- 大写宏：`PRIMARY`
- 大写宏：`RBU`
- 大写宏：`RBU_STAGE_CKPT`
- 大写宏：`RBU_STATE_STAGE`
- 大写宏：`ROWID`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`TABLE`
- 大写宏：`VFS`
- 大写宏：`WITHOUT`
- 外部类型：`Allocated`
- 外部类型：`Current`
- 外部类型：`Db`
- 外部类型：`Entries`
- 外部类型：`Error`
- 外部类型：`Fd`
- 外部类型：`File`
- 外部类型：`For`
- 外部类型：`Iterator`
- 外部类型：`Largest`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Pages`
- 外部类型：`Path`
- 外部类型：`RbuFrame`
- 外部类型：`RbuObjIter`
- 外部类型：`Rows`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`Total`
- 外部类型：`Used`
- 外部类型：`Value`
- 外部类型：`rbu_file`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-f802c40da1` → 本草稿移入 `cases/defect/auto-sqlite-f802c40da1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
