# Build an 8-bit coverage atlas from Nicolas's OG UI Rounded Medium (V5).
# Usage: python3 gen_glyphs.py /path/to/OG-UI-Rounded-Medium.otf
import sys
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
out=Path(__file__).with_name("glyphs.h")
chars=''.join(chr(x) for x in range(32,96))
with out.open('w') as o:
    o.write("/* Generated glyph coverage: OG UI Rounded Medium V5 by Nicolas Franck Pauly. */\n")
    o.write("typedef struct { uint16_t offset; uint8_t w,h,advance; } cl_glyph;\n")
    for name,size in [('big',19),('small',10)]:
        font=ImageFont.truetype(sys.argv[1],size)
        data=[]; table=[]
        for ch in chars:
            w=max(1,round(font.getlength(ch)))
            h=size+1
            im=Image.new('L',(w,h))
            ImageDraw.Draw(im).text((0,0),ch,font=font,fill=255)
            table.append((len(data),w,h,w))
            data.extend(im.getdata())
        assert len(data)<65536
        o.write(f"static const cl_glyph cl_{name}_glyphs[64] = {{\n")
        for g in table:o.write("{%d,%d,%d,%d},\n"%g)
        o.write("};\n")
        o.write(f"static const uint8_t cl_{name}_alpha[] = {{\n")
        for i in range(0,len(data),32):o.write(','.join(str(v) for v in data[i:i+32])+',\n')
        o.write("};\n")
