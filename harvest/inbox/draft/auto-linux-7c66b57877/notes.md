# auto-linux-7c66b57877

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#b2b9d9a90507470ef5de629a96f9ec625c7c606a](https://github.com/torvalds/linux/commit/b2b9d9a90507470ef5de629a96f9ec625c7c606a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 176 |
| 编译错误数（gcc syntax-only） | 121（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b2b9d9a90507470ef5de629a96f9ec625c7c606a (https://github.com/torvalds/linux/commit/b2b9d9a90507470ef5de629a96f9ec625c7c606a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1104；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b2b9d9a90507470ef5de629a96f9ec625c7c606a Merge tag 'perf-urgent-2026-12-12' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1101,7 +1101,11 @@ static int prepare_uprobe(struct uprobe *uprobe, struct file *file,
 {
 	int ret = 0;
 
-	if (test_bit(UPROBE_COPY_INSN, &uprobe->flags))
+	/*
+	 * Pairs with smp_mb__before_atomic() + set_bit(UPROBE_COPY_INSN, ...)
+	 * below so stores to &uprobe->arch are visible to callers.
+	 */
+	if (test_bit_acquire(UPROBE_COPY_INSN, &uprobe->flags))
 		return ret;
 
 	/* TODO: move this into _register, until then we abuse this sem. */
@@ -1121,7 +1125,11 @@ static int prepare_uprobe(struct uprobe *uprobe, struct file *file,
 	if (ret)
 		goto out;
 
-	smp_wmb(); /* pairs with the smp_rmb() in handle_swbp() */
+	/*
+	 * Pairs with test_bit_acquire(UPROBE_COPY_INSN, ...) in
+	 * prepare_uprobe(), remove_breakpoint(), and handle_swbp().
+	 */
+	smp_mb__before_atomic();
 	set_bit(UPROBE_COPY_INSN, &uprobe->flags);
 
  out:
@@ -1185,6 +1193,16 @@ static int remove_breakpoint(struct uprobe *uprobe, struct vm_area_struct *vma,
 	struct mm_struct *mm = vma->vm_mm;
 
 	mm_flags_set(MMF_RECALC_UPROBES, mm);
+
+	/*
+	 * No breakpoint was ever installed if prepare_uprobe() never succeeded.
+	 * Pairs with smp_mb__before_atomic() + set_bit(UPROBE_COPY_INSN, ...)
+	 * in prepare_uprobe() so stores to &uprobe->arch are visible before
+	 * set_orig_insn() reads them.
+	 */
+	if (!test_bit_acquire(UPROBE_COPY_INSN, &uprobe->flags))
+		return 0;
+
 	return set_orig_insn(&uprobe->arch, vma, vaddr);
 }
 
@@ -2770,18 +2788,14 @@ static void handle_swbp(struct pt_regs *regs)
 	 * TODO: move copy_insn/etc into _register and remove this hack.
 	 * After we hit the bp, _unregister + _register can install the
 	 * new and not-yet-analyzed uprobe at the same address, restart.
-	 */
-	if (unlikely(!test_bit(UPROBE_COPY_INSN, &uprobe->flags)))
-		goto out;
-
-	/*
-	 * Pairs with the smp_wmb() in prepare_uprobe().
 	 *
-	 * Guarantees that if we see the UPROBE_COPY_INSN bit set, then
+	 * Pairs with smp_mb__before_atomic() + set_bit(UPROBE_COPY_INSN, ...)
+	 * in prepare_uprobe(). Guarantees that if we see UPROBE_COPY_INSN set,
 	 * we must also see the stores to &uprobe->arch performed by the
 	 * prepare_uprobe() call.
 	 */
-	smp_rmb();
+	if (unlikely(!test_bit_acquire(UPROBE_COPY_INSN, &uprobe->flags)))
+		goto out;
 
 	/* Tracing handlers use ->utask to communicate with fetch methods */
 	if (!get_utask())
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`arch_uprobe_analyze_insn`
- 外部函数：`bump`
- 外部函数：`cmpxchg`
- 外部函数：`collapse_pte_mapped_thp`
- 外部函数：`container_of`
- 外部函数：`copy_insn`
- 外部函数：`dec_mm_counter`
- 外部函数：`delayed_uprobe_check`
- 外部函数：`delayed_uprobe_delete`
- 外部函数：`detach_timer`
- 外部函数：`dup_utask`
- 外部函数：`expire_timers`
- 外部函数：`filemap_get_folio`
- 外部函数：`flush_cache_page`
- 外部函数：`folio_expected_ref_count`
- 外部函数：`folio_file_page`
- 外部函数：`folio_free_swap`
- 外部函数：`folio_is_zone_device`
- 外部函数：`folio_mapped`
- 外部函数：`folio_put`
- 外部函数：`folio_ref_count`
- 外部函数：`folio_remove_rmap_pte`
- 外部函数：`folio_test_anon`
- 外部函数：`folio_test_pmd_mappable`
- 外部函数：`folio_test_swapcache`
- 外部函数：`folio_test_uptodate`
- 外部函数：`folio_trylock`
- 外部函数：`folio_unlock`
- 外部函数：`folio_walk_end`
- 外部函数：`folio_walk_start`
- 外部函数：`for_each_ret_instance_rcu`
- 外部函数：`for_each_vma`
- 外部函数：`free_ret_instance`
- 外部函数：`get_user_pages_remote`
- 外部函数：`guard`
- 外部函数：`handle_swbp`
- 外部函数：`kmap_local_page`
- 外部函数：`kunmap_local`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add`
- 外部函数：`list_entry`
- 外部函数：`lockdep_assert`
- 外部函数：`memcpy`
- 外部函数：`mm_flags_set`
- 外部函数：`mmu_notifier_invalidate_range_end`
- 外部函数：`mmu_notifier_invalidate_range_start`
- 外部函数：`mmu_notifier_range_init`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`other`
- 外部函数：`page_folio`
- 外部函数：`pages_identical`
- 外部函数：`pr_warn`
- 外部函数：`prepare_uprobe`
- 外部函数：`pte_mkdirty`
- 外部函数：`pte_pfn`
- 外部函数：`pte_write`
- 外部函数：`ptep_clear_flush`
- 外部函数：`put_page`
- 外部函数：`raw_write_seqcount_begin`
- 外部函数：`raw_write_seqcount_end`
- 外部函数：`rcu_read_lock`
- 外部函数：`refcount_dec_and_test`
- 外部函数：`refcount_inc`
- 外部函数：`refcount_inc_not_zero`
- 外部函数：`ri_timer`
- 外部函数：`schedule_work`
- 外部函数：`seqcount_init`
- 外部函数：`set_bit`
- 外部函数：`set_pte_at`
- 外部函数：`smp_mb`
- 外部函数：`smp_rmb`
- 外部函数：`smp_wmb`
- 外部函数：`srcu_read_lock_held`
- 外部函数：`srcu_up_read_fast`
- 外部函数：`test_bit`
- 外部函数：`timer_setup`
- 外部函数：`try_cmpxchg`
- 外部函数：`unlikely`
- 外部函数：`userfaultfd_missing`
- 外部函数：`userfaultfd_pte_wp`
- 外部函数：`vaddr_to_offset`
- 外部函数：`valid_ref_ctr_vma`
- 外部函数：`verify`
- 外部函数：`vma_is_cow_mapping`
- 外部函数：`vma_start_pgoff`
- 外部函数：`xol_get_insn_slot`
- 大写宏：`API`
- 大写宏：`COW`
- 大写宏：`EAGAIN`
- 大写宏：`EBUSY`
- 大写宏：`EFAULT`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`FOLL_FORCE`
- 大写宏：`FOLL_SPLIT_PMD`
- 大写宏：`FOLL_WRITE`
- 大写宏：`FW_LEVEL_PTE`
- 大写宏：`HPROBE_CONSUMED`
- 大写宏：`HPROBE_GONE`
- 大写宏：`HPROBE_LEASED`
- 大写宏：`HPROBE_STABLE`
- 大写宏：`INIT_WORK`
- 大写宏：`IS_ERR`
- 大写宏：`MMF_RECALC_UPROBES`
- 大写宏：`MMU`
- 大写宏：`MMU_NOTIFY_CLEAR`
- 大写宏：`MM_ANONPAGES`
- 大写宏：`NULL`
- 大写宏：`PAGE_MASK`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PREEMPT_RT`
- 大写宏：`PTE`
- 大写宏：`PTL`
- 大写宏：`RCU`
- 大写宏：`READ_ONCE`
- 大写宏：`SOFTDIRTY`
- 大写宏：`SRCU`
- 大写宏：`TLB`
- 大写宏：`TODO`
- 大写宏：`UPROBE_SWBP_INSN`
- 大写宏：`UPROBE_SWBP_INSN_SIZE`
- 大写宏：`VMA`
- 大写宏：`VMA_ITERATOR`
- 大写宏：`VM_WARN_ON_ONCE`
- 大写宏：`WARN`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`After`
- 外部类型：`Also`
- 外部类型：`Caller`
- 外部类型：`Even`
- 外部类型：`For`
- 外部类型：`Guarantees`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Make`
- 外部类型：`Note`
- 外部类型：`Order`
- 外部类型：`PMDs`
- 外部类型：`Pairs`
- 外部类型：`Revert`
- 外部类型：`See`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`Therefore`
- 外部类型：`This`
- 外部类型：`Tracing`
- 外部类型：`Try`
- 外部类型：`Underlying`
- 外部类型：`Use`
- 外部类型：`Walk`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`arch_uprobe`
- 外部类型：`delayed_uprobe`
- 外部类型：`folio`
- 外部类型：`folio_walk`
- 外部类型：`hprobe`
- 外部类型：`hprobe_state`
- 外部类型：`inode`
- 外部类型：`list_head`
- 外部类型：`loff_t`
- 外部类型：`mm_struct`
- 外部类型：`mmu_notifier_range`
- 外部类型：`page`
- 外部类型：`pgoff_t`
- 外部类型：`rb_node`
- 外部类型：`rcu_head`
- 外部类型：`refcount_t`
- 外部类型：`return_instance`
- 外部类型：`rw_semaphore`
- 外部类型：`timer_list`
- 外部类型：`uprobe_opcode_t`
- 外部类型：`uprobe_task`
- 外部类型：`uprobe_write_verify_t`
- 外部类型：`vm_area_struct`
- 外部类型：`work_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-7c66b57877` → 本草稿移入 `cases/defect/auto-linux-7c66b57877/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
