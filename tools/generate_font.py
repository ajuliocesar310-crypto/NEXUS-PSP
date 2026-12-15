#!/usr/bin/env python3
"""Regenerate antialiased DejaVu Sans glyphs (requires Pillow and DejaVu Sans)."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
font_path = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
out = Path('src/font.h')
with out.open('w') as f:
    f.write('/* Generated from DejaVu Sans; see assets/DEJAVU-LICENSE.txt. */\n')
    for name, size, width, height in [('regular', 12, 13, 16), ('large', 18, 19, 23)]:
        font = ImageFont.truetype(font_path, size)
        f.write(f'static const unsigned char {name}_advance[224] = {{\n')
        f.write(','.join(str(max(1, round(font.getlength(chr(i))))) for i in range(32, 256)))
        f.write('\n};\n')
        f.write(f'static const unsigned char {name}_glyphs[224][{width*height}] = {{\n')
        for code in range(32, 256):
            im = Image.new('L', (width, height))
            ImageDraw.Draw(im).text((0, -2), chr(code), font=font, fill=255)
            f.write('{' + ','.join(str((v+8)//17) for v in im.getdata()) + '},\n')
        f.write('};\n')
