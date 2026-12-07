"""Build assets/container_specular.png from assets/container.png.

Metal frame and rivets -> white (shiny), painted parts -> grey, wood -> black.
"""
from pathlib import Path
import random
from PIL import Image

ROOT = Path(__file__).resolve().parent
src = Image.open(ROOT / "assets" / "container.png").convert("RGB")
w, h = src.size
out = Image.new("L", (w, h))
rng = random.Random(14)
frame = (64, 51, 38)
for y in range(h):
    for x in range(w):
        r, g, b = src.getpixel((x, y))
        edge = min(x, y, w - 1 - x, h - 1 - y)
        near_frame = abs(r - frame[0]) + abs(g - frame[1]) + abs(b - frame[2]) < 24
        grey = max(r, g, b) - min(r, g, b) < 20 and r > 150
        if (edge < 34 and near_frame) or grey:
            v = 225 + rng.randint(-25, 25)          # steel: frame and rivets
        elif max(r, g, b) - min(r, g, b) < 60 and (r > 200 or b > g):
            v = 110 + rng.randint(-10, 10)           # lacquered labels: partly shiny
        else:
            v = rng.randint(0, 14)                  # raw wood: almost matte
        out.putpixel((x, y), max(0, min(255, v)))
out.convert("RGB").save(ROOT / "assets" / "container_specular.png")
print("container_specular.png", out.size)
