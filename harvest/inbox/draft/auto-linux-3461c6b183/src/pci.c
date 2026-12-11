// AUTO-DRAFT from torvalds/linux PR #03b7d7c0643bfc79f56f3b94ba170b808d483b79
				NVME_QUIRK_IGNORE_DEV_SUBNQN, },
	 { PCI_DEVICE(0x1344, 0x5407), /* Micron Technology Inc NVMe SSD */
		.driver_data = NVME_QUIRK_IGNORE_DEV_SUBNQN },
	 { PCI_DEVICE(0x1344, 0x6001),   /* Micron 2100AI/AT NVMe SSD */
		 .driver_data = NVME_QUIRK_BOGUS_NID |
				NVME_QUIRK_APST_BUF_512, },
