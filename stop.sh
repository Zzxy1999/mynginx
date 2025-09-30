#!/bin/bash
# Nginx Stop Script
# Author: GitHub Copilot

NGINX_DIR="/data/home/jessexyzhu/mynginx"
PID_FILE="$NGINX_DIR/logs/nginx.pid"

echo "=== Stopping nginx ==="

if [ -f "$PID_FILE" ]; then
    PID=$(cat "$PID_FILE")
    echo "Found nginx PID: $PID"
    
    # 尝试优雅停止
    echo "Sending QUIT signal for graceful shutdown..."
    sudo kill -QUIT $PID 2>/dev/null
    
    # 等待几秒钟
    sleep 2
    
    # 检查进程是否还在运行
    if kill -0 $PID 2>/dev/null; then
        echo "Graceful shutdown failed, forcing termination..."
        sudo kill -TERM $PID 2>/dev/null
        sleep 1
        
        # 如果还在运行，强制杀死
        if kill -0 $PID 2>/dev/null; then
            echo "Force killing nginx process..."
            sudo kill -KILL $PID 2>/dev/null
        fi
    fi
    
    echo "nginx stopped successfully"
else
    echo "PID file not found, trying to kill any running nginx processes..."
    sudo pkill -f "nginx.*mynginx" 2>/dev/null || echo "No nginx processes found"
fi

# 清理PID文件
if [ -f "$PID_FILE" ]; then
    sudo rm -f "$PID_FILE"
fi

echo "=== nginx stop completed ==="