# Simple Makefile for nginx with custom OpenSSL
# Author: GitHub Copilot

# 定义变量
NGINX_VERSION = 1.20.2
NGINX_DIR = nginx-$(NGINX_VERSION)
OPENSSL_DIR = openssl-OpenSSL_1_1_1h
OPENSSL_BUILD_DIR = $(PWD)/openssl-build
THIRD_MODULE_DIR = $(PWD)/third-module

# 安装目录
PREFIX = /usr/local/nginx

# 编译器选项
CC = gcc
CFLAGS = -O0 -g
MAKE_JOBS = $(shell nproc)

# 默认目标
.PHONY: all clean openssl nginx install help status

all: openssl nginx

help:
	@echo "Simple nginx + OpenSSL build Makefile"
	@echo "Available targets:"
	@echo "  all              - Build OpenSSL and nginx"
	@echo "  openssl          - Build OpenSSL only"
	@echo "  nginx            - Build nginx with custom OpenSSL"
	@echo "  install          - Install nginx"
	@echo "  clean            - Clean all build files"
	@echo "  status           - Show build status"
	@echo ""
	@echo "Variables:"
	@echo "  PREFIX           - nginx install directory ($(PREFIX))"
	@echo "  MAKE_JOBS        - Number of parallel jobs ($(MAKE_JOBS))"

# 检查目录
check-dirs:
	@if [ ! -d "$(NGINX_DIR)" ]; then \
		echo "Error: nginx directory $(NGINX_DIR) not found"; \
		exit 1; \
	fi
	@if [ ! -d "$(OPENSSL_DIR)" ]; then \
		echo "Error: OpenSSL directory $(OPENSSL_DIR) not found"; \
		exit 1; \
	fi

# 编译 OpenSSL
openssl: check-dirs
	@echo "=== Building OpenSSL with debug symbols ==="
	cd $(OPENSSL_DIR) && \
	./Configure linux-x86_64 \
		--prefix=$(OPENSSL_BUILD_DIR) \
		--openssldir=$(OPENSSL_BUILD_DIR)/ssl \
		no-shared \
		no-zlib \
		-fPIC \
		-O0 -g3 -ggdb
	cd $(OPENSSL_DIR) && \
	make -j$(MAKE_JOBS) && \
	make install_sw
	@echo "OpenSSL built successfully in $(OPENSSL_BUILD_DIR)"

# 编译 nginx
nginx: openssl
	@echo "=== Building nginx with custom OpenSSL ==="
	@if [ ! -f "$(OPENSSL_BUILD_DIR)/lib/libssl.a" ]; then \
		echo "Error: OpenSSL static libraries not found"; \
		exit 1; \
	fi
	cd $(NGINX_DIR) && \
	./configure \
		--prefix=$(PREFIX) \
		--sbin-path=$(PREFIX)/sbin/nginx \
		--conf-path=$(PREFIX)/conf/nginx.conf \
		--error-log-path=$(PREFIX)/logs/error.log \
		--http-log-path=$(PREFIX)/logs/access.log \
		--pid-path=$(PREFIX)/logs/nginx.pid \
		--lock-path=$(PREFIX)/logs/nginx.lock \
		--http-client-body-temp-path=$(PREFIX)/temp/client_body \
		--http-proxy-temp-path=$(PREFIX)/temp/proxy \
		--http-fastcgi-temp-path=$(PREFIX)/temp/fastcgi \
		--http-uwsgi-temp-path=$(PREFIX)/temp/uwsgi \
		--http-scgi-temp-path=$(PREFIX)/temp/scgi \
		--user=nginx \
		--group=nginx \
		--with-http_ssl_module \
		--with-http_realip_module \
		--with-http_addition_module \
		--with-http_sub_module \
		--with-http_dav_module \
		--with-http_flv_module \
		--with-http_mp4_module \
		--with-http_gunzip_module \
		--with-http_gzip_static_module \
		--with-http_random_index_module \
		--with-http_secure_link_module \
		--with-http_stub_status_module \
		--with-http_auth_request_module \
		--with-threads \
		--with-stream \
		--with-stream_ssl_module \
		--with-stream_ssl_preread_module \
		--with-stream_realip_module \
		--with-http_slice_module \
		--with-mail \
		--with-mail_ssl_module \
		--with-compat \
		--with-file-aio \
		--with-http_v2_module \
		--with-openssl=$(PWD)/$(OPENSSL_DIR) \
		--with-openssl-opt="no-zlib -O0 -g3 -ggdb" \
		--add-module=$(THIRD_MODULE_DIR) \
		--with-cc-opt="$(CFLAGS) -I$(OPENSSL_BUILD_DIR)/include" \
		--with-ld-opt="-L$(OPENSSL_BUILD_DIR)/lib"
	cd $(NGINX_DIR) && \
	make -j$(MAKE_JOBS)
	@echo "nginx built successfully"

# 安装 nginx
install: nginx
	@echo "=== Installing nginx ==="
	cd $(NGINX_DIR) && \
	sudo make install
	@echo "Creating nginx user if not exists..."
	@if ! id nginx >/dev/null 2>&1; then \
		sudo useradd -r -d /var/cache/nginx -s /sbin/nologin nginx; \
	fi
	@echo "Creating necessary directories..."
	sudo mkdir -p $(PREFIX)/temp/client_body
	sudo mkdir -p $(PREFIX)/temp/proxy
	sudo mkdir -p $(PREFIX)/temp/fastcgi
	sudo mkdir -p $(PREFIX)/temp/uwsgi
	sudo mkdir -p $(PREFIX)/temp/scgi
	sudo mkdir -p $(PREFIX)/logs
	sudo chown -R nginx:nginx $(PREFIX)/temp
	sudo chown -R nginx:nginx $(PREFIX)/logs
	@echo "nginx installed successfully to $(PREFIX)"

# 清理
clean:
	@echo "=== Cleaning build files ==="
	cd $(NGINX_DIR) && \
	if [ -f "Makefile" ]; then make clean; fi || true
	rm -rf $(NGINX_DIR)/objs
	cd $(OPENSSL_DIR) && \
	if [ -f "Makefile" ]; then make clean; fi || true
	rm -rf $(OPENSSL_BUILD_DIR)
	@echo "Clean completed"

# 测试
test:
	@echo "=== Testing nginx configuration ==="
	@if [ -f "$(NGINX_DIR)/objs/nginx" ]; then \
		$(NGINX_DIR)/objs/nginx -t; \
	elif [ -f "$(PREFIX)/sbin/nginx" ]; then \
		$(PREFIX)/sbin/nginx -t; \
	else \
		echo "nginx binary not found"; \
		exit 1; \
	fi

# 状态
status:
	@echo "=== Build Status ==="
	@echo "OpenSSL directory: $(OPENSSL_DIR)"
	@echo "nginx directory: $(NGINX_DIR)"
	@echo "OpenSSL build directory: $(OPENSSL_BUILD_DIR)"
	@echo "nginx install directory: $(PREFIX)"
	@echo ""
	@if [ -d "$(OPENSSL_BUILD_DIR)" ] && [ -f "$(OPENSSL_BUILD_DIR)/lib/libssl.a" ]; then \
		echo "✓ OpenSSL built"; \
	else \
		echo "✗ OpenSSL not built"; \
	fi
	@if [ -f "$(NGINX_DIR)/objs/nginx" ]; then \
		echo "✓ nginx built"; \
	else \
		echo "✗ nginx not built"; \
	fi
	@if [ -f "$(PREFIX)/sbin/nginx" ]; then \
		echo "✓ nginx installed"; \
	else \
		echo "✗ nginx not installed"; \
	fi

# 版本信息
version:
	@echo "=== Version Information ==="
	@echo "nginx version: $(NGINX_VERSION)"
	@if [ -f "$(NGINX_DIR)/objs/nginx" ]; then \
		echo "Built nginx version:"; \
		$(NGINX_DIR)/objs/nginx -V; \
	elif [ -f "$(PREFIX)/sbin/nginx" ]; then \
		echo "Installed nginx version:"; \
		$(PREFIX)/sbin/nginx -V; \
	fi
	@if [ -f "$(OPENSSL_BUILD_DIR)/bin/openssl" ]; then \
		echo "Built OpenSSL version:"; \
		$(OPENSSL_BUILD_DIR)/bin/openssl version; \
	fi
