"""Draws the icon of the port: skyline of Manhattan before a sun with the sign for radiation. Our own drawing, nothing of it comes from the game.
python -I port/tools/icon.py [--check]     Writes port/icon/ and the drawables of the Android app from the shapes below. Needs rsvg-convert; a build only takes the files."""
import math, struct, subprocess, sys
from pathlib import Path
PORT = Path(__file__).resolve().parents[1]
SKY = [(0, '#7ac62a'), (.42, '#5da31f'), (.72, '#1f4d14'), (1, '#0a180b')]             # from the middle of the sun outwards
SUN = [(0, '#fff06a'), (.6, '#ffc21a'), (1, '#f08a00')]
X, Y, R = 54, 47, 26                                                # sun; the picture has 108 x 108 units, and Android always shows the circle of 33 around its middle
DARK, FAR, LIGHT = '#0b0f0c', '#1d3f14', '#ffd23c'

# x, width, top of the houses
BACK = [(0, 9, 70), (9, 8, 62), (17, 7, 66), (24, 8, 57), (32, 8, 63), (40, 9, 60), (62, 8, 60), (70, 8, 55), (78, 9, 62), (87, 8, 57), (95, 13, 66)]
FRONT = [(0, 13, 80), (13, 9, 72), (22, 9, 76), (31, 9, 66), (40, 7, 73), (61, 8, 70), (69, 10, 64), (79, 8, 73), (87, 9, 68), (96, 12, 78)]
TOWER = 'M46 108V78H47.8V69H49.6V63H51.2V59.5H52.6V57H53.5V53.6H54.5V57H55.4V59.5H56.8V63H58.4V69H60.2V78H62V108Z'     # stands for the lower blade of the sign
WINDOWS = [(33.5, 70), (36.5, 74), (33.5, 78), (71.5, 68), (75, 72), (71.5, 76), (52, 71), (55, 74.5), (15.5, 76), (90, 72), (92.5, 76), (55, 78), (24.5, 80), (81.5, 77), (42.5, 77), (64, 74)]


def houses(rows): return 'M0 108' + ''.join(f'V{t}H{x + w}' for x, w, t in rows) + 'V108Z'


def disc(r): return f'M{X - r} {Y}a{r} {r} 0 1 0 {2 * r} 0a{r} {r} 0 1 0 {-2 * r} 0Z'


def blade(middle, a=7.5, b=21.5):
    """One of the three blades: 60 degrees wide, round the direction middle"""
    p = lambda r, d: f'{X + r * math.cos(math.radians(d)):.2f} {Y - r * math.sin(math.radians(d)):.2f}'
    return f'M{p(a, middle - 30)}L{p(b, middle - 30)}A{b} {b} 0 0 0 {p(b, middle + 30)}L{p(a, middle + 30)}A{a} {a} 0 0 1 {p(a, middle - 30)}Z'


SIGN = disc(4.6) + ''.join(blade(d) for d in (30, 150)); LIGHTS = ''.join(f'M{x} {y}h1.6v2.2h-1.6Z' for x, y in WINDOWS)
SHAPES = [(disc(R), SUN), (SIGN, DARK), (houses(BACK), FAR), (houses(FRONT) + TOWER, DARK), (LIGHTS, LIGHT)]
GLOW = 62                                                           # radius of the light in the sky


def svg(shape):
    """shape: circle or square with round corners; both show the 72 units in the middle"""
    grad = lambda i, r, s: f'<radialGradient id="{i}" gradientUnits="userSpaceOnUse" cx="{X}" cy="{Y}" r="{r}">' + ''.join(f'<stop offset="{o}" stop-color="{c}"/>' for o, c in s) + '</radialGradient>'
    clip = '<circle cx="54" cy="54" r="36"/>' if shape == 'circle' else '<rect x="18" y="18" width="72" height="72" rx="14"/>'
    body = ''.join(f'<path d="{d}" fill="{"url(#sun)" if f is SUN else f}"/>' for d, f in SHAPES)
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="18 18 72 72"><defs>{grad("sky", GLOW, SKY)}{grad("sun", R, SUN)}<clipPath id="c">{clip}</clipPath></defs><g clip-path="url(#c)"><path d="M0 0H108V108H0Z" fill="url(#sky)"/>{body}</g></svg>\n'


def drawable(shapes, note):
    def path(d, f):
        if isinstance(f, str): return f'    <path android:pathData="{d}" android:fillColor="{f}" />\n'
        items = ''.join(f'                <item android:offset="{o}" android:color="{c}" />\n' for o, c in f)
        return f'    <path android:pathData="{d}">\n        <aapt:attr name="android:fillColor">\n            <gradient android:type="radial" android:centerX="{X}" android:centerY="{Y}" android:gradientRadius="{R if f is SUN else GLOW}">\n{items}            </gradient>\n        </aapt:attr>\n    </path>\n'
    return f'''<?xml version="1.0" encoding="utf-8"?>
<!-- {note} Made by port/tools/icon.py -->
<vector xmlns:android="http://schemas.android.com/apk/res/android" xmlns:aapt="http://schemas.android.com/aapt"
    android:width="108dp" android:height="108dp" android:viewportWidth="108" android:viewportHeight="108">
{''.join(path(*s) for s in shapes)}</vector>
'''


ADAPTIVE = '''<?xml version="1.0" encoding="utf-8"?>
<!-- Made by port/tools/icon.py -->
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@drawable/icon_background" />
    <foreground android:drawable="@drawable/icon_foreground" />
    <monochrome android:drawable="@drawable/icon_monochrome" />
</adaptive-icon>
'''


def files():
    png = lambda size: subprocess.run(['rsvg-convert', '-w', str(size), '-h', str(size)], input=svg('square').encode(), stdout=subprocess.PIPE, check=True).stdout
    sizes = (16, 20, 24, 32, 40, 48, 64, 128, 256); images = [png(s) for s in sizes]; at = 6 + 16 * len(sizes); ico = struct.pack('<3H', 0, 1, len(sizes))
    for s, b in zip(sizes, images): ico += struct.pack('<4B2H2I', s % 256, s % 256, 0, 0, 1, 32, len(b), at); at += len(b)
    ico += b''.join(images)
    res = 'android/src/main/res/'
    return {'icon/dukemp.svg': svg('square').encode(), 'icon/dukemp.png': images[-1], 'icon/dukemp.ico': ico, res + 'mipmap-anydpi-v26/icon.xml': ADAPTIVE.encode(), res + 'mipmap-xxxhdpi/icon.png': png(192),     # the picture is for Android before 8
           
            res + 'drawable/icon_background.xml': drawable([('M0 0H108V108H0Z', SKY)], 'The sky.').encode(), res + 'drawable/icon_foreground.xml': drawable(SHAPES, 'Sun and city.').encode(),
            # one colour, chosen by the system: the sign above the city
            res + 'drawable/icon_monochrome.xml': drawable([(SIGN, '#ffffff'), (houses(FRONT) + TOWER, '#ffffff')], 'For icons in the colours of the system.').encode()}


for name, data in files().items():
    p = PORT / name
    if '--check' in sys.argv: print('same ' if p.exists() and p.read_bytes() == data else 'OTHER', name); continue
    p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(data); print(f'{len(data):>7,}  {name}')
