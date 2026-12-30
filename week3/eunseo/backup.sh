#!/bin/bash

SOURCE="/root/data"
DEST="/mnt/backup"
DATE=$(date +%Y%m%d_%H%M%S)
FILE="$DEST/$DATE.tar.gz"

# 마운트 상태 확인
if ! mountpoint -q "$DEST"; then
    echo "[ERROR] Backup directory is not mounted."
    exit 1
fi

# 백업 대상 폴더 확인
if [ ! -d "$SOURCE" ]; then
    echo "[ERROR] Source directory does not exist."
    exit 1
fi

# 압축 및 백업 실행
if tar -czf "$FILE" -C /root data; then
    echo "[OK] Backup completed."
    echo "File: $FILE"
else
    echo "[ERROR] Backup failed."
    exit 1
fi
