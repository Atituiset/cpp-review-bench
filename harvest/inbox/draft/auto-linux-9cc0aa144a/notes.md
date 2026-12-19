# auto-linux-9cc0aa144a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#ae0542ad5667fc4714d3ccb02556e741411656e1](https://github.com/torvalds/linux/commit/ae0542ad5667fc4714d3ccb02556e741411656e1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ae0542ad5667fc4714d3ccb02556e741411656e1 (https://github.com/torvalds/linux/commit/ae0542ad5667fc4714d3ccb02556e741411656e1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 515；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ae0542ad5667fc4714d3ccb02556e741411656e1 Merge tag 'drm-xe-fixes-2026-12-17' of https://gitlab.freedesktop.org/drm/xe/kernel into drm-fixes :: PR 修复动作推断：修复前越界访问（加边界/长度检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -7,6 +7,8 @@
 
 #include <linux/error-injection.h>
 
+#include <linux/mmzone.h>
+#include <linux/string.h>
 #include <linux/utsname.h>
 #include <drm/drm_managed.h>
 
@@ -22,8 +24,6 @@
 #include "xe_mmio.h"
 #include "xe_module.h"
 
-#define GUC_LOG_CHUNK_SIZE			SZ_2M
-
 /* Magic keys define */
 #define GUC_LFD_DRIVER_KEY_STREAMING		0x8086AAAA474C5346
 #define GUC_LFD_LOG_BUFFER_MARKER_2		0xDEADFEED
@@ -42,6 +42,13 @@
 #define GUC_LOG_BUFFER_STATE_HEADER_LENGTH	4096
 #define GUC_LOG_BUFFER_INIT_CONFIG		3
 
+/* Keep under PAGE_ALLOC_COSTLY_ORDER to improve reliability of guc log capture
+ * under memory fragmentation and near-OOM.
+ */
+#define GUC_LOG_CHUNK_SIZE			SZ_16K
+static_assert(GUC_LOG_CHUNK_SIZE >= GUC_LOG_BUFFER_STATE_HEADER_LENGTH);
+static_assert(GUC_LOG_CHUNK_SIZE < (PAGE_SIZE << PAGE_ALLOC_COSTLY_ORDER));
+
 struct guc_log_buffer_entry_list {
 	u32 offset;
 	u32 rd_ptr;
@@ -113,11 +120,12 @@ log_to_xe(struct xe_guc_log *log)
 
 static struct xe_guc_log_snapshot *xe_guc_log_snapshot_alloc(struct xe_guc_log *log, bool atomic)
 {
+	gfp_t gfp = atomic ? GFP_ATOMIC : (GFP_KERNEL | __GFP_RETRY_MAYFAIL);
 	struct xe_guc_log_snapshot *snapshot;
 	size_t remain;
 	int i;
 
-	snapshot = kzalloc_obj(*snapshot, atomic ? GFP_ATOMIC : GFP_KERNEL);
+	snapshot = kzalloc_obj(*snapshot, gfp);
 	if (!snapshot)
 		return NULL;
 
@@ -130,15 +138,15 @@ static struct xe_guc_log_snapshot *xe_guc_log_snapshot_alloc(struct xe_guc_log *
 	snapshot->num_chunks = DIV_ROUND_UP(snapshot->size, GUC_LOG_CHUNK_SIZE);
 
 	snapshot->copy = kzalloc_objs(*snapshot->copy, snapshot->num_chunks,
-				      atomic ? GFP_ATOMIC : GFP_KERNEL);
+				      gfp);
 	if (!snapshot->copy)
 		goto fail_snap;
 
 	remain = snapshot->size;
 	for (i = 0; i < snapshot->num_chunks; i++) {
 		size_t size = min(GUC_LOG_CHUNK_SIZE, remain);
 
-		snapshot->copy[i] = kmalloc(size, atomic ? GFP_ATOMIC : GFP_KERNEL);
+		snapshot->copy[i] = kmalloc(size, gfp);
 		if (!snapshot->copy[i])
 			goto fail_copy;
 		remain -= size;
@@ -499,47 +507,54 @@ xe_guc_log_add_log_event(struct drm_printer *p, struct xe_guc_log_snapshot *snap
 	return size;
 }
 
+static bool
+xe_guc_log_has_nonzero(struct xe_guc_log_snapshot *snapshot, size_t offset,
+		       size_t buf_size)
+{
+	size_t chunk_from = offset % GUC_LOG_CHUNK_SIZE;
+	u32 chunk_id = offset / GUC_LOG_CHUNK_SIZE;
+	size_t remain = buf_size;
+
+	while (remain) {
+		size_t len = min(GUC_LOG_CHUNK_SIZE - chunk_from, remain);
+
+		if (memchr_inv(snapshot->copy[chunk_id] + chunk_from, 0, len))
+			return true;
+
+		remain -= len;
+		chunk_id++;
+		chunk_from = 0;
+	}
+
+	return false;
+}
+
 static int
 xe_guc_log_add_crash_dump(struct drm_printer *p, struct xe_guc_log_snapshot *snapshot,
 			  struct guc_lic_save *config)
 {
 	struct guc_log_buffer_entry_list *entry;
-	int chunk_from, chunk_id;
-	int from, to, i;
-	size_t size = 0;
-	u32 *buf32;
+	struct guc_lfd_data lfd;
+	size_t size;
 
 	entry = &config->entry[GUC_LOG_TYPE_CRASH_DUMP];
 
-	/* Skip zero sized crash dump */
-	if (!entry->buf_size)
+	/* Skip zero sized or all-zero crash dump */
+	if (!entry->buf_size ||
+	    !xe_guc_log_has_nonzero(snapshot, entry->offset, entry->buf_size))
 		return 0;
 
-	/* Check if crash dump section are all zero */
-	from = entry->offset;
-	to = entry->offset + entry->buf_size;
-	chunk_from = from % GUC_LOG_CHUNK_SIZE;
-	chunk_id = from / GUC_LOG_CHUNK_SIZE;
-	buf32 = snapshot->copy[chunk_id] + chunk_from;
-
-	for (i = 0; i < entry->buf_size / sizeof(u32); i++)
-		if (buf32[i])
-			break;
-
-	/* Buffer has non-zero data? */
-	if (i < entry->buf_size / sizeof(u32)) {
-		struct guc_lfd_data lfd;
+	size = xe_guc_log_add_lfd_header(&lfd);
+	lfd.header |= FIELD_PREP(GUC_LFD_DATA_HEADER_MASK_TYPE, GUC_LFD_TYPE_FW_CRASH_DUMP);
+	/* Calculate data length */
+	lfd.data_count = DIV_ROUND_UP(entry->buf_size, sizeof(u32));
+	/* Output GUC_LFD_TYPE_FW_CRASH_DUMP header */
+	lfd_output_binary(p, (char *)&lfd, size);
 
-		size = xe_guc_log_add_lfd_header(&lfd
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`kmalloc`
- 外部函数：`kzalloc_obj`
- 外部函数：`kzalloc_objs`
- 外部函数：`min`
- 外部函数：`offsetof`
- 外部函数：`seq_write`
- 大写宏：`DIV_ROUND_UP`
- 大写宏：`FIELD_PREP`
- 大写宏：`FIELD_PREP_CONST`
- 大写宏：`GFP_ATOMIC`
- 大写宏：`GFP_KERNEL`
- 大写宏：`GUC_LFD_DATA_HEADER_MASK_MAGIC`
- 大写宏：`GUC_LFD_DATA_HEADER_MASK_TYPE`
- 大写宏：`GUC_LFD_TYPE_FW_CRASH_DUMP`
- 大写宏：`GUC_LIC_TYPE_BUILD_PLATFORM_ID`
- 大写宏：`GUC_LIC_TYPE_GUC_SW_VERSION`
- 大写宏：`GUC_LOG_LIC_TYPE_FIRST`
- 大写宏：`GUC_LOG_LIC_TYPE_LAST`
- 大写宏：`GUC_LOG_TYPE_CRASH_DUMP`
- 大写宏：`KLV`
- 大写宏：`NULL`
- 大写宏：`SZ_2M`
- 外部类型：`Array`
- 外部类型：`Buffer`
- 外部类型：`Calculate`
- 外部类型：`Check`
- 外部类型：`Magic`
- 外部类型：`Output`
- 外部类型：`Range`
- 外部类型：`Skip`
- 外部类型：`drm_printer`
- 外部类型：`guc_lfd_data`
- 外部类型：`size_t`
- 外部类型：`xe_guc_log`
- 外部类型：`xe_guc_log_snapshot`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-9cc0aa144a` → 本草稿移入 `cases/defect/auto-linux-9cc0aa144a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
