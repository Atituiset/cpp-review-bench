# auto-linux-81652a3e2e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#2f51b68ea3e150874379de6d0090944d35049613](https://github.com/torvalds/linux/commit/2f51b68ea3e150874379de6d0090944d35049613) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 22 |
| 编译错误数（gcc syntax-only） | 41（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2f51b68ea3e150874379de6d0090944d35049613 (https://github.com/torvalds/linux/commit/2f51b68ea3e150874379de6d0090944d35049613)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 158；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2f51b68ea3e150874379de6d0090944d35049613 Merge tag 'tty-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/gregkh/tty :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -155,17 +155,12 @@ static int spk_ttyio_initialise_ldisc(struct spk_synth *synth)
 	if (IS_ERR(tty))
 		return PTR_ERR(tty);
 
-	if (tty->ops->open)
-		ret = tty->ops->open(tty, NULL);
-	else
-		ret = -ENODEV;
-
+	ret = tty_kopen_finish(tty);
 	if (ret) {
-		tty_unlock(tty);
+		tty_kclose(tty);
 		return ret;
 	}
 
-	clear_bit(TTY_HUPPED, &tty->flags);
 	/* ensure hardware flow control is enabled */
 	get_termios(tty, &tmp_termios);
 	if (!(tmp_termios.c_cflag & CRTSCTS)) {
@@ -181,8 +176,6 @@ static int spk_ttyio_initialise_ldisc(struct spk_synth *synth)
 			pr_warn("speakup: Failed to set hardware flow control\n");
 	}
 
-	tty_unlock(tty);
-
 	mutex_lock(&speakup_tty_mutex);
 	speakup_tty = tty;
 	ret = tty_set_ldisc(tty, N_SPEAKUP);
@@ -200,11 +193,7 @@ static int spk_ttyio_initialise_ldisc(struct spk_synth *synth)
 
 	pr_err("speakup: Failed to set N_SPEAKUP on tty\n");
 
-	tty_lock(tty);
-	if (tty->ops->close)
-		tty->ops->close(tty, NULL);
-	tty_unlock(tty);
-
+	tty_close(tty);
 	tty_kclose(tty);
 
 	return ret;
@@ -356,13 +345,7 @@ void spk_ttyio_release(struct spk_synth *in_synth)
 	if (tty == NULL)
 		return;
 
-	tty_lock(tty);
-
-	if (tty->ops->close)
-		tty->ops->close(tty, NULL);
-
-	tty_ldisc_flush(tty);
-	tty_unlock(tty);
+	tty_close(tty);
 	tty_kclose(tty);
 
 	in_synth->dev = NULL;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`clear_bit`
- 外部函数：`close`
- 外部函数：`down_read`
- 外部函数：`mutex_lock`
- 外部函数：`open`
- 外部函数：`pr_err`
- 外部函数：`pr_warn`
- 外部函数：`tty_kclose`
- 外部函数：`tty_ldisc_flush`
- 外部函数：`tty_lock`
- 外部函数：`tty_set_ldisc`
- 外部函数：`tty_unlock`
- 外部函数：`up_read`
- 大写宏：`CRTSCTS`
- 大写宏：`ENODEV`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`N_SPEAKUP`
- 大写宏：`PTR_ERR`
- 大写宏：`TTY_HUPPED`
- 外部类型：`Failed`
- 外部类型：`ktermios`
- 外部类型：`tty_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-81652a3e2e` → 本草稿移入 `cases/defect/auto-linux-81652a3e2e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
