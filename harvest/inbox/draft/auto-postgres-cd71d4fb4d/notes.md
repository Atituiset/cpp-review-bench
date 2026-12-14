# auto-postgres-cd71d4fb4d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#e4c395d42479c21081f5c0d9fb063b4c97419f5c](https://github.com/postgres/postgres/commit/e4c395d42479c21081f5c0d9fb063b4c97419f5c) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e4c395d42479c21081f5c0d9fb063b4c97419f5c (https://github.com/postgres/postgres/commit/e4c395d42479c21081f5c0d9fb063b4c97419f5c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 12（原始 PR diff 行 91；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e4c395d42479c21081f5c0d9fb063b4c97419f5c Fix permission check for signaling parallel autovacuum workers. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -82,13 +82,22 @@ pg_signal_backend(int pid, int sig)
 	 * not advertising a role might have the importance of a superuser-owned
 	 * backend, so treat it that way.  As an exception, we allow roles with
 	 * privileges of pg_signal_autovacuum_worker to signal autovacuum workers
-	 * (which do not advertise a role).
+	 * (which do not advertise a role) and the parallel workers launched by
+	 * them (which advertise the bootstrap superuser).
 	 *
 	 * Otherwise, users can signal backends for roles they have privileges of.
 	 */
 	if (!OidIsValid(proc->roleId) || superuser_arg(proc->roleId))
 	{
-		if (proc->backendType == B_AUTOVAC_WORKER)
+		/*
+		 * A parallel worker launched by an autovacuum worker is a bgworker
+		 * whose lock group leader is the autovacuum worker.
+		 */
+		PGPROC	   *leader = proc->lockGroupLeader;
+
+		if (proc->backendType == B_AUTOVAC_WORKER ||
+			(proc->backendType == B_BG_WORKER && leader != NULL &&
+			 leader->backendType == B_AUTOVAC_WORKER))
 		{
 			if (!has_privs_of_role(GetUserId(), ROLE_PG_SIGNAL_AUTOVACUUM_WORKER))
 				return SIGNAL_BACKEND_NOAUTOVAC;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`has_privs_of_role`
- 外部函数：`superuser_arg`
- 大写宏：`B_AUTOVAC_WORKER`
- 大写宏：`ROLE_PG_SIGNAL_AUTOVACUUM_WORKER`
- 外部类型：`As`
- 外部类型：`Otherwise`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-cd71d4fb4d` → 本草稿移入 `cases/defect/auto-postgres-cd71d4fb4d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
