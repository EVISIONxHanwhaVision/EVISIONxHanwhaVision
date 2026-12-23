#!/bin/bash
# Run on the VM: creates the central and client containers. Usage: sudo bash up.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
[[ $EUID -eq 0 ]] || { echo "Run it like this: sudo bash up.sh" >&2; exit 1; }

export PATH="$PATH:/snap/bin"
command -v lxc > /dev/null || snap install lxd
[[ -n "$(lxc storage list -f csv)" ]] || lxd init --auto

for c in central client; do
    if lxc info "$c" &> /dev/null; then
        echo "Container '$c' already exists. To start over: sudo lxc delete -f central client" >&2; exit 1
    fi
done

# Use a separate practice network and leave existing LXD networks alone
lxc network show labbr0 &> /dev/null ||
    lxc network create labbr0 ipv4.address=10.77.0.1/24 ipv4.nat=true ipv6.address=none

create() {
    lxc init ubuntu:24.04 "$1" --network labbr0
    lxc config device set "$1" eth0 ipv4.address "$2"
    lxc start "$1"
}
echo "[1/4] Creating containers"
create central 10.77.0.10
create client  10.77.0.11

run() { local c="$1"; shift; lxc exec "$c" -- "$@" < /dev/null; }

echo "[2/4] Waiting for boot (up to 3 minutes each)"
for c in central client; do
    run "$c" timeout 180 cloud-init status --wait || echo "  $c: cloud-init did not finish cleanly, continuing"
    run "$c" ln -sf /usr/share/zoneinfo/Asia/Seoul /etc/localtime
done

echo "[3/4] Checking internet access from the containers"
for c in central client; do
    if ! run "$c" timeout 20 bash -c '< /dev/tcp/archive.ubuntu.com/80'; then
        echo "ERROR: '$c' cannot reach archive.ubuntu.com. Send me the output of:" >&2
        echo "  sudo lxc exec $c -- ip route" >&2
        echo "  sudo lxc exec $c -- resolvectl status" >&2
        echo "  sudo iptables -S FORWARD" >&2
        exit 1
    fi
    echo "  $c: OK"
done

echo "[4/4] Installing packages (you will see apt output, this takes a few minutes)"
APT=(env DEBIAN_FRONTEND=noninteractive NEEDRESTART_MODE=a apt-get
     -o Acquire::http::Timeout=20 -o Acquire::Retries=2 -o DPkg::Lock::Timeout=300)
for c in central client; do
    echo "--- $c"
    run "$c" "${APT[@]}" update
    run "$c" "${APT[@]}" install -y openssh-server gcc make
    lxc file push -r "$HERE" "$c/home/ubuntu/"
    run "$c" chown -R ubuntu:ubuntu "/home/ubuntu/$(basename "$HERE")"
done

echo
lxc list '^(central|client)$'
echo "ALL DONE. Next: sudo bash example/keys.sh"
