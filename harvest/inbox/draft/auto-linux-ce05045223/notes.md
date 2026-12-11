# auto-linux-ce05045223

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0](https://github.com/torvalds/linux/commit/0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 109 |
| 编译错误数（gcc syntax-only） | 30（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0 (https://github.com/torvalds/linux/commit/0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0 Merge tag 'fuse-fixes-7.4-rc7' of git://git.kernel.org/pub/scm/linux/kernel/git/mszeredi/fuse :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -802,7 +802,7 @@ struct fuse_conn {
 	/** @vdax_mode: Virtiofs DAX mode */
 	enum fuse_vdax_mode vdax_mode;
 
-	/** @dax: Dax specific conn data, non-NULL if virtiofs DAX is enabled */
+	/** @vdax: Dax specific conn data, non-NULL if virtiofs DAX is enabled */
 	struct fuse_conn_vdax *vdax;
 #endif
 
@@ -1270,6 +1270,8 @@ struct posix_acl *fuse_get_acl(const struct mnt_idmap *idmap,
 int fuse_set_acl(const struct mnt_idmap *, struct dentry *dentry,
 		 struct posix_acl *acl, int type);
 
+bool fuse_size_change_allowed(struct inode *inode);
+
 /* readdir.c */
 int fuse_readdir(struct file *file, struct dir_context *ctx);
 
@@ -1403,6 +1405,16 @@ extern void fuse_sysctl_unregister(void);
 
 /* ext_map.c */
 
+/*
+ * S_DAX on a plain fuse connection means a passthrough extent map on a dax
+ * device.  On virtiofs the same flag means per inode virtiofs DAX instead,
+ * which is a completely different mechanism (see FUSE_IS_VDAX()).
+ */
+static inline bool FUSE_IS_EXTMAP_DAX(struct inode *inode)
+{
+	return IS_DAX(inode) && !get_fuse_conn(inode)->is_virtiofs;
+}
+
 void fuse_ext_map_destroy(struct fuse_backing *fb);
 ssize_t fuse_ext_map_write_iter(struct kiocb *iocb, struct iov_iter *from);
 ssize_t fuse_ext_map_read_iter(struct kiocb *iocb, struct iov_iter *to);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`failed`
- 外部函数：`open`
- 外部函数：`policy`
- 外部函数：`readdir`
- 大写宏：`BSD`
- 大写宏：`CAP_FSETID`
- 大写宏：`FUSE_BACKING_DAXDEV`
- 大写宏：`FUSE_BACKING_EXTMAP`
- 大写宏：`FUSE_BACKING_PATH`
- 大写宏：`FUSE_VDAX_ALWAYS`
- 大写宏：`FUSE_VDAX_INODE_DEFAULT`
- 大写宏：`FUSE_VDAX_INODE_USER`
- 大写宏：`FUSE_VDAX_NEVER`
- 大写宏：`INIT`
- 大写宏：`NFS`
- 大写宏：`O_TRUNC`
- 大写宏：`READLINK`
- 大写宏：`SETATTR`
- 外部类型：`Are`
- 外部类型：`Cannot`
- 外部类型：`Connection`
- 外部类型：`Constrain`
- 外部类型：`Current`
- 外部类型：`Do`
- 外部类型：`Does`
- 外部类型：`Don`
- 外部类型：`Filesystem`
- 外部类型：`Is`
- 外部类型：`Lock`
- 外部类型：`Maximum`
- 外部类型：`Number`
- 外部类型：`Only`
- 外部类型：`Refcount`
- 外部类型：`Return`
- 外部类型：`The`
- 外部类型：`Use`
- 外部类型：`Used`
- 外部类型：`atomic64_t`
- 外部类型：`atomic_t`
- 外部类型：`cred`
- 外部类型：`dax_device`
- 外部类型：`fuse_chan`
- 外部类型：`fuse_iext`
- 外部类型：`kgid_t`
- 外部类型：`kuid_t`
- 外部类型：`path`
- 外部类型：`pid_namespace`
- 外部类型：`rb_root`
- 外部类型：`rcu_head`
- 外部类型：`refcount_t`
- 外部类型：`rhash_head`
- 外部类型：`spinlock_t`
- 外部类型：`user_namespace`
- 外部类型：`wait_queue_head_t`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-ce05045223` → 本草稿移入 `cases/defect/auto-linux-ce05045223/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
