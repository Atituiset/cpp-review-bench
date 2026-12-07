// AUTO-DRAFT from torvalds/linux PR #96a5c140c94b2ffddc7396ad04190161c6caa87a
	unsigned int len = object->cookie->aux_len;
	int ret;
  // <<< BUG ANCHOR
	buf = kzalloc(sizeof(struct cachefiles_xattr) + min(len, sizeof(__be64)), GFP_KERNEL);
	if (!buf)
		return -ENOMEM;
