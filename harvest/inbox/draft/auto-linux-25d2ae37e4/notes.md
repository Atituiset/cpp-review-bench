# auto-linux-25d2ae37e4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#f6d1bb828be5f391126146200bc99f4b4ad0fee3](https://github.com/torvalds/linux/commit/f6d1bb828be5f391126146200bc99f4b4ad0fee3) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f6d1bb828be5f391126146200bc99f4b4ad0fee3 (https://github.com/torvalds/linux/commit/f6d1bb828be5f391126146200bc99f4b4ad0fee3)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 26；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f6d1bb828be5f391126146200bc99f4b4ad0fee3 Merge tag 'net-7.4-rc8' of git://git.kernel.org/pub/scm/linux/kernel/git/netdev/net :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -22,18 +22,6 @@ static const struct nla_policy drm_ras_get_error_counter_dump_nl_policy[DRM_RAS_
 	[DRM_RAS_A_ERROR_COUNTER_ATTRS_NODE_ID] = { .type = NLA_U32, },
 };
 
-/* DRM_RAS_CMD_CLEAR_ERROR_COUNTER - do */
-static const struct nla_policy drm_ras_clear_error_counter_nl_policy[DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID + 1] = {
-	[DRM_RAS_A_ERROR_COUNTER_ATTRS_NODE_ID] = { .type = NLA_U32, },
-	[DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID] = { .type = NLA_U32, },
-};
-
-/* DRM_RAS_CMD_GET_ERROR_THRESHOLD - do */
-static const struct nla_policy drm_ras_get_error_threshold_nl_policy[DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID + 1] = {
-	[DRM_RAS_A_ERROR_COUNTER_ATTRS_NODE_ID] = { .type = NLA_U32, },
-	[DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID] = { .type = NLA_U32, },
-};
-
 /* DRM_RAS_CMD_SET_ERROR_THRESHOLD - do */
 static const struct nla_policy drm_ras_set_error_threshold_nl_policy[DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_THRESHOLD + 1] = {
 	[DRM_RAS_A_ERROR_COUNTER_ATTRS_NODE_ID] = { .type = NLA_U32, },
@@ -65,14 +53,14 @@ static const struct genl_split_ops drm_ras_nl_ops[] = {
 	{
 		.cmd		= DRM_RAS_CMD_CLEAR_ERROR_COUNTER,
 		.doit		= drm_ras_nl_clear_error_counter_doit,
-		.policy		= drm_ras_clear_error_counter_nl_policy,
+		.policy		= drm_ras_get_error_counter_do_nl_policy,
 		.maxattr	= DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID,
 		.flags		= GENL_ADMIN_PERM | GENL_CMD_CAP_DO,
 	},
 	{
 		.cmd		= DRM_RAS_CMD_GET_ERROR_THRESHOLD,
 		.doit		= drm_ras_nl_get_error_threshold_doit,
-		.policy		= drm_ras_get_error_threshold_nl_policy,
+		.policy		= drm_ras_get_error_counter_do_nl_policy,
 		.maxattr	= DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID,
 		.flags		= GENL_ADMIN_PERM | GENL_CMD_CAP_DO,
 	},
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_ID`
- 大写宏：`DRM_RAS_A_ERROR_COUNTER_ATTRS_ERROR_THRESHOLD`
- 大写宏：`DRM_RAS_A_ERROR_COUNTER_ATTRS_NODE_ID`
- 大写宏：`DRM_RAS_CMD_CLEAR_ERROR_COUNTER`
- 大写宏：`DRM_RAS_CMD_GET_ERROR_THRESHOLD`
- 大写宏：`DRM_RAS_CMD_SET_ERROR_THRESHOLD`
- 大写宏：`GENL_ADMIN_PERM`
- 大写宏：`GENL_CMD_CAP_DO`
- 大写宏：`NLA_U32`
- 外部类型：`nla_policy`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-25d2ae37e4` → 本草稿移入 `cases/defect/auto-linux-25d2ae37e4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
