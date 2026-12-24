// AUTO-DRAFT from torvalds/linux PR #82b2a2eebcde98efd5791b269cb9b037b57da4f9
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static int iproc_pcie_msi_enable(struct iproc_pcie *pcie)
{
	struct device_node *msi_node = NULL;
	int ret;

	/*
	 * Either the "msi-parent" or the "msi-map" phandle needs to exist
	 * for us to obtain the MSI node.
	 */
	of_msi_xlate(pcie->dev, &msi_node, 0);
	if (!msi_node)
		return -ENODEV;
	if (pcie->need_msi_steer) {
		ret = iproc_pcie_msi_steer(pcie, msi_node);
		if (ret)
			goto out_put_node;
	}

	/*
	 * If another MSI controller is being used, the call below should fail
	 * but that is okay
	 */
	ret = iproc_msi_init(pcie, msi_node);

out_put_node:
	of_node_put(msi_node);
	return ret;
}

static void iproc_pcie_msi_disable(struct iproc_pcie *pcie)
