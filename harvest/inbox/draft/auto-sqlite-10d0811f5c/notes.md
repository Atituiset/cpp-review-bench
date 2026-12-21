# auto-sqlite-10d0811f5c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6](https://github.com/sqlite/sqlite/commit/cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 53（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6 (https://github.com/sqlite/sqlite/commit/cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2175；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6 sqlite3_rsync now flushes stdout after each message, and writes "Databases were not synced due to errors" and the -c ver :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1190,7 +1190,9 @@ static void infoMsg(SQLiteRsync *p, const char *zFormat, ...){
     writeBytes(p, nMsg, zMsg);
     fflush(p->pOut);
   }else{
+    /* Flushed at once, so that a pipe or log file gets it as it happens */
     printf("%s\n", zMsg);
+    fflush(stdout);
   }
   sqlite3_free(zMsg);
 }
@@ -2172,7 +2174,6 @@ static void originWatch(SQLiteRsync *p){
           watchDeadline(nTimeout);
           infoMsg(p, "warning: checkpoint of the origin failed: %s;"
                      " its WAL may grow", sqlite3_errstr(rc));
-          fflush(stdout);
           watchDeadline(0);
         }
         tmEnd = currentTime();
@@ -3762,12 +3763,13 @@ int main(int argc, char const * const *argv){
   if( ctx.pLog ) fclose(ctx.pLog);
   tmEnd = currentTime();
   tmElapse = tmEnd - tmStart;  /* Elapse time in milliseconds */
+  /* The verdict goes to stderr, with the errors that led to it */
   if( ctx.nErr && ctx.bWatch && ctx.bSynced ){
     /* Each transaction since the first copy was applied whole */
-    printf("Replication stopped due to errors;"
-           " the replica holds the last complete transaction\n");
+    fprintf(stderr, "Replication stopped due to errors;"
+                    " the replica holds the last complete transaction\n");
   }else if( ctx.nErr ){
-    printf("Databases were not synced due to errors\n");
+    fprintf(stderr, "Databases were not synced due to errors\n");
   }
   if( ctx.eVerbose>=1 ){
     char *zMsg;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`alarm`
- 外部函数：`fclose`
- 外部函数：`fflush`
- 外部函数：`fopen`
- 外部函数：`fwrite`
- 外部函数：`printf`
- 外部函数：`putc`
- 外部函数：`sqlite3_errstr`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_vfs_find`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`strlen`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vfprintf`
- 外部函数：`watchDeadline`
- 外部函数：`xCurrentTimeInt64`
- 大写宏：`FILE`
- 大写宏：`WAL`
- 外部类型：`Databases`
- 外部类型：`Each`
- 外部类型：`Elapse`
- 外部类型：`Informational`
- 外部类型：`Replication`
- 外部类型：`SQLiteRsync`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-10d0811f5c` → 本草稿移入 `cases/defect/auto-sqlite-10d0811f5c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
