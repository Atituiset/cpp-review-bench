// AUTO-DRAFT from torvalds/linux PR #591bf4d52209be4dec32fcbc573f2467e21adde5
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define dprintk(q, level, fmt, arg...)					\
	do {								\
		if (debug >= level)					\
			pr_info("[%s] %s: " fmt, (q)->name, __func__,	\
				## arg);				\
	} while (0)
/* …（同文件无关代码省略）… */
#define log_memop(vb, op)						\
	dprintk((vb)->vb2_queue, 2, "call_memop(%d, %s)%s\n",		\
		(vb)->index, #op,					\
		(vb)->vb2_queue->mem_ops->op ? "" : " (nop)")
/* …（同文件无关代码省略）… */
#define call_ptr_memop(op, vb, args...)					\
({									\
	struct vb2_queue *_q = (vb)->vb2_queue;				\
	void *ptr;							\
									\
	log_memop(vb, op);						\
	ptr = _q->mem_ops->op ? _q->mem_ops->op(vb, args) : NULL;	\
	if (!IS_ERR_OR_NULL(ptr))					\
		(vb)->cnt_mem_ ## op++;					\
	ptr;								\
})
/* …（同文件无关代码省略）… */
		}

		for (plane = 0; plane < vb->num_planes; ++plane) {
			/*
			 * This is an optimization to reduce dma_buf attachment/mapping.
			 * When the same dma_buf is used for multiple planes, there is no need
/* …（同文件无关代码省略）… */
					vb->planes[plane].dbuf_duplicated = true;
					vb->planes[plane].dbuf = vb->planes[i].dbuf;
					vb->planes[plane].mem_priv = vb->planes[i].mem_priv;
					break;
				}
			}

			if (vb->planes[plane].dbuf_duplicated)
				continue;

			/* Acquire each plane's memory */
			mem_priv = call_ptr_memop(attach_dmabuf,
						  vb,
						  q->alloc_devs[plane] ? : q->dev,
						  planes[plane].dbuf,
						  planes[plane].length);
			if (IS_ERR(mem_priv)) {
				dprintk(q, 1, "failed to attach dmabuf\n");
				ret = PTR_ERR(mem_priv);
				goto err_put_vb2_buf;
			}

			vb->planes[plane].dbuf = planes[plane].dbuf;
			vb->planes[plane].mem_priv = mem_priv;

			/*
			 * This pins the buffer(s) with dma_buf_map_attachment()). It's done
/* …（同文件无关代码省略）… */
			if (ret) {
				dprintk(q, 1, "failed to map dmabuf for plane %d\n",
					plane);
				goto err_put_vb2_buf;
			}
			vb->planes[plane].dbuf_mapped = 1;
		}
