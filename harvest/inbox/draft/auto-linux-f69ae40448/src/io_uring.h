// AUTO-DRAFT from torvalds/linux PR #902b6b938e50b59e47d86d701f9ad36f24d57a48
	IORING_OP_PIPE,
	IORING_OP_NOP128,
	IORING_OP_URING_CMD128,
  // <<< BUG ANCHOR
	/* this goes last, obviously */
	IORING_OP_LAST,
/* …（同文件无关代码省略）… */
 */
#define IORING_FSYNC_DATASYNC	(1U << 0)

/*
 * sqe->timeout_flags
 *
/* …（同文件无关代码省略）… */

	/* a io_uring_napi_op value */
	__u8	opcode;
	__u8	pad[2];

	/*
	 * for IO_URING_NAPI_REGISTER_OP, it is a
