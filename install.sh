#!/bin/bash
# Install the mouse wiggler on a Raspberry Pi Zero / Zero W / Zero 2 W.
# Run on the Pi:  sudo ./install.sh   then reboot.
set -euo pipefail

[ "$EUID" -eq 0 ] || { echo "run as root: sudo $0" >&2; exit 1; }
DIR=$(cd "$(dirname "$0")" && pwd)

# Bookworm+ uses /boot/firmware, older releases /boot
BOOT=/boot/firmware
[ -f "$BOOT/config.txt" ] || BOOT=/boot
CONFIG="$BOOT/config.txt"

# 1. Put the USB controller in peripheral (device) mode
if ! grep -qx 'dtoverlay=dwc2,dr_mode=peripheral' "$CONFIG"; then
    printf '\n[all]\ndtoverlay=dwc2,dr_mode=peripheral\n' >> "$CONFIG"
    echo "added dwc2 overlay to $CONFIG"
fi

# 2. Load the gadget modules at boot
printf 'dwc2\nlibcomposite\n' > /etc/modules-load.d/mouse-wiggler.conf

# 3. Disable Wi-Fi power saving: on the Pi Zero W (brcmfmac) it makes SSH stall and drop
if [ -d /etc/NetworkManager/conf.d ]; then
    printf '[connection]\nwifi.powersave = 2\n' > /etc/NetworkManager/conf.d/wifi-powersave-off.conf
fi

# 4. Install scripts, config and services
install -m 755 "$DIR/usb-mouse-gadget.sh" /usr/local/sbin/usb-mouse-gadget
install -m 755 "$DIR/wiggler.py"          /usr/local/bin/mouse-wiggler
[ -f /etc/default/mouse-wiggler ] || install -m 644 "$DIR/mouse-wiggler.default" /etc/default/mouse-wiggler
install -m 644 "$DIR/systemd/usb-mouse-gadget.service" /etc/systemd/system/
install -m 644 "$DIR/systemd/mouse-wiggler.service"    /etc/systemd/system/

systemctl daemon-reload
# reenable so a changed [Install] target (e.g. sysinit.target) takes effect on upgrades
systemctl reenable usb-mouse-gadget.service mouse-wiggler.service

echo
echo "Installed. Reboot, then plug the Pi's USB data port (not PWR) into the laptop."
