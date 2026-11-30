"""Capture the nine required OpenGL views and convert the app's PPM output to PNG."""
from pathlib import Path
import struct
import subprocess
import zlib

ROOT = Path(__file__).resolve().parent
APP = ROOT / "build-wsl" / "bin" / "cg"
OUT = ROOT / "screenshots"
CASES = [
    ("01-basic", "basic", 0),
    ("02-light-moving", "moving", 1.5),
    ("03-no-max", "no-max", 0),
    ("04-wrong-normal", "wrong-normal", 0),
    ("05-right-normal", "right-normal", 0),
    ("06-ambient-0", "ambient-0", 0),
    ("07-ambient-05", "ambient-05", 0),
    ("08-gouraud", "gouraud", 0),
    ("09-phong", "phong", 0),
]

def chunk(tag, payload):
    return struct.pack(">I", len(payload)) + tag + payload + struct.pack(
        ">I", zlib.crc32(tag + payload) & 0xffffffff)

def ppm_to_png(source, target):
    with source.open("rb") as f:
        assert f.readline() == b"P6\n"
        width, height = map(int, f.readline().split())
        assert f.readline() == b"255\n"
        rgb = f.read()
    assert len(rgb) == width * height * 3
    rows = b"".join(b"\0" + rgb[y*width*3:(y+1)*width*3] for y in range(height))
    data = b"\x89PNG\r\n\x1a\n"
    data += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(rows, 6))
    data += chunk(b"IEND", b"")
    target.write_bytes(data)

def main():
    if not APP.exists():
        raise SystemExit("Build first: cmake -S . -B build-wsl && cmake --build build-wsl")
    OUT.mkdir(exist_ok=True)
    for name, preset, time in CASES:
        ppm = OUT / (name + ".ppm")
        subprocess.run([str(APP), "--preset", preset, "--time", str(time),
                        "--capture", str(ppm)], cwd=ROOT, check=True)
        ppm_to_png(ppm, OUT / (name + ".png"))
        ppm.unlink()
        print(name + ".png")

if __name__ == "__main__":
    main()
