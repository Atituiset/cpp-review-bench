# auto-linux-68cf55292b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#90ae4042bd9f35a9098d14b1a12a43df9b326e2b](https://github.com/torvalds/linux/commit/90ae4042bd9f35a9098d14b1a12a43df9b326e2b) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #90ae4042bd9f35a9098d14b1a12a43df9b326e2b (https://github.com/torvalds/linux/commit/90ae4042bd9f35a9098d14b1a12a43df9b326e2b)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 12（原始 PR diff 行 205；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 90ae4042bd9f35a9098d14b1a12a43df9b326e2b rxrpc: Fix kvec overflow when padding a path-MTU probe ACK :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -156,6 +156,7 @@ void rxrpc_assess_MTU_size(struct rxrpc_local *local, struct rxrpc_peer *peer)
 	struct rtable *rt;
 	struct flowi fl;
 	struct flowi4 *fl4 = &fl.u.ip4;
+	unsigned int max_mtu;
 #ifdef CONFIG_AF_RXRPC_IPV6
 	struct flowi6 *fl6 = &fl.u.ip6;
 #endif
@@ -179,6 +180,7 @@ void rxrpc_assess_MTU_size(struct rxrpc_local *local, struct rxrpc_peer *peer)
 			return;
 		}
 		dst = &rt->dst;
+		max_mtu = IP_MAX_MTU;
 		break;
 
 #ifdef CONFIG_AF_RXRPC_IPV6
@@ -195,14 +197,16 @@ void rxrpc_assess_MTU_size(struct rxrpc_local *local, struct rxrpc_peer *peer)
 			_leave(" [route err %d]", dst->error);
 			return;
 		}
+		max_mtu = IP6_MAX_MTU;
 		break;
 #endif
 
 	default:
 		BUG();
 	}
 
-	peer->if_mtu = dst_mtu(dst);
+	/* A blackhole dst reports the device MTU with no IP_MAX_MTU clamp. */
+	peer->if_mtu = umin(dst_mtu(dst), max_mtu);
 	peer->hdrsize += dst->header_len + dst->trailer_len;
 	peer->tx_seg_max = dst->dev->gso_max_segs;
 	dst_release(dst);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_leave`
- 外部函数：`dst_mtu`
- 外部函数：`dst_release`
- 大写宏：`BUG`
- 大写宏：`CONFIG_AF_RXRPC_IPV6`
- 外部类型：`flowi`
- 外部类型：`flowi4`
- 外部类型：`flowi6`
- 外部类型：`rtable`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-68cf55292b` → 本草稿移入 `cases/defect/auto-linux-68cf55292b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
