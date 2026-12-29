#!/bin/bash
# Run on the VM: creates the client SSH key and registers it on central.
# Usage: sudo bash example/keys.sh
set -euo pipefail
[[ $EUID -eq 0 ]] || { echo "Run it like this: sudo bash example/keys.sh" >&2; exit 1; }
export PATH="$PATH:/snap/bin"

lxc exec client -- sudo -H -u ubuntu bash -c \
    '[[ -f ~/.ssh/id_ed25519 ]] || ssh-keygen -q -t ed25519 -N "" -f ~/.ssh/id_ed25519' < /dev/null
pub="$(lxc exec client -- cat /home/ubuntu/.ssh/id_ed25519.pub < /dev/null)"

# Only the public key (.pub) is copied. The private key never leaves the client.
lxc exec central -- sudo -H -u ubuntu bash -c '
    mkdir -p -m 700 ~/.ssh
    grep -qxF "$1" ~/.ssh/authorized_keys 2>/dev/null || echo "$1" >> ~/.ssh/authorized_keys
    chmod 600 ~/.ssh/authorized_keys' _ "$pub" < /dev/null

name="$(lxc exec client -- sudo -H -u ubuntu ssh -o StrictHostKeyChecking=accept-new \
    -o BatchMode=yes -o ConnectTimeout=10 central hostname < /dev/null)"
[[ "$name" == central ]] || { echo "ERROR: SSH login to central failed" >&2; exit 1; }
echo "OK: client can log in to central with its SSH key"
