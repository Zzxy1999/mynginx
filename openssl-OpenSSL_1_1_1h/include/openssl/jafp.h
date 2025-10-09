# ifndef HEADER_JAFP_H
# define HEADER_JAFP_H

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jafp_origin_data_s {
    // tls版本
    uint16_t tls_version;
    // 最高支持的tls_version，计算ja4时候用到
    uint16_t max_tls_version;
    // 指示sni
    unsigned char sni;
    // 加密套件
    uint16_t cipher_len; // 字节数
    unsigned char *cipher_data;
    // 扩展
    uint16_t ext_len; // 注意这里是uin16_t的个数
    uint16_t *ext_data;
    // 支持的椭圆曲线 group
    size_t groups_len;
    unsigned char *groups;
    // 支持的椭圆曲线点格式
    size_t formats_len;
    unsigned char *formats;
    // 支持的签名算法
    size_t algorithms_len;
    unsigned char *algorithms;
    // alpn
    size_t alpn_len;
    unsigned char *alpn;
} jafp_origin_data_t;



#  ifdef  __cplusplus
}
#  endif

#endif