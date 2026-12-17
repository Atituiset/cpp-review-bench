// AUTO-DRAFT from postgres/postgres PR #7818c625755c71650a701fab3cd5c9334cedf5f5
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
	EVP_MAC    *mac;
	EVP_MAC_CTX *hmacctx;
#else
	HMAC_CTX   *hmacctx;
#endif
/* …（同文件无关代码省略）… */
	int			status = 0;
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
	const char *digest = NULL;
	OSSL_PARAM	params[2];
#endif

	if (ctx == NULL)
/* …（同文件无关代码省略）… */
			break;
	}

	params[0] = OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_DIGEST,
												 unconstify(char *, digest), 0);
	params[1] = OSSL_PARAM_construct_end();

	status = EVP_MAC_init(ctx->hmacctx, key, len, params);
#else
	switch (ctx->type)
	{
/* …（同文件无关代码省略）… */
		return -1;
	}

	return 0;
}
