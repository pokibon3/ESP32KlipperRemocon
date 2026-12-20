#!/usr/bin/env python3
"""The splash screen's "Pochitron2" logo -> LVGL image (8-bit alpha, C).

The font is the business card's (pochitron2 tools/card/mkpochi.py: Avenir
Next Heavy Italic, from macOS), set the same way (advance widths, no
kerning).  The font is not in this repository, only the picture drawn
from it; this script and ttfont.py (pochitron2 tools/card) remake it:

    python3 tools/mklogo.py 224 > components/plotter_remote/src/splash_logo.c
    python3 tools/mklogo.py 330 splash_logo_l > components/plotter_remote/src/splash_logo_l.c

(width in pixels, the C name: 320x240 and 480x320 screens).

POCHI_FONT (path:face) and POCHI_CARD (the folder of ttfont.py,
default ../pochitron2/tools/card) as in mkpochi.py.
Only the Python standard library is used.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.environ.get(
    'POCHI_CARD', os.path.join(HERE, '..', '..', 'pochitron2', 'tools', 'card')))
from ttfont import TTFont  # noqa: E402

FONT = os.environ.get('POCHI_FONT', '/System/Library/Fonts/Avenir Next.ttc:9')
TEXT = 'Pochitron2'
WIDTH = int(sys.argv[1]) if len(sys.argv) > 1 else 224
NAME = sys.argv[2] if len(sys.argv) > 2 else 'splash_logo'
SS = 4        # subsamples per pixel, each way
PAD = 1       # empty pixels around

fp, _, face = FONT.rpartition(':')
font = TTFont(fp, int(face))

# Outlines in em, x along the line (y up)
polys, x = [], 0.0
for ch in TEXT:
    for c in font.contours(ch, seg=0.004):
        polys.append([(x + px, py) for px, py in c])
    x += font.advance(ch)
x0 = min(p[0] for c in polys for p in c)
x1 = max(p[0] for c in polys for p in c)
y0 = min(p[1] for c in polys for p in c)
y1 = max(p[1] for c in polys for p in c)
scale = (WIDTH - 2 * PAD) / (x1 - x0)          # px per em
W = WIDTH
H = int((y1 - y0) * scale + 0.999) + 2 * PAD

# Pixel coordinates, y down
edges = []
for c in polys:
    pts = [((px - x0) * scale + PAD, (y1 - py) * scale + PAD) for px, py in c]
    for a, b in zip(pts, pts[1:] + pts[:1]):
        if a[1] != b[1]:
            edges.append((a, b))

cov = [[0] * W for _ in range(H)]
for sy in range(H * SS):
    y = (sy + 0.5) / SS
    xs = []
    for (ax, ay), (bx, by) in edges:
        if (ay <= y < by) or (by <= y < ay):
            xs.append((ax + (y - ay) * (bx - ax) / (by - ay), 1 if by > ay else -1))
    xs.sort()
    wind, start = 0, 0.0
    row = cov[sy // SS]
    for xv, d in xs:
        was = wind
        wind += d
        if was == 0 and wind != 0:
            start = xv
        elif was != 0 and wind == 0:
            # subsample columns whose centre is inside [start, xv)
            s = max(0, int(start * SS - 0.5 + 0.999999))
            e = min(W * SS, int(xv * SS - 0.5 + 0.999999))
            for sx in range(s, e):
                row[sx // SS] += 1

n = SS * SS
alpha = bytes(min(255, (v * 255 + n // 2) // n) for r in cov for v in r)

out = sys.stdout
out.write('// "%s" in %s, %dx%d, 8-bit alpha: made by tools/mklogo.py\n'
          '// (the business card\'s logo font; see there).  Do not edit.\n'
          '#include "lvgl.h"\n\n' % (TEXT, font.name(), W, H))
out.write('static const uint8_t %s_map[] = {\n' % NAME)
for i in range(0, len(alpha), 16):
    out.write('    ' + ', '.join('0x%02x' % b for b in alpha[i:i + 16]) + ',\n')
out.write('};\n\n')
out.write('const lv_img_dsc_t %s = {\n'
          '    .header = {.cf = LV_IMG_CF_ALPHA_8BIT, .always_zero = 0,\n'
          '               .reserved = 0, .w = %d, .h = %d},\n'
          '    .data_size = sizeof(%s_map),\n'
          '    .data = %s_map,\n'
          '};\n' % (NAME, W, H, NAME, NAME))
sys.stderr.write('%s: %dx%d, %.1f px/em\n' % (font.name(), W, H, scale))
