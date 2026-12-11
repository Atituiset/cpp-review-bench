// AUTO-DRAFT from torvalds/linux PR #0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

enum fuse_backing_type {
	FUSE_BACKING_PATH,
	FUSE_BACKING_DAXDEV,
	FUSE_BACKING_EXTMAP,
};
/* …（同文件无关代码省略）… */
struct fuse_backing {
	enum fuse_backing_type type;

	union {
		struct {
			struct path path;
			const struct cred *cred;
		};
		struct {
			struct dax_device *dax_dev;
			bool dax_error;
		};
		struct {
			struct fuse_iext *extents;
			unsigned int nr_extents;
			u64 ext_len;
			u64 cycle_length;
		};
	};
	u64 backing_id;
	struct rhash_head hash_node;
	/* refcount */
	refcount_t count;
	struct rcu_head rcu;
};
/* …（同文件无关代码省略）… */
enum fuse_vdax_mode {
	FUSE_VDAX_INODE_DEFAULT,	/* default */
	FUSE_VDAX_ALWAYS,		/* "-o dax=always" */
	FUSE_VDAX_NEVER,		/* "-o dax=never" */
	FUSE_VDAX_INODE_USER,		/* "-o dax=inode" */
};
/* …（同文件无关代码省略）… */
struct fuse_sync_bucket {
	/* count is a possible scalability bottleneck */
	atomic_t count;
	wait_queue_head_t waitq;
	struct rcu_head rcu;
};
/* …（同文件无关代码省略）… */
struct fuse_conn {
	/**
	 * @lock: Lock protecting:
	 * - polled_files
	 * - backing_files_map
	 * - curr_bucket
	 */
	spinlock_t lock;

	/** @count: Refcount */
	refcount_t count;

	/** @epoch: Current epoch for up-to-date dentries */
	atomic_t epoch;

	/** @epoch_work: Used to invalidate dentries from old epochs */
	struct work_struct epoch_work;

	/** @rcu: Used to delay freeing fuse_conn, making it safe */
	struct rcu_head rcu;

	/** @user_id: The user id for this mount */
	kuid_t user_id;

	/** @group_id: The group id for this mount */
	kgid_t group_id;

	/** @pid_ns: The pid namespace for this mount */
	struct pid_namespace *pid_ns;

	/** @user_ns: The user namespace for this mount */
	struct user_namespace *user_ns;

	/** @max_read: Maximum read size */
	unsigned max_read;

	/** @max_write: Maximum write size */
	unsigned max_write;

	/**
	 * @max_pages: Maximum number of pages that can be used in a
	 * single request
	 */
	unsigned int max_pages;

	/**
	 * @max_pages_limit: Constrain ->max_pages to this value during
	 * feature negotiation
	 */
	unsigned int max_pages_limit;

	/** @chan: transport layer object */
	struct fuse_chan *chan;

	/** @khctr: The next unique kernel file handle */
	atomic64_t khctr;

	/**
	 * @polled_files: rbtree of fuse_files waiting for poll events
	 * indexed by ph
	 */
	struct rb_root polled_files;

	/**
	 * @congestion_threshold: Number of background requests at which
	 * congestion starts
	 */
	unsigned congestion_threshold;

	/**
	 * @conn_error: Connection failed (version mismatch).  Cannot race with
	 * setting other bitfields since it is only set once in INIT
	 * reply, before any other request, and never cleared
	 */
	unsigned conn_error:1;

	/** @conn_init: Connection successful.  Only set in INIT */
	unsigned conn_init:1;

	/** @async_read: Do readahead asynchronously?  Only set in INIT */
	unsigned async_read:1;

	/**
	 * @abort_err: Return an unique read error after abort.
	 * Only set in INIT
	 */
	unsigned abort_err:1;

	/**
	 * @atomic_o_trunc: Do not send separate SETATTR request before
	 * open(O_TRUNC)
	 */
	unsigned atomic_o_trunc:1;

	/**
	 * @export_support: Filesystem supports NFS exporting.
	 * Only set in INIT
	 */
	unsigned export_support:1;

	/** @writeback_cache: write-back cache policy (default is write-through) */
	unsigned writeback_cache:1;

	/**
	 * @parallel_dirops: allow parallel lookups and readdir (default is
	 * serialized)
	 */
	unsigned parallel_dirops:1;

	/**
	 * @handle_killpriv: handle fs handles killing suid/sgid/cap on
	 * write/chown/trunc
	 */
	unsigned handle_killpriv:1;

	/** @cache_symlinks: cache READLINK responses in page cache */
	unsigned cache_symlinks:1;

	/** @legacy_opts_show: show legacy mount options */
	unsigned int legacy_opts_show:1;

	/**
	 * @handle_killpriv_v2:
	 * fs kills suid/sgid/cap on write/chown/trunc. suid is killed on
	 * write/trunc only if caller did not have CAP_FSETID.  sgid is killed
	 * on write/truncate only if caller did not have CAP_FSETID as well as
	 * file has group execute permission.
	 */
	unsigned handle_killpriv_v2:1;

	/*
	 * The following bitfields are only for optimization purposes
	 * and hence races in setting them will not cause malfunction
	 */

	/** @no_open: Is open/release not implemented by fs? */
	unsigned no_open:1;

	/** @no_opendir: Is opendir/releasedir not implemented by fs? */
	unsigned no_opendir:1;

	/** @no_fsync: Is fsync not implemented by fs? */
	unsigned no_fsync:1;

	/** @no_fsyncdir: Is fsyncdir not implemented by fs? */
	unsigned no_fsyncdir:1;

	/** @no_flush: Is flush not implemented by fs? */
	unsigned no_flush:1;

	/** @no_setxattr: Is setxattr not implemented by fs? */
	unsigned no_setxattr:1;

	/** @setxattr_ext: Does file server support extended setxattr */
	unsigned setxattr_ext:1;

	/** @no_getxattr: Is getxattr not implemented by fs? */
	unsigned no_getxattr:1;

	/** @no_listxattr: Is listxattr not implemented by fs? */
	unsigned no_listxattr:1;

	/** @no_removexattr: Is removexattr not implemented by fs? */
	unsigned no_removexattr:1;

	/** @no_lock: Are posix file locking primitives not implemented by fs? */
	unsigned no_lock:1;

	/** @no_access: Is access not implemented by fs? */
	unsigned no_access:1;

	/** @no_create: Is create not implemented by fs? */
	unsigned no_create:1;

	/** @no_bmap: Is bmap not implemented by fs? */
	unsigned no_bmap:1;

	/** @no_poll: Is poll not implemented by fs? */
	unsigned no_poll:1;

	/** @big_writes: Do multi-page cached writes */
	unsigned big_writes:1;

	/** @dont_mask: Don't apply umask to creation modes */
	unsigned dont_mask:1;

	/** @no_flock: Are BSD file locking primitives not implemented by fs? */
	unsigned no_flock:1;

	/** @no_fallocate: Is fallocate not implemented by fs? */
	unsigned no_fallocate:1;

	/** @no_rename2: Is rename with flags implemented by fs? */
	unsigned no_rename2:1;

	/** @auto_inval_data: Use enhanced/automatic page cache invalidation. */
	unsigned auto_inv
