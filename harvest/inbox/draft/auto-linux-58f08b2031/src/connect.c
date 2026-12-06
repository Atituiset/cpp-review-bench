// AUTO-DRAFT from torvalds/linux PR #0fbf78feb38a18c9eb49f67ad3d3095d11c46295
	tcp_ses->echo_interval = ctx->echo_interval * HZ;
  // <<< BUG ANCHOR
	if (tcp_ses->rdma) {
#ifndef CONFIG_CIFS_SMB_DIRECT
		cifs_dbg(VFS, "CONFIG_CIFS_SMB_DIRECT is not enabled\n");
		rc = -ENOENT;
		goto out_err_crypto_release;
#endif
		tcp_ses->smbd_conn = smbd_get_connection(
			tcp_ses, (struct sockaddr *)&ctx->dstaddr);
		if (tcp_ses->smbd_conn) {
			cifs_dbg(VFS, "RDMA transport established\n");
			rc = 0;
			goto smbd_connected;
		} else {
			rc = -ENOENT;
			goto out_err_crypto_release;
		}
	}
/* …（同文件无关代码省略）… */
		kfree(tcp_ses->leaf_fullpath);
		if (tcp_ses->ssocket)
			sock_release(tcp_ses->ssocket);
		smbd_destroy(tcp_ses);
		kfree(tcp_ses);
	}
	return ERR_PTR(rc);
