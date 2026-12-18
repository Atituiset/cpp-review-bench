// AUTO-DRAFT from nginx/nginx PR #1582
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdint.h>

typedef struct {
    uint32_t                            hash;
    ngx_str_t                          *server;
} ngx_http_upstream_chash_point_t;
/* …（同文件无关代码省略）… */
typedef struct {
    ngx_uint_t                          number;
    ngx_http_upstream_chash_point_t     point[1];
} ngx_http_upstream_chash_points_t;
/* …（同文件无关代码省略）… */
    }

    peers = us->peer.data;
    npoints = peers->total_weight * 160;

    size = sizeof(ngx_http_upstream_chash_points_t)
