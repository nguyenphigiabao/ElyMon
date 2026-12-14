"""Celestial Crystal System (2026-12-13): art of the six biome crystals (three tiers each), the six Celestials
(a slender build for Small crystals, a massive build for Large / Ancient ones), their crystal shards and the three
new drops (Celestial Shard, Elemental Core, Crystal Essence).

Owner's reference: a concept sheet (six crystals, six crystal humanoids) and an in-game shot of a small ice crystal
cluster in the Tundra ("khá oke" for the Small tier). Adapted to ELYMON's top-down view and vector cel shading:
every solid is a faceted gem block (three tones split from its centre by the light from the top-left, a thin light
ridge) with one ink outline (#2B1D1A); energy (cores, lava seams, water streams) is flat glow without ink.

Files (all upright, data-units 4):
  assets/svg/celestial/crystals/<biome>_<small|large|ancient>.svg   pivot = base centre on the ground (1 world = 4 units)
  assets/svg/celestial/<biome>_<s|h>/<body|head|arm|leg|crown|core>.svg
        Celestial parts, 120 units = the art radius (same scale as the boss parts); pivots: body centre, neck, shoulder,
        hip, crown root, core centre.
  assets/svg/celestial/shards/<biome>.svg    a single shard (VFX, strikes)
  assets/svg/items/<celestial_shard|elemental_core|crystal_essence>.svg

Run:  python tools/gen_celestial_svg.py </dev/null
"""
import math
import os
import random
import zlib

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg")
INK = "#2B1D1A"

# dark, mid, light, highlight, glow, deep (shadow side), accent (decor)
PAL = {
    "verdant": dict(d="#1F6A2A", m="#3DAA3A", l="#86DE52", h="#E2FFB0", g="#B8FF6A", dd="#124020",
                    rock="#4E463C", rock_d="#352F29", rock_l="#6E6456", acc="#3E8A2A", acc_d="#25561C", acc_l="#6CB842"),
    "glacial": dict(d="#2E62A8", m="#5CA8EA", l="#A6DCFF", h="#F2FCFF", g="#BFEFFF", dd="#1C3E70",
                    rock="#5A6878", rock_d="#3E4A58", rock_l="#7E8C9C", acc="#E8F2FA", acc_d="#B6CCE0", acc_l="#FFFFFF"),
    "shadow": dict(d="#3C1A66", m="#6E34B6", l="#A868EE", h="#EAD2FF", g="#C890FF", dd="#22103E",
                   rock="#2E2838", rock_d="#1E1A26", rock_l="#463C54", acc="#241C30", acc_d="#16111E", acc_l="#3C3248"),
    "solar": dict(d="#A65A10", m="#E8A02A", l="#FFD35E", h="#FFF6CC", g="#FFE48A", dd="#6E3A0A",
                  rock="#9C7A4E", rock_d="#74583A", rock_l="#BE9C6A", acc="#F6E2B0", acc_d="#C8AA70", acc_l="#FFF4D8"),
    "tidal": dict(d="#13508E", m="#2E8ADA", l="#70CCFF", h="#E0F7FF", g="#9AE6FF", dd="#0A3060",
                  rock="#4E5E6A", rock_d="#36424C", rock_l="#6C7E8A", acc="#2AA6D8", acc_d="#16709C", acc_l="#8EE2FF"),
    "magma": dict(d="#7A1A0C", m="#D2421C", l="#FF8A34", h="#FFE0A0", g="#FFB050", dd="#4A0E08",
                  rock="#3A3030", rock_d="#241E1E", rock_l="#584A48", acc="#2E2626", acc_d="#1C1616", acc_l="#4A3C3A"),
}
LAVA = "#FF7A1E"
LAVA_C = "#FFD27A"
LIGHT = (-0.55, -0.83)


def f(v):
    return f"{v:.1f}"


def path_d(pts, close=True):
    s = "M" + " L".join(f"{f(x)},{f(y)}" for x, y in pts)
    return s + (" Z" if close else "")


def poly(pts, fill, stroke=None, sw=0.0, op=None):
    a = f' fill="{fill}"'
    if stroke:
        a += f' stroke="{stroke}" stroke-width="{f(sw)}" stroke-linejoin="round" stroke-linecap="round"'
    if op is not None:
        a += f' fill-opacity="{op:.2f}"'
    return f'<path d="{path_d(pts)}"{a}/>'


def outline(pts, sw=5.0):
    return f'<path d="{path_d(pts)}" fill="none" stroke="{INK}" stroke-width="{f(sw)}" stroke-linejoin="round"/>'


def line(a, b, color, w, op=1.0):
    return (f'<path d="M{f(a[0])},{f(a[1])} L{f(b[0])},{f(b[1])}" fill="none" stroke="{color}" stroke-width="{f(w)}" '
            f'stroke-linecap="round" stroke-opacity="{op:.2f}"/>')


def circle(c, r, fill, op=None, stroke=None, sw=0.0):
    a = f' fill="{fill}"'
    if op is not None:
        a += f' fill-opacity="{op:.2f}"'
    if stroke:
        a += f' stroke="{stroke}" stroke-width="{f(sw)}"'
    return f'<circle cx="{f(c[0])}" cy="{f(c[1])}" r="{f(r)}"{a}/>'


def ellipse(c, rx, ry, fill, op=None):
    a = f' fill="{fill}"' + (f' fill-opacity="{op:.2f}"' if op is not None else "")
    return f'<ellipse cx="{f(c[0])}" cy="{f(c[1])}" rx="{f(rx)}" ry="{f(ry)}"{a}/>'


def rot(p, deg, about=(0.0, 0.0)):
    a = math.radians(deg)
    x, y = p[0] - about[0], p[1] - about[1]
    return (about[0] + x * math.cos(a) - y * math.sin(a), about[1] + x * math.sin(a) + y * math.cos(a))


def tr(pts, dx=0.0, dy=0.0, deg=0.0, sx=1.0, sy=1.0, about=(0.0, 0.0)):
    out = []
    for x, y in pts:
        p = rot((x * sx, y * sy), deg, about)
        out.append((p[0] + dx, p[1] + dy))
    return out


def centroid(pts):
    return (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts))


def block(pts, pal, sw=4.5, ridge=True, tones=None, light=LIGHT, ink=True):
    """A faceted gem block: triangles from the centre, each shaded by its edge's facing to the light."""
    d, m, l, h = tones if tones else (pal["d"], pal["m"], pal["l"], pal["h"])
    c = centroid(pts)
    # lift the apex towards the light a little so the facets read as a raised gem
    c = (c[0] + light[0] * 4.0, c[1] + light[1] * 4.0)
    out = [poly(pts, m)]
    n = len(pts)
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        ex, ey = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(ex, ey) or 1.0
        nx, ny = ey / ln, -ex / ln  # outward normal for clockwise screen polygons
        mx, my = (a[0] + b[0]) * 0.5 - c[0], (a[1] + b[1]) * 0.5 - c[1]
        if nx * mx + ny * my < 0:
            nx, ny = -nx, -ny
        dot = nx * light[0] + ny * light[1]
        tone = l if dot > 0.45 else m if dot > -0.1 else d
        out.append(poly([c, a, b], tone))
    if ridge:
        # thin light ridges from the apex to the two vertices nearest the light
        best = sorted(pts, key=lambda p: p[0] * light[0] + p[1] * light[1], reverse=True)[:2]
        for p in best:
            out.append(line(c, p, h, 2.2, 0.85))
    if ink:
        out.append(outline(pts, sw))
    return "".join(out)


def shard_pts(x, base_y, height, width, tilt=0.0, tip=0.0, shoulder=0.74):
    w = width * 0.5
    pts = [(-w, 0.0), (-w * 1.04, -height * shoulder * 0.96), (tip, -height), (w * 0.98, -height * shoulder), (w, 0.0),
           (0.0, height * 0.05)]
    return tr(pts, x, base_y, tilt, about=(0.0, 0.0))


def shard(x, base_y, height, width, pal, tilt=0.0, sw=4.0, tip=0.0, light=LIGHT):
    pts = shard_pts(x, base_y, height, width, tilt, tip)
    # a column: left face dark, right face light, centre ridge, highlight band near the lit edge
    base, top = (pts[5][0], pts[5][1]), pts[2]
    left = [pts[0], pts[1], pts[2], base]
    right = [base, pts[2], pts[3], pts[4]]
    left_lit = (light[0] < 0)
    out = [poly(left, pal["l"] if left_lit else pal["d"]), poly(right, pal["m"] if left_lit else pal["l"])]
    # inner face band
    mid = [(base[0] * 0.7 + pts[0][0] * 0.3, base[1] * 0.7 + pts[0][1] * 0.3),
           (top[0] * 0.8 + pts[1][0] * 0.2, top[1] * 0.85 + pts[1][1] * 0.15), top, base]
    out.append(poly(mid, pal["h"], op=0.45))
    out.append(line(base, top, pal["h"], 2.0, 0.7))
    # facet split near the tip
    out.append(poly([pts[1], pts[2], ((pts[1][0] + pts[2][0]) * 0.5 + 2, (pts[1][1] + pts[2][1]) * 0.5 + 6)], pal["h"], op=0.55))
    out.append(poly([pts[3], pts[2], ((pts[3][0] + pts[2][0]) * 0.5 - 2, (pts[3][1] + pts[2][1]) * 0.5 + 6)], pal["d"], op=0.5))
    out.append(outline(pts, sw))
    return "".join(out)


def rock(cx, cy, rx, ry, pal, seed, sw=4.0, n=9):
    rnd = random.Random(seed)
    pts = []
    for i in range(n):
        a = math.tau * i / n + rnd.uniform(-0.15, 0.15)
        r = rnd.uniform(0.82, 1.08)
        pts.append((cx + math.cos(a) * rx * r, cy + math.sin(a) * ry * r * (0.8 if math.sin(a) > 0 else 1.0)))
    return block(pts, pal, sw, ridge=False, tones=(pal["rock_d"], pal["rock"], pal["rock_l"], pal["rock_l"]))


def glow_spot(c, r, color, layers=4, op=0.22):
    return "".join(circle(c, r * (1.0 - i / layers), color, op) for i in range(layers))


def leaf(cx, cy, length, width, deg, pal, sw=3.0):
    pts = [(0, 0), (length * 0.35, -width), (length, 0), (length * 0.35, width * 0.7)]
    pts = tr(pts, cx, cy, deg)
    vein = tr([(0, 0), (length * 0.9, 0)], cx, cy, deg)
    return poly(pts, pal["acc"]) + poly(pts[:3] + [(pts[0][0], pts[0][1])], pal["acc_l"], op=0.6) + \
        line(vein[0], vein[1], pal["acc_d"], 1.6) + outline(pts, sw)


def svg(body, view, pivot=(0.0, 0.0), units=4):
    x0, y0, x1, y1 = view
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{f(x0)} {f(y0)} {f(x1 - x0)} {f(y1 - y0)}" '
            f'data-units="{units}" data-pivot="{f(pivot[0])} {f(pivot[1])}">\n{body}\n</svg>\n')


def write(rel, text):
    p = os.path.join(ROOT, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)


# =====================================================================================================
# Ground crystals (1 world unit = 4 SVG units when drawn at radius 30)
# =====================================================================================================
def patch(color, w, op=1.0, y=6, k=1.0):
    """An irregular ground patch (three overlapping blobs) instead of a flat disc."""
    return (ellipse((0, y), w * 0.46 * k, w * 0.12 * k, color, op) + ellipse((-w * 0.22 * k, y + 4), w * 0.27 * k, w * 0.09 * k, color, op) +
            ellipse((w * 0.25 * k, y - 2), w * 0.25 * k, w * 0.085 * k, color, op))


def ellipse_patch(center, rx, ry, color, op=1.0):
    return patch(color, rx / 0.46 if rx else 0, op, center[1], 0.85)


def ground_decor(biome, pal, w, rnd, tier):
    """What the crystal grows out of: leaves and moss, snow drift, obsidian, sand, water, cracked basalt."""
    out = []
    ellipse = ellipse_patch  # noqa: F841 (local name: every main ground shape below becomes an irregular patch)
    if biome == "glacial":
        out.append(ellipse((0, 6), w * 0.62, w * 0.15, "#EEF6FC"))
        out.append(ellipse((-w * 0.1, 2), w * 0.42, w * 0.09, "#FFFFFF", 0.9))
    elif biome == "solar":
        out.append(ellipse((0, 6), w * 0.6, w * 0.14, "#E8C784"))
        out.append(ellipse((w * 0.08, 3), w * 0.4, w * 0.08, "#F6DCA2", 0.9))
    elif biome == "tidal":
        out.append(ellipse((0, 7), w * 0.66, w * 0.16, "#2A8CC8", 0.55))
        out.append(ellipse((0, 7), w * 0.5, w * 0.1, "#8EE2FF", 0.35))
    elif biome == "magma":
        out.append(ellipse((0, 6), w * 0.58, w * 0.14, "#2A2222"))
        for i in range(5 + tier * 3):
            a = rnd.uniform(0, math.pi)
            r = rnd.uniform(0.2, 0.55) * w
            p0 = (math.cos(a) * r * 0.3, 4)
            p1 = (math.cos(a) * r, 4 + math.sin(a) * r * 0.22)
            out.append(line(p0, p1, LAVA, 4.0, 0.9) + line(p0, p1, LAVA_C, 1.5, 0.9))
    elif biome == "shadow":
        out.append(ellipse((0, 6), w * 0.6, w * 0.15, "#1A1426"))
        out.append(ellipse((0, 6), w * 0.4, w * 0.08, "#6E34B6", 0.35))
    else:
        out.append(ellipse((0, 6), w * 0.6, w * 0.15, "#2E4A22"))
    return "".join(out)


def ground_extras_front(biome, pal, w, rnd, tier):
    out = []
    if biome == "verdant":
        for i in range(3 + tier * 3):
            side = -1 if i % 2 == 0 else 1
            x = side * rnd.uniform(0.12, 0.48) * w
            out.append(leaf(x, rnd.uniform(-2, 8), rnd.uniform(26, 40) * (1 + tier * 0.25), rnd.uniform(9, 13),
                            -90 + side * rnd.uniform(25, 70), pal, 2.6))
    elif biome == "glacial":
        for i in range(2 + tier * 2):
            x = rnd.uniform(-0.5, 0.5) * w
            out.append(ellipse((x, rnd.uniform(2, 9)), rnd.uniform(14, 26) * (1 + tier * 0.3), 7 + tier * 2, "#FFFFFF", 0.95))
    elif biome == "tidal":
        for i in range(3 + tier * 2):
            x = rnd.uniform(-0.55, 0.55) * w
            y = rnd.uniform(-6, 8)
            out.append(f'<path d="M{f(x - 14)},{f(y)} Q{f(x)},{f(y - 12)} {f(x + 14)},{f(y)}" fill="none" stroke="#DFF6FF" '
                       f'stroke-width="3.2" stroke-linecap="round" stroke-opacity="0.9"/>')
    elif biome == "solar":
        for i in range(2 + tier * 2):
            x = rnd.uniform(-0.55, 0.55) * w
            out.append(ellipse((x, rnd.uniform(3, 9)), rnd.uniform(16, 30), 6 + tier, "#F2D69C", 0.95))
    return "".join(out)


def crystal(biome, tier):
    pal = PAL[biome]
    rnd = random.Random(zlib.crc32(f"{biome}{tier}".encode()))
    parts_back, parts_mid, parts_front = [], [], []
    tip = lambda: rnd.uniform(-5, 5)  # noqa: E731
    if tier == 0:
        # Small: a low fan of 4-5 shards (the in-game ice cluster the owner liked), a pebble or two.
        w = 230.0
        spec = [(-46, 88, 34, -26), (44, 104, 36, 22), (-14, 168, 46, -4), (18, 128, 40, 9), (-68, 58, 26, -42), (70, 62, 26, 44)]
        if biome in ("shadow", "magma"):
            spec = [(-50, 98, 36, -18), (46, 118, 38, 16), (-8, 178, 50, 2), (-74, 66, 30, -34), (72, 70, 28, 36)]
        if biome == "solar":
            spec = [(-40, 110, 36, -22), (38, 120, 38, 20), (0, 170, 48, 0), (-70, 64, 28, -40), (70, 64, 28, 40)]
        rocks = [(-60, -2, 40, 24), (58, 0, 36, 22), (0, 6, 52, 22)]
        h_scale = 1.0
    elif tier == 1:
        # Large: one tall spire leaning a little, a crowd of secondary shards, a broad rock bed.
        w = 470.0
        spec = [(-150, 120, 46, -36), (150, 132, 48, 34), (-104, 210, 60, -20), (110, 232, 62, 18), (-40, 300, 72, -6),
                (50, 260, 66, 9), (6, 400, 96, 2), (-188, 80, 34, -54), (192, 86, 34, 52)]
        if biome == "glacial":
            spec += [(-70, 150, 50, -28), (80, 170, 52, 26)]
        rocks = [(-170, 0, 70, 36), (170, 4, 66, 34), (-70, 14, 90, 36), (80, 12, 94, 38), (0, 22, 80, 30)]
        h_scale = 1.0
    else:
        # Ancient: a cathedral of crystal - a towering central spire flanked by two lesser spires, rings of shards,
        # a stepped rock plinth and a strong core of light in the heart.
        w = 860.0
        spec = [(-330, 160, 60, -48), (330, 170, 62, 46), (-270, 290, 80, -30), (280, 310, 84, 28),
                (-200, 430, 98, -18), (210, 460, 104, 16), (-110, 560, 116, -10), (120, 520, 112, 8),
                (0, 800, 160, 0), (-40, 380, 86, -4), (60, 350, 82, 6), (-380, 110, 46, -62), (390, 110, 46, 60)]
        rocks = [(-320, -6, 120, 60), (320, 0, 116, 58), (-160, 20, 150, 62), (170, 22, 156, 62), (0, 34, 170, 56),
                 (-390, 20, 70, 36), (400, 24, 72, 36)]
        h_scale = 1.0
    parts_back.append(ground_decor(biome, pal, w, rnd, tier))
    # back rocks
    for i, (x, y, rx, ry) in enumerate(rocks[:2]):
        parts_back.append(rock(x, y - ry * 0.4, rx, ry, pal, 11 + i + tier * 7, 4.0 + tier))
    # aura glow behind the shards (energy, no ink)
    tall = max(s[1] for s in spec)
    parts_back.append(glow_spot((0, -tall * 0.45), tall * 0.55, pal["g"], 4, 0.07 + 0.03 * tier))
    # shards: sort back (short, outer) to front (tall, centre) so the spire sits on top
    order = sorted(spec, key=lambda s: (abs(s[0]) < 30, s[1]))
    for (x, hgt, wid, tilt) in order:
        parts_mid.append(shard(x, 0, hgt * h_scale, wid, pal, tilt, 4.0 + tier * 1.2, tip()))
    if tier == 2:
        # the heart: a gem set in the spire's foot, glowing hard
        core = (0, -230)
        parts_mid.append(glow_spot(core, 120, pal["g"], 5, 0.12))
        gem = [(0, -300), (52, -238), (0, -160), (-52, -238)]
        parts_mid.append(block(gem, pal, 5, tones=(pal["l"], pal["h"], "#FFFFFF", "#FFFFFF")))
        parts_mid.append(circle(core, 16, "#FFFFFF", 0.9))
        # rune seams climbing the spire
        for k in range(4):
            y0 = -330 - k * 90
            parts_mid.append(line((-14 + k * 6, y0), (10 - k * 4, y0 - 60), pal["h"], 4.0, 0.75))
        # biome crowning
        if biome == "verdant":
            for i in range(9):
                a = -150 + i * 15
                parts_mid.append(leaf(math.cos(math.radians(a)) * 160, -120 + math.sin(math.radians(a)) * 60, 70, 22, a, pal, 3.5))
        elif biome == "glacial":
            for i in range(7):
                x = -260 + i * 86
                parts_mid.append(ellipse((x, -6), 70, 20, "#FFFFFF", 0.95))
        elif biome == "magma":
            for k in range(6):
                x = -220 + k * 90
                parts_mid.append(line((x, -20), (x * 0.6, -140 - k % 3 * 30), LAVA, 7, 0.85) + line((x, -20), (x * 0.6, -140 - k % 3 * 30), LAVA_C, 2.5, 0.9))
        elif biome == "solar":
            for i in range(11):
                a = math.radians(-170 + i * 16)
                p0 = (math.cos(a) * 140, -520 + math.sin(a) * 140)
                p1 = (math.cos(a) * 210, -520 + math.sin(a) * 210)
                parts_back.append(line(p0, p1, pal["l"], 12, 0.55))
        elif biome == "tidal":
            for side in (-1, 1):
                parts_mid.append(f'<path d="M{f(side * 60)},-60 Q{f(side * 260)},-260 {f(side * 120)},-520" fill="none" '
                                 f'stroke="#8EE2FF" stroke-width="10" stroke-linecap="round" stroke-opacity="0.55"/>')
        elif biome == "shadow":
            for side in (-1, 1):
                horn = [(side * 120, -40), (side * 300, -260), (side * 330, -460), (side * 250, -300), (side * 90, -70)]
                parts_back.append(block(horn, pal, 6, tones=(pal["acc_d"], pal["acc"], pal["acc_l"], pal["l"])))
    elif tier == 1:
        parts_mid.append(glow_spot((6, -150), 56, pal["g"], 4, 0.12))
        parts_mid.append(circle((6, -150), 9, pal["h"], 0.85))
    # front rocks + biome extras
    for i, (x, y, rx, ry) in enumerate(rocks[2:]):
        parts_front.append(rock(x, y - ry * 0.3, rx, ry, pal, 31 + i + tier * 5, 4.0 + tier))
    parts_front.append(ground_extras_front(biome, pal, w, rnd, tier))
    top = -tall * h_scale - 30
    view = (-w * 0.62, top, w * 0.62, 70 + tier * 30)
    write(f"celestial/crystals/{biome}_{['small', 'large', 'ancient'][tier]}.svg",
          svg("".join(parts_back + parts_mid + parts_front), view, (0, 0)))


def single_shard(biome):
    pal = PAL[biome]
    body = shard(0, 60, 150, 52, pal, 0, 5.0)
    write(f"celestial/shards/{biome}.svg", svg(body, (-40, -100, 40, 75), (0, 0)))
    # VFX atlas copies (EffectsSystem: CelestialShard<Biome> centred, CelestialSpire<Biome> standing on its foot)
    write(f"vfx/celestial/shard_{biome}.svg", svg(shard(0, 75, 150, 52, pal, 0, 5.0), (-40, -80, 40, 80), (0, 0)))
    rnd = random.Random(zlib.crc32(("spire" + biome).encode()))
    parts = [rock(0, 8, 92, 22, pal, rnd.randint(0, 9999), 4.0)]
    shards = [(-62, 70, 30, -22), (60, 82, 32, 20), (-30, 120, 40, -9), (30, 132, 42, 8), (0, 190, 56, 0)]
    for (x, hgt, wid, tilt) in shards:
        parts.append(shard(x, 10, hgt, wid, pal, tilt + rnd.uniform(-4, 4), 4.5))
    write(f"vfx/celestial/spire_{biome}.svg", svg("".join(parts), (-110, -196, 110, 36), (0, 0)))


# =====================================================================================================
# Celestials: front view, upright (the boss renderer draws the body upright like the Thorn Colossus).
# 120 SVG units = the art radius. Build "s" = slender (Small crystals), "h" = massive (Large / Ancient).
# =====================================================================================================
def celestial(biome, build):
    pal = PAL[biome]
    heavy = build == "h"
    rnd = random.Random(zlib.crc32(f"{biome}{build}".encode()))
    d = f"celestial/{biome}_{build}/"
    S = 1.0
    # ---------------- body (torso + pelvis), pivot = body centre ----------------
    if heavy:
        chest = [(-92, -70), (-60, -98), (0, -106), (60, -98), (92, -70), (78, -24), (40, 6), (-40, 6), (-78, -24)]
        belly = [(-46, 2), (46, 2), (36, 38), (0, 48), (-36, 38)]
        hips = [(-54, 34), (54, 34), (44, 62), (-44, 62)]
    else:
        chest = [(-52, -66), (-30, -86), (0, -92), (30, -86), (52, -66), (40, -26), (18, 0), (-18, 0), (-40, -26)]
        belly = [(-22, -4), (22, -4), (18, 28), (0, 36), (-18, 28)]
        hips = [(-32, 24), (32, 24), (26, 46), (-26, 46)]
    if biome == "shadow" and not heavy:  # lean, hunched, waist pinched
        chest = [(-56, -60), (-28, -88), (0, -84), (28, -88), (56, -60), (34, -20), (12, 2), (-12, 2), (-34, -20)]
    if biome == "magma":
        chest = [(x * 1.12, y) for x, y in chest]
    bparts = []
    # tidal / solar: a robe of crystal petals below the hips (mages / support stand in it)
    if biome in ("tidal", "solar"):
        n = 7 if heavy else 5
        span = 120 if heavy else 74
        for i in range(n):
            x = -span * 0.5 + span * i / (n - 1)
            petal = [(x - 18, 34), (x + 18, 34), (x + 10 * (1 if x > 0 else -1), 96 + (8 if i % 2 else 0)), (x, 110 - abs(x) * 0.25)]
            bparts.append(block(petal, pal, 4.0))
    if biome == "shadow":
        for side in (-1, 1):  # tattered wisps at the waist (energy)
            for k in range(3):
                x = side * (14 + k * 14)
                bparts.append(f'<path d="M{f(x)},20 Q{f(x + side * 18)},60 {f(x + side * 6)},{f(96 + k * 10)}" fill="none" '
                              f'stroke="{pal["g"]}" stroke-width="{f(7 - k)}" stroke-linecap="round" stroke-opacity="0.45"/>')
    bparts.append(block(hips, pal, 4.5, tones=(pal["dd"], pal["d"], pal["m"], pal["l"])))
    bparts.append(block(belly, pal, 4.5))
    bparts.append(block(chest, pal, 5.0))
    # chest plates (more for heavy) and the core socket
    plates = [[(-60 if heavy else -38, -84 if heavy else -76), (-14, -96 if heavy else -84), (-20, -48), (-66 if heavy else -42, -40)],
              [(60 if heavy else 38, -84 if heavy else -76), (14, -96 if heavy else -84), (20, -48), (66 if heavy else 42, -40)]]
    for p in plates:
        bparts.append(block(p, pal, 3.5, tones=(pal["m"], pal["l"], pal["h"], pal["h"])))
    socket = [(-18, -46), (0, -64), (18, -46), (0, -24)]
    bparts.append(poly(socket, pal["dd"], INK, 4.0))
    if biome == "magma":  # lava seams through the basalt
        for (a, b) in [((-70, -60), (-30, -10)), ((70, -58), (28, -8)), ((-20, 10), (10, 40)), ((40, -90), (10, -60))]:
            bparts.append(line(a, b, LAVA, 6.0, 0.95) + line(a, b, LAVA_C, 2.2, 0.95))
    if biome == "verdant":  # a vine across the chest
        bparts.append(f'<path d="M-56,-70 Q-10,-20 52,-6" fill="none" stroke="{pal["acc_d"]}" stroke-width="7" stroke-linecap="round"/>')
        bparts.append(f'<path d="M-56,-70 Q-10,-20 52,-6" fill="none" stroke="{pal["acc_l"]}" stroke-width="2.4" stroke-linecap="round"/>')
        bparts.append(leaf(-30, -42, 30, 10, 150, pal, 2.4) + leaf(24, -16, 28, 9, -30, pal, 2.4))
    if biome == "glacial":  # frost rime on the shoulders
        for x in (-1, 1):
            bparts.append(ellipse((x * (62 if heavy else 40), -86 if heavy else -76), 26 if heavy else 16, 9, "#FFFFFF", 0.9))
    bw = 110 if heavy else 72
    write(d + "body.svg", svg("".join(bparts), (-bw, -118, bw, 120 if biome in ("tidal", "solar") else 80), (0, 0)))

    # ---------------- head (pivot at the neck) ----------------
    hp = []
    if heavy:
        skull = [(-34, -8), (-40, -38), (-22, -62), (0, -68), (22, -62), (40, -38), (34, -8), (0, 4)]
    else:
        skull = [(-22, -6), (-26, -40), (-12, -66), (0, -72), (12, -66), (26, -40), (22, -6), (0, 6)]
    if biome == "shadow":
        skull = [(x * 0.9, y * 1.08) for x, y in skull]
    hp.append(block(skull, pal, 4.5))
    # eyes: glowing slits (energy)
    ey = -36 if heavy else -38
    ex = 15 if heavy else 10
    for s in (-1, 1):
        eye = [(s * (ex - 8), ey - 2), (s * (ex + 9), ey - 6), (s * (ex + 6), ey + 3), (s * (ex - 6), ey + 4)]
        hp.append(poly(eye, "#FFFFFF") + poly(eye, pal["g"], op=0.55))
    # crest / crown per biome
    if biome == "verdant":
        for i, a in enumerate((-120, -100, -80, -60)):
            hp.append(leaf(0, -50 if heavy else -56, 44 if heavy else 38, 12, a + (rnd.uniform(-6, 6)), pal, 2.8))
    elif biome == "glacial":
        for x, hh, t in ((-18, 44, -16), (0, 62, 0), (18, 44, 16)):
            hp.append(shard(x * (1.4 if heavy else 1.0), -54 if heavy else -60, hh, 18, pal, t, 3.0))
    elif biome == "shadow":
        for s in (-1, 1):  # crescent horns sweeping back
            horn = [(s * 12, -58), (s * 46, -96), (s * 34, -126), (s * 52, -92), (s * 24, -50)]
            hp.append(block(horn, pal, 3.5, tones=(pal["acc_d"], pal["acc"], pal["acc_l"], pal["l"])))
    elif biome == "solar":
        hp.append(shard(0, -58, 46, 18, pal, 0, 3.0))
        for s in (-1, 1):
            hp.append(shard(s * 16, -52, 30, 14, pal, s * 24, 3.0))
    elif biome == "tidal":
        fin = [(-6, -60), (4, -112), (26, -94), (14, -58)]
        hp.append(block(fin, pal, 3.5))
        for s in (-1, 1):
            hp.append(block([(s * 22, -34), (s * 50, -58), (s * 40, -20)], pal, 3.0))
    elif biome == "magma":
        for s in (-1, 1):
            hp.append(shard(s * 22, -44, 44 if heavy else 36, 16, pal, s * 30, 3.0))
        hp.append(line((-10, -20), (8, -6), LAVA, 4, 0.9))
    hw = 70
    write(d + "head.svg", svg("".join(hp), (-hw, -140, hw, 14), (0, 0)))

    # ---------------- arm (pivot at the shoulder; hangs to +y, the hand at y = L) ----------------
    ap = []
    L = 128 if heavy else 120
    if heavy:
        upper = [(-30, -14), (26, -16), (30, 56), (-26, 60)]
        fore = [(-34, 54), (32, 52), (40, 112), (-38, 116)]
        hand = [(-42, 108), (42, 104), (46, 140), (20, 156), (-18, 156), (-46, 140)]
        if biome == "magma":
            hand = [(-56, 104), (56, 100), (62, 146), (24, 170), (-24, 170), (-62, 146)]
    else:
        upper = [(-14, -10), (14, -10), (16, 54), (-16, 56)]
        fore = [(-17, 52), (17, 50), (20, 106), (-20, 108)]
        hand = [(-20, 104), (20, 102), (18, 128), (0, 136), (-18, 128)]
    if biome == "glacial":
        # a shield slab on the forearm: the Frost Tank's guard
        slab = [(-34, 40), (30, 36), (38, 110), (0, 128), (-40, 112)] if not heavy else [(-52, 36), (48, 32), (58, 120), (0, 146), (-60, 124)]
    ap.append(block(upper, pal, 4.0, tones=(pal["dd"], pal["d"], pal["m"], pal["l"])))
    ap.append(block(fore, pal, 4.0))
    if biome == "shadow":  # long claws
        for k in (-1, 0, 1):
            claw = [(k * 10 - 4, 120), (k * 10 + 4, 120), (k * 14, 172 if not heavy else 180)]
            ap.append(block(claw, pal, 3.0, tones=(pal["acc_d"], pal["acc"], pal["acc_l"], pal["l"])))
    ap.append(block(hand, pal, 4.0))
    if biome == "verdant":  # leaf blades on the forearm: the fighter's swords
        blade = [(10, 40), (34, 60), (40, 150), (22, 176), (14, 110)]
        ap.append(block(blade, pal, 3.5, tones=(pal["d"], pal["m"], pal["l"], pal["h"])))
        ap.append(line((24, 64), (28, 160), pal["h"], 2.0, 0.8))
    if biome == "glacial":
        ap.append(block(slab, pal, 4.5, tones=(pal["m"], pal["l"], pal["h"], "#FFFFFF")))
    if biome == "solar":
        ap.append(shard(0, 16, 40, 16, pal, -150, 3.0))  # sun spike on the shoulder
    if biome == "tidal":  # a water stream curling round the forearm (energy)
        ap.append(f'<path d="M-24,40 Q30,62 -22,86 Q30,104 -18,128" fill="none" stroke="#8EE2FF" stroke-width="6" '
                  f'stroke-linecap="round" stroke-opacity="0.75"/>')
    if biome == "magma":
        ap.append(line((-6, 10), (4, 50), LAVA, 5, 0.9) + line((10, 64), (-6, 104), LAVA, 5, 0.9))
        ap.append(shard(18, 0, 44 if heavy else 30, 16, pal, 50, 3.0))
    aw = 70
    write(d + "arm.svg", svg("".join(ap), (-aw, -40, aw, 190), (0, 0)))

    # ---------------- leg (pivot at the hip; foot at +y) ----------------
    lp = []
    if heavy:
        thigh = [(-26, -8), (26, -8), (28, 46), (-28, 48)]
        shin = [(-30, 42), (30, 40), (34, 86), (-34, 88)]
        foot = [(-40, 82), (40, 80), (46, 104), (-46, 106)]
    else:
        thigh = [(-14, -6), (14, -6), (14, 50), (-14, 52)]
        shin = [(-15, 48), (15, 46), (12, 96), (-12, 98)]
        foot = [(-20, 92), (22, 90), (26, 108), (-24, 110)]
    if biome in ("tidal", "solar") and not heavy:
        thigh = [(x * 0.8, y) for x, y in thigh]
    lp.append(block(thigh, pal, 4.0, tones=(pal["dd"], pal["d"], pal["m"], pal["l"])))
    lp.append(block(shin, pal, 4.0))
    lp.append(block(foot, pal, 4.0, tones=(pal["dd"], pal["d"], pal["m"], pal["l"])))
    if biome == "magma":
        lp.append(line((-6, 10), (6, 60), LAVA, 5, 0.9))
    if biome == "glacial" and heavy:
        lp.append(ellipse((0, 40), 30, 8, "#FFFFFF", 0.85))
    write(d + "leg.svg", svg("".join(lp), (-60, -20, 60, 120), (0, 0)))

    # ---------------- crown (behind the body: back crystals; pivot at the root between the shoulders) --------
    cp = []
    if biome == "verdant":
        n = 7 if heavy else 5
        for i in range(n):
            a = -160 + i * (140 / (n - 1))
            cp.append(leaf(0, 0, 90 if heavy else 64, 22 if heavy else 16, a, pal, 3.2))
        for s in (-1, 1):
            cp.append(shard(s * 46, 10, 80 if heavy else 52, 26, pal, s * 34, 3.5))
    elif biome == "glacial":
        spec = [(-70, 90, -36), (-36, 130, -16), (0, 150, 0), (36, 130, 16), (70, 90, 36)] if heavy else \
            [(-40, 70, -30), (0, 96, 0), (40, 70, 30)]
        for x, hh, t in spec:
            cp.append(shard(x, 10, hh, 34 if heavy else 24, pal, t, 4.0))
    elif biome == "shadow":
        spec = [(-60, 120, -40), (-26, 160, -18), (26, 160, 18), (60, 120, 40)] if heavy else [(-30, 110, -30), (30, 110, 30)]
        for x, hh, t in spec:
            spike = [(x - 10, 10), (x + 10, 10), (x + math.sin(math.radians(t)) * hh * 1.2, -hh)]
            cp.append(block(spike, pal, 3.5, tones=(pal["acc_d"], pal["acc"], pal["acc_l"], pal["l"])))
            cp.append(glow_spot((x + math.sin(math.radians(t)) * hh * 0.6, -hh * 0.5), 18, pal["g"], 3, 0.12))
    elif biome == "solar":
        # a sunburst crest behind the head (the concept's halo, made of rays, not a ring)
        R = 120 if heavy else 92
        n = 13 if heavy else 11
        for i in range(n):
            a = math.radians(-180 + i * 180 / (n - 1))
            base = (math.cos(a) * R * 0.42, -60 + math.sin(a) * R * 0.42)
            tipp = (math.cos(a) * R, -60 + math.sin(a) * R)
            wv = 9 if heavy else 7
            nx, ny = -math.sin(a) * wv, math.cos(a) * wv
            cp.append(block([(base[0] + nx, base[1] + ny), tipp, (base[0] - nx, base[1] - ny)], pal, 3.0,
                            tones=(pal["m"], pal["l"], pal["h"], "#FFFFFF")))
        cp.append(glow_spot((0, -60), R * 0.5, pal["g"], 4, 0.1))
    elif biome == "tidal":
        for s in (-1, 1):
            fin = [(s * 10, 6), (s * (80 if heavy else 56), -60), (s * (110 if heavy else 76), -150), (s * (50 if heavy else 34), -60)]
            cp.append(block(fin, pal, 3.5))
            cp.append(f'<path d="M{f(s * 14)},0 Q{f(s * 90)},-40 {f(s * 70)},-120" fill="none" stroke="#8EE2FF" stroke-width="5" '
                      f'stroke-linecap="round" stroke-opacity="0.6"/>')
    elif biome == "magma":
        spec = [(-84, 100, -46), (-50, 140, -26), (-14, 120, -8), (20, 150, 10), (56, 130, 28), (88, 96, 48)] if heavy else \
            [(-40, 80, -34), (0, 104, 0), (40, 80, 34)]
        for x, hh, t in spec:
            cp.append(shard(x, 14, hh, 30 if heavy else 22, pal, t, 4.0))
        cp.append(glow_spot((0, -30), 60, LAVA, 3, 0.12))
    write(d + "crown.svg", svg("".join(cp), (-150, -190, 150, 40), (0, 0)))

    # ---------------- core (chest gem; pivot centre) ----------------
    gem = [(0, -20), (16, -4), (0, 20), (-16, -4)]
    core = block(gem, pal, 3.5, tones=(pal["l"], pal["h"], "#FFFFFF", "#FFFFFF")) + circle((-3, -6), 4, "#FFFFFF", 0.95)
    write(d + "core.svg", svg(core, (-24, -26, 24, 26), (0, 0)))


# =====================================================================================================
# Item icons (32 x 32 world, 128 units)
# =====================================================================================================
def items():
    # Celestial Shard: a prismatic shard (all six colours along its faces)
    body = glow_spot((0, 0), 56, "#E8E0FF", 4, 0.12)
    cols = ["#86DE52", "#A6DCFF", "#A868EE", "#FFD35E", "#70CCFF", "#FF8A34"]
    pts = [(-18, 46), (-22, -20), (0, -58), (22, -22), (18, 46), (0, 54)]
    body += poly(pts, "#C8C2E8")
    for i in range(6):
        a, b = pts[i], pts[(i + 1) % 6]
        body += poly([(0, 0), a, b], cols[i], op=0.9)
    body += line((0, 0), (0, -58), "#FFFFFF", 2.5, 0.8) + outline(pts, 5)
    write("items/celestial_shard.svg", svg(body, (-64, -64, 64, 64), (0, 0)))
    # Elemental Core: a round faceted heart gem with six glints
    gem = [(0, -44), (34, -26), (42, 8), (22, 40), (-22, 40), (-42, 8), (-34, -26)]
    body = glow_spot((0, 0), 60, "#FFE6A8", 4, 0.14) + block(gem, PAL["solar"], 5)
    for i, c in enumerate(cols):
        a = math.tau * i / 6
        body += circle((math.cos(a) * 18, math.sin(a) * 18), 5, c, 0.95)
    body += circle((0, 0), 9, "#FFFFFF", 0.95)
    write("items/elemental_core.svg", svg(body, (-64, -64, 64, 64), (0, 0)))
    # Crystal Essence: a glass vial of swirling starlight
    vial = [(-12, -46), (12, -46), (12, -26), (36, 6), (30, 40), (0, 52), (-30, 40), (-36, 6), (-12, -26)]
    body = glow_spot((0, 14), 60, "#D8C8FF", 4, 0.14) + poly(vial, "#3A2E66")
    body += poly([(-30, 14), (30, 14), (26, 40), (0, 50), (-26, 40)], "#9A7CFF", op=0.9)
    body += f'<path d="M-20,30 Q0,0 20,28 Q0,44 -20,30" fill="#E8DCFF" fill-opacity="0.75"/>'
    for (x, y) in ((-14, 20), (10, 34), (4, 14)):
        body += circle((x, y), 3, "#FFFFFF", 0.95)
    body += poly([(-14, -56), (14, -56), (14, -44), (-14, -44)], "#8A6A4A", INK, 3.5)
    body += line((-22, -6), (-26, 26), "#FFFFFF", 3, 0.6) + outline(vial, 5)
    write("items/crystal_essence.svg", svg(body, (-64, -64, 64, 64), (0, 0)))


def main():
    for b in PAL:
        for t in range(3):
            crystal(b, t)
        single_shard(b)
        for build in ("s", "h"):
            celestial(b, build)
    items()
    print("celestial art written")


if __name__ == "__main__":
    main()
