"""Mythical Pets, GLACIAL batch (2026-12-10): VFX sprites, assets/svg/vfx/glacial/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c):
glacier ice, ice blocks, crystals = SOLIDS: cel shaded facets (lit face, mid face, dark face, a white
sliver) with the ink #2B1D1A; cold energy, frost light, blizzard = flat tones (white core, cyan, deep
blue rim), no ink. Owner rules kept: no generic rings, no flat discs, no upright shape ending in a bulb,
no "one long spike between two short ones" (columns of uneven height, chipped slanted tops, wide bases).

  ice_pillar     A great standing cluster of glacier columns (foot at the bottom): five wide-based
                 columns of uneven height, chipped slanted tops, cold light in the cracks.
  ice_block      A giant block of glacier ice heaved out of the ground (3/4 view, foot at the bottom).
  ice_lance      Frost Lance: a faceted spear of ice pointing +X, cold glowing core.
  frost_crack    Top-down: branching cracks glowing cyan inside frosted edges.
  frozen_ground  Top-down: an irregular frozen patch, rime and a few ice plates, jagged lobes (no disc).
  ice_tomb       The Glacial freeze: a jagged tomb of crystals around a body (translucent heart).
  yeti_spirit    The Yeti's roar: a blizzard face, curled horns, gaping fanged mouth, glowing eyes.
  qilin_spirit   Eternal Winter: the qilin's head raised, branching antlers, ribbons of cold.
  wyrm_spirit    Absolute Zero / Frost Breath: an ice dragon's head, front view, jaws open.
  frost_beam     A beam of cold light from the sky striking the ground (foot at the bottom).
  blizzard_curl  A curl of blowing snow pointing +X (blizzard swirls, wing gusts).
  ice_crystals   Glacial Dominion (Frostwing Dragon): crystals of uneven height and lean driven up through the
                 sheet, the arena rim's own colours and navy ink (foot at the bottom).

Run:  python tools/gen_glacial_vfx_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "glacial")
INK = "#2B1D1A"
ICE_W = "#F4FBFF"
ICE_L = "#CDEFFF"
ICE_M = "#8FCDF0"
ICE_D = "#5A9AD6"
ICE_DD = "#3A6EAE"
DEEP = "#22447E"
CYAN = "#7FF0FF"
CORE = "#E8FFFF"
RIM = "#1E3A78"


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


def inked(pts, fill, w=3.0, extra=""):
    return path(poly(pts), fill, f' stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"{extra}')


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


def column(x0, x1, foot, height, slant, chip, rng):
    """One wide-based ice column: slightly narrower toward the top, a slanted chipped top (never a point).
    Returns (outline, lit face, dark face, top face)."""
    w = x1 - x0
    top_l = foot - height
    top_r = foot - height + slant
    inset = w * 0.12
    l_top = (x0 + inset, top_l)
    r_top = (x1 - inset, top_r)
    chip_pt = (x0 + inset + (w - 2 * inset) * (0.35 + 0.3 * rng.random()), min(top_l, top_r) - chip)
    outline = [(x0, foot), (x0 + inset * 0.4, foot - height * 0.5), l_top, chip_pt, r_top, (x1 - inset * 0.4, foot - height * 0.45), (x1, foot)]
    ridge_x = x0 + w * (0.42 + 0.1 * rng.random())
    lit = [(x0, foot), (x0 + inset * 0.4, foot - height * 0.5), l_top, chip_pt, (ridge_x, chip_pt[1] + 14), (ridge_x - 2, foot)]
    dark = [(ridge_x - 2, foot), (ridge_x, chip_pt[1] + 14), r_top, (x1 - inset * 0.4, foot - height * 0.45), (x1, foot)]
    top = [l_top, chip_pt, r_top, (ridge_x, chip_pt[1] + 14)]
    return outline, lit, dark, top, ridge_x


def ice_column_art(x0, x1, foot, height, slant, chip, rng, glow=True):
    outline, lit, dark, top, ridge = column(x0, x1, foot, height, slant, chip, rng)
    out = path(poly(outline), ICE_M)
    out += path(poly(lit), ICE_L)
    out += path(poly(dark), ICE_D)
    out += path(poly(top), ICE_W)
    # a white sliver down the lit edge, a deep band at the foot
    out += path(poly([lit[1], lit[2], (lit[2][0] + 5, lit[2][1] + 6), (lit[1][0] + 5, lit[1][1])]), "#FFFFFF", ' opacity="0.85"')
    out += path(poly([(x0, foot), (x1, foot), (x1 - 4, foot - 10), (x0 + 4, foot - 12)]), ICE_DD, ' opacity="0.7"')
    if glow:  # cold light trapped in a crack inside the column
        cx = (x0 + x1) / 2 + (rng.random() - 0.5) * 6
        pts = [(cx, foot - 8), (cx - 4, foot - height * 0.3), (cx + 3, foot - height * 0.5), (cx - 2, foot - height * 0.68)]
        out += stroke(pts, ICE_DD, 4.5) + stroke(pts, CYAN, 2.4) + stroke(pts[:3], CORE, 1.0)
    out += path(poly(outline), "none", f' stroke="{INK}" stroke-width="3.2" stroke-linejoin="round"')
    return out


# ---------------------------------------------------------------------------------------------
def ice_pillar():
    rng = random.Random(21)
    W, H = 180, 240
    foot = 228
    out = ""
    # frost on the ground at the foot: jagged rime flakes (not an ellipse)
    out += path(poly(blob(90, foot - 2, 78, 26, rng, 0.22, 0, 1.0, 0.18)), ICE_L, ' opacity="0.7"')
    # back columns first (shorter, darker), then the front ones; heights uneven, tallest off-centre
    cols = [(14, 58, 120, 12, 10), (104, 146, 150, -16, 12), (40, 96, 196, 18, 14), (82, 130, 168, -10, 10), (128, 170, 96, 8, 8)]
    for i, (x0, x1, h, sl, ch) in enumerate(cols):
        out += ice_column_art(x0, x1, foot - (6 if i < 2 else 0), h, sl, ch, rng, glow=i >= 2)
    # shards broken off at the foot
    for (x, y, s, a) in ((18, foot - 4, 12, -20), (160, foot - 2, 10, 30), (66, foot + 2, 8, 10), (112, foot + 4, 9, -12)):
        pts = [(x - s, y), (x - s * 0.3, y - s * 1.1), (x + s * 0.8, y - s * 0.5), (x + s, y)]
        out += inked(pts, ICE_M, 2.4)
        out += path(poly([pts[0], pts[1], (x, y - s * 0.2)]), ICE_W)
    write("ice_pillar", out, f"0 0 {W} {H}")


def ice_block():
    rng = random.Random(5)
    W, H = 200, 190
    foot = 176
    out = path(poly(blob(100, foot - 2, 86, 24, rng, 0.2, 0, 1.0, 0.17)), ICE_L, ' opacity="0.65"')
    # 3/4 view slab: top face (lit), front face (mid), right face (dark); chipped corners, cracks.
    top = [(34, 62), (78, 30), (150, 36), (176, 66), (130, 88), (52, 86)]
    front = [(34, 62), (52, 86), (130, 88), (134, foot - 2), (40, foot)]
    right = [(130, 88), (176, 66), (172, foot - 16), (134, foot - 2)]
    out += path(poly(front), ICE_M) + path(poly(right), ICE_D) + path(poly(top), ICE_L)
    out += path(poly([(48, 64), (82, 40), (140, 44), (128, 58), (70, 62)]), ICE_W, ' opacity="0.9"')
    out += path(poly([(40, 66), (52, 86), (56, 150), (44, 168)]), "#FFFFFF", ' opacity="0.55"')
    out += path(poly([(40, foot), (134, foot - 2), (132, foot - 20), (42, foot - 16)]), ICE_DD, ' opacity="0.6"')
    # cold glowing cracks through the block
    for pts in ([(70, 96), (84, 120), (78, 140), (92, 162)], [(118, 100), (106, 126), (114, 150)], [(150, 84), (158, 112), (150, 140)]):
        out += stroke(pts, ICE_DD, 5) + stroke(pts, CYAN, 2.6) + stroke(pts[:2], CORE, 1.1)
    for poly_ in (top, front, right):
        out += path(poly(poly_), "none", f' stroke="{INK}" stroke-width="3.4" stroke-linejoin="round"')
    # rubble of snow and ice at the foot
    for (x, y, s) in ((26, foot + 2, 10), (172, foot - 4, 9), (100, foot + 6, 8)):
        pts = [(x - s, y), (x - s * 0.2, y - s), (x + s, y - s * 0.3), (x + s * 0.6, y + 2)]
        out += inked(pts, ICE_L, 2.4)
    write("ice_block", out, f"0 0 {W} {H}")


def ice_lance():
    W, H = 240, 72
    cy = 36
    # long faceted spear: back flares into broken crystal fins, a long blade, a sharp tip (pointing +X)
    upper = [(16, cy - 6), (40, cy - 14), (70, cy - 10), (150, cy - 12), (200, cy - 8), (232, cy)]
    lower = [(232, cy), (200, cy + 8), (150, cy + 12), (70, cy + 10), (40, cy + 14), (16, cy + 6), (28, cy)]
    out = ""
    # cold glow behind (energy, flat)
    out += path(poly([(20, cy - 20), (120, cy - 22), (236, cy), (120, cy + 22), (20, cy + 20)]), CYAN, ' opacity="0.25"')
    out += path(poly(upper + lower), ICE_M)
    out += path(poly(upper + [(150, cy), (40, cy)]), ICE_L)
    out += path(poly([(40, cy - 10), (150, cy - 9), (210, cy - 4), (150, cy - 4), (60, cy - 5)]), ICE_W)
    out += path(poly([(70, cy + 4), (150, cy + 6), (200, cy + 4), (150, cy + 10), (70, cy + 8)]), ICE_D)
    out += stroke([(36, cy), (120, cy + 1), (214, cy)], ICE_DD, 4) + stroke([(36, cy), (120, cy + 1), (214, cy)], CYAN, 2.2)
    out += stroke([(60, cy), (150, cy)], CORE, 1.0)
    out += path(poly(upper + lower), "none", f' stroke="{INK}" stroke-width="3.2" stroke-linejoin="round"')
    # broken crystal fins at the back
    for sg in (-1, 1):
        fin = [(38, cy + sg * 12), (18, cy + sg * 30), (8, cy + sg * 24), (22, cy + sg * 8)]
        out += inked(fin, ICE_L, 2.8)
        fin2 = [(64, cy + sg * 10), (52, cy + sg * 26), (44, cy + sg * 20), (54, cy + sg * 8)]
        out += inked(fin2, ICE_M, 2.4)
    write("ice_lance", out, f"0 0 {W} {H}")


def frost_crack():
    """One ice fracture lying along +X: an angular main line with sharp turns and three short spurs, a pale
    frosted edge, a deep-blue bed and a thin cyan core. Rotated per use, so a few of them radiate from an impact
    (never a branching web)."""
    rng = random.Random(3)
    S = 200
    c = S / 2
    out = ""
    pts = [(12, c)]
    x = 12
    while x < 186:
        x = min(188, x + 22 + rng.random() * 16)
        pts.append((x, c + (rng.random() - 0.5) * 18))
    spurs = []
    for k in (2, 4, 6):
        if k < len(pts) - 1:
            bx, by = pts[k]
            a = (-1 if k % 4 else 1) * (0.7 + rng.random() * 0.4)
            ln = 18 + rng.random() * 16
            mid = (bx + math.cos(a) * ln * 0.5 + 3, by + math.sin(a) * ln * 0.5)
            spurs.append([(bx, by), mid, (bx + math.cos(a) * ln, by + math.sin(a) * ln)])
    for line_pts, w in [(pts, 3.0)] + [(s, 1.8) for s in spurs]:
        out += stroke(line_pts, "#D8F2FF", w + 5, ' opacity="0.55"')
        out += stroke(line_pts, DEEP, w + 1.2)
        out += stroke(line_pts, CYAN, w * 0.55)
    write("frost_crack", out, f"0 0 {S} {S}")


def frozen_ground():
    rng = random.Random(17)
    S = 240
    c = S / 2
    out = ""
    # rime: a lobed, jagged patch + islands around it (alpha so the ground shows through at the edges)
    out += path(poly(blob(c, c, 92, 40, rng, 0.28)), ICE_L, ' opacity="0.55"')
    out += path(poly(blob(c + 6, c - 4, 70, 34, rng, 0.3)), ICE_W, ' opacity="0.6"')
    for i in range(7):
        a = i / 7 * math.tau + rng.random()
        d = 96 + rng.random() * 14
        out += path(poly(blob(c + math.cos(a) * d, c + math.sin(a) * d, 9 + rng.random() * 8, 10, rng, 0.35)), ICE_L, ' opacity="0.5"')
    # ice plates (solid, thin dark-blue edges, no heavy ink: they lie flat in the frost)
    for i in range(6):
        a = i / 6 * math.tau + rng.random() * 0.6
        d = 20 + rng.random() * 46
        x, y = c + math.cos(a) * d, c + math.sin(a) * d
        r = 14 + rng.random() * 12
        pts = [(x + math.cos(a + k * math.tau / 5 + rng.random() * 0.4) * r * (0.7 + 0.4 * rng.random()),
                y + math.sin(a + k * math.tau / 5 + rng.random() * 0.4) * r * (0.7 + 0.4 * rng.random())) for k in range(5)]
        out += path(poly(pts), ICE_M, f' stroke="{ICE_DD}" stroke-width="2" stroke-linejoin="round" opacity="0.9"')
        out += path(poly(pts[:3] + [(x, y)]), ICE_W, ' opacity="0.7"')
    # hairline cracks of cold light between the plates
    for i in range(5):
        a = rng.random() * math.tau
        pts = [(c + math.cos(a) * 10, c + math.sin(a) * 10)]
        for k in range(4):
            a += (rng.random() - 0.5) * 0.8
            pts.append((pts[-1][0] + math.cos(a) * 18, pts[-1][1] + math.sin(a) * 18))
        out += stroke(pts, ICE_DD, 3.2, ' opacity="0.8"') + stroke(pts, CYAN, 1.4)
    write("frozen_ground", out, f"0 0 {S} {S}")


def ice_tomb():
    """The Glacial freeze: a block of glacier ice encasing the body (the body shows through the faceted, pale
    translucent mass), inked outline, a few crystal clusters jutting from the top and one side (never a ring)."""
    rng = random.Random(9)
    S = 200
    c = S / 2
    out = ""
    # the block: an irregular faceted mass (flat cuts, not a circle), a little wider than tall
    outline = [(c - 70, c + 34), (c - 78, c - 4), (c - 58, c - 46), (c - 14, c - 62), (c + 34, c - 56), (c + 72, c - 24),
               (c + 76, c + 20), (c + 50, c + 56), (c + 2, c + 66), (c - 44, c + 60)]
    out += path(poly(outline), ICE_L, ' opacity="0.85"')
    # facets: lit planes toward the top-left, darker toward the bottom-right, all translucent
    core = (c - 6, c - 4)
    tones = [ICE_W, ICE_W, ICE_L, ICE_L, ICE_M, ICE_M, ICE_D, ICE_D, ICE_M, ICE_L]
    alphas = [0.8, 0.75, 0.7, 0.65, 0.65, 0.7, 0.75, 0.75, 0.65, 0.7]
    for i in range(len(outline)):
        a, b = outline[i], outline[(i + 1) % len(outline)]
        mid = ((a[0] + b[0]) / 2 * 0.55 + core[0] * 0.45, (a[1] + b[1]) / 2 * 0.55 + core[1] * 0.45)
        out += path(poly([a, b, mid]), tones[i], f' opacity="{alphas[i]}"')
    # facet edges (thin, pale) and the ink outline
    for i in range(0, len(outline), 2):
        a = outline[i]
        out += stroke([a, (a[0] * 0.5 + core[0] * 0.5, a[1] * 0.5 + core[1] * 0.5)], ICE_W, 1.6, ' opacity="0.8"')
    out += path(poly(outline), "none", f' stroke="{INK}" stroke-width="3" stroke-linejoin="round"')
    # crystal clusters breaking out of the top and the right side, uneven heights, chipped slanted tops
    for (bx, by, ang, hs) in ((c - 30, c - 54, -100, (34, 22, 26)), (c + 26, c - 52, -70, (24, 38, 18)), (c + 70, c + 4, -10, (22, 30))):
        for j, h in enumerate(hs):
            a = math.radians(ang + (j - (len(hs) - 1) / 2) * 26)
            w = 9 + 3 * (j % 2)
            dx, dy = math.cos(a), math.sin(a)
            nx, ny = -dy, dx
            base = (bx + nx * (j - 1) * 8, by + ny * (j - 1) * 8)
            p0 = (base[0] + nx * w, base[1] + ny * w)
            p1 = (base[0] - nx * w, base[1] - ny * w)
            t0 = (base[0] + dx * h + nx * w * 0.5, base[1] + dy * h + ny * w * 0.5)
            t1 = (base[0] + dx * (h - 7) - nx * w * 0.5, base[1] + dy * (h - 7) - ny * w * 0.5)
            mid = ((t0[0] + t1[0]) / 2, (t0[1] + t1[1]) / 2)
            out += path(poly([p0, t0, t1, p1]), ICE_M)
            out += path(poly([p0, t0, mid, base]), ICE_L)
            out += path(poly([p0, t0, t1, p1]), "none", f' stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"')
    # cold light in two seams inside the ice
    for pts in ([(c - 44, c - 12), (c - 16, c + 2), (c + 20, c - 10)], [(c - 20, c + 34), (c + 8, c + 18), (c + 40, c + 30)]):
        out += stroke(pts, CYAN, 2.2, ' opacity="0.75"') + stroke(pts, CORE, 0.9)
    write("ice_tomb", out, f"0 0 {S} {S}")


def spirit_layers(pts, rng=None):
    """Energy shape in flat tones: deep rim, blue, pale, white core (no ink)."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)

    def sc(k, dy=0.0):
        return [(cx + (x - cx) * k, cy + (y - cy) * k + dy) for x, y in pts]
    return (path(poly(pts), RIM, ' opacity="0.9"') + path(poly(sc(0.9, -2)), ICE_D) + path(poly(sc(0.76, -4)), ICE_M)
            + path(poly(sc(0.58, -6)), ICE_L))


def yeti_spirit():
    S = 260
    c = S / 2
    out = ""
    # shaggy head: a ragged outline of fur tufts (blizzard), front view
    fur = []
    for i in range(34):
        a = i / 34 * math.tau
        r = 96 + (14 if i % 2 else 0) + 6 * math.sin(a * 3)
        fur.append((c + math.cos(a) * r * 1.05, c + 6 + math.sin(a) * r * 0.92))
    out += spirit_layers(fur)
    # curled horns (energy, darker blue)
    for sg in (-1, 1):
        pts = []
        for i in range(22):
            t = i / 21
            a = math.pi + t * 4.0  # from the skull up, out and round (mirrored for the left horn)
            r = 40 - 18 * t
            hx = c + sg * (70 + math.cos(a) * r)
            hy = c - 62 + math.sin(a) * r
            pts.append((hx, hy))
        out += stroke(pts, RIM, 22) + stroke(pts, ICE_DD, 16) + stroke(pts[:14], ICE_M, 7)
    # brow and face mask
    out += path(poly([(c - 70, c - 26), (c - 20, c - 4), (c, c - 12), (c + 20, c - 4), (c + 70, c - 26), (c + 52, c - 44), (c, c - 30), (c - 52, c - 44)]), ICE_DD)
    # glowing eyes under the brow
    for sg in (-1, 1):
        eye = [(c + sg * 22, c - 6), (c + sg * 54, c - 20), (c + sg * 50, c - 6), (c + sg * 28, c + 2)]
        out += path(poly(eye), DEEP) + path(poly([(c + sg * 28, c - 6), (c + sg * 50, c - 16), (c + sg * 46, c - 7)]), CYAN)
        out += path(poly([(c + sg * 34, c - 7), (c + sg * 44, c - 12), (c + sg * 42, c - 7)]), CORE)
    # gaping mouth with fangs
    mouth = [(c - 52, c + 24), (c - 30, c + 16), (c, c + 22), (c + 30, c + 16), (c + 52, c + 24), (c + 36, c + 78), (c, c + 92), (c - 36, c + 78)]
    out += path(poly(mouth), DEEP)
    out += path(poly([(c - 30, c + 52), (c, c + 40), (c + 30, c + 52), (c + 24, c + 76), (c, c + 84), (c - 24, c + 76)]), "#0E2048")
    for x, top in ((-40, True), (-18, True), (18, True), (40, True), (-28, False), (28, False)):
        if top:
            out += path(poly([(c + x - 7, c + 20), (c + x + 7, c + 20), (c + x, c + 44)]), CORE)
        else:
            out += path(poly([(c + x - 7, c + 82), (c + x + 7, c + 80), (c + x, c + 60)]), CORE)
    out += path(poly([(c - 22, c + 64), (c, c + 54), (c + 22, c + 64), (c, c + 76)]), CYAN, ' opacity="0.6"')
    write("yeti_spirit", out, f"0 0 {S} {S}")


def qilin_spirit():
    S = 260
    c = S / 2
    out = ""
    # mane: ribbons of cold flowing out behind the head (energy)
    rng = random.Random(4)
    for i in range(9):
        a = math.radians(110 + i * 18)
        pts = [(c + math.cos(a) * 30, c + 30 + math.sin(a) * 30)]
        for k in range(5):
            a += 0.18 * math.sin(i + k)
            pts.append((pts[-1][0] + math.cos(a) * 18, pts[-1][1] + math.sin(a) * 18 - 4))
        out += stroke(pts, RIM, 15, ' opacity="0.8"') + stroke(pts, ICE_D, 10) + stroke(pts[:4], ICE_L, 4)
    # antlers: branching, raised (wide forks, no single long spike between short ones)
    for sg in (-1, 1):
        trunk = [(c + sg * 20, c - 40), (c + sg * 30, c - 78), (c + sg * 46, c - 108), (c + sg * 70, c - 122)]
        forks = [[trunk[1], (c + sg * 52, c - 84), (c + sg * 64, c - 92)],
                 [trunk[2], (c + sg * 34, c - 128), (c + sg * 30, c - 140)],
                 [trunk[2], (c + sg * 62, c - 100), (c + sg * 86, c - 104)]]
        for br in [trunk] + forks:
            out += stroke(br, RIM, 13) + stroke(br, ICE_M, 8) + stroke(br, CORE, 2.4)
    # head (3/4 front): long muzzle, proud, fierce brow
    head = [(c - 40, c - 30), (c - 18, c - 54), (c + 18, c - 54), (c + 40, c - 30), (c + 34, c + 10), (c + 20, c + 54), (c, c + 70),
            (c - 20, c + 54), (c - 34, c + 10)]
    out += spirit_layers(head)
    for sg in (-1, 1):
        out += path(poly([(c + sg * 10, c - 18), (c + sg * 36, c - 30), (c + sg * 32, c - 18), (c + sg * 14, c - 10)]), DEEP)
        out += path(poly([(c + sg * 14, c - 18), (c + sg * 32, c - 26), (c + sg * 28, c - 18)]), CYAN)
        out += path(poly([(c + sg * 4, c - 26), (c + sg * 40, c - 40), (c + sg * 38, c - 32), (c + sg * 8, c - 20)]), RIM)  # brow
    out += path(poly([(c - 12, c + 50), (c, c + 46), (c + 12, c + 50), (c, c + 64)]), DEEP)
    # the horn of frost in the middle of the brow (raised, glowing): short and broad, a chipped top
    out += path(poly([(c - 10, c - 50), (c - 6, c - 96), (c + 4, c - 104), (c + 10, c - 50)]), CYAN)
    out += path(poly([(c - 4, c - 54), (c - 2, c - 92), (c + 4, c - 96), (c + 4, c - 54)]), CORE)
    write("qilin_spirit", out, f"0 0 {S} {S}")


def wyrm_spirit():
    S = 280
    c = S / 2
    out = ""
    # crown of ice spikes round the skull (wide-based, uneven)
    rng = random.Random(8)
    for i in range(9):
        a = math.radians(-160 + i * 17.5)
        h = 44 + rng.random() * 36 + (10 if i in (2, 6) else 0)
        base = (c + math.cos(a) * 66, c - 10 + math.sin(a) * 56)
        nx, ny = -math.sin(a), math.cos(a)
        pts = [(base[0] + nx * 12, base[1] + ny * 12), (base[0] + math.cos(a) * h + nx * 5, base[1] + math.sin(a) * h + ny * 5),
               (base[0] + math.cos(a) * (h - 8) - nx * 6, base[1] + math.sin(a) * (h - 8) - ny * 6), (base[0] - nx * 12, base[1] - ny * 12)]
        out += path(poly(pts), RIM) + path(poly([pts[0], pts[1], base]), ICE_M)
    # skull: wide brow, long jaws hanging open
    skull = [(c - 70, c - 30), (c - 40, c - 66), (c + 40, c - 66), (c + 70, c - 30), (c + 60, c + 10), (c + 30, c + 20), (c - 30, c + 20),
             (c - 60, c + 10)]
    out += spirit_layers(skull)
    jaw = [(c - 54, c + 10), (c + 54, c + 10), (c + 44, c + 90), (c, c + 112), (c - 44, c + 90)]
    out += path(poly(jaw), RIM, ' opacity="0.9"') + path(poly([(x, y - 3) for x, y in jaw[:2]] + [(c + 36, c + 84), (c, c + 102), (c - 36, c + 84)]), ICE_D)
    # the throat glowing with gathering cold (energy core)
    out += path(poly([(c - 34, c + 22), (c + 34, c + 22), (c + 24, c + 80), (c, c + 94), (c - 24, c + 80)]), "#0E2048")
    out += path(poly(blob(c, c + 54, 22, 16, rng, 0.2)), CYAN) + path(poly(blob(c, c + 54, 11, 12, rng, 0.2)), CORE)
    for x in (-40, -24, 24, 40):
        out += path(poly([(c + x - 6, c + 14), (c + x + 6, c + 14), (c + x, c + 38)]), CORE)
        out += path(poly([(c + x * 0.8 - 6, c + 92), (c + x * 0.8 + 6, c + 90), (c + x * 0.8, c + 70)]), CORE)
    # eyes: glowing cyan under heavy brow plates
    for sg in (-1, 1):
        out += path(poly([(c + sg * 18, c - 24), (c + sg * 56, c - 40), (c + sg * 52, c - 22), (c + sg * 24, c - 14)]), DEEP)
        out += path(poly([(c + sg * 24, c - 22), (c + sg * 50, c - 34), (c + sg * 46, c - 22)]), CYAN)
        out += path(poly([(c + sg * 32, c - 24), (c + sg * 44, c - 30), (c + sg * 42, c - 24)]), CORE)
        out += path(poly([(c + sg * 8, c - 36), (c + sg * 62, c - 56), (c + sg * 60, c - 44), (c + sg * 12, c - 28)]), RIM)
    write("wyrm_spirit", out, f"0 0 {S} {S}")


def frost_beam():
    W, H = 140, 320
    cx, foot = 70, 300
    out = ""
    # the column of cold light: layers of decreasing width, fading toward the top edge (no tip, no bulb)
    for w, col, op in ((60, RIM, 0.55), (48, ICE_D, 0.75), (34, ICE_M, 0.85), (22, CYAN, 0.95), (10, CORE, 1.0)):
        for k in range(6):  # stacked bands fade out toward the sky
            y0 = foot - 6 - k * 50
            y1 = y0 - 52
            o = op * (1.0 - k * 0.15)
            ww = w * (1.0 - 0.05 * k)
            out += path(poly([(cx - ww / 2, y0), (cx - ww / 2 + 2, y1), (cx + ww / 2 - 2, y1), (cx + ww / 2, y0)]), col, f' opacity="{o:.2f}"')
    # the strike on the ground: a burst of light spikes (flat, uneven) and frost flaring out
    rng = random.Random(2)
    burst = []
    for i in range(18):
        a = i / 18 * math.tau
        r = (58 if i % 2 == 0 else 26) * (0.8 + 0.4 * rng.random())
        burst.append((cx + math.cos(a) * r, foot - 8 + math.sin(a) * r * 0.32))
    out += path(poly(burst), ICE_M, ' opacity="0.8"')
    out += path(poly([(cx + (x - cx) * 0.6, foot - 8 + (y - foot + 8) * 0.6) for x, y in burst]), CYAN)
    out += path(poly(blob(cx, foot - 8, 14, 12, rng, 0.2, 0, 1.0, 0.5)), CORE)
    write("frost_beam", out, f"0 0 {W} {H}")


def blizzard_curl():
    W, H = 220, 120
    rng = random.Random(6)
    out = ""
    # a ribbon of blowing snow curling up at the head (+X), thinning toward the tail
    pts = []
    for i in range(30):
        t = i / 29
        x = 12 + t * 170
        y = 70 + math.sin(t * 3.2) * 14 - (t ** 3) * 10
        pts.append((x, y))
    a = 0.0
    for k in range(14):  # the curl
        a += 0.42
        pts.append((182 + math.sin(a) * (26 - k * 1.4), 58 - math.cos(a) * (26 - k * 1.4) + 4))
    for w, col, op in ((16, ICE_M, 0.35), (10, ICE_L, 0.6), (5, "#FFFFFF", 0.85)):
        out += stroke(pts, col, w, f' opacity="{op}"')
    out += stroke([(p[0], p[1] + 12) for p in pts[4:26]], ICE_L, 4, ' opacity="0.45"')
    for i in range(22):  # snow flecks streaming along
        x = 20 + rng.random() * 190
        y = 40 + rng.random() * 56
        r = 1.6 + rng.random() * 2.6
        out += path(poly(blob(x, y, r, 8, rng, 0.2)), "#FFFFFF", f' opacity="{0.6 + 0.4 * rng.random():.2f}"')
    write("blizzard_curl", out, f"0 0 {W} {H}")


def ice_crystals():
    """Glacial Dominion (Frostwing Dragon, 2026-12-25): a clump of crystals driven up through the ice, in the arena's own colours."""
    W, H, cx, foot = 260, 230, 128, 208
    INK2, WHITE2, LIGHT, MID, DARK = "#1B2C4A", "#F4FCFF", "#BDEBFC", "#7CCBF2", "#3F8FD0"
    out = ""
    # broken plates of the sheet, pushed up round the foot
    for pts in ([(26, 212), (52, 192), (96, 196), (88, 218)], [(236, 210), (206, 190), (164, 197), (174, 219)], [(92, 222), (116, 204), (156, 208), (148, 226)]):
        out += path(poly(pts), MID, f' stroke="{INK2}" stroke-width="4" stroke-linejoin="round"')
        out += path(poly([pts[0], pts[1], pts[2]]), LIGHT)
    # x, lean (degrees), width, length; the far ones first, no two alike, the tallest off the middle
    for x, lean, w, L in ((-32, -24, 32, 132), (46, 25, 34, 120), (8, 9, 40, 168), (-12, -7, 46, 200), (-56, -47, 26, 84), (64, 45, 28, 92), (28, 16, 30, 96), (-34, -18, 24, 66)):
        c, n = math.cos(math.radians(lean)), math.sin(math.radians(lean))
        def at(u, v):
            px, py = u * w, -v * L
            return (cx + x + px * c - py * n, foot + px * n + py * c)
        shoulder, tip, back, ridge, foot_ridge = at(-0.54, 0.74), at(-0.08, 1.0), at(0.50, 0.82), at(0.04, 0.68), at(0.04, 0)
        body = [at(-0.42, 0), shoulder, tip, back, at(0.42, 0)]
        out += path(poly(body), MID, f' stroke="{INK2}" stroke-width="6" stroke-linejoin="round"')
        out += path(poly([body[0], shoulder, ridge, foot_ridge]), LIGHT)
        out += path(poly([foot_ridge, ridge, back, body[4]]), DARK)
        out += path(poly([shoulder, tip, ridge]), WHITE2)
        out += stroke([at(-0.26, 0.22), at(-0.31, 0.56)], WHITE2, 3.0, ' opacity="0.9"')
    write("ice_crystals", out, f"0 0 {W} {H}")


def main():
    ice_pillar()
    ice_block()
    ice_lance()
    frost_crack()
    frozen_ground()
    ice_tomb()
    yeti_spirit()
    qilin_spirit()
    wyrm_spirit()
    frost_beam()
    blizzard_curl()
    ice_crystals()
    print("glacial vfx written to", ROOT)


if __name__ == "__main__":
    main()
