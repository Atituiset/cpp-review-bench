// AUTO-DRAFT from torvalds/linux PR #f2ff61f518c31c511059a2891418024190ad34ae
};
__ATTRIBUTE_GROUPS(secvar_attr);

static const struct kobj_type secvar_ktype = {
	.sysfs_ops	= &kobj_sysfs_ops,
	.default_groups = secvar_attr_groups,
};
