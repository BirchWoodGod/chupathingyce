#!/usr/bin/env python3
"""Writes port/linux/game/h2_hud_font.inc: the stroke font h2_hud.c draws a Halo 2 HUD's numbers and
capitals in (Halo 2's own HUD font is Conduit, its font packages' glyph codec is not decoded: this is a
thin geometric stand-in with Conduit's proportions - cap height 1, stems 0.125, a digit 0.56 wide on a 0.67
advance - measured from the owner's MCC frames). Run: python3 tools/h2_hud_font_gen.py > port/linux/game/h2_hud_font.inc"""
import math

T = 0.125           # stroke width
H = T / 2           # centreline inset
TOP, BOT = H, 1.0 - H
glyphs = {}

def arc(cx, cy, rx, ry, a0, a1, n=None):
    n = n or max(6, int(abs(a1 - a0) / 12))
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

def ellipse(cx, cy, rx, ry):
    return arc(cx, cy, rx, ry, -90, 270, 36)[:-1]

def rrect(x0, y0, x1, y1, r, n=7):
    pts = []
    for (cx, cy, a) in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        pts += arc(cx, cy, r, r, a, a + 90, n)
    return pts

def g(ch, w, strokes, closed=()):
    """strokes: list of point lists; closed: indices of closed loops. advance = w + 0.11"""
    glyphs[ch] = (w + 0.11, [(s, i in closed) for i, s in enumerate(strokes)])

def flipped(pts, w):
    return [(w - x, 1 - y) for x, y in pts]

W = 0.56
a, b = H, W - H
# digits
g('0', W, [rrect(a, TOP, b, BOT, 0.2)], closed=(0,))
g('1', W, [[(0.10, 0.26), (0.30, TOP), (0.30, BOT)]])
two = arc(0.28, 0.29, 0.225, 0.235, 190, 395) + [(a, BOT), (b, BOT)]
g('2', W, [two])
g('3', W, [arc(0.27, 0.285, 0.215, 0.23, 200, 450, 14) + arc(0.27, 0.72, 0.235, 0.23, 270, 520, 14)])
g('4', W, [[(0.40, BOT), (0.40, TOP), (0.03, 0.68), (0.54, 0.68)]])
g('5', W, [[(b - 0.03, TOP), (0.13, TOP), (0.11, 0.48), (0.2, 0.45)] + arc(0.28, 0.70, 0.235, 0.235, -115, 150, 16)])
six = [(a, 0.66)] + [(a, 0.5)] + arc(0.285, 0.30, 0.225, 0.235, 180, 322, 12)
g('6', W, [six, ellipse(0.28, 0.69, 0.225, 0.245)], closed=(1,))
g('7', W, [[(a - 0.02, TOP), (b + 0.01, TOP), (0.19, BOT)]])
g('8', W, [ellipse(0.28, 0.265, 0.2, 0.215), ellipse(0.28, 0.715, 0.23, 0.24)], closed=(0, 1))
nine = flipped(six, W)
g('9', W, [nine, ellipse(0.28, 0.31, 0.225, 0.245)], closed=(1,))
# punctuation
g(':', 0.12, [[(0.06, 0.32), (0.06, 0.40)], [(0.06, 0.78), (0.06, 0.86)]])
g('.', 0.12, [[(0.06, 0.86), (0.06, 0.94)]])
g('-', 0.32, [[(0.02, 0.55), (0.30, 0.55)]])
g('/', 0.34, [[(0.30, TOP), (0.04, BOT)]])
g("'", 0.1, [[(0.05, TOP), (0.05, 0.28)]])
g(' ', 0.30, [])
# capitals
def cap(ch, w, strokes, closed=()):
    g(ch, w, strokes, closed)
w = 0.60; a, b = H, w - H
cap('A', 0.66, [[(H, BOT), (0.33, TOP), (0.66 - H, BOT)], [(0.12, 0.72), (0.54, 0.72)]])
cap('B', 0.58, [[(a, BOT), (a, TOP), (0.30, TOP)] + arc(0.30, 0.27, 0.225, 0.22, -90, 90, 10) + [(a, 0.49)],
                [(0.32, 0.49)] + arc(0.32, 0.74, 0.235, 0.235, -90, 90, 10) + [(a, BOT)]])
cap('C', 0.60, [arc(0.32, 0.5, 0.27, 0.45, -42, -318, 30)])
cap('D', 0.60, [[(a, TOP), (a, BOT)], [(a, TOP), (0.22, TOP)] + arc(0.22, 0.5, 0.33, 0.45, -90, 90, 14) + [(a, BOT)]])
cap('E', 0.52, [[(0.46, TOP), (a, TOP), (a, BOT), (0.46, BOT)], [(a, 0.5), (0.42, 0.5)]])
cap('F', 0.50, [[(0.46, TOP), (a, TOP), (a, BOT)], [(a, 0.5), (0.42, 0.5)]])
cap('G', 0.62, [arc(0.32, 0.5, 0.27, 0.45, -42, -360, 32) + [(0.58 - H, 0.5), (0.34, 0.5)]])
cap('H', 0.60, [[(a, TOP), (a, BOT)], [(b, TOP), (b, BOT)], [(a, 0.5), (b, 0.5)]])
cap('I', 0.125, [[(H, TOP), (H, BOT)]])
cap('J', 0.40, [[(0.40 - H, TOP)] + [(0.40 - H, 0.72)] + arc(0.20, 0.72, 0.20 - H, 0.22, 0, 180, 8)])
cap('K', 0.58, [[(a, TOP), (a, BOT)], [(b, TOP), (a, 0.58)], [(0.20, 0.46), (b, BOT)]])
cap('L', 0.48, [[(a, TOP), (a, BOT), (0.46, BOT)]])
cap('M', 0.78, [[(a, BOT), (a, TOP), (0.39, 0.64), (0.78 - H, TOP), (0.78 - H, BOT)]])
cap('N', 0.62, [[(a, BOT), (a, TOP), (0.62 - H, BOT), (0.62 - H, TOP)]])
cap('O', 0.66, [ellipse(0.33, 0.5, 0.33 - H, 0.5 - H)], closed=(0,))
cap('P', 0.56, [[(a, BOT), (a, TOP), (0.30, TOP)] + arc(0.30, 0.31, 0.22, 0.25, -90, 90, 10) + [(a, 0.56)]])
cap('Q', 0.66, [ellipse(0.33, 0.5, 0.33 - H, 0.5 - H), [(0.40, 0.72), (0.62, 1.0)]], closed=(0,))
cap('R', 0.58, [[(a, BOT), (a, TOP), (0.30, TOP)] + arc(0.30, 0.30, 0.23, 0.24, -90, 90, 10) + [(a, 0.54)], [(0.28, 0.54), (0.58 - H, BOT)]])
cap('S', 0.56, [arc(0.285, 0.265, 0.215, 0.215, -35, -270, 20) + arc(0.285, 0.735, 0.235, 0.235, -90, 145, 20)])
cap('T', 0.58, [[(0.0, TOP), (0.58, TOP)], [(0.29, TOP), (0.29, BOT)]])
cap('U', 0.60, [[(a, TOP), (a, 0.70)] + arc(0.30, 0.70, 0.30 - H, 0.30 - H, 180, 0, 12) + [(b, TOP)]])
cap('V', 0.62, [[(0.0, TOP), (0.31, BOT), (0.62, TOP)]])
cap('W', 0.90, [[(0.0, TOP), (0.22, BOT), (0.45, 0.30), (0.68, BOT), (0.90, TOP)]])
cap('X', 0.60, [[(a - 0.02, TOP), (b + 0.02, BOT)], [(b + 0.02, TOP), (a - 0.02, BOT)]])
cap('Y', 0.62, [[(0.0, TOP), (0.31, 0.52), (0.62, TOP)], [(0.31, 0.52), (0.31, BOT)]])
cap('Z', 0.56, [[(a - 0.02, TOP), (b, TOP), (a, BOT), (b + 0.02, BOT)]])

order = sorted(glyphs)
pts = []
strokes = []
gl = []
for ch in order:
    adv, ss = glyphs[ch]
    first = len(strokes)
    for s, closed in ss:
        strokes.append((len(pts), len(s), 1 if closed else 0))
        pts += s
    gl.append((ord(ch), adv, first, len(ss)))
print("/* generated by tools/h2_hud_font_gen.py: the HUD's stroke font (h2_hud.c) */")
print("#define H2_FONT_STROKE %.4ff" % T)
print("static const float h2_font_points[%d][2] =\n{" % len(pts))
for i in range(0, len(pts), 4):
    print("\t" + " ".join("{%.4ff,%.4ff}," % p for p in pts[i:i + 4]))
print("};")
print("static const struct { unsigned short first; unsigned char count; unsigned char closed; } h2_font_strokes[%d] =\n{" % len(strokes))
for i in range(0, len(strokes), 6):
    print("\t" + " ".join("{%d,%d,%d}," % s for s in strokes[i:i + 6]))
print("};")
print("static const struct { unsigned char ch; float advance; unsigned short first_stroke; unsigned char stroke_count; } h2_font_glyphs[%d] =\n{" % len(gl))
for gg in gl:
    print("\t{%d,%.4ff,%d,%d}," % gg)
print("};")
