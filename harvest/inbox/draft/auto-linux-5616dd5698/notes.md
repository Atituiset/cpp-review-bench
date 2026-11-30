# auto-linux-5616dd5698

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#ca20d5a011d35fc25e328fe31ac47f7aae557c5a](https://github.com/torvalds/linux/commit/ca20d5a011d35fc25e328fe31ac47f7aae557c5a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 125 |
| 编译错误数（gcc syntax-only） | 430（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ca20d5a011d35fc25e328fe31ac47f7aae557c5a (https://github.com/torvalds/linux/commit/ca20d5a011d35fc25e328fe31ac47f7aae557c5a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 4936；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ca20d5a011d35fc25e328fe31ac47f7aae557c5a Merge tag 'ntfs-for-7.4-rc5' of git://git.kernel.org/pub/scm/linux/kernel/git/linkinjeon/ntfs :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1975,7 +1975,21 @@ int ntfs_resident_attr_value_resize(struct mft_record *m, struct attr_record *a,
  * inode i_size is that this is not necessarily uptodate.  This happens when
  * ntfs_attr_make_non_resident() is called in the ->truncate call path(s).
  */
+static int __ntfs_attr_make_non_resident(struct ntfs_inode *ni, const u32 data_size,
+		bool nowait);
+
 int ntfs_attr_make_non_resident(struct ntfs_inode *ni, const u32 data_size)
+{
+	return __ntfs_attr_make_non_resident(ni, data_size, false);
+}
+
+/*
+ * With @nowait the folio lock is only tried: a caller that holds mrec_lock
+ * must not wait for a folio lock, the read path takes them the other way
+ * round. Fails with -EAGAIN if the folio is locked.
+ */
+static int __ntfs_attr_make_non_resident(struct ntfs_inode *ni, const u32 data_size,
+		bool nowait)
 {
 	s64 new_size;
 	struct inode *vi = VFS_I(ni);
@@ -2056,10 +2070,23 @@ int ntfs_attr_make_non_resident(struct ntfs_inode *ni, const u32 data_size)
 		 * outside all ntfs locks, we need to get the folio now.
 		 */
 		folio = __filemap_get_folio(vi->i_mapping, 0,
-					    FGP_CREAT | FGP_LOCK,
+					    FGP_CREAT | FGP_LOCK |
+					    (nowait ? FGP_NOWAIT : 0),
 					    mapping_gfp_mask(vi->i_mapping));
 		if (IS_ERR(folio)) {
 			err = -ENOMEM;
+			if (nowait) {
+				/*
+				 * FGP_NOWAIT also fails when it can not
+				 * allocate the folio. Only a folio that is
+				 * there and locked means a busy folio.
+				 */
+				folio = filemap_get_folio(vi->i_mapping, 0);
+				if (!IS_ERR(folio)) {
+					folio_put(folio);
+					err = -EAGAIN;
+				}
+			}
 			goto err_out;
 		}
 
@@ -2323,7 +2350,7 @@ int ntfs_attr_set(struct ntfs_inode *ni, s64 ofs, s64 cnt, const u8 val)
 
 	index = ofs >> PAGE_SHIFT;
 	while (cnt) {
-		folio = read_mapping_folio(mapping, index, NULL);
+		folio = ntfs_read_metadata_folio(mapping, index);
 		if (IS_ERR(folio)) {
 			ret = PTR_ERR(folio);
 			ntfs_error(VFS_I(ni)->i_sb, "Failed to read a page %lu for attr %#x: %ld",
@@ -4895,8 +4922,23 @@ static int ntfs_resident_attr_resize(struct ntfs_inode *attr_ni, const s64 newsi
 	/* There is not enough space in the mft record to perform the resize. */
 
 	/* Make the attribute non-resident if possible. */
-	err = ntfs_attr_make_non_resident(attr_ni,
-			le32_to_cpu(ctx->attr->data.resident.value_length));
+	err = __ntfs_attr_make_non_resident(attr_ni,
+			le32_to_cpu(ctx->attr->data.resident.value_length), true);
+	/*
+	 * A reader holding folio 0 waits for mrec_lock, which we hold. Do not
+	 * wait for it and do not look for room elsewhere either: the reader
+	 * keeps the folio until we drop the lock, so the attribute can neither
+	 * be converted nor written without waiting for it, and the loop below
+	 * would only convert other attributes for nothing.
+	 */
+	if (err == -EAGAIN) {
+		/*
+		 * Not -EAGAIN, it would reach user space and index.c uses it
+		 * for its own retry. Not -ENOSPC, the record is not full.
+		 */
+		err = -EBUSY;
+		goto put_err_out;
+	}
 	if (!err) {
 		mark_mft_record_dirty(ctx->ntfs_ino);
 		ntfs_attr_put_search_ctx(ctx);
@@ -4913,12 +4955,14 @@ static int ntfs_resident_attr_resize(struct ntfs_inode *attr_ni, const s64 newsi
 	while (!(err = ntfs_attr_lookup(AT_UNUSED, NULL, 0, 0, 0, NULL, 0, ctx))) {
 		struct inode *tvi;
 		struct attr_record *a;
+		__le16 *name;
 		u32 value_len;
 
 		a = ctx->attr;
 		if (a->non_resident || a->type == AT_ATTRIBUTE_LIST)
 			continue;
 		value_len = le32_to_cpu(a->data.resident.value_length);
+		name = (__le16 *)((u8 *)a + le16_to_cpu(a->name_offset));
 
 		if (ntfs_attr_can_be_non_resident(vol, a->type))
 			continue;
@@ -4933,18 +4977,65 @@ static int ntfs_resident_attr_resize(struct ntfs_inode *attr_ni, const s64 newsi
 		if (a->type == AT_DATA && !value_len)
 			continue;
 
-		if (a->type == AT_DATA)
-			tvi = ntfs_iget(sb, base_ni->mft_no);
-		else
-			tvi = ntfs_attr_iget(VFS_I(base_ni), a->type,
-				(__le16 *)((u8 *)a + le16_to_cpu(a->name_offset)),
+		/*
+		 * Th
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__filemap_get_folio`
- 外部函数：`aligned`
- 外部函数：`fields`
- 外部函数：`iput`
- 外部函数：`kmem_cache_free`
- 外部函数：`le16_to_cpu`
- 外部函数：`le64_to_cpu`
- 外部函数：`likely`
- 外部函数：`manually`
- 外部函数：`map_extent_mft_record`
- 外部函数：`map_mft_record`
- 外部函数：`mapping_gfp_mask`
- 外部函数：`mark_mft_record_dirty`
- 外部函数：`memcmp`
- 外部函数：`min_t`
- 外部函数：`ntfs_are_names_equal`
- 外部函数：`ntfs_attr_iget`
- 外部函数：`ntfs_collate_names`
- 外部函数：`ntfs_debug`
- 外部函数：`ntfs_error`
- 外部函数：`ntfs_iget`
- 外部函数：`offsetof`
- 外部函数：`path`
- 外部函数：`read_mapping_folio`
- 外部函数：`response`
- 外部函数：`unlikely`
- 外部函数：`unmap_extent_mft_record`
- 外部函数：`unmap_mft_record`
- 大写宏：`ATTR_COMPRESSION_MASK`
- 大写宏：`ATTR_DEF_RESIDENT`
- 大写宏：`ATTR_IS_SPARSE`
- 大写宏：`AT_ATTRIBUTE_LIST`
- 大写宏：`AT_DATA`
- 大写宏：`AT_EA_INFORMATION`
- 大写宏：`AT_END`
- 大写宏：`AT_FILE_NAME`
- 大写宏：`AT_INDEX_ROOT`
- 大写宏：`AT_OBJECT_ID`
- 大写宏：`AT_STANDARD_INFORMATION`
- 大写宏：`AT_UNNAMED`
- 大写宏：`AT_UNUSED`
- 大写宏：`AT_VOLUME_INFORMATION`
- 大写宏：`AT_VOLUME_NAME`
- 大写宏：`CASE_SENSITIVE`
- 大写宏：`EINVAL`
- 大写宏：`EIO`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`EPERM`
- 大写宏：`FGP_CREAT`
- 大写宏：`FGP_LOCK`
- 大写宏：`IGNORE_CASE`
- 大写宏：`IS_ERR`
- 大写宏：`MFT`
- 大写宏：`MREF_LE`
- 大写宏：`MSEQNO_LE`
- 大写宏：`NTFS_I`
- 大写宏：`NTFS_MAX_LABEL_LEN`
- 大写宏：`NULL`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PTR_ERR`
- 大写宏：`VFS_I`
- 大写宏：`WARN_ON`
- 外部类型：`Absurd`
- 外部类型：`Also`
- 外部类型：`AttrDef`
- 外部类型：`Attribute`
- 外部类型：`Base`
- 外部类型：`Before`
- 外部类型：`Catch`
- 外部类型：`Cause`
- 外部类型：`Check`
- 外部类型：`Continue`
- 外部类型：`Corrupt`
- 外部类型：`Couldn`
- 外部类型：`Do`
- 外部类型：`Done`
- 外部类型：`Ensure`
- 外部类型：`Entering`
- 外部类型：`Error`
- 外部类型：`Failed`
- 外部类型：`Find`
- 外部类型：`First`
- 外部类型：`Found`
- 外部类型：`Got`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Inode`
- 外部类型：`Iterate`
- 外部类型：`Make`
- 外部类型：`Mft`
- 外部类型：`No`
- 外部类型：`Not`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`On`
- 外部类型：`Only`
- 外部类型：`Otherwise`
- 外部类型：`Out`
- 外部类型：`Preliminary`
- 外部类型：`Proceed`
- 外部类型：`Run`
- 外部类型：`Sanity`
- 外部类型：`Setup`
- 外部类型：`Since`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Thus`
- 外部类型：`Unmount`
- 外部类型：`Use`
- 外部类型：`We`
- 外部类型：`attr_def`
- 外部类型：`attr_list_entry`
- 外部类型：`attr_record`
- 外部类型：`ea_information`
- 外部类型：`file_name_attr`
- 外部类型：`index_entry_header`
- 外部类型：`index_header`
- 外部类型：`index_root`
- 外部类型：`inode`
- 外部类型：`mft_record`
- 外部类型：`ntfs_attr_search_ctx`
- 外部类型：`ntfs_inode`
- 外部类型：`ntfs_volume`
- 外部类型：`standard_information`
- 外部类型：`volume_information`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5616dd5698` → 本草稿移入 `cases/defect/auto-linux-5616dd5698/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
