#ifndef NGINX_HTTP_FP_H
#define NGINX_HTTP_FP_H

#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

// 组合得到ja3的原始字符串
int ngx_cal_http_ja3_data(ngx_connection_t *c);
// 对ja3字符串进行md5计算
int ngx_cal_http_ja3_fp(ngx_connection_t *c);

// ja4指纹由head_cipher_hash(ext)三部分组成
int ngx_cal_http_ja4_fp(ngx_connection_t *c);

// h2指纹
int ngx_cal_http2_fp(ngx_connection_t *c, ngx_http_v2_connection_t *h2c);


#endif