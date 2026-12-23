#!/bin/bash
# Server health check.
# Usage: sudo bash health.sh check        one report; exit code 0 = healthy, 1 = warning
#        sudo bash health.sh watch [SEC]  one summary line every SEC seconds (default 5)
# Limits can be changed: sudo DISK_LIMIT=50 bash health.sh check
set -uo pipefail

DISK_LIMIT="${DISK_LIMIT:-80}"          # percent
MEM_LIMIT="${MEM_LIMIT:-90}"            # percent
BACKUP_HOURS="${BACKUP_HOURS:-26}"      # a daily backup plus some slack
BACKUP_DIR="/srv/backup"
MNT="/mnt/hub"

warnings=()
lines=()
add() {     # add STATUS NAME DETAIL
    lines+=("$(printf '[%-4s] %-7s %s' "$1" "$2" "$3")")
    if [[ "$1" == WARN ]]; then warnings+=("$2"); fi
}

check_disk() {
    used=$(df --output=pcent / | tail -n 1 | tr -dc '0-9')
    if (( used >= DISK_LIMIT )); then add WARN disk "${used}% used (limit ${DISK_LIMIT}%)"
    else add OK disk "${used}% used"; fi
}
check_memory() {
    mem=$(awk '/^MemTotal/ {t=$2} /^MemAvailable/ {a=$2} END {printf "%d", (t-a)*100/t}' /proc/meminfo)
    if (( mem >= MEM_LIMIT )); then add WARN memory "${mem}% used (limit ${MEM_LIMIT}%)"
    else add OK memory "${mem}% used"; fi
}
check_mount() {
    # findmnt sees whether it is mounted; ls (with a time limit) sees whether it answers
    if findmnt -n -M "$MNT" -t fuse.sshfs > /dev/null && timeout 5 ls "$MNT" &> /dev/null
    then add OK mount "$MNT is connected to central"
    else add WARN mount "$MNT is not connected"; fi
}
check_backup() {
    local recent
    recent=$(find "$BACKUP_DIR" -maxdepth 1 -name '*.tar.gz' -mmin "-$((BACKUP_HOURS * 60))" 2>/dev/null | wc -l)
    if (( recent > 0 )); then add OK backup "$recent backup(s) in the last ${BACKUP_HOURS}h"
    else add WARN backup "no backup in the last ${BACKUP_HOURS}h"; fi
}
run_checks() {
    warnings=(); lines=()
    check_disk; check_memory; check_mount; check_backup
}

case "${1:-help}" in
    check)
        run_checks
        echo "== $(hostname) $(date '+%F %T') =="
        printf '%s\n' "${lines[@]}"
        (( ${#warnings[@]} == 0 ))      # becomes the exit code
        ;;
    watch)
        interval="${2:-5}"
        [[ "$interval" =~ ^[1-9][0-9]*$ ]] || { echo "SEC must be a number" >&2; exit 2; }
        trap 'echo "health.sh stopped"; exit 0' INT TERM
        while true; do
            run_checks
            if (( ${#warnings[@]} == 0 )); then state="OK"; else state="WARN: ${warnings[*]}"; fi
            echo "$(date '+%T') $(hostname) disk=${used}% mem=${mem}% $state"
            sleep "$interval" & wait $!     # wait lets the trap run right away
        done
        ;;
    *)
        echo "Usage: $0 check | watch [SEC]" >&2
        exit 2
        ;;
esac
