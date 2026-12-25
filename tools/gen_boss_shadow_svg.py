"""Phase 4G Shadow Woods bosses: Duskweaver and the Mycelium King (assets/svg/bosses/<boss>/<part>.svg).

Design source: the owner's "Biome Boss Lineup" sheet (a corrupted purple wolf wreathed in shadow with a glowing
spiral; a giant mushroom sovereign with a violet glowing cap, a beast face beneath it and writhing tendrils),
turned into the game's top-down view. Same conventions as gen_boss_tundra_svg.py: facing +X, data-units 4,
art radius 30 = 120 units, data-pivot = rotation point, one ink per set, overhead dome light. Only the left (-y)
side of mirrored parts is authored. Props that stand upright (nests, mushrooms, sporelings, the Fungal Ring) are
drawn unrotated with the top-left light, like the world's trees.

Run:  python tools/gen_boss_shadow_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "bosses")
INK = "#1A1230"
FUR, FUR_D, FUR_L, FUR_X = "#6B57A6", "#463775", "#A08CD6", "#2C2250"
SMOKE, SMOKE_L = "#33284F", "#4E4078"
GLOW, GLOW_L, GLOW_D = "#C47BFF", "#F2DEFF", "#7A3BD0"
CAP, CAP_D, CAP_L, CAP_X = "#7C44C8", "#4E2690", "#B585F2", "#351868"
SPOT, SPOT_G = "#F3DCFF", "#D9A8FF"
STEM, STEM_D, STEM_L = "#D9C8E8", "#9C86B4", "#F4ECFA"
SKIN, SKIN_D, SKIN_L = "#5A3E86", "#382558", "#8668B8"
MOSS, MOSS_D = "#4A5A3C", "#2E3A26"
LIME = "#B6F07A"


def write(boss, name, view, pivot, body, note):
    d = os.path.join(ROOT, boss)
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{pivot}">\n'
                f'  <!-- {note} -->\n{body}</svg>\n')


def path(d, fill="none", stroke=None, w=0, extra=""):
    s = f' stroke="{stroke}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"' if stroke else ""
    return f'  <path d="{d}" fill="{fill}"{s}{extra}/>\n'


def el(cx, cy, rx, ry, fill, op=1.0):
    o = f' opacity="{op}"' if op < 1 else ""
    return f'  <ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rx:.1f}" ry="{ry:.1f}" fill="{fill}"{o}/>\n'


def rot(x, y, a):
    return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)


def blob(cx, cy, rx, ry, n, jag, seed, deg=0.0):
    rnd = random.Random(seed)
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        k = 1.0 + (rnd.random() - 0.5) * jag
        px, py = rot(math.cos(a) * rx * k, math.sin(a) * ry * k, math.radians(deg))
        pts.append((cx + px, cy + py))
    d = f"M {(pts[-1][0] + pts[0][0]) / 2:.1f},{(pts[-1][1] + pts[0][1]) / 2:.1f} "
    for i in range(n):
        p, q = pts[i], pts[(i + 1) % n]
        d += f"Q {p[0]:.1f},{p[1]:.1f} {(p[0] + q[0]) / 2:.1f},{(p[1] + q[1]) / 2:.1f} "
    return d + "Z"


def clipped(sil, base, shading, outline=10, ink=INK, after=""):
    return (f'  <defs>\n    <path id="sil" d="{sil}"/>\n    <clipPath id="clip"><use href="#sil"/></clipPath>\n  </defs>\n'
            f'  <use href="#sil" fill="{base}"/>\n  <g clip-path="url(#clip)">\n{shading}  </g>\n'
            f'  <use href="#sil" fill="none" stroke="{ink}" stroke-width="{outline}"/>\n{after}')


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def glyph(d, w=5.0):
    """Glowing violet rune line."""
    return path(d, "none", "#22123E", w + 6) + path(d, "none", GLOW, w) + path(d, "none", GLOW_L, w * 0.35)


def spike(x, y, length, width, deg, base=FUR_D, edge=GLOW, ink=INK, w=5, hook=0.25):
    """A curved shadow spike from its root (x, y) along deg, with a glowing edge on the lit side."""
    a = math.radians(deg)

    def pt(u, v):
        rx, ry = rot(u * length, v * width, a)
        return f"{x + rx:.1f},{y + ry:.1f}"
    full = f"M {pt(0, -0.5)} Q {pt(0.55, -0.42 + hook * 0.4)} {pt(1, hook)} Q {pt(0.6, 0.38 + hook * 0.3)} {pt(0, 0.5)} Z"
    lit = f"M {pt(0.08, -0.34)} Q {pt(0.55, -0.3 + hook * 0.4)} {pt(0.92, hook)} Q {pt(0.5, -0.08)} {pt(0.08, -0.06)} Z"
    return path(full, base, ink, w) + path(lit, FUR_L, None, 0, ' opacity="0.7"') + path(f"M {pt(0.2, -0.3)} Q {pt(0.6, -0.24 + hook * 0.4)} {pt(0.9, hook)}", "none", edge, 2.5, ' opacity="0.9"')


def ragged(pts_top, tuft=10, seed=1):
    """Turns a top outline into a ragged one: a tuft tip between every two points (mirrored by the caller)."""
    rnd = random.Random(seed)
    out = []
    for i, (x, y) in enumerate(pts_top):
        out.append((x, y))
        if i < len(pts_top) - 1:
            nx, ny = pts_top[i + 1]
            out.append(((x + nx) / 2 + rnd.uniform(-4, 4), (y + ny) / 2 - tuft - rnd.uniform(0, 8)))
    return out


# =============================================================================================
# Duskweaver
# =============================================================================================
def duskweaver():
    b = "duskweaver"
    # Body: a hunched, rangy wolf with a ragged, smoking coat. Haunch at the back, deep chest at the front.
    top = [(46, -42), (30, -64), (6, -74), (-20, -72), (-46, -70), (-74, -74), (-100, -70), (-124, -58), (-140, -38), (-150, -16)]
    pts = [(56, 0), (54, -22)] + ragged(top, 13, 3) + [(-156, 0)]
    sil = poly(pts + [(x, -y) for x, y in reversed(pts[1:-1])])
    sh = ""
    for s in (-1, 1):
        sh += el(-50, 70 * s, 124, 28, FUR_D)
        sh += el(-46, 80 * s, 112, 15, FUR_X)
        for i, x in enumerate(range(-140, 40, 16)):  # rough fur strokes down the flanks
            sh += path(f"M {x},{(34 + (i % 3) * 7) * s} q -10,{14 * s} -22,{20 * s}", "none", FUR_X, 4)
        # the glowing spiral on the shoulder
        cx, cy = 6, 40 * s
        spiral = f"M {cx},{cy} " + " ".join(
            f"L {cx + math.cos(t) * t * 2.4:.1f},{cy + math.sin(t) * t * 2.4 * s:.1f}" for t in [k * 0.45 for k in range(1, 24)])
        sh += glyph(spiral, 4.0)
        sh += glyph(f"M -118,{36 * s} L -96,{26 * s} L -84,{42 * s} L -62,{30 * s}", 3.5)
    sh += el(-40, 0, 150, 30, FUR_L, 0.8)  # lit spine
    sh += el(-40, 0, 110, 12, "#9A88C8", 0.7)
    write(b, "body", "-176 -100 244 200", "0 0", clipped(sil, FUR, sh, 10), "Duskweaver - ragged shade-wolf torso with the glowing spiral.")

    # Crest: hooked shadow spikes down the spine, smaller to the tail, rear first so each overlaps the one behind.
    c = ""
    # A ridge of hooked spines down the middle; a few side spines only over the shoulders.
    rows = [(-116, 30, 13), (-90, 40, 16), (-62, 48, 18), (-34, 52, 19), (-6, 46, 17), (18, 34, 14)]
    for x, ln, wd in rows:
        if -70 < x < 0:
            for s in (-1, 1):
                c += spike(x, 14 * s, ln * 0.6, wd * 0.7, 180 - 42 * s, hook=0.3 * s)
        c += spike(x + 6, 0, ln, wd, 180 - 6, base=SMOKE_L, hook=0.12)
    write(b, "crest", "-206 -84 256 168", "0 0", c, "Duskweaver - hooked shadow spikes along the back.")

    # Neck ruff: a dark, smoky collar whose tips trail violet wisps.
    rnd = random.Random(11)
    pts = []
    for i in range(32):
        a = 2 * math.pi * i / 32
        r = 62 if i % 2 else 46
        r *= 1.0 + rnd.uniform(-0.06, 0.08)
        pts.append((math.cos(a) * r, math.sin(a) * r))
    ruff = path(poly(pts), SMOKE, INK, 9)
    ruff += path(blob(-4, 0, 44, 46, 14, 0.2, 12), SMOKE_L)
    ruff += el(-8, 0, 24, 28, FUR_L, 0.5)
    for i in range(0, 32, 2):  # glowing tips
        x, y = pts[i + 1] if i + 1 < 32 else pts[0]
        ruff += el(x * 0.96, y * 0.96, 3.2, 3.2, GLOW, 0.85)
    write(b, "mane", "-82 -80 120 160", "0 0", ruff, "Duskweaver - smoky neck ruff with glowing wisp tips.")

    # Head: long snout, jagged cheek fur, two hooked horns, violet eyes, fangs. Pivot at the neck.
    sil = ("M 128,0 C 128,-10 122,-16 110,-18 C 94,-21 82,-26 68,-36 C 56,-46 44,-56 26,-58 L 16,-70 L 6,-54 "
           "C -8,-52 -18,-42 -22,-26 L -32,-18 L -24,-8 L -32,0 L -24,8 L -32,18 L -22,26 C -18,42 -8,52 6,54 L 16,70 "
           "L 26,58 C 44,56 56,46 68,36 C 82,26 94,21 110,18 C 122,16 128,10 128,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(28, 48 * s, 56, 15, FUR_D)
        sh += path(f"M 60,{30 * s} C 80,{20 * s} 98,{17 * s} 118,{12 * s}", "none", FUR_X, 5)
    sh += el(30, 0, 60, 18, FUR_L, 0.9) + el(84, 0, 40, 8, "#9A88C8", 0.8)
    sh += glyph("M 0,0 L 26,-6 L 44,0", 3.0)  # crack of light on the brow
    after = ""
    for s in (-1, 1):
        after += spike(10, 34 * s, 70, 20, 180 + 26 * s, base=FUR_X, hook=0.35 * s, w=5)  # horns sweeping back
        e = f"M 46,{22 * s} L 72,{15 * s} L 80,{22 * s} L 64,{31 * s} Z"
        after += path(e, "#12081F", INK, 5) + path(f"M 50,{22.5 * s} L 71,{17 * s} L 76,{22.5 * s} L 63,{28 * s} Z", GLOW)
        after += path(f"M 58,{21.5 * s} L 68,{19.5 * s} L 69,{22.5 * s} Z", GLOW_L)
        after += path(f"M 40,{13 * s} L 74,{8 * s} L 84,{15 * s} L 48,{20 * s} Z", FUR_X, INK, 4)  # brow ridge
    after += el(126, 0, 10, 13, INK) + el(124, 0, 6, 9, "#3A2C52") + el(122, -3, 3, 3, "#8A7AAA")
    for s in (-1, 1):  # fangs at the lip corners
        after += path(f"M 96,{18 * s} L 102,{30 * s} L 107,{17 * s} Z", "#EDE4F7", INK, 3)
        after += path(f"M 78,{24 * s} L 82,{33 * s} L 86,{23 * s} Z", "#EDE4F7", INK, 3)
    write(b, "head", "-50 -96 190 192", "8 0", clipped(sil, FUR, sh, 10, after=after), "Duskweaver - wolf head, hooked horns, violet eyes.")

    ear = path("M 0,-15 L 44,-6 L 36,0 L 46,4 L 0,15 C -6,6 -6,-6 0,-15 Z", FUR_D, INK, 8) + path("M 6,-7 L 28,-2 L 6,7 Z", "#8C5A9E")
    write(b, "ear", "-12 -24 66 48", "0 0", ear, "Duskweaver - torn ear.")
    paw = clipped("M -22,0 C -22,-18 -6,-22 10,-20 C 24,-18 30,-10 30,0 C 30,10 24,18 10,20 C -6,22 -22,18 -22,0 Z", FUR,
                  el(-4, 0, 18, 18, FUR_L, 0.8) + el(-6, -4, 10, 8, "#9A88C8", 0.7), 8,
                  after="".join(path(f"M 24,{y - 4} L 40,{y * 1.15:.1f} L 24,{y + 4} Z", "#E6DCF2", INK, 3) for y in (-12, -4, 4, 12)))
    write(b, "hoof", "-34 -30 84 60", "0 0", paw, "Duskweaver - clawed paw.")
    # Tail: a plume of smoke that frays into wisps, glowing at the tips.
    tail = path("M 0,0 C -30,-26 -78,-30 -116,-18 C -134,-10 -150,-18 -160,-6 C -150,-2 -146,6 -160,10 C -142,16 -130,8 -116,16 C -80,28 -34,24 0,0 Z",
                SMOKE, INK, 9)
    tail += path("M -6,-2 C -34,-18 -76,-20 -108,-8 C -84,4 -40,6 -6,-2 Z", FUR, None, 0, ' opacity="0.9"')
    tail += path("M -30,-6 C -56,-12 -82,-10 -100,-6", "none", FUR_L, 5, ' opacity="0.7"')
    for x, y in ((-160, -6), (-160, 10), (-128, -20), (-132, 20)):
        tail += el(x, y, 5, 5, GLOW, 0.9)
    write(b, "tail", "-176 -44 186 88", "0 0", tail, "Duskweaver - smoky tail fraying into glowing wisps.")


# =============================================================================================
# Mycelium King
# =============================================================================================
def mycelium_king():
    k = "mycelium_king"
    # Cap seen from above: a broad, scalloped dome; light on the crown, deep violet at the rim, glowing spots.
    n = 28
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        r = 150 if i % 2 == 0 else 141
        pts.append((math.cos(a) * r, math.sin(a) * r * 0.96))
    d = "M " + " ".join(
        f"Q {pts[i][0]:.1f},{pts[i][1]:.1f} {(pts[i][0] + pts[(i + 1) % n][0]) / 2:.1f},{(pts[i][1] + pts[(i + 1) % n][1]) / 2:.1f}"
        for i in range(n))
    sil = f"M {(pts[-1][0] + pts[0][0]) / 2:.1f},{(pts[-1][1] + pts[0][1]) / 2:.1f} " + d[2:] + " Z"
    sh = el(0, 0, 150, 146, CAP_D)
    sh += el(-10, -8, 124, 120, CAP)
    sh += el(-24, -22, 84, 78, CAP_L, 0.85)
    sh += el(-34, -34, 40, 34, "#D4B2FA", 0.7)
    for i in range(14):  # radial ridges
        a = 2 * math.pi * i / 14 + 0.1
        sh += path(f"M {math.cos(a) * 70:.0f},{math.sin(a) * 70:.0f} Q {math.cos(a + 0.08) * 110:.0f},{math.sin(a + 0.08) * 110:.0f} {math.cos(a) * 146:.0f},{math.sin(a) * 146:.0f}",
                   "none", CAP_X, 4, ' opacity="0.55"')
    after = ""
    rnd = random.Random(31)
    for i in range(16):  # glowing spots, bigger towards the crown
        a = rnd.uniform(0, 2 * math.pi)
        r = rnd.uniform(40, 128)
        size = 15 - r * 0.07 + rnd.uniform(-2, 2)
        x, y = math.cos(a) * r, math.sin(a) * r
        after += el(x, y, size + 3, size * 0.9 + 3, CAP_X, 0.8) + el(x, y, size, size * 0.9, SPOT) + el(x - size * 0.3, y - size * 0.3, size * 0.35, size * 0.3, "#FFFFFF", 0.9)
    write(k, "cap", "-164 -160 328 320", "0 0", clipped(sil, CAP, sh, 11, after=after), "Mycelium King - glowing scalloped cap seen from above.")

    # Crown: a ring of small spired caps round the top of the cap.
    c = ""
    for i in range(7):
        a = 2 * math.pi * i / 7 - math.pi / 2
        x, y = math.cos(a) * 34, math.sin(a) * 34
        c += spike(x, y, 46, 22, math.degrees(a), base=CAP_X, edge=SPOT_G, hook=0.0, w=5)
    c += path(blob(0, 0, 34, 32, 12, 0.12, 40), CAP_X, INK, 6) + path(blob(-4, -4, 22, 20, 10, 0.12, 41), "#6A3AB0")
    c += el(0, 0, 10, 10, GLOW) + el(-3, -3, 4, 4, GLOW_L)
    write(k, "crown", "-90 -90 180 180", "0 0", c, "Mycelium King - crown of spired caps.")

    # Gills: the underside showing when the cap tips back (radial lamellae, glowing).
    g = path(blob(0, 0, 146, 140, 28, 0.03, 50), "#3B1E66", INK, 9)
    for i in range(48):
        a = 2 * math.pi * i / 48
        g += path(f"M {math.cos(a) * 36:.0f},{math.sin(a) * 34:.0f} L {math.cos(a) * 138:.0f},{math.sin(a) * 132:.0f}", "none", "#C89BF5", 4, ' opacity="0.8"')
    g += path(blob(0, 0, 40, 38, 12, 0.08, 51), STEM_D, INK, 6) + el(-6, -6, 24, 22, STEM)
    write(k, "gills", "-156 -150 312 300", "0 0", g, "Mycelium King - gills under the cap (shown when it wilts).")

    # Face: the beast head beneath the cap, looking forward (+X): heavy jaw, glowing eyes, fangs, cheek spines.
    sil = ("M 120,0 C 120,-14 112,-24 98,-30 C 82,-38 70,-48 52,-54 C 30,-60 6,-58 -14,-48 C -30,-40 -40,-22 -40,0 "
           "C -40,22 -30,40 -14,48 C 6,58 30,60 52,54 C 70,48 82,38 98,30 C 112,24 120,14 120,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(40, 50 * s, 70, 16, SKIN_D)
        sh += path(f"M 60,{34 * s} C 80,{26 * s} 100,{20 * s} 116,{10 * s}", "none", SKIN_D, 5)
    sh += el(40, 0, 70, 22, SKIN_L, 0.9)
    sh += glyph("M -10,0 L 20,-8 L 40,0 L 20,8 Z", 3.0)
    after = ""
    for s in (-1, 1):
        after += spike(8, 44 * s, 56, 18, 180 + 40 * s, base=CAP_X, edge=SPOT_G, hook=0.3 * s, w=5)
        after += spike(40, 50 * s, 40, 14, 120 * s if s > 0 else -120, base=CAP_X, edge=SPOT_G, hook=0.2 * s, w=4)
        e = f"M 54,{24 * s} L 80,{17 * s} L 88,{25 * s} L 70,{34 * s} Z"
        after += path(e, "#12081F", INK, 5) + path(f"M 58,{24.5 * s} L 79,{19 * s} L 84,{25 * s} L 69,{31 * s} Z", LIME)
        after += path(f"M 66,{23.5 * s} L 76,{21 * s} L 77,{24.5 * s} Z", "#F4FFE0")
        after += path(f"M 48,{14 * s} L 84,{9 * s} L 94,{16 * s} L 56,{21 * s} Z", SKIN_D, INK, 4)
        for x in (84, 98, 110):  # rows of fangs
            after += path(f"M {x - 5},{(26 - (x - 84) * 0.5) * s:.1f} L {x},{(38 - (x - 84) * 0.5) * s:.1f} L {x + 5},{(25 - (x - 84) * 0.5) * s:.1f} Z", "#F0E6F8", INK, 3)
    write(k, "face", "-56 -100 190 200", "0 0", clipped(sil, SKIN, sh, 10, after=after), "Mycelium King - beast face under the cap.")

    # Tendril segment along +X: a tapering hypha arm with glowing nodules underneath.
    sil = "M 0,-26 C 40,-24 80,-18 116,-10 C 126,-6 128,6 116,10 C 80,18 40,24 0,26 C -10,14 -10,-14 0,-26 Z"
    sh = el(56, -18, 70, 8, SKIN_D) + el(56, 18, 70, 8, SKIN_D) + el(56, -4, 60, 7, SKIN_L, 0.8)
    after = "".join(el(x, 0, r, r, GLOW, 0.95) + el(x - r * 0.3, -r * 0.3, r * 0.4, r * 0.4, GLOW_L) for x, r in ((22, 7), (54, 6), (84, 5), (108, 4)))
    write(k, "tendril", "-16 -40 152 80", "0 0", clipped(sil, SKIN, sh, 9, after=after), "Mycelium King - tendril segment (chained, tapering).")

    # Base: the stem and the mass of hyphae under the cap, threads reaching out over the ground.
    base = ""
    rnd = random.Random(60)
    for i in range(22):  # root threads
        a = 2 * math.pi * i / 22 + rnd.uniform(-0.1, 0.1)
        r0, r1 = 90, rnd.uniform(160, 200)
        mx, my = math.cos(a + 0.15) * (r0 + r1) * 0.5, math.sin(a + 0.15) * (r0 + r1) * 0.5
        dd = f"M {math.cos(a) * r0:.0f},{math.sin(a) * r0:.0f} Q {mx:.0f},{my:.0f} {math.cos(a) * r1:.0f},{math.sin(a) * r1:.0f}"
        base += path(dd, "none", INK, 11) + path(dd, "none", STEM_D, 6) + path(dd, "none", "#E2CFF2", 2, ' opacity="0.7"')
        base += el(math.cos(a) * r1, math.sin(a) * r1, 4, 4, GLOW, 0.9)
    base += path(blob(0, 0, 116, 112, 18, 0.18, 61), MOSS_D, INK, 9)
    base += path(blob(-6, -6, 100, 96, 16, 0.2, 62), SKIN_D)
    base += path(blob(0, 0, 64, 62, 14, 0.12, 63), STEM_D, INK, 7) + path(blob(-8, -8, 50, 48, 12, 0.12, 64), STEM) + el(-18, -18, 20, 18, STEM_L)
    write(k, "base", "-210 -210 420 420", "0 0", base, "Mycelium King - stem and hyphae mass under the cap.")


# =============================================================================================
# Shadow Woods pieces: nests, sporeling, pods, mushrooms, the Fungal Ring, gloom, spore cloud, web, Dusk Spore
# =============================================================================================
def mushroom_upright(x, y, h, w, seed, cap=CAP, glow=True):
    """An upright glowing mushroom (unrotated, light from the top-left): stem, domed cap with spots."""
    out = path(f"M {x - w * 0.18:.1f},{y} C {x - w * 0.2:.1f},{y - h * 0.5:.1f} {x - w * 0.12:.1f},{y - h * 0.75:.1f} {x - w * 0.1:.1f},{y - h * 0.8:.1f} "
               f"L {x + w * 0.1:.1f},{y - h * 0.8:.1f} C {x + w * 0.12:.1f},{y - h * 0.75:.1f} {x + w * 0.2:.1f},{y - h * 0.5:.1f} {x + w * 0.18:.1f},{y} Z",
               STEM, INK, 5)
    out += path(f"M {x - w * 0.14:.1f},{y - 2} C {x - w * 0.16:.1f},{y - h * 0.5:.1f} {x - w * 0.1:.1f},{y - h * 0.7:.1f} {x - w * 0.04:.1f},{y - h * 0.78:.1f} L {x:.1f},{y - 2} Z", STEM_L, None, 0, ' opacity="0.8"')
    cy = y - h * 0.8
    capd = f"M {x - w * 0.5:.1f},{cy + w * 0.06:.1f} C {x - w * 0.52:.1f},{cy - w * 0.36:.1f} {x - w * 0.2:.1f},{cy - w * 0.52:.1f} {x:.1f},{cy - w * 0.52:.1f} " \
           f"C {x + w * 0.2:.1f},{cy - w * 0.52:.1f} {x + w * 0.52:.1f},{cy - w * 0.36:.1f} {x + w * 0.5:.1f},{cy + w * 0.06:.1f} " \
           f"C {x + w * 0.3:.1f},{cy + w * 0.14:.1f} {x - w * 0.3:.1f},{cy + w * 0.14:.1f} {x - w * 0.5:.1f},{cy + w * 0.06:.1f} Z"
    out += path(capd, cap, INK, 6)
    out += path(f"M {x - w * 0.42:.1f},{cy - w * 0.02:.1f} C {x - w * 0.42:.1f},{cy - w * 0.3:.1f} {x - w * 0.16:.1f},{cy - w * 0.44:.1f} {x + w * 0.04:.1f},{cy - w * 0.44:.1f} "
                f"C {x - w * 0.1:.1f},{cy - w * 0.3:.1f} {x - w * 0.24:.1f},{cy - w * 0.12:.1f} {x - w * 0.42:.1f},{cy - w * 0.02:.1f} Z", CAP_L, None, 0, ' opacity="0.8"')
    rnd = random.Random(seed)
    for _ in range(3):
        sx, sy = x + rnd.uniform(-0.3, 0.3) * w, cy - rnd.uniform(0.12, 0.38) * w
        r = w * rnd.uniform(0.05, 0.08)
        out += el(sx, sy, r, r * 0.8, SPOT if glow else "#D8C4EC")
    out += path(f"M {x - w * 0.46:.1f},{cy + w * 0.07:.1f} C {x - w * 0.3:.1f},{cy + w * 0.13:.1f} {x + w * 0.3:.1f},{cy + w * 0.13:.1f} {x + w * 0.46:.1f},{cy + w * 0.07:.1f}",
                "none", SPOT_G if glow else STEM_D, 3, ' opacity="0.9"')
    return out


def sporeling(v):
    """The Mycelium King's sporeling (owner 2026-12-25: finer, stronger, a little uncanny): a husk of pale root under a
    tattered hood that bends back in a hooked tip, hollow eyes and a jagged maw lit from inside, root claws. Upright,
    looking to +X; the parts move apart (BossRenderer): body, cap, arm, foot, and the inner light drawn on top."""
    eyes = ("M -9,-13 C -3,-12 5,-7 8,-2 C 6,5 -5,6 -10,1 C -12,-4 -11,-9 -9,-13 Z",
            "M 13,-2 C 16,-8 22,-12 27,-13 C 30,-7 28,3 20,4 C 15,4 12,2 13,-2 Z")
    maw = "M -12,8 C -2,12 14,12 25,7 C 26,13 24,17 20,20 C 12,24 -2,24 -8,20 C -11,16 -13,12 -12,8 Z"
    sil = "M -27,27 C -32,10 -27,-14 -20,-32 L 25,-32 C 32,-14 37,10 32,27 C 22,34 -16,34 -27,27 Z"
    sh = path("M -40,14 C -18,24 22,24 44,12 L 44,44 L -40,44 Z", "#8D73B6") + path("M -40,24 C -18,32 22,32 44,22 L 44,44 L -40,44 Z", SKIN)
    sh += path("M 25,-34 C 32,-10 31,14 25,34 L 46,34 L 46,-34 Z", "#A48BC8", None, 0, ' opacity="0.8"')
    sh += path("M -21,-32 C -27,-12 -30,8 -25,22 C -20,6 -18,-14 -13,-32 Z", STEM_L, None, 0, ' opacity="0.85"')
    for x, y0, y1, b in ((-19, 6, 26, -3), (-6, 27, 34, -2), (10, 27, 34, 2), (31, 2, 22, 2)):  # grain of the root
        sh += path(f"M {x},{y0} Q {x + b},{(y0 + y1) / 2} {x + b * 0.5},{y1}", "none", SKIN_D, 2.5, ' opacity="0.7"')
    body = clipped(sil, "#CDB9E4", sh, 6)
    body += path("M -36,-31 C -20,-40 28,-40 44,-31 C 30,-21 -24,-21 -36,-31 Z", "#22103C", INK, 5)  # the gills under the hood
    for i in range(9):
        x = -26 + i * 7.2
        body += path(f"M {x:.1f},-25 L {3 + (x - 3) * 0.55:.1f},-35", "none", GLOW if i % 2 else GLOW_D, 2.2, ' opacity="0.9"')
    for e in eyes:
        body += path(e, "#0E0619", INK, 3)
    body += path(maw, "#0E0619", INK, 4)
    body += path("M -7,14 C 0,17 13,17 20,13 C 19,18 13,21 6,21 C 0,21 -6,18 -7,14 Z", "#4F8F34")
    fang = STEM_L
    for x, y, w, h in ((-7, 9.6, 5, 6), (1, 11, 6, 7), (10, 11, 6, 7), (18, 9.6, 5, 6)):
        body += path(f"M {x - w / 2},{y - 1} L {x + w / 2},{y - 1} L {x + 0.5},{y + h} Z", fang, INK, 1.8)
    for x, y, w, h in ((-3, 21.6, 5, 5), (6, 22.4, 5, 6), (14, 21.6, 5, 5)):
        body += path(f"M {x - w / 2},{y} L {x + w / 2},{y} L {x},{y - h} Z", fang, INK, 1.8)
    write(v, "sporeling", "-46 -46 96 86", "0 30", body, "Shadow Woods - sporeling: the husk (bursts into spores).")

    light = path("M -7,-9 C -2,-8 3,-5 5,-2 C 2,2 -5,3 -8,0 C -9,-3 -8,-6 -7,-9 Z", LIME) + path("M 15,-2 C 18,-6 22,-8 25,-9 C 26,-5 24,1 19,1.5 C 16,1.5 14.5,0 15,-2 Z", LIME)
    light += path("M -5,-6 C -2,-5 1,-3 2,-1 C 0,1 -4,1 -6,-1 Z", "#F6FFE0") + path("M 18,-2 C 20,-4 22,-5.5 24,-6 C 24,-3 22,0 19.5,0 Z", "#F6FFE0")
    light += path("M -5,15.5 C 2,18.5 12,18.5 18,15 C 16,18.5 11,20.5 6,20.5 C 1,20.5 -4,18.5 -5,15.5 Z", LIME)
    write(v, "sporeling_light", "-46 -46 96 86", "0 30", light, "Shadow Woods - sporeling: eyes and maw lit from inside (additive).")

    hood = ("M -50,-12 C -52,-32 -38,-50 -20,-58 C -13,-64 -14,-74 -36,-78 C -16,-94 14,-84 18,-62 C 38,-54 52,-34 50,-12 "
            "L 44,0 L 36,-9 L 28,5 L 20,-8 L 11,2 L 2,-9 L -8,4 L -17,-8 L -27,6 L -35,-8 L -44,1 Z")
    sh = path("M -60,-24 C -30,-8 30,-8 60,-24 L 60,12 L -60,12 Z", CAP_D) + path("M -60,-14 C -30,0 30,0 60,-14 L 60,12 L -60,12 Z", CAP_X)
    sh += path("M 18,-66 C 40,-52 50,-30 46,-8 L 62,-8 L 62,-70 Z", CAP_D, None, 0, ' opacity="0.75"')
    sh += path("M -42,-24 C -40,-42 -26,-52 -10,-58 C 0,-66 -2,-78 -18,-80 C -4,-86 10,-78 8,-60 C -10,-54 -28,-42 -42,-24 Z", CAP_L, None, 0, ' opacity="0.9"')
    for d in ("M -30,-8 C -30,-24 -22,-36 -10,-46", "M -3,-10 C -5,-26 -1,-40 6,-54", "M 24,-9 C 26,-24 22,-38 13,-50", "M -24,-28 C -30,-30 -35,-28 -40,-22", "M 23,-28 C 30,-30 34,-26 38,-19"):
        sh += path(d, "none", GLOW_D, 5, ' opacity="0.6"') + path(d, "none", GLOW, 2.2)
    for x, y, r in ((-18, -40, 6.5), (13, -34, 7.5), (32, -30, 4.6), (-34, -20, 4.4), (2, -66, 4.2), (-9, -22, 3.6)):  # spots like pale eyes
        sh += el(x, y, r + 2.4, r * 0.86 + 2, CAP_X) + el(x, y, r, r * 0.84, SPOT) + el(x + 0.22 * r, y + 0.1 * r, r * 0.42, r * 0.5, GLOW_D)
    cap = clipped(hood, CAP, sh, 7)
    for x, y, h in ((-27, 7, 9), (28, 6, 8), (-8, 5, 6)):  # slime off the rags
        cap += path(f"M {x - 2.4},{y - 3} C {x - 3},{y + h * 0.5} {x - 3.4},{y + h} {x},{y + h + 2} C {x + 3.4},{y + h} {x + 3},{y + h * 0.5} {x + 2.4},{y - 3} Z", LIME, INK, 2)
    write(v, "sporeling_cap", "-62 -100 124 122", "2 -14", cap, "Shadow Woods - sporeling: the tattered hood.")

    arm = path("M -5,-6 C 10,-10 22,-6 28,2 L 42,0 L 34,7 L 44,13 L 32,13 L 34,24 L 24,14 C 16,6 6,5 -5,6 Z", SKIN_L, INK, 5)
    arm += path("M 0,-3 C 10,-6 19,-3 25,3", "none", STEM, 3) + path("M 42,0 L 33,3 L 34,6 Z M 44,13 L 33,9 L 32,12 Z M 34,24 L 26,14 L 30,13 Z", STEM_L)
    write(v, "sporeling_arm", "-14 -16 64 48", "0 0", arm, "Shadow Woods - sporeling: root claw.")
    foot = path("M -9,-6 C -10,4 -14,10 -18,17 L -8,14 L -3,20 L 4,15 L 12,20 L 13,14 L 24,16 C 20,8 12,4 10,-6 Z", SKIN, INK, 5)
    foot += path("M -4,-3 C -5,4 -7,8 -9,11", "none", SKIN_L, 3)
    write(v, "sporeling_foot", "-26 -14 58 42", "0 0", foot, "Shadow Woods - sporeling: root foot.")


def common():
    v = "shadow"
    # Spore nest: a mound of mycelium with a cluster of glowing mushrooms (upright, unrotated).
    ne = el(0, 34, 96, 30, "#120A20", 0.45)
    ne += path(blob(0, 26, 88, 32, 16, 0.25, 70), MOSS_D, INK, 6) + path(blob(-6, 22, 72, 24, 14, 0.25, 71), SKIN_D)
    for i in range(9):  # hyphae on the mound
        a = 2 * math.pi * i / 9
        ne += path(f"M 0,26 Q {math.cos(a + 0.3) * 40:.0f},{26 + math.sin(a + 0.3) * 14:.0f} {math.cos(a) * 80:.0f},{26 + math.sin(a) * 26:.0f}", "none", "#C6A8E6", 2.5, ' opacity="0.7"')
    for x, y, h, w, s in ((-48, 34, 60, 46, 1), (46, 36, 54, 42, 2), (-18, 40, 50, 40, 3), (22, 22, 96, 70, 4), (-32, 12, 82, 58, 5)):
        ne += mushroom_upright(x, y, h, w, s)
    write(v, "nest", "-110 -110 220 180", "0 30", ne, "Shadow Woods - spore nest (Mycelium King weak point).")
    nb = el(0, 34, 90, 26, "#120A20", 0.4) + path(blob(0, 26, 84, 28, 16, 0.3, 72), MOSS_D, INK, 6) + path(blob(-6, 22, 66, 20, 14, 0.3, 73), "#2B2238")
    for x, y, h, w in ((-30, 30, 26, 30), (24, 28, 22, 28), (0, 36, 18, 24)):  # withered stumps
        nb += path(f"M {x - w * 0.2},{y} L {x - w * 0.16},{y - h} L {x + w * 0.16},{y - h - 4} L {x + w * 0.2},{y} Z", STEM_D, INK, 5)
        nb += path(blob(x, y - h - 2, w * 0.3, w * 0.14, 8, 0.4, int(x + 90)), "#4A3A5E", INK, 4)
    write(v, "nest_broken", "-110 -70 220 140", "0 30", nb, "Shadow Woods - spent spore nest.")

    sporeling(v)

    pod = path(blob(0, 0, 30, 28, 12, 0.15, 90), CAP, INK, 6) + path(blob(-6, -6, 18, 16, 10, 0.2, 91), CAP_L, None, 0, ' opacity="0.85"')
    pod += el(8, 6, 6, 5, SPOT) + el(-10, 8, 4, 4, SPOT) + el(6, -12, 4, 3, SPOT) + el(-6, -10, 4, 3, "#FFFFFF", 0.8)
    write(v, "spore_pod", "-40 -40 80 80", "0 0", pod, "Shadow Woods - spore pod (thrown).")

    write(v, "mushroom", "-40 -78 80 96", "0 10", mushroom_upright(0, 10, 70, 60, 7), "Shadow Woods - glowing mushroom (rings, arena edge).")

    # The Fungal Ring: a mossy stone dais in a ring of glowing mushrooms, a socket for the Dusk Spore.
    h = el(4, 14, 156, 120, "#0A0614", 0.35) + path(blob(0, 4, 140, 106, 18, 0.12, 100), MOSS_D, INK, 6) + path(blob(-4, 0, 118, 88, 16, 0.14, 101), MOSS)
    h += path(blob(0, 0, 76, 56, 14, 0.08, 102), "#5E5670", INK, 7) + path(blob(-4, -4, 62, 44, 12, 0.1, 103), "#7A7290")
    for r, rr in ((58, 40),):
        h += path(blob(0, 0, r, rr, 14, 0.05, 104), "none", "#4A4260", 4)
    h += path(blob(0, 0, 30, 22, 12, 0.1, 105), "#2C2240", INK, 6) + path(blob(0, -2, 20, 14, 10, 0.1, 106), "#150C24")
    h += glyph("M -26,0 C -14,-16 14,-16 26,0 C 14,16 -14,16 -26,0 Z", 3.0)
    ring = []
    for i in range(10):
        a = 2 * math.pi * i / 10 + 0.15
        ring.append((math.cos(a) * 122, math.sin(a) * 90 + 8, i))
    for x, y, i in sorted(ring, key=lambda q: q[1]):  # back ones first
        hgt = 52 if i % 2 == 0 else 38
        h += mushroom_upright(x, y, hgt, hgt * 0.8, 110 + i)
    write(v, "shrine", "-176 -150 352 290", "0 0", h, "Shadow Woods - the Fungal Ring (Mycelium King summoning site).")

    # Gloom: a dark spot on the ground, ragged, with curling wisps (flat decal).
    gl = path(blob(0, 0, 100, 92, 18, 0.3, 120), "#140C24", None, 0, ' opacity="0.92"') + path(blob(-4, -4, 74, 66, 14, 0.3, 121), "#0A0614")
    for i in range(7):
        a = 2 * math.pi * i / 7 + 0.3
        gl += path(f"M {math.cos(a) * 60:.0f},{math.sin(a) * 56:.0f} Q {math.cos(a + 0.4) * 96:.0f},{math.sin(a + 0.4) * 90:.0f} {math.cos(a + 0.2) * 112:.0f},{math.sin(a + 0.2) * 104:.0f}",
                   "none", "#3A2260", 6, ' opacity="0.8"')
    gl += path(blob(0, 0, 90, 84, 18, 0.3, 122), "none", "#6A3AB0", 3, ' opacity="0.6"')
    write(v, "gloom", "-120 -112 240 224", "0 0", gl, "Shadow Woods - Duskweaver's dark spot (flat).")

    # Spore cloud: puffy toxic haze (flat, drawn with alpha).
    sc = ""
    rnd = random.Random(130)
    for i in range(9):
        a = 2 * math.pi * i / 9
        x, y = math.cos(a) * 52, math.sin(a) * 48
        sc += path(blob(x, y, 46, 42, 10, 0.2, 131 + i), "#6E8A4E", None, 0, ' opacity="0.55"')
    sc += path(blob(0, 0, 70, 66, 12, 0.2, 140), "#8E70B8", None, 0, ' opacity="0.6"') + path(blob(-12, -12, 44, 40, 10, 0.2, 141), "#B898DC", None, 0, ' opacity="0.55"')
    for _ in range(10):
        sc += el(rnd.uniform(-70, 70), rnd.uniform(-64, 64), 4, 4, LIME, 0.9)
    write(v, "spore_cloud", "-110 -106 220 212", "0 0", sc, "Shadow Woods - toxic spore cloud (flat).")

    # Web: a glob of silk with trailing strands, pointing +X.
    wb = path("M 26,0 C 26,-14 14,-22 0,-22 C -14,-22 -24,-12 -24,0 C -24,12 -14,22 0,22 C 14,22 26,14 26,0 Z", "#E9E1F6", INK, 5)
    for a in range(0, 360, 45):
        r = math.radians(a)
        wb += path(f"M 0,0 L {math.cos(r) * 22:.1f},{math.sin(r) * 22:.1f}", "none", "#A796C8", 2)
    wb += path("M 0,-12 C 8,-12 12,-4 12,0 C 12,8 4,12 0,12 C -8,12 -12,4 -12,0 C -12,-8 -6,-12 0,-12 Z", "none", "#A796C8", 2)
    for y in (-10, 0, 10):
        wb += path(f"M -22,{y} C -40,{y - 4} -56,{y + 4} -72,{y}", "none", "#E9E1F6", 3, ' opacity="0.85"')
    write(v, "web", "-80 -28 112 56", "0 0", wb, "Shadow Woods - web glob (Duskweaver).")

    # Dusk Spore (item icon): a pulsing violet spore sac, wisps curling off it.
    ds = path(blob(0, 6, 42, 40, 12, 0.12, 150), CAP, INK, 7) + path(blob(-8, -2, 26, 22, 10, 0.15, 151), CAP_L, None, 0, ' opacity="0.85"')
    ds += el(10, 14, 9, 8, SPOT) + el(-14, 18, 6, 5, SPOT) + el(12, -10, 6, 5, SPOT) + el(-10, -10, 6, 5, "#FFFFFF", 0.8)
    ds += glyph("M -4,-34 C -12,-46 2,-54 -6,-64", 3.0) + glyph("M 14,-30 C 22,-40 14,-50 24,-58", 2.6)
    write(v, "dusk_spore", "-56 -72 112 128", "0 0", ds, "Dusk Spore - offered at the Fungal Ring to wake the Mycelium King.")


duskweaver()
mycelium_king()
common()
print("ok")
