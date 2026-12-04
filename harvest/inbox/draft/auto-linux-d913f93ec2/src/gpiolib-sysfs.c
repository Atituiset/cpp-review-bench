// AUTO-DRAFT from torvalds/linux PR #5ba3a9580adaa9ad1cf7b0af497934f3d7496307

	sysfs_remove_groups(desc_data->parent,
			    desc_data->chip_attr_groups);

	mutex_destroy(&desc_data->mutex);
	kfree(desc_data);
