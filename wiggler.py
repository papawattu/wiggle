#!/usr/bin/env python3
"""Mouse wiggler: sends occasional tiny relative mouse movements through the
USB HID gadget (/dev/hidg0). Each wiggle moves a few pixels and straight back,
so the pointer ends up where it started.

Configuration via environment (see /etc/default/mouse-wiggler):
  WIGGLE_DEVICE        HID gadget device            (default /dev/hidg0)
  WIGGLE_MIN_INTERVAL  min seconds between wiggles  (default 30)
  WIGGLE_MAX_INTERVAL  max seconds between wiggles  (default 90)
  WIGGLE_DISTANCE      pixels moved out and back    (default 4)
"""
import os
import random
import select
import signal
import struct
import sys
import time

DEVICE = os.environ.get("WIGGLE_DEVICE", "/dev/hidg0")
MIN_INTERVAL = float(os.environ.get("WIGGLE_MIN_INTERVAL", "30"))
MAX_INTERVAL = float(os.environ.get("WIGGLE_MAX_INTERVAL", "90"))
DISTANCE = max(1, int(os.environ.get("WIGGLE_DISTANCE", "4")))
STEP_DELAY = 0.015  # seconds between 1px steps — looks like natural motion


def log(msg):
    print(msg, flush=True)


def report(dx, dy, buttons=0, wheel=0):
    # matches the report descriptor: buttons byte, then signed X, Y, wheel
    return struct.pack("<Bbbb", buttons, dx, dy, wheel)


def send(fd, data, timeout=1.0):
    # host not reading (suspended / unplugged) → don't block forever
    _, writable, _ = select.select([], [fd], [], timeout)
    if not writable:
        raise TimeoutError("host not polling the HID endpoint")
    os.write(fd, data)


def wiggle(fd):
    dx, dy = random.choice([(1, 0), (-1, 0), (0, 1), (0, -1),
                            (1, 1), (1, -1), (-1, 1), (-1, -1)])
    for _ in range(DISTANCE):
        send(fd, report(dx, dy))
        time.sleep(STEP_DELAY)
    for _ in range(DISTANCE):
        send(fd, report(-dx, -dy))
        time.sleep(STEP_DELAY)


def main():
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    log(f"wiggler: {DEVICE}, every {MIN_INTERVAL:g}-{MAX_INTERVAL:g}s, {DISTANCE}px")
    fd = None
    while True:
        try:
            if fd is None:
                fd = os.open(DEVICE, os.O_RDWR | os.O_NONBLOCK)
                log("device opened")
            wiggle(fd)
        except (OSError, TimeoutError) as e:
            # ESHUTDOWN / EAGAIN / timeout: laptop asleep, unplugged or not enumerated yet
            log(f"send failed ({e}); retrying")
            if fd is not None:
                os.close(fd)
                fd = None
            time.sleep(5)
            continue
        time.sleep(random.uniform(MIN_INTERVAL, MAX_INTERVAL))


if __name__ == "__main__":
    main()
