// AUTO-DRAFT from torvalds/linux PR #902b6b938e50b59e47d86d701f9ad36f24d57a48
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
struct io_wq_work_node {
	struct io_wq_work_node *next;
};
/* …（同文件无关代码省略）… */
struct io_wq_work_list {
	struct io_wq_work_node *first;
	struct io_wq_work_node *last;
};
/* …（同文件无关代码省略）… */
struct mpscq {
	struct llist_node	*tail;		/* producers */
	struct llist_node	stub;
};
/* …（同文件无关代码省略）… */
struct io_wq_work {
	struct io_wq_work_node list;
	atomic_t flags;
	/* place it here instead of io_kiocb as it fills padding and saves 4B */
	int cancel_seq;
};
/* …（同文件无关代码省略）… */
struct io_rsrc_data {
	unsigned int			nr;
	struct io_rsrc_node		**nodes;
};
/* …（同文件无关代码省略）… */
struct io_file_table {
	struct io_rsrc_data data;
	unsigned long *bitmap;
	unsigned int alloc_hint;
};
/* …（同文件无关代码省略）… */
struct io_hash_bucket {
	struct hlist_head	list;
} ____cacheline_aligned_in_smp;
/* …（同文件无关代码省略）… */
struct io_hash_table {
	struct io_hash_bucket	*hbs;
	unsigned		hash_bits;
};
/* …（同文件无关代码省略）… */
struct io_mapped_region {
	struct page		**pages;
	void			*ptr;
	unsigned		nr_pages;
	unsigned		flags;
};
/* …（同文件无关代码省略）… */
#define IO_RINGFD_REG_MAX 16
/* …（同文件无关代码省略）… */
struct io_uring_task {
	/* submission side */
	int				cached_refs;
	const struct io_ring_ctx 	*last;
	struct task_struct		*task;
	struct io_wq			*io_wq;
	/*
	 * Consumer cursor for ->task_list. Only popped by the task itself,
	 * or by ->fallback_work once the task can no longer run task_work.
	 */
	struct llist_node		*task_head;
	struct file			*registered_rings[IO_RINGFD_REG_MAX];

	struct xarray			xa;
	struct wait_queue_head		wait;
	atomic_t			in_cancel;
	atomic_t			inflight_tracked;
	struct percpu_counter		inflight;

	/* drains ->task_list once the task can no longer run task_work */
	struct work_struct		fallback_work;

	/* the tctx is freed after a grace period, see io_put_task() */
	struct rcu_head			rcu;

	struct { /* task_work */
		struct mpscq		task_list;
		struct callback_head	task_work;
	} ____cacheline_aligned_in_smp;
};
/* …（同文件无关代码省略）… */
struct io_uring {
	u32 head;
	u32 tail;
};
/* …（同文件无关代码省略）… */
struct io_rings {
	/*
	 * Head and tail offsets into the ring; the offsets need to be
	 * masked to get valid indices.
	 *
	 * The kernel controls head of the sq ring and the tail of the cq ring,
	 * and the application controls tail of the sq ring and the head of the
	 * cq ring.
	 */
	struct io_uring		sq, cq;
	/*
	 * Bitmasks to apply to head and tail offsets (constant, equals
	 * ring_entries - 1)
	 */
	u32			sq_ring_mask, cq_ring_mask;
	/* Ring sizes (constant, power of 2) */
	u32			sq_ring_entries, cq_ring_entries;
	/*
	 * Number of invalid entries dropped by the kernel due to
	 * invalid index stored in array
	 *
	 * Written by the kernel, shouldn't be modified by the
	 * application (i.e. get number of "new events" by comparing to
	 * cached value).
	 *
	 * After a new SQ head value was read by the application this
	 * counter includes all submissions that were dropped reaching
	 * the new SQ head (and possibly more).
	 */
	u32			sq_dropped;
	/*
	 * Runtime SQ flags
	 *
	 * Written by the kernel, shouldn't be modified by the
	 * application.
	 *
	 * The application needs a full memory barrier before checking
	 * for IORING_SQ_NEED_WAKEUP after updating the sq tail.
	 */
	atomic_t		sq_flags;
	/*
	 * Runtime CQ flags
	 *
	 * Written by the application, shouldn't be modified by the
	 * kernel.
	 */
	u32			cq_flags;
	/*
	 * Number of completion events lost because the queue was full;
	 * this should be avoided by the application by making sure
	 * there are not more requests pending than there is space in
	 * the completion queue.
	 *
	 * Written by the kernel, shouldn't be modified by the
	 * application (i.e. get number of "new events" by comparing to
	 * cached value).
	 *
	 * As completion events come in out of order this counter is not
	 * ordered with any other data.
	 */
	u32			cq_overflow;
	/*
	 * Ring buffer of completion events.
	 *
	 * The kernel writes completion events fresh every time they are
	 * produced, so the application is allowed to modify pending
	 * entries.
	 */
	struct io_uring_cqe	cqes[] ____cacheline_aligned_in_smp;
};
/* …（同文件无关代码省略）… */
struct io_bpf_filters {
	refcount_t refs;	/* ref for ->bpf_filters */
	spinlock_t lock;	/* protects ->bpf_filters modifications */
	struct io_bpf_filter __rcu **filters;
	struct rcu_head rcu_head;
};
/* …（同文件无关代码省略）… */
struct io_restriction {
	DECLARE_BITMAP(register_op, IORING_REGISTER_LAST);
	DECLARE_BITMAP(sqe_op, IORING_OP_LAST);
	struct io_bpf_filters *bpf_filters;
	/* ->bpf_filters needs COW on modification */
	bool bpf_filters_cow;
	u8 sqe_flags_allowed;
	u8 sqe_flags_required;
	/* IORING_OP_* restrictions exist */
	bool op_registered;
	/* IORING_REGISTER_* restrictions exist */
	bool reg_registered;
};
/* …（同文件无关代码省略）… */
struct io_submit_link {
	struct io_kiocb		*head;
	struct io_kiocb		*last;
};
/* …（同文件无关代码省略）… */
struct io_submit_state {
	/* inline/task_work completion list, under ->uring_lock */
	struct io_wq_work_node	free_list;
	/* batch completion logic */
	struct io_wq_work_list	compl_reqs;
	struct io_submit_link	link;

	bool			plug_started;
	bool			need_plug;
	bool			cq_flush;
	unsigned short		submit_nr;
	struct blk_plug		plug;
};
/* …（同文件无关代码省略）… */
struct io_alloc_cache {
	void			**entries;
	unsigned int		nr_cached;
	unsigned int		max_cached;
	unsigned int		elem_size;
	unsigned int		init_clear;
};
/* …（同文件无关代码省略）… */
struct iou_ctx {};
/* …（同文件无关代码省略）… */
struct io_ring_ctx {
	/* const or read-mostly hot data */
	struct {
		/* ring setup flags */
		unsigned int		flags;
		/* internal state flags IO_RING_F_* flags , mostly read-only */
		unsigned int		int_flags;

		struct task_struct	*submitter_task;
		struct io_rings		*rings;
		/* cache of ->restrictions.bpf_filters->filters */
		struct io_bpf_filter __rcu	**bpf_filters;
		struct percpu_ref	refs;

		clockid_t		clockid;
		enum tk_offsets		clock_offset;

		enum task_work_notify_mode	notify_method;
		unsigned			sq_thread_idle;
	} ____cacheline_aligned_in_smp;

	/* submission data */
	struct {
		struct mutex		uring_lock;

		/*
		 * Ring buffer of indices into array of io_uring_sqe, which is
		 * mmapped by the application using the IORING_OFF_SQES offset.
		 *
		 * This indirection could e.g. be used to assign fixed
		 * io_uring_sqe entries to operations and only submit them to
		 * the queue when needed.
		 *
		 * The kernel modifies neither the indices array nor the entries
		 * array.
		 */
		u32			*sq_array;
		struct io_uring_sqe	*sq_sqes;
		unsigned		cached_sq_head;
		unsigned		sq_entries;

		/*
		 * Fixed resources fast path, should be accessed only under
		 * uring_lock, and updated through io_uring_register(2)
		 */
		atomic_t		cancel_seq;

		/*
		 * ->iopoll_list is protected by the ctx->uring_lock for
		 * io_uring instances that don't use IORING_SETUP_SQPOLL.
		 * For SQPOLL, only the single threaded io_sq_thread() will
		 * manipulate the list, hence no extra locking is needed there.
		 */
		bool			poll_multi_queue;
		struct list_head	iopoll_list;

		/*
		 * Consumer cursor for ->work_list, protected by ->uring_lock.
		 * Deliberately kept away from the producer side of the queue,
		 * as it's written for every popped entry, and the producer
		 * cacheline is contended enough as it is.
		 */
		struct llist_node	*work_head;

		struct io_file_table	file_table;
		struct io_rsrc_data	buf_table;
		struct io_alloc_cache	node_cache;
		struct io_alloc_cache	imu_cache;

		struct io_submit_state	submit_state;

		/*
		 * Modifications are protected by ->uring_lock and ->mmap_lock.
		 * The buffer list's io mapped region should be stable once
		 * published.
		 */
		struct xarray		io_bl_xa;

		struct io_hash_table	cancel_table;
		struct io_alloc_cache	apoll_cache;
		struct io_alloc_cache	netmsg_cache;
		struct io_alloc_cache	rw_cache;
		struct io_alloc_cache	cmd_cache;

		int (*loop_step)(struct iou_ctx *,
				 struct iou_loop_params *);

		/*
		 * Any cancelable uring_cmd is added to this list in
		 * ->uring_cmd() by io_uring_cmd_insert_cancelable()
		 */
		struct hlist_head	cancelable_uring_cmd;
		/*
		 * For Hybrid IOPOLL, runtime in hybrid polling, without
		 * scheduling time
		 */
		u64					hybrid_poll_time;
	} ____cacheline_aligned_in_smp;

	struct {
		/*
		 * We cache a range of free CQEs we can use, once exhausted it
		 * should go through a slower range setup, see __io_get_cqe()
		 */
		struct io_uring_cqe	*cqe_cached;
		struct io_uring_cqe	*cqe_sentinel;

		unsigned		cached_cq_tail;
		unsigned		cq_entries;
		struct io_ev_fd	__rcu	*io_ev_fd;

		void			*cq_wait_arg;
		size_t			cq_wait_size;
	} ____cacheline_aligned_in_smp;

	/*
	 * task_work and async notification delivery cacheline. Expected to
	 * regularly bounce b/w CPUs.
	 */
	struct {
		struct io_rings	__rcu	*rings_rcu;
		struct mpscq		work_list;
		unsigned long		check_cq;
		atomic_t		cq_wait_nr;
		atomic_t		cq_timeouts;
		struct wait_queue_head	cq_wait;
	} ____cacheline_aligned_in_smp;

	/* timeouts */
	struct {
		raw_spinlock_t		timeout_lock;
		struct list_head	timeout_list;
		struct list_head	ltimeout_list;
		unsigned		cq_last_tm_flush;
	} ____cacheline_aligned_in_smp;

	spinlock_t		completion_lock;

	struct list_head	cq_overflow_list;

	struct hlist_head	waitid_list;

#ifdef CONFIG_FUTEX
	struct hlist_head	futex_list;
	struct io_alloc_cache	futex_cache;
#endif

	const struct cred	*sq_creds;	/* cred used for __io_sq_thread() */
	struct io_sq_data	*sq_data;	/* if using sq thread polling */

	struct wait_queue_head	sqo_sq_wait;
	struct list_head	sqd_list;

	unsigned int		file_alloc_start;
	unsigned int		file_alloc_end;

	/* Keep this last, we don't need it for the fast path */
	struct wait_queue_head		poll_wq;
	struct io_restriction		restrictions;

	/* Stores zcrx object pointers of type struct io_zcrx_ifq */
	struct xarray			zcrx_ctxs;

	/* Used for accounting references on pages in registered buffers */
	struct xarray		hpage_acct;

	u32			pers_next;
	struct xarray		personalities;

	/* hashed buffered write serialization */
	struct io_wq_hash		*hash_map;

	/* Only used for accounting purposes */
	struct user_struct		*user;
	struct mm_struct		*mm_account;

	/*
	 * List of tctx nodes for this ctx, protected by tctx_lock. For
	 * cancelation purposes, nests under uring_lock.
	 */
	struct list_head		tctx_list;
	struct mutex			tctx_lock;

	/* ctx exit and cancelation */
	struct work_struct		exit_work;
	/* the ctx is freed after a grace period, see io_ring_exit_work() */
	struct rcu_work			free_rwork;
	struct completion		ref_comp;

	/* io-wq management, e.g. thread count */
	u32				iowq_limits[2];

	struct callback_head		poll_wq_task_work;
	/* deferred ->poll_wq wake up for local task_work */
	struct rcu_head			poll_wq_rcu;
	atomic_t			poll_wq_rcu_pending;
	struct list_head		defer_list;
	unsigned			nr_drained;
	/* drain request dispatched from ->defer_list, until it completes */
	struct io_kiocb			*drain_req;

	/* protected by ->completion_lock */
	unsigned			nr_req_allocated;
	/* pending SEND_ZC notifications, protected by ->uring_lock */
	unsigned			nr_notifs;

#ifdef CONFIG_NET_RX_BUSY_POLL
	struct list_head	napi_list;	/* track busy poll napi_id */
	spinlock_t		napi_lock;	/* napi_list lock */

	/* napi busy poll default timeout */
	ktime_t			napi_busy_poll_dt;
	bool			napi_prefer_busy_poll;
	u8			napi_track_mode;

	DECLARE_HASHTABLE(napi_ht, 4);
#endif

	struct io_uring_bpf_ops		*bpf_ops;

	/*
	 * Protection for resize vs mmap races - both the mmap and resize
	 * side will need to grab this lock, to prevent either side from
	 * being run concurrently with the other.
	 */
	struct mutex			mmap_lock;

	struct io_mapped_region		sq_region;
	struct io_mapped_region		ring_region;
	/* used for optimised request parameter and wait argument passing  */
	struct io_mapped_region		param_region;

	struct kcov_common_handle_id	kcov_handle;
};
/* …（同文件无关代码省略）… */
typedef u64 __bitwise io_req_flags_t;
/* …（同文件无关代码省略）… */
struct io_cqe {
	__u64	user_data;
	__s32	res;
	/* fd initially, then cflags for completion */
	union {
		__u32	flags;
		int	fd;
	};
};
/* …（同文件无关代码省略）… */
struct io_cmd_data {
	struct file		*file;
	/* each command gets 56 bytes of data */
	__u8			data[56];
};
/* …（同文件无关代码省略）… */
struct io_kiocb {
	union {
		/*
		 * NOTE! Each of the io_kiocb union members has the file pointer
		 * as the first entry in their struct definition. So you can
		 * access the file pointer through any of the sub-structs,
		 * or directly as just 'file' in this struct.
		 */
		struct file		*file;
		struct io_cmd_data	cmd;
	};

	u8				opcode;
	/* polled IO has completed */
	u8				iopoll_completed;
	/*
	 * Can be either a fixed buffer index, or used with provided buffers.
	 * For the latter, it points to the selected buffer ID.
	 */
	u16				buf_index;

	/* REQ_F_* flags */
	io_req_flags_t			flags;

	struct io_cqe			cqe;

	struct io_ring_ctx		*ctx;
	struct io_uring_task		*tctx;

	union {
		/* stores selected buf, valid IFF REQ_F_BUFFER_SELECTED is set */
		struct io_buffer	*kbuf;

		struct io_rsrc_node	*buf_node;
	};

	union {
		/* used by request caches, completion batching and iopoll */
		struct io_wq_work_node	comp_list;
		/* cache ->apoll->events */
		__poll_t apoll_events;
	};

	struct io_rsrc_node		*file_node;

	atomic_t			refs;
	bool				cancel_seq_set;

	union {
		struct io_task_work	io_task_work;
		/* For IOPOLL setup queues, with hybrid polling */
		u64                     iopoll_start;
	};

	union {
		/*
		 * for polled requests, i.e. IORING_OP_POLL_ADD and async armed
		 * poll
		 */
		struct hlist_node	hash_node;
		/* IOPOLL completion handling */
		struct list_head	iopoll_node;
		/* for private io_kiocb freeing */
		struct rcu_head		rcu_head;
	};
	/* internal polling, see IORING_FEAT_FAST_POLL */
	struct async_poll		*apoll;
	/* opcode allocated if it needs to store data for async defer */
	void				*async_data;
	/* linked requests, IFF REQ_F_HARDLINK or REQ_F_LINK are set */
	atomic_t			poll_refs;
	struct io_kiocb			*link;
	/* custom credentials, valid IFF REQ_F_CREDS is set */
	const struct cred		*creds;
	struct io_wq_work		work;
	struct dma_buf_io_map		*dmabuf_map;

	struct io_big_cqe {
		u64			extra1;
		u64			extra2;
	} big_cqe;
};
