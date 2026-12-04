// AUTO-DRAFT from torvalds/linux PR #9d71a9bfd9cb92614d171af1b95b83db6a5d1d25
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
#define R8169_RX_BUF_SIZE	(SZ_16K - 1)
#define NUM_TX_DESC	256	/* Number of Tx descriptor registers */
#define NUM_RX_DESC	256	/* Number of Rx descriptor registers */
/* …（同文件无关代码省略）… */
#define RTL_RSS_KEY_SIZE	40
/* …（同文件无关代码省略）… */
#define RTL_MAX_INDIRECTION_TABLE_ENTRIES 128
#define RXS_RSS_UDP		BIT(27)
#define RXS_RSS_IPV4		BIT(28)
#define RXS_RSS_IPV6		BIT(29)
#define RXS_RSS_TCP		BIT(30)
#define RXS_RSS_L3_TYPE_MASK	(RXS_RSS_IPV4 | RXS_RSS_IPV6)
#define RXS_RSS_L4_TYPE_MASK	(RXS_RSS_TCP | RXS_RSS_UDP)
/* …（同文件无关代码省略）… */
#define RTL_W16(tp, reg, val16)	writew((val16), tp->mmio_addr + (reg))
#define RTL_W32(tp, reg, val32)	writel((val32), tp->mmio_addr + (reg))
/* …（同文件无关代码省略）… */
#define	RX_RES_RSS			BIT(22)
/* …（同文件无关代码省略）… */
#define RxProtoUDP	(PID1)
#define RxProtoTCP	(PID0)
#define RxProtoIP	(PID1 | PID0)
#define RxProtoMask	RxProtoIP
/* …（同文件无关代码省略）… */
#define	RX_UDPT_DESC_RSS	BIT(19)
#define	RX_TCPT_DESC_RSS	BIT(18)
#define	RX_UDPF_DESC_RSS	BIT(16) /* UDP/IP checksum failed */
#define	RX_TCPF_DESC_RSS	BIT(15) /* TCP/IP checksum failed */
/* …（同文件无关代码省略）… */
#define RxCSFailMask	(IPFail | UDPFail | TCPFail)
/* …（同文件无关代码省略）… */
struct TxDesc {
	__le32 opts1;
	__le32 opts2;
	__le64 addr;
};
/* …（同文件无关代码省略）… */
struct RxDesc {
	union {
		/* RX_DESC_TYPE_DEFAULT */
		struct {
			__le32 opts1;
			__le32 opts2;
			__le64 addr;
		};

		/* RX_DESC_TYPE_RSS */
		struct {
			union {
				__le64 rss_addr;
				struct {
					__le32 rss_info;
					__le32 rss_result;
				} rss_dword;
			};
			__le32 rss_opts2;
			__le32 rss_opts1;
		};
	};
};
/* …（同文件无关代码省略）… */
struct ring_info {
	struct sk_buff	*skb;
	u32		len;
};
/* …（同文件无关代码省略）… */
struct rtl8169_counters {
	__le64	tx_packets;
	__le64	rx_packets;
	__le64	tx_errors;
	__le32	rx_errors;
	__le16	rx_missed;
	__le16	align_errors;
	__le32	tx_one_collision;
	__le32	tx_multi_collision;
	__le64	rx_unicast;
	__le64	rx_broadcast;
	__le32	rx_multicast;
	__le16	tx_aborted;
	__le16	tx_underrun;
	/* new since RTL8125 */
	__le64 tx_octets;
	__le64 rx_octets;
	__le64 rx_multicast64;
	__le64 tx_unicast64;
	__le64 tx_broadcast64;
	__le64 tx_multicast64;
	__le32 tx_pause_on;
	__le32 tx_pause_off;
	__le32 tx_pause_all;
	__le32 tx_deferred;
	__le32 tx_late_collision;
	__le32 tx_all_collision;
	__le32 tx_aborted32;
	__le32 align_errors32;
	__le32 rx_frame_too_long;
	__le32 rx_runt;
	__le32 rx_pause_on;
	__le32 rx_pause_off;
	__le32 rx_pause_all;
	__le32 rx_unknown_opcode;
	__le32 rx_mac_error;
	__le32 tx_underrun32;
	__le32 rx_mac_missed;
	__le32 rx_tcam_dropped;
	__le32 tdu;
	__le32 rdu;
};
/* …（同文件无关代码省略）… */
struct rtl8169_tc_offsets {
	bool	inited;
	__le64	tx_errors;
	__le32	tx_multi_collision;
	__le16	tx_aborted;
	__le16	rx_missed;
};
/* …（同文件无关代码省略）… */
enum rtl_dash_type {
	RTL_DASH_NONE,
	RTL_DASH_DP,
	RTL_DASH_EP,
	RTL_DASH_25_BP,
};
/* …（同文件无关代码省略）… */
enum rx_desc_type {
	RX_DESC_TYPE_DEFAULT,
	RX_DESC_TYPE_RSS,
};
/* …（同文件无关代码省略）… */
struct rtl8169_rx_ring {
	u32 cur_rx;
	struct RxDesc *rx_desc_array;
	dma_addr_t rx_buf_dma_addr[NUM_RX_DESC];
	dma_addr_t rx_phy_addr;
	struct page *rx_databuff[NUM_RX_DESC];

	struct {
		u64 rx_errors;
		u64 rx_dropped;
		u64 rx_length_errors;
		u64 rx_crc_errors;
		u64 multicast;
		struct u64_stats_sync syncp;
	} stats;
};
/* …（同文件无关代码省略）… */
enum rtl_sfp_mode {
	RTL_SFP_NONE,
	RTL_SFP_8168_AF,
	RTL_SFP_8127_ATF,
};
/* …（同文件无关代码省略）… */
struct rtl8169_rss_data {
	u8 rss_key[RTL_RSS_KEY_SIZE];
	u8 rss_indir_tbl[RTL_MAX_INDIRECTION_TABLE_ENTRIES];
	unsigned int hw_supp_indir_tbl_entries;
};
/* …（同文件无关代码省略）… */
struct rtl8169_private {
	void __iomem *mmio_addr;	/* memory map physical address */
	struct pci_dev *pci_dev;
	struct net_device *dev;
	struct phy_device *phydev;
	enum mac_version mac_version;
	enum rtl_dash_type dash_type;
	enum rtl_sfp_mode sfp_mode;
	u32 cur_tx; /* Index into the Tx descriptor buffer of next Rx pkt. */
	u32 dirty_tx;
	struct TxDesc *TxDescArray;	/* 256-aligned Tx descriptor ring */
	dma_addr_t TxPhyAddr;
	struct ring_info tx_skb[NUM_TX_DESC];	/* Tx data buffers */
	struct napi_struct *rtl8169_napi;
	struct rtl8169_rx_ring *rx_ring;
	unsigned int num_rx_rings;
	u16 cp_cmd;
	u16 tx_lpi_timer;
	u32 irq_mask;
	unsigned int hw_supp_num_rx_queues;
	struct rtl8169_rss_data *rss_data;
	unsigned int irq_nvecs;
	enum rx_desc_type init_rx_desc_type;
	struct clk *clk;
	int speed;

	struct {
		DECLARE_BITMAP(flags, RTL_FLAG_MAX);
		struct work_struct work;
	} wk;

	raw_spinlock_t mac_ocp_lock;
	struct mutex led_lock;	/* serialize LED ctrl RMW access */

	unsigned supports_gmii:1;
	unsigned aspm_manageable:1;
	unsigned dash_enabled:1;
	dma_addr_t counters_phys_addr;
	struct rtl8169_counters *counters;
	struct rtl8169_tc_offsets tc_offset;
	u32 saved_wolopts;

	const char *fw_name;
	struct rtl_fw *rtl_fw;

	struct r8169_led_classdev *leds;

	u32 ocp_base;
	struct phylink *phylink;
	struct phylink_config phylink_config;
	struct phylink_pcs pcs;
};
/* …（同文件无关代码省略）… */
static inline struct device *tp_to_dev(struct rtl8169_private *tp)
{
	return &tp->pci_dev->dev;
}
/* …（同文件无关代码省略）… */
static bool rtl_is_8125(struct rtl8169_private *tp)
{
	return tp->mac_version >= RTL_GIGA_MAC_VER_61;
}
/* …（同文件无关代码省略）… */
static void rtl_irq_enable(struct rtl8169_private *tp)
{
	if (rtl_is_8125(tp)) {
		if (tp->irq_nvecs > 1)
			RTL_W32(tp, IMR_SET_VEC_MAP_REG, tp->irq_mask);
		else
			RTL_W32(tp, IntrMask_8125, tp->irq_mask);
	} else {
		RTL_W16(tp, IntrMask, tp->irq_mask);
	}
}
/* …（同文件无关代码省略）… */
static void rtl8169_rx_vlan_tag(struct rtl8169_private *tp,
				struct RxDesc *desc,
				struct sk_buff *skb)
{
	u32 opts2;

	switch (tp->init_rx_desc_type) {
	case RX_DESC_TYPE_RSS:
		opts2 = le32_to_cpu(desc->rss_opts2);
		break;
	default:
		opts2 = le32_to_cpu(desc->opts2);
		break;
	}

	if (opts2 & RxVlanTag)
		__vlan_hwaccel_put_tag(skb, htons(ETH_P_8021Q), swab16(opts2 & 0xffff));
}
/* …（同文件无关代码省略）… */
static void rtl8169_mark_to_asic(struct rtl8169_private *tp, struct RxDesc *desc)
{
	u32 eor;

	switch (tp->init_rx_desc_type) {
	case RX_DESC_TYPE_RSS:
		eor = le32_to_cpu(desc->rss_opts1) & RingEnd;
		desc->rss_opts2 = cpu_to_le32(0);
		/* Force memory writes to complete before releasing descriptor */
		dma_wmb();
		WRITE_ONCE(desc->rss_opts1, cpu_to_le32(DescOwn | eor | R8169_RX_BUF_SIZE));
		break;
	default:
		eor = le32_to_cpu(desc->opts1) & RingEnd;
		desc->opts2 = cpu_to_le32(0);
		/* Force memory writes to complete before releasing descriptor */
		dma_wmb();
		WRITE_ONCE(desc->opts1, cpu_to_le32(DescOwn | eor | R8169_RX_BUF_SIZE));
		break;
	}
}
/* …（同文件无关代码省略）… */
static inline int rtl8169_fragmented_frame(u32 status)
{
	return (status & (FirstFrag | LastFrag)) != (FirstFrag | LastFrag);
}
/* …（同文件无关代码省略）… */
static void rtl8169_rx_hash(struct rtl8169_private *tp,
			    struct RxDesc *desc,
			    struct sk_buff *skb)
{
	u32 rss_header_info;
	u32 hash_val;

	if (!(tp->dev->features & NETIF_F_RXHASH))
		return;

	rss_header_info = le32_to_cpu(desc->rss_dword.rss_info);

	if (!(rss_header_info & RXS_RSS_L3_TYPE_MASK))
		return;

	hash_val = le32_to_cpu(desc->rss_dword.rss_result);

	skb_set_hash(skb, hash_val,
		     (RXS_RSS_L4_TYPE_MASK & rss_header_info) ?
		     PKT_HASH_TYPE_L4 : PKT_HASH_TYPE_L3);
}
/* …（同文件无关代码省略）… */
static void rtl8169_rx_csum(struct rtl8169_private *tp,
			    struct sk_buff *skb,
			    u32 opts1)
{
	bool csum_ok = false;

	switch (tp->init_rx_desc_type) {
	case RX_DESC_TYPE_RSS:
		if (((opts1 & RX_TCPT_DESC_RSS) && !(opts1 & RX_TCPF_DESC_RSS)) ||
		    ((opts1 & RX_UDPT_DESC_RSS) && !(opts1 & RX_UDPF_DESC_RSS)))
			csum_ok = true;
		break;
	default: {
		u32 status = opts1 & (RxProtoMask | RxCSFailMask);

		if (status == RxProtoTCP || status == RxProtoUDP)
			csum_ok = true;
		break;
	}
	}

	if (csum_ok)
		skb->ip_summed = CHECKSUM_UNNECESSARY;
	else
		skb_checksum_none_assert(skb);
}
/* …（同文件无关代码省略）… */
static __le32 rtl8169_rx_desc_opts1(struct rtl8169_private *tp, struct RxDesc *desc)
{
	switch (tp->init_rx_desc_type) {
	case RX_DESC_TYPE_RSS:
		return READ_ONCE(desc->rss_opts1);
	default:
		return READ_ONCE(desc->opts1);
	}
}
/* …（同文件无关代码省略）… */
static bool rtl8169_check_rx_desc_error(struct rtl8169_rx_ring *ring,
					struct rtl8169_private *tp,
					u32 status)
{
	switch (tp->init_rx_desc_type) {
	case RX_DESC_TYPE_RSS:
		if (unlikely(status & RX_RES_RSS)) {
			u64_stats_update_begin(&ring->stats.syncp);

			/* Note: The RTL8127 RSS descriptor layout does not have
			 * an RxRWT (Receive Watchdog Timer / over-length) bit.
			 */
			if (status & RXRUNT_RSS)
				ring->stats.rx_length_errors++;
			if (status & RXCRC_RSS)
				ring->stats.rx_crc_errors++;
			u64_stats_update_end(&ring->stats.syncp);
			return true;
		}
		break;
	default:
		if (unlikely(status & RxRES)) {
			u64_stats_update_begin(&ring->stats.syncp);
			if (status & (RxRWT | RxRUNT))
				ring->stats.rx_length_errors++;
			if (status & RxCRC)
				ring->stats.rx_crc_errors++;
			u64_stats_update_end(&ring->stats.syncp);
			return true;
		}
	}
	return false;
}
/* …（同文件无关代码省略）… */
static int rtl_rx(struct net_device *dev, struct rtl8169_private *tp,
		  struct rtl8169_rx_ring *ring, int budget,
		  struct napi_struct *napi)
{
	struct device *d = tp_to_dev(tp);
	int count;

	for (count = 0; count < budget; count++, ring->cur_rx++) {
		unsigned int pkt_size, entry = ring->cur_rx % NUM_RX_DESC;
		struct RxDesc *desc = ring->rx_desc_array + entry;
		struct sk_buff *skb;
		const void *rx_buf;
		dma_addr_t addr;
		u32 status;

		status = le32_to_cpu(rtl8169_rx_desc_opts1(tp, desc));
		if (status & DescOwn)
			break;

		/* This barrier is needed to keep us from reading
		 * any other fields out of the Rx descriptor until
		 * we know the status of DescOwn
		 */
		dma_rmb();

		if (rtl8169_check_rx_desc_error(ring, tp, status)) {
			if (net_ratelimit())
				netdev_warn(dev, "Rx ERROR. status = %08x\n",
					    status);
			u64_stats_update_begin(&ring->stats.syncp);
			ring->stats.rx_errors++;
			u64_stats_update_end(&ring->stats.syncp);

			if (!(dev->features & NETIF_F_RXALL))
				goto release_descriptor;

			if (tp->init_rx_desc_type == RX_DESC_TYPE_DEFAULT) {
				if (status & RxRWT || !(status & (RxRUNT | RxCRC)))
					goto release_descriptor;
			} else {
				if (!(status & (RXRUNT_RSS | RXCRC_RSS)))
					goto release_descriptor;
			}
		}

		pkt_size = status & GENMASK(13, 0);

		if (unlikely(pkt_size < ETH_HLEN + ETH_FCS_LEN))
			goto release_descriptor;

		if (likely(!(dev->features & NETIF_F_RXFCS)))
			pkt_size -= ETH_FCS_LEN;

		/* The driver does not support incoming fragmented frames.
		 * They are seen as a symptom of over-mtu sized frames.
		 */
		if (unlikely(rtl8169_fragmented_frame(status))) {
			u64_stats_update_begin(&ring->stats.syncp);
			ring->stats.rx_dropped++;
			ring->stats.rx_length_errors++;
			u64_stats_update_end(&ring->stats.syncp);
			goto release_descriptor;
		}

		skb = napi_alloc_skb(napi, pkt_size);
		if (unlikely(!skb)) {
			u64_stats_update_begin(&ring->stats.syncp);
			ring->stats.rx_dropped++;
			u64_stats_update_end(&ring->stats.syncp);
			goto release_descriptor;
		}

		addr = ring->rx_buf_dma_addr[entry];
		rx_buf = page_address(ring->rx_databuff[entry]);

		dma_sync_single_for_cpu(d, addr, pkt_size, DMA_FROM_DEVICE);
		prefetch(rx_buf);
		skb_copy_to_linear_data(skb, rx_buf, pkt_size);
		skb->tail += pkt_size;
		skb->len = pkt_size;
		dma_sync_single_for_device(d, addr, pkt_size, DMA_FROM_DEVICE);

		if (tp->num_rx_rings > 1) {
			rtl8169_rx_hash(tp, desc, skb);
			skb_record_rx_queue(skb, ring - tp->rx_ring);
		}
		rtl8169_rx_csum(tp, skb, status);
		skb->protocol = eth_type_trans(skb, dev);

		rtl8169_rx_vlan_tag(tp, desc, skb);

		if (skb->pkt_type == PACKET_MULTICAST) {
			u64_stats_update_begin(&ring->stats.syncp);
			ring->stats.multicast++;
			u64_stats_update_end(&ring->stats.syncp);
		}

		napi_gro_receive(napi, skb);

		dev_sw_netstats_rx_add(dev, pkt_size);
release_descriptor:
		if (tp->init_rx_desc_type == RX_DESC_TYPE_RSS)
			desc->rss_addr = cpu_to_le64(ring->rx_buf_dma_addr[entry]);
		rtl8169_mark_to_asic(tp, desc);
	}

	return count;
}
/* …（同文件无关代码省略）… */
	/* rtl8169_poll() is used only when there is a single RX ring. */
	work_done = rtl_rx(dev, tp, &tp->rx_ring[0], budget, napi);

	if (work_done < budget && napi_complete_done(napi, work_done))
		rtl_irq_enable(tp);

	return work_done;
}
