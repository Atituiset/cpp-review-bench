// AUTO-DRAFT from torvalds/linux PR #a79543c10b2022bbe6bc557a4c2f945f3b959e9e
	struct inode *inode = &dip->i_inode;
	struct gfs2_glock *gl = gfs2_inode_glock(inode);
	struct gfs2_sbd *sdp = GFS2_SB(inode);
	int error;
  // <<< BUG ANCHOR
	error = gfs2_meta_read(gl, leaf_no, DIO_WAIT, 0, bhp);
	if (!error && gfs2_metatype_check(sdp, *bhp, GFS2_METATYPE_LF)) {
		/* pr_info("block num=%llu\n", leaf_no); */
		error = -EIO;
	}

	return error;
