# auto-postgres-fd6b45a1ed

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b2752d5040b1404068220af9e796a3b6d45e89f7](https://github.com/postgres/postgres/commit/b2752d5040b1404068220af9e796a3b6d45e89f7) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b2752d5040b1404068220af9e796a3b6d45e89f7 (https://github.com/postgres/postgres/commit/b2752d5040b1404068220af9e796a3b6d45e89f7)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b2752d5040b1404068220af9e796a3b6d45e89f7 Fix replication workers running as old subscription owner. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5987,6 +5987,25 @@ InitializeLogRepWorker(void)
 		apply_worker_exit();
 	}
 
+	/*
+	 * Restart the worker if the subscription owner changed after we connected
+	 * to the database as the old owner. Otherwise, the worker would continue
+	 * running as the old owner, and would not notice the change later because
+	 * it has already read the new owner.
+	 *
+	 * Skip parallel apply workers. The leader apply worker will detect the
+	 * owner change and restart, stopping them as it exits.
+	 */
+	if (!am_parallel_apply_worker() &&
+		MySubscription->owner != MyLogicalRepWorker->userid)
+	{
+		ereport(LOG,
+				errmsg("logical replication worker for subscription \"%s\" will restart because the subscription owner changed during startup",
+					   MySubscription->name));
+
+		apply_worker_exit();
+	}
+
 	/*
 	 * May raise error for server-based subscriptions, so build conninfo after
 	 * checking that the subscription is enabled. Build in transaction context
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`am_leader_apply_worker`
- 外部函数：`am_parallel_apply_worker`
- 外部函数：`proc_exit`
- 外部类型：`Build`
- 外部类型：`Don`
- 外部类型：`May`
- 外部类型：`MyLogicalRepWorker`
- 外部类型：`Reset`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-fd6b45a1ed` → 本草稿移入 `cases/defect/auto-postgres-fd6b45a1ed/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
