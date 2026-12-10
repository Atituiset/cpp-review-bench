# auto-linux-5fba7d0783

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#c19bf10219fda08c9dcaa8aea6a9d324e2348789](https://github.com/torvalds/linux/commit/c19bf10219fda08c9dcaa8aea6a9d324e2348789) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c19bf10219fda08c9dcaa8aea6a9d324e2348789 (https://github.com/torvalds/linux/commit/c19bf10219fda08c9dcaa8aea6a9d324e2348789)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c19bf10219fda08c9dcaa8aea6a9d324e2348789 Merge tag 'libcrypto-fixes-for-linus' of git://git.kernel.org/pub/scm/linux/kernel/git/ebiggers/linux :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -240,6 +240,19 @@ skcipher_request_is_linear_lowmem(const struct skcipher_request *req)
 	       req->src->length >= req->cryptlen;
 }
 
+/*
+ * Flush the dcache for a linear region [off, off + len) within a single
+ * scatterlist element @sg.  This must be called after writing directly to
+ * sg_virt(sg) without going through scatterwalk_done_dst().
+ */
+static __always_inline void sg_flush_dcache(struct scatterlist *sg,
+					    unsigned int off, unsigned int len)
+{
+	if (ARCH_IMPLEMENTS_FLUSH_DCACHE_PAGE)
+		__scatterwalk_flush_dcache_pages(sg_page(sg), sg->offset + off,
+						 len);
+}
+
 /*
  * Call crypt_func() (a function that operates on simple virtual addresses) zero
  * or more times to en/decrypt 'cryptlen' bytes of data from the source
@@ -462,6 +475,7 @@ crypto_aes_cbc_cts_encrypt(struct skcipher_request *req)
 		/* Fast path */
 		aes_cbc_cts_encrypt(sg_virt(req->dst), sg_virt(req->src),
 				    req->cryptlen, req->iv, key);
+		sg_flush_dcache(req->dst, 0, req->cryptlen);
 		return 0;
 	}
 	return crypto_aes_cbc_cts_crypt_nonlinear(req, /* enc= */ true);
@@ -479,6 +493,7 @@ crypto_aes_cbc_cts_decrypt(struct skcipher_request *req)
 		/* Fast path */
 		aes_cbc_cts_decrypt(sg_virt(req->dst), sg_virt(req->src),
 				    req->cryptlen, req->iv, key);
+		sg_flush_dcache(req->dst, 0, req->cryptlen);
 		return 0;
 	}
 	return crypto_aes_cbc_cts_crypt_nonlinear(req, /* enc= */ false);
@@ -584,6 +599,7 @@ static __maybe_unused int crypto_aes_xts_encrypt(struct skcipher_request *req)
 		/* Fast path */
 		aes_xts_encrypt(sg_virt(req->dst), sg_virt(req->src),
 				req->cryptlen, req->iv, key, /* cont= */ false);
+		sg_flush_dcache(req->dst, 0, req->cryptlen);
 		return 0;
 	}
 	return crypto_aes_xts_crypt_nonlinear(req, /* enc= */ true);
@@ -600,6 +616,7 @@ static __maybe_unused int crypto_aes_xts_decrypt(struct skcipher_request *req)
 		/* Fast path */
 		aes_xts_decrypt(sg_virt(req->dst), sg_virt(req->src),
 				req->cryptlen, req->iv, key, /* cont= */ false);
+		sg_flush_dcache(req->dst, 0, req->cryptlen);
 		return 0;
 	}
 	return crypto_aes_xts_crypt_nonlinear(req, /* enc= */ false);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__aligned`
- 外部函数：`__alignof__`
- 外部函数：`aes_cmac`
- 外部函数：`aes_cmac_final`
- 外部函数：`aes_cmac_init`
- 外部函数：`aes_cmac_preparekey`
- 外部函数：`aes_cmac_update`
- 外部函数：`cmac`
- 外部函数：`crypt_func`
- 外部函数：`crypto_aes_cmac_setkey`
- 外部函数：`crypto_skcipher_ctx`
- 外部函数：`crypto_skcipher_reqtfm`
- 外部函数：`memcpy_from_scatterwalk`
- 外部函数：`memcpy_to_scatterwalk`
- 外部函数：`memzero_explicit`
- 外部函数：`min`
- 外部函数：`offset_in_page`
- 外部函数：`round_down`
- 外部函数：`scatterwalk_advance`
- 外部函数：`scatterwalk_clamp`
- 外部函数：`scatterwalk_done_dst`
- 外部函数：`scatterwalk_map`
- 外部函数：`scatterwalk_start_at_pos`
- 外部函数：`scatterwalk_unmap`
- 外部函数：`sg_page`
- 外部函数：`shash_desc_ctx`
- 大写宏：`AES_BLOCK_SIZE`
- 大写宏：`CONFIG_CRYPTO_CMAC`
- 大写宏：`CONFIG_HIGHMEM`
- 大写宏：`IS_ENABLED`
- 大写宏：`PAGE_SIZE`
- 大写宏：`THIS_MODULE`
- 外部类型：`Call`
- 外部类型：`aes_cmac_ctx`
- 外部类型：`aes_cmac_key`
- 外部类型：`aes_key`
- 外部类型：`crypto_shash`
- 外部类型：`scatter_walk`
- 外部类型：`shash_desc`
- 外部类型：`skcipher_request`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5fba7d0783` → 本草稿移入 `cases/defect/auto-linux-5fba7d0783/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
