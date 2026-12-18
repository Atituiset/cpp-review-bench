// AUTO-DRAFT from torvalds/linux PR #f6d1bb828be5f391126146200bc99f4b4ad0fee3
static unsigned int macb_dma_desc_get_size(const struct macb_info *info)
{
	unsigned int desc_size = sizeof(struct macb_dma_desc);
  // <<< BUG ANCHOR
	if (macb_dma64(info))
		desc_size += sizeof(struct macb_dma_desc_64);
	if (macb_dma_ptp(info))
		desc_size += sizeof(struct macb_dma_desc_ptp);

	return desc_size;
}
/* …（同文件无关代码省略）… */
static unsigned int macb_adj_dma_desc_idx(struct macb_context *ctx,
					  unsigned int desc_idx)
{
	return desc_idx * (1 + macb_dma64(ctx->info) +
			       macb_dma_ptp(ctx->info));
}
/* …（同文件无关代码省略）… */
static unsigned int macb_tx_ring_wrap(struct macb_context *ctx,
				      unsigned int index)
{
	return index & (ctx->tx_ring_size - 1);
}
/* …（同文件无关代码省略）… */
	if (txq->head == txq->tail)
		goto out_unlock;

	tbqp = queue_readl(queue, TBQP) / macb_dma_desc_get_size(ctx->info);
	tbqp = macb_adj_dma_desc_idx(ctx, macb_tx_ring_wrap(ctx, tbqp));
	head_idx = macb_adj_dma_desc_idx(ctx, macb_tx_ring_wrap(ctx, txq->head));
