#!/bin/sh
# Run on the dedicated Alpine VM as root, from the source checkout.
set -eu

if [ "$(id -u)" != 0 ] || [ ! -f /etc/alpine-release ]; then
    echo "Run this script as root on the dedicated Alpine Linux VM." >&2
    exit 1
fi

cd "$(dirname "$0")/.."
make
install -m 0755 dots-and-boxes /usr/local/bin/dots-and-boxes
cat > /usr/local/bin/dots-and-boxes-console <<'LAUNCHER'
#!/bin/sh
cd /tmp
/usr/local/bin/dots-and-boxes
printf '\nPress Enter to return to the game menu.'
read -r unused
LAUNCHER
chmod 755 /usr/local/bin/dots-and-boxes-console

entry='tty1::respawn:/usr/local/bin/dots-and-boxes-console'
if ! grep -Fxq "$entry" /etc/inittab; then
    if ! grep -q '^tty1::' /etc/inittab; then
        echo "No tty1 entry found in /etc/inittab. The standalone game was installed." >&2
        exit 1
    fi
    if [ ! -f /etc/inittab.dots-and-boxes.bak ]; then
        cp -p /etc/inittab /etc/inittab.dots-and-boxes.bak
    fi
    sed -i "s|^tty1::.*|$entry|" /etc/inittab
fi
echo "Installed. Reboot to open the game menu on tty1."
