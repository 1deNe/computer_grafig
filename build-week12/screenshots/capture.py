"""Capture real OpenGL frames, convert to PNG and verify key rendering results.
Usage: python3 screenshots/capture.py [../path/to/cg]
Or from Windows: python screenshots/capture.py --wsl (renders in Ubuntu).
Requires Pillow. Always runs with this project's directory as the working dir.
"""
from pathlib import Path
import subprocess,sys
from PIL import Image, ImageChops, ImageStat

root=Path(__file__).resolve().parents[1]
via_wsl=len(sys.argv)>1 and sys.argv[1]=='--wsl'
app=Path(sys.argv[1]).resolve() if len(sys.argv)>1 and not via_wsl else root/'build-wsl/bin/cg'
prefix=['wsl','-d','Ubuntu','--exec','./build-wsl/bin/cg'] if via_wsl else [str(app)]
presets=[
    ('01-blend-0','blend-0'),('02-blend-05','blend-05'),('03-blend-1','blend-1'),
    ('04-broken-units','broken-units-0'),('04b-broken-units-1','broken-units-1'),
    ('05-wrong-id','wrong-id'),('06-multiply','multiply'),('07-add','add'),
    ('07b-clamp-add','clamp-add'),('08-decal','decal'),('09-gradient','gradient'),
    ('10-smoothstep','smoothstep'),('11-triple','triple'),('12-auto','auto'),
    ('13-faces','faces'),('14-rotate','rotate'),('15-wrong-id-third','wrong-id-third')]
logs=[]
for name,preset in presets:
    ppm=Path('screenshots')/(name+'.ppm')
    command=prefix+['--hidden','--frames','3','--preset',preset,'--time','1','--capture',ppm.as_posix()]
    result=subprocess.run(command,cwd=root,text=True,encoding='utf-8',errors='replace',capture_output=True)
    logs.append(f'=== {preset} ===\n{result.stdout}{result.stderr}')
    if result.returncode:
        (root/'screenshots/run-log.txt').write_text('\n'.join(logs),encoding='utf-8')
        raise RuntimeError(logs[-1])
    with Image.open(root/ppm) as im:
        im.save((root/ppm).with_suffix('.png'))
    (root/ppm).unlink()
    print('Captured:',name)
(root/'screenshots/run-log.txt').write_text('\n'.join(logs),encoding='utf-8')

def read(name):
    return Image.open(root/'screenshots'/(name+'.png')).convert('RGB')
def difference(a,b):
    return max(ImageStat.Stat(ImageChops.difference(a,b)).extrema, key=lambda x:x[1])[1]
a,b=read('01-blend-0'),read('03-blend-1')
checks=[]
def check(condition,label):
    if not condition: raise AssertionError(label)
    checks.append('PASS: '+label)
check(difference(a,b)>50,'Blend endpoints show different textures')
check(difference(read('02-blend-05'),Image.blend(a,b,.5))<=2,'GPU mix midpoint matches image average within rounding')
check(difference(read('04-broken-units'),b)==0,'Missing ActiveTexture at blend=0 samples pattern from unit 0')
check(difference(read('04b-broken-units-1'),read('05-wrong-id'))==0,'Unbound unit experiments agree')
black=read('04b-broken-units-1')
check(black.getpixel((black.width//2,black.height//2))==(0,0,0),'Missing texture at blend=1 gives a black cube')
check(difference(read('07-add'),read('07b-clamp-add'))<=1,'Add and clamped add agree on normalized framebuffer')
check(difference(read('08-decal'),a)>30,'Alpha logo changes the rendered cube')
check(difference(read('09-gradient'),read('10-smoothstep'))>10,'Linear and smooth spatial transitions differ')
check(difference(read('08-decal'),read('14-rotate'))>30,'Rotated decal changes rendered orientation')
(root/'screenshots/verification.txt').write_text('\n'.join(checks)+'\n',encoding='utf-8')
print('\n'.join(checks))
