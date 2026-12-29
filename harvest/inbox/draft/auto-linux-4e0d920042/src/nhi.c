// AUTO-DRAFT from torvalds/linux PR #8561eff870a7fdd00d8b29d410dcc2ec6ec08221
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static void nhi_mask_interrupt(struct tb_nhi *nhi, u32 mask, int reg_index)
{
	int offset = reg_index * 4;
	u32 val;

	/* Use shadow copy instead of reading the register */
	val = nhi->interrupt_mask[reg_index] & ~mask;
	nhi->interrupt_mask[reg_index] = val;

	if (nhi->quirks & QUIRK_AUTO_CLEAR_INT)
		iowrite32(val, nhi->iobase + REG_RING_INTERRUPT_BASE + offset);
	else
		iowrite32(mask, nhi->iobase + REG_RING_INTERRUPT_MASK_CLEAR_BASE + offset);
}
/* …（同文件无关代码省略）… */
static void nhi_clear_interrupt(struct tb_nhi *nhi, int reg_index)
{
	int offset = reg_index * 4;

	if (nhi->quirks & QUIRK_AUTO_CLEAR_INT)
		ioread32(nhi->iobase + REG_RING_NOTIFY_BASE + offset);
	else
		iowrite32(~0, nhi->iobase + REG_RING_INT_CLEAR + offset);
}
/* …（同文件无关代码省略）… */
void nhi_disable_interrupts(struct tb_nhi *nhi)
{
	int i = 0;
	/* disable interrupts */
	for (i = 0; i < RING_INTERRUPT_REG_COUNT(nhi); i++)
		nhi_mask_interrupt(nhi, ~0, i);

	/* clear interrupt status bits */
	for (i = 0; i < RING_NOTIFY_REG_COUNT(nhi); i++)
		nhi_clear_interrupt(nhi, i);
}
/* …（同文件无关代码省略）… */
	/*
	 * Starting at REG_RING_NOTIFY_BASE there are three status bitfields
	 * (TX, RX, RX overflow). We iterate over the bits and read a new
	 * dwords as required. The registers are cleared on read.
	 */
	for (bit = 0; bit < 3 * nhi->hop_count; bit++) {
		if (bit % 32 == 0)
			value = ioread32(nhi->iobase
					 + REG_RING_NOTIFY_BASE
					 + 4 * (bit / 32));
		if (++hop == nhi->hop_count) {
			hop = 0;
			type++;
/* …（同文件无关代码省略）… */
static int __nhi_suspend_noirq(struct device *dev, bool wakeup)
{
	struct tb *tb = dev_get_drvdata(dev);
	struct tb_nhi *nhi = tb->nhi;
	int ret;

	ret = tb_domain_suspend_noirq(tb);
	if (ret)
		return ret;

	if (nhi->ops->suspend_noirq) {
		ret = nhi->ops->suspend_noirq(tb->nhi, wakeup);
		if (ret)
			return ret;
	}

	return 0;
}
/* …（同文件无关代码省略）… */
static int nhi_thaw_noirq(struct device *dev)
{
	struct tb *tb = dev_get_drvdata(dev);

	return tb_domain_thaw_noirq(tb);
}
/* …（同文件无关代码省略）… */
static bool nhi_wake_supported(struct device *dev)
{
	u8 val;

	/*
	 * If power rails are sustainable for wakeup from S4 this
	 * property is set by the BIOS.
	 */
	if (!device_property_read_u8(dev, "WAKE_SUPPORTED", &val))
		return !!val;

	return true;
}
/* …（同文件无关代码省略）… */
static int nhi_poweroff_noirq(struct device *dev)
{
	bool wakeup;

	wakeup = device_may_wakeup(dev) && nhi_wake_supported(dev);
	return __nhi_suspend_noirq(dev, wakeup);
}

static int nhi_resume_noirq(struct device *dev)
{
	struct tb *tb = dev_get_drvdata(dev);
	struct tb_nhi *nhi = tb->nhi;
	int ret;

/* …（同文件无关代码省略）… */
			return ret;
	}

	return tb_domain_resume_noirq(tb);
}

static int nhi_suspend(struct device *dev)
{
	struct tb *tb = dev_get_drvdata(dev);

	return tb_domain_suspend(tb);
}
/* …（同文件无关代码省略）… */
void nhi_shutdown(struct tb_nhi *nhi)
{
	int i;

	dev_dbg(nhi->dev, "shutdown\n");

	for (i = 0; i < nhi->hop_count; i++) {
		if (nhi->tx_rings[i])
			dev_WARN(nhi->dev,
				 "TX ring %d is still active\n", i);
		if (nhi->rx_rings[i])
			dev_WARN(nhi->dev,
				 "RX ring %d is still active\n", i);
	}
	nhi_disable_interrupts(nhi);

	if (nhi->ops->shutdown)
		nhi->ops->shutdown(nhi);
}
/* …（同文件无关代码省略）… */
static void nhi_reset(struct tb_nhi *nhi)
{
	ktime_t timeout;
	u32 val;

	val = ioread32(nhi->iobase + REG_CAPS);
	/* Reset only v2 and later routers */
	if (FIELD_GET(REG_CAPS_VERSION_MASK, val) < REG_CAPS_VERSION_2)
		return;

	if (!host_reset) {
		dev_dbg(nhi->dev, "skipping host router reset\n");
		return;
	}

	iowrite32(REG_RESET_HRR, nhi->iobase + REG_RESET);
	msleep(100);

	timeout = ktime_add_ms(ktime_get(), 500);
	do {
		val = ioread32(nhi->iobase + REG_RESET);
		if (!(val & REG_RESET_HRR)) {
			dev_warn(nhi->dev, "host router reset successful\n");
			return;
		}
		usleep_range(10, 20);
	} while (ktime_before(ktime_get(), timeout));

	dev_warn(nhi->dev, "timeout resetting host router\n");
}
/* …（同文件无关代码省略）… */
static struct tb *nhi_select_cm(struct tb_nhi *nhi)
{
	bool linked = false;
	struct tb *tb;

	/*
	 * USB4 case is simple. If we got control of any of the
	 * capabilities, we use software CM.
	 */
	if (!tb_acpi_is_native()) {
		/*
		 * Either firmware based CM is running (we did not get
		 * control from the firmware) or this is pre-USB4 PC so
		 * try first firmware CM and then fallback to software CM.
		 */
		tb = icm_probe(nhi);
		if (tb)
			return tb;
	}

	tb = tb_probe(nhi);
	if (!tb)
		return NULL;

	if (nhi->ops->add_links)
		linked = nhi->ops->add_links(nhi);
	if (!linked)
		linked = tb_acpi_add_links(nhi);
	/*
	 * Device links are needed to make sure we establish tunnels
	 * before protocol stacks are resumed so complain here if we
	 * found them missing.
	 */
	if (!linked)
		dev_warn(nhi->dev,
			 "device links to tunneled native ports are missing!\n");
	return tb;
}
/* …（同文件无关代码省略）… */
	if (!nhi->ops->init_interrupts)
		return dev_err_probe(dev, -EINVAL, "missing required NHI ops\n");

	nhi->hop_count = ioread32(nhi->iobase + REG_CAPS) & 0x3ff;
	dev_dbg(dev, "total paths: %d\n", nhi->hop_count);

/* …（同文件无关代码省略）… */
	if (!nhi->tx_rings || !nhi->rx_rings || !nhi->interrupt_mask)
		return -ENOMEM;

	nhi_reset(nhi);

	/* In case someone left them on. */
/* …（同文件无关代码省略）… */
	if (res)
		return dev_err_probe(dev, res, "cannot enable interrupts, aborting\n");

	spin_lock_init(&nhi->lock);

	res = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (res)
		return dev_err_probe(dev, res, "failed to set DMA mask\n");

	if (nhi->ops->init) {
		res = nhi->ops->init(nhi);
		if (res)
			return dev_err_probe(dev, res, "NHI specific init failed\n");
	}

	init_completion(&nhi->domain_released);

	tb = nhi_select_cm(nhi);
	if (!tb)
		return dev_err_probe(dev, -ENODEV,
			"failed to determine connection manager, aborting\n");

	dev_dbg(dev, "NHI initialized, starting thunderbolt\n");

/* …（同文件无关代码省略）… */
		 */
		tb_domain_put(tb);
		wait_f
