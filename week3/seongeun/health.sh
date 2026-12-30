#!/bin/bash
CENTRAL="ubuntu@10.77.0.10"
MOUNT_DIR="$HOME/central_backup"
LIMIT=80        # warn at this usage (%) or above

check() {
    local status="OK" mount="OK" disk mem
    disk=$(df --output=pcent / | tail -1 | tr -dc '0-9')
    mem=$(free | awk '/^Mem:/ {printf "%d", ($2 - $7) * 100 / $2}')

    if [ "$disk" -ge "$LIMIT" ]; then status="WARN"; fi
    if [ "$mem" -ge "$LIMIT" ]; then status="WARN"; fi
    if ! mountpoint -q "$MOUNT_DIR"; then
        mount="FAIL"
        status="WARN"
    fi

    echo "$(date '+%F %T') [$status] disk=${disk}% mem=${mem}% mount=$mount"
}

while true; do
    line=$(check)
    echo "$line"
    echo "$line" | ssh -o ConnectTimeout=3 "$CENTRAL" 'cat >> ~/health.log' \
        || echo "ERROR: failed to send to central"
    sleep 5
done
