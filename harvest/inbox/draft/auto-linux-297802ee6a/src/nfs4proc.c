// AUTO-DRAFT from torvalds/linux PR #e844957d87c06463e4a63eae5a2544b9fec88b31
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static int nfsd_check_obj_isreg(struct dentry *child)
{
	umode_t mode = d_inode(child)->i_mode;

	if (S_ISREG(mode))
		return 0;
	if (S_ISDIR(mode))
		return -EISDIR;
	if (S_ISLNK(mode))
		return -ELOOP;
	return -EFTYPE;
}
/* …（同文件无关代码省略）… */
static inline bool nfsd4_create_is_exclusive(int createmode)
{
	return createmode == NFS4_CREATE_EXCLUSIVE ||
		createmode == NFS4_CREATE_EXCLUSIVE4_1;
}

static struct file *do_lookup_open(struct path *parent,
				   struct qstr *name,
				   unsigned int oflags,
				   umode_t mode)
{
	struct file *filp = NULL;
	struct path path;
/* …（同文件无关代码省略）… */

	if (d_really_is_positive(child)) {
		/*
		 * open the file so that we consistently have a valid
		 * op_filp and consequently a valid ->f_path.dentry.
		 */
		int err = nfsd_check_obj_isreg(child);

		if (err)
			filp = ERR_PTR(err);
		else
			filp = dentry_open(&path, oflags, current_cred());
	} else if (!(oflags & O_CREAT)) {
/* …（同文件无关代码省略）… */
		filp = dentry_create(&path, oflags, mode, current_cred());
		child = path.dentry;
	}
	end_creating(child);
out:
	if (!want_write_err)
/* …（同文件无关代码省略）… */
		.na_iattr	= iap,
		.na_seclabel	= &open->op_label,
	};
	int oflags = O_CREAT | O_LARGEFILE;
	struct dentry *child = ERR_PTR(-EINVAL);
	struct path parent = {
		.mnt = fhp->fh_export->ex_path.mnt,
		.dentry = fhp->fh_dentry,
	};
	__u32 v_mtime, v_atime;
	__be32 status, create_status;
	int want_write_err;

/* …（同文件无关代码省略）… */
		attrs.na_pacl = posix_acl_dup(open->op_pacl);
	}

	v_mtime = 0;
	v_atime = 0;
	if (nfsd4_create_is_exclusive(open->op_createmode)) {
		u32 *verifier = (u32 *)open->op_verf.data;

/* …（同文件无关代码省略）… */
		 * the high bit set, as do xfs filesystems without the
		 * "bigtime" feature. So just clear the high bits. If this
		 * is ever changed to use different attrs for storing the
		 * verifier, then do_open_lookup() will also need to be
		 * fixed accordingly.
		 */
		v_mtime = verifier[0] & 0x7fffffff;
		v_atime = verifier[1] & 0x7fffffff;

		iap->ia_valid |= ATTR_MTIME | ATTR_ATIME |
				 ATTR_MTIME_SET|ATTR_ATIME_SET;
		iap->ia_mtime.tv_sec = v_mtime;
		iap->ia_atime.tv_sec = v_atime;
		iap->ia_mtime.tv_nsec = 0;
		iap->ia_atime.tv_nsec = 0;
	}
/* …（同文件无关代码省略）… */
				       &QSTR_LEN(open->op_fname,
						 open->op_fnamelen),
				       oflags,
				       open->op_iattr.ia_mode);
	if (IS_ERR(open->op_filp)) {
		int hosterr = PTR_ERR(open->op_filp);

/* …（同文件无关代码省略）… */

	if (!open->op_created &&
	    nfsd4_create_is_exclusive(open->op_createmode) &&
	    inode_get_mtime_sec(d_inode(child)) == v_mtime &&
	    inode_get_atime_sec(d_inode(child)) == v_atime &&
	    d_inode(child)->i_size == 0)
		open->op_created = true;

	if (!open->op_created) {
