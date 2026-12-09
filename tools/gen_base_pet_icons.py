"""Skill icons of the Base Pet Expansion (the 144 skills whose skills.json entry has an "fx").

Same language as tools/gen_skill_icons.py (ART_DIRECTION 9b): 128x128, one illustrated subject per
skill on the element plate, flat cel tones (dark, base, light) plus one bright accent, one ink outline
(#2B1D1A), a few outlined sparks. The subject comes from the skill's "fx" (claw, bite, horn, web,
tentacle...), the colours from its element, and each icon gets a small element sigil plus its own
angle and spark layout so two skills with the same fx still read apart. Ultimates (slot R) sit on a
radiant burst; passives (round plate) get a halo ring.

Run:  python tools/gen_base_pet_icons.py </dev/null   (writes assets/svg/icons/skills/<id>.svg)
"""
import json
import math
import os
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
OUT = os.path.join(ROOT, "assets", "svg", "icons", "skills")
INK = "#2B1D1A"

PAL = {
    "Fire": dict(dark="#B8361C", base="#F26A2A", light="#FFB15A", core="#FFF0B0", accent="#FFE27A"),
    "Ice": dict(dark="#2A64A8", base="#7FD0F5", light="#C6F1FF", core="#FFFFFF", accent="#E2FAFF"),
    "Water": dict(dark="#1C4FA0", base="#3FA8EC", light="#9FE4FA", core="#F2FFFF", accent="#CFF6FF"),
    "Earth": dict(dark="#6A4426", base="#B07E48", light="#E0BE86", core="#F6E2B4", accent="#8CCB52"),
    "Lightning": dict(dark="#D09018", base="#FFD23A", light="#FFF0A0", core="#FFFFFF", accent="#8AE6FF"),
    "Poison": dict(dark="#4E2488", base="#8E4FD8", light="#C49AF0", core="#EAFFB0", accent="#A6E04A"),
    # Mythical Magma (2026-12-09): molten lava over obsidian
    "Magma": dict(dark="#8E1A10", base="#E2401C", light="#FF9A3A", core="#FFF2B0", accent="#FFD25A"),
}
OBSIDIAN = dict(dark="#1C1416", base="#3A2A2C", light="#6E565A")
# Bone / horn / tooth tones shared by every element (subjects that are not energy).
BONE = dict(dark="#B8A27E", base="#F2E6CC", light="#FFFFFF")


def f(v):
    return f"{v:.1f}"


def path(d, fill, sw=4.0, extra=""):
    stroke = f' stroke="{INK}" stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"' if sw > 0 else ""
    return f'<path d="{d}" fill="{fill}"{stroke}{extra}/>'


def line(d, color, w):
    return f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'


def inked_line(d, color, w):
    return line(d, INK, w + 5) + line(d, color, w)


def circle(cx, cy, r, fill, sw=3.0):
    stroke = f' stroke="{INK}" stroke-width="{sw}"' if sw > 0 else ""
    return f'<circle cx="{f(cx)}" cy="{f(cy)}" r="{f(r)}" fill="{fill}"{stroke}/>'


def ellipse(cx, cy, rx, ry, fill, sw=0.0, extra=""):
    stroke = f' stroke="{INK}" stroke-width="{sw}"' if sw > 0 else ""
    return f'<ellipse cx="{f(cx)}" cy="{f(cy)}" rx="{f(rx)}" ry="{f(ry)}" fill="{fill}"{stroke}{extra}/>'


def star(cx, cy, s, fill, sw=2.4):
    k = 0.2 * s
    return (f'<path d="M {f(cx)},{f(cy - s)} Q {f(cx + k)},{f(cy - k)} {f(cx + s)},{f(cy)} Q {f(cx + k)},{f(cy + k)} {f(cx)},{f(cy + s)} '
            f'Q {f(cx - k)},{f(cy + k)} {f(cx - s)},{f(cy)} Q {f(cx - k)},{f(cy - k)} {f(cx)},{f(cy - s)} Z" fill="{fill}" stroke="{INK}" stroke-width="{sw}"/>')


def poly(points, fill, sw=4.0):
    d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in points) + " Z"
    return path(d, fill, sw)


# ---------------------------------------------------------------------------------------------
# Subjects. Each returns SVG elements in a 128 box centred on (64, 64), facing up-right.
# ---------------------------------------------------------------------------------------------

def claw(P, n=3):
    out = []
    for i in range(n):
        o = (i - (n - 1) / 2) * 22
        d = (f"M {f(30 + o)},{f(104 + o * 0.2)} C {f(46 + o)},{f(76 + o * 0.1)} {f(70 + o)},{f(44 - o * 0.1)} {f(100 + o)},{f(20 - o * 0.2)} "
             f"C {f(82 + o)},{f(50)} {f(60 + o)},{f(80)} {f(30 + o)},{f(104 + o * 0.2)} Z")
        out.append(path(d, P["base"]))
        out.append(line(f"M {f(40 + o)},{f(92)} C {f(54 + o)},{f(70)} {f(72 + o)},{f(46)} {f(92 + o)},{f(28)}", P["light"], 3))
    return out


def jaw(P):
    up = "M 14,58 C 24,26 58,12 92,18 C 108,22 118,32 118,42 C 96,36 66,38 40,52 C 30,58 20,60 14,58 Z"
    lo = "M 14,70 C 26,72 40,78 50,88 C 70,96 96,96 116,88 C 110,104 86,116 58,112 C 34,108 18,92 14,70 Z"
    out = [path(up, P["base"]), path(lo, P["base"])]
    for x in (44, 60, 76, 92):
        out.append(poly([(x - 6, 42 - (x - 44) * 0.12), (x + 6, 40 - (x - 44) * 0.12), (x + 1, 60 - (x - 44) * 0.1)], BONE["base"], 3))
    for x in (52, 70, 88):
        out.append(poly([(x - 6, 92), (x + 6, 92), (x, 76)], BONE["base"], 3))
    out.append(line("M 30,40 C 46,28 70,22 96,26", P["light"], 3))
    return out


def horn(P):
    out = [path("M 22,108 C 30,82 52,52 104,14 C 92,48 76,80 54,110 C 44,116 30,116 22,108 Z", BONE["base"]),
           path("M 30,104 C 44,86 60,64 92,30 C 78,58 66,80 50,104 Z", BONE["light"], 0)]
    for y in (96, 84, 72):
        out.append(line(f"M {f(28 + (100 - y) * 0.5)},{f(y + 4)} C {f(40 + (100 - y) * 0.5)},{f(y)} {f(48 + (100 - y) * 0.5)},{f(y + 2)} {f(54 + (100 - y) * 0.5)},{f(y + 8)}", BONE["dark"], 2.5))
    for i, y in enumerate((30, 50, 70)):
        out.append(inked_line(f"M {f(10 + i * 4)},{f(y + 30)} L {f(34 + i * 4)},{f(y + 10)}", P["base"], 4))
    return out


def paw(P):
    out = [path("M 64,116 C 36,116 26,98 32,84 C 38,70 52,66 64,66 C 76,66 90,70 96,84 C 102,98 92,116 64,116 Z", P["base"])]
    for x, y, r in [(30, 58, 11), (50, 40, 12), (78, 40, 12), (98, 58, 11)]:
        out.append(circle(x, y, r, P["base"], 4))
        out.append(poly([(x - 5, y - r + 2), (x + 5, y - r + 2), (x, y - r - 14)], BONE["base"], 3))
    out.append(ellipse(56, 84, 14, 8, P["light"]))
    return out


def stomp(P):
    out = [path("M 6,96 L 40,86 L 64,94 L 88,84 L 122,96 L 112,118 L 16,118 Z", "#7A5A3A"),
           line("M 22,106 L 40,98 L 54,108 M 70,104 L 86,96 L 104,106", "#FFE1A3", 3)]
    out.append(path("M 64,82 C 40,82 34,66 38,52 C 42,34 52,22 64,22 C 76,22 86,34 90,52 C 94,66 88,82 64,82 Z", P["base"]))
    out.append(path("M 46,76 C 54,80 74,80 82,76 C 84,70 82,66 78,64 C 70,68 58,68 50,64 C 46,66 44,70 46,76 Z", P["dark"], 0))
    out.append(ellipse(56, 40, 10, 8, P["light"]))
    return out


def quake(P):
    out = [path("M 4,74 L 34,62 L 50,72 L 70,58 L 96,70 L 124,60 L 124,124 L 4,124 Z", "#7A5A3A")]
    out.append(line("M 14,90 L 34,80 L 46,96 L 62,84 L 80,100 L 96,86 L 114,98", INK, 6))
    out.append(line("M 14,90 L 34,80 L 46,96 L 62,84 L 80,100 L 96,86 L 114,98", P["light"], 3))
    for x, h in [(30, 40), (62, 56), (94, 44)]:
        out.append(poly([(x - 12, 74), (x - 6, 74 - h), (x + 4, 70 - h), (x + 12, 72)], P["base"], 3.5))
        out.append(poly([(x - 6, 74 - h), (x + 4, 70 - h), (x, 72)], P["light"], 0))
    return out


def trunk(P):
    out = [path("M 20,30 C 40,18 64,24 70,46 C 76,66 74,84 88,92 C 98,98 108,92 106,82 C 116,86 118,100 106,108 C 88,118 64,108 58,88 C 52,68 54,50 40,44 C 32,40 24,42 20,30 Z", "#9A948E"),
           line("M 46,40 C 60,48 62,64 64,80 C 66,96 80,108 96,104", "#C8C2BA", 3)]
    for i, r in enumerate((14, 24, 34)):
        out.append(inked_line(f"M {f(104 + r * 0.2)},{f(40 - r)} C {f(110 + r * 0.6)},{f(46 - r * 0.6)} {f(112 + r * 0.7)},{f(58)} {f(104 + r * 0.5)},{f(70 + r * 0.3)}", P["base"] if i % 2 == 0 else P["light"], 4))
    return out


def tail(P):
    out = [path("M 18,110 C 18,70 40,40 76,30 C 96,24 112,30 116,40 C 104,38 88,40 74,48 C 50,62 38,84 34,110 Z", P["base"]),
           line("M 26,104 C 30,76 48,54 74,40", P["light"], 3)]
    for r in (40, 52):
        out.append(inked_line(f"M {f(64 + r * 0.3)},{f(110)} C {f(86 + r * 0.3)},{f(104)} {f(100 + r * 0.2)},{f(90)} {f(106 + r * 0.1)},{f(74)}", P["accent"], 3.5))
    return out


def pincer(P):
    out = [path("M 20,112 C 26,92 42,78 58,72 L 66,86 C 52,92 40,102 34,116 Z", P["dark"]),
           path("M 56,66 C 62,40 84,18 110,16 C 104,30 92,42 80,50 C 94,52 106,60 114,74 C 96,82 74,84 62,80 Z", P["base"]),
           path("M 80,50 C 92,42 102,30 108,20 C 104,36 96,44 86,50 Z", P["light"], 0)]
    for x, y in [(84, 56), (94, 60), (102, 66)]:
        out.append(poly([(x - 4, y), (x + 4, y), (x, y + 8)], BONE["base"], 2.4))
    return out


def stinger(P):
    out = []
    for i, (x, y) in enumerate([(20, 110), (34, 92), (50, 78), (68, 70)]):
        out.append(circle(x, y, 13 - i, P["base"], 4))
        out.append(ellipse(x - 3, y - 4, 5 - i * 0.5, 3, P["light"]))
    out.append(path("M 76,60 C 92,52 108,40 110,22 C 116,40 106,62 86,72 Z", P["dark"]))
    out.append(path("M 106,24 C 112,14 118,10 122,8 C 118,16 114,24 110,30 Z", BONE["base"], 3))
    out.append(path("M 112,40 C 118,48 118,56 112,58 C 106,56 106,48 112,40 Z", P["accent"], 3))
    return out


def waves(P, kind):
    out = []
    mouth = {"roar": 0, "howl": 1, "trumpet": 2, "screech": 3, "croak": 4}.get(kind, 0)
    for i, r in enumerate((22, 36, 50)):
        a0, a1 = -55, 55
        pts = [(28 + r * math.cos(math.radians(a)), 64 + r * math.sin(math.radians(a))) for a in range(a0, a1 + 1, 11)]
        d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts)
        out.append(inked_line(d, P["light"] if i % 2 else P["base"], 6 - i))
    if mouth == 4:  # croak: a puffed throat sac
        out.append(circle(40, 64, 20, P["light"], 4))
        out.append(ellipse(34, 58, 7, 5, "#FFFFFF", extra=' opacity="0.6"'))
    else:
        out.append(path("M 10,44 C 30,40 44,50 46,64 C 44,78 30,88 10,84 C 20,74 22,54 10,44 Z", P["dark"]))
        for y in (52, 74):
            out.append(poly([(18, y - 4), (28, y), (18, y + 4)], BONE["base"], 2.4))
    out.append(star(104, 30, 9, P["accent"]))
    return out


def blob(P, dark=False):
    c = "#2A2440" if dark else P["base"]
    out = [path("M 64,20 C 82,20 90,36 98,44 C 112,48 118,62 108,74 C 116,90 100,108 82,102 C 72,116 50,114 44,100 C 26,104 12,88 22,74 "
                "C 10,62 18,44 34,44 C 38,30 50,20 64,20 Z", c)]
    out.append(ellipse(52, 48, 14, 9, "#FFFFFF" if not dark else "#5A4C80", extra=' opacity="0.45"'))
    for x, y, r in [(16, 24, 6), (112, 22, 5), (110, 112, 7), (14, 108, 5)]:
        out.append(circle(x, y, r, c, 2.6))
    return out


def web(P):
    out = []
    for a in range(0, 360, 45):
        x, y = 64 + 52 * math.cos(math.radians(a)), 64 + 52 * math.sin(math.radians(a))
        out.append(inked_line(f"M 64,64 L {f(x)},{f(y)}", "#F2F0FF", 2.5))
    for r in (16, 30, 44):
        pts = [(64 + r * math.cos(math.radians(a)), 64 + r * math.sin(math.radians(a))) for a in range(0, 361, 45)]
        d = "M " + " ".join(f"Q {f(64 + r * 0.8 * math.cos(math.radians(a - 22.5)))},{f(64 + r * 0.8 * math.sin(math.radians(a - 22.5)))} {f(x)},{f(y)}"
                            if i else f"{f(x)},{f(y)}" for i, (x, y, a) in enumerate([(p[0], p[1], a) for p, a in zip(pts, range(0, 361, 45))]))
        out.append(inked_line(d, "#F2F0FF", 2.5))
    out.append(circle(64, 64, 9, P["base"], 3))
    return out


def droplets(P):
    out = []
    for i, (x, y, s) in enumerate([(84, 44, 22), (52, 76, 15), (30, 98, 10)]):
        d = f"M {f(x + s)},{f(y - s)} C {f(x + s * 0.4)},{f(y - s * 0.2)} {f(x + s * 0.6)},{f(y + s * 0.8)} {f(x)},{f(y + s * 0.8)} C {f(x - s * 0.8)},{f(y + s * 0.8)} {f(x - s * 0.8)},{f(y)} {f(x - s * 0.4)},{f(y - s * 0.4)} C {f(x)},{f(y - s * 0.8)} {f(x + s * 0.6)},{f(y - s * 0.7)} {f(x + s)},{f(y - s)} Z"
        out.append(path(d, P["base"]))
        out.append(ellipse(x - s * 0.25, y + s * 0.1, s * 0.25, s * 0.18, P["light"]))
    out.append(line("M 100,28 L 114,14 M 96,20 L 104,10", P["light"], 3))
    return out


def feather(P):
    out = [path("M 20,110 C 30,74 56,36 104,18 C 98,58 70,92 30,106 Z", P["base"]),
           path("M 30,104 C 52,78 74,52 100,24 C 92,54 70,84 34,104 Z", P["light"], 0),
           line("M 16,114 C 40,84 66,52 102,20", INK, 4)]
    for i in range(5):
        x, y = 40 + i * 12, 92 - i * 14
        out.append(line(f"M {f(x)},{f(y)} L {f(x + 14)},{f(y + 6)}", P["dark"], 2.2))
    return out


def bolt(P):
    d = "M 70,8 L 34,68 L 58,68 L 44,120 L 96,52 L 70,52 L 86,8 Z"
    return [path(d, P["base"] if P is not PAL["Lightning"] else "#FFE87A"), path("M 70,14 L 42,62 L 56,62 Z", "#FFFFFF", 0, ' opacity="0.7"')]


def shell(P):
    d = "M 64,10 C 82,18 100,20 112,22 C 114,62 98,98 64,118 C 30,98 14,62 16,22 C 28,20 46,18 64,10 Z"
    out = [path(d, P["base"])]
    for x, y in [(64, 40), (46, 64), (82, 64), (64, 88)]:
        hexagon = [(x + 12 * math.cos(math.radians(a)), y + 12 * math.sin(math.radians(a))) for a in range(30, 390, 60)]
        out.append(poly(hexagon, P["light"], 2.5))
    out.append(path("M 22,28 C 34,26 48,22 62,16 C 50,30 34,44 26,70 C 22,56 22,42 22,28 Z", "#FFFFFF", 0, ' opacity="0.35"'))
    return out


def mound(P):
    out = [path("M 6,112 C 20,76 44,62 64,62 C 86,62 108,76 122,112 Z", "#8A6A44"),
           path("M 40,74 C 50,66 60,64 70,66 C 58,70 50,78 44,90 Z", "#B8966A", 0)]
    for x, y, r in [(30, 44, 7), (52, 30, 6), (84, 28, 8), (104, 46, 6), (70, 46, 5)]:
        out.append(circle(x, y, r, "#A4805A", 2.6))
    out.append(path("M 56,96 C 58,84 66,78 74,80 C 70,88 66,94 64,104 Z", P["base"], 3))
    out.append(path("M 66,98 C 70,86 78,82 86,86 C 80,92 76,98 74,106 Z", P["base"], 3))
    return out


def wing(P, dive=False):
    out = [path("M 16,92 C 28,52 64,24 116,14 C 106,30 96,40 84,46 C 98,46 108,48 116,50 C 102,62 86,68 70,70 C 80,74 88,80 94,88 C 70,92 40,96 16,92 Z", P["base"]),
           path("M 26,86 C 40,58 70,36 104,24 C 84,40 60,58 40,82 Z", P["light"], 0)]
    if dive:
        for i in range(3):
            out.append(inked_line(f"M {f(60 + i * 16)},{f(96 + i * 4)} L {f(46 + i * 16)},{f(118)}", P["accent"], 4))
    return out


def tentacle(P):
    out = [path("M 20,116 C 16,80 36,52 68,40 C 92,32 112,42 110,62 C 108,78 90,82 82,72 C 76,62 86,54 94,58 C 92,48 76,46 66,54 C 46,68 40,92 44,116 Z", P["base"])]
    for x, y, r in [(32, 100, 5), (34, 82, 5), (44, 66, 4.5), (60, 54, 4), (78, 48, 3.5), (96, 50, 3)]:
        out.append(circle(x, y, r, P["light"], 2.2))
    return out


def tongue(P):
    out = [path("M 8,72 C 20,58 34,56 46,62 C 40,68 40,76 46,82 C 34,88 20,86 8,72 Z", P["dark"]),
           path("M 42,66 C 66,60 90,58 104,44 C 108,40 114,40 116,46 C 110,48 108,54 112,60 C 104,72 80,78 44,78 Z", "#F26A8A")]
    out.append(line("M 50,72 C 70,70 88,66 102,56", "#FFB0C4", 3))
    return out


def pounce(P):
    out = [inked_line("M 12,112 C 24,60 64,26 108,30", P["accent"], 5)]
    for x, y in [(30, 78), (54, 50)]:
        out.append(circle(x, y, 5, P["light"], 2))
    out += paw_small(P, 92, 52)
    return out


def paw_small(P, cx, cy):
    out = [path(f"M {cx},{cy + 26} C {cx - 18},{cy + 26} {cx - 24},{cy + 14} {cx - 20},{cy + 4} C {cx - 14},{cy - 6} {cx - 6},{cy - 6} {cx},{cy - 6} C {cx + 6},{cy - 6} {cx + 14},{cy - 6} {cx + 20},{cy + 4} C {cx + 24},{cy + 14} {cx + 18},{cy + 26} {cx},{cy + 26} Z", P["base"])]
    for dx, dy in [(-20, -14), (-7, -24), (7, -24), (20, -14)]:
        out.append(circle(cx + dx, cy + dy, 7, P["base"], 3.2))
    return out


def talon(P):
    out = [path("M 54,10 C 60,10 66,14 66,22 L 64,62 L 52,62 L 48,22 C 48,14 50,10 54,10 Z", "#E8B83A")]
    for x2, y2 in [(22, 104), (56, 116), (92, 104)]:
        out.append(inked_line(f"M 58,60 C {f((58 + x2) / 2)},{f(70)} {f(x2)},{f(80)} {f(x2)},{f(y2 - 12)}", "#E8B83A", 8))
        out.append(path(f"M {f(x2 - 6)},{f(y2 - 14)} C {f(x2 - 4)},{f(y2 - 2)} {f(x2 + 2)},{f(y2 + 4)} {f(x2 + 8)},{f(y2 + 2)} C {f(x2 + 4)},{f(y2 - 4)} {f(x2 + 4)},{f(y2 - 10)} {f(x2 + 4)},{f(y2 - 14)} Z", BONE["dark"], 2.6))
    out.append(star(104, 28, 9, P["base"]))
    return out


def frenzy(P):
    out = claw(P, 2)
    out += [inked_line("M 20,30 C 50,50 80,76 108,104", P["accent"], 5)]
    out.append(ellipse(96, 30, 14, 9, "#FFF2A0", 3.5))
    out.append(ellipse(96, 30, 4, 8, INK))
    return out


def storm(P):
    out = [path("M 20,58 C 4,46 16,28 32,30 C 34,12 60,10 70,28 C 86,16 106,28 102,44 C 122,44 126,62 110,68 L 26,68 Z", "#516C9C"),
           path("M 22,44 C 26,34 38,38 44,34 C 46,22 64,22 68,36 C 80,30 94,34 94,44 Z", "#8CAEDB", 0)]
    out.append(path("M 56,60 L 40,90 L 56,88 L 44,122 L 82,78 L 64,80 L 76,60 Z", "#F1FFFF", 3))
    return out


def aurora(P):
    out = []
    for i in range(8):
        a = math.radians(i * 45 + 22.5)
        out.append(poly([(64 + 18 * math.cos(a - 0.25), 64 + 18 * math.sin(a - 0.25)), (64 + 54 * math.cos(a), 64 + 54 * math.sin(a)),
                         (64 + 18 * math.cos(a + 0.25), 64 + 18 * math.sin(a + 0.25))], P["light"], 3))
    out.append(circle(64, 64, 24, P["base"], 4))
    out.append(path("M 64,48 C 70,58 70,58 80,64 C 70,70 70,70 64,80 C 58,70 58,70 48,64 C 58,58 58,58 64,48 Z", P["core"], 2.4))
    return out


def charge(P):
    return horn(P)


def orb(P):
    out = []
    for a0 in (20, 140, 260):
        pts = [(64 + 50 * math.cos(math.radians(a)), 64 + 22 * math.sin(math.radians(a))) for a in range(a0, a0 + 100, 10)]
        out.append(inked_line("M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts), P["light"], 4))
    out.append(circle(64, 64, 30, P["base"], 4))
    out.append(circle(64, 64, 18, P["light"], 0))
    out.append(circle(64, 64, 8, P["core"], 0))
    out.append(ellipse(54, 52, 8, 5, "#FFFFFF", extra=' opacity="0.6"'))
    return out


def arc(P):
    pts = [(14, 104), (30, 86), (26, 72), (46, 62), (44, 48), (66, 42), (68, 28), (90, 26), (98, 14)]
    d = "M " + " L ".join(f"{x},{y}" for x, y in pts)
    out = [inked_line(d, P["dark"], 13), inked_line(d, P["light"], 6)]
    out.append(path("M 8,112 C 8,102 14,96 22,98 C 26,104 20,114 8,112 Z", BONE["base"], 3))
    out.append(star(104, 12, 8, P["core"]))
    return out


def nova(P):
    pts = []
    for i in range(16):
        r = 56 if i % 2 == 0 else 30
        a = math.radians(i * 22.5 + 11)
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    return [poly(pts, P["base"], 4), circle(64, 64, 22, P["light"], 3), circle(64, 64, 10, P["core"], 0)]


def coil(P):
    pts = []
    for i in range(46):
        t = i / 45.0
        a = t * 4.4 * math.pi
        r = 8 + 44 * t
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts)
    x, y = pts[-1]
    return [inked_line(d, P["base"], 11), line(d, P["light"], 3), circle(x, y, 9, P["base"], 3), circle(64, 64, 6, P["core"], 2)]


def eye(P):
    out = [path("M 8,64 C 30,30 98,30 120,64 C 98,98 30,98 8,64 Z", "#F4F0E6"),
           circle(64, 64, 24, P["base"], 3), circle(64, 64, 14, P["light"], 0),
           path("M 64,46 C 70,56 70,72 64,82 C 58,72 58,56 64,46 Z", INK, 0),
           ellipse(56, 56, 5, 4, "#FFFFFF")]
    for x in (34, 52, 76, 94):
        out.append(line(f"M {x},{38 if x in (52, 76) else 44} L {x + (x - 64) * 0.18},{26 if x in (52, 76) else 32}", INK, 3))
    return out


def guard(P):
    out = [circle(64, 64, 50, P["base"], 4.5), circle(64, 64, 34, P["light"], 3), circle(64, 64, 12, BONE["base"], 3)]
    for a in range(0, 360, 60):
        x, y = 64 + 42 * math.cos(math.radians(a)), 64 + 42 * math.sin(math.radians(a))
        out.append(circle(x, y, 4, BONE["light"], 2))
    out.append(path("M 26,44 C 34,28 50,18 66,16 C 52,24 40,34 34,50 Z", "#FFFFFF", 0, ' opacity="0.4"'))
    return out


def dash(P):
    out = []
    for i, (y, x0) in enumerate([(38, 10), (64, 4), (90, 10)]):
        out.append(inked_line(f"M {x0},{y} L {64 - i % 2 * 6},{y}", P["light"] if i % 2 else P["base"], 7 - i % 2))
    out.append(poly([(58, 26), (120, 64), (58, 102), (76, 64)], P["base"], 4))
    out.append(poly([(68, 40), (102, 64), (78, 64)], P["light"], 0))
    return out


def mark(P):
    out = [inked_line("M 64,14 C 92,14 114,36 114,64 C 114,92 92,114 64,114 C 36,114 14,92 14,64 C 14,36 36,14 64,14 Z", P["base"], 7)]
    for d in ("M 64,4 L 64,40", "M 64,88 L 64,124", "M 4,64 L 40,64", "M 88,64 L 124,64"):
        out.append(inked_line(d, P["light"], 6))
    out.append(circle(64, 64, 11, P["accent"], 3))
    out.append(line("M 44,44 L 84,84", P["dark"], 5))
    return out


def volcano(P):
    """A volcano erupting: inked basalt cone, lava rivers, a fountain of gobbets (Volcanic Eruption, Eruption)."""
    out = [poly([(10, 112), (40, 58), (52, 50), (76, 50), (88, 58), (118, 112)], OBSIDIAN["base"], 4),
           poly([(10, 112), (40, 58), (52, 50), (60, 54), (40, 112)], OBSIDIAN["dark"], 0),
           poly([(76, 50), (88, 58), (118, 112), (96, 112)], OBSIDIAN["light"], 0)]
    out.append(line("M 58,54 C 54,70 48,84 46,108", P["base"], 6) + line("M 72,54 C 78,72 86,88 92,108", P["base"], 5))
    out.append(line("M 58,56 C 55,70 50,84 48,104", P["accent"], 2) + line("M 72,56 C 77,72 84,88 90,104", P["accent"], 2))
    out.append(path("M 48,52 C 44,36 52,22 64,10 C 76,22 84,36 80,52 Z", P["base"], 3.5))
    out.append(path("M 56,52 C 54,40 58,30 64,22 C 70,30 74,40 72,52 Z", P["accent"], 0))
    for (x, y, r) in ((32, 30, 6), (96, 26, 5), (24, 52, 4), (106, 48, 5)):
        out.append(circle(x, y, r, P["base"], 2.6))
        out.append(circle(x - 1.5, y - 1.5, r * 0.45, P["core"], 0))
    return out


def jaw3(P):
    """Three molten jaws snapping at once, fanned out (Triple Bite)."""
    out = []
    for (cx, cy, k, rot) in ((34, 40, 0.5, -24), (94, 40, 0.5, 24), (64, 76, 0.62, 0)):
        c, s_ = math.cos(math.radians(rot)), math.sin(math.radians(rot))

        def T(x, y):
            x, y = (x - 64) * k, (y - 64) * k
            return (cx + x * c - y * s_, cy + x * s_ + y * c)
        up = [T(10, 56), T(22, 26), T(64, 12), T(104, 22), T(118, 46), T(84, 40), T(44, 50)]
        lo = [T(10, 70), T(44, 80), T(86, 86), T(118, 84), T(100, 110), T(58, 116), T(24, 98)]
        out.append(poly(up, P["base"], 3.4))
        out.append(poly(lo, P["dark"], 3.4))
        out.append(poly([T(30, 30), T(64, 20), T(96, 26), T(64, 30)], P["light"], 0))
        for x in (38, 60, 82):
            out.append(poly([T(x - 8, 46), T(x + 8, 44), T(x, 66)], BONE["base"], 2.2))
        for x in (50, 72, 94):
            out.append(poly([T(x - 7, 86), T(x + 7, 86), T(x, 70)], BONE["base"], 2.2))
        ex, ey = T(78, 28)
        out.append(circle(ex, ey, 6 * k + 1.5, P["accent"], 2))
    return out


def fissure(P):
    """The ground torn open (Gates of Hell): a cracked stone slab, lava glaring out of the cracks and
    ragged tongues of fire leaning out of them at different heights and angles."""
    out = [poly([(8, 76), (26, 58), (60, 52), (98, 56), (122, 74), (112, 106), (70, 118), (22, 108)], OBSIDIAN["base"], 4),
           poly([(26, 58), (60, 52), (98, 56), (90, 62), (54, 60)], OBSIDIAN["light"], 0)]
    for d, w in (("M 18,90 L 36,82 L 50,90 L 66,80 L 84,88 L 106,78", 7), ("M 50,90 L 44,108", 5),
                 ("M 84,88 L 94,106", 5), ("M 66,80 L 70,64", 4)):
        out.append(line(d, P["dark"], w + 3) + line(d, P["base"], w) + line(d, P["core"], 2))
    # tongues of fire: curved, leaning, uneven (no upright pillars)
    for (bx, by, lean, h, wid) in ((34, 84, -22, 46, 12), (58, 86, -6, 62, 15), (78, 84, 14, 38, 11), (98, 80, 28, 52, 12)):
        tx, ty = bx + lean, by - h
        out.append(path(f"M {bx - wid},{by} C {bx - wid},{by - h * 0.5} {tx - wid * 0.6 - lean * 0.2},{ty + h * 0.35} {tx},{ty} "
                        f"C {tx + wid * 0.2},{ty + h * 0.3} {bx + wid * 1.1},{by - h * 0.4} {bx + wid * 0.8},{by} Z", P["base"], 3))
        out.append(path(f"M {bx - wid * 0.45},{by} C {bx - wid * 0.4},{by - h * 0.4} {tx - lean * 0.25},{ty + h * 0.45} {tx - lean * 0.15},{ty + h * 0.3} "
                        f"C {bx + wid * 0.5},{by - h * 0.3} {bx + wid * 0.5},{by - 4} {bx + wid * 0.3},{by} Z", P["accent"], 0))
    for (x, y, r) in ((20, 46, 4), (108, 38, 5), (46, 24, 3.5)):
        out.append(circle(x, y, r, P["base"], 2.4))
    return out


SUBJECTS = {
    "claw": lambda P: claw(P), "maul": lambda P: paw(P), "bite": jaw, "gore": horn, "charge": charge, "stomp": stomp,
    "quake": quake, "trunk": trunk, "trumpet": lambda P: waves(P, "trumpet"), "tail": tail, "pincer": pincer, "sting": stinger,
    "roar": lambda P: waves(P, "roar"), "howl": lambda P: waves(P, "howl"), "screech": lambda P: waves(P, "screech"),
    "croak": lambda P: waves(P, "croak"), "hiss": lambda P: waves(P, "roar"), "ink": lambda P: blob(P, True), "web": web,
    "spit": droplets, "feather": feather, "shock": bolt, "shell": shell, "burrow": mound, "wing": lambda P: wing(P),
    "dive": lambda P: wing(P, True), "tentacle": tentacle, "tongue": tongue, "pounce": pounce, "frenzy": frenzy,
    "storm": storm, "aurora": aurora, "talon": talon,
    "orb": orb, "arc": arc, "nova": nova, "coil": coil, "eye": eye, "guard": guard, "dash": dash, "mark": mark,
    "paw": lambda P: paw(P), "drops": droplets,
    "volcano": volcano, "jaw3": jaw3, "fissure": fissure,
}

# Subject from the skill name first (most specific phrase first), then its fx, then its behavior, so the six
# icons of one pet never repeat a subject (pick_subjects). The fx alone often repeats inside a kit.
KEYWORDS = [
    # Mythical Magma (2026-12-09)
    ("triple", "jaw3"), ("gates", "fissure"), ("volcanic eruption", "volcano"), ("eruption", "volcano"),
    ("rebirth", "nova"), ("hellfang", "bite"), ("hunger", "eye"), ("eternal", "aurora"), ("goat", "gore"),
    ("skull", "bite"), ("tongue lash", "tongue"), ("death roll", "coil"), ("ink jet", "drops"), ("snow dive", "burrow"), ("tide slam", "stomp"), ("sticky", "mark"),
    ("embrace", "coil"), ("cocoon", "coil"), ("arc", "arc"), ("coil", "coil"), ("megavolt", "storm"), ("monsoon", "storm"),
    ("storm", "storm"), ("thunder", "storm"), ("tempest", "wing"), ("discharge", "nova"), ("eruption", "nova"),
    ("sunfall", "nova"), ("tide", "nova"), ("quake", "quake"), ("earthshaker", "quake"), ("avalanche", "quake"),
    ("stomp", "stomp"), ("trample", "stomp"), ("slam", "stomp"), ("glacier crush", "quake"), ("pincer", "pincer"),
    ("snip", "pincer"), ("grip", "pincer"), ("sidestep", "dash"), ("stampede", "dash"), ("rampage", "dash"),
    ("charge", "dash"), ("blitz", "dash"), ("roll", "dash"), ("escape", "dash"), ("tailwind", "dash"),
    ("updraft", "wing"), ("gale", "feather"), ("wings", "wing"), ("dive", "dive"), ("stoop", "dive"),
    ("pounce", "pounce"), ("lunge", "pounce"), ("leap", "pounce"), ("hop", "pounce"), ("roar", "roar"),
    ("howl", "howl"), ("trumpet", "trumpet"), ("secretion", "croak"), ("tail", "tail"), ("whip", "tail"),
    ("lash", "tail"), ("fortress", "guard"), ("guard", "guard"), ("coat", "guard"), ("shell", "shell"),
    ("plated", "shell"), ("hide", "shell"), ("armor", "shell"), ("iron", "shell"), ("permafrost", "shell"),
    ("web", "web"), ("silk", "web"), ("ink", "ink"), ("tongue", "tongue"), ("sting", "sting"), ("trunk", "trunk"),
    ("talon", "talon"), ("frenzy", "frenzy"), ("fury", "frenzy"), ("bristle", "frenzy"), ("horn", "gore"),
    ("tusk", "gore"), ("antler", "gore"), ("gore", "gore"), ("bite", "bite"), ("chomp", "bite"), ("nip", "bite"),
    ("fang", "bite"), ("maul", "paw"), ("claw", "claw"), ("rake", "claw"), ("claw", "paw"), ("rake", "paw"), ("swipe", "claw"), ("rend", "claw"),
    ("burrow", "burrow"), ("mud", "burrow"), ("dust", "burrow"), ("sand", "burrow"), ("dig", "burrow"),
    ("aurora", "aurora"), ("northern", "aurora"), ("glow", "aurora"), ("mane", "aurora"), ("solar", "aurora"),
    ("feather", "feather"), ("hair", "feather"), ("heal", "drops"), ("regrowth", "drops"), ("current", "drops"),
    ("spit", "spit"), ("spray", "screech"), ("glob", "orb"), ("dart", "spit"), ("toxin", "spit"), ("flood", "nova"),
    ("bubble", "drops"), ("shock", "shock"), ("volt", "orb"), ("static", "shock"), ("pulse", "shock"),
    ("hamstring", "mark"), ("septic", "mark"), ("tear", "mark"), ("curse", "mark"), ("blind", "eye"),
    ("whiteout", "eye"), ("veil", "eye"), ("ambush", "eye"), ("instinct", "eye"), ("eye", "eye"), ("hunt", "eye"),
    ("blood", "eye"), ("cinder", "orb"), ("skin", "orb"), ("venom", "drops"), ("gland", "drops"), ("rally", "howl"),
    ("grab", "tentacle"), ("tentacle", "tentacle"),
]

BEHAVIOR_FALLBACK = {
    "dash": ["dash", "pounce"], "cone": ["nova", "claw"], "selfPulse": ["nova", "stomp"], "nova": ["nova", "storm"],
    "selfBuff": ["orb", "aurora", "eye"], "shieldAllies": ["guard", "shell"], "healAllies": ["drops", "aurora"],
    "targetDebuff": ["mark", "eye"], "chainLightning": ["arc", "storm"], "groundZone": ["nova", "storm"],
    "projectile": ["orb", "drops"], "basicRanged": ["drops", "orb"], "basicMelee": ["claw", "bite"],
    "passive": ["eye", "orb", "aurora", "guard"],
}


def candidates(skill):
    name = skill["name"].lower()
    out = [subj for key, subj in KEYWORDS if key in name]
    out.append(skill["fx"])
    out += BEHAVIOR_FALLBACK.get(skill.get("behavior", ""), [])
    out += ["orb", "nova", "mark", "eye", "dash", "guard"]
    return out


def pick_subjects(pets, by_id):
    """skill id -> subject key, distinct inside each pet's kit (Basic, Passive, Q, E, F, R)."""
    chosen = {}
    for pet in pets:
        kit = [pet.get("basicAttack"), pet.get("passive")] + [pet.get("skills", {}).get(k) for k in ("Q", "E", "F", "R")]
        used = set()
        # The Ultimate and Q pick first so the strongest skills keep their most literal subject.
        for sid in sorted([s for s in kit if s in by_id and by_id[s].get("fx")],
                          key=lambda s: {"R": 0, "Q": 1, "E": 2, "F": 3, "Basic": 4, "Passive": 5}.get(by_id[s].get("slot"), 6)):
            for subj in candidates(by_id[sid]):
                if subj in SUBJECTS and subj not in used:
                    chosen[sid] = subj
                    used.add(subj)
                    break
    return chosen


# Element sigil in the lower-left corner.
def sigil(element, P):
    x, y = 22, 106
    if element == "Fire":
        return [path(f"M {x},{y - 14} C {x + 8},{y - 4} {x + 10},{y + 2} {x + 6},{y + 8} C {x + 2},{y + 12} {x - 6},{y + 12} {x - 8},{y + 6} C {x - 10},{y} {x - 4},{y - 4} {x},{y - 14} Z", P["accent"], 2.6)]
    if element == "Ice":
        return [inked_line(f"M {x - 10},{y} L {x + 10},{y} M {x - 5},{y - 9} L {x + 5},{y + 9} M {x - 5},{y + 9} L {x + 5},{y - 9}", "#FFFFFF", 2.4)]
    if element == "Water":
        return [path(f"M {x},{y - 13} C {x + 6},{y - 4} {x + 10},{y + 2} {x + 8},{y + 7} C {x + 6},{y + 12} {x - 6},{y + 12} {x - 8},{y + 7} C {x - 10},{y + 2} {x - 6},{y - 4} {x},{y - 13} Z", P["accent"], 2.6)]
    if element == "Earth":
        return [poly([(x - 10, y + 8), (x - 8, y - 4), (x + 2, y - 10), (x + 10, y - 2), (x + 8, y + 8)], "#B08A5A", 2.6)]
    if element == "Lightning":
        return [path(f"M {x + 2},{y - 13} L {x - 8},{y + 2} L {x},{y + 2} L {x - 4},{y + 13} L {x + 8},{y - 3} L {x},{y - 3} L {x + 6},{y - 13} Z", P["accent"], 2.2)]
    if element == "Magma":
        return [poly([(x - 11, y + 9), (x - 3, y - 6), (x + 3, y - 6), (x + 11, y + 9)], OBSIDIAN["base"], 2.4),
                path(f"M {x - 3},{y - 6} C {x - 4},{y - 12} {x},{y - 16} {x},{y - 16} C {x},{y - 16} {x + 4},{y - 12} {x + 3},{y - 6} Z", P["accent"], 2)]
    return [circle(x, y + 2, 8, P["accent"], 2.6), circle(x + 8, y - 8, 4, P["accent"], 2)]


def burst(P):
    pts = []
    for i in range(24):
        r = 60 if i % 2 == 0 else 40
        a = math.radians(i * 15)
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    return [poly(pts, P["dark"], 0).replace("/>", ' opacity="0.55"/>')]


def icon_svg(skill, element, subject_key=None):
    P = PAL.get(element, PAL["Fire"])
    fx = subject_key or skill["fx"]
    subject = SUBJECTS.get(fx, claw)(P)
    h = zlib.crc32(skill["id"].encode())
    angle = ((h % 5) - 2) * 6
    slot = skill.get("slot", "")
    scale = 0.86 if slot == "Passive" else (0.92 if slot == "R" else 0.9)
    under = burst(P) if slot == "R" else []
    halo = []
    if slot == "Passive":
        halo = [line("M 64,10 C 94,10 118,34 118,64 C 118,94 94,118 64,118 C 34,118 10,94 10,64 C 10,34 34,10 64,10 Z", P["light"], 2.4)]
    sparks = []
    rng = h
    for i in range(3):
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        x = 16 + (rng % 96)
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        y = 14 + (rng % 30)
        sparks.append(star(x if i else 108, y if i else 20, 4 + (rng % 4), P["core"] if i == 0 else P["light"], 1.6))
    body = "\n  ".join(under + halo + [f'<g transform="translate(64 64) rotate({angle}) scale({scale}) translate(-64 -64)">'] +
                       ["  " + s for s in subject] + ["</g>"] + sigil(element, P) + sparks)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128">\n'
            f'  <!-- ELYMON skill icon - {skill["name"]} ({element}, {slot}, fx {fx}).\n'
            f'       Generated by tools/gen_base_pet_icons.py (edit there, then re-run). -->\n'
            f'  {body}\n</svg>\n')


def main():
    with open(os.path.join(ROOT, "data", "skills.json"), encoding="utf-8") as fh:
        data = json.load(fh)
    skills = data["skills"] if isinstance(data, dict) else data
    with open(os.path.join(ROOT, "data", "pets.json"), encoding="utf-8") as fh:
        pdata = json.load(fh)
    pets = pdata["pets"] if isinstance(pdata, dict) else pdata
    by_id = {s["id"]: s for s in skills}
    subjects = pick_subjects(pets, by_id)
    os.makedirs(OUT, exist_ok=True)
    n = 0
    for s in skills:
        if not s.get("fx"):
            continue
        element = s.get("element", "Fire")
        with open(os.path.join(OUT, s["id"] + ".svg"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(icon_svg(s, element, subjects.get(s["id"])))
        n += 1
    if "--list" in sys.argv:
        for pet in pets:
            kit = [pet.get("basicAttack"), pet.get("passive")] + [pet.get("skills", {}).get(k) for k in ("Q", "E", "F", "R")]
            if all(k in subjects for k in kit):
                print(f"{pet['id']:18} " + " | ".join(f"{by_id[k]['name']}={subjects[k]}" for k in kit))
    print(f"wrote {n} Base Pet skill icons")


if __name__ == "__main__":
    main()
