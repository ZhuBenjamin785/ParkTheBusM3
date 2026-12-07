"""OpenMV N6, firmware 5.x. Measure thresholds and mirror mask on the field."""
import struct
import csi
from machine import UART

# Threshold order is also the wire order: ball, blue goal, yellow goal.
THRESHOLDS = [(25, 95, 12, 85, 16, 105), (8, 75, -15, 55, -95, -16),
              (40, 100, -45, 10, 24, 110)]
MIRROR = (160, 120, 148, 110)  # center x/y, usable horizontal/vertical radii
MIN_PIXELS = (12, 30, 30)


def in_field(blob):
    # An ellipse is convex. If all four corners are inside, every pixel is inside.
    cx, cy, rx, ry = MIRROR
    dx = max(abs(blob.x - cx), abs(blob.x + blob.w - 1 - cx))
    dy = max(abs(blob.y - cy), abs(blob.y + blob.h - 1 - cy))
    return (dx / rx) ** 2 + (dy / ry) ** 2 <= 1


def observations(frame):
    best = [None, None, None]
    for blob in frame.find_blobs(THRESHOLDS, pixels_threshold=12, area_threshold=16, merge=False):
        if blob.code not in (1, 2, 4) or not in_field(blob):
            continue
        slot = (1, 2, 4).index(blob.code)
        if blob.pixels >= MIN_PIXELS[slot] and (best[slot] is None or blob.pixels > best[slot].pixels):
            best[slot] = blob
    return best


def packet(kind, sequence, blob):
    x, y, area = (65535, 65535, 0) if blob is None else (blob.cx, blob.cy, min(blob.pixels, 65535))
    payload = struct.pack(">BBHHH", kind, sequence, x, y, area)
    crc = 0
    for value in payload:
        crc ^= value
        for _ in range(8):
            crc = ((crc << 1) ^ (0x07 if crc & 0x80 else 0)) & 255
    return payload + bytes([crc])


def run():
    cam = csi.CSI()
    cam.reset()
    cam.pixformat(csi.RGB565)
    cam.framesize(csi.QVGA)
    cam.snapshot(time=1500)
    uart = UART(3, baudrate=115200)
    sequence = 0
    while True:
        targets = observations(cam.snapshot())
        uart.write(b"".join([packet(0xB6 + i, sequence, b) for i, b in enumerate(targets)]))
        sequence = (sequence + 1) & 255


if __name__ == "__main__":
    run()
