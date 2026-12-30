#!/bin/bash
# Build the client server. Usage: sudo bash client-setup.sh
set -euo pipefail

REMOTE="ubuntu@central:/srv/hub/backup"
KEY="/home/ubuntu/.ssh/id_ed25519"
MNT="/mnt/hub"
HERE="$(cd "$(dirname "$0")" && pwd)"

[[ $EUID -eq 0 ]] || { echo "Root is required: sudo bash $0" >&2; exit 1; }

[[ -f "$KEY" ]] || { echo "No SSH key found. Run ssh-keygen first: $KEY" >&2; exit 1; }

echo "[1/5] Installing packages"
command -v sshfs > /dev/null || { apt-get update -qq; DEBIAN_FRONTEND=noninteractive apt-get install -y -qq sshfs > /dev/null; }

echo "[2/5] Users and groups"
getent group dev       > /dev/null || groupadd dev
getent group audit     > /dev/null || groupadd -g 2001 audit       # same number as central
for user in alice bob carol dave; do
    id "$user" &> /dev/null || useradd -m -s /bin/bash "$user"
done
usermod -aG dev alice
usermod -aG dev bob
usermod -aG audit carol

echo "[3/5] Project and backup folders"
# the leading 2 (setgid) makes new files belong to group dev
install -d -o root -g dev -m 2770 /srv/project /srv/project/releases \
    /srv/project/releases/v1 /srv/project/releases/v2
for version in v1 v2; do
    file="/srv/project/releases/$version/app.txt"
    [[ -e "$file" ]] || echo "app $version" > "$file"
done
ln -sfn releases/v2 /srv/project/current
install -d -o root -g audit -m 0750 /srv/backup

echo "[4/5] Mounting central"
mkdir -p "$MNT"
# _netdev: mount after the network is up; the client still boots while central is off
# (nofail gives an "unknown option" error with sshfs)
# allow_other: users other than root can access it / default_permissions: but still check rwx
opts="_netdev,allow_other,default_permissions,IdentityFile=$KEY"
opts+=",StrictHostKeyChecking=accept-new,ConnectTimeout=5,ServerAliveInterval=5,ServerAliveCountMax=2"
line="$REMOTE $MNT fuse.sshfs $opts 0 0"
touch /etc/fstab      # LXD containers start without this file
grep -qF "$REMOTE" /etc/fstab || echo "$line" >> /etc/fstab
systemctl daemon-reload
findmnt -n -M "$MNT" -t fuse.sshfs > /dev/null || mount "$MNT"

echo "[5/5] Scheduling the daily backup"
install -m 0755 "$HERE/backup.sh" /usr/local/sbin/hub-backup
cat > /etc/systemd/system/hub-backup.service <<'CONF'
[Unit]
Description=Backup project to central
Wants=network-online.target
After=network-online.target

[Service]
Type=oneshot
ExecStart=/usr/local/sbin/hub-backup
CONF
cat > /etc/systemd/system/hub-backup.timer <<'CONF'
[Unit]
Description=Run hub-backup daily

[Timer]
OnCalendar=*-*-* 03:00:00
Persistent=true

[Install]
WantedBy=timers.target
CONF
systemctl daemon-reload
systemctl enable --now hub-backup.timer > /dev/null 2>&1

echo "client is ready"
