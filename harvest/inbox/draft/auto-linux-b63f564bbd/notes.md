# auto-linux-b63f564bbd

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#f675d60c148fd68d967d27270c79c75ad665d9c1](https://github.com/torvalds/linux/commit/f675d60c148fd68d967d27270c79c75ad665d9c1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 28 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f675d60c148fd68d967d27270c79c75ad665d9c1 (https://github.com/torvalds/linux/commit/f675d60c148fd68d967d27270c79c75ad665d9c1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 30；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f675d60c148fd68d967d27270c79c75ad665d9c1 Merge tag 'bpf-fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/bpf/bpf :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -20,15 +20,12 @@
 
 DEFINE_BPF_STORAGE_CACHE(inode_cache);
 
+/* The owner is the blob: the inode can be freed ahead of it. */
 static struct bpf_local_storage __rcu **
 inode_storage_ptr(void *owner)
 {
-	struct inode *inode = owner;
-	struct bpf_storage_blob *bsb;
+	struct bpf_storage_blob *bsb = owner;
 
-	bsb = bpf_inode(inode);
-	if (!bsb)
-		return NULL;
 	return &bsb->storage;
 }
 
@@ -53,14 +50,12 @@ static struct bpf_local_storage_data *inode_storage_lookup(struct inode *inode,
 	return bpf_local_storage_lookup(inode_storage, smap, cacheit_lockit);
 }
 
-void bpf_inode_storage_free(struct inode *inode)
+void bpf_inode_storage_free(void *inode_security)
 {
 	struct bpf_local_storage *local_storage;
 	struct bpf_storage_blob *bsb;
 
-	bsb = bpf_inode(inode);
-	if (!bsb)
-		return;
+	bsb = inode_security + bpf_lsm_blob_sizes.lbs_inode;
 
 	rcu_read_lock_dont_migrate();
 
@@ -89,14 +84,16 @@ static long bpf_fd_inode_storage_update_elem(struct bpf_map *map, void *key,
 					     void *value, u64 map_flags)
 {
 	struct bpf_local_storage_data *sdata;
+	struct bpf_storage_blob *bsb;
 	CLASS(fd_raw, f)(*(int *)key);
 
 	if (fd_empty(f))
 		return -EBADF;
-	if (!inode_storage_ptr(file_inode(fd_file(f))))
+	bsb = bpf_inode(file_inode(fd_file(f)));
+	if (!bsb)
 		return -EBADF;
 
-	sdata = bpf_local_storage_update(file_inode(fd_file(f)),
+	sdata = bpf_local_storage_update(bsb,
 					 (struct bpf_local_storage_map *)map,
 					 value, map_flags, false);
 	return PTR_ERR_OR_ZERO(sdata);
@@ -126,29 +123,35 @@ BPF_CALL_4(bpf_inode_storage_get, struct bpf_map *, map, struct inode *, inode,
 	   void *, value, u64, flags)
 {
 	struct bpf_local_storage_data *sdata;
+	struct bpf_storage_blob *bsb;
 
 	WARN_ON_ONCE(!bpf_rcu_lock_held());
 	if (flags & ~(BPF_LOCAL_STORAGE_GET_F_CREATE))
 		return (unsigned long)NULL;
 
-	/* explicitly check that the inode_storage_ptr is not
+	if (!inode)
+		return (unsigned long)NULL;
+
+	/* explicitly check that the blob is not
 	 * NULL as inode_storage_lookup returns NULL in this case and
 	 * bpf_local_storage_update expects the owner to have a
 	 * valid storage pointer.
 	 */
-	if (!inode || !inode_storage_ptr(inode))
+	bsb = bpf_inode(inode);
+	if (!bsb)
 		return (unsigned long)NULL;
 
 	sdata = inode_storage_lookup(inode, map, true);
 	if (sdata)
 		return (unsigned long)sdata->data;
 
-	/* This helper must only called from where the inode is guaranteed
-	 * to have a refcount and cannot be freed.
+	/* This helper must only be called from places where the lifetime of the
+	 * inode is guaranteed. Either by being refcounted or by being protected
+	 * by an RCU read-side critical section.
 	 */
 	if (flags & BPF_LOCAL_STORAGE_GET_F_CREATE) {
 		sdata = bpf_local_storage_update(
-			inode, (struct bpf_local_storage_map *)map, value,
+			bsb, (struct bpf_local_storage_map *)map, value,
 			BPF_NOEXIST, false);
 		return IS_ERR(sdata) ? (unsigned long)NULL :
 					     (unsigned long)sdata->data;
@@ -164,8 +167,9 @@ BPF_CALL_2(bpf_inode_storage_delete,
 	if (!inode)
 		return -EINVAL;
 
-	/* This helper must only called from where the inode is guaranteed
-	 * to have a refcount and cannot be freed.
+	/* This helper must only be called from places where the lifetime of the
+	 * inode is guaranteed. Either by being refcounted or by being protected
+	 * by an RCU read-side critical section.
 	 */
 	return inode_storage_delete(inode, map);
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bpf_inode`
- 外部函数：`bpf_local_storage_lookup`
- 外部函数：`bpf_local_storage_update`
- 外部函数：`bpf_rcu_lock_held`
- 外部函数：`bpf_selem_unlink`
- 外部函数：`fd_empty`
- 外部函数：`fd_file`
- 外部函数：`file_inode`
- 外部函数：`rcu_dereference_check`
- 外部函数：`rcu_read_lock_dont_migrate`
- 大写宏：`BPF_LOCAL_STORAGE_GET_F_CREATE`
- 大写宏：`BPF_NOEXIST`
- 大写宏：`CLASS`
- 大写宏：`DEFINE_BPF_STORAGE_CACHE`
- 大写宏：`EBADF`
- 大写宏：`EINVAL`
- 大写宏：`ENOENT`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR_OR_ZERO`
- 大写宏：`SELEM`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`This`
- 外部类型：`bpf_local_storage`
- 外部类型：`bpf_local_storage_data`
- 外部类型：`bpf_local_storage_map`
- 外部类型：`bpf_map`
- 外部类型：`bpf_storage_blob`
- 外部类型：`inode`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-b63f564bbd` → 本草稿移入 `cases/defect/auto-linux-b63f564bbd/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
