// AUTO-DRAFT from torvalds/linux PR #c967b865a59c17f94380695f066ed4d6fdc579ad
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
#define LPI2C_MDER	0x1C	/* i2c DMA enable */
/* …（同文件无关代码省略）… */
	/* Disable I2C DMA function */
	writel(0, lpi2c_imx->base + LPI2C_MDER);

	if (dma->dma_msg_flag & I2C_M_RD)
		kfree(dma->rx_cmd_buf);

	if (ret)
		i2c_put_dma_safe_msg_buf(dma->dma_buf, msg, false);
