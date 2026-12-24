// AUTO-DRAFT from torvalds/linux PR #82b2a2eebcde98efd5791b269cb9b037b57da4f9
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static int rcar_gen4_pcie_host_msi_addr(struct dw_pcie_rp *pp, u32 *msi_addr)
{
	struct dw_pcie *dw = to_dw_pcie_from_pp(pp);
	struct device_node *msi_node = NULL;
	struct device *dev = dw->dev;
	struct resource res;
	u64 addr;
	 * Either the "msi-parent" or the "msi-map" phandle needs to exist
	 * to obtain the MSI node.
	 */
	of_msi_xlate(dev, &msi_node, 0);
	if (!msi_node)
		return -ENODEV;
	if (rcar->drvdata->mode != DW_PCIE_RC_TYPE)
		return 0;

	return dw_pcie_suspend_noirq(&rcar->dw);
}

static int rcar_gen4_pcie_resume_noirq(struct device *dev)
