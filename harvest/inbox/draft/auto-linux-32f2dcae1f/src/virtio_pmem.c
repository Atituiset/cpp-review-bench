// AUTO-DRAFT from torvalds/linux PR #741be8d29b7ed4f9410ff8e70589e93b816f150a
	if (!vpmem->nvdimm_bus) {
		dev_err(&vdev->dev, "failed to register device with nvdimm_bus\n");
		err = -ENXIO;
		goto out_vq;
	}
