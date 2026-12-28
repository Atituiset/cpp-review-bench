// AUTO-DRAFT from nginx/nginx PR #1582
                ngx_http_upstream_copy_round_robin_sid(peer, template);
#endif

                (*peers->config)++;

                *peerp = peer;
/* …（同文件无关代码省略）… */
        ngx_http_upstream_copy_round_robin_sid(peer, template);
#endif

        *peerp = peer;
        peerp = &peer->next;
