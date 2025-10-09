# GDB 初始化脚本 for nginx + OpenSSL 调试

# 设置源码搜索路径
directory /data/home/jessexyzhu/mynginx/openssl-OpenSSL_1_1_1h/ssl
directory /data/home/jessexyzhu/mynginx/openssl-OpenSSL_1_1_1h/crypto
directory /data/home/jessexyzhu/mynginx/openssl-OpenSSL_1_1_1h/include
directory /data/home/jessexyzhu/mynginx/nginx-1.20.2/src
directory /data/home/jessexyzhu/mynginx/nginx-1.20.2/src/event
directory /data/home/jessexyzhu/mynginx/nginx-1.20.2/src/http
directory /data/home/jessexyzhu/mynginx/third-module/src

# 设置断点
# b SSL_client_hello_get_ja_data
# b ngx_ssl_client_hello_jafp_func

# 显示源代码行数
set listsize 20

# 打印完整字符串
set print elements 0

# 美化输出
set print pretty on

echo \n=== GDB initialized for nginx + OpenSSL debugging ===\n
echo Source directories configured.\n
echo Suggested breakpoints:\n
echo   b SSL_client_hello_get_ja_data\n
echo   b ngx_ssl_client_hello_jafp_func\n
echo   b ngx_http_ja3_fp\n
echo \n
