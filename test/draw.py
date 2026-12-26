"""Turns the fake game's draw list into pictures. Fonts are stand-ins; the game uses its own."""
import sys, pathlib
from PIL import Image, ImageDraw, ImageFont
W, H = (3840, 2160) if len(sys.argv) > 2 else (1920, 1080)      # any second word draws it the size of a 4K screen
for f in pathlib.Path(sys.argv[1]).glob('*.txt'):
    im = Image.new('RGB', (W, H), (150, 128, 104) if f.stem.startswith('six_') else (96, 122, 138)); 
    for line in f.read_text('utf-8').splitlines():
        t, *a = line.split('\t'); lay = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(lay)
        if t == 'R':
            x, y, w, h = map(float, a[:4]); d.rectangle([(x-w/2)*W, (y-h/2)*H, max((x-w/2)*W, (x+w/2)*W-1), max((y-h/2)*H, (y+h/2)*H-1)], fill=tuple(map(int, a[4:8])))
        elif t == 'S':     # a stand-in for the game's picture
            x, y, w, h = map(float, a[:4]); b = (x*W, y*H); d.rounded_rectangle([b[0]-w*W*.42, b[1]-h*H*.16, b[0]+w*W*.42, b[1]+h*H*.06], 6, outline=(255, 255, 255, 255), width=3); d.rectangle([b[0]-w*W*.3, b[1]+h*H*.06, b[0]-w*W*.18, b[1]+h*H*.32], fill=(255, 255, 255, 255))
        else:
            x, y, s = map(float, a[:3]); font = ImageFont.truetype('bahnschrift.ttf' if a[3] == '4' else 'arial.ttf', int(s*H*(0.062 if a[3]=='4' else 0.054)))
            w = d.textlength(a[9], font=font); d.text((x*W - (0, w/2, w)[int(a[8])], y*H + 3), a[9], font=font, fill=tuple(map(int, a[4:8])))
        im.paste(lay, (0, 0), lay)
    im.crop((0, 0, W, H) if f.stem.startswith('six_') else (0, 0, 1100 if f.stem == 'chaos' else 560, 560)).save(f.with_suffix('.png'))
