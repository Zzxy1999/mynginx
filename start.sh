#!/bin/bash
# Nginx Start Script
# Author: GitHub Copilot

sudo pkill nginx

NGINX_DIR="/data/home/jessexyzhu/mynginx"
NGINX_BIN="$NGINX_DIR/nginx-1.20.2/objs/nginx"
NGINX_CONF="$NGINX_DIR/nginx.conf"
PID_FILE="$NGINX_DIR/logs/nginx.pid"

echo "=== Starting nginx ==="

# 检查nginx二进制文件是否存在
if [ ! -f "$NGINX_BIN" ]; then
    echo "Error: nginx binary not found at $NGINX_BIN"
    echo "Please compile nginx first using: make build"
    exit 1
fi

# 检查配置文件是否存在
if [ ! -f "$NGINX_CONF" ]; then
    echo "Error: nginx config file not found at $NGINX_CONF"
    exit 1
fi

# 检查是否已经在运行
if [ -f "$PID_FILE" ]; then
    PID=$(cat "$PID_FILE")
    if kill -0 $PID 2>/dev/null; then
        echo "nginx is already running (PID: $PID)"
        exit 1
    else
        echo "Stale PID file found, removing..."
        rm -f "$PID_FILE"
    fi
fi

# 测试配置文件
echo "Testing nginx configuration..."
cd "$NGINX_DIR"
sudo "$NGINX_BIN" -p "$NGINX_DIR" -c "$NGINX_CONF" -t

if [ $? -ne 0 ]; then
    echo "Configuration test failed!"
    exit 1
fi

echo "Configuration test passed"

# 启动nginx
echo "Starting nginx..."
cd "$NGINX_DIR"
sudo "$NGINX_BIN" -p "$NGINX_DIR" -c "$NGINX_CONF"

if [ $? -eq 0 ]; then
    sleep 1
    if [ -f "$PID_FILE" ]; then
        PID=$(cat "$PID_FILE")
        echo "nginx started successfully (PID: $PID)"
        echo "nginx is listening on port 80"
        echo "Test with: curl -I http://localhost"
    else
        echo "nginx may have started but PID file not found"
    fi
else
    echo "Failed to start nginx"
    exit 1
fi

echo "=== nginx start completed ==="