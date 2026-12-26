// AUTO-DRAFT from nginx/nginx PR #1877
        clcf = ngx_http_get_module_loc_conf(r, ngx_http_core_module);
  // <<< BUG ANCHOR
        if (r->headers_out.content_length_n != -1) {
            len = r->headers_out.content_length_n;

            if (len > clcf->subrequest_output_buffer_size) {
                ngx_log_error(NGX_LOG_ERR, c->log, 0,
                              "too big subrequest response: %uz", len);
                return NGX_ERROR;
            }

        } else {
            len = clcf->subrequest_output_buffer_size;
        }
