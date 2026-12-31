// AUTO-DRAFT from torvalds/linux PR #41fdcfc029eaeaee9e7ef2516544ad487110416e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stdlib.h>

enum dw_edma_dir {
	EDMA_DIR_WRITE = 0,
	EDMA_DIR_READ
};
/* …（同文件无关代码省略）… */
enum dw_edma_request {
	EDMA_REQ_NONE = 0,
	EDMA_REQ_STOP,
	EDMA_REQ_PAUSE
};
/* …（同文件无关代码省略）… */
enum dw_edma_status {
	EDMA_ST_IDLE = 0,
	EDMA_ST_PAUSE,
	EDMA_ST_BUSY
};
/* …（同文件无关代码省略）… */
struct dw_edma_burst {
	u64				sar;
	u64				dar;
	u32				sz;
	/* precalulate summary of previous burst total size */
	u32				xfer_sz;
};
/* …（同文件无关代码省略）… */
struct dw_edma_chan {
	struct virt_dma_chan		vc;
	struct dw_edma			*dw;
	int				id;
	enum dw_edma_dir		dir;
	u8				func_no;

	/*
	 * New LL entries are appended at ll_head. Entries between ll_done
	 * and ll_head, modulo the LL ring, are owned by DMA; the rest are
	 * owned by software.
	 *
	 *   software-owned      DMA-owned       software-owned
	 * +---------------+-------------------+---------------+
	 * ^               ^                   ^
	 * 0             ll_done             ll_head
	 *
	 * The link entry points back to the region start. ll_head == ll_done
	 * means all entries are software-owned and previous DMA work is
	 * done.
	 *
	 * Software always keeps at least one free entry, so the ring is
	 * never completely DMA-owned. That keeps a hardware-reported physical
	 * LL index unique within the current ll_done..ll_head producer window.
	 */
	u32				ll_head;
	u32				ll_done;

	u32				ll_max;		/* Data entries */
	struct dw_edma_region		ll_region;	/* Linked list */
	bool				ll_valid;	/* LL context programmed */

	bool				cb;

	struct msi_msg			msi;

	enum dw_edma_ch_irq_mode	irq_mode;

	enum dw_edma_request		request;
	enum dw_edma_status		status;
	u8				configured;

	struct dma_slave_config		config;
	bool				non_ll;

	struct work_struct		irq_work;
	atomic_t			irq_pending;
};
/* …（同文件无关代码省略）… */
struct dw_edma_irq {
	struct msi_msg                  msi;
	struct dw_edma			*dw;

	DECLARE_BITMAP(wr_mask, HDMA_MAX_WR_CH);
	DECLARE_BITMAP(rd_mask, HDMA_MAX_RD_CH);
};
/* …（同文件无关代码省略）… */
struct dw_edma {
	char				name[32];

	struct dma_device		dma;

	u16				wr_ch_cnt;
	u16				rd_ch_cnt;

	struct dw_edma_irq		*irq;
	int				nr_irqs;

	struct dw_edma_chan		*chan;

	/*
	 * WQ_HIGHPRI keeps completion processing responsive under heavy load;
	 * WQ_UNBOUND lets different channels run on different CPUs.
	 */
	struct workqueue_struct		*wq;

	raw_spinlock_t			lock;		/* Protect v0 shared registers */

	struct dw_edma_chip             *chip;

	const struct dw_edma_core_ops	*core;
};

typedef void (*dw_edma_handler_t)(struct dw_edma_chan *chan,
				  unsigned int events);

struct dw_edma_core_ops {
	void (*off)(struct dw_edma *dw);
	int (*quiesce)(struct dw_edma *dw);
	int (*ch_quiesce)(struct dw_edma_chan *chan);
	u16 (*ch_count)(struct dw_edma *dw, enum dw_edma_dir dir);
	enum dma_status (*ch_status)(struct dw_edma_chan *chan);
	irqreturn_t (*handle_int)(struct dw_edma_irq *dw_irq, enum dw_edma_dir dir,
				  dw_edma_handler_t handler);
	void (*non_ll_start)(struct dw_edma_chan *chan, struct dw_edma_burst *child);
	void (*ll_data)(struct dw_edma_chan *chan, struct dw_edma_burst *burst,
			u32 idx, bool cb, bool irq);
	void (*ll_link)(struct dw_edma_chan *chan, u32 idx, bool cb, u64 addr);
	void (*ll_clear)(struct dw_edma_chan *chan, u32 idx);
	int (*ll_cur_idx)(struct dw_edma_chan *chan);
	void (*ll_irq_clear)(struct dw_edma_chan *chan);
	void (*ch_doorbell)(struct dw_edma_chan *chan);
	void (*ch_enable)(struct dw_edma_chan *chan);
	void (*ch_config)(struct dw_edma_chan *chan);
	void (*debugfs_on)(struct dw_edma *dw);
	void (*ack_emulated_irq)(struct dw_edma *dw);
	resource_size_t (*db_offset)(struct dw_edma *dw);
};
/* …（同文件无关代码省略）… */
	return chan->dw->core->ch_status(chan);
}

static inline irqreturn_t
dw_edma_core_handle_int(struct dw_edma_irq *dw_irq, enum dw_edma_dir dir,
			dw_edma_handler_t handler)
{
	return dw_irq->dw->core->handle_int(dw_irq, dir, handler);
}
