"""Generate an original, reproducible 512x512 RGB teaching texture (Pillow)."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
im = Image.new('RGB', (512,512), '#aa783e')
d = ImageDraw.Draw(im)
for y in range(512):
    for x in range(512):
        grain = ((x*17+y*11)%13)-6
        band = 12 if (y//64)%2 else 0
        im.putpixel((x,y),(170+grain-band,120+grain-band,62+grain))
for y in range(64,512,64): d.line((0,y,512,y), fill='#50351d', width=4)
d.rectangle((7,7,504,504),outline='#403326',width=20)
d.line((20,490,490,20),fill='#dfb36e',width=28)
d.rectangle((32,32,480,104),fill='#eee5cc')
d.rectangle((32,400,480,480),fill='#143e50')
try:
    font=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',38)
    small=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',24)
except OSError:
    font=ImageFont.load_default(size=38); small=ImageFont.load_default(size=24)
d.text((65,44),'TOP  /  WEEK 11',font=font,fill='#172d3b')
d.text((70,423),'UV  /  CONTAINER',font=font,fill='white')
d.polygon([(256,136),(214,188),(238,188),(238,260),(274,260),(274,188),(298,188)],fill='#143e50')
for y in range(288,384,8):
    for x in range(48,464,8):
        d.rectangle((x,y,x+7,y+7),fill='#e9d9a6' if (x//8+y//8)%2 else '#31465a')
d.text((48,264),'LEFT',font=small,fill='#152c3a')
d.text((386,264),'RIGHT',font=small,fill='#152c3a')
for x in (20,492):
    for y in (20,492): d.ellipse((x-5,y-5,x+5,y+5),fill='#ccd3d5')
im.save(Path(__file__).with_name('container.png'))
