// AUTO-DRAFT from torvalds/linux PR #15e8f9651c2027eaee7a0db01a8a219876f47287
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
struct gds_subvector {
	u8	length;
	u8	key;
} __attribute__((packed));
/* …（同文件无关代码省略）… */
struct gds_vector {
	u16	length;
	u16	gds_id;
} __attribute__((packed));
/* …（同文件无关代码省略）… */
	(machine_is_vm()) ? ASCEBC(str, nr) : ASCEBC_500(str, nr);
}

static inline struct gds_vector *
sclp_find_gds_vector(void *start, void *end, u16 id)
{
	struct gds_vector *v;

	for (v = start; (void *) v < end; v = (void *) v + v->length)
		if (v->gds_id == id)
			return v;
	return NULL;
}

static inline struct gds_subvector *
sclp_find_gds_subvector(void *start, void *end, u8 key)
{
	struct gds_subvector *sv;

	for (sv = start; (void *) sv < end; sv = (void *) sv + sv->length)
		if (sv->key == key)
			return sv;
	return NULL;
}
