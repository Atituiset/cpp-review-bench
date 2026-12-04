# auto-linux-3bade4ce55

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#9d71a9bfd9cb92614d171af1b95b83db6a5d1d25](https://github.com/torvalds/linux/commit/9d71a9bfd9cb92614d171af1b95b83db6a5d1d25) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 125 |
| 编译错误数（gcc syntax-only） | 168（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9d71a9bfd9cb92614d171af1b95b83db6a5d1d25 (https://github.com/torvalds/linux/commit/9d71a9bfd9cb92614d171af1b95b83db6a5d1d25)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 5673；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9d71a9bfd9cb92614d171af1b95b83db6a5d1d25 r8169: clear RxOverflow before unmasking interrupts :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5670,8 +5670,17 @@ static int rtl8169_poll(struct napi_struct *napi, int budget)
 	/* rtl8169_poll() is used only when there is a single RX ring. */
 	work_done = rtl_rx(dev, tp, &tp->rx_ring[0], budget, napi);
 
-	if (work_done < budget && napi_complete_done(napi, work_done))
-		rtl_irq_enable(tp);
+	if (work_done < budget) {
+		/* At least the RTL8125B stops receiving after running out of
+		 * RX descriptors until RxOverflow is cleared. All descriptors
+		 * are back with the chip now, so clear it, also when busy
+		 * polling keeps NAPI from completing.
+		 */
+		rtl_ack_events(tp, RxOverflow);
+
+		if (napi_complete_done(napi, work_done))
+			rtl_irq_enable(tp);
+	}
 
 	return work_done;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__vlan_hwaccel_put_tag`
- 外部函数：`cpu_to_le32`
- 外部函数：`cpu_to_le64`
- 外部函数：`dev_sw_netstats_rx_add`
- 外部函数：`dma_rmb`
- 外部函数：`dma_sync_single_for_cpu`
- 外部函数：`dma_sync_single_for_device`
- 外部函数：`dma_wmb`
- 外部函数：`eth_type_trans`
- 外部函数：`htons`
- 外部函数：`le32_to_cpu`
- 外部函数：`likely`
- 外部函数：`napi_alloc_skb`
- 外部函数：`napi_complete_done`
- 外部函数：`napi_gro_receive`
- 外部函数：`net_ratelimit`
- 外部函数：`netdev_warn`
- 外部函数：`page_address`
- 外部函数：`prefetch`
- 外部函数：`rtl8169_poll`
- 外部函数：`skb_checksum_none_assert`
- 外部函数：`skb_copy_to_linear_data`
- 外部函数：`skb_record_rx_queue`
- 外部函数：`skb_set_hash`
- 外部函数：`swab16`
- 外部函数：`u64_stats_update_begin`
- 外部函数：`u64_stats_update_end`
- 外部函数：`unlikely`
- 外部函数：`writel`
- 外部函数：`writew`
- 大写宏：`BIT`
- 大写宏：`CHECKSUM_UNNECESSARY`
- 大写宏：`DECLARE_BITMAP`
- 大写宏：`DMA_FROM_DEVICE`
- 大写宏：`ERROR`
- 大写宏：`ETH_FCS_LEN`
- 大写宏：`ETH_HLEN`
- 大写宏：`ETH_P_8021Q`
- 大写宏：`GENMASK`
- 大写宏：`IMR_SET_VEC_MAP_REG`
- 大写宏：`LED`
- 大写宏：`NETIF_F_RXALL`
- 大写宏：`NETIF_F_RXFCS`
- 大写宏：`NETIF_F_RXHASH`
- 大写宏：`PACKET_MULTICAST`
- 大写宏：`PID0`
- 大写宏：`PID1`
- 大写宏：`PKT_HASH_TYPE_L3`
- 大写宏：`PKT_HASH_TYPE_L4`
- 大写宏：`READ_ONCE`
- 大写宏：`RMW`
- 大写宏：`RSS`
- 大写宏：`RTL8125`
- 大写宏：`RTL8127`
- 大写宏：`RTL_DASH_25_BP`
- 大写宏：`RTL_DASH_DP`
- 大写宏：`RTL_DASH_EP`
- 大写宏：`RTL_DASH_NONE`
- 大写宏：`RTL_FLAG_MAX`
- 大写宏：`RTL_GIGA_MAC_VER_61`
- 大写宏：`RTL_SFP_8127_ATF`
- 大写宏：`RTL_SFP_8168_AF`
- 大写宏：`RTL_SFP_NONE`
- 大写宏：`RXCRC_RSS`
- 大写宏：`RXRUNT_RSS`
- 大写宏：`RX_DESC_TYPE_DEFAULT`
- 大写宏：`RX_DESC_TYPE_RSS`
- 大写宏：`SZ_16K`
- 大写宏：`TCP`
- 大写宏：`UDP`
- 大写宏：`WRITE_ONCE`
- 外部类型：`DescOwn`
- 外部类型：`FirstFrag`
- 外部类型：`Force`
- 外部类型：`IPFail`
- 外部类型：`Index`
- 外部类型：`IntrMask`
- 外部类型：`IntrMask_8125`
- 外部类型：`LastFrag`
- 外部类型：`Note`
- 外部类型：`Number`
- 外部类型：`Receive`
- 外部类型：`RingEnd`
- 外部类型：`Rx`
- 外部类型：`RxCRC`
- 外部类型：`RxCSFailMask`
- 外部类型：`RxDesc`
- 外部类型：`RxProtoIP`
- 外部类型：`RxProtoMask`
- 外部类型：`RxProtoTCP`
- 外部类型：`RxProtoUDP`
- 外部类型：`RxRES`
- 外部类型：`RxRUNT`
- 外部类型：`RxRWT`
- 外部类型：`RxVlanTag`
- 外部类型：`TCPFail`
- 外部类型：`The`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`Timer`
- 外部类型：`Tx`
- 外部类型：`TxDesc`
- 外部类型：`TxDescArray`
- 外部类型：`TxPhyAddr`
- 外部类型：`UDPFail`
- 外部类型：`Watchdog`
- 外部类型：`clk`
- 外部类型：`device`
- 外部类型：`dma_addr_t`
- 外部类型：`mac_version`
- 外部类型：`mutex`
- 外部类型：`napi_struct`
- 外部类型：`net_device`
- 外部类型：`page`
- 外部类型：`pci_dev`
- 外部类型：`phy_device`
- 外部类型：`phylink`
- 外部类型：`phylink_config`
- 外部类型：`phylink_pcs`
- 外部类型：`r8169_led_classdev`
- 外部类型：`raw_spinlock_t`
- 外部类型：`rtl_fw`
- 外部类型：`sk_buff`
- 外部类型：`u64_stats_sync`
- 外部类型：`work_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-3bade4ce55` → 本草稿移入 `cases/defect/auto-linux-3bade4ce55/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
