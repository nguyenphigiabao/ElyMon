"""Phase 4G Frozen Tundra bosses: Rimefang and Frostwing Dragon (assets/svg/bosses/<boss>/<part>.svg).

Design source: the owner's "Biome Boss Lineup" sheet (frost wolf with ice crystals along its back; crystal-winged
ice dragon), turned into the game's top-down view. Same conventions as gen_boss_verdant_svg.py: facing +X,
data-units 4, art radius 30 = 120 units, data-pivot = rotation point, one ink, overhead dome light. Only the
left (-y) side of mirrored parts is authored.

Run:  python tools/gen_boss_tundra_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "bosses")
INK = "#2B1D1A"
ICE_INK = "#1B2C4A"
FUR, FUR_D, FUR_L, FUR_X = "#93A6BE", "#5E7190", "#D3DEEB", "#3E4D68"
SNOW, SNOW_D = "#F2F7FC", "#B9CADF"
ICE, ICE_D, ICE_L, ICE_X = "#8ED8F5", "#4A9FD4", "#E4F8FF", "#2C6FAE"
GLOW, GLOW_L = "#6FE3FF", "#E6FCFF"
SCALE, SCALE_D, SCALE_L, SCALE_X = "#5B95D2", "#36639F", "#A4D4F4", "#23467A"
HORN, HORN_D, HORN_L = "#D9F2FF", "#8FBCDC", "#FFFFFF"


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


def crystal(x, y, length, width, deg, base=ICE, shade=ICE_D, light=ICE_L, ink=ICE_INK, w=6):
    """A faceted ice crystal from its root (x, y) pointing along deg: dark facet, lit facet, glint."""
    a = math.radians(deg)

    def pt(u, v):
        rx, ry = rot(u * length, v * width, a)
        return f"{x + rx:.1f},{y + ry:.1f}"
    full = f"M {pt(0, -0.5)} L {pt(0.62, -0.5)} L {pt(1, 0)} L {pt(0.62, 0.5)} L {pt(0, 0.5)} Z"
    dark = f"M {pt(0, 0.02)} L {pt(1, 0)} L {pt(0.62, 0.5)} L {pt(0, 0.5)} Z"
    lit = f"M {pt(0.06, -0.38)} L {pt(0.58, -0.38)} L {pt(0.86, -0.06)} L {pt(0.08, -0.06)} Z"
    gl = f"M {pt(0.16, -0.30)} L {pt(0.46, -0.30)} L {pt(0.40, -0.18)} L {pt(0.18, -0.18)} Z"
    return path(full, base, ink, w) + path(dark, shade) + path(lit, light, None, 0, ' opacity="0.75"') + path(gl, "#FFFFFF", None, 0, ' opacity="0.85"')


def tufts(cx, cy, r, n, start, end, seed, length=1.0):
    """Fur tufts along an arc (points for a jagged silhouette)."""
    rnd = random.Random(seed)
    out = []
    for i in range(n + 1):
        a = math.radians(start + (end - start) * i / n)
        k = r * (1.0 + (0.16 if i % 2 else -0.02) * length + (rnd.random() - 0.5) * 0.05)
        out.append((cx + math.cos(a) * k, cy + math.sin(a) * k))
    return out


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def glyph(d, w=5.0):
    """Glowing frost rune line."""
    return path(d, "none", "#18324E", w + 6) + path(d, "none", GLOW, w) + path(d, "none", GLOW_L, w * 0.35)


# =============================================================================================
# Rimefang
# =============================================================================================
def rimefang():
    b = "rimefang"
    # Body: long wolf torso, shaggy edge (fur tufts), haunch at the back, deep chest at the front.
    top = []
    for x, y in ((44, -40), (30, -60), (6, -70), (-22, -70), (-50, -66), (-78, -70), (-104, -66), (-126, -54), (-140, -34), (-148, -14)):
        top.append((x, y))
    pts = []
    for i, (x, y) in enumerate(top):
        pts.append((x, y))
        if i < len(top) - 1:
            nx, ny = top[i + 1]
            pts.append(((x + nx) / 2 + 2, (y + ny) / 2 - 10))  # tuft tip
    pts = [(54, 0), (52, -22)] + pts + [(-152, 0)]
    sil = poly(pts + [(x, -y) for x, y in reversed(pts[1:-1])])
    sh = ""
    for s in (-1, 1):
        sh += el(-50, 66 * s, 120, 26, FUR_D)
        sh += el(-46, 76 * s, 110, 14, FUR_X)
        for i, x in enumerate(range(-136, 40, 18)):  # fur strokes down the flanks
            sh += path(f"M {x},{(36 + (i % 3) * 6) * s} q -8,{12 * s} -18,{18 * s}", "none", FUR_D, 4)
        sh += path(f"M -120,{30 * s} C -96,{50 * s} -60,{48 * s} -40,{28 * s}", "none", FUR_X, 4)
        # frost marking on the haunch (glowing rune)
        sh += glyph(f"M -112,{40 * s} L -92,{30 * s} L -78,{44 * s} L -60,{36 * s}", 4.5)
    sh += el(-40, 0, 150, 30, FUR_L)  # lit spine
    sh += el(-40, 0, 120, 14, SNOW)
    sh += el(36, 0, 22, 44, FUR_D, 0.5)
    write(b, "body", "-172 -96 240 192", "0 0", clipped(sil, FUR, sh, 10), "Rimefang - shaggy frost wolf torso with a glowing rune.")

    # Crest: two rows of ice crystals along the spine, rear first so each overlaps the one behind.
    c = ""
    rows = [(-130, 34, 16), (-110, 44, 20), (-88, 56, 24), (-64, 66, 26), (-40, 74, 28), (-16, 70, 27), (8, 58, 24), (26, 44, 20)]
    for x, ln, wd in rows:
        for s in (-1, 1):
            c += crystal(x, 10 * s, ln * 0.8, wd * 0.8, 180 - 52 * s)
        c += crystal(x + 6, 0, ln, wd, 180 - 8, base="#A8E6FA")
    write(b, "crest", "-212 -86 262 172", "0 0", c, "Rimefang - ice crystals jutting from the back.")

    # Neck ruff: white collar of fur over the shoulders (drawn above the body, under the head).
    pts = tufts(0, 0, 60, 30, 0, 360, 7, 1.4)[:-1]
    ruff = path(poly(pts), SNOW_D, INK, 9)
    pts2 = tufts(-4, 0, 48, 26, 10, 370, 8, 1.2)[:-1]
    ruff += path(poly(pts2), SNOW)
    ruff += el(-10, 0, 26, 30, "#FFFFFF", 0.7)
    for a in range(20, 360, 40):
        r = math.radians(a)
        ruff += path(f"M {math.cos(r) * 22:.0f},{math.sin(r) * 22:.0f} L {math.cos(r) * 40:.0f},{math.sin(r) * 40:.0f}", "none", SNOW_D, 4)
    write(b, "mane", "-82 -80 120 160", "0 0", ruff, "Rimefang - snow-white neck ruff.")

    # Head: long snout, cheek fur, ice-blue eyes, brow crystals. Pivot at the neck.
    sil = ("M 126,0 C 126,-10 120,-16 108,-18 C 92,-20 80,-24 66,-34 C 54,-44 44,-54 26,-56 L 18,-66 L 8,-52 "
           "C -6,-50 -18,-40 -22,-24 L -30,-16 L -24,-6 L -30,0 L -24,6 L -30,16 L -22,24 C -18,40 -6,50 8,52 L 18,66 "
           "L 26,56 C 44,54 54,44 66,34 C 80,24 92,20 108,18 C 120,16 126,10 126,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(28, 46 * s, 54, 14, FUR_D)
        sh += path(f"M 60,{30 * s} C 80,{20 * s} 98,{17 * s} 116,{12 * s}", "none", FUR_D, 5)
    sh += el(30, 0, 60, 20, FUR_L) + el(80, 0, 44, 9, SNOW)
    sh += path("M 4,0 L 40,0", "none", FUR_D, 4)
    after = ""
    for s in (-1, 1):
        e = f"M 46,{22 * s} L 70,{16 * s} L 78,{22 * s} L 64,{30 * s} Z"
        after += path(e, "#0C1C30", INK, 5) + path(f"M 50,{22.5 * s} L 69,{18 * s} L 74,{22.5 * s} L 63,{27 * s} Z", GLOW)
        after += path(f"M 58,{21.5 * s} L 67,{19.5 * s} L 68,{22.5 * s} Z", GLOW_L)
        after += path(f"M 40,{14 * s} L 72,{10 * s} L 80,{16 * s} L 48,{20 * s} Z", FUR_X, INK, 4)  # brow
        after += crystal(30, 30 * s, 34, 14, -150 * s if s < 0 else 150, w=4)
        after += crystal(14, 22 * s, 26, 11, -164 * s if s < 0 else 164, w=4)
    after += el(124, 0, 10, 13, INK) + el(122, 0, 6, 9, "#3A4A62") + el(120, -3, 3, 3, "#8CA0B8")
    for s in (-1, 1):  # fangs at the lip corners
        after += path(f"M 98,{18 * s} L 104,{28 * s} L 108,{17 * s} Z", SNOW, INK, 3)
    write(b, "head", "-46 -80 186 160", "8 0", clipped(sil, FUR, sh, 10, after=after), "Rimefang - wolf head, frost eyes, brow crystals.")

    ear = path("M 0,-14 L 46,-2 L 0,14 C -6,6 -6,-6 0,-14 Z", FUR_D, INK, 8) + path("M 6,-7 L 32,-1 L 6,7 Z", "#E7C8C8")
    write(b, "ear", "-12 -24 66 48", "0 0", ear, "Rimefang - pointed ear.")
    paw = clipped("M -22,0 C -22,-18 -6,-22 10,-20 C 24,-18 30,-10 30,0 C 30,10 24,18 10,20 C -6,22 -22,18 -22,0 Z", FUR,
                  el(-4, 0, 18, 18, FUR_L) + el(-6, -4, 10, 8, SNOW), 8,
                  after="".join(path(f"M 24,{y - 4} L 36,{y * 1.1:.1f} L 24,{y + 4} Z", SNOW, INK, 3) for y in (-12, -4, 4, 12)))
    write(b, "hoof", "-34 -30 80 60", "0 0", paw, "Rimefang - clawed paw.")
    # Tail: bushy, pale underside, crystal tip.
    tail = path("M 0,0 C -30,-24 -76,-26 -112,-12 C -128,-4 -132,4 -116,12 C -82,26 -34,24 0,0 Z", FUR, INK, 9)
    tail += path("M -6,-2 C -34,-16 -74,-16 -104,-6 C -84,4 -40,6 -6,-2 Z", FUR_L) + path("M -30,-6 C -56,-10 -80,-8 -96,-4", "none", SNOW, 6)
    tail += crystal(-108, 0, 52, 26, 180, base="#A8E6FA", w=6) + crystal(-100, -10, 34, 16, 200, w=5) + crystal(-100, 10, 34, 16, 160, w=5)
    write(b, "tail", "-170 -40 180 80", "0 0", tail, "Rimefang - bushy tail with an ice crystal tip.")


# =============================================================================================
# Frostwing Dragon
# =============================================================================================
def frostwing():
    t = "frostwing_dragon"
    # Torso seen from above: pear shape, scaled back, dorsal crystal ridge.
    sil = ("M 92,0 C 92,-30 76,-56 50,-70 C 24,-84 -14,-86 -46,-74 C -80,-62 -104,-38 -112,0 "
           "C -104,38 -80,62 -46,74 C -14,86 24,84 50,70 C 76,56 92,30 92,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(-10, 72 * s, 110, 26, SCALE_D) + el(-10, 82 * s, 96, 12, SCALE_X)
        for row in range(4):  # rows of scales on the flank
            for k in range(7):
                x = 60 - k * 24 - (row % 2) * 12
                y = (22 + row * 13) * s
                sh += path(f"M {x - 9},{y} Q {x},{y + 9 * s} {x + 9},{y}", "none", SCALE_X if row > 1 else SCALE_D, 3.5)
    sh += el(-10, 0, 100, 34, SCALE_L) + el(-12, 0, 80, 18, "#C8E9FB")
    for s in (-1, 1):
        sh += glyph(f"M 40,{24 * s} L 10,{34 * s} L -20,{30 * s} L -50,{40 * s}", 4)
    write(t, "body", "-126 -100 232 200", "0 0", clipped(sil, SCALE, sh, 11, ink=ICE_INK), "Frostwing Dragon - scaled torso with frost runes.")

    # Dorsal crystals (drawn over the body) and the crystal heart between the wings.
    c = ""
    for x, ln, wd in ((-96, 34, 18), (-74, 46, 22), (-50, 58, 26), (-24, 66, 28), (4, 60, 26), (30, 46, 22)):
        for s in (-1, 1):
            c += crystal(x, 9 * s, ln * 0.75, wd * 0.8, 180 - 46 * s)
        c += crystal(x + 5, 0, ln, wd, 180, base="#A8E6FA")
    write(t, "crest", "-178 -66 228 132", "0 0", c, "Frostwing Dragon - dorsal ice crystals.")
    core = path("M 30,0 L 10,-24 L -18,-20 L -30,0 L -18,20 L 10,24 Z", "#7FE6FF", ICE_INK, 7)
    core += path("M 30,0 L 10,-24 L 0,0 Z", "#D8FBFF") + path("M 0,0 L 10,24 L -18,20 Z", "#3AA8E0") + path("M -30,0 L -18,-20 L 0,0 Z", "#B4F2FF")
    core += path("M 0,0 L -18,20 L -30,0 Z", "#5BC6F0") + el(4, -4, 6, 5, "#FFFFFF")
    write(t, "core", "-40 -32 80 64", "0 0", core, "Frostwing Dragon - crystal heart (weak point when grounded).")

    # Neck segment along +X (stretched between torso and head).
    sil = "M -10,0 C -10,-34 10,-38 40,-30 C 70,-24 100,-22 120,-18 C 130,-14 132,-6 132,0 C 132,6 130,14 120,18 C 100,22 70,24 40,30 C 10,38 -10,34 -10,0 Z"
    sh = el(60, -28, 80, 10, SCALE_D) + el(60, 28, 80, 10, SCALE_D) + el(60, 0, 70, 10, SCALE_L)
    for x in range(10, 130, 22):
        sh += path(f"M {x},-22 Q {x + 9},0 {x},22", "none", SCALE_X, 3)
    after = crystal(20, 0, 30, 16, 180, w=4) + crystal(60, 0, 26, 14, 180, w=4) + crystal(98, 0, 20, 12, 180, w=4)
    write(t, "neck", "-24 -48 170 96", "0 0", clipped(sil, SCALE, sh, 10, ink=ICE_INK, after=after), "Frostwing Dragon - neck segment.")

    # Head: horned wedge, crystal horns sweeping back, glowing eyes, frosty breath vents.
    sil = ("M 132,0 C 132,-12 124,-18 112,-20 C 96,-22 84,-28 70,-38 C 56,-48 36,-50 18,-46 C 0,-42 -14,-30 -18,-14 "
           "C -22,-6 -22,6 -18,14 C -14,30 0,42 18,46 C 36,50 56,48 70,38 C 84,28 96,22 112,20 C 124,18 132,12 132,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(36, 40 * s, 60, 12, SCALE_D)
        sh += path(f"M 70,{26 * s} C 90,{18 * s} 108,{16 * s} 126,{9 * s}", "none", SCALE_X, 4)
    sh += el(40, 0, 66, 18, SCALE_L) + el(90, 0, 40, 8, "#C8E9FB")
    after = ""
    for s in (-1, 1):  # horns, cheek spikes, eyes, brow
        after += crystal(6, 30 * s, 92, 26, 180 + 22 * -s, base=HORN, shade=HORN_D, light=HORN_L, w=6)
        after += crystal(0, 16 * s, 62, 18, 180 + 8 * -s, base=HORN, shade=HORN_D, light=HORN_L, w=5)
        after += crystal(42, 40 * s, 30, 12, 140 * -s if s > 0 else -140 * 1, w=4) if False else crystal(44, 40 * s, 30, 12, 180 - 50 * s, w=4)
        e = f"M 50,{20 * s} L 74,{14 * s} L 82,{20 * s} L 66,{28 * s} Z"
        after += path(e, "#0C1C30", ICE_INK, 5) + path(f"M 54,{20.5 * s} L 73,{16 * s} L 78,{20.5 * s} L 65,{25 * s} Z", GLOW)
        after += path(f"M 62,{19.5 * s} L 71,{17.5 * s} L 72,{20.5 * s} Z", GLOW_L)
        after += path(f"M 44,{12 * s} L 78,{8 * s} L 86,{14 * s} L 52,{18 * s} Z", SCALE_X, ICE_INK, 4)
        after += el(124, 7 * s, 4, 3, "#10243E")
    write(t, "head", "-110 -92 252 184", "-6 0", clipped(sil, SCALE, sh, 10, ink=ICE_INK, after=after), "Frostwing Dragon - horned head, frost eyes.")

    # Wing (left): bone arm from the shoulder, crystal fingers, translucent membrane. Spans -Y, leading edge forward.
    arm = [(0, 0), (34, -70), (40, -150), (20, -230)]
    fingers = [(40, -150), (-10, -250), (-70, -232), (-120, -190), (-140, -120)]
    mem = f"M 0,0 L 34,-70 L 40,-150 L 20,-230 L -10,-250 Q -36,-226 -70,-232 Q -88,-200 -120,-190 Q -122,-150 -140,-120 Q -100,-80 -86,-30 Q -40,-24 0,0 Z"
    w = path(mem, "#A8DDF7", ICE_INK, 8, ' opacity="0.92"')
    w += path(f"M 0,0 L 34,-70 L 40,-150 L 20,-230 L -10,-250 Q -36,-226 -70,-232 Q -50,-150 0,0 Z", "#C9ECFC", None, 0, ' opacity="0.7"')
    w += path(f"M 0,0 Q -50,-150 -70,-232 Q -88,-200 -120,-190 Q -80,-110 0,0 Z", "#8CCBEF", None, 0, ' opacity="0.8"')
    for fx, fy in fingers[1:]:
        w += path(f"M 40,-150 L {fx},{fy}", "none", ICE_INK, 11) + path(f"M 40,-150 L {fx},{fy}", "none", SCALE, 6) + path(f"M 38,-152 L {fx + 2},{fy}", "none", SCALE_L, 2)
    w += path(f"M 0,0 L 34,-70 L 40,-150 L 20,-230", "none", ICE_INK, 18) + path(f"M 0,0 L 34,-70 L 40,-150 L 20,-230", "none", SCALE, 11) + path(f"M 2,-2 L 32,-70 L 37,-150", "none", SCALE_L, 4)
    for fx, fy in fingers[1:]:  # crystal claw at every finger tip
        ang = math.degrees(math.atan2(fy + 150, fx - 40))
        w += crystal(fx, fy, 34, 16, ang, w=5)
    for (x, y), ln, dg in (((34, -70), 30, -20), ((40, -150), 40, -40), ((30, -200), 34, -70)):  # leading-edge shards
        w += crystal(x, y, ln, 15, dg, w=5)
    w += crystal(20, -230, 50, 20, -100, base="#BDEFFF", w=6)
    write(t, "wing", "-160 -300 236 316", "0 0", w, "Frostwing Dragon - crystal wing, left (mirrored for the right).")

    # Tail segment and blade tip.
    sil = "M 0,-30 C -30,-30 -70,-24 -100,-18 C -116,-14 -120,-6 -120,0 C -120,6 -116,14 -100,18 C -70,24 -30,30 0,30 C 8,20 8,-20 0,-30 Z"
    sh = el(-60, -24, 70, 8, SCALE_D) + el(-60, 24, 70, 8, SCALE_D) + el(-60, 0, 56, 9, SCALE_L)
    after = crystal(-30, 0, 30, 16, 180, w=4) + crystal(-70, 0, 26, 14, 180, w=4)
    write(t, "tail", "-136 -44 150 88", "0 0", clipped(sil, SCALE, sh, 10, ink=ICE_INK, after=after), "Frostwing Dragon - tail segment.")
    tip = crystal(-6, 0, 96, 50, 180, base="#A8E6FA", w=7) + crystal(-14, -14, 60, 26, 205, w=5) + crystal(-14, 14, 60, 26, 155, w=5)
    write(t, "tail_tip", "-112 -58 124 116", "0 0", tip, "Frostwing Dragon - crystal tail blade.")
    leg = clipped("M -24,0 C -24,-22 -6,-28 12,-26 C 30,-24 40,-12 40,0 C 40,12 30,24 12,26 C -6,28 -24,22 -24,0 Z", SCALE,
                  el(-2, 0, 20, 20, SCALE_L) + el(-4, -6, 10, 8, "#C8E9FB"), 8, ink=ICE_INK,
                  after="".join(crystal(32, y, 26, 9, y * 1.6, base=HORN, shade=HORN_D, light=HORN_L, w=4) for y in (-14, 0, 14)))
    write(t, "leg", "-36 -36 104 72", "0 0", leg, "Frostwing Dragon - clawed foot.")


# =============================================================================================
# Shared Tundra pieces: ice spike, frost patch, snowball, icicle, Frost Altar, Rime Crystal
# =============================================================================================
def common():
    v = "tundra"
    # Ice spike rising from the ground (drawn unrotated, light from the top-left).
    sp = el(0, 40, 54, 18, "#1E2E4A", 0.45)
    for x, h, w_, lean in ((-30, 72, 22, -16), (30, 64, 22, 16), (0, 132, 34, 4)):
        tip = (x + lean, 34 - h)
        d = f"M {x - w_},38 L {tip[0] - 4:.0f},{tip[1] + 10:.0f} L {tip[0]:.0f},{tip[1]:.0f} L {tip[0] + 5:.0f},{tip[1] + 12:.0f} L {x + w_},38 Z"
        sp += path(d, ICE, ICE_INK, 8)
        sp += path(f"M {x - w_ + 4},37 L {tip[0] - 3:.0f},{tip[1] + 12:.0f} L {tip[0]:.0f},{tip[1] + 2:.0f} L {x - 2},37 Z", ICE_L)
        sp += path(f"M {x + 2},37 L {tip[0] + 1:.0f},{tip[1] + 8:.0f} L {x + w_ - 3},37 Z", ICE_D)
        sp += path(f"M {x - w_ * 0.5:.0f},20 L {tip[0] - 2:.0f},{tip[1] + 30:.0f}", "none", "#FFFFFF", 3, ' opacity="0.8"')
    sp += path(blob(-38, 40, 22, 9, 9, 0.5, 120), SNOW, ICE_INK, 4) + path(blob(34, 42, 20, 8, 9, 0.5, 121), SNOW, ICE_INK, 4)
    write(v, "ice_spike", "-70 -110 140 176", "0 36", sp, "Tundra - ice spike bursting out of the ground.")

    # Frost patch: a slick of ice with cracks and rime (flat decal).
    fp = path(blob(0, 0, 100, 92, 16, 0.18, 130), "#BFE6F7", ICE_D, 5, ' opacity="0.9"') + path(blob(-10, -8, 76, 66, 14, 0.2, 131), "#DDF4FD", None, 0, ' opacity="0.9"')
    fp += path("M -60,-10 L -20,4 L 10,-14 L 50,6 M -20,4 L -6,40 M 10,-14 L 20,-50", "none", ICE_D, 3.5)
    for x, y in ((-50, -40), (40, -30), (-30, 44), (52, 40), (0, 0)):
        fp += crystal(x, y + 8, 22, 12, -90, w=3)
    write(v, "frost_patch", "-110 -104 220 208", "0 0", fp, "Tundra - frozen slick (slows).")

    sb = path(blob(0, 0, 44, 42, 12, 0.14, 140), SNOW, ICE_INK, 8) + path(blob(-8, -8, 28, 24, 10, 0.2, 141), "#FFFFFF") + el(14, 14, 18, 12, SNOW_D, 0.8)
    sb += crystal(10, -20, 26, 14, -60, w=4) + crystal(-20, 14, 22, 12, 150, w=4)
    write(v, "snowball", "-56 -56 112 112", "0 0", sb, "Tundra - packed snowball with ice shards.")
    ic = crystal(-60, 0, 120, 34, 0, base="#A8E6FA", w=7) + crystal(-50, -10, 70, 18, -10, w=5)
    write(v, "icicle", "-70 -30 136 60", "0 0", ic, "Tundra - falling icicle (points +X = down when drawn).")

    # Frost Altar: frozen dais ringed by crystal spires, a socket waiting for the Rime Crystal.
    h = el(4, 12, 150, 118, "#0E1C30", 0.28) + path(blob(0, 4, 138, 108, 18, 0.10, 150), "#9FC3DD", ICE_INK, 6) + path(blob(-4, 0, 118, 90, 16, 0.12, 151), "#C9E3F2")
    for r, rr in ((96, 72), (64, 48)):
        h += path(blob(0, 0, r, rr, 16, 0.06, 152 + r), "none", ICE_D, 4)
    for i in range(8):
        a = 2 * math.pi * i / 8 + 0.2
        x, y = math.cos(a) * 118, math.sin(a) * 90
        hgt = 70 if i % 2 == 0 else 46
        h += crystal(x, y + 12, hgt, 30 if i % 2 == 0 else 24, -90 + (x / 118) * 12, base=ICE if i % 2 else "#B5EBFC", w=6)
    for dg in range(0, 360, 60):  # claw scratches of the dragon on the dais
        a = math.radians(dg + 20)
        for k in (-8, 0, 8):
            px, py = rot(k, 0, a)
            h += path(f"M {math.cos(a) * 40 + px:.0f},{math.sin(a) * 30 + py:.0f} L {math.cos(a) * 76 + px:.0f},{math.sin(a) * 58 + py:.0f}", "none", "#7EA6C8", 4)
    h += path(blob(0, 0, 44, 34, 14, 0.1, 160), "#6E9CC4", ICE_INK, 8) + path(blob(0, -4, 34, 25, 12, 0.1, 161), "#2C4E78") + path(blob(0, -4, 22, 15, 10, 0.1, 162), "#16304E")
    h += glyph("M -26,0 L 0,-14 L 26,0 L 0,14 Z", 3.5)
    write(v, "shrine", "-170 -150 340 290", "0 0", h, "Tundra - Frost Altar (Frostwing Dragon summoning site).")

    rc = crystal(-30, 6, 74, 40, -62, base="#A8E6FA", w=8) + crystal(-34, 12, 48, 24, -118, w=6) + crystal(-20, 16, 44, 22, -20, w=6)
    rc += glyph("M -24,-6 L -14,-22 L -2,-30", 3)
    write(v, "rime_crystal", "-64 -72 128 136", "0 0", rc, "Rime Crystal - offered at the Frost Altar to call the Frostwing Dragon.")


rimefang()
frostwing()
common()
print("ok")
