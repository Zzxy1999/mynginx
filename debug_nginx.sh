#!/bin/bash
# GDB 调试脚本

NGINX_PID=$(ps aux | grep 'nginx: worker process' | grep -v grep | awk '{print $2}' | head -1)

if [ -z "$NGINX_PID" ]; then
    echo "Error: No nginx worker process found!"
    echo "Please start nginx first."
    exit 1
fi

echo "Found nginx worker process: $NGINX_PID"
echo "Starting GDB..."

cd /data/home/jessexyzhu/mynginx
sudo gdb -x .gdbinit -p $NGINX_PID
