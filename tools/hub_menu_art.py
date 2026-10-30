#!/usr/bin/env python3
"""The game hub's own art (Project Ark's first screen, menus/online/hub.xml):
the PROJECT ARK wordmark, the game card's backing and the three game
badges - drawn here from text, rectangles and gradients in Saira Semi
Condensed (SIL OFL, tools/fonts/OFL.txt), the Online menu style's palette
(tools/online_menu_art.py). Nothing of any game's: no logo is copied, the
games' names are set in our own font. The same bytes each run.

Sharp as the Online set's: drawn for a 1920x1080 display (2.25 pixels a
unit of the 640x480 interface), scaled down a little elsewhere.

    python3 tools/hub_menu_art.py port/vita/app0/menus/online
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from halo3_menu_art import FONTS, alpha, vertical_gradient  # noqa: E402
from online_menu_art import LINE, NAVY, NAVY_TOP, ORANGE  # noqa: E402

S = 2.25
MEDIUM = os.path.join(FONTS, 'SairaSemiCondensed-Medium.ttf')
REGULAR = os.path.join(FONTS, 'SairaSemiCondensed-Regular.ttf')


def glow_text(size, text, font, fill, glow_colour, blur, margin):
    # the words with a soft glow under them, centred in `size`
    width, height = size
    layer = Image.new('RGBA', size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(layer)
    box = draw.textbbox((0, 0), text, font=font)
    at = ((width - (box[2] - box[0])) // 2 - box[0], (height - (box[3] - box[1])) // 2 - box[1])
    draw.text(at, text, font=font, fill=fill)
    shape = layer.getchannel('A')
    glow = Image.new('RGBA', size, glow_colour + (0,))
    glow.putalpha(shape.filter(ImageFilter.GaussianBlur(blur)).point(lambda value: round(value * .45)))
    return Image.alpha_composite(glow, layer)


def ark_title():
    # PROJECT ARK: the hub's wordmark, 1024x256 (as the Online title's
    # frame), ice-white with the set's blue glow; a thin orange rule under
    # the word, the set's bar
    size = (1024, 256)
    font = ImageFont.truetype(MEDIUM, 150)
    image = glow_text(size, 'PROJECT ARK', font, (240, 244, 248, 255), (110, 170, 240), 12, 24)
    draw = ImageDraw.Draw(image)
    box = draw.textbbox((0, 0), 'PROJECT ARK', font=font)
    text_width = box[2] - box[0]
    left = (size[0] - text_width) // 2
    y = (size[1] + (box[3] - box[1])) // 2 + 14
    draw.rectangle((left, y, left + text_width, y + 5), fill=ORANGE + (255,))
    return image


def game_badge(words, small=None):
    # a game's name set large on a see-through navy plate, 512x128 (the
    # card's heading): our own lettering, no logo
    size = (512, 128)
    image = vertical_gradient((4, 128), [
        (0.0, NAVY_TOP + (alpha(.0),)),
        (1.0, NAVY + (alpha(.0),)),
    ]).resize(size)
    # (the largest size whose words fit the plate with a margin: HALO 2 large, the long names smaller)
    points = 64
    while points > 20:
        font = ImageFont.truetype(MEDIUM, points)
        if ImageDraw.Draw(image).textlength(words, font=font) <= size[0] - 48:
            break
        points -= 2
    text = glow_text(size, words, font, (240, 244, 248, 255), (110, 170, 240), 8, 16)
    image = Image.alpha_composite(image, text)
    if small:
        draw = ImageDraw.Draw(image)
        font_small = ImageFont.truetype(REGULAR, 22)
        box = draw.textbbox((0, 0), small, font=font_small)
        draw.text(((size[0] - (box[2] - box[0])) // 2, size[1] - 30), small, font=font_small, fill=LINE + (255,))
    return image


def hub_card():
    # the card at the right: a flat navy panel, a lighter lip at the top
    return vertical_gradient((4, 256), [
        (0.0, NAVY_TOP + (alpha(.9),)),
        (0.05, NAVY + (alpha(.84),)),
        (1.0, (8, 16, 34, alpha(.84))),
    ])


ART = {
    'ark_title.png': ark_title,
    'hub_card.png': hub_card,
    'badge_halo1.png': lambda: game_badge('HALO: COMBAT EVOLVED'),
    'badge_halo2.png': lambda: game_badge('HALO 2'),
    'badge_halo3.png': lambda: game_badge('HALO 3'),
    'badge_collection.png': lambda: game_badge('THE COLLECTION'),
}


def main(folder):
    os.makedirs(folder, exist_ok=True)
    for name, make in ART.items():
        make().save(os.path.join(folder, name), format='PNG', optimize=True)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
