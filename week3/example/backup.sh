#!/bin/bash
# Back up the project locally, then copy it to central. Usage: sudo bash backup.sh
# Exit codes: 0 ok / 1 local backup failed / 2 local ok, copy to central failed
set -euo pipefail

SRC="/srv/project/current"
LOCAL="/srv/backup"
MNT="/mnt/hub"
LOG="/var/log/project-backup.log"
KEEP=5

[[ $EUID -eq 0 ]] || { echo "Root is required: sudo bash $0" >&2; exit 1; }

log()  { echo "$(date '+%F %T') $*" >> "$LOG"; }
fail() {    # fail EXIT_CODE MESSAGE
    local code="$1"; shift
    log "FAIL $*"
    echo "FAILED: $*" >&2
    exit "$code"
}

# 1) Local backup: write to a temp name, rename only on success
target=$(readlink -e "$SRC") || fail 1 "$SRC link is missing or broken"
name="$(date +%Y%m%d_%H%M%S).tar.gz"
tmp="$LOCAL/.$name.partial"
trap 'rm -f "$tmp"' EXIT
tar -czf "$tmp" -C "$(dirname "$target")" "$(basename "$target")" || fail 1 "tar error"
chown root:audit "$tmp"
chmod 640 "$tmp"
mv "$tmp" "$LOCAL/$name"

# names are dates, so sorted order is oldest first; delete the extra ones from the front
files=("$LOCAL"/[0-9]*_[0-9]*.tar.gz)
extra=$(( ${#files[@]} - KEEP ))
if (( extra > 0 )); then rm -f -- "${files[@]:0:extra}"; fi
log "OK local $name"

# 2) Check the mount: without it, the copy would land on the local disk, not on central
mounted() { findmnt -n -M "$MNT" -t fuse.sshfs > /dev/null; }
mounted || timeout 30 mount "$MNT" &> /dev/null || true
mounted || fail 2 "central is not mounted (local backup kept: $name)"

# 3) Copy to central and compare with the original
timeout 60 bash -c 'umask 027; cp "$1/$3" "$2/.$3.partial" && cmp -s "$1/$3" "$2/.$3.partial" && mv "$2/.$3.partial" "$2/$3"' \
    _ "$LOCAL" "$MNT" "$name" || fail 2 "copy to central failed (local backup kept: $name)"

timeout 60 bash -c 'files=("$1"/[0-9]*_[0-9]*.tar.gz); extra=$(( ${#files[@]} - $2 ))
    if (( extra > 0 )); then rm -f -- "${files[@]:0:extra}"; fi' _ "$MNT" "$KEEP" \
    || log "WARN could not clean up old backups on central"

log "OK central $name"
echo "Backup done: $name (local + central)"
