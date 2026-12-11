// AUTO-DRAFT from torvalds/linux PR #f6e920828dab9ea0fedd8ed91cd9a1d22c68e10a
	IOU_REGION_SQ,
};

struct io_uring_bpf_ops {
	int (*loop_step)(struct iou_ctx *, struct iou_loop_params *lp);

	__u32 ring_fd;
	void *priv;
};

#ifdef CONFIG_IO_URING_BPF_OPS
