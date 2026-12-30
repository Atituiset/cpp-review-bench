// AUTO-DRAFT from torvalds/linux PR #41fdcfc029eaeaee9e7ef2516544ad487110416e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static inline
struct dw_edma_desc *vd2dw_edma_desc(struct virt_dma_desc *vd)
{
	return container_of(vd, struct dw_edma_desc, vd);
}
/* …（同文件无关代码省略）… */
static inline
u64 dw_edma_get_pci_address(struct dw_edma_chan *chan, phys_addr_t cpu_addr)
{
	struct dw_edma_chip *chip = chan->dw->chip;

	if (chip->ops->pci_address)
		return chip->ops->pci_address(chip->dev, cpu_addr);

	return cpu_addr;
}
/* …（同文件无关代码省略）… */
static struct dw_edma_desc *
dw_edma_alloc_desc(struct dw_edma_chan *chan, size_t nburst)
{
	struct dw_edma_desc *desc;

	/*
	 * For now, a descriptor that does not fit would stall the channel
	 * forever: reject it up front.
	 */
	if (!chan->non_ll && nburst > chan->ll_max - 1)
		return NULL;

	desc = kzalloc_flex(*desc, burst, nburst, GFP_NOWAIT);
	if (unlikely(!desc))
		return NULL;

	desc->chan = chan;
	desc->nburst = nburst;

	return desc;
}
/* …（同文件无关代码省略）… */
static void
dw_edma_set_request(struct dw_edma_chan *chan, enum dw_edma_request request)
{
	chan->request = request;
}
/* …（同文件无关代码省略）… */
static void dw_hdma_set_callback_result(struct virt_dma_desc *vd,
					enum dmaengine_tx_result result)
{
	u32 residue = 0;
	struct dw_edma_desc *desc;
	struct dmaengine_result *res;

	if (!vd->tx.callback_result)
		return;

	desc = vd2dw_edma_desc(vd);
	if (desc) {
		residue = desc->alloc_sz;

		if (result == DMA_TRANS_NOERROR)
			residue -= desc->burst[desc->start_burst - 1].xfer_sz;
		else if (desc->done_burst)
			residue -= desc->burst[desc->done_burst - 1].xfer_sz;
	}

	res = &vd->tx_result;
	res->result = result;
	res->residue = residue;
}

static void dw_edma_core_reset_ll(struct dw_edma_chan *chan)
{
	u32 i;

	chan->ll_head = 0;
	chan->ll_done = 0;
	/* Drop stale CB bits before reusing the circular LL ring. */
/* …（同文件无关代码省略）… */
static bool dw_edma_ll_pending(struct dw_edma_chan *chan)
{
	return chan->ll_head != chan->ll_done;
}

static void dw_edma_core_ll_start(struct dw_edma_desc *desc)
{
	struct dw_edma_chan *chan = desc->chan;
/* …（同文件无关代码省略）… */
				     chan->ll_head, chan->cb,
				     i == desc->nburst - 1 || free == 1);

		chan->ll_head++;

		if (chan->ll_head == chan->ll_max) {
/* …（同文件无关代码省略）… */
		}
	}

	desc->done_burst = desc->start_burst;
	desc->start_burst = i;
}

static void dw_edma_core_start(struct dw_edma_desc *desc)
{
	struct dw_edma_chan *chan = desc->chan;

	if (chan->non_ll) {
		chan->dw->core->non_ll_start(chan,
					     &desc->burst[desc->start_burst]);
		desc->done_burst = desc->start_burst;
		desc->start_burst += 1;
		return;
	}

	dw_edma_core_ll_start(desc);
}
/* …（同文件无关代码省略）… */
static int dw_edma_start_transfer(struct dw_edma_chan *chan)
{
	struct dw_edma_desc *desc;
	struct virt_dma_desc *vd;

	vd = vchan_next_desc(&chan->vc);
	if (!vd)
		return 0;

	desc = vd2dw_edma_desc(vd);
	if (!desc)
		return 0;

	if (!chan->non_ll && !chan->ll_valid)
		dw_edma_core_reset_ll(chan);

	dw_edma_core_start(desc);

	return 1;
}

static void dw_edma_terminate_vdesc(struct virt_dma_desc *vd)
/* …（同文件无关代码省略）… */
static void dw_edma_terminate_vdesc_list(struct list_head *head)
{
	struct virt_dma_desc *vd, *_vd;

	list_for_each_entry_safe(vd, _vd, head, node)
		dw_edma_terminate_vdesc(vd);
}
/* …（同文件无关代码省略）… */
static void dw_edma_terminate_all_descs(struct dw_edma_chan *chan)
{
	/*
	 * This order must not be reversed. Cookies are assigned when
	 * descriptors are submitted, so desc_issued contains older cookies
	 * than desc_submitted. Completing desc_submitted first could move
	 * chan->vc.chan.completed_cookie backwards when desc_issued is
	 * terminated afterwards.
	 */
	dw_edma_terminate_vdesc_list(&chan->vc.desc_issued);
	dw_edma_terminate_vdesc_list(&chan->vc.desc_submitted);
}
/* …（同文件无关代码省略）… */
static void dw_edma_finish_termination(struct dw_edma_chan *chan)
{
	dw_edma_terminate_all_descs(chan);

	/* Preserve a clean ring; resync only if entries remain published. */
	if (!chan->non_ll && dw_edma_ll_pending(chan))
		dw_edma_core_reset_ll(chan);

	dw_edma_set_request(chan, EDMA_REQ_NONE);
	chan->status = EDMA_ST_IDLE;
}
/* …（同文件无关代码省略）… */
static void dw_edma_core_ll_sync(struct dw_edma_chan *chan)
{
	/*
	 * Remote controller registers and LL memory may be reached through
	 * different paths. Complete posted LL writes before the doorbell.
	 */
	if (!(chan->dw->chip->flags & DW_EDMA_CHIP_LOCAL))
		readl(chan->ll_region.vaddr.io);
}
/* …（同文件无关代码省略）… */
static void dw_edma_core_ch_doorbell(struct dw_edma_chan *chan)
{
	dw_edma_core_ll_sync(chan);
	dw_edma_core_do_ch_doorbell(chan);
}

/* …（同文件无关代码省略）… */
static void dw_edma_core_ch_maybe_doorbell(struct dw_edma_chan *chan)
{
	if (chan->non_ll || chan->request != EDMA_REQ_NONE ||
	    chan->status != EDMA_ST_BUSY || !dw_edma_ll_pending(chan))
		return;

	dw_edma_core_ch_doorbell(chan);
}

static void dw_edma_device_caps(struct dma_chan *dchan,
				struct dma_slave_caps *caps)
{
/* …（同文件无关代码省略）… */
static struct dma_slave_config *
dw_edma_device_get_config(struct dma_chan *dchan,
			  struct dma_slave_config *config)
{
	struct dw_edma_chan *chan;

	if (config)
		return config;

	chan = dchan2dw_edma_chan(dchan);

	return &chan->config;
}
/* …（同文件无关代码省略）… */
		err = -EPERM;
	} else {
		chan->status = EDMA_ST_BUSY;
		if (!dw_edma_start_transfer(chan))
			chan->status = EDMA_ST_IDLE;
		dw_edma_core_ch_maybe_doorbell(chan);
	}
/* …（同文件无关代码省略）… */
		dw_edma_finish_termination(chan);
	} else if (chan->status == EDMA_ST_IDLE) {
		dw_edma_finish_termination(chan);
	} else if (dw_edma_core_ch_status(chan) == DMA_COMPLETE) {
		/*
		 * The channel is in a false BUSY state, probably didn't
		 * receive or lost an interrupt
/* …（同文件无关代码省略）… */
		err = -EPERM;
	} else {
		dw_edma_set_request(chan, EDMA_REQ_STOP);
	}
	if (chan->status == EDMA_ST_IDLE)
		dw_edma_set_request(chan, EDMA_REQ_NONE);
/* …（同文件无关代码省略）… */

	spin_lock_irqsave(&chan->vc.lock, flags);
	if (chan->configured && vchan_issue_pending(&chan->vc) &&
	    chan->req
