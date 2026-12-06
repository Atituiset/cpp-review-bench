# auto-linux-92a5acbab8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#f675d60c148fd68d967d27270c79c75ad665d9c1](https://github.com/torvalds/linux/commit/f675d60c148fd68d967d27270c79c75ad665d9c1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 36 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f675d60c148fd68d967d27270c79c75ad665d9c1 (https://github.com/torvalds/linux/commit/f675d60c148fd68d967d27270c79c75ad665d9c1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 550；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f675d60c148fd68d967d27270c79c75ad665d9c1 Merge tag 'bpf-fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/bpf/bpf :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -547,13 +547,13 @@ void tcp_parse_options(const struct net *net, const struct sk_buff *skb,
  *	BPF SKB-less helpers
  */
 u16 tcp_v4_get_syncookie(struct sock *sk, struct iphdr *iph,
-			 struct tcphdr *th, u32 *cookie);
+			 struct tcphdr *th, u32 th_len, u32 *cookie);
 u16 tcp_v6_get_syncookie(struct sock *sk, struct ipv6hdr *iph,
-			 struct tcphdr *th, u32 *cookie);
-u16 tcp_parse_mss_option(const struct tcphdr *th, u16 user_mss);
+			 struct tcphdr *th, u32 th_len, u32 *cookie);
+u16 tcp_parse_mss_option(const struct tcphdr *th, u32 th_len, u16 user_mss);
 u16 tcp_get_syncookie_mss(struct request_sock_ops *rsk_ops,
 			  const struct tcp_request_sock_ops *af_ops,
-			  struct sock *sk, struct tcphdr *th);
+			  struct sock *sk, struct tcphdr *th, u32 th_len);
 /*
  *	TCP v4 functions exported for the inet6 API
  */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__u32`
- 外部函数：`int`
- 外部函数：`tcp_get_syncookie_mss`
- 外部函数：`tcp_parse_mss_option`
- 外部函数：`tcp_seq_and_ts_off`
- 外部函数：`tcp_v4_get_syncookie`
- 外部函数：`tcp_v6_get_syncookie`
- 外部函数：`void`
- 大写宏：`AF_INET`
- 大写宏：`AF_INET6`
- 大写宏：`API`
- 大写宏：`BPF`
- 大写宏：`CONFIG_SYN_COOKIES`
- 大写宏：`CONFIG_TCP_AO`
- 大写宏：`CONFIG_TCP_MD5SIG`
- 大写宏：`SKB`
- 大写宏：`TCP`
- 大写宏：`TCP_MD5SIG_MAXKEYLEN`
- 大写宏：`TCP_SYNACK_COOKIE`
- 大写宏：`TCP_SYNACK_FASTOPEN`
- 大写宏：`TCP_SYNACK_NORMAL`
- 大写宏：`TCP_SYNACK_RETRANS`
- 外部类型：`dst_entry`
- 外部类型：`flowi`
- 外部类型：`hlist_node`
- 外部类型：`iphdr`
- 外部类型：`ipv6hdr`
- 外部类型：`net`
- 外部类型：`rcu_head`
- 外部类型：`request_sock`
- 外部类型：`request_sock_ops`
- 外部类型：`sk_buff`
- 外部类型：`sock`
- 外部类型：`tcp_ao_key`
- 外部类型：`tcp_fastopen_cookie`
- 外部类型：`tcp_md5_addr`
- 外部类型：`tcp_seq_and_ts_off`
- 外部类型：`tcphdr`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-92a5acbab8` → 本草稿移入 `cases/defect/auto-linux-92a5acbab8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
