#!/bin/bash
MOUNT=/mnt/backup
SERVER=root@central
LOG=/root/health.log
LIMIT=80  # 80% 이상이면 WARN
INTERVAL=5

judge() {
    if [ "$1" -lt "$LIMIT" ]; then echo OK; else echo WARN; fi
}

check() {
    local disk mem d m t total=OK
    disk=$(df --output=pcent / | tail -1 | tr -dc '0-9')
    mem=$(free | awk '/^Mem:/ {printf "%d", ($2-$7)*100/$2}')
    d=$(judge "$disk")
    m=$(judge "$mem")
    if timeout 3 mountpoint -q "$MOUNT"; then t=OK; else t=WARN; fi

    case "$d$m$t" in *WARN*) total=WARN ;; esac
    echo "$(date '+%F %T') [$total] $(hostname) disk=${disk}%($d) mem=${mem}%($m) mount=$t"
}

while true; do
    line=$(check)
    echo "$line"
    echo "$line" | ssh -o BatchMode=yes -o ConnectTimeout=3 "$SERVER" "cat >> $LOG" \
        || echo "central로 전송 실패"
    sleep "$INTERVAL"
done
