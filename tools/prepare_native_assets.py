#!/usr/bin/env python3
"""Bake a redistributable font atlas and original logo for the CPU renderer.

Run with a Python installation containing Pillow. Output is deterministic and
contains no platform code. The normal build embeds the checked-in .bin file.
"""
from pathlib import Path
import struct
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parent.parent
font=ImageFont.truetype(str(root/'assets/fonts/DejaVuSans.ttf'),40,layout_engine=ImageFont.Layout.BASIC)
# Latin-1 covers the Portuguese interface. Positions use a fixed cell, advances
# retain the original proportional spacing. Offsets are part of the file format.
atlas=Image.new('L',(16*56,14*64))
draw=ImageDraw.Draw(atlas)
advances=[]
for cp in range(32,256):
    i=cp-32
    cell=Image.new('L',(56,64))
    ImageDraw.Draw(cell).text((4,0),chr(cp) if cp<127 or cp>=160 else '?',font=font,fill=255,anchor='la')
    atlas.paste(cell,((i%16)*56,(i//16)*64))
    advances.append(round(font.getlength(chr(cp))))
logo=Image.open(root/'assets/brand/logo.png').convert('RGBA')
data=b'CUI1'+struct.pack('<224H',*advances)+atlas.tobytes()+logo.tobytes()
(root/'assets/native-ui.bin').write_bytes(data)
print('Native assets:',len(data),'bytes')
