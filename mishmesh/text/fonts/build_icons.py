#!/usr/bin/env python3
import re, sys, urllib.request
from pathlib import Path
from PIL import Image, ImageDraw, ImageChops

SS, GRID, SIZE = 8, 24, 12
ICONS = [
    ("Pin",     "map-pin", 0xE02A),
    ("Wrench",  "tools",   0xE02B),
    ("Gamepad", "gamepad", 0xE02C),
]

def subpaths(d):
    toks = re.findall(r'[MmLlHhVvZz]|[-+]?\d*\.?\d+', d)
    i, x, y, start, poly, out = 0, 0.0, 0.0, (0,0), [], []
    cmd = None
    while i < len(toks):
        t = toks[i]
        if t in 'MmLlHhVvZz':
            cmd = t; i += 1
            if cmd in 'Zz':
                if poly: out.append(poly); poly = []
                x, y = start
            continue
        n = float(t)
        if cmd in 'Mm':
            x = n if cmd=='M' else x+n; y = float(toks[i+1]) if cmd=='M' else y+float(toks[i+1]); i+=2
            start=(x,y); poly=[(x,y)]; cmd='L' if cmd=='M' else 'l'
        elif cmd in 'Ll':
            nx = n if cmd=='L' else x+n; ny = float(toks[i+1]) if cmd=='L' else y+float(toks[i+1]); i+=2
            x,y = nx,ny; poly.append((x,y))
        elif cmd in 'Hh':
            x = n if cmd=='H' else x+n; i+=1; poly.append((x,y))
        elif cmd in 'Vv':
            y = n if cmd=='V' else y+n; i+=1; poly.append((x,y))
    if poly: out.append(poly)
    return out

def raster(d):
    polys = subpaths(d)
    img = Image.new('L', (GRID*SS, GRID*SS), 0)
    dr = ImageDraw.Draw(img)
    for poly in polys:
        if len(poly) >= 3:
            dr.polygon([(px*SS, py*SS) for px,py in poly], fill=255)
    img = img.resize((SIZE, SIZE), Image.BOX)
    # Threshold FIRST, then center the actual visible pixels
    img = img.point(lambda v: 255 if v >= 96 else 0)
    bbox = img.getbbox()
    if bbox:
        x0, y0, x1, y1 = bbox
        w, h = x1 - x0, y1 - y0
        new = Image.new('L', (SIZE, SIZE), 0)
        new.paste(img.crop(bbox), ((SIZE - w) // 2, (SIZE - h) // 2))
        img = new
    return img

def bdf_glyph(name, cp, img):
    rows = []
    px = img.load()
    for yy in range(SIZE):
        bits = 0
        for xx in range(SIZE):
            if px[xx,yy] >= 96:
                bits |= 1 << (15 - xx)
        rows.append("%04X" % bits)
    return (f"STARTCHAR {name}\nENCODING {cp}\nSWIDTH 1000 0\nDWIDTH {SIZE} 0\n"
            f"BBX {SIZE} {SIZE} 0 0\nBITMAP\n" + "\n".join(rows) + "\nENDCHAR\n")

_here = Path(__file__).parent
out = []
for nm, svg, cp in ICONS:
    local = _here / f"{svg}.svg"
    if local.exists():
        data = local.read_text()
    else:
        url = f"https://github.com/halfmage/pixelarticons/raw/master/svg/{svg}.svg"
        data = urllib.request.urlopen(url).read().decode()
    ds = re.findall(r'd="([^"]+)"', data)
    img = raster(" ".join(ds))
    g = bdf_glyph(nm, cp, img)
    out.append(g)
    # ASCII preview
    print(f"--- {nm} ---", file=sys.stderr)
    for line in g.splitlines():
        if len(line)==4 and all(c in "0123456789ABCDEF" for c in line):
            v = int(line,16)
            print("".join('#' if v&(1<<(15-i)) else '.' for i in range(16)), file=sys.stderr)

hdr = f"STARTFONT 2.1\nFONT pixelicons\nSIZE {SIZE} 75 75\nFONTBOUNDINGBOX {SIZE} {SIZE} 0 0\nSTARTPROPERTIES 2\nFONT_ASCENT {SIZE}\nFONT_DESCENT 0\nENDPROPERTIES\nCHARS {len(out)}\n"
open("Icons3.bdf","w").write(hdr + "".join(out) + "ENDFONT\n")
print("wrote Icons3.bdf", file=sys.stderr)