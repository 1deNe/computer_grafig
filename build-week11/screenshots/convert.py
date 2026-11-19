from pathlib import Path
from PIL import Image
for file in Path(__file__).parent.glob('*.ppm'):
    with Image.open(file) as im:
        im.save(file.with_suffix('.png'))
