// AUTO-DRAFT from torvalds/linux PR #088c27249716d8484acbd2fb2bc89f301e11cba4
	gsidoffset = le32_to_cpu(pntsd->gsidoffset);
	dacloffset = le32_to_cpu(pntsd->dacloffset);
	cifs_dbg(NOISY, "revision %d type 0x%x ooffset 0x%x goffset 0x%x sacloffset 0x%x dacloffset 0x%x\n",
		 pntsd->revision, pntsd->type, osidoffset, gsidoffset,  // <<< BUG ANCHOR
		 le32_to_cpu(pntsd->sacloffset), dacloffset);
	fattr->cf_uid = cifs_sb->ctx->linux_uid;
	fattr->cf_gid = cifs_sb->ctx->linux_gid;
