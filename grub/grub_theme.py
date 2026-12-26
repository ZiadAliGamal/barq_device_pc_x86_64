"""Barq OS' theme for the installed GRUB: deep slate background, the B monogram, royal blue selection.

It takes the place of upstream's device/pc/pc_x86_64/iso/grub_theme.py: patches/device/pc/pc_x86_64 puts this
folder first on build_iso.py's module path. build_iso.py packs what write_theme() makes, with the menu's fonts,
into the signed GRUB image, because Secure Boot refuses fonts and pictures read from the disk.

  python3 grub/grub_theme.py --write DIR    the theme files alone; iso/test_grub_menu.py shows the menu in QEMU

GRUB's boot_menu is one column with an icon per entry (the class pc-installd writes: barq, os, windows,
settings). Each text size has its own theme-<px>.txt, because GRUB only takes pixels for row heights and icons.
"""
import argparse
from math import cos, pi, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

# The names build_iso.py, pc-installd and upstream's tests use.
THEME_DIR = 'theme'
FONT_FAMILY = 'PC Mono'

NIGHT, ROYAL, WHITE = '#0F172A', '#2563EB', '#FFFFFF'
TEXT, HINT = '#CBD5E1', '#94A3B8'
GLYPH = '#94A3B8'
SELECTION = (24, 48, 104)   # ROYAL at about a third over NIGHT

ASSETS = Path(__file__).resolve().parent / 'assets'
WORDMARK = ASSETS / 'barq_logo_horizontal_dark.png'
ICON_PX = 128
CORNER_PX = 8       # corner of the selection's nine slices; GRUB draws them outside the row
ROW_GAP = 4         # between the selection and the next row
SMOOTH = 4          # supersampling of the drawn shapes
SLICES = {'nw': (0, 0), 'n': (1, 0), 'ne': (2, 0), 'w': (0, 1), 'c': (1, 1), 'e': (2, 1),
          'sw': (0, 2), 's': (1, 2), 'se': (2, 2)}
# 12:5, scaled by GRUB to the screen's height and cut on the right, so it covers 4:3 to 21:9. The logo stays in
# the left 0.48 of the height, which is left of the menu (40% of the width) on every one of those screens.
CANVAS = (2400, 1000)
LOGO_BOX = (60, 330, 470, 670)
GLOW_CENTER, GLOW_RADIUS, GLOW_ALPHA = (265, 500), 520, 0.34


def rgb(color):
    return tuple(int(color[i:i + 2], 16) for i in (1, 3, 5))


def font_name(px):
    """The name grub2-mkfont writes into the pf2 for -n FONT_FAMILY: family, style and size."""
    return f'{FONT_FAMILY} Regular {px}'


def theme_path(px):
    return f'{THEME_DIR}/pc-{px}.txt'


def theme_text(px):
    """pc-<px>.txt: the logo on the left (background), the entries on the right, the countdown under them."""
    font = font_name(px)
    height = px * 2
    return f'''# Barq OS. Written by device/barq/barq_x86_64/grub/grub_theme.py
desktop-color: "{NIGHT}"
desktop-image: "background.png"
desktop-image-scale-method: "fitheight"
desktop-image-h-align: "left"
desktop-image-v-align: "center"
title-text: ""
terminal-font: "{font}"

+ boot_menu {{
    left = 40%
    top = 20%
    width = 54%
    height = 60%
    item_font = "{font}"
    selected_item_font = "{font}"
    item_color = "{TEXT}"
    selected_item_color = "{WHITE}"
    item_height = {height}
    item_padding = {px // 2}
    item_icon_space = {px // 2}
    icon_width = {px * 3 // 2}
    icon_height = {px * 3 // 2}
    item_spacing = {CORNER_PX * 2 + ROW_GAP}
    selected_item_pixmap_style = "select_*.png"
}}

+ label {{
    id = "__timeout__"
    left = 40%
    top = 84%
    width = 54%
    height = {height}
    font = "{font}"
    color = "{HINT}"
    align = "left"
    text = "Starting in %d s"
}}
'''


def smooth(size, draw):
    """An antialiased size x size picture: draw(ImageDraw, s) at SMOOTH times the size, scaled down."""
    big = Image.new('RGBA', (size * SMOOTH, size * SMOOTH), (*rgb(GLYPH), 0))
    draw(ImageDraw.Draw(big), size * SMOOTH)
    return big.resize((size, size), Image.LANCZOS)


def draw_gear(d, s):
    points = []
    for i in range(16):
        radius = s * (0.42 if i % 2 == 0 else 0.31)
        for step in (0, 0.5):
            angle = (i + step) * pi / 8
            points.append((s / 2 + radius * cos(angle), s / 2 + radius * sin(angle)))
    d.polygon(points, fill=GLYPH)
    d.ellipse([s * 0.36, s * 0.36, s * 0.64, s * 0.64], fill=(*rgb(GLYPH), 0))


def draw_computer(d, s):
    d.rounded_rectangle([s * 0.1, s * 0.16, s * 0.9, s * 0.68], radius=s * 0.08, outline=GLYPH, width=round(s * 0.07))
    d.rectangle([s * 0.46, s * 0.68, s * 0.54, s * 0.8], fill=GLYPH)
    d.rounded_rectangle([s * 0.3, s * 0.78, s * 0.7, s * 0.86], radius=s * 0.04, fill=GLYPH)


def draw_background():
    """Deep slate with a royal blue glow behind the wordmark."""
    width, height = CANVAS
    y, x = np.mgrid[0:height, 0:width].astype(np.float32)
    far = np.hypot(x - GLOW_CENTER[0], y - GLOW_CENTER[1]) / GLOW_RADIUS
    glow = (np.clip(1 - far, 0, 1) ** 2 * GLOW_ALPHA)[..., None]
    base = np.array(rgb(NIGHT), np.float32) * (1 - glow) + np.array(rgb(ROYAL), np.float32) * glow
    # Half a step of noise hides the bands an 8-bit gradient this dark would show.
    noise = np.random.default_rng(7).random((height, width, 1), np.float32)
    canvas = Image.fromarray((base + noise).clip(0, 255).astype(np.uint8), 'RGB')
    logo = Image.open(WORDMARK).convert('RGBA')
    left, top, right, bottom = LOGO_BOX
    logo.thumbnail((right - left, bottom - top), Image.LANCZOS)
    canvas.paste(logo, (left + (right - left - logo.width) // 2, top + (bottom - top - logo.height) // 2), logo)
    return canvas


def draw_selection():
    """{slice: picture} of a rounded bar: slate tinted with royal blue, so the B stands out, and a royal blue edge."""
    side = CORNER_PX * 3
    bar = Image.new('RGBA', (side * SMOOTH, side * SMOOTH), (*rgb(ROYAL), 0))
    ImageDraw.Draw(bar).rounded_rectangle([0, 0, side * SMOOTH - 1, side * SMOOTH - 1], radius=CORNER_PX * SMOOTH,
                                          fill=(*SELECTION, 255), outline=(*rgb(ROYAL), 255), width=2 * SMOOTH)
    bar = bar.resize((side, side), Image.LANCZOS)
    c = CORNER_PX
    return {name: bar.crop((x * c, y * c, (x + 1) * c, (y + 1) * c)) for name, (x, y) in SLICES.items()}


def write_theme(out, logo, sizes):
    """out/pc-<px>.txt for each size and the pictures they share. logo: the B monogram, the icon of our entry."""
    out = Path(out)
    (out / 'icons').mkdir(parents=True, exist_ok=True)
    draw_background().save(out / 'background.png')
    mark = Image.open(logo).convert('RGBA')
    mark.thumbnail((ICON_PX * 0.86, ICON_PX * 0.86), Image.LANCZOS)
    own = Image.new('RGBA', (ICON_PX, ICON_PX), (0, 0, 0, 0))
    own.paste(mark, ((ICON_PX - mark.width) // 2, (ICON_PX - mark.height) // 2))
    own.save(out / 'icons/barq.png')
    for name in ('os', 'windows'):
        smooth(ICON_PX, draw_computer).save(out / f'icons/{name}.png')
    smooth(ICON_PX, draw_gear).save(out / 'icons/settings.png')
    for name, picture in draw_selection().items():
        picture.save(out / f'select_{name}.png')
    for px in sizes:
        (out / f'pc-{px}.txt').write_text(theme_text(px))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--write', type=Path, metavar='DIR', required=True, help='write the theme files into DIR')
    write_theme(ap.parse_args().write, ASSETS / 'barq_icon_b.png', (16, 24, 32, 40))


if __name__ == '__main__':
    main()
