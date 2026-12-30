# auto-postgres-05159b19ef

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#bd97ae1a9c2a3ac788eeb2c432009e1501f29af4](https://github.com/postgres/postgres/commit/bd97ae1a9c2a3ac788eeb2c432009e1501f29af4) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 13 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bd97ae1a9c2a3ac788eeb2c432009e1501f29af4 (https://github.com/postgres/postgres/commit/bd97ae1a9c2a3ac788eeb2c432009e1501f29af4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bd97ae1a9c2a3ac788eeb2c432009e1501f29af4 Fix replay of relation map updates for a dropped database :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -46,8 +46,10 @@
 #include "access/xact.h"
 #include "access/xlog.h"
 #include "access/xloginsert.h"
+#include "access/xlogrecovery.h"
 #include "catalog/pg_tablespace.h"
 #include "catalog/storage.h"
+#include "commands/tablespace.h"
 #include "miscadmin.h"
 #include "pgstat.h"
 #include "storage/fd.h"
@@ -1106,6 +1108,7 @@ relmap_redo(XLogReaderState *record)
 		xl_relmap_update *xlrec = (xl_relmap_update *) XLogRecGetData(record);
 		RelMapFile	newmap;
 		char	   *dbpath;
+		struct stat st;
 
 		if (xlrec->nbytes != sizeof(RelMapFile))
 			elog(PANIC, "relmap_redo: wrong size %u in relmap update record",
@@ -1115,6 +1118,18 @@ relmap_redo(XLogReaderState *record)
 		/* We need to construct the pathname for this database */
 		dbpath = GetDatabasePath(xlrec->dbid, xlrec->tsid);
 
+		/*
+		 * The database directory may be missing if a record replayed after
+		 * this one has removed it and recovery restarts from a point before
+		 * this record.  Re-create it before reaching consistency.
+		 */
+		if (!reachedConsistency)
+			TablespaceCreateDbspace(xlrec->tsid, xlrec->dbid, true);
+		else if (stat(dbpath, &st) != 0)
+			ereport(ERROR,
+					(errcode_for_file_access(),
+					 errmsg("could not stat directory \"%s\": %m", dbpath)));
+
 		/*
 		 * Write out the new map and send sinval, but of course don't write a
 		 * new WAL entry.  There's no surrounding transaction to tell to
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`elog`
- 大写宏：`CRC`
- 大写宏：`OID`
- 大写宏：`PANIC`
- 大写宏：`RELMAPPER_FILEMAGIC`
- 大写宏：`WAL`
- 外部类型：`Oid`
- 外部类型：`RelFileNumber`
- 外部类型：`RelMapFile`
- 外部类型：`RelMapping`
- 外部类型：`There`
- 外部类型：`We`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-05159b19ef` → 本草稿移入 `cases/defect/auto-postgres-05159b19ef/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
