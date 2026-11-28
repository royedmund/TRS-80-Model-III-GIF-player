#!/usr/bin/env python3
"""Prepare opaque non-interlaced GIFs for a panning 128x48 TRS-80 display."""
from pathlib import Path
from PIL import Image, ImageOps
import argparse
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('out',type=Path);p.add_argument('images',type=Path,nargs='+')
p.add_argument('--fit',action='store_true',help='fit to one viewport instead of preserving larger images')
a=p.parse_args()
if not 1<=len(a.images)<=32:p.error('provide 1–32 images')
a.out.mkdir(parents=True,exist_ok=True)
for i,src in enumerate(a.images,1):
    dest=a.out/f'PIC{i:03}.GIF'
    if dest.exists():p.error(f'{dest} already exists')
    with Image.open(src) as im:
        im=ImageOps.exif_transpose(im).convert('RGBA')
        bg=Image.new('RGBA',im.size,'black');bg.alpha_composite(im)
        im=ImageOps.contain(bg.convert('L'),(128,96) if a.fit else (256,192),Image.Resampling.LANCZOS)
        w=max(128,((im.width+7)//8)*8);h=max(96,((im.height+5)//6)*6)
        canvas=Image.new('L',(w,h));canvas.paste(im,((w-im.width)//2,(h-im.height)//2))
        canvas.save(dest,format='GIF',interlace=False,optimize=False)
    print(f'{dest}: {w}x{h} source, {w}x{h//2} effective pixels')
