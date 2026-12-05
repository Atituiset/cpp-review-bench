# auto-postgres-fcec76fd4d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9cd6fe0d0ab671626734cfd469c78578e3dfdf00](https://github.com/postgres/postgres/commit/9cd6fe0d0ab671626734cfd469c78578e3dfdf00) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 62 |
| 编译错误数（gcc syntax-only） | 34（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9cd6fe0d0ab671626734cfd469c78578e3dfdf00 (https://github.com/postgres/postgres/commit/9cd6fe0d0ab671626734cfd469c78578e3dfdf00)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 97；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9cd6fe0d0ab671626734cfd469c78578e3dfdf00 Improve the description of the ssl_groups GUC :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -94,7 +94,7 @@ static int	alpn_cb(SSL *ssl,
 					unsigned int inlen,
 					void *userdata);
 static bool initialize_dh(SSL_CTX *context, bool isServerStart);
-static bool initialize_ecdh(SSL_CTX *context, bool isServerStart);
+static bool initialize_groups(SSL_CTX *context, bool isServerStart);
 static const char *SSLerrmessageExt(unsigned long ecode, const char *replacement);
 static const char *SSLerrmessage(unsigned long ecode);
 static bool init_host_context(HostsLine *host, bool isServerStart, bool *hasWarned)
@@ -535,10 +535,10 @@ be_tls_init(bool isServerStart)
 	SSL_CTX_set_options(context, SSL_OP_NO_CLIENT_RENEGOTIATION);
 #endif
 
-	/* set up ephemeral DH and ECDH keys */
+	/* set up key exchange */
 	if (!initialize_dh(context, isServerStart))
 		goto error;
-	if (!initialize_ecdh(context, isServerStart))
+	if (!initialize_groups(context, isServerStart))
 		goto error;
 
 	/* set up the allowed cipher list for TLSv1.2 and below */
@@ -2153,12 +2153,12 @@ initialize_dh(SSL_CTX *context, bool isServerStart)
 }
 
 /*
- * Set ECDH parameters for generating ephemeral Elliptic Curve DH
- * keys.  This is much simpler than the DH parameters, as we just
- * need to provide the name of the curve to OpenSSL.
+ * Set the group(s) to use for TLS key exchange.  This is much simpler
+ * than the static DH parameters, as we just need to provide the
+ * colon-separated list of group names to OpenSSL.
  */
 static bool
-initialize_ecdh(SSL_CTX *context, bool isServerStart)
+initialize_groups(SSL_CTX *context, bool isServerStart)
 {
 	if (SSL_CTX_set1_groups_list(context, SSLECDHCurve) != 1)
 	{
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`check_ssl_key_file_permissions`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errhint`
- 外部函数：`errmsg`
- 外部函数：`hook`
- 外部函数：`initialize_dh`
- 外部函数：`initialize_ecdh`
- 大写宏：`CRL`
- 大写宏：`ECDH`
- 大写宏：`ERRCODE_CONFIG_FILE_ERROR`
- 大写宏：`FATAL`
- 大写宏：`GUC`
- 大写宏：`LOG`
- 大写宏：`NULL`
- 大写宏：`SNI`
- 大写宏：`SSL`
- 大写宏：`SSL_CTX`
- 大写宏：`SSL_FILETYPE_PEM`
- 大写宏：`SSL_OP_NO_CLIENT_RENEGOTIATION`
- 大写宏：`STACK_OF`
- 大写宏：`TLS`
- 大写宏：`WARNING`
- 大写宏：`X509_NAME`
- 大写宏：`X509_STORE`
- 外部类型：`Also`
- 外部类型：`Call`
- 外部类型：`Certificate`
- 外部类型：`CertificateRequests`
- 外部类型：`HostsFileName`
- 外部类型：`HostsLine`
- 外部类型：`If`
- 外部类型：`Load`
- 外部类型：`OpenSSL`
- 外部类型：`Revocation`
- 外部类型：`Set`
- 外部类型：`TLSv1`
- 外部类型：`Tell`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-fcec76fd4d` → 本草稿移入 `cases/defect/auto-postgres-fcec76fd4d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
