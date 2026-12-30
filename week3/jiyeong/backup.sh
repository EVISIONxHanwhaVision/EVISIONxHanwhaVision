#!/bin/bash
SRC=/root/data
DEST=/mnt/backup

# 마운트가 끊겼으면 백업 중단
if ! mountpoint -q "$DEST"; then
    echo "마운트가 끊겨 있어 백업을 중단합니다"
    exit 1
fi

FILE=$(date +%Y%m%d_%H%M%S).tar.gz
tar -czf "$DEST/$FILE" -C "$SRC" . && echo "백업 완료: $FILE"
