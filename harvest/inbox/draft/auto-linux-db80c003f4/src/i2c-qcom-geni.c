// AUTO-DRAFT from torvalds/linux PR #c967b865a59c17f94380695f066ed4d6fdc579ad
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>

#define RST_TIMEOUT		HZ
/* …（同文件无关代码省略）… */
struct geni_i2c_desc {
	bool no_dma_support;
	unsigned int tx_fifo_depth;
	int (*resources_init)(struct geni_se *se);
	int (*set_rate)(struct geni_se *se, unsigned long freq);
	int (*power_on)(struct geni_se *se);
	int (*power_off)(struct geni_se *se);
};
/* …（同文件无关代码省略）… */
struct geni_i2c_gpi_multi_desc_xfer {
	u32 msg_idx_cnt;
	u32 unmap_msg_cnt;
	u32 irq_cnt;
	void **dma_buf;
	dma_addr_t *dma_addr;
};
/* …（同文件无关代码省略）… */
struct geni_i2c_dev {
	struct geni_se se;
	u32 tx_wm;
	int irq;
	int err;
	struct i2c_adapter adap;
	struct completion done;
	struct completion abort_done;
	struct completion cancel_done;
	struct completion tx_reset_done;
	struct completion rx_reset_done;
	struct i2c_msg *cur;
	int cur_wr;
	int cur_rd;
	spinlock_t lock;
	u32 clk_freq_out;
	const struct geni_i2c_clk_fld *clk_fld;
	u32 clk_idx;
	void *dma_buf;
	size_t xfer_len;
	dma_addr_t dma_addr;
	struct dma_chan *tx_c;
	struct dma_chan *rx_c;
	bool no_dma;
	bool gpi_mode;
	bool is_tx_multi_desc_xfer;
	u32 num_msgs;
	struct geni_i2c_gpi_multi_desc_xfer i2c_multi_desc_config;
	const struct geni_i2c_desc *dev_data;
};
/* …（同文件无关代码省略）… */
struct geni_i2c_clk_fld {
	u32	clk_freq_out;
	u8	clk_div;
	u8	t_high_cnt;
	u8	t_low_cnt;
	u8	t_cycle_cnt;
};
/* …（同文件无关代码省略）… */
static void geni_i2c_rx_fsm_rst(struct geni_i2c_dev *gi2c)
{
	unsigned long time_left = RST_TIMEOUT;

	reinit_completion(&gi2c->rx_reset_done);
	writel_relaxed(1, gi2c->se.base + SE_DMA_RX_FSM_RST);

	time_left = wait_for_completion_timeout(&gi2c->rx_reset_done, time_left);
	if (!time_left)
		dev_err(gi2c->se.dev, "Timeout resetting RX_FSM\n");
}
/* …（同文件无关代码省略）… */
static void geni_i2c_tx_fsm_rst(struct geni_i2c_dev *gi2c)
{
	unsigned long time_left = RST_TIMEOUT;

	reinit_completion(&gi2c->tx_reset_done);
	writel_relaxed(1, gi2c->se.base + SE_DMA_TX_FSM_RST);

	time_left = wait_for_completion_timeout(&gi2c->tx_reset_done, time_left);
	if (!time_left)
		dev_err(gi2c->se.dev, "Timeout resetting TX_FSM\n");
}
/* …（同文件无关代码省略）… */
			geni_i2c_rx_fsm_rst(gi2c);
		geni_se_rx_dma_unprep(&gi2c->se, gi2c->dma_addr, gi2c->xfer_len);
		i2c_put_dma_safe_msg_buf(gi2c->dma_buf, cur, !gi2c->err);
	}
}

/* …（同文件无关代码省略）… */
			geni_i2c_tx_fsm_rst(gi2c);
		geni_se_tx_dma_unprep(&gi2c->se, gi2c->dma_addr, gi2c->xfer_len);
		i2c_put_dma_safe_msg_buf(gi2c->dma_buf, cur, !gi2c->err);
	}
}
