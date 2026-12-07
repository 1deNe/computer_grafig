"""Бейнежазба: бағдарлама кадрларды PPM ретінде шығарады, скрипт оларды MP4-ке жинайды.

1) WSL:      ./build-wsl/bin/cg --video build-wsl/frames --seconds 36 --fps 15
2) Windows:  python make_video.py build-wsl/frames screenshots/demo.mp4 15
   (OpenCV керек: pip install opencv-python)

Сценарий: 0–19 с жарық көзі қатар бойымен бір айналып шығады (нүктелік жарық),
19 с-та P «басылады» — қалған уақытта прожектор режимі.
"""
from pathlib import Path
import sys

import cv2


def main():
    frames_dir = Path(sys.argv[1] if len(sys.argv) > 1 else "build-wsl/frames")
    target = Path(sys.argv[2] if len(sys.argv) > 2 else "screenshots/demo.mp4")
    fps = float(sys.argv[3]) if len(sys.argv) > 3 else 15.0
    frames = sorted(frames_dir.glob("frame*.ppm"))
    if not frames:
        raise SystemExit(f"No frames in {frames_dir}")
    first = cv2.imread(str(frames[0]))
    h, w = first.shape[:2]
    writer = cv2.VideoWriter(str(target), cv2.VideoWriter_fourcc(*"mp4v"), fps, (w, h))
    for f in frames:
        writer.write(cv2.imread(str(f)))
    writer.release()
    print(f"{target}: {len(frames)} frames, {len(frames) / fps:.1f} s")


if __name__ == "__main__":
    main()
