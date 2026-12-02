#!/usr/bin/env python3
"""CG100+ images (assets/*.png) -> assets.c for the simulator, as RGB565 like
the calculator's.   mkassets.py ASSETS_DIR OUT.c
Every PNG is taken except the add-in's own icons (icon-*.png)."""
import glob
import os
import sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
out = ['#include <gint/display.h>']
for path in sorted(glob.glob(src + '/*.png')):
    name = os.path.basename(path)[:-4]
    if name.startswith('icon-'):
        continue
    im = Image.open(path).convert('RGB')
    w, h = im.size
    px = [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) for r, g, b in im.getdata()]
    out.append('static uint16_t const %s_px[] = {%s};' % (name, ','.join(map(str, px))))
    out.append('bopti_image_t const img_%s = {%d, %d, %s_px};' % (name, w, h, name))
open(dst, 'w').write('\n'.join(out) + '\n')
