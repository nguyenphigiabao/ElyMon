"""Mythical Pets, QUAKE batch (2026-12-11): VFX sprites, assets/svg/vfx/quake/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c): rock, pillars,
strata plates, walls, rubble, shards and crystals = SOLIDS, cel shaded with the ink #2B1D1A; dust, the amber glow of
seismic power and the three spirits = ENERGY, flat tones, NO ink. Owner rules kept: no generic rings, no flat discs.

  boulder          A giant rock (3/4 view): faceted, lit top, glowing amber seam.
  stone_pillar     A stone pillar heaved out of the ground (front, foot at the bottom): strata bands, a broken top,
                   amber cracks, grit at the foot.
  strata_plate     A slab of layered strata pushed up at a slant (front, foot at the bottom): bands of rock, moss on top.
  seismic_crack    Top-down: a jagged crack in the ground (along +X), dark fissure, amber light deep inside.
  quake_fissure    Top-down: ground broken in a star of plates round a dark hole, amber glow in the splits.
  rubble           Top-down: a scatter of broken rocks and grit.
  stone_wall       A wall of fitted stone (front, foot at the bottom): uneven top, cracks, moss.
  stone_talon      Three claw gouges ripped by stone talons (pointing up-right), amber-lit edges, chips.
  rock_shard       A sharp shard of stone (inked).
  dust_cloud       A billow of dust (flat tones, no ink).
  quake_crystal    A cluster of teal mineral crystal (inked).
  behemoth_spirit  The Behemoth's head (front view): vast tusks, horns, brown mane, stone brow plates, blazing eyes.
  turtle_spirit    The World Turtle rising (front view): a mountain of strata on its back with trees, horned head.
  gargoyle_spirit  The Gargoyle diving (front view): torn stone wings spread, horns, claws reaching, burning eyes.

Run:  python tools/gen_quake_vfx_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "quake")
INK = "#2B1D1A"
STONE = ("#3E3630", "#5E544A", "#7E7266", "#A09484", "#C4B8A6")  # dark .. light
WARM = ("#4A3424", "#6E4E34", "#94704C", "#B8926A", "#D8B88E")  # earth/sandstone strata
GLOW = ("#7A3A10", "#C8661C", "#FF9A2E", "#FFC860", "#FFE9B0")  # deep .. hot
MOSS = ("#3E5A2A", "#5E7E38", "#86A44C")
TEAL = ("#1E5A5C", "#2E8A88", "#4CC2B4", "#9CEEDC")
MANE = ("#3A2416", "#5C3A22", "#80542E", "#A8743E")
IVORY = ("#B8A684", "#DCCCA6", "#F4EAD0")


def write(name, body, view):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}">\n{body}</svg>\n')


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def open_path(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)


def path(d, fill, extra=""):
    return f'  <path d="{d}" fill="{fill}"{extra}/>\n'


def fill(pts, color, extra=""):
    return path(poly(pts), color, extra)


def inked(pts, color, w=3.0, extra=""):
    return path(poly(pts), color, f' stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"{extra}')


def outline(pts, w=3.0):
    return path(poly(pts), "none", f' stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"')


def stroke(pts, color, w, extra=""):
    return f'  <path d="{open_path(pts)}" fill="none" stroke="{color}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"{extra}/>\n'


def blob(cx, cy, r, n, rng, wob=0.25, rot=0.0, sx=1.0, sy=1.0):
    pts = []
    k = rng.random() * 10
    for i in range(n):
        a = rot + i / n * math.tau
        rr = r * (1 + wob * (0.55 * math.sin(3 * a + k) + 0.45 * math.sin(5 * a + 2 * k)))
        pts.append((cx + math.cos(a) * rr * sx, cy + math.sin(a) * rr * sy))
    return pts


def rock(cx, cy, r, n, rng, jag=0.22, sy=1.0, rot=0.0):
    """A faceted rock outline (uneven polygon)."""
    pts = []
    for i in range(n):
        a = rot + i / n * math.tau + rng.uniform(-0.18, 0.18)
        rr = r * (1 + rng.uniform(-jag, jag))
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr * sy))
    return pts


def jagline(a, b, rng, rough=0.2, depth=4):
    pts = [a, b]
    for _ in range(depth):
        out = [pts[0]]
        for p, q in zip(pts, pts[1:]):
            dx, dy = q[0] - p[0], q[1] - p[1]
            ln = math.hypot(dx, dy)
            off = (rng.random() * 2 - 1) * ln * rough
            out.append(((p[0] + q[0]) / 2 - dy / (ln or 1) * off, (p[1] + q[1]) / 2 + dx / (ln or 1) * off))
            out.append(q)
        pts = out
    return pts


def glow_crack(pts, w):
    """A crack with seismic light in it: dark fissure, amber, hot core (energy over the solid)."""
    return (stroke(pts, "#1A120C", w * 1.9) + stroke(pts, GLOW[1], w * 1.1, ' opacity="0.9"') + stroke(pts, GLOW[3], w * 0.5)
            + stroke(pts, GLOW[4], w * 0.2))


def shade_rock(pts, tones, rng, light=(-0.4, -0.8)):
    """Cel-shaded rock: base, dark lower facet, lit upper facets, ink outline."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)
    out = fill(pts, tones[2])
    lower = [(cx + (x - cx) * 0.98, cy + (y - cy) * 0.98) for x, y in pts if y >= cy - 2]
    if len(lower) >= 3:
        out += fill([(cx - 2, cy)] + lower, tones[1], ' opacity="0.9"')
    upper = [(cx + (x - cx) * 0.8 + light[0] * 4, cy + (y - cy) * 0.75 + light[1] * 4) for x, y in pts if y <= cy + 4]
    if len(upper) >= 3:
        out += fill(upper, tones[3])
    hi = [(cx + (x - cx) * 0.42 + light[0] * 8, cy + (y - cy) * 0.36 + light[1] * 8) for x, y in pts if y <= cy]
    if len(hi) >= 3:
        out += fill(hi, tones[4], ' opacity="0.85"')
    return out + outline(pts)


# ---------------------------------------------------------------------------------------------
def boulder():
    S = 160
    c = S / 2
    rng = random.Random(81)
    pts = rock(c, c + 6, 62, 11, rng, 0.14, 0.86)
    out = shade_rock(pts, STONE, rng)
    out += glow_crack(jagline((c - 44, c + 2), (c + 30, c + 30), rng, 0.25, 3), 4.0)
    out += stroke(jagline((c - 10, c - 40), (c + 20, c - 4), rng, 0.3, 3), STONE[1], 2.2)
    out += outline(pts)
    write("boulder", out, f"0 0 {S} {S}")


def stone_pillar():
    W, H = 130, 320
    rng = random.Random(82)
    c = W / 2
    # silhouette: a spike (owner, 2026-12-23): broad foot, chipped sides, one sharp point, a smaller spike leaning on it
    left = [(c - 50, H - 14), (c - 41, H - 80), (c - 37, 196), (c - 27, 150), (c - 24, 96), (c - 11, 50)]
    tip = (c + 5, 4)
    right = [(c + 13, 58), (c + 25, 104), (c + 26, 160), (c + 37, 206), (c + 40, H - 74), (c + 50, H - 14)]
    sil = left + [tip] + right
    side = [(c + 14, H - 14), (c + 30, 232), (c + 47, 178), (c + 53, 236), (c + 62, H - 14)]
    out = fill(sil, STONE[2])
    # lit left face and shaded right face (overhead-left light)
    out += fill(left + [tip, (c - 2, 110), (c - 8, 200), (c - 6, H - 14)], STONE[3])
    out += fill([tip] + right + [(c + 18, H - 14), (c + 14, 170), (c + 8, 90)], STONE[1])

    def edge(pts, y):  # x of a side at height y
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            if min(y0, y1) <= y <= max(y0, y1):
                return x0 + (x1 - x0) * (y - y0) / (y1 - y0)
        return c
    # strata bands
    y = 92
    while y < H - 30:
        band = [(edge(left, y) + 3, y), (c - 4, y + rng.uniform(-6, 6)), (edge(right, y) - 3, y)]
        out += stroke(band, WARM[1], 3.0, ' opacity="0.85"') + stroke([(p[0], p[1] + 4) for p in band], WARM[3], 1.6, ' opacity="0.7"')
        y += rng.uniform(26, 40)
    out += fill([(c - 10, 52), tip, (c + 1, 60), (c - 6, 96)], STONE[4])  # the point catches the light
    # amber cracks running down it
    out += glow_crack(jagline((c + 2, 74), (c - 6, 222), rng, 0.16, 4), 3.2)
    out += glow_crack(jagline((c, 160), (c + 24, 250), rng, 0.24, 3), 2.4)
    out += outline(sil)
    out += fill(side, STONE[1]) + fill([side[0], side[1], side[2], (c + 42, H - 14)], STONE[3]) + outline(side)
    # grit and chunks at the foot
    for k in range(6):
        x = c - 58 + k * 23 + rng.uniform(-4, 4)
        out += shade_rock(rock(x, H - 12, rng.uniform(7, 11), 7, rng, 0.25, 0.7), STONE, rng)
    write("stone_pillar", out, f"0 0 {W} {H}")


def strata_plate():
    W, H = 220, 220
    rng = random.Random(83)
    # a slab tilted up: a front face of layered strata and a lit top edge with moss
    front = [(22, 200), (34, 120), (70, 64), (124, 40), (182, 56), (200, 120), (204, 200)]
    out = fill(front, WARM[2])
    tones = [WARM[0], WARM[1], WARM[2], WARM[3], STONE[2], WARM[1], WARM[3]]
    y0 = 70
    k = 0
    while y0 < 200:
        th = rng.uniform(16, 26)
        band = [(18, y0 + rng.uniform(-4, 4) + 18), (110, y0 + rng.uniform(-5, 5)), (208, y0 + rng.uniform(-4, 4) + 10),
                (208, y0 + th + 10), (110, y0 + th), (18, y0 + th + 18)]
        out += fill(band, tones[k % len(tones)], ' opacity="0.95"')
        out += stroke([(18, y0 + 18), (110, y0), (208, y0 + 10)], "#2E2218", 1.6, ' opacity="0.6"')
        y0 += th
        k += 1
    # top: broken edge, lit, a fringe of moss and grass
    top = [(34, 120), (70, 64), (124, 40), (182, 56), (176, 70), (122, 56), (76, 78), (44, 126)]
    out += fill(top, STONE[4])
    for i in range(14):
        x = 60 + i * 9 + rng.uniform(-3, 3)
        yb = 64 - (x - 60) * 0.25 if x < 124 else 40 + (x - 124) * 0.3
        out += fill([(x - 5, yb + 6), (x, yb - rng.uniform(6, 12)), (x + 5, yb + 6)], MOSS[i % 3])
    # shadowed right side
    out += fill([(182, 56), (200, 120), (204, 200), (186, 200), (184, 120)], "#2E2218", ' opacity="0.45"')
    out += glow_crack(jagline((96, 70), (120, 196), rng, 0.3, 3), 3.0)
    out += outline(front)
    write("strata_plate", out, f"0 0 {W} {H}")


def seismic_crack():
    W, H = 260, 130
    rng = random.Random(84)
    c = H / 2
    out = ""
    main = jagline((6, c + rng.uniform(-8, 8)), (W - 6, c + rng.uniform(-8, 8)), rng, 0.16, 5)
    # broken lips of ground either side (dark earth, a rim of lighter soil)
    out += stroke(main, "#5A4634", 22, ' opacity="0.55"')
    out += stroke(main, "#2A1E16", 13)
    out += stroke(main, GLOW[0], 8, ' opacity="0.95"')
    out += stroke(main, GLOW[2], 4.2)
    out += stroke(main, GLOW[4], 1.6)
    for _ in range(5):  # side branches
        i = rng.randrange(4, len(main) - 4)
        p = main[i]
        a = rng.choice((-1, 1)) * rng.uniform(0.6, 1.2)
        q = (p[0] + math.cos(a) * rng.uniform(26, 48), p[1] + math.sin(a) * rng.uniform(20, 40))
        sub = jagline(p, q, rng, 0.25, 3)
        out += stroke(sub, "#2A1E16", 6) + stroke(sub, GLOW[1], 2.6, ' opacity="0.9"') + stroke(sub, GLOW[3], 1.0)
    write("seismic_crack", out, f"0 0 {W} {H}")


def quake_fissure():
    S = 260
    c = S / 2
    rng = random.Random(85)
    out = fill(blob(c, c, 112, 24, rng, 0.12), "#3A2C20", ' opacity="0.35"')
    # broken plates of ground tilted round a dark hole, amber light in the splits
    n = 9
    angles = sorted(rng.uniform(0, math.tau) for _ in range(n))
    for i in range(n):
        a0, a1 = angles[i], angles[(i + 1) % n] + (math.tau if i == n - 1 else 0)
        r0, r1 = rng.uniform(26, 36), rng.uniform(92, 118)
        pts = [(c + math.cos(a0 + 0.06) * r0, c + math.sin(a0 + 0.06) * r0), (c + math.cos(a0 + 0.05) * r1, c + math.sin(a0 + 0.05) * r1),
               (c + math.cos((a0 + a1) / 2) * r1 * 1.05, c + math.sin((a0 + a1) / 2) * r1 * 1.05),
               (c + math.cos(a1 - 0.05) * r1, c + math.sin(a1 - 0.05) * r1), (c + math.cos(a1 - 0.06) * r0, c + math.sin(a1 - 0.06) * r0)]
        out += inked(pts, WARM[2] if i % 2 else STONE[2], 2.4)
        inner = [(c + (x - c) * 0.7 + 3, c + (y - c) * 0.7 - 4) for x, y in pts[:3]] + [(c + math.cos(a0 + 0.1) * r0 * 1.2, c + math.sin(a0 + 0.1) * r0 * 1.2)]
        out += fill(inner, WARM[3] if i % 2 else STONE[3], ' opacity="0.8"')
        # the split between plates glows
        sp = [(c + math.cos(a0) * r0 * 0.9, c + math.sin(a0) * r0 * 0.9), (c + math.cos(a0) * r1, c + math.sin(a0) * r1)]
        out += glow_crack(jagline(sp[0], sp[1], rng, 0.12, 3), 3.4)
    out += fill(blob(c, c, 30, 14, rng, 0.2), "#1A100A")
    out += fill(blob(c, c, 18, 12, rng, 0.25), GLOW[1], ' opacity="0.85"')
    out += fill(blob(c, c, 8, 10, rng, 0.25), GLOW[3])
    write("quake_fissure", out, f"0 0 {S} {S}")


def rubble():
    S = 200
    c = S / 2
    rng = random.Random(86)
    out = fill(blob(c, c, 84, 20, rng, 0.2), "#4A3A2C", ' opacity="0.3"')
    pieces = []
    for _ in range(16):
        a = rng.uniform(0, math.tau)
        d = rng.uniform(0, 74) ** 0.95
        pieces.append((c + math.cos(a) * d, c + math.sin(a) * d * 0.9, rng.uniform(7, 18)))
    pieces.sort(key=lambda p: p[1])
    for x, y, r in pieces:
        out += shade_rock(rock(x, y, r, 7, rng, 0.25, 0.78), STONE if rng.random() < 0.6 else WARM, rng)
    for _ in range(26):  # grit
        a = rng.uniform(0, math.tau)
        d = rng.uniform(0, 88)
        out += fill(rock(c + math.cos(a) * d, c + math.sin(a) * d, rng.uniform(1.6, 3.2), 5, rng, 0.3), STONE[1])
    write("rubble", out, f"0 0 {S} {S}")


def stone_wall():
    W, H = 200, 170
    rng = random.Random(87)
    top = [(10, 40), (30, 30), (52, 38), (74, 22), (98, 32), (122, 18), (146, 34), (170, 26), (190, 42)]
    sil = [(6, H - 8)] + top + [(194, H - 8)]
    out = fill(sil, STONE[2])
    # fitted stones in courses
    y = 40
    row = 0
    while y < H - 10:
        h = rng.uniform(24, 34)
        x = 6 - (row % 2) * 18
        while x < 194:
            w = rng.uniform(32, 50)
            blk = [(max(8, x + 2), y + 2), (min(192, x + w - 2), y + 2 + rng.uniform(-2, 2)), (min(192, x + w - 2), min(H - 10, y + h - 2)),
                   (max(8, x + 2), min(H - 10, y + h - 2))]
            if blk[1][0] - blk[0][0] > 8:
                tone = rng.choice((STONE[2], STONE[3], WARM[2], STONE[2]))
                out += fill(blk, tone)
                out += fill([blk[0], blk[1], (blk[1][0], blk[1][1] + 6), (blk[0][0], blk[0][1] + 6)], STONE[4], ' opacity="0.7"')
                out += fill([blk[3], blk[2], (blk[2][0], blk[2][1] - 5), (blk[3][0], blk[3][1] - 5)], STONE[1], ' opacity="0.7"')
            x += w
        y += h
        row += 1
    # the top course: rough lit stones, moss
    out += fill(top + [(190, 52), (10, 52)], STONE[3])
    out += fill([(p[0], p[1] + 2) for p in top] + [(190, 46), (10, 46)], STONE[4], ' opacity="0.7"')
    for i in range(8):
        x = 18 + i * 22 + rng.uniform(-4, 4)
        out += fill(blob(x, 40 + rng.uniform(-6, 6), rng.uniform(5, 9), 8, rng, 0.3, sy=0.6), MOSS[i % 3])
    out += glow_crack(jagline((70, 30), (96, 150), rng, 0.3, 3), 2.6)
    out += outline(sil)
    write("stone_wall", out, f"0 0 {W} {H}")


def stone_talon():
    S = 220
    rng = random.Random(88)
    out = ""
    for k in range(3):
        off = (k - 1) * 34
        a = (40 + off * 0.6, 190 + off * 0.2)
        b = (176 + off * 0.2, 40 + off * 0.6)
        mid = [(a[0] + (b[0] - a[0]) * t + math.sin(t * math.pi) * 10, a[1] + (b[1] - a[1]) * t + math.sin(t * math.pi) * 10) for t in (i / 10 for i in range(11))]
        widths = [2 + 9 * math.sin(math.pi * (i / 10)) ** 0.8 for i in range(11)]
        left, right = [], []
        for i, (x, y) in enumerate(mid):
            nx, ny = 0.707, 0.707
            left.append((x + nx * widths[i], y + ny * widths[i]))
            right.append((x - nx * widths[i], y - ny * widths[i]))
        gouge = left + right[::-1]
        out += fill(gouge, "#1E140E")
        out += stroke(right, GLOW[1], 3.0, ' opacity="0.9"') + stroke(left, GLOW[2], 2.0, ' opacity="0.8"')
        out += stroke(mid[2:9], GLOW[3], 2.0, ' opacity="0.8"')
        for _ in range(3):  # stone chips torn out
            t = rng.uniform(0.2, 0.8)
            x, y = mid[int(t * 10)]
            out += shade_rock(rock(x + rng.uniform(-14, 14), y + rng.uniform(-14, 14), rng.uniform(4, 7), 6, rng, 0.3), STONE, rng)
    write("stone_talon", out, f"0 0 {S} {S}")


def rock_shard():
    S = 64
    c = S / 2
    shard = [(c - 6, c + 22), (c - 16, c + 2), (c - 4, c - 26), (c + 12, c - 8), (c + 10, c + 18)]
    out = inked(shard, STONE[2], 2.6)
    out += fill([(c - 4, c - 24), (c + 10, c - 8), (c + 2, c + 6), (c - 12, c + 2)], STONE[4])
    out += fill([(c + 2, c + 6), (c + 10, c - 6), (c + 9, c + 17), (c - 4, c + 21)], STONE[1])
    out += outline(shard, 2.6)
    write("rock_shard", out, f"0 0 {S} {S}")


def dust_cloud():
    S = 200
    c = S / 2
    rng = random.Random(89)
    out = ""
    lobes = [(c + math.cos(a) * r, c + math.sin(a) * r * 0.8, s) for a, r, s in
             ((0.3, 40, 38), (1.5, 36, 40), (2.6, 42, 36), (3.7, 38, 42), (4.9, 40, 36), (0, 0, 50))]
    for (x, y, r) in lobes:
        out += fill(blob(x, y + 4, r * 1.05, 14, rng, 0.16), "#8A7458", ' opacity="0.55"')
    for (x, y, r) in lobes:
        out += fill(blob(x, y, r * 0.9, 14, rng, 0.16), "#B49C7C", ' opacity="0.7"')
    for (x, y, r) in lobes[:5]:
        out += fill(blob(x - r * 0.2, y - r * 0.25, r * 0.5, 12, rng, 0.2), "#D8C4A4", ' opacity="0.65"')
    write("dust_cloud", out, f"0 0 {S} {S}")


def quake_crystal():
    S = 90
    c = S / 2
    out = ""
    for dx, h, w, a in ((-14, 30, 9, -0.35), (12, 26, 8, 0.4), (0, 40, 11, 0.0)):
        ca, sa = math.cos(a), math.sin(a)
        base = (c + dx, c + 26)

        def P(x, y):
            return (base[0] + x * ca - y * sa, base[1] + x * sa + y * ca)
        body = [P(-w, 0), P(-w, -h), P(0, -h - 12), P(w, -h), P(w, 0)]
        out += inked(body, TEAL[1], 2.4)
        out += fill([P(-w + 1, -1), P(-w + 1, -h), P(0, -h - 11), P(0, -1)], TEAL[2])
        out += fill([P(-w * 0.6, -h * 0.4), P(-w * 0.6, -h * 0.95), P(-1, -h - 8), P(-1, -h * 0.5)], TEAL[3], ' opacity="0.9"')
        out += outline(body, 2.4)
    out += inked(rock(c, c + 28, 20, 8, random.Random(90), 0.2, 0.5), STONE[2], 2.4)
    write("quake_crystal", out, f"0 0 {S} {S}")


# --- spirits (energy: flat earth / amber tones, no ink) -----------------------------------------
SPIRIT = ("#3A2414", "#6E3E18", "#B0641E", "#E69A3A", "#FFD27A")


def layers(pts, tones=SPIRIT[:4], dy=-3.0):
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)

    def sc(k, d=0.0):
        return [(cx + (x - cx) * k, cy + (y - cy) * k + d) for x, y in pts]
    return (fill(pts, tones[0], ' opacity="0.9"') + fill(sc(0.9, dy), tones[1]) + fill(sc(0.74, dy * 2), tones[2])
            + fill(sc(0.5, dy * 3), tones[3], ' opacity="0.75"'))


def mirror_x(pts, c):
    return [(2 * c - x, y) for x, y in pts]


def behemoth_spirit():
    W, H = 400, 330
    c = W / 2
    rng = random.Random(91)
    out = ""
    # the mane: a vast shaggy fan of brown fur behind the head
    mane = []
    for k in range(26):
        a = math.pi + k / 25 * math.pi
        r = (150 if k % 2 == 0 else 118) * (1 + rng.uniform(-0.06, 0.06))
        mane.append((c + math.cos(a) * r * 1.15, 170 + math.sin(a) * r * 0.95))
    mane += [(c + 150, 230), (c + 110, 280), (c - 110, 280), (c - 150, 230)]
    out += layers(mane, (MANE[0], MANE[1], MANE[2], MANE[3]), -4)
    # horns curving up and out
    for sg in (-1, 1):
        horn = [(c + sg * 52, 112), (c + sg * 96, 76), (c + sg * 132, 30), (c + sg * 120, 70), (c + sg * 84, 112), (c + sg * 64, 132)]
        out += fill(horn, SPIRIT[1]) + fill([(c + sg * 60, 118), (c + sg * 96, 84), (c + sg * 126, 40), (c + sg * 104, 84), (c + sg * 72, 122)], SPIRIT[3])
    # head: massive, armoured brow with teal crystal and gold trim
    head = [(c - 78, 120), (c - 40, 96), (c + 40, 96), (c + 78, 120), (c + 74, 200), (c + 46, 262), (c, 286), (c - 46, 262), (c - 74, 200)]
    out += layers(head, ("#2A1C12", "#4E3420", "#7A5634", "#A07850"), -2)
    brow = [(c - 70, 124), (c - 36, 104), (c + 36, 104), (c + 70, 124), (c + 56, 150), (c, 140), (c - 56, 150)]
    out += fill(brow, "#4A6A6C") + fill([(c - 60, 126), (c - 32, 110), (c + 32, 110), (c + 60, 126), (c, 130)], "#6E9A98")
    out += stroke([(c - 70, 124), (c - 36, 104), (c + 36, 104), (c + 70, 124)], "#E8B848", 4)
    out += fill([(c - 12, 108), (c, 88), (c + 12, 108), (c, 124)], TEAL[2]) + fill([(c - 5, 106), (c, 94), (c + 4, 104)], TEAL[3])
    # rock spikes on the brow
    for sg in (-1, 1):
        for k in range(2):
            x = c + sg * (26 + k * 24)
            out += fill([(x - 8, 104 - k * 4), (x + sg * 4, 74 - k * 6), (x + 8, 104 - k * 4)], "#5A5048")
    # blazing earth-gold eyes under the brow
    for sg in (-1, 1):
        out += fill([(c + sg * 20, 150), (c + sg * 56, 144), (c + sg * 50, 164), (c + sg * 22, 164)], "#1A100A")
        out += fill([(c + sg * 25, 152), (c + sg * 52, 147), (c + sg * 47, 160), (c + sg * 26, 160)], SPIRIT[3])
        out += fill([(c + sg * 30, 153), (c + sg * 44, 150), (c + sg * 42, 157), (c + sg * 32, 158)], SPIRIT[4])
    # trunk-like muzzle and open jaws
    out += fill([(c - 30, 200), (c + 30, 200), (c + 22, 256), (c, 270), (c - 22, 256)], "#6A4A30")
    out += fill([(c - 22, 238), (c + 22, 238), (c + 14, 272), (c, 282), (c - 14, 272)], "#1A0E08")
    # vast ivory tusks sweeping down and forward
    for sg in (-1, 1):
        tusk = [(c + sg * 30, 224), (c + sg * 70, 262), (c + sg * 120, 268), (c + sg * 156, 240), (c + sg * 128, 258), (c + sg * 82, 248), (c + sg * 40, 210)]
        out += fill(tusk, IVORY[0]) + fill([(c + sg * 36, 222), (c + sg * 74, 256), (c + sg * 118, 262), (c + sg * 148, 244), (c + sg * 116, 252), (c + sg * 78, 244)], IVORY[1])
        out += stroke([(c + sg * 46, 224), (c + sg * 80, 250), (c + sg * 120, 256)], IVORY[2], 3)
        out += fill([(c + sg * 92, 248), (c + sg * 104, 262), (c + sg * 112, 250)], "#5A5048")  # stone cap band
    # seismic light cracks across the armour
    out += stroke(jagline((c - 60, 180), (c - 20, 220), rng, 0.25, 3), SPIRIT[3], 3) + stroke(jagline((c + 58, 176), (c + 24, 214), rng, 0.25, 3), SPIRIT[3], 3)
    write("behemoth_spirit", out, f"0 0 {W} {H}")


def turtle_spirit():
    W, H = 420, 300
    c = W / 2
    rng = random.Random(92)
    out = ""
    # the mountain shell: a dome of strata bands, peaks with trees, crystals, glowing cracks
    dome = [(c - 190, 230), (c - 170, 160), (c - 120, 104), (c - 60, 70), (c - 10, 40), (c + 30, 56), (c + 80, 66), (c + 130, 110), (c + 176, 170), (c + 192, 232)]
    out += layers(dome, ("#2E2216", "#54402A", "#7A5E3E", "#A08460"), -3)
    for k, yy in enumerate((200, 176, 150, 124)):
        span = 180 - k * 34
        out += stroke([(c - span, yy + 8), (c - span * 0.4, yy - 4), (c + span * 0.3, yy + 2), (c + span, yy + 6)], "#3A2C1E", 4, ' opacity="0.8"')
    # peaks and forest on top
    for px, ph in ((c - 30, 40), (c + 34, 58), (c - 88, 86)):
        out += fill([(px - 30, ph + 40), (px, ph - 6), (px + 30, ph + 40)], "#8A8070") + fill([(px - 10, ph + 10), (px, ph - 6), (px + 6, ph + 8)], "#C8C0B0")
    for i in range(16):
        x = c - 150 + i * 20 + rng.uniform(-6, 6)
        base_y = 150 - math.cos((x - c) / 190 * math.pi / 2) * 70 + rng.uniform(-6, 10)
        out += fill([(x - 9, base_y + 8), (x, base_y - 18), (x + 9, base_y + 8)], MOSS[i % 3])
    for cx2, cy2 in ((c - 120, 170), (c + 110, 160), (c + 40, 120)):
        out += fill([(cx2 - 8, cy2 + 10), (cx2 - 6, cy2 - 12), (cx2, cy2 - 22), (cx2 + 6, cy2 - 12), (cx2 + 8, cy2 + 10)], TEAL[2])
        out += fill([(cx2 - 3, cy2 + 6), (cx2 - 2, cy2 - 12), (cx2, cy2 - 18)], TEAL[3])
    out += stroke(jagline((c - 140, 200), (c - 40, 150), rng, 0.25, 3), SPIRIT[3], 4) + stroke(jagline((c + 150, 204), (c + 60, 140), rng, 0.25, 3), SPIRIT[3], 4)
    # pillar legs at the front corners
    for sg in (-1, 1):
        leg = [(c + sg * 120, 222), (c + sg * 166, 222), (c + sg * 172, 292), (c + sg * 114, 292)]
        out += fill(leg, "#5E544A") + fill([(c + sg * 124, 226), (c + sg * 150, 226), (c + sg * 150, 288), (c + sg * 122, 288)], "#7E7266")
    # the horned, spiked head thrust forward from under the shell
    head = [(c - 58, 200), (c - 30, 176), (c + 30, 176), (c + 58, 200), (c + 52, 250), (c + 24, 286), (c - 24, 286), (c - 52, 250)]
    out += layers(head, ("#2A2018", "#4E4234", "#6E6050", "#928270"), -2)
    for sg in (-1, 1):
        out += fill([(c + sg * 40, 190), (c + sg * 82, 150), (c + sg * 98, 112), (c + sg * 72, 160), (c + sg * 52, 200)], "#4A4038")
        out += fill([(c + sg * 46, 186), (c + sg * 80, 154), (c + sg * 92, 124), (c + sg * 70, 164)], "#8A7E6E")
        for k in range(3):
            y = 214 + k * 18
            out += fill([(c + sg * 50, y), (c + sg * 70, y + 4), (c + sg * 52, y + 12)], "#5A5048")
        out += fill([(c + sg * 12, 214), (c + sg * 40, 208), (c + sg * 36, 226), (c + sg * 14, 228)], "#140C08")
        out += fill([(c + sg * 16, 215), (c + sg * 36, 211), (c + sg * 32, 223), (c + sg * 17, 224)], SPIRIT[3])
        out += fill([(c + sg * 20, 216), (c + sg * 30, 214), (c + sg * 28, 220), (c + sg * 21, 221)], SPIRIT[4])
    out += fill([(c - 26, 252), (c + 26, 252), (c + 14, 282), (c, 290), (c - 14, 282)], "#1A100A")
    out += fill([(c - 20, 252), (c + 20, 252), (c, 270)], "#B8A684")  # beak
    write("turtle_spirit", out, f"0 0 {W} {H}")


def gargoyle_spirit():
    W, H = 420, 320
    c = W / 2
    rng = random.Random(93)
    out = ""
    # torn stone bat wings spread wide: finger bones, membrane of cracked stone with holes, amber seams
    for sg in (-1, 1):
        shoulder = (c + sg * 40, 130)
        tips = [(c + sg * 200, 40), (c + sg * 206, 120), (c + sg * 180, 200), (c + sg * 120, 240)]
        elbow = (c + sg * 120, 60)
        memb = [shoulder, elbow, tips[0]]
        for i in range(1, len(tips)):
            a, b = tips[i - 1], tips[i]
            mid = ((a[0] + b[0]) / 2 - sg * 18, (a[1] + b[1]) / 2 - 4)
            memb += [mid, b]
        memb += [(c + sg * 60, 210)]
        out += fill(memb, "#3A3430", ' opacity="0.92"') + fill([(shoulder[0] + (x - shoulder[0]) * 0.86, shoulder[1] + (y - shoulder[1]) * 0.86) for x, y in memb], "#5E5650")
        for t in tips:  # finger bones
            out += stroke([elbow, t], "#8A8278", 7) + stroke([elbow, t], "#B4ACA0", 3)
        out += stroke([shoulder, elbow], "#8A8278", 10) + stroke([shoulder, elbow], "#B4ACA0", 4)
        for _ in range(3):  # torn holes
            x = c + sg * rng.uniform(110, 170)
            y = rng.uniform(110, 190)
            out += fill(rock(x, y, rng.uniform(6, 12), 6, rng, 0.35), "#1A1412", ' opacity="0.85"')
        out += stroke(jagline((c + sg * 70, 150), (c + sg * 160, 110), rng, 0.25, 3), SPIRIT[3], 3)
    # body: muscular stone torso diving at the viewer, arms and claws reaching
    torso = [(c - 50, 120), (c + 50, 120), (c + 60, 190), (c + 34, 250), (c - 34, 250), (c - 60, 190)]
    out += layers(torso, ("#2A2624", "#4A4440", "#6A625C", "#8C847C"), -3)
    out += stroke(jagline((c - 30, 150), (c + 10, 230), rng, 0.25, 3), SPIRIT[3], 3.4)
    for sg in (-1, 1):
        arm = [(c + sg * 50, 150), (c + sg * 92, 220), (c + sg * 84, 270), (c + sg * 64, 266), (c + sg * 66, 226), (c + sg * 38, 182)]
        out += fill(arm, "#4A4440") + fill([(c + sg * 52, 160), (c + sg * 86, 222), (c + sg * 78, 262), (c + sg * 70, 230)], "#6A625C")
        for k in range(3):
            bx = c + sg * (64 + k * 9)
            out += fill([(bx - 3, 266), (bx + sg * 6, 300), (bx + 4, 268)], "#D8D0C4")
    # head: horns curving back, burning eyes, big fangs
    for sg in (-1, 1):
        out += fill([(c + sg * 20, 70), (c + sg * 52, 30), (c + sg * 84, 22), (c + sg * 58, 44), (c + sg * 34, 84)], "#4A4440")
        out += fill([(c + sg * 24, 68), (c + sg * 52, 36), (c + sg * 74, 28), (c + sg * 54, 46)], "#8C847C")
        out += fill([(c + sg * 38, 70), (c + sg * 62, 56), (c + sg * 46, 84)], "#6A625C")  # pointed ears
    head = blob(c, 98, 44, 16, rng, 0.08, sy=0.95)
    out += fill(head, "#4A4440") + fill(blob(c, 94, 36, 14, rng, 0.08), "#6A625C")
    for sg in (-1, 1):
        out += fill([(c + sg * 8, 84), (c + sg * 34, 78), (c + sg * 30, 94), (c + sg * 10, 96)], "#140C08")
        out += fill([(c + sg * 12, 85), (c + sg * 31, 81), (c + sg * 28, 92), (c + sg * 13, 93)], "#FF8A20")
        out += fill([(c + sg * 16, 86), (c + sg * 26, 84), (c + sg * 24, 90), (c + sg * 17, 90)], SPIRIT[4])
    out += fill([(c - 24, 108), (c + 24, 108), (c + 16, 132), (c, 140), (c - 16, 132)], "#140C08")
    for sg in (-1, 1):
        out += fill([(c + sg * 14, 108), (c + sg * 22, 108), (c + sg * 17, 128)], "#E8E0D2")
        out += fill([(c + sg * 6, 132), (c + sg * 12, 130), (c + sg * 9, 120)], "#E8E0D2")
    write("gargoyle_spirit", out, f"0 0 {W} {H}")


def main():
    boulder()
    stone_pillar()
    strata_plate()
    seismic_crack()
    quake_fissure()
    rubble()
    stone_wall()
    stone_talon()
    rock_shard()
    dust_cloud()
    quake_crystal()
    behemoth_spirit()
    turtle_spirit()
    gargoyle_spirit()
    print("quake vfx written to", ROOT)


if __name__ == "__main__":
    main()
