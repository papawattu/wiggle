# Pi Zero Mouse Wiggler

Turns a Raspberry Pi Zero / Zero W / Zero 2 W into a USB device that the laptop
sees as a plain **generic USB HID mouse** (no drivers needed on Windows, macOS
or Linux). Every 30–90 seconds it nudges the pointer a few pixels and back.

## Hardware

- Pi Zero, Zero W or Zero 2 W (these have a USB OTG port; Pi 3/4 non-Zero boards don't, except via the Pi 4's USB-C)
- micro-USB **data** cable (some cheap ones are charge-only)
- Plug into the port labelled **USB** (the middle one), *not* **PWR**. It powers the Pi and carries data.

## Setup

1. Flash Raspberry Pi OS Lite with Raspberry Pi Imager (set up SSH/Wi‑Fi in the Imager settings).
2. Copy this folder to the Pi and install:
   ```bash
   scp -r wiggle pi@<pi-host>:~
   ssh pi@<pi-host>
   cd wiggle && sudo ./install.sh
   sudo reboot
   ```
3. Plug the Pi into the laptop. After ~20–30 s of boot it shows up as
   "Generic USB Optical Mouse".

## Configuration

Edit `/etc/default/mouse-wiggler`, then `sudo systemctl restart mouse-wiggler`:

| Variable              | Default | Meaning                          |
|-----------------------|---------|----------------------------------|
| WIGGLE_MIN_INTERVAL   | 30      | min seconds between wiggles      |
| WIGGLE_MAX_INTERVAL   | 90      | max seconds between wiggles      |
| WIGGLE_DISTANCE       | 4       | pixels moved out and back        |

## Checking it

```bash
systemctl status usb-mouse-gadget mouse-wiggler
journalctl -u mouse-wiggler -f
ls /sys/class/udc            # should list e.g. 20980000.usb
```

On a Linux laptop: `lsusb` shows `1d6b:0104 Linux Foundation Multifunction Composite Gadget`.
On Windows it appears under Device Manager → Mice and other pointing devices.

## Tips

- **Safe unplugging:** the Pi loses power whenever you unplug it. Enable the
  read‑only overlay filesystem (`sudo raspi-config` → Performance → Overlay File System)
  so the SD card can't get corrupted.
- **Faster boot:** `sudo systemctl disable bluetooth hciuart`, and disable Wi‑Fi
  (`dtoverlay=disable-wifi` in config.txt) once you no longer need SSH.
- **Wi‑Fi:** the installer turns off Wi‑Fi power saving (via NetworkManager), which otherwise makes SSH to a Pi Zero W stall and drop.
- **Pause it:** `sudo systemctl stop mouse-wiggler` (the mouse stays enumerated, just idle).

## Files

- `usb-mouse-gadget.sh` – configfs setup of the HID mouse gadget (`up` / `down`)
- `wiggler.py` – sends the movements to `/dev/hidg0` (stdlib only)
- `systemd/` – services that start both at boot
- `install.sh` – enables the dwc2 overlay, modules and services

## License

MIT — see [LICENSE](LICENSE).
