#!/bin/bash
SRC="mydata"
DEST="$HOME/central_backup"
NAME="$(date +%Y%m%d_%H%M%S).tar.gz"

# 마운트가 끊겨 있으면 중단
if ! mountpoint -q "$DEST"; then
    echo "ERROR: $DEST is not mounted"
    exit 1
fi

# 압축해서 마운트한 폴더에 저장
if tar -czf "$DEST/$NAME" -C "$HOME" "$SRC"; then
    echo "OK: $NAME"
else
    echo "ERROR: backup failed"
    exit 1
fi
