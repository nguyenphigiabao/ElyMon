"""Phase 4G Verdant Forest bosses: Brambleback and Ancient Treant (assets/svg/bosses/<boss>/<part>.svg).

Design source: the owner's "Biome Boss Lineup" sheet, turned into the game's top-down view. Same conventions
as the pet rigs (facing +X, data-units 4, art radius 30 = 120 units, data-pivot = rotation point, one ink,
overhead dome light) but baked at a much higher resolution (gfx/BossArt) because bosses are drawn huge.
Only the left (-y) side of mirrored parts is authored.

Run:  python tools/gen_boss_verdant_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "bosses")
INK = "#2B1D1A"
LEAF_INK = "#16301A"
BARK, BARK_D, BARK_L, BARK_X = "#5E4330", "#3F2C20", "#80603F", "#2E2018"
LEAF, LEAF_D, LEAF_L, LEAF_X = "#4C9A36", "#2F6E2C", "#8AD455", "#1F4D22"
MOSS, MOSS_L = "#4F7F2C", "#7DB23E"
GLOW, GLOW_L = "#7CF04A", "#DEFFB0"
BONE, BONE_D, BONE_L = "#D9C49A", "#A98F62", "#F3E6C4"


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


def mirror(d_fn):
    """d_fn(sign) -> svg text for one side; returns both sides."""
    return d_fn(-1) + d_fn(1)


def rot(x, y, a):
    return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)


def leaf(x, y, length, width, deg, base=LEAF, shade=LEAF_D, light=LEAF_L, ink=LEAF_INK, w=7, bend=0.12, serrate=True):
    """A pointed leaf from (x, y): ink edge, lit half, shaded half, midrib. Serrated like a holly blade."""
    a = math.radians(deg)

    def pt(u, v):
        px, py = u * length, v * width + bend * length * u * u
        rx, ry = rot(px, py, a)
        return f"{x + rx:.1f},{y + ry:.1f}"
    top = [(0.10, -0.30), (0.30, -0.50), (0.38, -0.40), (0.56, -0.44), (0.62, -0.32), (0.80, -0.22)] if serrate else \
          [(0.12, -0.32), (0.34, -0.5), (0.6, -0.40), (0.82, -0.18)]
    bot = [(u, -v) for u, v in reversed(top)]
    full = "M " + pt(0, 0) + " L " + " L ".join(pt(*q) for q in top) + " L " + pt(1, 0) + " L " + " L ".join(pt(*q) for q in bot) + " Z"
    upper = "M " + pt(0, 0) + " L " + " L ".join(pt(*q) for q in top) + " L " + pt(1, 0) + " L " + pt(0.5, 0) + " Z"
    gl = "M " + pt(0.16, -0.18) + " L " + pt(0.34, -0.34) + " L " + pt(0.58, -0.26) + " L " + pt(0.42, -0.16) + " Z"
    return (path(full, ink, ink, w) + path(full, shade) + path(upper, base) + path(gl, light) +
            path("M " + pt(0.04, 0) + " L " + pt(0.5, 0) + " L " + pt(0.92, 0), "none", ink, max(1.6, w * 0.3)))


def spiral(cx, cy, r, turns, start, w, color, squash=1.0, sign=1):
    pts = []
    n = int(26 * turns)
    for i in range(n + 1):
        t = i / n
        a = math.radians(start) + sign * t * turns * 2 * math.pi
        k = r * (0.10 + 0.90 * t)
        pts.append(f"{cx + math.cos(a) * k:.1f},{cy + math.sin(a) * k * squash:.1f}")
    return path("M " + " L ".join(pts), "none", color, w)


def glyph(cx, cy, r, turns, start, w=6, squash=1.0, sign=1):
    return (spiral(cx, cy, r, turns, start, w + 7, "#1C2A16", squash, sign) + spiral(cx, cy, r, turns, start, w, GLOW, squash, sign) +
            spiral(cx, cy, r, turns, start, w * 0.35, GLOW_L, squash, sign))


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


def sym(top):
    """Closed symmetric path from cubic segments of the -y side: [(x0,y0), (c1,c2,p), ...]."""
    d = f"M {top[0][0]},{top[0][1]} "
    cur = top[0]
    back = []
    for c1, c2, p in top[1:]:
        d += f"C {c1[0]},{c1[1]} {c2[0]},{c2[1]} {p[0]},{p[1]} "
        back.append((cur, c1, c2))
        cur = p
    for p0, c1, c2 in reversed(back):
        d += f"C {c2[0]},{-c2[1]} {c1[0]},{-c1[1]} {p0[0]},{-p0[1]} "
    return d + "Z"


# =============================================================================================
# Brambleback
# =============================================================================================
def brambleback():
    b = "brambleback"
    sil = sym([(50, 0), ((50, -50), (30, -84), (-20, -90)), ((-70, -94), (-126, -74), (-146, -38)), ((-154, -22), (-156, -10), (-156, 0))])
    sh = ""
    for s in (-1, 1):
        sh += el(-50, 88 * s, 120, 34, "#432C20")
        sh += el(-46, 100 * s, 110, 20, "#33211A")
        sh += el(-66, 40 * s, 64, 20, "#6E4C36", 0.9)
        # coarse bristles on the flank
        for i, x in enumerate(range(-128, 34, 20)):
            sh += path(f"M {x},{(58 + (i % 3) * 7) * s} l -15,{9 * s}", "none", "#33211A", 4.5)
        # moss crawling up the barrel
        sh += path(blob(-104, 56 * s, 30, 17, 9, 0.5, 4 + s), MOSS) + path(blob(-110, 52 * s, 18, 9, 8, 0.5, 9 + s), MOSS_L)
        sh += path(blob(0, 70 * s, 24, 13, 9, 0.5, 14 + s), MOSS) + path(blob(-4, 67 * s, 13, 7, 8, 0.4, 19 + s), MOSS_L)
        # spirit spiral on the haunch
        sh += glyph(-58, 58 * s, 20, 1.75, 200, 6.0, 0.9, s)
        # bramble vines wrapped round the barrel
        for x0, x1, x2 in ((18, 4, 20), (-28, -44, -24), (-84, -102, -80)):
            d = f"M {x0},0 Q {x1},{46 * s} {x2},{96 * s}"
            sh += path(d, "none", LEAF_INK, 13) + path(d, "none", "#5C7A2C", 7.5) + path(d, "none", "#8BAA48", 2.4)
            for t in (0.34, 0.56, 0.8):
                px = (1 - t) ** 2 * x0 + 2 * t * (1 - t) * x1 + t * t * x2
                py = (2 * t * (1 - t) * 46 + t * t * 96) * s
                sh += path(f"M {px - 5:.1f},{py:.1f} L {px + 14:.1f},{py + 5 * s:.1f} L {px + 4:.1f},{py + 9 * s:.1f} Z", "#E6D9A6", LEAF_INK, 3)
    sh += el(36, 0, 26, 62, "#2A1A14", 0.45)
    write(b, "body", "-170 -108 236 216", "0 0", clipped(sil, "#5A3D2C", sh, 11),
          "Brambleback - giant boar barrel wrapped in thorny vines, moss and spirit spirals.")

    # Mane: rows of blade leaves along the spine, rear first so every row overlaps the one behind it.
    m = ""
    rows = [(-132, 52, 22), (-112, 64, 26), (-90, 74, 29), (-66, 82, 32), (-42, 86, 34), (-16, 84, 34), (10, 74, 31), (30, 58, 26)]
    for i, (x, ln, wd) in enumerate(rows):
        for s in (-1, 1):
            m += leaf(x, 20 * s, ln * 0.86, wd, 180 - 40 * s, bend=0.10 * s)
        for s in (-1, 1):
            m += leaf(x + 5, 8 * s, ln, wd, 180 - 14 * s, base="#5FB13E", bend=0.05 * s)
        m += leaf(x + 9, 0, ln * 1.08, wd * 0.92, 180, base="#74C648", shade="#3F8A34", light="#B6EE78", bend=0.0)
    write(b, "mane", "-236 -92 296 184", "0 0", m, "Brambleback - spiky leaf mane along the spine.")

    # Head: wedge with bark brow plates, four tusks, glowing eyes. Pivot at the neck.
    sil = sym([(140, 0), ((140, -18), (132, -27), (118, -30)), ((100, -34), (84, -50), (58, -56)), ((26, -60), (0, -42), (0, 0))])
    sh = ""
    for s in (-1, 1):
        sh += el(44, 54 * s, 60, 20, "#3C281D")
        sh += path(f"M 10,{30 * s} L 44,{20 * s} L 84,{16 * s} L 98,{26 * s} L 66,{38 * s} L 34,{52 * s} Z", "#4A3325", BARK_X, 4)
        sh += path(f"M 18,{30 * s} L 46,{24 * s} L 78,{20 * s}", "none", "#7B5A42", 4)
        sh += path(blob(30, 44 * s, 18, 8, 8, 0.5, 30 + s, 20 * s), MOSS)
    sh += path("M 12,0 L 30,-9 L 62,-11 L 96,-8 L 112,0 L 96,8 L 62,11 L 30,9 Z", "#73523C")
    sh += path("M 34,-4 L 62,-5 M 34,4 L 62,5 M 76,-4 L 94,-3 M 76,4 L 94,3", "none", "#4A3325", 3.5)
    after = ""
    for s in (-1, 1):  # eyes
        e = f"M 66,{25 * s} L 88,{19 * s} L 96,{25 * s} L 84,{31 * s} Z"
        after += path(e, "#10200C", INK, 5) + path(f"M 70,{25.5 * s} L 87,{21 * s} L 92,{25.5 * s} L 83,{29 * s} Z", GLOW)
        after += path(f"M 78,{25 * s} L 87,{23 * s} L 88,{26 * s} Z", GLOW_L)
        after += path(f"M 58,{16 * s} L 92,{13 * s} L 100,{19 * s} L 66,{22 * s} Z", BARK_D, INK, 4)  # angry brow
    after += el(136, 0, 15, 25, INK) + el(136, 0, 11, 21, "#C98D76") + el(133, 0, 6, 15, "#E2AC92")
    for s in (-1, 1):
        after += el(140, 8 * s, 4, 5.5, "#4E2A22")
        # upper (big) and lower (small) tusks
        big = f"M 104,{29 * s} C 118,{44 * s} 138,{62 * s} 168,{62 * s} C 184,{62 * s} 196,{50 * s} 198,{36 * s} C 182,{48 * s} 160,{46 * s} 146,{36 * s} C 136,{28 * s} 128,{22 * s} 122,{20 * s} Z"
        after += path(big, BONE, INK, 8)
        after += path(f"M 112,{31 * s} C 130,{48 * s} 148,{55 * s} 168,{55 * s} C 178,{55 * s} 188,{50 * s} 193,{43 * s} C 178,{52 * s} 156,{50 * s} 140,{39 * s} Z", BONE_L)
        after += path(f"M 110,{36 * s} L 120,{30 * s} M 122,{46 * s} L 132,{38 * s}", "none", BONE_D, 4)
        sm = f"M 88,{39 * s} C 92,{52 * s} 102,{66 * s} 118,{70 * s} C 112,{58 * s} 108,{46 * s} 106,{36 * s} Z"
        after += path(sm, BONE, INK, 6) + path(f"M 94,{42 * s} C 98,{52 * s} 103,{59 * s} 110,{63 * s} C 105,{54 * s} 102,{46 * s} 101,{40 * s} Z", BONE_L)
    # leaf tuft between the ears
    tuft = leaf(40, -10, 46, 20, 196, bend=-0.1) + leaf(40, 10, 46, 20, 164, bend=0.1) + leaf(46, 0, 54, 20, 180, base="#74C648", shade="#3F8A34", light="#B6EE78", bend=0)
    write(b, "head", "-22 -84 236 168", "14 0", clipped(sil, "#5E4130", sh, 10, after=after + tuft), "Brambleback - wedge head, four tusks, spirit-green eyes.")
    ear = leaf(0, 0, 58, 34, 0, base="#6A4A36", shade="#432C20", light="#8D6A4F", ink=INK, w=8, bend=0.0, serrate=False)
    write(b, "ear", "-12 -28 82 56", "0 0", ear, "Brambleback - ragged ear.")
    hoof = clipped("M -20,0 C -20,-18 -6,-22 8,-20 C 24,-20 32,-10 32,0 C 32,10 24,20 8,20 C -6,22 -20,18 -20,0 Z", "#4A3325",
                   el(22, 0, 16, 22, "#241813") + path("M 12,0 L 36,0", "none", "#100A08", 4) + el(-4, -6, 9, 6, "#6E4C36"), 9)
    write(b, "hoof", "-32 -32 76 64", "0 0", hoof, "Brambleback - cloven hoof.")
    t = path("M 0,0 C -24,-6 -40,8 -58,2", "none", INK, 18) + path("M 0,0 C -24,-6 -40,8 -58,2", "none", "#5A3D2C", 9)
    for dg, ln in ((128, 48), (232, 48), (150, 60), (210, 60), (180, 70)):
        t += leaf(-50, 2, ln, 28, dg, base="#5FB13E" if dg != 180 else "#74C648", bend=0.04)
    write(b, "tail", "-132 -62 146 124", "0 0", t, "Brambleback - leafy brush tail.")


# =============================================================================================
# Ancient Treant
# =============================================================================================
def ancient_treant():
    t = "ancient_treant"
    rnd = random.Random(11)
    # Torso seen from above: broad bark shoulders, plates, moss, cracked heartwood glow.
    sil = ("M 78,0 C 80,-26 74,-44 60,-58 C 56,-78 40,-96 20,-112 C 2,-124 -24,-126 -42,-112 C -60,-100 -66,-84 -72,-66 "
           "C -88,-48 -94,-24 -92,0 C -94,24 -88,48 -72,66 C -66,84 -60,100 -42,112 C -24,126 2,124 20,112 "
           "C 40,96 56,78 60,58 C 74,44 80,26 78,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(-20, 112 * s, 70, 30, BARK_D) + el(-70, 60 * s, 30, 50, BARK_D)
        sh += path(f"M 10,{18 * s} C 30,{40 * s} 26,{72 * s} 4,{100 * s} C -20,{104 * s} -36,{92 * s} -38,{70 * s} C -30,{46 * s} -14,{26 * s} 10,{18 * s} Z", BARK_L)
        sh += path(f"M 12,{30 * s} C 24,{46 * s} 20,{68 * s} 2,{90 * s} C -14,{92 * s} -24,{84 * s} -26,{70 * s} C -20,{52 * s} -6,{38 * s} 12,{30 * s} Z", "#94724C")
        # long bark grooves that follow the shoulder
        for k in range(6):
            x = 34 - k * 20
            sh += path(f"M {x},{14 * s} C {x + 10},{44 * s} {x + 2},{80 * s} {x - 14},{112 * s}", "none", BARK_X, 4 + (k % 2) * 2)
        sh += path(blob(-46, 72 * s, 34, 20, 10, 0.5, 40 + s, 30 * s), MOSS) + path(blob(-52, 68 * s, 20, 11, 9, 0.5, 44 + s), MOSS_L)
        sh += path(blob(18, 96 * s, 24, 12, 9, 0.5, 48 + s), MOSS) + path(blob(14, 92 * s, 13, 6, 8, 0.5, 52 + s), MOSS_L)
    sh += el(-6, 0, 46, 34, "#2A1C14") + el(-6, 0, 38, 27, "#182410")
    for s in (-1, 1):  # glowing cracks running from the heartwood
        for d in (f"M -30,{18 * s} L -50,{30 * s} L -60,{50 * s} L -54,{64 * s}", f"M 18,{20 * s} L 34,{34 * s} L 32,{54 * s} L 44,{66 * s}",
                  f"M -8,{28 * s} L -14,{48 * s} L -4,{66 * s} L -10,{88 * s}"):
            sh += path(d, "none", "#1C2A16", 9) + path(d, "none", GLOW, 3.6)
    write(t, "body", "-110 -138 204 276", "0 0", clipped(sil, BARK, sh, 12), "Ancient Treant - bark shoulders with a cracked heartwood hollow.")
    core = el(0, 0, 36, 26, "#3FA02C", 0.9) + el(0, 0, 28, 20, "#5CD63A") + spiral(0, 0, 24, 2.1, 20, 8, "#143010", 0.74) + spiral(0, 0, 24, 2.1, 20, 4.2, GLOW_L, 0.74)
    write(t, "core", "-40 -30 80 60", "0 0", core, "Ancient Treant - heartwood spiral (pulses in game).")

    # Shoulder foliage (left side): fan of great leaves pointing out and back.
    p = ""
    for dg, ln, wd, ox, oy in ((-150, 104, 46, -14, 0), (-58, 88, 40, 10, 0), (-128, 124, 52, -8, -4), (-80, 116, 48, 6, -4), (-104, 132, 54, 0, -8)):
        p += leaf(ox, oy, ln, wd, dg, bend=0.06 if dg < -104 else -0.06, w=8)
    for dg, ln, wd in ((-136, 66, 34), (-76, 66, 34), (-106, 78, 36)):
        p += leaf(0, 12, ln, wd, dg, base="#74C648", shade="#3F8A34", light="#B6EE78", bend=0.02, w=7)
    p += path(blob(0, 14, 30, 18, 10, 0.4, 60), MOSS, LEAF_INK, 6) + path(blob(-4, 10, 17, 9, 8, 0.4, 61), MOSS_L)
    write(t, "pad", "-128 -158 226 204", "0 0", p, "Ancient Treant - shoulder foliage, left.")

    # Upper arm along +X (stretched between shoulder and fist).
    sil = "M -18,0 C -18,-26 -4,-34 20,-32 C 50,-30 84,-28 112,-22 C 122,-18 126,-8 126,0 C 126,8 122,18 112,22 C 84,28 50,30 20,32 C -4,34 -18,26 -18,0 Z"
    sh = el(50, -30, 84, 12, BARK_D) + el(50, 30, 84, 12, BARK_D) + el(52, -4, 64, 9, BARK_L)
    for y in (-18, -8, 6, 17):
        sh += path(f"M -8,{y} C 30,{y - 5} 80,{y + 5} 120,{y * 0.6}", "none", BARK_X, 4)
    for x in (30, 78):
        sh += path(f"M {x},-34 C {x + 10},-12 {x + 10},12 {x},34", "none", LEAF_INK, 11) + path(f"M {x},-34 C {x + 10},-12 {x + 10},12 {x},34", "none", "#5C7A2C", 6)
    write(t, "arm", "-30 -46 168 92", "0 0", clipped(sil, BARK, sh, 11), "Ancient Treant - bark upper arm.")

    # Fist: stone-hard knuckles, moss, glowing cracks. +X = knuckles.
    sil = "M -40,0 C -42,-34 -20,-54 12,-56 C 30,-58 52,-56 62,-44 C 72,-40 74,-28 70,-22 C 78,-16 78,-6 74,0 C 78,6 78,16 70,22 C 74,28 72,40 62,44 C 52,56 30,58 12,56 C -20,54 -42,34 -40,0 Z"
    sh = el(0, -54, 70, 20, BARK_D) + el(0, 54, 70, 20, BARK_D)
    for y, x in ((-44, 40), (-15, 50), (15, 50), (44, 40)):
        sh += path(blob(x, y, 27, 16, 9, 0.25, 70 + y), "#7C6A56", BARK_X, 6) + path(blob(x - 2, y - 4, 16, 7, 8, 0.3, 80 + y), "#A0917A")
    sh += path("M -30,-22 L -8,-30 L 16,-26 M -32,4 L -8,-2 L 18,2 M -28,26 L -6,24 L 14,30", "none", BARK_X, 5)
    sh += path(blob(-18, -24, 22, 14, 9, 0.5, 90), MOSS) + path(blob(-21, -27, 12, 7, 8, 0.4, 91), MOSS_L)
    sh += path("M -14,14 L 2,8 L 10,16 L 22,12", "none", "#1C2A16", 9) + path("M -14,14 L 2,8 L 10,16 L 22,12", "none", GLOW, 3.6)
    write(t, "fist", "-54 -70 146 140", "-18 0", clipped(sil, BARK, sh, 12), "Ancient Treant - giant wood and stone fist.")

    # Head: pale bark skull mask, deep glowing eyes, toothed jaw; crest of leaves.
    sil = sym([(92, 0), ((92, -14), (86, -24), (74, -28)), ((70, -44), (44, -56), (16, -52)), ((-12, -48), (-26, -26), (-26, 0))])
    sh = ""
    for s in (-1, 1):
        sh += el(30, 52 * s, 60, 14, BONE_D)
        sh += path(f"M -20,{20 * s} L 10,{34 * s} L 40,{46 * s} M -14,{34 * s} L 14,{44 * s}", "none", BONE_D, 4)
        sh += path(f"M 24,{22 * s} L 54,{12 * s} L 68,{20 * s} L 62,{34 * s} L 40,{40 * s} L 26,{34 * s} Z", "#241811", INK, 4)
        sh += path(f"M 34,{25 * s} L 54,{17 * s} L 62,{22 * s} L 57,{31 * s} L 42,{34 * s} Z", GLOW)
        sh += path(f"M 46,{24 * s} L 55,{21 * s} L 57,{26 * s} L 50,{29 * s} Z", GLOW_L)
        sh += path(f"M 74,{5 * s} L 82,{8 * s} L 76,{12 * s} Z", "#3A281C")
    sh += path("M -24,0 L -4,-12 L 24,-12 L 50,-6 L 70,0 L 50,6 L 24,12 L -4,12 Z", BONE_L)
    sh += path("M 0,0 L 22,-4 M 4,6 L 24,4", "none", BONE_D, 3.5)
    jaw = path("M 66,-26 C 84,-30 104,-22 108,0 C 104,22 84,30 66,26 C 78,16 80,-16 66,-26 Z", "#4A3325", INK, 8)
    for y in (-18, -7, 5, 16):
        jaw += path(f"M 84,{y - 4} L 100,{y + 1} L 84,{y + 6} Z", BONE_L, INK, 3)
    brow = ""
    for s in (-1, 1):
        brow += path(f"M 14,{20 * s} L 56,{6 * s} L 72,{14 * s} L 58,{16 * s} L 26,{28 * s} Z", BARK, INK, 6) + path(f"M 22,{20 * s} L 54,{9 * s}", "none", BARK_L, 4)
    crest = leaf(6, -16, 62, 28, 200, bend=-0.08) + leaf(6, 16, 62, 28, 160, bend=0.08) + leaf(14, 0, 80, 34, 180, base="#74C648", shade="#3F8A34", light="#B6EE78", bend=0, w=8)
    write(t, "head", "-84 -70 206 140", "-10 0", jaw + clipped(sil, BONE, sh, 10, after=brow + crest), "Ancient Treant - pale bark skull mask, spirit eyes, toothed jaw.")

    # Antler (left): thick branch with tines and leaf tips, sweeping out and forward.
    main = [(0, 0), (-8, -34), (2, -66), (24, -92), (56, -112), (82, -118)]
    tines = [[(-8, -34), (-34, -54), (-44, -78)], [(2, -66), (-18, -96), (-16, -122)], [(24, -92), (22, -124), (40, -146)], [(-2, -50), (30, -62), (46, -54)], [(56, -112), (74, -134), (98, -142)]]

    def branch(pts, w0, w1, col):
        s_ = ""
        for i in range(len(pts) - 1):
            k = i / max(1, len(pts) - 2)
            s_ += path(f"M {pts[i][0]},{pts[i][1]} L {pts[i + 1][0]},{pts[i + 1][1]}", "none", col, w0 + (w1 - w0) * k)
        return s_
    a = branch(main, 32, 18, INK) + "".join(branch(x, 22, 15, INK) for x in tines)
    a += branch(main, 21, 9, BONE_D) + "".join(branch(x, 12, 6, BONE_D) for x in tines)
    a += branch([(x - 2, y + 2) for x, y in main], 11, 4, BONE_L) + "".join(branch([(u - 1, v + 1) for u, v in x], 5, 2.5, BONE_L) for x in tines)
    for x, y, d in ((82, -118, -10), (-44, -78, 240), (40, -146, -60), (98, -142, -30)):
        a += leaf(x, y, 30, 18, d, bend=0.05, w=5, serrate=False)
    write(t, "antler", "-76 -186 216 204", "0 0", a, "Ancient Treant - branching antler, left.")

    # Root leg along +X: a tapering, gnarled tendril with a forked tip.
    r = "M -14,-26 C 20,-30 44,-14 76,-22 C 100,-28 122,-14 150,-20 C 138,-10 128,-6 122,-2 C 134,2 148,10 160,18 C 132,14 112,18 88,12 C 58,22 26,28 -14,26 Z"
    rs = path("M -10,-8 C 30,-12 60,0 100,-8 C 120,-12 134,-10 146,-16", "none", BARK_L, 8) + path("M -10,10 C 30,12 60,4 100,6", "none", BARK_D, 8)
    rs += path("M 8,-2 C 40,2 70,-4 110,0", "none", BARK_X, 4) + path(blob(34, -14, 18, 8, 8, 0.5, 100), MOSS)
    write(t, "root", "-26 -42 200 84", "0 0", clipped(r, BARK, rs, 10), "Ancient Treant - gnarled root leg.")
    # Resin node (weak point): a swollen amber blister with bark lips.
    n = path(blob(0, 0, 30, 28, 10, 0.22, 110), BARK_D, INK, 9) + path(blob(0, 0, 22, 20, 9, 0.12, 111), "#E08A1E", "#7A4210", 4)
    n += el(-2, -3, 14, 12, "#FFC24A") + el(-5, -7, 7, 5, "#FFF0B4") + path("M 8,10 L 14,16", "none", "#FFE08A", 3)
    write(t, "node", "-40 -40 80 80", "0 0", n, "Ancient Treant - resin node (weak point).")
    nb = path(blob(0, 0, 28, 26, 10, 0.25, 112), BARK_D, INK, 8) + path(blob(0, 0, 17, 15, 9, 0.3, 113), "#20150F") + path("M -10,-4 L 2,2 L -2,10 M 6,-8 L 4,0", "none", "#B5701C", 3.5)
    write(t, "node_broken", "-40 -40 80 80", "0 0", nb, "Ancient Treant - broken resin node.")
    _ = rnd


# =============================================================================================
# Shared Verdant pieces: bramble patch, root spike, thrown log, leaf blade, Heartwood shrine, Heartseed
# =============================================================================================
def common():
    v = "verdant"
    s = ""
    loops = [(-30, 8, 40, 26, 20), (26, -10, 42, 24, -30), (0, 24, 46, 20, 5), (-6, -26, 36, 20, -10)]
    for cx, cy, rx, ry, dg in loops:
        pts = []
        for i in range(25):
            a = 2 * math.pi * i / 24
            px, py = rot(math.cos(a) * rx, math.sin(a) * ry, math.radians(dg))
            pts.append(f"{cx + px:.1f},{cy + py:.1f}")
        d = "M " + " L ".join(pts)
        s += path(d, "none", LEAF_INK, 15) + path(d, "none", "#4E6E28", 9) + path(d, "none", "#86A844", 3)
        for i in range(0, 24, 3):
            a = 2 * math.pi * (i + 0.5) / 24
            px, py = rot(math.cos(a) * rx, math.sin(a) * ry, math.radians(dg))
            qx, qy = rot(math.cos(a) * (rx + 18), math.sin(a) * (ry + 18), math.radians(dg))
            ux, uy = rot(-math.sin(a) * 6, math.cos(a) * 6, math.radians(dg))
            s += path(f"M {cx + px + ux:.1f},{cy + py + uy:.1f} L {cx + qx:.1f},{cy + qy:.1f} L {cx + px - ux:.1f},{cy + py - uy:.1f} Z", "#EADFAF", LEAF_INK, 4)
    for x, y, d in ((-58, 20, 160), (56, -24, -20), (10, 52, 80), (-20, -52, 250), (40, 34, 40)):
        s += leaf(x, y, 34, 20, d, w=5, bend=0.05)
    write(v, "bramble", "-110 -100 220 200", "0 0", s, "Verdant - thorny bramble patch.")
    # Root spike: rises from the ground, drawn unrotated (light from the top-left).
    sp = el(0, 40, 54, 20, "#2A1C12", 0.55)
    for x, h, w_, lean in ((-30, 74, 22, -18), (30, 66, 22, 18), (0, 124, 34, 4)):
        tip = (x + lean, 34 - h)
        d = f"M {x - w_},{38} C {x - w_ * 0.7},{38 - h * 0.45:.0f} {tip[0] - 5},{tip[1] + 24} {tip[0]},{tip[1]} C {tip[0] + 7},{tip[1] + 28} {x + w_ * 0.8},{38 - h * 0.4:.0f} {x + w_},{38} C {x + w_ * 0.4},{48} {x - w_ * 0.4},{48} {x - w_},{38} Z"
        sp += path(d, BARK, INK, 9)
        sp += path(f"M {x - w_ * 0.6},{36} C {x - w_ * 0.4},{38 - h * 0.45:.0f} {tip[0] - 3},{tip[1] + 26} {tip[0] - 1},{tip[1] + 10} C {tip[0] + 1},{tip[1] + 34} {x - w_ * 0.05},{38 - h * 0.4:.0f} {x - 2},{38} Z", BARK_L)
        sp += path(f"M {x + w_ * 0.5},{36} C {x + w_ * 0.4},{38 - h * 0.35:.0f} {tip[0] + 4},{tip[1] + 40} {tip[0] + 1},{tip[1] + 18}", "none", BARK_D, 6)
    sp += path(blob(-38, 40, 22, 9, 9, 0.5, 120), MOSS, LEAF_INK, 4) + path(blob(34, 42, 20, 8, 9, 0.5, 121), MOSS_L, LEAF_INK, 4)
    write(v, "root_spike", "-70 -106 140 172", "0 36", sp, "Verdant - root spike bursting out of the ground.")
    lg = clipped("M -92,-26 L 84,-28 C 96,-28 100,-12 100,0 C 100,12 96,28 84,28 L -92,26 C -100,20 -102,-20 -92,-26 Z", "#7A5536",
                 el(0, -26, 120, 12, "#9A7148") + el(0, 26, 120, 12, "#4E3523") + path("M -80,-8 L 60,-10 M -70,6 L 70,5 M -50,16 L 20,17", "none", "#4E3523", 4) +
                 path(blob(-30, -20, 30, 10, 9, 0.5, 130), MOSS), 10,
                 after=el(92, 0, 14, 28, INK) + el(92, 0, 10, 23, "#D9B583") + el(92, 0, 6, 14, "#B98A58") + el(92, 0, 2.6, 6, "#8B6238") +
                 path("M -20,-28 L -34,-52 L -10,-30 Z", "#7A5536", INK, 7))
    write(v, "log", "-112 -64 224 104", "0 0", lg, "Verdant - log thrown by the Treant.")
    write(v, "leaf_blade", "-50 -26 104 52", "0 0", leaf(-42, 0, 88, 38, 0, base="#74C648", shade="#3F8A34", light="#CFF59A", bend=0, w=7), "Verdant - razor leaf.")

    # Heartwood shrine: ring of standing stones round an old stump with a glowing socket (unrotated prop).
    h = el(4, 12, 150, 118, "#10200E", 0.30) + path(blob(0, 4, 138, 108, 18, 0.10, 140), "#4B5A34", LEAF_INK, 6) + path(blob(-4, 0, 118, 90, 16, 0.12, 141), "#5F7040")
    for i in range(9):
        a = 2 * math.pi * i / 9 + 0.25
        x, y = math.cos(a) * 116, math.sin(a) * 88
        hgt = 46 if i % 3 == 0 else 30
        d = f"M {x - 18:.0f},{y + 10:.0f} L {x - 14:.0f},{y - hgt + 8:.0f} L {x - 2:.0f},{y - hgt:.0f} L {x + 13:.0f},{y - hgt + 7:.0f} L {x + 18:.0f},{y + 10:.0f} C {x + 8:.0f},{y + 18:.0f} {x - 8:.0f},{y + 18:.0f} {x - 18:.0f},{y + 10:.0f} Z"
        h += path(d, "#7E7A70", INK, 7) + path(f"M {x - 13:.0f},{y + 6:.0f} L {x - 10:.0f},{y - hgt + 10:.0f} L {x - 1:.0f},{y - hgt + 5:.0f} L {x + 1:.0f},{y + 10:.0f} Z", "#A5A195")
        h += path(blob(x + 2, y - hgt + 8, 12, 5, 7, 0.4, 150 + i), MOSS_L)
        if i % 3 == 0:
            h += spiral(x + 1, y - hgt * 0.35, 8, 1.4, 90, 4, "#22331A") + spiral(x + 1, y - hgt * 0.35, 8, 1.4, 90, 2, GLOW)
    for dg in range(0, 360, 45):
        a = math.radians(dg + 12)
        h += path(f"M {math.cos(a) * 34:.0f},{math.sin(a) * 26:.0f} Q {math.cos(a + 0.3) * 60:.0f},{math.sin(a + 0.3) * 46:.0f} {math.cos(a + 0.1) * 84:.0f},{math.sin(a + 0.1) * 64:.0f}", "none", INK, 20)
    for dg in range(0, 360, 45):
        a = math.radians(dg + 12)
        h += path(f"M {math.cos(a) * 34:.0f},{math.sin(a) * 26:.0f} Q {math.cos(a + 0.3) * 60:.0f},{math.sin(a + 0.3) * 46:.0f} {math.cos(a + 0.1) * 84:.0f},{math.sin(a + 0.1) * 64:.0f}", "none", BARK, 11)
    h += path(blob(0, 0, 50, 40, 14, 0.14, 160), BARK_D, INK, 9) + path(blob(0, -4, 41, 31, 14, 0.12, 161), "#C49A66") + path(blob(0, -4, 32, 23, 12, 0.12, 162), "#A97E4C") + path(blob(0, -4, 23, 16, 12, 0.1, 163), "#4A3020")
    write(v, "shrine", "-170 -140 340 280", "0 0", h, "Verdant - Heartwood shrine (Ancient Treant summoning site).")
    hs = path("M 0,52 C -44,24 -54,-8 -40,-30 C -28,-46 -8,-42 0,-24 C 8,-42 28,-46 40,-30 C 54,-8 44,24 0,52 Z", "#6E4A2E", INK, 10)
    hs += path("M 0,42 C -34,20 -44,-6 -33,-24 C -24,-36 -9,-32 -2,-16 L 0,42 Z", "#8D6440")
    hs += glyph(0, 2, 20, 1.8, 90, 5.5) + leaf(2, -24, 40, 24, -50, base="#74C648", shade="#3F8A34", light="#B6EE78", w=6, bend=0.05) + leaf(-2, -24, 34, 20, -130, w=6, bend=-0.05)
    write(v, "heartseed", "-64 -72 128 136", "0 0", hs, "Heartseed - offered at the shrine to wake the Ancient Treant.")


brambleback()
ancient_treant()
common()
print("ok")
