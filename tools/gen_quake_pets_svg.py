"""Mythical Pets, QUAKE batch (2026-12-11): rigs of the Behemoth, the World Turtle and the Gargoyle.

Same rig format as every pet (see gen_mythic_pets_svg.py, whose geometry helpers this reuses):
assets/svg/pets/<id>/a/<part>.svg, pet-centred, facing +X, +Y = the pet's right, data-units 4
(art radius 30 = 120 units), pivots in pet space, shading clipped to the silhouette, one ink outline
(#2B1D1A) drawn last. Only the left ear / eye / wing is authored; the game mirrors the right one.

The owner gave one reference image per pet (2026-12-11, "ĐỢT 4 – QUAKE") and asked to follow them:
  Behemoth      a colossal mammoth-like beast: shaggy brown mane and fur, slate stone armour over the brow,
                shoulders and back with teal mineral crystals and gold trim, vast ivory tusks, horns curving
                back from the brow, rock spikes along the spine and shoulders, glowing earth-gold eyes.
  World Turtle  a giant turtle carrying a mountain: a shell of layered strata plates with moss, small trees,
                rock peaks and teal crystals, amber light in the cracks; legs like stone pillars; a horned,
                spiked, fierce head (not gentle, not sluggish).
  Gargoyle      a demon of stone: muscular grey body, two great torn bat wings of stone, curved horns, sharp
                claws, a long spiked tail, cracked ancient armour plates with orange-yellow light in the cracks,
                big fangs, burning eyes.

Stone, armour, fur, horns, tusks, claws and crystals are solids (cel shaded with ink); the seismic light in
the cracks is a flat glowing seam without ink.

Run:  python tools/gen_quake_pets_svg.py </dev/null
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mythic_pets_svg import (INK, catmull, d_of, fill, line, mirror, part, plain, scale_about, tf, write)  # noqa: E402
from gen_tidal_pets_svg import bone_spike, glow_eyes, hooked  # noqa: E402

# seismic light (energy, no ink)
GL_D = "#7A3A10"
GL = "#FF9A2E"
GL_C = "#FFE2A0"

# Behemoth: brown fur, slate armour, teal crystal, gold trim, ivory
FUR = "#6A4428"
FUR_D = "#4A2E1A"
FUR_DD = "#301C10"
FUR_L = "#8A5E36"
FUR_H = "#AC7C48"
SL = "#56646A"
SL_D = "#3A464C"
SL_L = "#74848A"
SL_H = "#9AAAAE"
GOLD = "#E2B246"
GOLD_D = "#9A7022"
TEAL = "#2E9A94"
TEAL_D = "#1E625E"
TEAL_L = "#62D2C2"
TEAL_H = "#B4F4E6"
IV = "#E6D8B6"
IV_D = "#B8A47E"
IV_L = "#F8F0DA"

# World Turtle: stone shell and skin, strata, moss, trees
ST = "#6E665A"
ST_D = "#4C463C"
ST_DD = "#34302A"
ST_L = "#8E8676"
ST_H = "#B0A894"
STRATA = ("#5A4636", "#7A5E44", "#9A7A56", "#6E6A5C", "#B49470")
MOSS = "#5E7A36"
MOSS_D = "#3E5624"
MOSS_L = "#86A24A"
LEAF = "#4E7A34"
LEAF_D = "#335422"
LEAF_L = "#76A44A"
SKIN = "#5C5646"
SKIN_D = "#3E3A2E"
SKIN_L = "#7C7660"
SKIN_H = "#9C9478"

# Gargoyle: grey stone
GR = "#6C6864"
GR_D = "#4A4744"
GR_DD = "#32302E"
GR_L = "#8C8882"
GR_H = "#AEA9A2"
CLAW = "#D8D0C2"


def seam(pts, w=1.0):
    """Seismic light in a crack (flat, no ink): dark bed, amber, hot core."""
    return line(pts, GL_D, 6.4 * w) + line(pts, GL, 3.6 * w) + line(pts, GL_C, 1.3 * w)


def rock_spike(a, b, tip, color=SL, light=SL_H, w=3.0):
    mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    s = f'  <path d="{d_of([a, tip, b])}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'
    s += f'  <path d="{d_of([a, tip, mid])}" fill="{light}" opacity="0.7"/>\n'
    return s


def crystal(x, y, ang, s, w=2.4):
    """A teal mineral crystal (inked) pointing along `ang` degrees."""
    body = tf([(0, -4), (10, -4), (16, 0), (10, 4), (0, 4)], x, y, s, ang)
    lit = tf([(1, -3), (10, -3), (15, 0), (1, 0)], x, y, s, ang)
    return (f'  <path d="{d_of(body)}" fill="{TEAL}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'
            f'  <path d="{d_of(lit)}" fill="{TEAL_L}"/>\n'
            f'  <path d="{d_of(tf([(3, -2), (9, -2), (12, -0.5)], x, y, s, ang))}" fill="{TEAL_H}"/>\n')


def shaggy(pts, every=2, out=8.0):
    """Turn an outline into shaggy fur: a tuft between every `every` points."""
    res = []
    m = len(pts)
    cx = sum(x for x, _ in pts) / m
    cy = sum(y for _, y in pts) / m
    for i, (x, y) in enumerate(pts):
        res.append((x, y))
        if i % every == 0:
            nx_, ny_ = pts[(i + 1) % m]
            mx, my = (x + nx_) / 2, (y + ny_) / 2
            dx, dy = mx - cx, my - cy
            ln = math.hypot(dx, dy) or 1
            res.append((mx + dx / ln * out - 4, my + dy / ln * out))
    return res


def bounds(pts, pad=10):
    xs = [x for x, _ in pts]
    ys = [y for _, y in pts]
    return f"{min(xs) - pad:.0f} {min(ys) - pad:.0f} {max(xs) - min(xs) + 2 * pad:.0f} {max(ys) - min(ys) + 2 * pad:.0f}"


# =============================================================================================
# BEHEMOTH - the walking mountain
# =============================================================================================
def behemoth():
    sp = "behemoth"
    # --- body: a vast barrel of shaggy brown fur, slate armour plates over the shoulders and back
    pts = [(74, 0), (66, -40), (40, -62), (0, -64), (-44, -60), (-84, -50), (-110, -26), (-118, 0)]
    sil = shaggy(catmull(pts + mirror(pts[1:-1])[::-1], True, 4), 2, 9)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(66, sg * 30), (40, sg * 62), (-40, sg * 62), (-110, sg * 30), (-80, sg * 40), (-20, sg * 44), (40, sg * 44)]), FUR_D)
        for k in range(7):  # fur strands on the flanks
            x = 50 - k * 22
            shade += line([(x, sg * 44), (x - 8, sg * 54), (x - 14, sg * 60)], FUR_DD, 2.2, ' opacity="0.7"')
    shade += fill(catmull([(60, 0), (30, -20), (-60, -18), (-104, 0), (-60, 18), (30, 20)]), FUR_L, ' opacity="0.7"')
    # armour: shoulder pauldrons and a saddle of slate plates with gold trim and crystals
    for sg in (-1, 1):
        pl = catmull([(56, sg * 8), (40, sg * 46), (8, sg * 52), (-6, sg * 30), (6, sg * 10)], True, 3)
        shade += fill(pl, SL) + fill(scale_about(pl, 0.7, sg), SL_L) + line(pl[:len(pl) // 2 + 2], GOLD, 3.2)
        shade += line(pl, INK, 2.4)
        hp = catmull([(-40, sg * 6), (-52, sg * 44), (-84, sg * 40), (-92, sg * 12)], True, 3)
        shade += fill(hp, SL_D) + fill(scale_about(hp, 0.66, sg), SL) + line(hp, INK, 2.2)
        shade += seam([(30, sg * 20), (22, sg * 34), (12, sg * 38)], 0.7)
    for x in (30, -10, -50, -86):  # the plated spine
        shade += fill([(x + 16, 0), (x + 4, -16), (x - 16, -12), (x - 20, 0), (x - 16, 12), (x + 4, 16)], SL_L) + line([(x + 16, 0), (x + 4, -16), (x - 16, -12), (x - 20, 0), (x - 16, 12), (x + 4, 16), (x + 16, 0)], INK, 2.2)
        shade += line([(x + 12, -2), (x - 14, -2)], GOLD, 2.0)
    write(sp, "body", part("-136 -82 224 164", "0 0", "ELYMON Behemoth - vast barrel of shaggy brown fur, slate armour plates with gold trim on the shoulders, haunches and spine.",
                           d_of(sil), FUR, shade, 12))
    # --- back: rock spikes along the spine and up from the shoulders, teal crystals between them
    back = ""
    for i, (x, h) in enumerate(((40, 30), (14, 38), (-14, 34), (-42, 36), (-70, 28), (-94, 22))):
        back += rock_spike((x + 9, -5), (x - 9, -5), (x - 12, -5 - h), SL, SL_H) + rock_spike((x + 9, 5), (x - 9, 5), (x - 12, 5 + h), SL, SL_H)
    for sg in (-1, 1):
        back += rock_spike((42, sg * 30), (26, sg * 36), (30, sg * 62), SL_D, SL_L)
        back += rock_spike((24, sg * 40), (10, sg * 44), (8, sg * 66), SL_D, SL_L)
        back += crystal(-26, sg * 22, sg * 70 + 180, 1.1) + crystal(4, sg * 18, sg * 60 + 180, 0.9)
    back += seam([(30, 0), (0, 3), (-30, -2), (-60, 2), (-90, 0)], 0.6)
    write(sp, "back", plain("-120 -84 184 168", "0 0", "Behemoth - rock spikes along the spine and shoulders, teal crystals, seismic light down the back.", back))
    # --- head: a massive domed skull under a slate brow plate (teal crystal, gold trim), shaggy cheeks,
    # the trunk hanging forward between vast curved tusks
    hp = [(0, 0), (4, -34), (22, -50), (48, -52), (72, -40), (88, -22), (96, -10), (98, 0)]
    hsil = shaggy(catmull(hp + mirror(hp[1:-1])[::-1], True, 4), 3, 7)
    hsh = fill(catmull([(6, -30), (40, -46), (70, -34), (40, -20)]), FUR_L) + fill(mirror(catmull([(6, -30), (40, -46), (70, -34), (40, -20)])), FUR_D)
    brow = catmull([(18, 0), (24, -30), (50, -40), (78, -26), (84, 0), (78, 26), (50, 40), (24, 30)], True, 3)
    hsh += fill(brow, SL) + fill(scale_about(brow, 0.72), SL_L) + fill(scale_about(brow, 0.4), SL_H, ' opacity="0.6"')
    hsh += line(brow + [brow[0]], GOLD, 3.4) + line(brow + [brow[0]], INK, 1.6)
    hsh += crystal(40, 0, 0, 1.5)
    hsh += fill(catmull([(80, -12), (100, -10), (106, 0), (100, 10), (80, 12)]), FUR_D)  # the trunk root
    after = ""
    # the trunk: hanging forward and curling (inked, ringed)
    trunk = catmull([(84, -9), (112, -8), (132, -4), (140, 4), (134, 12), (122, 8), (108, 9), (84, 9)], True, 4)
    after += f'  <path d="{d_of(trunk)}" fill="{FUR_D}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    for x in (96, 108, 120):
        after += f'  <path d="{d_of([(x, -7), (x + 2, 8)], False)}" fill="none" stroke="{FUR_DD}" stroke-width="1.8"/>\n'
    # the tusks: vast ivory sweeps forward and out, capped with stone bands
    for sg in (-1, 1):
        tusk = catmull([(70, sg * 16), (104, sg * 30), (140, sg * 40), (170, sg * 34), (186, sg * 18), (172, sg * 26), (140, sg * 30), (104, sg * 22), (74, sg * 8)], True, 4)
        after += f'  <path d="{d_of(tusk)}" fill="{IV}" stroke="{INK}" stroke-width="3.4" stroke-linejoin="round"/>\n'
        after += f'  <path d="{d_of([(80, sg * 14), (110, sg * 27), (146, sg * 35), (176, sg * 28)], False)}" fill="none" stroke="{IV_L}" stroke-width="3"/>\n'
        after += f'  <path d="{d_of([(80, sg * 10), (110, sg * 22), (146, sg * 29)], False)}" fill="none" stroke="{IV_D}" stroke-width="2"/>\n'
        band = [(118, sg * 25), (126, sg * 27), (124, sg * 39), (116, sg * 37)]
        after += f'  <path d="{d_of(band)}" fill="{SL}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    write(sp, "head", part("-30 -72 230 144", "18 0", "Behemoth - massive domed head, slate brow plate with gold trim and a teal crystal, shaggy cheeks, trunk, vast ivory tusks.",
                           d_of(hsil), FUR, hsh, 11, after))
    glow_eyes(sp, 70, -30, 8.5, 22, "Behemoth -", SL_D, "#FFC23A", "#E07A10", "#FFF0B0", "#4A2400")
    # --- crest: the horns curving back from the brow (static)
    crest = ""
    for sg in (-1, 1):
        crest += hooked((44, sg * 34), sg * 150 if sg > 0 else -150, 92, 23, SL_D, sg * 34, 3.4)
        crest += f'  <path d="{d_of([(40, sg * 36), (16, sg * 58)], False)}" fill="none" stroke="{GOLD}" stroke-width="2.4"/>\n'
    write(sp, "crest", plain("-80 -130 160 260", "18 0", "Behemoth - horns of slate curving back from the brow, gold-ringed at the root.", crest))
    # --- ear: a shaggy fur ear flat against the head
    esil = catmull([(36, -40), (24, -58), (6, -66), (-4, -58), (6, -46), (24, -38)], True, 3)
    esh = fill(catmull([(30, -44), (16, -58), (4, -60), (14, -48)]), FUR_D)
    write(sp, "ear", part("-14 -80 64 56", "30 -40", "Behemoth - shaggy brown ear laid flat.", d_of(shaggy(esil, 2, 5)), FUR, esh, 6))
    # --- paw: a great round foot like a pillar: armoured greave with gold trim, stone toenails
    pb = catmull([(-22, 0), (-18, -18), (0, -24), (18, -18), (24, 0), (18, 18), (0, 24), (-18, 18)], True, 4)
    psh = fill(catmull([(-16, -12), (0, -18), (14, -12), (0, -4)]), FUR_L)
    psh += fill(catmull([(-22, -12), (-8, -14), (-6, 14), (-22, 12)]), SL) + line([(-8, -14), (-6, 14)], GOLD, 2.4)
    pafter = ""
    for a in (-50, -18, 18, 50):
        r = math.radians(a)
        cx, cy = math.cos(r) * 22, math.sin(r) * 22
        nail = tf([(-4, -6), (6, -5), (8, 0), (6, 5), (-4, 6)], cx, cy, 1.0, a)
        pafter += f'  <path d="{d_of(nail)}" fill="{SL_H}" stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    write(sp, "paw", part("-32 -34 66 68", "0 0", "Behemoth - a great pillar foot, slate greave with gold trim, stone toenails.", d_of(pb), FUR_D, psh, 8, pafter))
    # --- tail: short, thick, a shaggy tuft and a stone band
    top, bot = [], []
    for i in range(8):
        t = i / 7
        x = -104 - t * 70
        w = 10 * (1 - t) + 5
        top.append((x, -w))
        bot.append((x, w))
    tsil = top + [(-182, -12), (-196, -4), (-190, 0), (-198, 6), (-182, 12)] + bot[::-1]
    tsh = fill([(-104, -3), (-176, -2), (-176, 2), (-104, 3)], FUR_L, ' opacity="0.7"')
    tsh += fill([(-170, -14), (-200, -8), (-200, 8), (-170, 14)], FUR_DD)
    tsh += fill([(-130, -10), (-120, -10), (-120, 10), (-130, 10)], SL)
    write(sp, "tail", part("-212 -30 118 60", "-104 0", "Behemoth - short thick tail, shaggy tuft, slate band.", d_of(tsil), FUR, tsh, 7))


# =============================================================================================
# WORLD TURTLE - the mountain that walks
# =============================================================================================
def tree(x, y, r):
    """A tree from above: a round canopy (inked), lit top, darker underside."""
    can = catmull([(x + math.cos(a) * r * (1 + 0.12 * math.sin(3 * a + x)), y + math.sin(a) * r * (1 + 0.12 * math.sin(3 * a + x))) for a in
                   (i / 9 * math.tau for i in range(9))], True, 3)
    s = f'  <path d="{d_of([(px + 3, py + 4) for px, py in can])}" fill="#1E2A14" opacity="0.5"/>\n'
    s += f'  <path d="{d_of(can)}" fill="{LEAF}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
    s += f'  <path d="{d_of(scale_about(can, 0.6, 1))}" fill="{LEAF_L}"/>\n'
    s += f'  <path d="{d_of([(px, py + r * 0.3) for px, py in scale_about(can, 0.5, -1)])}" fill="{LEAF_D}" opacity="0.6"/>\n'
    return s


def world_turtle():
    sp = "world_turtle"
    # --- body: the shell from above - a broad dome with a jagged spiked rim, plates of layered strata
    ring = []
    n = 34
    for i in range(n):
        a = i / n * math.tau
        rx, ry = 104, 76
        r = 1.0 + (0.1 if i % 2 == 0 else -0.02)
        ring.append((-14 + math.cos(a) * rx * r, math.sin(a) * ry * r))
    shade = ""
    # rim plates (the marginal scutes) darker
    shade += fill(catmull([(-14 + math.cos(a) * 92, math.sin(a) * 66) for a in (i / 14 * math.tau for i in range(14))], True, 3), ST_D)
    # central scutes: irregular strata plates, each with its own bands
    plates = [(-14, 0, 30), (24, -24, 24), (24, 24, 24), (-52, -28, 26), (-52, 28, 26), (-14, -48, 20), (-14, 48, 20), (50, 0, 20), (-80, 0, 22)]
    for k, (px, py, r) in enumerate(plates):
        pl = catmull([(px + math.cos(a) * r * (1.05 if j % 2 else 0.92), py + math.sin(a) * r * 0.9) for j, a in enumerate(i / 6 * math.tau + 0.3 * k for i in range(6))], True, 2)
        shade += fill(pl, STRATA[k % len(STRATA)])
        for b in range(3):  # strata bands
            yy = py - r * 0.5 + b * r * 0.4
            shade += line([(px - r * 0.8, yy + 2), (px, yy - 2), (px + r * 0.8, yy + 3)], STRATA[(k + b + 1) % len(STRATA)], 3.2, ' opacity="0.85"')
        shade += fill(scale_about(pl, 0.55, 1), ST_H, ' opacity="0.35"')
        shade += line(pl + [pl[0]], INK, 2.0)
    # glowing seams between the plates
    shade += seam([(-44, -2), (-14, -30), (16, -6), (40, -14)], 0.9) + seam([(-60, 14), (-30, 24), (4, 18), (34, 34)], 0.8)
    shade += seam([(-100, 4), (-80, -20), (-60, -40)], 0.6)
    write(sp, "body", part("-136 -94 246 188", "0 0", "ELYMON World Turtle - a broad mountain shell from above: jagged spiked rim, plates of layered strata, amber light in the seams.",
                           d_of(ring), ST, shade, 12))
    # --- back: the mountain carried on the shell - rock peaks, moss, trees, teal crystal clusters
    back = ""
    for (x, y, r) in ((-30, -10, 34), (10, 16, 26), (-64, 24, 22)):
        moss = catmull([(x + math.cos(a) * r * (1.1 if j % 2 else 0.86), y + math.sin(a) * r * 0.8) for j, a in enumerate(i / 8 * math.tau for i in range(8))], True, 3)
        back += f'  <path d="{d_of(moss)}" fill="{MOSS}" stroke="{INK}" stroke-width="2" stroke-linejoin="round" opacity="0.95"/>\n'
        back += f'  <path d="{d_of(scale_about(moss, 0.6, 1))}" fill="{MOSS_L}" opacity="0.8"/>\n'
    # rock peaks (seen from above: a faceted pyramid with a lit face)
    for (x, y, r) in ((-24, -6, 22), (20, 22, 15), (-70, 22, 13)):
        pk = [(x + r, y - r * 0.3), (x + r * 0.2, y - r), (x - r * 0.9, y - r * 0.5), (x - r, y + r * 0.5), (x - r * 0.1, y + r), (x + r * 0.9, y + r * 0.5)]
        back += f'  <path d="{d_of(pk)}" fill="{ST}" stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"/>\n'
        back += f'  <path d="{d_of([(x, y), pk[0], pk[1], pk[2]])}" fill="{ST_H}"/>\n'
        back += f'  <path d="{d_of([(x, y), pk[3], pk[4], pk[5]])}" fill="{ST_D}"/>\n'
    for (x, y, r) in ((-46, -26, 11), (-2, -30, 9), (34, -2, 10), (-6, 36, 9), (-84, -8, 9), (-40, 44, 8), (22, -40, 8)):
        back += tree(x, y, r)
    for (x, y, a) in ((-54, -50, -120), (40, 30, 30), (-96, 34, 150), (52, -34, -40)):
        back += crystal(x, y, a, 1.0) + crystal(x, y + 4, a + 30, 0.7)
    write(sp, "back", plain("-120 -80 200 160", "0 0", "World Turtle - the mountain on its back: rock peaks, moss, trees, teal crystal clusters.", back))
    # --- head: a thick, fierce reptile head - stone skin, a heavy beak, spiked cheeks, horns curving back
    hx = 70  # the head is thrust out in front of the shell
    hp = [(hx + x, y) for x, y in [(0, 0), (2, -28), (18, -38), (46, -36), (70, -26), (86, -14), (94, 0)]]
    hsil = catmull(hp + mirror(hp[1:-1])[::-1], True, 4)
    hsh = fill(catmull([(6, -24), (40, -32), (70, -20), (40, -12)]), SKIN_L) + fill(mirror(catmull([(6, -24), (40, -32), (70, -20), (40, -12)])), SKIN_D)
    hsh += fill(catmull([(10, 0), (30, -10), (60, -8), (70, 0), (60, 8), (30, 10)]), SKIN_H, ' opacity="0.6"')
    for x in (20, 36, 52):  # stone scales on the skull
        hsh += line([(x, -12), (x + 8, 0), (x, 12)], SKIN_D, 2.2)
    hsh += fill(catmull([(74, -16), (92, -10), (98, 0), (92, 10), (74, 16), (68, 0)]), "#2E2A22")  # the beak
    hsh += line([(76, -12), (94, -4)], "#8A826C", 2.0)
    hsh += seam([(14, 4), (30, -2), (44, 4)], 0.6)
    after = ""
    for sg in (-1, 1):  # spiked cheeks
        after += bone_spike((40, sg * 33), (28, sg * 35), (24, sg * 52), SKIN, 2.6, SKIN_H)
        after += bone_spike((22, sg * 34), (12, sg * 34), (4, sg * 48), SKIN, 2.4, SKIN_H)
    hsh = f'  <g transform="translate({hx},0)">\n{hsh}  </g>\n'
    after = f'  <g transform="translate({hx},0)">\n{after}  </g>\n'
    write(sp, "head", part(f"{hx - 20} -64 130 128", f"{hx + 8} 0", "World Turtle - thick fierce head of stone skin, heavy dark beak, spiked cheeks, thrust out in front of the shell.",
                           d_of(hsil), SKIN, hsh, 10, after))
    glow_eyes(sp, hx + 58, -24, 8.0, 26, "World Turtle -", SKIN_D, "#FFC860", "#E0801A", "#FFF2C0", "#3A1E00")
    # --- crest: horns curving back from the brow (static)
    crest = ""
    for sg in (-1, 1):
        crest += hooked((hx + 40, sg * 22), 160 * sg if sg > 0 else -160, 56, 15, ST_L, sg * 30, 3.0)
    crest += bone_spike((hx + 30, -5), (hx + 30, 5), (hx - 2, 0), ST_L, 2.6, ST_H)
    write(sp, "crest", plain(f"{hx - 50} -80 110 160", f"{hx + 8} 0", "World Turtle - stone horns curving back over the neck, a spike down the middle.", crest))
    # --- paw: a leg like a stone pillar - a round column with plates and thick claws
    pb = catmull([(-20, 0), (-16, -18), (0, -22), (16, -18), (22, 0), (16, 18), (0, 22), (-16, 18)], True, 4)
    psh = fill(catmull([(-14, -12), (0, -16), (14, -10), (0, -4)]), SKIN_L) + fill(catmull([(-14, 12), (0, 16), (14, 10), (0, 4)]), SKIN_D)
    for r in (8, 14):
        psh += line([(math.cos(a) * r, math.sin(a) * r) for a in (i / 10 * math.tau for i in range(11))], SKIN_D, 1.6, ' opacity="0.7"')
    pafter = ""
    for a in (-44, -14, 14, 44):
        rr = math.radians(a)
        cx, cy = math.cos(rr) * 20, math.sin(rr) * 20
        claw = tf([(-3, -5), (10, -3), (14, 0), (10, 3), (-3, 5)], cx, cy, 1.0, a)
        pafter += f'  <path d="{d_of(claw)}" fill="{ST_H}" stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    write(sp, "paw", part("-30 -32 68 64", "0 0", "World Turtle - a leg like a stone pillar, rings of stone, thick claws.", d_of(pb), SKIN, psh, 8, pafter))
    # --- tail: short, thick, a ridge of spikes
    top, bot = [], []
    for i in range(8):
        t = i / 7
        x = -96 - t * 60
        w = 13 * (1 - t) + 3
        top.append((x, -w))
        bot.append((x, w))
    tsil = top + [(-164, 0)] + bot[::-1]
    tsh = fill([(-96, -3), (-160, -1), (-160, 1), (-96, 3)], SKIN_H, ' opacity="0.5"') + fill(mirror(top[:5]) + [(-120, 0)], SKIN_D, ' opacity="0.5"')
    tafter = ""
    for i, x in enumerate((-104, -120, -136, -150)):
        tafter += bone_spike((x + 5, -2), (x - 5, -2), (x - 6, -14 + i * 2), ST_L, 2.2, ST_H)
    write(sp, "tail", part("-176 -30 92 60", "-96 0", "World Turtle - short thick tail with a ridge of stone spikes.", d_of(tsil), SKIN, tsh, 7, tafter))


# =============================================================================================
# GARGOYLE - the stone demon
# =============================================================================================
def gargoyle():
    sp = "gargoyle"
    # --- body: a hunched, muscular torso of grey stone - broad shoulders, cracked armour plates
    pts = [(56, 0), (52, -34), (30, -50), (0, -46), (-30, -36), (-56, -30), (-80, -18), (-88, 0)]
    sil = catmull(pts + mirror(pts[1:-1])[::-1], True, 4)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(50, sg * 24), (30, sg * 50), (-20, sg * 40), (-84, sg * 16), (-50, sg * 22), (0, sg * 28), (30, sg * 30)]), GR_D)
        sh = catmull([(48, sg * 6), (36, sg * 40), (8, sg * 42), (0, sg * 20), (14, sg * 6)], True, 3)  # shoulder plates
        shade += fill(sh, GR_L) + fill(scale_about(sh, 0.6, sg), GR_H, ' opacity="0.7"') + line(sh + [sh[0]], INK, 2.2)
        shade += seam([(40, sg * 14), (28, sg * 24), (30, sg * 34)], 0.7)
        hp = catmull([(-36, sg * 4), (-44, sg * 30), (-70, sg * 24), (-74, sg * 6)], True, 3)  # haunch plates
        shade += fill(hp, GR) + line(hp + [hp[0]], INK, 2.0)
        shade += seam([(-48, sg * 10), (-56, sg * 22)], 0.6)
    shade += fill(catmull([(50, 0), (20, -12), (-40, -10), (-84, 0), (-40, 10), (20, 12)]), GR_H, ' opacity="0.45"')
    shade += seam([(20, 2), (0, -4), (-22, 3), (-50, -2)], 0.8)
    write(sp, "body", part("-104 -66 176 132", "0 0", "ELYMON Gargoyle - hunched muscular torso of grey stone, cracked shoulder and haunch plates, orange light in the cracks.",
                           d_of(sil), GR, shade, 11))
    # --- back: a row of stone spikes down the spine
    back = ""
    for i, (x, h) in enumerate(((22, 20), (0, 24), (-22, 22), (-44, 18), (-66, 14))):
        back += rock_spike((x + 7, -3), (x - 7, -3), (x - 10, -3 - h), GR, GR_H, 2.6) + rock_spike((x + 7, 3), (x - 7, 3), (x - 10, 3 + h), GR, GR_H, 2.6)
    write(sp, "back", plain("-90 -40 130 80", "0 0", "Gargoyle - a row of stone spikes down the spine.", back))
    # --- wing: a great torn bat wing of stone (left side): arm bone, finger bones fanning out, a membrane of
    # cracked stone slabs with ragged edges and holes, orange light in the cracks
    def wk(pt, k=0.8):  # the wing scaled about its root
        return (8 + (pt[0] - 8) * k, -30 + (pt[1] + 30) * k)
    root = (8, -30)
    elbow = wk((-10, -120))
    fingers = [wk(q) for q in [(26, -226), (-28, -232), (-82, -200), (-116, -150), (-122, -96)]]
    memb = [root, (20, -80), elbow, fingers[0]]
    for i in range(1, len(fingers)):
        a, b = fingers[i - 1], fingers[i]
        mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        cx, cy = elbow
        dx, dy = mx - cx, my - cy
        memb += [(cx + dx * 0.72, cy + dy * 0.72), (cx + dx * 0.8 + 6, cy + dy * 0.8), b]  # ragged scallop
    memb += [wk((-96, -60)), wk((-60, -38)), (-20, -30)]
    wsh = fill(catmull([(0, -40), (-20, -100), (-80, -110), (-100, -70), (-50, -44)], True, 3), GR_D, ' opacity="0.8"')
    for i, f in enumerate(fingers):  # slab panels of the membrane between the bones
        nxt = fingers[i + 1] if i + 1 < len(fingers) else wk((-60, -38))
        pan = [elbow, (f[0] * 0.9 + elbow[0] * 0.1, f[1] * 0.9 + elbow[1] * 0.1), (nxt[0] * 0.75 + elbow[0] * 0.25, nxt[1] * 0.75 + elbow[1] * 0.25)]
        wsh += fill(pan, GR if i % 2 else GR_L, ' opacity="0.85"')
        wsh += line([(elbow[0] * 0.5 + f[0] * 0.5 + 6, elbow[1] * 0.5 + f[1] * 0.5), (elbow[0] * 0.3 + nxt[0] * 0.7, elbow[1] * 0.3 + nxt[1] * 0.7)], GR_DD, 1.6, ' opacity="0.7"')
    wsh += seam([wk((-20, -130)), wk((-40, -170)), wk((-36, -200))], 0.7) + seam([wk((-60, -120)), wk((-90, -140))], 0.6)
    wafter = ""
    bones = [(root, elbow)] + [(elbow, f) for f in fingers]
    for a, b in bones:  # the bones on top (inked)
        nx, ny = b[1] - a[1], -(b[0] - a[0])
        ln = math.hypot(nx, ny) or 1
        w = 6 if a == root else 4.2
        nx, ny = nx / ln * w, ny / ln * w
        bone = [(a[0] + nx, a[1] + ny), (b[0] + nx * 0.3, b[1] + ny * 0.3), (b[0] - nx * 0.3, b[1] - ny * 0.3), (a[0] - nx, a[1] - ny)]
        wafter += f'  <path d="{d_of(bone)}" fill="{GR_L}" stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"/>\n'
    for f in fingers:  # stone talons at the finger tips
        dx, dy = f[0] - elbow[0], f[1] - elbow[1]
        ln = math.hypot(dx, dy)
        tip = (f[0] + dx / ln * 18, f[1] + dy / ln * 18)
        wafter += bone_spike((f[0] + dy / ln * 4, f[1] - dx / ln * 4), (f[0] - dy / ln * 4, f[1] + dx / ln * 4), tip, CLAW, 2.2, "#F2ECE0")
    wafter += bone_spike(wk((-4, -116)), wk((-16, -122)), wk((-4, -148)), CLAW, 2.4, "#F2ECE0")  # the thumb claw at the elbow
    for (x, y, r) in [wk((-60, -150)) + (7,), wk((-30, -180)) + (5,), wk((-92, -120)) + (6,)]:
        hole = catmull([(x + r, y), (x, y - r * 0.8), (x - r, y + 1), (x + 1, y + r)], True, 2)
        wafter += f'  <path d="{d_of(hole)}" fill="{GR_DD}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    write(sp, "wing", part(bounds(memb + [wk((-4, -150))] + fingers, 26), "8 -30",
                           "Gargoyle - great torn bat wing of stone: finger bones, cracked slab membrane, ragged edge, holes, glowing cracks.",
                           d_of(memb), GR, wsh, 8, wafter))
    # --- head: a demon's head of stone - heavy brow, flaring cheekbones, a big jaw with fangs
    hp = [(0, 0), (4, -24), (20, -34), (44, -32), (64, -24), (80, -14), (88, 0)]
    hsil = catmull(hp + mirror(hp[1:-1])[::-1], True, 4)
    hsh = fill(catmull([(6, -22), (40, -30), (66, -18), (36, -10)]), GR_L) + fill(mirror(catmull([(6, -22), (40, -30), (66, -18), (36, -10)])), GR_D)
    hsh += fill(catmull([(10, 0), (30, -8), (60, -6), (70, 0), (60, 6), (30, 8)]), GR_H, ' opacity="0.6"')
    for sg in (-1, 1):
        hsh += fill([(34, sg * 28), (66, sg * 10), (70, sg * 16), (42, sg * 32)], GR_DD)  # heavy brow
    hsh += fill(catmull([(72, -12), (88, -8), (92, 0), (88, 8), (72, 12), (66, 0)]), GR_D)  # the snout
    hsh += fill([(84, -4), (92, -3), (92, 3), (84, 4)], GR_DD)
    hsh += seam([(12, 0), (26, -6), (40, 2)], 0.6)
    after = ""
    for sg in (-1, 1):  # big fangs over the jaw
        after += f'  <path d="{d_of([(80, sg * 9), (88, sg * 9), (86, sg * 22)])}" fill="{CLAW}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
        after += f'  <path d="{d_of([(68, sg * 12), (74, sg * 12), (72, sg * 21)])}" fill="{CLAW}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    write(sp, "head", part("-20 -50 124 100", "10 0", "Gargoyle - demon head of stone: heavy brow, flaring cheekbones, snout, big fangs.", d_of(hsil), GR, hsh, 10, after))
    glow_eyes(sp, 54, -16, 8.0, 30, "Gargoyle -", GR_DD, "#FF9A2A", "#D85A10", "#FFE0A0", "#3A1400")
    # --- crest: curved stone horns sweeping back (static)
    crest = ""
    for sg in (-1, 1):
        crest += hooked((30, sg * 20), 150 * sg if sg > 0 else -150, 64, 15, GR_D, sg * 40, 3.0)
        crest += f'  <path d="{d_of([(26, sg * 22), (4, sg * 38)], False)}" fill="none" stroke="{GL}" stroke-width="1.8" opacity="0.8"/>\n'
    write(sp, "crest", plain("-60 -90 120 180", "10 0", "Gargoyle - curved stone horns sweeping back, a seam of light in each.", crest))
    # --- ear: a pointed bat ear of stone
    esil = catmull([(30, -26), (18, -40), (-2, -54), (4, -38), (16, -26)], True, 3)
    esh = fill(catmull([(24, -30), (12, -40), (2, -48), (12, -34)]), GR_DD)
    write(sp, "ear", part("-10 -64 50 48", "26 -26", "Gargoyle - pointed bat ear of stone.", d_of(esil), GR, esh, 6))
    # --- paw: a clawed stone hand/foot, long talons
    pb = catmull([(-14, 0), (-10, -12), (4, -14), (16, -10), (20, 0), (16, 10), (4, 14), (-10, 12)], True, 4)
    psh = fill(catmull([(-8, -9), (4, -11), (13, -7), (2, -3)]), GR_L) + fill(catmull([(-8, 8), (4, 11), (13, 7), (2, 3)]), GR_DD)
    psh += seam([(-10, 2), (0, -1), (8, 3)], 0.4)
    pafter = ""
    for y in (-8, -2.7, 2.7, 8):
        pafter += f'  <path d="{d_of([(16, y - 2.4), (34, y * 1.5), (16, y + 2.4)])}" fill="{CLAW}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
    write(sp, "paw", part("-22 -22 62 44", "0 0", "Gargoyle - clawed stone hand, long pale talons.", d_of(pb), GR_D, psh, 7, pafter))
    # --- tail: long, of stone segments, a ridge of spikes, a barbed spade at the tip
    top, bot = [], []
    for i in range(16):
        t = i / 15
        x = -80 - t * 170
        w = 11 * (1 - t) ** 0.7 + 3
        top.append((x, -w))
        bot.append((x, w))
    tsil = top + [(-252, -14), (-282, 0), (-252, 14)] + bot[::-1]
    tsh = fill([(-80, -3), (-250, -1), (-250, 1), (-80, 3)], GR_H, ' opacity="0.6"')
    for i in range(7):
        x = -96 - i * 22
        tsh += line([(x, -12), (x - 4, 0), (x, 12)], GR_DD, 2.0)
    tsh += seam([(-110, 0), (-150, -2), (-190, 1)], 0.5)
    tafter = ""
    for i, x in enumerate((-96, -122, -148, -174, -200, -226)):
        h = 14 - i * 1.4
        tafter += bone_spike((x + 5, -3), (x - 5, -3), (x - 8, -3 - h), GR_L, 2.2, GR_H)
    tafter += f'  <path d="{d_of([(-248, -14), (-284, 0), (-248, 14), (-258, 0)])}" fill="{GR_L}" stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"/>\n'
    write(sp, "tail", part("-296 -34 226 68", "-80 0", "Gargoyle - long tail of stone segments, spiked ridge, a barbed spade.", d_of(tsil), GR, tsh, 7, tafter))


def main():
    behemoth()
    world_turtle()
    gargoyle()
    print("quake rigs written")


if __name__ == "__main__":
    main()
