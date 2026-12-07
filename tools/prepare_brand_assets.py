#!/usr/bin/env python3
"""Convert supplied, unchanged artwork to the fixed PNG sizes used by the app.

Requires Pillow only when regenerating assets. Normal builds use the checked-in
outputs. No cropping, retouching or generative changes are applied.
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
for source, target, opaque in (
    ('assets/brand/capa-original.png', 'assets/icon0.png', True),
    ('assets/brand/logo-original.png', 'assets/brand/logo.png', False),
):
    with Image.open(ROOT / source) as image:
        image = image.convert('RGBA')
        if image.width != image.height:
            raise ValueError('Expected square artwork; do not crop supplied images')
        image = image.resize((512, 512), Image.Resampling.LANCZOS)
        if opaque:
            background = Image.new('RGBA', image.size, (0, 0, 0, 255))
            image = Image.alpha_composite(background, image).convert('RGB')
        image.save(ROOT / target, format='PNG', optimize=True)
        print(f'{target}: {image.width}x{image.height} {image.mode}')
