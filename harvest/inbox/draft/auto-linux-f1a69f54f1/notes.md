# auto-linux-f1a69f54f1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#1c9db8ae9d1aaf4721b8f7c56beabc49503e53b9](https://github.com/torvalds/linux/commit/1c9db8ae9d1aaf4721b8f7c56beabc49503e53b9) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1c9db8ae9d1aaf4721b8f7c56beabc49503e53b9 (https://github.com/torvalds/linux/commit/1c9db8ae9d1aaf4721b8f7c56beabc49503e53b9)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 468；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1c9db8ae9d1aaf4721b8f7c56beabc49503e53b9 Merge tag 'vfs-7.5-rc1.misc' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -465,11 +465,10 @@ static void __init initramfs_test_fname_path_max(struct kunit *test)
 	char *err;
 	size_t len;
 	struct kstat st0 = {}, st1 = {};
-	char fdata[] = "this file data will not be unpacked";
 	struct test_fname_path_max {
 		char fname_oversize[PATH_MAX + 1];
 		char fname_ok[PATH_MAX];
-		char cpio_src[(CPIO_HDRLEN + PATH_MAX + 3 + sizeof(fdata)) * 2];
+		char cpio_src[(CPIO_HDRLEN + PATH_MAX + 3) * 2];
 	} *tbufs = kzalloc_obj(struct test_fname_path_max);
 	struct initramfs_test_cpio c[] = { {
 		.magic = "070701",
@@ -478,8 +477,6 @@ static void __init initramfs_test_fname_path_max(struct kunit *test)
 		.nlink = 1,
 		.namesize = sizeof(tbufs->fname_oversize),
 		.fname = tbufs->fname_oversize,
-		.filesize = sizeof(fdata),
-		.data = fdata,
 	}, {
 		.magic = "070701",
 		.ino = 2,
@@ -546,6 +543,218 @@ static void __init initramfs_test_hdr_hex(struct kunit *test)
 	kfree(tbufs);
 }
 
+static void __init initramfs_test_dir_dataseg(struct kunit *test)
+{
+	char *err;
+	size_t len;
+	struct kstat st0 = {};
+	char fdata[] = "dir with data segment will not be unpacked";
+	struct initramfs_test_bufs {
+		char cpio_src[(CPIO_HDRLEN + PATH_MAX + 3) * 2 + sizeof(fdata)];
+	} *tbufs = kzalloc_obj(struct initramfs_test_bufs);
+	struct initramfs_test_cpio c[] = { {
+		.magic = "070701",
+		.ino = 1,
+		.mode = S_IFDIR | 0777,
+		.nlink = 1,
+		.namesize = sizeof("initramfs_test_dir_dataseg"),
+		.fname = "initramfs_test_dir_dataseg",
+		.filesize = sizeof(fdata),
+		.data = fdata,
+	}, {
+		.magic = "070701",
+		.ino = 2,
+		.mode = S_IFDIR | 0777,
+		.nlink = 1,
+		.namesize = sizeof("initramfs_test_dir_no_dataseg"),
+		.fname = "initramfs_test_dir_no_dataseg",
+	} };
+
+	len = fill_cpio(c, ARRAY_SIZE(c), false, tbufs->cpio_src);
+
+	/* no error: unpack skips non-file/symlink entries with data segment */
+	err = unpack_to_rootfs(tbufs->cpio_src, len);
+	KUNIT_EXPECT_NULL(test, err);
+
+	KUNIT_EXPECT_EQ(test, init_stat("initramfs_test_dir_dataseg", &st0, 0),
+			-ENOENT);
+	KUNIT_EXPECT_EQ(test,
+			init_stat("initramfs_test_dir_no_dataseg", &st0, 0), 0);
+	KUNIT_EXPECT_EQ(test, init_rmdir("initramfs_test_dir_no_dataseg"), 0);
+
+	kfree(tbufs);
+}
+
+static void __init initramfs_test_overwrite(struct kunit *test)
+{
+	char *err;
+	size_t len;
+	struct kstat st = {};
+	struct initramfs_test_cpio c[] = { {
+		.magic = "070701",
+		.ino = 1,
+		.mode = S_IFDIR | 0777,
+		.nlink = 1,
+		.namesize = sizeof("dir_to_file"),
+		.fname = "dir_to_file",
+	}, {
+		.magic = "070701",
+		.ino = 2,
+		/* S_IFDIR->S_IFREG: rmdir(existing) and replace */
+		.mode = S_IFREG | 0766,
+		.nlink = 1,
+		.namesize = sizeof("dir_to_file"),
+		.fname = "dir_to_file",
+	}, {
+		.magic = "070701",
+		.ino = 3,
+		.mode = S_IFREG | 0777,
+		.nlink = 1,
+		.namesize = sizeof("file_to_dir"),
+		.fname = "file_to_dir",
+	}, {
+		.magic = "070701",
+		.ino = 4,
+		/* S_IFREG->S_IFDIR: unlink(existing) and replace */
+		.mode = S_IFDIR | 0766,
+		.nlink = 1,
+		.namesize = sizeof("file_to_dir"),
+		.fname = "file_to_dir",
+	} };
+	struct initramfs_test_bufs {
+		char cpio_src[(CPIO_HDRLEN + PATH_MAX + 3) * ARRAY_SIZE(c)];
+	} *tbufs = kzalloc_obj(struct initramfs_test_bufs);
+
+	len = fill_cpio(c, ARRAY_SIZE(c), false, tbufs->cpio_src);
+
+	err = unpack_to_rootfs(tbufs->cpio_src, len);
+	KUNIT_EXPECT_NULL(test, err);
+
+	KUNIT_EXPECT_EQ(test, init_stat("dir_to_file", &st, 0), 0);
+	KUNIT_EXPECT_EQ(test, st.mode, S_IFREG | 0766);
+	KUNIT_EXPECT_EQ(test, init_unlink("dir_to_file"), 0);
+	KUNIT_EXPECT_EQ(test, init_stat("file_to_dir", &st, 0), 0);
+	KUNIT_EXPECT_EQ(test, st.mode, S_IFDIR | 0766);
+	KUNIT_EXPECT_EQ(test, init_rmdir("file_to_dir"), 0);
+	kfree(tbufs);
+}
+
+static void __init initramfs_test_overwrite_trunc(struct kunit *test)
+{
+	char *err;
+	size_t len;
+	struct kstat st = {};
+	struct file *file;
+	char fdata_long[] = "loooooooooooooooong";
+	char fdata_short[] = "short";
+	struct initramfs_test_cpio c[] = { {
+		.magic = "070701",
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`kfree`
- 外部函数：`kzalloc_obj`
- 大写宏：`CPIO_HDRLEN`
- 大写宏：`KUNIT_CASE`
- 大写宏：`PATH_MAX`
- 外部类型：`The`
- 外部类型：`cannot`
- 外部类型：`initramfs_test_cpio`
- 外部类型：`kstat`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-f1a69f54f1` → 本草稿移入 `cases/defect/auto-linux-f1a69f54f1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
