// AUTO-DRAFT from torvalds/linux PR #902b6b938e50b59e47d86d701f9ad36f24d57a48
#include <linux/xarray.h>
#include <uapi/linux/io_uring.h>
  // <<< BUG ANCHOR
static inline void req_set_fail(struct io_kiocb *req)
{
	req->flags |= REQ_F_FAIL;
	if (req->flags & REQ_F_CQE_SKIP) {
		req->flags &= ~REQ_F_CQE_SKIP;
		req->flags |= REQ_F_SKIP_LINK_CQES;
	}
}

static inline void io_req_set_res(struct io_kiocb *req, s32 res, u32 cflags)
{
	req->cqe.res = res;
	req->cqe.flags = cflags;
}
