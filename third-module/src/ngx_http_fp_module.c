#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

#include "ngx_http_fp.h"

static ngx_int_t ngx_http_fp_init(ngx_conf_t *cf);
static ngx_int_t ngx_http_ja3_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data);
static ngx_int_t ngx_http_ja4_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data);
static ngx_int_t ngx_http_h2_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data);

static ngx_http_module_t ngx_http_fp_module_ctx = {
    ngx_http_fp_init,
    NULL,                           
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

ngx_module_t ngx_http_fp_module = {
    NGX_MODULE_V1,
    &ngx_http_fp_module_ctx,
    NULL,
    NGX_HTTP_MODULE,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NGX_MODULE_V1_PADDING
};

static ngx_http_variable_t ngx_http_fp_var_list[] = {
    {
        ngx_string("ja3_fp"),
        NULL,
        ngx_http_ja3_fp,
        0,
        NGX_HTTP_VAR_NOCACHEABLE,
        0
    },
    {
        ngx_string("ja4_fp"),
        NULL,
        ngx_http_ja4_fp,
        0,
        NGX_HTTP_VAR_NOCACHEABLE,
        0
    },
    {
        ngx_string("h2_fp"),
        NULL,
        ngx_http_h2_fp,
        0,
        NGX_HTTP_VAR_NOCACHEABLE,
        0
    }
};

static ngx_int_t ngx_http_fp_init(ngx_conf_t *cf) {
    ngx_http_variable_t  *var, *v;

    for (v = ngx_http_fp_var_list; v->name.len; v++) {

        var = ngx_http_add_variable(cf, &v->name, v->flags);
        if (var == NULL) {
            return NGX_ERROR;
        }
        var->get_handler = v->get_handler;
        var->data = v->data;
    }

    return NGX_OK;
}

// 计算ja3指纹
static ngx_int_t ngx_http_ja3_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data) {
    v->not_found = 1;

    if (r->connection->ssl == NULL) {
        return NGX_OK;
    }

    if (r->connection->ssl->jafp_valid != 1) {
        return NGX_ERROR;
    }

    // 组合原始数据
    if (ngx_cal_http_ja3_data(r->connection) != NGX_OK) {
        return NGX_ERROR;
    }

    // md5哈希
    if (ngx_cal_http_ja3_fp(r->connection) != NGX_OK) {
        return NGX_ERROR;
    }

    v->data = r->connection->ssl->ja3_fp.data;
    v->len = r->connection->ssl->ja3_fp.len;
    v->not_found = 0;

    return NGX_OK;
}

static ngx_int_t ngx_http_ja4_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data) {
    v->not_found = 1;

    if (r->connection->ssl == NULL) {
        return NGX_OK;
    }

    if (r->connection->ssl->jafp_valid != 1) {
        return NGX_ERROR;
    }

    // 计算ja4_fp
    if (ngx_cal_http_ja4_fp(r->connection) != NGX_OK) {
        return NGX_ERROR;
    }

    v->data = r->connection->ssl->ja4_fp.data;
    v->len = r->connection->ssl->ja4_fp.len;
    v->not_found = 0;

    return NGX_OK;
}

// 计算h2指纹
static ngx_int_t ngx_http_h2_fp(ngx_http_request_t *r, ngx_http_variable_value_t *v, uintptr_t data) {
    v->not_found = 1;

    if (r->stream == NULL) {
        return NGX_OK;
    }

    if (ngx_cal_http2_fp(r->connection, r->stream->connection) != NGX_OK) {
        return NGX_ERROR;
    }

    v->data = r->stream->connection->fp_str.data;
    v->len = r->stream->connection->fp_str.len;
    v->not_found = 0;

    return NGX_OK;
}