"""Тапсырмадағы 7 скриншотты түсіреді: бағдарлама PPM жазады, скрипт оны PNG-ге айналдырады.

Іске қосу (WSL):  python3 capture_screenshots.py
Алдымен жинау керек: cmake -S . -B build-wsl && cmake --build build-wsl
"""
from pathlib import Path
import struct
import subprocess
import zlib

ROOT = Path(__file__).resolve().parent
APP = ROOT / "build-wsl" / "bin" / "cg"
OUT = ROOT / "screenshots"
CASES = [                      # (файл, --preset, --time)
    ("01-stand", "stand", 0.0),                # жарық ортада (x = 0)
    ("02-phong", "phong", 0.0),
    ("03-blinn", "blinn", 0.0),
    ("04-no-specmap", "no-specmap", 0.0),
    ("05-no-attenuation", "no-attenuation", 0.0),
    ("06-spotlight", "spotlight", 0.0),
    ("07-closeup-E", "closeup-E", None),       # уақытты бағдарлама өзі таңдайды: жарық E алдында
]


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


def main():
    if not APP.exists():
        raise SystemExit("Build first: cmake -S . -B build-wsl && cmake --build build-wsl")
    OUT.mkdir(exist_ok=True)
    for name, preset, time in CASES:
        ppm = OUT / (name + ".ppm")
        cmd = [str(APP), "--preset", preset, "--capture", str(ppm)]
        if time is not None:
            cmd += ["--time", str(time)]
        subprocess.run(cmd, cwd=ROOT, check=True)
        write_png(OUT / (name + ".png"), *read_ppm(ppm))
        ppm.unlink()
        print(name + ".png")


if __name__ == "__main__":
    main()
