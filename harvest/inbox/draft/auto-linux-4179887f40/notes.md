# auto-linux-4179887f40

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
| 外部依赖数（dep_count） | 25 |
| 编译错误数（gcc syntax-only） | 55（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e182ec0160947099e3c446eddca3776cc6583c79 (https://github.com/torvalds/linux/commit/e182ec0160947099e3c446eddca3776cc6583c79)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 35；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e182ec0160947099e3c446eddca3776cc6583c79 Merge tag 'apparmor-pr-2026-12-28' of git://git.kernel.org/pub/scm/linux/kernel/git/jj/linux-apparmor :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -32,7 +32,8 @@ static inline struct sock *aa_unix_sk(struct unix_sock *u)
 }
 
 static int unix_fs_perm(const char *op, u32 mask, const struct cred *subj_cred,
-			struct aa_label *label, const struct path *path)
+			struct aa_label *label, const struct path *path,
+			bool in_atomic)
 {
 	AA_BUG(!label);
 	AA_BUG(!path);
@@ -54,7 +55,7 @@ static int unix_fs_perm(const char *op, u32 mask, const struct cred *subj_cred,
 		};
 
 		return aa_path_perm(op, subj_cred, label, path,
-				    PATH_SOCK_COND, mask, &cond);
+				    PATH_SOCK_COND, mask, &cond, in_atomic);
 	} /* else implicitly delegated */
 
 	return 0;
@@ -240,7 +241,7 @@ static int profile_sk_perm(struct aa_profile *profile,
 		if (is_unix_fs(sk))
 			return unix_fs_perm(ad->op, request, ad->subj_cred,
 					    &profile->label,
-					    &unix_sk(sk)->path);
+					    &unix_sk(sk)->path, false);
 
 		state = match_to_sk(rules->policy, state, request, unix_sk(sk),
 				    &p, &ad->info);
@@ -302,7 +303,7 @@ static int profile_listen_perm(struct aa_profile *profile, struct sock *sk,
 		if (is_unix_fs(sk))
 			return unix_fs_perm(ad->op, AA_MAY_LISTEN,
 					    ad->subj_cred, &profile->label,
-					    &unix_sk(sk)->path);
+					    &unix_sk(sk)->path, false);
 
 		state = match_to_cmd(rules->policy, state, AA_MAY_LISTEN,
 				     unix_sk(sk), CMD_LISTEN, &p, &ad->info);
@@ -337,7 +338,7 @@ static int profile_accept_perm(struct aa_profile *profile,
 		if (is_unix_fs(sk))
 			return unix_fs_perm(ad->op, AA_MAY_ACCEPT,
 					    ad->subj_cred, &profile->label,
-					    &unix_sk(sk)->path);
+					    &unix_sk(sk)->path, false);
 
 		state = match_to_sk(rules->policy, state, AA_MAY_ACCEPT,
 				    unix_sk(sk), &p, &ad->info);
@@ -368,7 +369,7 @@ static int profile_opt_perm(struct aa_profile *profile, u32 request,
 		if (is_unix_fs(sk))
 			return unix_fs_perm(ad->op, request,
 					    ad->subj_cred, &profile->label,
-					    &unix_sk(sk)->path);
+					    &unix_sk(sk)->path, false);
 
 		state = match_to_cmd(rules->policy, state, request, unix_sk(sk),
 				     CMD_OPT, &p, &ad->info);
@@ -409,10 +410,10 @@ static int profile_peer_perm(struct aa_profile *profile, u32 request,
 
 		if (peer_path)
 			return unix_fs_perm(ad->op, request, ad->subj_cred,
-					    &profile->label, peer_path);
+					    &profile->label, peer_path, true);
 		else if (path)
 			return unix_fs_perm(ad->op, request, ad->subj_cred,
-					    &profile->label, path);
+					    &profile->label, path, true);
 		state = match_to_peer(rules->policy, state, request,
 				      unix_sk(sk),
 				      peer_addr, peer_addrlen, &p, &ad->info);
@@ -775,7 +776,7 @@ int aa_unix_file_perm(const struct cred *subj_cred, struct aa_label *label,
 
 			last_error(error,
 				   unix_fs_perm(op, request, subj_cred, label,
-						&peer_path));
+						&peer_path, false));
 			if (peer_path.dentry)
 				path_put(&peer_path);
 		} else {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`aa_dfa_match_len`
- 外部函数：`aa_dfa_null_transition`
- 外部函数：`aa_match_to_prot`
- 外部函数：`aa_path_perm`
- 外部函数：`is_unix_fs`
- 外部函数：`last_error`
- 外部函数：`path_put`
- 外部函数：`smp_load_acquire`
- 外部函数：`unix_addr_len`
- 外部函数：`unix_sk`
- 大写宏：`AA_BUG`
- 大写宏：`AA_MAY_ACCEPT`
- 大写宏：`AA_MAY_LISTEN`
- 大写宏：`NULL`
- 大写宏：`PATH_SOCK_COND`
- 大写宏：`PF_UNIX`
- 外部类型：`aa_dfa`
- 外部类型：`aa_label`
- 外部类型：`aa_perms`
- 外部类型：`aa_policydb`
- 外部类型：`aa_state_t`
- 外部类型：`cred`
- 外部类型：`path`
- 外部类型：`sockaddr_un`
- 外部类型：`unix_address`
- 外部类型：`unix_sock`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-4179887f40` → 本草稿移入 `cases/defect/auto-linux-4179887f40/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
