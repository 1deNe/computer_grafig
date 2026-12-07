"""Capture the eleven required OpenGL views and convert the app's PPM output to PNG."""
from pathlib import Path
import struct
import subprocess
import zlib

ROOT = Path(__file__).resolve().parent
APP = ROOT / "build-wsl" / "bin" / "cg"
OUT = ROOT / "screenshots"
CASES = [
    ("01-basic", "basic", 0.6),
    ("02-phong", "phong", 3.9),
    ("03-blinn", "blinn", 3.9),
    ("04-shin-2", "shin-2", 0.6),
    ("05-shin-32", "shin-32", 0.6),
    ("06-shin-256", "shin-256", 0.6),
    ("08-att-7", "att-7", 0),
    ("09-att-100", "att-100", 0),
    ("10-no-specmap", "no-specmap", 0.6),
    ("11-inverted-specmap", "inverted-specmap", 0.6),
]
MOVING_TIMES = [0.0, 1.8, 3.6]   # 07: three light positions side by side


def chunk(tag, payload):
    return struct.pack(">I", len(payload)) + tag + payload + struct.pack(
        ">I", zlib.crc32(tag + payload) & 0xffffffff)


def read_ppm(source):
    with source.open("rb") as f:
        assert f.readline() == b"P6\n"
        width, height = map(int, f.readline().split())
        assert f.readline() == b"255\n"
        rgb = f.read()
    assert len(rgb) == width * height * 3
    return width, height, rgb


def write_png(target, width, height, rgb):
    rows = b"".join(b"\0" + rgb[y*width*3:(y+1)*width*3] for y in range(height))
    data = b"\x89PNG\r\n\x1a\n"
    data += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(rows, 6))
    data += chunk(b"IEND", b"")
    target.write_bytes(data)


def half(width, height, rgb):
    """2x2 box downscale."""
    w2, h2 = width // 2, height // 2
    out = bytearray(w2 * h2 * 3)
    for y in range(h2):
        r0, r1 = (2*y) * width * 3, (2*y + 1) * width * 3
        for x in range(w2):
            for c in range(3):
                i = 2*x*3 + c
                out[(y*w2 + x)*3 + c] = (rgb[r0+i] + rgb[r0+i+3] + rgb[r1+i] + rgb[r1+i+3]) // 4
    return w2, h2, bytes(out)


def shot(preset, time, ppm):
    subprocess.run([str(APP), "--preset", preset, "--time", str(time),
                    "--capture", str(ppm)], cwd=ROOT, check=True)
    image = read_ppm(ppm)
    ppm.unlink()
    return image


def main():
    if not APP.exists():
        raise SystemExit("Build first: cmake -S . -B build-wsl && cmake --build build-wsl")
    OUT.mkdir(exist_ok=True)
    for name, preset, time in CASES:
        write_png(OUT / (name + ".png"), *shot(preset, time, OUT / (name + ".ppm")))
        print(name + ".png")
    parts = [half(*shot("moving", t, OUT / "moving.ppm")) for t in MOVING_TIMES]
    w, h = parts[0][0], parts[0][1]
    rows = []
    for y in range(h):
        rows.append(b"".join(p[2][y*w*3:(y+1)*w*3] for p in parts))
    write_png(OUT / "07-light-moving.png", w * len(parts), h, b"".join(rows))
    print("07-light-moving.png")


if __name__ == "__main__":
    main()
