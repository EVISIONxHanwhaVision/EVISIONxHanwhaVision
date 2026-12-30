#!/bin/bash

# 기본 설정
MOUNT_DIR="/mnt/backup"
CENTRAL="root@10.77.0.10"
LOG_FILE="/root/health.log"

# 서버 상태 점검 함수
check_health() {

    TIME=$(date '+%Y-%m-%d %H:%M:%S')
    HOST=$(hostname)
    STATUS="OK"

    # 디스크 사용률 확인
    DISK=$(df -P / | awk 'NR==2 {gsub(/%/,"",$5); print $5}')

    # 메모리 사용률 확인
    MEMORY=$(free -m | awk 'NR==2 {printf "%d", ($2-$7)/$2*100}')

    # SSHFS 마운트 상태 확인
    if findmnt -rn -M "$MOUNT_DIR" -t fuse.sshfs > /dev/null; then
        MOUNT="OK"
    else
        MOUNT="WARN"
        STATUS="WARN"
    fi

    # 디스크 사용률 판정
    if [[ ! "$DISK" =~ ^[0-9]+$ ]] || (( DISK >= 80 )); then
        STATUS="WARN"
    fi

    # 메모리 사용률 판정
    if [[ ! "$MEMORY" =~ ^[0-9]+$ ]] || (( MEMORY >= 80 )); then
        STATUS="WARN"
    fi

    # 결과 출력
    echo "[$TIME] $HOST | DISK=${DISK}% | MEM=${MEMORY}% | MOUNT=$MOUNT | STATUS=$STATUS"
}

# 1회 점검 또는 자동 점검
if [ "$1" = "auto" ]; then

    while true; do
        check_health
        sleep 5
    done | tee /dev/stderr | ssh -T -o BatchMode=yes "$CENTRAL" \
        "cat >> $LOG_FILE"

else
    check_health
fi
