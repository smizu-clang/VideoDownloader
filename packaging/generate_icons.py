"""Render the VideoDownloader icon as PNG and Windows ICO using the standard library."""

import math
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RESOURCES = ROOT / "resources"
SIZES = (16, 32, 48, 64, 128, 256)


def segment_distance(x, y, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    t = max(0, min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(x - ax - t * dx, y - ay - t * dy)


def sample(x, y):
    # Rounded tile and the same symbols as the SVG master.
    dx, dy = max(68 - x, 0, x - 188), max(68 - y, 0, y - 188)
    if math.hypot(dx, dy) > 58:
        return (0, 0, 0, 0)
    t = min(1, max(0, (x + y - 20) / 472))
    stops = ((0, (114, 230, 255)), (.52, (67, 137, 220)), (1, (112, 69, 184)))
    left, right = (stops[0], stops[1]) if t <= .52 else (stops[1], stops[2])
    f = (t - left[0]) / (right[0] - left[0])
    color = [left[1][i] * (1 - f) + right[1][i] * f for i in range(3)]
    if 32 <= x <= 222 and 23 <= y <= 65 - 13 * (x - 32) / 190:
        color = [c * .78 + 255 * .22 for c in color]
    triangle = 75 <= x <= 157 and abs(y - 110) <= 48 * (157 - x) / 82
    strokes = ((175, 132, 175, 191), (151, 170, 175, 194),
               (175, 194, 199, 170), (148, 211, 202, 211))
    if triangle or any(segment_distance(x, y, *line) <= 6.5 for line in strokes):
        color = [255, 255, 255]
    return (*color, 255)


def png(size):
    samples = 4 if size <= 64 else 2
    rows = bytearray()
    for y in range(size):
        rows.append(0)
        for x in range(size):
            pixels = [sample((x + (sx + .5) / samples) * 256 / size,
                             (y + (sy + .5) / samples) * 256 / size)
                      for sy in range(samples) for sx in range(samples)]
            alpha = sum(p[3] for p in pixels)
            rows.extend(round(sum(p[c] * p[3] for p in pixels) / alpha) if alpha else 0 for c in range(3))
            rows.append(round(alpha / len(pixels)))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def main():
    images = [png(size) for size in SIZES]
    for size, image in zip(SIZES, images):
        (RESOURCES / f"VideoDownloader-{size}.png").write_bytes(image)
    (RESOURCES / "VideoDownloader.png").write_bytes(images[-1])
    offset = 6 + 16 * len(images)
    entries = bytearray(struct.pack("<HHH", 0, 1, len(images)))
    for size, image in zip(SIZES, images):
        entries.extend(struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(image), offset))
        offset += len(image)
    (RESOURCES / "VideoDownloader.ico").write_bytes(entries + b"".join(images))


if __name__ == "__main__":
    main()
