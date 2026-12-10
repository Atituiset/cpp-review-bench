# auto-linux-297802ee6a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#e844957d87c06463e4a63eae5a2544b9fec88b31](https://github.com/torvalds/linux/commit/e844957d87c06463e4a63eae5a2544b9fec88b31) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 36 |
| 编译错误数（gcc syntax-only） | 30（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e844957d87c06463e4a63eae5a2544b9fec88b31 (https://github.com/torvalds/linux/commit/e844957d87c06463e4a63eae5a2544b9fec88b31)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 256；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e844957d87c06463e4a63eae5a2544b9fec88b31 Merge tag 'nfsd-7.4-3' of git://git.kernel.org/pub/scm/linux/kernel/git/cel/linux :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -250,10 +250,20 @@ static inline bool nfsd4_create_is_exclusive(int createmode)
 		createmode == NFS4_CREATE_EXCLUSIVE4_1;
 }
 
+static bool nfsd4_create_verf_matches(struct dentry *child, const u32 *verf)
+{
+	struct inode *inode = d_inode(child);
+
+	return inode_get_mtime_sec(inode) == verf[0] &&
+	       inode_get_atime_sec(inode) == verf[1] &&
+	       inode->i_size == 0;
+}
+
 static struct file *do_lookup_open(struct path *parent,
 				   struct qstr *name,
 				   unsigned int oflags,
-				   umode_t mode)
+				   umode_t mode,
+				   const u32 *verf)
 {
 	struct file *filp = NULL;
 	struct path path;
@@ -272,13 +282,18 @@ static struct file *do_lookup_open(struct path *parent,
 
 	if (d_really_is_positive(child)) {
 		/*
-		 * open the file so that we consistently have a valid
-		 * op_filp and consequently a valid ->f_path.dentry.
+		 * Open an existing file so that op_filp and its ->f_path.dentry
+		 * are valid. Skip the open for a create that fails with
+		 * EEXIST. dentry_open() would break a lease, and with
+		 * O_NONBLOCK could return EWOULDBLOCK in place of EEXIST.
 		 */
 		int err = nfsd_check_obj_isreg(child);
 
 		if (err)
 			filp = ERR_PTR(err);
+		else if ((oflags & O_EXCL) ||
+			 (verf && !nfsd4_create_verf_matches(child, verf)))
+			filp = ERR_PTR(-EEXIST);
 		else
 			filp = dentry_open(&path, oflags, current_cred());
 	} else if (!(oflags & O_CREAT)) {
@@ -289,6 +304,9 @@ static struct file *do_lookup_open(struct path *parent,
 		filp = dentry_create(&path, oflags, mode, current_cred());
 		child = path.dentry;
 	}
+	/* O_NONBLOCK is for break_lease(). Keep it out of the cached file. */
+	if (!IS_ERR(filp))
+		filp->f_flags &= ~O_NONBLOCK;
 	end_creating(child);
 out:
 	if (!want_write_err)
@@ -312,13 +330,13 @@ nfsd4_create_file(struct svc_rqst *rqstp, struct svc_fh *fhp,
 		.na_iattr	= iap,
 		.na_seclabel	= &open->op_label,
 	};
-	int oflags = O_CREAT | O_LARGEFILE;
+	int oflags = O_CREAT | O_LARGEFILE | O_NONBLOCK;
 	struct dentry *child = ERR_PTR(-EINVAL);
 	struct path parent = {
 		.mnt = fhp->fh_export->ex_path.mnt,
 		.dentry = fhp->fh_dentry,
 	};
-	__u32 v_mtime, v_atime;
+	u32 verf[2] = {};
 	__be32 status, create_status;
 	int want_write_err;
 
@@ -395,8 +413,6 @@ nfsd4_create_file(struct svc_rqst *rqstp, struct svc_fh *fhp,
 		attrs.na_pacl = posix_acl_dup(open->op_pacl);
 	}
 
-	v_mtime = 0;
-	v_atime = 0;
 	if (nfsd4_create_is_exclusive(open->op_createmode)) {
 		u32 *verifier = (u32 *)open->op_verf.data;
 
@@ -405,16 +421,16 @@ nfsd4_create_file(struct svc_rqst *rqstp, struct svc_fh *fhp,
 		 * the high bit set, as do xfs filesystems without the
 		 * "bigtime" feature. So just clear the high bits. If this
 		 * is ever changed to use different attrs for storing the
-		 * verifier, then do_open_lookup() will also need to be
-		 * fixed accordingly.
+		 * verifier, then nfsd4_create_verf_matches() will also need to
+		 * be fixed accordingly.
 		 */
-		v_mtime = verifier[0] & 0x7fffffff;
-		v_atime = verifier[1] & 0x7fffffff;
+		verf[0] = verifier[0] & 0x7fffffff;
+		verf[1] = verifier[1] & 0x7fffffff;
 
 		iap->ia_valid |= ATTR_MTIME | ATTR_ATIME |
 				 ATTR_MTIME_SET|ATTR_ATIME_SET;
-		iap->ia_mtime.tv_sec = v_mtime;
-		iap->ia_atime.tv_sec = v_atime;
+		iap->ia_mtime.tv_sec = verf[0];
+		iap->ia_atime.tv_sec = verf[1];
 		iap->ia_mtime.tv_nsec = 0;
 		iap->ia_atime.tv_nsec = 0;
 	}
@@ -428,7 +444,9 @@ nfsd4_create_file(struct svc_rqst *rqstp, struct svc_fh *fhp,
 				       &QSTR_LEN(open->op_fname,
 						 open->op_fnamelen),
 				       oflags,
-				       open->op_iattr.ia_mode);
+				       open->op_iattr.ia_mode,
+				       nfsd4_create_is_exclusive(open->op_createmode) ?
+				       verf : NULL);
 	if (IS_ERR(open->op_filp)) {
 		int hosterr = PTR_ERR(open->op_filp);
 
@@ -456,9 +474,7 @@ nfsd4_create_file(struct svc_rqst *rqstp, struct svc_fh *fhp,
 
 	if (!open->op_created &&
 	    nfsd4_create_is_exclusive(open->op_createmode) &&
-	    inode_get_mtime_sec(d_inode
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`current_cred`
- 外部函数：`d_inode`
- 外部函数：`d_really_is_positive`
- 外部函数：`dentry_create`
- 外部函数：`dentry_open`
- 外部函数：`do_open_lookup`
- 外部函数：`end_creating`
- 外部函数：`inode_get_atime_sec`
- 外部函数：`inode_get_mtime_sec`
- 外部函数：`posix_acl_dup`
- 大写宏：`ATTR_ATIME`
- 大写宏：`ATTR_ATIME_SET`
- 大写宏：`ATTR_MTIME`
- 大写宏：`ATTR_MTIME_SET`
- 大写宏：`EFTYPE`
- 大写宏：`EINVAL`
- 大写宏：`EISDIR`
- 大写宏：`ELOOP`
- 大写宏：`ERR_PTR`
- 大写宏：`IS_ERR`
- 大写宏：`NFS4_CREATE_EXCLUSIVE`
- 大写宏：`NFS4_CREATE_EXCLUSIVE4_1`
- 大写宏：`NULL`
- 大写宏：`O_CREAT`
- 大写宏：`O_LARGEFILE`
- 大写宏：`PTR_ERR`
- 大写宏：`QSTR_LEN`
- 大写宏：`S_ISDIR`
- 大写宏：`S_ISLNK`
- 大写宏：`S_ISREG`
- 外部类型：`If`
- 外部类型：`So`
- 外部类型：`dentry`
- 外部类型：`file`
- 外部类型：`path`
- 外部类型：`qstr`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-297802ee6a` → 本草稿移入 `cases/defect/auto-linux-297802ee6a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
