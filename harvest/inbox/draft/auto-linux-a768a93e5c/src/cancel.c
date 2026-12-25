// AUTO-DRAFT from torvalds/linux PR #902b6b938e50b59e47d86d701f9ad36f24d57a48
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
bool io_cancel_req_match(struct io_kiocb *req, struct io_cancel_data *cd)
{
	bool match_user_data = cd->flags & IORING_ASYNC_CANCEL_USERDATA;

	if (req->ctx != cd->ctx)
		return false;

	if (!(cd->flags & (IORING_ASYNC_CANCEL_FD | IORING_ASYNC_CANCEL_OP)))
		match_user_data = true;

	if (cd->flags & IORING_ASYNC_CANCEL_ANY)
		goto check_seq;
	if (cd->flags & IORING_ASYNC_CANCEL_FD) {
		if (req->file != cd->file)
			return false;
	}
	if (cd->flags & IORING_ASYNC_CANCEL_OP) {
		if (req->opcode != cd->opcode)
			return false;
	}
	if (match_user_data && req->cqe.user_data != cd->data)
		return false;
	if (cd->flags & IORING_ASYNC_CANCEL_ALL) {
check_seq:
		if (io_cancel_match_sequence(req, cd->seq))
			return false;
	}

	return true;
}
/* …（同文件无关代码省略）… */
static bool io_cancel_cb(struct io_wq_work *work, void *data)
{
	struct io_kiocb *req = container_of(work, struct io_kiocb, work);
	struct io_cancel_data *cd = data;

	if (!io_cancel_req_match(req, cd))
		return false;
	/*
	 * Pending work is gone once it has matched. Work that is running may
	 * park the request where the same cancellation looks next. Don't make
	 * it skip the request as one that it has dealt with.
	 */
	if (cd->flags & (IORING_ASYNC_CANCEL_ALL | IORING_ASYNC_CANCEL_ANY))
		req->cancel_seq_set = false;
	return true;
}
/* …（同文件无关代码省略）… */
static int io_async_cancel_one(struct io_uring_task *tctx,
			       struct io_cancel_data *cd)
{
	enum io_wq_cancel cancel_ret;
	int ret = 0;
	bool all;

	if (!tctx || !tctx->io_wq)
		return -ENOENT;

	all = cd->flags & (IORING_ASYNC_CANCEL_ALL|IORING_ASYNC_CANCEL_ANY);
	cancel_ret = io_wq_cancel_cb(tctx->io_wq, io_cancel_cb, cd, all);
	switch (cancel_ret) {
	case IO_WQ_CANCEL_OK:
		ret = 0;
		break;
	case IO_WQ_CANCEL_RUNNING:
		ret = -EALREADY;
		break;
	case IO_WQ_CANCEL_NOTFOUND:
		ret = -ENOENT;
		break;
	}

	return ret;
}
/* …（同文件无关代码省略）… */
int io_try_cancel(struct io_uring_task *tctx, struct io_cancel_data *cd,
		  unsigned issue_flags)
{
	struct io_ring_ctx *ctx = cd->ctx;
	int ret;

	WARN_ON_ONCE(!io_wq_current_is_worker() && tctx != current->io_uring);

	ret = io_async_cancel_one(tctx, cd);
	/*
	 * Fall-through even for -EALREADY, as we may have poll armed
	 * that need unarming.
	 */
	if (!ret)
		return 0;
	if (ret == -EALREADY)
		cd->running = true;

	ret = io_poll_cancel(ctx, cd, issue_flags);
	if (ret != -ENOENT)
		return ret;

	ret = io_waitid_cancel(ctx, cd, issue_flags);
	if (ret != -ENOENT)
		return ret;

	ret = io_futex_cancel(ctx, cd, issue_flags);
	if (ret != -ENOENT)
		return ret;

	spin_lock(&ctx->completion_lock);
	if (!(cd->flags & IORING_ASYNC_CANCEL_FD))
		ret = io_timeout_cancel(ctx, cd);
	spin_unlock(&ctx->completion_lock);
	return ret;
}
/* …（同文件无关代码省略）… */
static int __io_async_cancel(struct io_cancel_data *cd,
			     struct io_uring_task *tctx,
			     unsigned int issue_flags)
{
	bool all = cd->flags & (IORING_ASYNC_CANCEL_ALL|IORING_ASYNC_CANCEL_ANY);
	struct io_ring_ctx *ctx = cd->ctx;
	struct io_tctx_node *node;
	int ret, nr = 0;

	cd->running = false;
	do {
		ret = io_try_cancel(tctx, cd, issue_flags);
		if (ret == -ENOENT)
			break;
		if (!all)
			return ret;
		/* poll, futex and waitid return how many they cancelled */
		nr += max(ret, 1);
	} while (1);

	/* slow path, try all io-wq's */
	__set_current_state(TASK_RUNNING);
	io_ring_submit_lock(ctx, issue_flags);
	mutex_lock(&ctx->tctx_lock);
	ret = -ENOENT;
	list_for_each_entry(node, &ctx->tctx_list, ctx_node) {
		/* has been done above, don't count what is running there */
		if (all && node->task->io_uring == tctx)
			continue;
		ret = io_async_cancel_one(node->task->io_uring, cd);
		if (ret != -ENOENT) {
			if (!all)
				break;
			nr++;
		}
	}
	mutex_unlock(&ctx->tctx_lock);
	io_ring_submit_unlock(ctx, issue_flags);
	if (all)
		return nr;
	/*
	 * The worker may be done with the work that was found running, and
	 * flagged, above. That isn't the same as not having found it.
	 */
	if (ret == -ENOENT && cd->running)
		ret = -EALREADY;
	return ret;
}
/* …（同文件无关代码省略）… */
	if (cd.flags & IORING_ASYNC_CANCEL_FD) {
		if (req->flags & REQ_F_FIXED_FILE ||
		    cd.flags & IORING_ASYNC_CANCEL_FD_FIXED) {
			req->flags |= REQ_F_FIXED_FILE;
			req->file = io_file_get_fixed(req, cancel->fd,
							issue_flags);
		} else {
/* …（同文件无关代码省略）… */

	ret = __io_async_cancel(&cd, tctx, issue_flags);
done:
	if (ret < 0)
		req_set_fail(req);
	io_req_set_res(req, ret, 0);
	return IOU_COMPLETE;
}
/* …（同文件无关代码省略）… */
static s64 tctx_inflight(struct io_uring_task *tctx, bool tracked)
{
	if (tracked)
		return atomic_read(&tctx->inflight_tracked);
	return percpu_counter_sum(&tctx->inflight);
}
/* …（同文件无关代码省略）… */
static bool io_task_group_exiting(void)
{
	return current->signal->flags & SIGNAL_GROUP_EXIT;
}
/* …（同文件无关代码省略）… */
static s64 tctx_inflight_exit(struct io_uring_task *tctx)
{
	struct io_tctx_node *node;
	unsigned long index;
	s64 inflight;

	inflight = tctx_inflight(tctx, false);
	xa_for_each(&tctx->xa, index, node) {
		/* unlocked read is fine, the caller re-evaluates until done */
		inflight -= data_race(node->ctx->nr_notifs);
		/* takes ->uring_lock, we hold nothing on the group exit path */
		inflight -= io_timeouts_armed(node->ctx, tctx);
	}
	return inflight;
}
/* …（同文件无关代码省略）… */
static bool io_tctx_cancel_done(struct io_uring_task *tctx, bool cancel_all,
				bool group_exit)
{
	if (cancel_all)
		return !tctx_inflight(tctx, false);
	if (tctx_inflight(tctx, true))
		return false;
	return !group_exit || tctx_inflight_exit(tctx) <= 0;
}
/* …（同文件无关代码省略）… */
	 * thread.
	 */
	group_exit = !cancel_all && io_task_group_exiting();
	if (cancel_all)
		flags = IO_CANCEL_ALL;
	else if (group_exit)
/* …（同文件无关代码省略）… */
		unsigned int state;

		io_uring_drop_tctx_refs(current);
		if (io_tctx_cancel_done(tctx, cancel_all, group_exit))
			break;

		/* read completions before cancelations */
		inflight = tctx_inflight(tctx, false);

		if (!sqd) {
			xa_f
