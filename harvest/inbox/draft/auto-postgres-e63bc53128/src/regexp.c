// AUTO-DRAFT from postgres/postgres PR #cb94cb4124c1284092b53564894cbf372787989d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <string.h>

					memcpy(r, p, mblen);
					r += mblen;
					afterescape = false;
				}
				else if (e && elen == mblen && memcmp(e, p, mblen) == 0)
				{
/* …（同文件无关代码省略）… */
					 */
					memcpy(r, p, mblen);
					r += mblen;
				}

				p += mblen;
