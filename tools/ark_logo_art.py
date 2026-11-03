#!/usr/bin/env python3
"""The PROJECT ARK logo of the main menus (menus/online/title.png, 1024x256, and menus/halo3/title_halo.png,
512x128), set in Will Turnbow's fan-made Halo font (tools/art/HaloFan.ttf; its readme, which says it is free to
use for anything, is LICENSES/HaloFan-README.txt) with effects drawn here, as the old HALO CE VITA logo had them:
a pale-to-blue metal face with a dark bevel edge and a blue glow, and ARK in orange. The font is used to make
the art only: it is not in the VPK. Nothing of Bungie's.

    python3 tools/ark_logo_art.py port/vita/app0/menus
"""
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

FONT = os.path.join(os.path.dirname(__file__), 'art', 'HaloFan.ttf')
BLUE_TOP, BLUE_BOTTOM, BLUE_GLOW = (250, 252, 255), (128, 168, 224), (70, 150, 255)
ORANGE_TOP, ORANGE_BOTTOM, ORANGE_GLOW = (255, 214, 150), (214, 120, 40), (255, 140, 30)
EDGE = (22, 40, 78)


def layer_for(text, font, size, at):
    mask = Image.new('L', size, 0)
    ImageDraw.Draw(mask).text(at, text, font=font, fill=255)
    return mask


def logo(width=1024, height=256, scale=4):
    # drawn at 4x and brought down: smooth edges
    W, H = width * scale, height * scale
    pad = 40 * scale
    # PROJECT large, ARK smaller under its left end, clear of it
    probe = ImageFont.truetype(FONT, 200)
    word = probe.getbbox('PROJECT')
    fit = (W - 2 * pad) / (word[2] - word[0])
    font = ImageFont.truetype(FONT, max(8, int(200 * fit)))
    small = ImageFont.truetype(FONT, max(8, int(200 * fit * .62)))
    big_box, small_box = font.getbbox('PROJECT'), small.getbbox('ARK')
    big_h, small_h = big_box[3] - big_box[1], small_box[3] - small_box[1]
    overlap = -int(big_h * .12)  # (clear space between the words: the glow of one never meets the other)
    total_h = big_h + small_h - overlap
    total_h += 22 * scale + big_h * .12
    top = (H - total_h) / 2
    x0 = (W - (big_box[2] - big_box[0])) / 2 - big_box[0]
    blue = layer_for('PROJECT', font, (W, H), (x0, top - big_box[1]))
    # (the real pixels: PROJECT's lowest edge, then ARK set just under it, with room for the glow)
    foot = blue.getbbox()[3]
    clear = 22 * scale
    orange = layer_for('ARK', small, (W, H), (x0 + (big_box[0] - small_box[0]) + 8 * scale, 0))
    orange_top = orange.getbbox()[1]
    orange = layer_for('ARK', small, (W, H), (x0 + (big_box[0] - small_box[0]) + 8 * scale, foot + clear - orange_top))
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    for mask, top, bottom, glow_colour in ((blue, BLUE_TOP, BLUE_BOTTOM, BLUE_GLOW),
                                           (orange, ORANGE_TOP, ORANGE_BOTTOM, ORANGE_GLOW)):
        bounds = mask.getbbox()
        if not bounds:
            continue
        # the glow: the shape grown and blurred
        grown = mask.filter(ImageFilter.MaxFilter(2 * 5 * scale // 2 * 2 + 1))
        glow = Image.new('RGBA', (W, H), glow_colour + (0,))
        glow.putalpha(grown.filter(ImageFilter.GaussianBlur(7 * scale)).point(lambda v: min(255, int(v * .95))))
        out = Image.alpha_composite(out, glow)
        # the dark bevel edge: the shape grown by a few pixels
        edge_mask = mask.filter(ImageFilter.MaxFilter(2 * 3 * scale + 1))
        edge = Image.new('RGBA', (W, H), EDGE + (255,))
        edge.putalpha(edge_mask)
        out = Image.alpha_composite(out, edge)
        # the face: a vertical gradient, brighter along the top edge (a lit bevel), a darker inner line
        gradient = Image.new('RGBA', (W, H))
        draw = ImageDraw.Draw(gradient)
        top_y, bottom_y = bounds[1], bounds[3]
        for y in range(top_y, bottom_y + 1):
            t = (y - top_y) / max(1, bottom_y - top_y)
            colour = tuple(round(top[i] + (bottom[i] - top[i]) * t ** 1.1) for i in range(3))
            draw.line((0, y, W, y), fill=colour + (255,))
        face = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        face.paste(gradient, (0, 0), mask)
        out = Image.alpha_composite(out, face)
        # (a thin dark line just inside the face: the bevel's step)
        inner = ImageChops.subtract(mask, mask.filter(ImageFilter.MinFilter(2 * scale + 1)))
        line = Image.new('RGBA', (W, H), (60, 90, 150, 255))
        line.putalpha(inner.point(lambda v: v // 2))
        out = Image.alpha_composite(out, line)
    return out.resize((width, height), Image.Resampling.LANCZOS)


def main(folder):
    big = logo(1024, 256)
    big.save(os.path.join(folder, 'online', 'title.png'), format='PNG', optimize=True)
    big.resize((512, 128), Image.Resampling.LANCZOS).save(os.path.join(folder, 'halo3', 'title_halo.png'),
                                                         format='PNG', optimize=True)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
