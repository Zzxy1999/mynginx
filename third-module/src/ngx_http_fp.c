#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>
#include <ngx_log.h>
#include <ngx_http_v2.h>
#include <ngx_md5.h>
#include <openssl/sha.h>

#include <ngx_http_fp.h>

// 参考https://www.rfc-editor.org/rfc/rfc8701.html
#define IS_GREASE_CODE(code) (((code)&0x0f0f) == 0x0a0a && ((code)&0xff) == ((code)>>8))

// 升序排序
static int ja4_uint16_compare(const void *a, const void *b) {
    uint16_t val_a = *(const uint16_t*)a;
    uint16_t val_b = *(const uint16_t*)b;
    return (val_a > val_b) - (val_a < val_b);
}

// uint16转换为4位十六进制字符串
static void ja4_uint16_to_hex4(uint16_t val, unsigned char *buf) {
    static const char hex_chars[] = "0123456789abcdef";
    buf[0] = hex_chars[(val >> 12) & 0xf];
    buf[1] = hex_chars[(val >> 8) & 0xf];
    buf[2] = hex_chars[(val >> 4) & 0xf];
    buf[3] = hex_chars[val & 0xf];
}

// 在dst处追加uint8的字符串表示，返回新的指针位置
static inline unsigned char *append_uint8(unsigned char* dst, uint8_t n) {
    if (n == 0) {
        *dst++ = '0';
        return dst;
    }
    
    // 计算位数
    uint8_t temp = n;
    int digits = 0;
    while (temp > 0) {
        digits++;
        temp /= 10;
    }
    
    // 从右到左填充数字
    dst += digits;
    unsigned char *end = dst;
    for (int i = 0; i < digits; i++) {
        *--dst = (n % 10) + '0';
        n /= 10;
    }
    
    return end;
}

// 在dst处追加uint16的字符串表示，返回新的指针位置
static inline unsigned char *append_uint16(unsigned char* dst, uint16_t n) {
    if (n == 0) {
        *dst++ = '0';
        return dst;
    }
    
    // 计算位数
    uint16_t temp = n;
    int digits = 0;
    while (temp > 0) {
        digits++;
        temp /= 10;
    }
    
    // 从右到左填充数字
    dst += digits;
    unsigned char *end = dst;
    for (int i = 0; i < digits; i++) {
        *--dst = (n % 10) + '0';
        n /= 10;
    }
    
    return end;
}

// 在dst处追加uint32的字符串表示，返回新的指针位置
static inline unsigned char *append_uint32(unsigned char* dst, uint32_t n) {
    if (n == 0) {
        *dst++ = '0';
        return dst;
    }
    
    // 计算位数
    uint32_t temp = n;
    int digits = 0;
    while (temp > 0) {
        digits++;
        temp /= 10;
    }
    
    // 从右到左填充数字
    dst += digits;
    unsigned char *end = dst;
    for (int i = 0; i < digits; i++) {
        *--dst = (n % 10) + '0';
        n /= 10;
    }
    
    return end;
}

// 组合ja3_data
int ngx_cal_http_ja3_data(ngx_connection_t *c) {
    u_char *ptr = NULL;
    size_t i = 0;
    uint16_t n;
    jafp_origin_data_t *data = NULL;

    if (c->ssl->jafp_valid != 1) {
        return NGX_ERROR;
    }

    data = &c->ssl->jafp_data;

    // 分配ja3_data的空间
    c->ssl->ja3_data.len = 3 +          // version
        1 + data->cipher_len / 2 * 6 +  // cipher
        1 + data->ext_len * 6 +         // ext
        1 + data->groups_len * 6 +      // groups
        1 + data->formats_len * 6;      // formats
    c->ssl->ja3_data.data = ngx_pnalloc(c->pool, c->ssl->ja3_data.len);
    if (c->ssl->ja3_data.data == NULL) {
        return NGX_ERROR;
    }
    ptr = c->ssl->ja3_data.data;

    // 1. version
    ptr = append_uint16(ptr, data->tls_version);
    *ptr++ = ',';

    // 2. cipher
    for (i = 0; i < data->cipher_len; i += 2) {
        n = ((uint16_t)(data->cipher_data[i]) << 8 | (uint16_t)(data->cipher_data[i + 1]));
        if (IS_GREASE_CODE(n)) {
            continue;
        }
        ptr = append_uint16(ptr, n);
        *ptr++ = '-';
    }
    // 逗号分隔
    if (data->cipher_len >= 2) {
        // 覆盖
        *(ptr-1) = ',';
    } else {
        // 追加
        *(ptr++) = ',';
    }

    // 3. ext
    for (i = 0; i < data->ext_len; i += 1) {
        n = data->ext_data[i];
        if (IS_GREASE_CODE(n)) {
            continue;
        }
        ptr = append_uint16(ptr, n);
        *ptr++ = '-';
    }
    if (data->ext_len >= 1) {
        // 覆盖
        *(ptr-1) = ',';
    } else {
        // 追加
        *(ptr++) = ',';
    }
    
    // 4. groups
    for (i = 2; i < data->groups_len; i += 2) {
        n = ((uint16_t)(data->groups[i]) << 8 | (uint16_t)(data->groups[i + 1]));
        if (IS_GREASE_CODE(n)) {
            continue;
        }
        ptr = append_uint16(ptr, n);
        *ptr++ = '-';
    }
    if (data->groups_len >= 2) {
        // 覆盖
        *(ptr-1) = ',';
    } else {
        // 追加
        *(ptr++) = ',';
    }

    // 5. formats
    for (i = 1; i < data->formats_len; i += 1) {
        n = (uint8_t)(data->formats[i]);
        ptr = append_uint8(ptr, n);
        *ptr++ = '-';
    }
    if (data->formats_len >= 1) {
        // 覆盖
        *(ptr-1) = 0;
    } else {
        // 追加
        *(ptr++) = 0;
    }
    
    c->ssl->ja3_data.len = ptr - c->ssl->ja3_data.data - 1;
    
    return NGX_OK;
}

// 计算h2_fp
int ngx_cal_http2_fp(ngx_connection_t *c, ngx_http_v2_connection_t *h2c) {
    unsigned char *pstr = NULL;
    unsigned short n = 0;
    size_t i;

    if (h2c->fp_str.len > 0) {
        return NGX_OK;
    }

    n = 4 + h2c->fp_settings.len * 3
        + 10 + h2c->fp_priorities.len * 2
        + h2c->fp_pseudoheaders.len * 2;

    h2c->fp_str.data = ngx_pnalloc(c->pool, n);
    if (h2c->fp_str.data == NULL) {
        /** Else we break a stream */
        return NGX_ERROR;
    }
    pstr = h2c->fp_str.data;

    /* setting */
    for (i = 0; i < h2c->fp_settings.len; i+=5) {
        pstr = append_uint8(pstr, h2c->fp_settings.data[i]);
        *pstr++ = ':';
        pstr = append_uint32(pstr, *(uint32_t*)(h2c->fp_settings.data+i+1));
        *pstr++ = ';';
    }
    *(pstr-1) = '|';

    /* windows update */
    pstr = append_uint32(pstr, h2c->fp_windowupdate);
    *pstr++ = '|';

    /* priorities */
    for (i = 0; i < h2c->fp_priorities.len; i+=4) {
        pstr = append_uint8(pstr, h2c->fp_priorities.data[i]);
        *pstr++ = ':';
        pstr = append_uint8(pstr, h2c->fp_priorities.data[i+1]);
        *pstr++ = ':';
        pstr = append_uint8(pstr, h2c->fp_priorities.data[i+2]);
        *pstr++ = ':';
        pstr = append_uint16(pstr, (uint16_t)h2c->fp_priorities.data[i+3]+1);
        *pstr++ = ',';
    }
    *(pstr-1) = '|';

    /* fp_pseudoheaders */
    for (i = 0; i < h2c->fp_pseudoheaders.len; i++) {
        *pstr++ = h2c->fp_pseudoheaders.data[i];
        *pstr++ = ',';
    }

    /* null terminator */
    *--pstr = 0;

    h2c->fp_str.len = pstr - h2c->fp_str.data;

    h2c->fp_fingerprinted = 1;

    return NGX_OK;
}

// ja3_fp的哈希计算
int ngx_cal_http_ja3_fp(ngx_connection_t *c) {
    ngx_md5_t ctx;
    u_char hash_buf[16];

    c->ssl->ja3_fp.len = 32;
    
    c->ssl->ja3_fp.data = ngx_pnalloc(c->pool, c->ssl->ja3_fp.len);
    if (c->ssl->ja3_fp.data == NULL) {
        c->ssl->ja3_fp.len = 0;
        return NGX_ERROR;
    }

    ngx_md5_init(&ctx);
    ngx_md5_update(&ctx, c->ssl->ja3_data.data, c->ssl->ja3_data.len);
    ngx_md5_final(hash_buf, &ctx);
    ngx_hex_dump(c->ssl->ja3_fp.data, hash_buf, 16);

    return NGX_OK;
}

// ja4_fp计算
int ngx_cal_http_ja4_fp(ngx_connection_t *c) {
    u_char *fp = NULL, *header = NULL, *cipher = NULL, *ext = NULL;
    size_t i = 0;
    uint16_t n = 0;
    jafp_origin_data_t *data = NULL;
    
    if (c->ssl->jafp_valid != 1) {
        return NGX_ERROR;
    }

    data = &c->ssl->jafp_data;

    // header长度固定为10
    c->ssl->ja4_header.len = 10;
    c->ssl->ja4_header.data = ngx_pnalloc(c->pool, c->ssl->ja4_header.len);
    if (c->ssl->ja4_header.data == NULL) {
        return NGX_ERROR;
    }
    header = c->ssl->ja4_header.data;

    // cipher部分长度计算
    c->ssl->ja4_cipher.len = data->cipher_len / 2 * 5;
    c->ssl->ja4_cipher.data = ngx_pnalloc(c->pool, c->ssl->ja4_cipher.len);
    if (c->ssl->ja4_cipher.data == NULL) {
        return NGX_ERROR;
    }
    cipher = c->ssl->ja4_cipher.data;

    // ext部分长度计算
    c->ssl->ja4_ext.len = data->ext_len * 5 + data->algorithms_len / 2 * 5;
    c->ssl->ja4_ext.data = ngx_pnalloc(c->pool, c->ssl->ja4_ext.len);
    if (c->ssl->ja4_ext.data == NULL) {
        return NGX_ERROR;
    }
    ext = c->ssl->ja4_ext.data;

    // 1. tls
    *header++ = 't';

    // 2. version
    switch (data->max_tls_version) {
        case TLS1_VERSION:
            *header++ = '1';
            *header++ = '0';
            break;
        case TLS1_1_VERSION:
            *header++ = '1';
            *header++ = '1';
            break;
        case TLS1_2_VERSION:
            *header++ = '1';
            *header++ = '2';
            break;
        case TLS1_3_VERSION:
            *header++ = '1';
            *header++ = '3';
            break;
        default:
            *header++ = '0';
            *header++ = '0';
            break;
    }

    // 3. sni
    *header++ = data->sni;

    // 4. cipher
    // 加密套件数组（排序用）
    uint16_t *cipher_array = ngx_pnalloc(c->pool, (data->cipher_len / 2) * sizeof(uint16_t));
    if (cipher_array == NULL) {
        return NGX_ERROR;
    }
    size_t cnt = 0;
    for (i = 0; i < data->cipher_len; i += 2) {
        n = ((uint16_t)(data->cipher_data[i]) << 8 | (uint16_t)(data->cipher_data[i + 1]));
        if (IS_GREASE_CODE(n)) {
            continue;
        }
        cipher_array[cnt++] = n;
    }

    // 加密套件个数（可能截断）
    uint16_t tmp = cnt > 99 ? 99 : cnt;
    *header++ = (tmp / 10) + '0';
    *header++ = (tmp % 10) + '0';

    // 加密套件数组排序
    qsort(cipher_array, cnt, sizeof(uint16_t), ja4_uint16_compare);

    // 由排序后的数组生成十六进制的字符串形式
    for (i = 0; i < cnt; i++) {
        ja4_uint16_to_hex4(cipher_array[i], cipher);
        cipher += 4;
        if (i < cnt - 1) {
            *cipher++ = ',';
        }
    }

    // 5. ext
    uint16_t *ext_array = ngx_pnalloc(c->pool, data->ext_len * sizeof(uint16_t));
    if (ext_array == NULL) {
        return NGX_ERROR;
    }
    cnt = 0;

    // 填入数组用于排序
    for (i = 0; i < data->ext_len; ++i) {
        n = data->ext_data[i];
        if (IS_GREASE_CODE(n)) {
            continue;
        }
        if (n != 0x0000 && n != 0x0010) {
            ext_array[cnt++] = n;
        }
    }

    // 扩展类型个数（可能截断）
    tmp = data->ext_len > 99 ? 99 : data->ext_len;
    *header++ = (tmp / 10) + '0';
    *header++ = (tmp % 10) + '0';

    // 扩展类型排序
    qsort(ext_array, cnt, sizeof(uint16_t), ja4_uint16_compare);

    // 由排序后的数组生成十六进制的字符串形式
    for (i = 0; i < cnt; i++) {
        ja4_uint16_to_hex4(ext_array[i], ext);
        ext += 4;
        if (i < cnt - 1) {
            *ext++ = ',';
        }
    }

    // 6. alpn
    if (data->alpn_len > 2) {
        size_t len = data->alpn[2];
        if (len == 0) {
            *header++ = '0';
            *header++ = '0';
        } else {
            if (len + 2 >= data->alpn_len) {
                *header++ = '0';
                *header++ = '0';
            } else if (data->alpn[3] > 127) {
                *header++ = '9';
                *header++ = '9';
            } else {
                if (len == 1) {
                    *header++ = data->alpn[3];
                    *header++ = '0';
                } else {
                    *header++ = data->alpn[3];
                    *header++ = data->alpn[2 + len];
                }
            }
        }
    } else {
        *header++ = '0';
        *header++ = '0';
    }

    // 7. algorithms
    if (data->algorithms_len >= 2) {
        // 算法数组（排序用）
        uint16_t *alg_array = ngx_pnalloc(c->pool, (data->algorithms_len - 2 / 2) * sizeof(uint16_t));
        if (alg_array == NULL) {
            return NGX_ERROR;
        }
        cnt = 0;

        for (i = 2; i < data->algorithms_len; i += 2) {
            n = ((uint16_t)(data->algorithms[i]) << 8 | (uint16_t)(data->algorithms[i + 1]));
            if (IS_GREASE_CODE(n)) {
                continue;
            }
            alg_array[cnt++] = n;
        }

        if (cnt > 0) {
            if (ext > c->ssl->ja4_ext.data) {
                *ext++ = '_';
            }

            for (i = 0; i < cnt; i++) {
                ja4_uint16_to_hex4(alg_array[i], ext);
                ext += 4;
                if (i < cnt - 1) {
                    *ext++ = ',';
                }
            }
        }
    }

    // 8. hash
    // 计算过滤后的实际长度
    size_t cipher_actual_len = cipher - c->ssl->ja4_cipher.data;
    size_t ext_actual_len = ext - c->ssl->ja4_ext.data;

    // 计算 cipher 部分的 SHA256 哈希
    unsigned char cipher_hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256_ctx;
    SHA256_Init(&sha256_ctx);
    SHA256_Update(&sha256_ctx, c->ssl->ja4_cipher.data, cipher_actual_len);
    SHA256_Final(cipher_hash, &sha256_ctx);
    
    // 计算 extension 部分的 SHA256 哈希
    unsigned char ext_hash[SHA256_DIGEST_LENGTH];
    SHA256_Init(&sha256_ctx);
    SHA256_Update(&sha256_ctx, c->ssl->ja4_ext.data, ext_actual_len);
    SHA256_Final(ext_hash, &sha256_ctx);

    // 分配最终 ja4_fp 的空间: header(10) + _(1) + cipher_hash(12) + _(1) + ext_hash(12) = 36
    c->ssl->ja4_fp.len = 36;
    c->ssl->ja4_fp.data = ngx_pnalloc(c->pool, c->ssl->ja4_fp.len + 1);
    if (c->ssl->ja4_fp.data == NULL) {
        return NGX_ERROR;
    }

    fp = c->ssl->ja4_fp.data;
    
    // 拼接 header
    ngx_memcpy(fp, c->ssl->ja4_header.data, c->ssl->ja4_header.len);
    fp += c->ssl->ja4_header.len;
    
    // 第一个下划线
    *fp++ = '_';
    
    // cipher 哈希的前 12 个十六进制字符（6 个字节）
    static const char hex_chars[] = "0123456789abcdef";
    for (i = 0; i < 6; i++) {
        *fp++ = hex_chars[(cipher_hash[i] >> 4) & 0x0f];
        *fp++ = hex_chars[cipher_hash[i] & 0x0f];
    }
    
    // 第二个下划线
    *fp++ = '_';
    
    // extension 哈希的前 12 个十六进制字符（6 个字节）
    for (i = 0; i < 6; i++) {
        *fp++ = hex_chars[(ext_hash[i] >> 4) & 0x0f];
        *fp++ = hex_chars[ext_hash[i] & 0x0f];
    }
    
    // null terminator
    *fp = '\0';

    return NGX_OK;
}
