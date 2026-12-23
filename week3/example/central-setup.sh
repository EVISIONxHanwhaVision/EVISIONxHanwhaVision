#!/bin/bash
# Build the central server. Usage: sudo bash central-setup.sh
set -euo pipefail

CLIENT_IP="10.77.0.11"
HUB="/srv/hub/backup"
OWNER="ubuntu"          # account the client logs in as to write backups

[[ $EUID -eq 0 ]] || { echo "Root is required: sudo bash $0" >&2; exit 1; }
[[ -s "/home/$OWNER/.ssh/authorized_keys" ]] ||
    { echo "No SSH key is registered. Add the client public key first." >&2; exit 1; }

echo "[1/4] Installing packages"
command -v ufw > /dev/null || { apt-get update -qq; DEBIAN_FRONTEND=noninteractive apt-get install -y -qq ufw > /dev/null; }

echo "[2/4] Users, groups, folders"
# a mounted folder checks permissions by number (GID), not name, so use the same GID as the client
getent group audit > /dev/null || groupadd -g 2001 audit
id carol &> /dev/null || useradd -m -s /bin/bash carol
id dave  &> /dev/null || useradd -m -s /bin/bash dave
usermod -aG audit carol
install -d -m 0755 /srv/hub
install -d -o "$OWNER" -g audit -m 2750 "$HUB"     # write: ubuntu, read: audit

echo "[3/4] Firewall"
ufw default deny incoming > /dev/null
ufw allow from "$CLIENT_IP" to any port 22   proto tcp > /dev/null   # SSH, SSHFS
ufw allow from "$CLIENT_IP" to any port 9000 proto tcp > /dev/null   # echo server
ufw --force enable > /dev/null

echo "[4/4] SSH hardening"
# sshd uses the first value it reads, so the name starts with 10 to come before other files
cat > /etc/ssh/sshd_config.d/10-lab.conf <<'CONF'
PasswordAuthentication no
KbdInteractiveAuthentication no
PermitRootLogin no
CONF
mkdir -p /run/sshd
sshd -t                      # stop here on a syntax error
systemctl restart ssh

echo "central is ready"
