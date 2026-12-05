// AUTO-DRAFT from postgres/postgres PR #a775ff711a0ce9efaa405f9a7d92c6f49d3413f8
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
char	   *SSLCipherSuites = NULL;
char	   *SSLCipherList = NULL;

/* GUC variable for default ECDH curve. */
char	   *SSLECDHCurve;

/* GUC variable: if false, prefer client ciphers */
bool		SSLPreferServerCiphers;
