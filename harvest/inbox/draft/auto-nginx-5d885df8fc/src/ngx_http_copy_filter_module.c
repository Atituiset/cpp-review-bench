// AUTO-DRAFT from nginx/nginx PR #2127
        c->write->handler(c->write);

    } else {
        r->write_event_handler(r);
        ngx_http_run_posted_requests(c);
    }
