# auto-linux-c1e0860583

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#01501348095533e86c662735e2b45e32950f77a6](https://github.com/torvalds/linux/commit/01501348095533e86c662735e2b45e32950f77a6) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 16（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #01501348095533e86c662735e2b45e32950f77a6 (https://github.com/torvalds/linux/commit/01501348095533e86c662735e2b45e32950f77a6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 20（原始 PR diff 行 111；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 01501348095533e86c662735e2b45e32950f77a6 Merge tag 'riscv-for-linus-7.4-rc8' of git://git.kernel.org/pub/scm/linux/kernel/git/riscv/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -108,9 +108,17 @@ int cpc_read_ffh(int cpu, struct cpc_reg *reg, u64 *val)
 
 		data.reg = FFH_CPPC_SBI_REG(reg->address);
 
-		ret = smp_call_function_single(cpu, sbi_cppc_read, &data, 1);
-		if (ret)
-			return ret;
+		if (irqs_disabled()) {
+			if (WARN_ON_ONCE(cpu != smp_processor_id()))
+				return -EPERM;
+
+			sbi_cppc_read(&data);
+		} else {
+			ret = smp_call_function_single(cpu, sbi_cppc_read, &data, 1);
+			if (ret)
+				return ret;
+		}
+
 		if (data.ret.error)
 			return sbi_err_map_linux_errno(data.ret.error);
 
@@ -120,9 +128,17 @@ int cpc_read_ffh(int cpu, struct cpc_reg *reg, u64 *val)
 	} else if (FFH_CPPC_TYPE(reg->address) == FFH_CPPC_CSR) {
 		data.reg = FFH_CPPC_CSR_NUM(reg->address);
 
-		ret = smp_call_function_single(cpu, cppc_ffh_csr_read, &data, 1);
-		if (ret)
-			return ret;
+		if (irqs_disabled()) {
+			if (WARN_ON_ONCE(cpu != smp_processor_id()))
+				return -EPERM;
+
+			cppc_ffh_csr_read(&data);
+		} else {
+			ret = smp_call_function_single(cpu, cppc_ffh_csr_read, &data, 1);
+			if (ret)
+				return ret;
+		}
+
 		if (data.ret.error)
 			return data.ret.error;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`csr_read`
- 外部函数：`sbi_ecall`
- 外部函数：`sbi_err_map_linux_errno`
- 外部函数：`smp_call_function_single`
- 大写宏：`CSR`
- 大写宏：`CSR_TIME`
- 大写宏：`EINVAL`
- 大写宏：`GENMASK`
- 大写宏：`GENMASK_ULL`
- 大写宏：`TIME`
- 外部类型：`Support`
- 外部类型：`sbiret`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-c1e0860583` → 本草稿移入 `cases/defect/auto-linux-c1e0860583/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
