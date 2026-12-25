// AUTO-DRAFT from torvalds/linux PR #569b416e51045662d8990c9619fd7cc340ce06ce
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR

	pmcsr_pos = dev->pm_cap + PCI_PM_CTRL;
	pci_read_config_word(dev, pmcsr_pos, &pmcsr);
	if (PCI_POSSIBLE_ERROR(pmcsr))
		return false;

	if (!(pmcsr & PCI_PM_CTRL_PME_STATUS))
		return false;
