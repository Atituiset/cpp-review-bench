// AUTO-DRAFT from torvalds/linux PR #e182ec0160947099e3c446eddca3776cc6583c79
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static struct aa_ns *get_ns_common_ref(struct aa_common_ref *ref)
{
	if (ref) {
		struct aa_label *reflabel = container_of(ref, struct aa_label,
							 count);
		return aa_get_ns(labels_ns(reflabel));
	}

	return NULL;
}
/* …（同文件无关代码省略）… */
static int __aafs_setup_d_inode(struct inode *dir, struct dentry *dentry,
			       umode_t mode, void *data, char *link,
			       const struct file_operations *fops,
			       const struct inode_operations *iops)
{
	struct inode *inode = new_inode(dir->i_sb);

	AA_BUG(!dir);
	AA_BUG(!dentry);

	if (!inode)
		return -ENOMEM;

	inode->i_ino = get_next_ino();
	inode->i_mode = mode;
	simple_inode_init_ts(inode);
	inode->i_private = data;
	if (S_ISDIR(mode)) {
		inode->i_op = iops ? iops : &simple_dir_inode_operations;
		inode->i_fop = &simple_dir_operations;
		inc_nlink(inode);
		inc_nlink(dir);
	} else if (S_ISLNK(mode)) {
		inode->i_op = iops ? iops : &simple_symlink_inode_operations;
		inode->i_link = link;
	} else {
		inode->i_fop = fops;
	}
	d_instantiate(dentry, inode);
	dget(dentry);

	return 0;
}
/* …（同文件无关代码省略）… */
				  struct dentry *dentry, umode_t mode)
{
	struct aa_ns *ns, *parent;
	/* TODO: improve permission check */
	struct aa_label *label;
	int error;
	bool needput;

	label = begin_current_label_crit_section(&needput);
	error = aa_may_manage_policy(current_cred(), label, NULL, NULL,
				     AA_MAY_LOAD_POLICY);
	end_current_label_crit_section(label, needput);
	if (error)
		return ERR_PTR(error);

	parent = get_ns_common_ref(dir->i_private);
	AA_BUG(d_inode(ns_subns_dir(parent)) != dir);

	/* we have to unlock and then relock to get locking order right
	 * for pin_fs
/* …（同文件无关代码省略）… */
	inode_lock_nested(dir, I_MUTEX_PARENT);
	if (error)
		goto out;

	error = __aafs_setup_d_inode(dir, dentry, mode | S_IFDIR,  NULL,
				     NULL, NULL, NULL);
/* …（同文件无关代码省略）… */
static int ns_rmdir_op(struct inode *dir, struct dentry *dentry)
{
	struct aa_ns *ns, *parent;
	/* TODO: improve permission check */
	struct aa_label *label;
	bool needput;
	int error;

	label = begin_current_label_crit_section(&needput);
	error = aa_may_manage_policy(current_cred(), label, NULL, NULL,
				     AA_MAY_LOAD_POLICY);
	end_current_label_crit_section(label, needput);
	if (error)
		return error;

	parent = get_ns_common_ref(dir->i_private);
	/* rmdir calls the generic securityfs functions to remove files
	 * from the apparmor dir. It is up to the apparmor ns locking
	 * to avoid races.
/* …（同文件无关代码省略）… */
		return ERR_PTR(-ECHILD);

	ns = aa_get_current_ns();
	path.mnt = mntget(aafs_mnt);
	path.dentry = dget(ns_dir(ns));
	error = nd_jump_link(&path);
	aa_put_ns(ns);
