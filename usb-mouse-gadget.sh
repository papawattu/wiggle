#!/bin/bash
# Configure the Pi Zero's USB OTG port as a generic HID boot mouse via configfs.
# Usage: usb-mouse-gadget.sh up|down
set -euo pipefail

G=/sys/kernel/config/usb_gadget/wiggle

up() {
    modprobe libcomposite
    mountpoint -q /sys/kernel/config || mount -t configfs none /sys/kernel/config

    if [ -d "$G" ] && [ -n "$(cat "$G/UDC" 2>/dev/null)" ]; then
        echo "gadget already bound"
        return 0
    fi

    mkdir -p "$G"
    cd "$G"

    echo 0x1d6b > idVendor          # Linux Foundation
    echo 0x0104 > idProduct         # Multifunction Composite Gadget
    echo 0x0100 > bcdDevice
    echo 0x0200 > bcdUSB
    echo 0x00   > bDeviceClass      # class defined per-interface (HID)
    echo 0x00   > bDeviceSubClass
    echo 0x00   > bDeviceProtocol

    mkdir -p strings/0x409
    echo "Generic"           > strings/0x409/manufacturer
    echo "USB Optical Mouse" > strings/0x409/product
    # stable per-device serial derived from the Pi's CPU serial
    serial=$(awk '/Serial/ {print $3}' /proc/cpuinfo | tail -c 9)
    echo "${serial:-00000001}" > strings/0x409/serialnumber

    mkdir -p functions/hid.usb0
    echo 2 > functions/hid.usb0/protocol      # 2 = mouse
    echo 1 > functions/hid.usb0/subclass      # 1 = boot interface
    echo 4 > functions/hid.usb0/report_length
    # 3 buttons, X, Y, wheel (relative, -127..127) — standard boot-compatible mouse
    echo -ne '\x05\x01\x09\x02\xa1\x01\x09\x01\xa1\x00\x05\x09\x19\x01\x29\x03\x15\x00\x25\x01\x95\x03\x75\x01\x81\x02\x95\x01\x75\x05\x81\x03\x05\x01\x09\x30\x09\x31\x09\x38\x15\x81\x25\x7f\x75\x08\x95\x03\x81\x06\xc0\xc0' \
        > functions/hid.usb0/report_desc

    mkdir -p configs/c.1/strings/0x409
    echo "Mouse" > configs/c.1/strings/0x409/configuration
    echo 0x80 > configs/c.1/bmAttributes      # bus powered
    echo 100  > configs/c.1/MaxPower          # mA
    [ -e configs/c.1/hid.usb0 ] || ln -s functions/hid.usb0 configs/c.1/

    # wait for the UDC to appear (dwc2 may still be probing at boot)
    udc=""
    for _ in $(seq 1 20); do
        for f in /sys/class/udc/*; do
            [ -e "$f" ] && { udc=${f##*/}; break; }
        done
        [ -n "$udc" ] && break
        sleep 0.5
    done
    if [ -z "$udc" ]; then
        echo "no UDC found — is dtoverlay=dwc2 set and the Pi rebooted?" >&2
        exit 1
    fi
    echo "$udc" > UDC
    echo "gadget bound to $udc"
}

down() {
    [ -d "$G" ] || return 0
    cd "$G"
    echo "" > UDC 2>/dev/null || true
    rm -f configs/c.1/hid.usb0
    rmdir configs/c.1/strings/0x409 configs/c.1 functions/hid.usb0 strings/0x409 2>/dev/null || true
    cd /
    rmdir "$G"
    echo "gadget removed"
}

case "${1:-up}" in
    up)   up ;;
    down) down ;;
    *)    echo "usage: $0 up|down" >&2; exit 2 ;;
esac
