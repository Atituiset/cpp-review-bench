// AUTO-DRAFT from torvalds/linux PR #a881f0a88e12fc971c84ea699875540ecc3681e0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
#define Z_EROFS_SHORTLIVED_PAGE		(-1UL << 2)
/* …（同文件无关代码省略）… */
 */
static inline bool z_erofs_is_shortlived_page(struct page *page)
{
	return page->private == Z_EROFS_SHORTLIVED_PAGE;
}

static inline bool z_erofs_put_shortlivedpage(struct page **pagepool,
					      struct page *page)
{
	if (!z_erofs_is_shortlived_page(page))
		return false;
	erofs_pagepool_add(pagepool, page);
	return true;
}
