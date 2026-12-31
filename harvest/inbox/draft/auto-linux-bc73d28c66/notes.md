# auto-linux-bc73d28c66

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#e182ec0160947099e3c446eddca3776cc6583c79](https://github.com/torvalds/linux/commit/e182ec0160947099e3c446eddca3776cc6583c79) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 40 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e182ec0160947099e3c446eddca3776cc6583c79 (https://github.com/torvalds/linux/commit/e182ec0160947099e3c446eddca3776cc6583c79)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2098；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e182ec0160947099e3c446eddca3776cc6583c79 Merge tag 'apparmor-pr-2026-12-28' of git://git.kernel.org/pub/scm/linux/kernel/git/jj/linux-apparmor :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2089,20 +2089,21 @@ static struct dentry *ns_mkdir_op(const struct mnt_idmap *idmap, struct inode *d
 				  struct dentry *dentry, umode_t mode)
 {
 	struct aa_ns *ns, *parent;
-	/* TODO: improve permission check */
 	struct aa_label *label;
 	int error;
 	bool needput;
 
+	parent = get_ns_common_ref(dir->i_private);
 	label = begin_current_label_crit_section(&needput);
-	error = aa_may_manage_policy(current_cred(), label, NULL, NULL,
+	error = aa_may_manage_policy(current_cred(), label, parent, NULL,
 				     AA_MAY_LOAD_POLICY);
 	end_current_label_crit_section(label, needput);
-	if (error)
+	if (error) {
+		aa_put_ns(parent);
 		return ERR_PTR(error);
+	}
 
-	parent = get_ns_common_ref(dir->i_private);
-	AA_BUG(d_inode(ns_subns_dir(parent)) != dir);
+	AA_BUG(ns_subns_dir(parent) && d_inode(ns_subns_dir(parent)) != dir);
 
 	/* we have to unlock and then relock to get locking order right
 	 * for pin_fs
@@ -2113,6 +2114,16 @@ static struct dentry *ns_mkdir_op(const struct mnt_idmap *idmap, struct inode *d
 	inode_lock_nested(dir, I_MUTEX_PARENT);
 	if (error)
 		goto out;
+	if (__aa_ns_removed(parent)) {
+		error = -ENOENT;
+		goto out_pin;
+	}
+
+	/* the dentry may be instantiated by a concurrent mkdir */
+	if (unlikely(d_really_is_positive(dentry))) {
+		error = -EEXIST;
+		goto out_pin;
+	}
 
 	error = __aafs_setup_d_inode(dir, dentry, mode | S_IFDIR,  NULL,
 				     NULL, NULL, NULL);
@@ -2140,19 +2151,20 @@ static struct dentry *ns_mkdir_op(const struct mnt_idmap *idmap, struct inode *d
 static int ns_rmdir_op(struct inode *dir, struct dentry *dentry)
 {
 	struct aa_ns *ns, *parent;
-	/* TODO: improve permission check */
 	struct aa_label *label;
 	bool needput;
 	int error;
 
+	parent = get_ns_common_ref(dir->i_private);
 	label = begin_current_label_crit_section(&needput);
-	error = aa_may_manage_policy(current_cred(), label, NULL, NULL,
+	error = aa_may_manage_policy(current_cred(), label, parent, NULL,
 				     AA_MAY_LOAD_POLICY);
 	end_current_label_crit_section(label, needput);
-	if (error)
+	if (error) {
+		aa_put_ns(parent);
 		return error;
+	}
 
-	parent = get_ns_common_ref(dir->i_private);
 	/* rmdir calls the generic securityfs functions to remove files
 	 * from the apparmor dir. It is up to the apparmor ns locking
 	 * to avoid races.
@@ -2875,8 +2887,15 @@ static const char *policy_get_link(struct dentry *dentry,
 		return ERR_PTR(-ECHILD);
 
 	ns = aa_get_current_ns();
-	path.mnt = mntget(aafs_mnt);
+	/* ns->lock serializes against __aafs_ns_rmdir() clearing ns->dents */
+	mutex_lock_nested(&ns->lock, ns->level);
 	path.dentry = dget(ns_dir(ns));
+	mutex_unlock(&ns->lock);
+	if (!path.dentry) {
+		aa_put_ns(ns);
+		return ERR_PTR(-ENOENT);
+	}
+	path.mnt = mntget(aafs_mnt);
 	error = nd_jump_link(&path);
 	aa_put_ns(ns);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`aa_get_current_ns`
- 外部函数：`aa_get_ns`
- 外部函数：`aa_may_manage_policy`
- 外部函数：`aa_put_ns`
- 外部函数：`begin_current_label_crit_section`
- 外部函数：`container_of`
- 外部函数：`current_cred`
- 外部函数：`d_inode`
- 外部函数：`d_instantiate`
- 外部函数：`dget`
- 外部函数：`end_current_label_crit_section`
- 外部函数：`get_next_ino`
- 外部函数：`inc_nlink`
- 外部函数：`inode_lock_nested`
- 外部函数：`labels_ns`
- 外部函数：`mntget`
- 外部函数：`nd_jump_link`
- 外部函数：`new_inode`
- 外部函数：`ns_dir`
- 外部函数：`ns_subns_dir`
- 外部函数：`simple_inode_init_ts`
- 大写宏：`AA_BUG`
- 大写宏：`AA_MAY_LOAD_POLICY`
- 大写宏：`ECHILD`
- 大写宏：`ENOMEM`
- 大写宏：`ERR_PTR`
- 大写宏：`I_MUTEX_PARENT`
- 大写宏：`NULL`
- 大写宏：`S_IFDIR`
- 大写宏：`S_ISDIR`
- 大写宏：`S_ISLNK`
- 大写宏：`TODO`
- 外部类型：`It`
- 外部类型：`aa_common_ref`
- 外部类型：`aa_label`
- 外部类型：`aa_ns`
- 外部类型：`dentry`
- 外部类型：`file_operations`
- 外部类型：`inode`
- 外部类型：`inode_operations`
- 外部类型：`umode_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-bc73d28c66` → 本草稿移入 `cases/defect/auto-linux-bc73d28c66/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
