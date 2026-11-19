"""Original procedural teaching assets, not the missing course originals.
Run with Python + Pillow. container.png is preserved from week 11.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

out = Path(__file__).parent
pattern = Image.new('RGB', (512,512))
for y in range(512):
    for x in range(512):
        tile = ((x+y)//32)%2
        pattern.putpixel((x,y), (28,138,179) if tile else (208,235,227))
d=ImageDraw.Draw(pattern)
for y in range(32,512,64):
    for x in range(32,512,64):
        d.ellipse((x-9,y-9,x+9,y+9), fill=(241,175,44))
pattern.save(out/'pattern.png')

# A prism/cube emblem. Supersampling and a narrow alpha blur soften its edge.
scale=4
rgb=Image.new('RGB',(512*scale,512*scale),(29,57,93))
draw=ImageDraw.Draw(rgb)
def polygon(points, color):
    draw.polygon([(x*scale,y*scale) for x,y in points],fill=color)
polygon([(256,100),(398,183),(256,266),(114,183)],(89,226,239))
polygon([(114,183),(256,266),(256,424),(114,341)],(25,111,199))
polygon([(256,266),(398,183),(398,341),(256,424)],(169,85,230))
mask=Image.new('L',rgb.size,0)
md=ImageDraw.Draw(mask)
md.polygon([(x*scale,y*scale) for x,y in [(256,100),(398,183),(398,341),(256,424),(114,341),(114,183)]],fill=255)
mask=mask.filter(ImageFilter.GaussianBlur(1.2*scale))
rgb=rgb.resize((512,512),Image.Resampling.LANCZOS)
mask=mask.resize((512,512),Image.Resampling.LANCZOS)
rgb.putalpha(mask)
rgb.save(out/'logo.png')
hist=mask.histogram()
print('pattern.png: 512x512 RGB; logo.png: 512x512 RGBA')
print(f'Logo alpha pixels: zero={hist[0]}, partial={sum(hist[1:255])}, opaque={hist[255]}')
