#!/usr/bin/env python3
"""Generate panel-specific antialiased ear atlases from the user's SVG.
Requires Inkscape + Pillow. Run from the assets directory."""
from PIL import Image
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
with TemporaryDirectory() as temp:
    png=Path(temp)/"ear.png"
    subprocess.run(["inkscape","ear.svg",f"--export-filename={png}","--export-width=220","--export-height=300"],check=True)
    im=Image.open(png).convert("RGBA")
    black=Image.new("RGBA",im.size,(0,0,0,255));black.alpha_composite(im);im=black.convert("RGB")
    lines=["/* User Figma SVG, antialiased individually for each native panel width. RGB565 over black. */"]
    for panel in (320,376,400):
        w,h=round(22*panel/320),round(30*panel/320)
        img=im.resize((w,h),Image.Resampling.LANCZOS)
        lines.append(f"#define EAR_W_{panel} {w}\n#define EAR_H_{panel} {h}\nstatic const uint16_t ear_{panel}[{w*h}]={{")
        vals=[((r>>3)<<11)|((g>>2)<<5)|(b>>3) for r,g,b in img.getdata()]
        for i in range(0,len(vals),12):lines.append(" "+",".join(f"0x{x:04x}" for x in vals[i:i+12])+",")
        lines.append("};")
    Path("ear_native.h").write_text("\n".join(lines)+"\n")
