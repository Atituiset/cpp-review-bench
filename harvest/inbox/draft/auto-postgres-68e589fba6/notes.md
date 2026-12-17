# auto-postgres-68e589fba6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#7818c625755c71650a701fab3cd5c9334cedf5f5](https://github.com/postgres/postgres/commit/7818c625755c71650a701fab3cd5c9334cedf5f5) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 7 |
| 编译错误数（gcc syntax-only） | 22（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7818c625755c71650a701fab3cd5c9334cedf5f5 (https://github.com/postgres/postgres/commit/7818c625755c71650a701fab3cd5c9334cedf5f5)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 200；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7818c625755c71650a701fab3cd5c9334cedf5f5 Set the digest of an OpenSSL HMAC context only once :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -67,6 +67,7 @@ struct pg_hmac_ctx
 #if OPENSSL_VERSION_NUMBER >= 0x30000000L
 	EVP_MAC    *mac;
 	EVP_MAC_CTX *hmacctx;
+	bool		digest_set;		/* has hmacctx been given its digest? */
 #else
 	HMAC_CTX   *hmacctx;
 #endif
@@ -197,7 +198,6 @@ pg_hmac_init(pg_hmac_ctx *ctx, const uint8 *key, size_t len)
 	int			status = 0;
 #if OPENSSL_VERSION_NUMBER >= 0x30000000L
 	const char *digest = NULL;
-	OSSL_PARAM	params[2];
 #endif
 
 	if (ctx == NULL)
@@ -226,11 +226,23 @@ pg_hmac_init(pg_hmac_ctx *ctx, const uint8 *key, size_t len)
 			break;
 	}
 
-	params[0] = OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_DIGEST,
-												 unconstify(char *, digest), 0);
-	params[1] = OSSL_PARAM_construct_end();
+	/*
+	 * Note that giving a digest to EVP_MAC_init() makes OpenSSL look the
+	 * algorithm up, conflicting across threads.  The digest of a context
+	 * never changes, so pass it only the first time.
+	 */
+	if (!ctx->digest_set)
+	{
+		OSSL_PARAM	params[2];
+
+		params[0] = OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_DIGEST,
+													 unconstify(char *, digest), 0);
+		params[1] = OSSL_PARAM_construct_end();
 
-	status = EVP_MAC_init(ctx->hmacctx, key, len, params);
+		status = EVP_MAC_init(ctx->hmacctx, key, len, params);
+	}
+	else
+		status = EVP_MAC_init(ctx->hmacctx, key, len, NULL);
 #else
 	switch (ctx->type)
 	{
@@ -263,6 +275,10 @@ pg_hmac_init(pg_hmac_ctx *ctx, const uint8 *key, size_t len)
 		return -1;
 	}
 
+#if OPENSSL_VERSION_NUMBER >= 0x30000000L
+	ctx->digest_set = true;
+#endif
+
 	return 0;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`unconstify`
- 大写宏：`EVP_MAC`
- 大写宏：`EVP_MAC_CTX`
- 大写宏：`HMAC_CTX`
- 大写宏：`NULL`
- 大写宏：`OPENSSL_VERSION_NUMBER`
- 大写宏：`OSSL_MAC_PARAM_DIGEST`
- 大写宏：`OSSL_PARAM`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-68e589fba6` → 本草稿移入 `cases/defect/auto-postgres-68e589fba6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
