# auto-nginx-e95c8f5863

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | nginx/nginx |
| 源 PR | [#1575](https://github.com/nginx/nginx/pull/1575) |
| 许可证 | BSD-2-Clause |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 48（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1575 (https://github.com/nginx/nginx/pull/1575)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 712；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 1575 Image filter: PNG dimensions parsing and image_filter_max_pixels :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -57,6 +57,7 @@ typedef struct {
     ngx_http_complex_value_t    *shcv;
 
     size_t                       buffer_size;
+    ngx_uint_t                   max_pixels;
 } ngx_http_image_filter_conf_t;
 
 
@@ -170,6 +171,13 @@ static ngx_command_t  ngx_http_image_filter_commands[] = {
       offsetof(ngx_http_image_filter_conf_t, buffer_size),
       NULL },
 
+    { ngx_string("image_filter_max_pixels"),
+      NGX_HTTP_MAIN_CONF|NGX_HTTP_SRV_CONF|NGX_HTTP_LOC_CONF|NGX_CONF_TAKE1,
+      ngx_conf_set_num_slot,
+      NGX_HTTP_LOC_CONF_OFFSET,
+      offsetof(ngx_http_image_filter_conf_t, max_pixels),
+      NULL },
+
       ngx_null_command
 };
 
@@ -691,6 +699,12 @@ ngx_http_image_size(ngx_http_request_t *r, ngx_http_image_filter_ctx_t *ctx)
 
                 p++;
 
+                if (*p <= 0x01 || (*p >= 0xd0 && *p <= 0xd9)) {
+                    /* stuffed zero byte or a marker without parameters */
+                    p++;
+                    continue;
+                }
+
                 if ((*p == 0xc0 || *p == 0xc1 || *p == 0xc2 || *p == 0xc3
                      || *p == 0xc9 || *p == 0xca || *p == 0xcb)
                     && (width == 0 || height == 0))
@@ -709,7 +723,7 @@ ngx_http_image_size(ngx_http_request_t *r, ngx_http_image_filter_ctx_t *ctx)
                     app += len;
                 }
 
-                p += len;
+                p += len + 1;
 
                 continue;
             }
@@ -747,8 +761,14 @@ ngx_http_image_size(ngx_http_request_t *r, ngx_http_image_filter_ctx_t *ctx)
             return NGX_DECLINED;
         }
 
-        width = p[18] * 256 + p[19];
-        height = p[22] * 256 + p[23];
+        if (p[12] != 'I' || p[13] != 'H' || p[14] != 'D' || p[15] != 'R') {
+            return NGX_DECLINED;
+        }
+
+        width = ((ngx_uint_t) p[16] << 24) | (p[17] << 16)
+                | (p[18] << 8) | p[19];
+        height = ((ngx_uint_t) p[20] << 24) | (p[21] << 16)
+                 | (p[22] << 8) | p[23];
 
         break;
 
@@ -830,6 +850,24 @@ ngx_http_image_resize(ngx_http_request_t *r, ngx_http_image_filter_ctx_t *ctx)
     ngx_pool_cleanup_t            *cln;
     ngx_http_image_filter_conf_t  *conf;
 
+    conf = ngx_http_get_module_loc_conf(r, ngx_http_image_filter_module);
+
+    if (conf->max_pixels) {
+
+        if (ctx->width == 0 || ctx->height == 0) {
+            ngx_log_error(NGX_LOG_ERR, r->connection->log, 0,
+                          "image filter: unknown image size");
+            return NULL;
+        }
+
+        if (ctx->width > conf->max_pixels / ctx->height) {
+            ngx_log_error(NGX_LOG_ERR, r->connection->log, 0,
+                          "image filter: too big image: %ui x %ui",
+                          ctx->width, ctx->height);
+            return NULL;
+        }
+    }
+
     src = ngx_http_image_source(r, ctx);
 
     if (src == NULL) {
@@ -839,8 +877,6 @@ ngx_http_image_resize(ngx_http_request_t *r, ngx_http_image_filter_ctx_t *ctx)
     sx = gdImageSX(src);
     sy = gdImageSY(src);
 
-    conf = ngx_http_get_module_loc_conf(r, ngx_http_image_filter_module);
-
     if (!ctx->force
         && ctx->angle == 0
         && (ngx_uint_t) sx <= ctx->max_width
@@ -1303,6 +1339,7 @@ ngx_http_image_filter_create_conf(ngx_conf_t *cf)
     conf->transparency = NGX_CONF_UNSET;
     conf->interlace = NGX_CONF_UNSET;
     conf->buffer_size = NGX_CONF_UNSET_SIZE;
+    conf->max_pixels = NGX_CONF_UNSET_UINT;
 
     return conf;
 }
@@ -1365,6 +1402,8 @@ ngx_http_image_filter_merge_conf(ngx_conf_t *cf, void *parent, void *child)
     ngx_conf_merge_size_value(conf->buffer_size, prev->buffer_size,
                               1 * 1024 * 1024);
 
+    ngx_conf_merge_uint_value(conf->max_pixels, prev->max_pixels, 0);
+
     return NGX_CONF_OK;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`gdImageCreateFromGifPtr`
- 外部函数：`gdImageCreateFromJpegPtr`
- 外部函数：`gdImageCreateFromPngPtr`
- 外部函数：`gdImageCreateFromWebpPtr`
- 外部函数：`gdImageSX`
- 外部函数：`gdImageSY`
- 外部函数：`ngx_conf_merge_size_value`
- 外部函数：`ngx_http_get_module_loc_conf`
- 外部函数：`ngx_http_image_source`
- 外部函数：`ngx_log_error`
- 外部函数：`offsetof`
- 大写宏：`NGX_CONF_OK`
- 大写宏：`NGX_CONF_UNSET`
- 大写宏：`NGX_CONF_UNSET_SIZE`
- 大写宏：`NGX_DECLINED`
- 大写宏：`NGX_HAVE_GD_WEBP`
- 大写宏：`NGX_LOG_ERR`
- 大写宏：`NULL`
- 外部类型：`WebP`
- 外部类型：`ngx_flag_t`
- 外部类型：`ngx_http_complex_value_t`
- 外部类型：`ngx_http_image_filter_conf_t`
- 外部类型：`ngx_http_image_filter_ctx_t`
- 外部类型：`ngx_http_request_t`
- 外部类型：`ngx_pool_cleanup_t`
- 外部类型：`ngx_uint_t`
- 外部类型：`size_t`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-nginx-e95c8f5863` → 本草稿移入 `cases/defect/auto-nginx-e95c8f5863/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
