"""Mythical Pets, THUNDER batch (2026-12-10): rigs of the Thunderbird, the Raiju and the Storm Pegasus.

Same rig format as every pet (see gen_mythic_pets_svg.py, whose geometry helpers this reuses):
assets/svg/pets/<id>/a/<part>.svg, pet-centred, facing +X, +Y = the pet's right, data-units 4
(art radius 30 = 120 units), pivots in pet space, shading clipped to the silhouette, one ink outline
(#2B1D1A) drawn last. Only the left ear / eye / wing is authored; the game mirrors the right one.

The owner gave one reference image per pet (2026-12-10) and asked to follow them closely:
  Thunderbird    a giant eagle: white head with a spiky crest of feathers, a hooked yellow beak, navy
                 and storm-blue plumage, golden-brown under the flight feathers, strong yellow talons,
                 blue lightning running along the wings, fierce glowing eyes.
  Raiju          a long muscular divine cat: blue spiky fur standing up all over, gold markings on the
                 brow and face, glowing gold eyes (the image; the brief said blue-white), long claws,
                 lightning along the spine and legs. Its own silhouette, not the Base wolf / Jaguar.
  Storm Pegasus  a silver-grey war steed: huge grey feathered wings, a mane and tail like storm clouds,
                 storm-steel armour with crystals on the brow, shoulders and legs, a glowing crystal brow
                 crest (not a unicorn horn).

Solids (feathers, fur, armour, beak, claws, hooves, crystal) are cel shaded with ink; lightning and the
storm-cloud mane are flat tones without ink.

Run:  python tools/gen_thunder_pets_svg.py </dev/null
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mythic_pets_svg import (INK, catmull, d_of, fill, line, mirror, part, plain, scale_about, tf, write)  # noqa: E402
from gen_tidal_pets_svg import bone_spike, glow_eyes  # noqa: E402
from gen_glacial_pets_svg import ribbon, wave  # noqa: E402

# Lightning (energy, no ink)
EL_D = "#1C4AA8"
EL = "#4FB4FF"
EL_L = "#A8DCFF"
EL_C = "#F2FAFF"
GOLD_E = "#FFC83A"  # gold lightning (Raiju)
GOLD_EL = "#FFEFA0"

# Thunderbird: navy / storm-blue plumage, white head, gold-brown under the flight feathers
TB = "#22356E"
TB_D = "#16224C"
TB_DD = "#0D1534"
TB_L = "#34539C"
TB_H = "#5A80C8"
TB_GOLD = "#B98236"
TB_GOLD_L = "#E0B062"
WHITE_F = "#EEF1F4"
WHITE_S = "#C3CCD8"
WHITE_D = "#98A4B4"
BEAK = "#F4C02C"
BEAK_L = "#FFE27A"
BEAK_D = "#B47E12"
TALON = "#F0B828"

# Raiju: blue spiky fur, gold markings
RJ = "#2A5DC6"
RJ_D = "#1A3E92"
RJ_DD = "#0F2560"
RJ_L = "#4686E6"
RJ_H = "#86BCFF"
RJ_W = "#D8ECFF"
GOLD = "#F2B52A"
GOLD_L = "#FFE07A"
GOLD_D = "#B07812"
CLAW = "#F4F0E2"

# Storm Pegasus: silver-grey coat, storm-steel armour, storm crystal
PG = "#9098A8"
PG_D = "#646C7E"
PG_DD = "#424A5A"
PG_L = "#B6BECC"
PG_H = "#DCE2EA"
STEEL = "#3C4862"
STEEL_D = "#283248"
STEEL_L = "#5E6E90"
STEEL_H = "#8C9CBC"
XT = "#5CC4FF"
XT_L = "#C4ECFF"
CLOUD_D = "#2E3444"
CLOUD = "#4E566A"
CLOUD_L = "#7C8598"
CLOUD_H = "#B8C0CE"


# ---------------------------------------------------------------------------------------------
# Thunder helpers
# ---------------------------------------------------------------------------------------------
def jag(a, b, n=6, amp=0.16, seed=1.0):
    """A jagged lightning path from a to b (deterministic)."""
    pts = [a]
    dx, dy = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dy) or 1
    nx, ny = -dy / L, dx / L
    for i in range(1, n):
        t = i / n
        off = math.sin(seed * 12.9898 + i * 78.233) * 43758.5453
        off = (off - math.floor(off)) * 2 - 1
        k = off * L * amp * math.sin(math.pi * t)
        pts.append((a[0] + dx * t + nx * k, a[1] + dy * t + ny * k))
    pts.append(b)
    return pts


def bolt(pts, w=1.0, tones=(EL_D, EL, EL_C)):
    """A glowing lightning line (flat, no ink): dark rim, colour, white-hot core."""
    return line(pts, tones[0], 6 * w, ' opacity="0.8"') + line(pts, tones[1], 3.4 * w) + line(pts, tones[2], 1.3 * w)


def branch_bolt(a, b, w=1.0, seed=1.0, forks=2, tones=(EL_D, EL, EL_C)):
    """A main lightning channel with forks."""
    main = jag(a, b, 7, 0.14, seed)
    out = bolt(main, w, tones)
    for k in range(forks):
        i = 2 + k * 2
        if i >= len(main) - 1:
            break
        p = main[i]
        dx, dy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(dx, dy) or 1
        sg = 1 if k % 2 == 0 else -1
        q = (p[0] + dx / L * L * 0.22 - dy / L * L * 0.16 * sg, p[1] + dy / L * L * 0.22 + dx / L * L * 0.16 * sg)
        out += bolt(jag(p, q, 4, 0.2, seed + k + 3), w * 0.55, tones)
    return out


def feathered_wing(span, sweep, depth, n, base, dark, light, tip, tip_frac, note, sp, view, pivot, root=(0.0, 0.0),
                   fingers=0, bolt_tones=None, outline=7, coverts=(None, None)):
    """A big feathered wing in pet space, left side (-Y), sharp separate flight feathers.
    span = how far out (-Y), sweep = how far the tip lies back (-X), depth = length of the flight feathers.
    `tip` colours the last `tip_frac` of each flight feather (the Thunderbird's gold-brown under-feathers);
    `fingers` = how many outer primaries are split apart like an eagle's."""
    rx, ry = root

    def lead(t):
        return (rx - sweep * t ** 1.5 + 22 * math.sin(math.pi * t) * (1 - t), ry - span * t)

    def bone(t):
        x, y = lead(t)
        return (x - 12 - 6 * t, y + 6 * (1 - t))

    feathers = []
    for i in range(n):
        t = 1.0 - i / (n - 1) * 0.94
        ang = math.radians(184 + 44 * t ** 1.6 + (8 * (i - fingers) / max(1, fingers) if i < fingers else 0))
        ln = depth * (0.85 + 0.45 * t)
        bx, by = bone(t)
        feathers.append(((bx, by), (bx + math.cos(ang) * ln, by + math.sin(ang) * ln), ang, ln, t))
    edge = [lead(i / 10) for i in range(11)]
    sil = catmull(edge, False, 3)
    for i, (b, tp, ang, ln, t) in enumerate(feathers):
        sil.append(tp)
        if i < len(feathers) - 1:
            nb, ntp = feathers[i + 1][0], feathers[i + 1][1]
            notch = 0.62 if i < fingers else 0.2
            sil.append(((tp[0] + ntp[0]) / 2 * (1 - notch) + (b[0] + nb[0]) / 2 * notch,
                        (tp[1] + ntp[1]) / 2 * (1 - notch) + (b[1] + nb[1]) / 2 * notch))
    sil.append((rx - depth * 0.55, ry + 4))
    sil.append((rx + 8, ry + 6))
    shade = ""
    # the flight feathers: each a blade, alternating tone, coloured tip
    for i, (b, tp, ang, ln, t) in enumerate(feathers):
        w = ln * 0.16
        nx, ny = -math.sin(ang), math.cos(ang)
        blade = [(b[0] + nx * w, b[1] + ny * w), tp, (b[0] - nx * w, b[1] - ny * w)]
        shade += fill(blade, dark if i % 2 else base)
        if tip and tip_frac > 0:
            m = (b[0] + (tp[0] - b[0]) * (1 - tip_frac), b[1] + (tp[1] - b[1]) * (1 - tip_frac))
            shade += fill([(m[0] + nx * w * tip_frac * 1.2, m[1] + ny * w * tip_frac * 1.2), tp,
                           (m[0] - nx * w * tip_frac * 1.2, m[1] - ny * w * tip_frac * 1.2)], tip if i % 2 else TB_GOLD_L if tip == TB_GOLD else tip)
        shade += line([b, tp], light, 1.6, ' opacity="0.7"')  # the shaft
    # coverts: rows of scalloped small feathers along the leading edge (lit)
    cov_l, cov_d = coverts
    for row in range(3):
        k = 9 - row * 2
        for j in range(k):
            t = 0.08 + j / k * 0.82
            x, y = lead(t)
            x -= 10 + row * 16
            y += 6
            s = 13 - row * 2
            c = (cov_l or light) if row == 0 else (base if row == 1 else (cov_d or dark))
            sc = [(x + s * 0.5, y - s * 0.5), (x - s * 0.9, y - s * 0.2), (x - s * 1.2, y + s * 0.3), (x - s * 0.4, y + s * 0.6), (x + s * 0.4, y + s * 0.4)]
            shade += fill(catmull(sc, True, 3), c)
    shade += line(edge, light, 6, ' opacity="0.8"')
    if bolt_tones:  # lightning running along the wing from the shoulder to the tip, forks into the feathers
        bl = [bone(i / 8) for i in range(9)]
        shade += bolt(jag(bl[0], bl[-1], 9, 0.06, 2.0), 0.9, bolt_tones)
        for i in (2, 6):
            b, tp = feathers[i][0], feathers[i][1]
            mid = (b[0] + (tp[0] - b[0]) * 0.7, b[1] + (tp[1] - b[1]) * 0.7)
            shade += bolt(jag(b, mid, 4, 0.18, i + 0.5), 0.5, bolt_tones)
    xs = [x for x, _ in sil]
    ys = [y for _, y in sil]
    view = f"{min(xs) - 12:.0f} {min(ys) - 12:.0f} {max(xs) - min(xs) + 24:.0f} {max(ys) - min(ys) + 24:.0f}"
    write(sp, "wing", part(view, pivot, note, d_of(sil), base, shade, outline))


def spiky_outline(pts, every=2, out=9.0, closed=True):
    """Turn a smooth outline into spiky fur: every `every` points push a tuft outward."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)
    res = []
    m = len(pts)
    for i, (x, y) in enumerate(pts):
        res.append((x, y))
        if i % every == 0 and (closed or i < m - 1):
            nx_, ny_ = pts[(i + 1) % m]
            mx, my = (x + nx_) / 2, (y + ny_) / 2
            dx, dy = mx - cx, my - cy
            d = math.hypot(dx, dy) or 1
            res.append((mx + dx / d * out, my + dy / d * out))
    return res


def cloud_mass(path, radii, seed):
    """A billowing storm cloud along a path (energy, no ink): dark puffs, mid puffs, lit tops toward the
    upper left, a few dark shadows under them."""
    out = ""
    for layer, (col, k, dx, dy) in enumerate(((CLOUD_D, 1.0, 2, 3), (CLOUD, 0.78, -1, -1), (CLOUD_L, 0.5, -3, -4), (CLOUD_H, 0.26, -4, -6))):
        for i, ((x, y), r) in enumerate(zip(path, radii)):
            for j, (ox, oy) in enumerate(((0, 0), (-r * 0.5, r * 0.62), (-r * 0.5, -r * 0.62))):
                if layer == 3 and j:
                    continue
                h = math.sin(seed * 7.1 + i * 3.7 + j * 1.3) * 0.18 + 1.0
                out += f'  <circle cx="{x + ox * 1.0 + dx:.1f}" cy="{y + oy + dy:.1f}" r="{r * k * h * (1.0 if j == 0 else 0.72):.1f}" fill="{col}"/>\n'
    return out


def crystal(x, y, ang, s, base=XT, light=XT_L, w=2.6):
    """A storm crystal shard (solid, inked)."""
    pts = tf([(0, -4), (10, -6), (22, 0), (10, 6), (0, 4)], x, y, s, ang)
    out = f'  <path d="{d_of(pts)}" fill="{base}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'
    out += f'  <path d="{d_of([pts[0], pts[1], pts[2]])}" fill="{light}" opacity="0.8"/>\n'
    return out


# =============================================================================================
# THUNDERBIRD - the storm eagle
# =============================================================================================
def thunderbird():
    sp = "thunderbird"
    sil = catmull([(56, 0), (48, -30), (20, -46), (-26, -48), (-76, -36), (-108, -14), (-114, 0), (-108, 14), (-76, 36),
                   (-26, 48), (20, 46), (48, 30)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-110, sg * 12), (-70, sg * 40), (-10, sg * 50), (40, sg * 36), (-10, sg * 30), (-70, sg * 24)]), TB_D)
    for row in range(6):  # overlapping feather rows, lighter toward the spine
        x0 = 34 - row * 24
        for k in (-3, -2, -1, 0, 1, 2, 3):
            y = k * 12 + (6 if row % 2 else 0)
            if abs(y) > 40:
                continue
            c = TB_H if abs(y) < 8 else (TB_L if abs(y) < 22 else TB)
            shade += fill(catmull([(x0 + 4, y - 7), (x0 - 14, y - 6), (x0 - 20, y), (x0 - 14, y + 6), (x0 + 4, y + 7)], True, 3), c)
            shade += line([(x0 - 19, y + 1), (x0 - 12, y + 6), (x0 + 3, y + 7)], TB_DD, 1.2)
    # white of the neck running onto the shoulders (the head's white blends into the navy)
    shade += fill(catmull([(58, 0), (48, -26), (30, -32), (16, -16), (16, 16), (30, 32), (48, 26)]), WHITE_S)
    shade += fill(catmull([(56, 0), (46, -20), (32, -22), (26, -8), (26, 8), (32, 22), (46, 20)]), WHITE_F)
    shade += bolt(jag((22, 0), (-106, 0), 10, 0.05, 4.0), 0.55)  # lightning down the spine
    # strong yellow talons gripping forward under the chest (drawn under the silhouette)
    under = ""
    for sg in (-1, 1):
        for k, (dx, dy) in enumerate(((22, -6), (26, 4), (16, 12))):
            root = (40, sg * 26)
            tip = (root[0] + dx, root[1] + sg * dy)
            under += f'  <path d="{d_of([(root[0] - 4, root[1] - sg * 5), (root[0] + dx * 0.6, root[1] + sg * dy * 0.6 - 4), tip, (root[0] + dx * 0.6, root[1] + sg * dy * 0.6 + 4), (root[0] - 4, root[1] + sg * 5)])}" fill="{TALON}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
            claw = [(tip[0] - 2, tip[1] - 3), (tip[0] + 9, tip[1] + sg * 4), (tip[0] - 2, tip[1] + 3)]
            under += f'  <path d="{d_of(claw)}" fill="{TB_DD}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    write(sp, "body", part("-124 -60 200 120", "0 0", "ELYMON Thunderbird - storm eagle body: navy plumage, white neck, lightning spine, yellow talons.",
                           d_of(sil), TB, shade, 12, under=under))
    # --- head: white eagle head, heavy brow ridge, great hooked yellow beak
    hsil = catmull([(-2, 0), (4, -24), (24, -34), (50, -32), (70, -22), (84, -12), (88, 0), (84, 12), (70, 22), (50, 32), (24, 34), (4, 24)], True, 5)
    hsh = fill(catmull([(8, -26), (42, -30), (66, -18), (38, -12)]), "#FFFFFF") + fill(mirror(catmull([(8, -26), (42, -30), (66, -18), (38, -12)])), WHITE_S)
    for sg in (-1, 1):  # the heavy brow ridge that makes the glare (darker)
        hsh += fill([(36, sg * 30), (76, sg * 10), (80, sg * 15), (46, sg * 34)], WHITE_D)
    for k in range(5):  # feather texture on the crown
        x = 10 + k * 11
        hsh += line([(x, -18), (x + 6, -10), (x + 2, 0), (x + 6, 10), (x, 18)], WHITE_S, 1.4)
    beak = catmull([(72, -15), (98, -13), (124, -8), (140, 2), (130, 8), (122, 4), (98, 10), (72, 13)], True, 4)
    after = f'  <path d="{d_of(beak)}" fill="{BEAK}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
    after += f'  <path d="{d_of(catmull([(76, -9), (100, -9), (124, -4), (104, -3)], True, 3))}" fill="{BEAK_L}"/>\n'
    after += f'  <path d="{d_of([(120, 2), (140, 2), (130, 8)])}" fill="{BEAK_D}"/>\n'
    after += f'  <path d="{d_of([(98, 6), (122, 3)], False)}" fill="none" stroke="{BEAK_D}" stroke-width="2"/>\n'
    for sg in (-1, 1):
        after += f'  <path d="{d_of([(84, sg * 3), (92, sg * 3)], False)}" fill="none" stroke="{INK}" stroke-width="2.4" stroke-linecap="round"/>\n'  # nostril
    write(sp, "head", part("-30 -60 190 120", "14 0", "Thunderbird - white eagle head, heavy brow ridge, great hooked yellow beak.", d_of(hsil), WHITE_F, hsh, 11, after))
    glow_eyes(sp, 58, -16, 9.5, 24, "Thunderbird -", WHITE_D, EL_L, EL, EL_C, EL_D)
    # --- crest: spiked white feathers swept back off the skull, tipped with storm blue, sparks between them
    crest = ""
    for k, (ang, ln, y0) in enumerate(((180, 70, 0), (194, 62, -10), (166, 62, 10), (206, 50, -18), (154, 50, 18), (216, 38, -24), (144, 38, 24))):
        a = math.radians(ang)
        root = (14, y0 * 1.4)
        tip = (root[0] + math.cos(a) * ln, root[1] + math.sin(a) * ln)
        nx, ny = -math.sin(a), math.cos(a)
        blade = [(root[0] + nx * 7, root[1] + ny * 7), (root[0] + math.cos(a) * ln * 0.55 + nx * 6, root[1] + math.sin(a) * ln * 0.55 + ny * 6), tip,
                 (root[0] + math.cos(a) * ln * 0.6 - nx * 3, root[1] + math.sin(a) * ln * 0.6 - ny * 3), (root[0] - nx * 7, root[1] - ny * 7)]
        crest += f'  <path d="{d_of(blade)}" fill="{WHITE_F if k < 3 else WHITE_S}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
        m = (root[0] + math.cos(a) * ln * 0.62, root[1] + math.sin(a) * ln * 0.62)
        crest += f'  <path d="{d_of([(m[0] + nx * 4, m[1] + ny * 4), tip, (m[0] - nx * 2, m[1] - ny * 2)])}" fill="{TB_L}"/>\n'
    crest += bolt(jag((8, -4), (-50, -14), 5, 0.2, 7.0), 0.45) + bolt(jag((8, 4), (-44, 16), 5, 0.2, 8.0), 0.4)
    write(sp, "crest", plain("-80 -70 130 140", "14 0", "Thunderbird - crest of spiked white feathers swept back, storm-blue tips, sparks.", crest))
    # --- wing: huge, navy and storm blue, split eagle fingers, gold-brown under the flight feathers, lightning
    feathered_wing(162, 20, 96, 12,  # owner 2026-12-13: a little smaller (was 190 / 112)
                   TB, TB_D, TB_H, TB_GOLD, 0.3,
                   "Thunderbird - huge storm-eagle wing: navy coverts, split eagle fingers, gold-brown under the flight feathers, lightning along the bone.",
                   sp, "", "-2 -34", root=(-2, -34), fingers=4, bolt_tones=(EL_D, EL, EL_C), coverts=(TB_L, TB_D))
    # --- tail: a broad fan of navy tail feathers, gold-brown under-tips, lightning between them
    feathers = []
    for i in range(7):
        a = math.radians(180 + (i - 3) * 9)
        feathers.append(a)
    tsil = [(-96, -16)]
    tsh = ""
    for i, a in enumerate(feathers):
        root = (-96, (i - 3) * 5)
        tip = (root[0] + math.cos(a) * 110, root[1] + math.sin(a) * 110)
        tsil.append((tip[0] + 6, tip[1] - 6))
        tsil.append(tip)
        nx, ny = -math.sin(a), math.cos(a)
        blade = [(root[0] + nx * 10, root[1] + ny * 10), tip, (root[0] - nx * 10, root[1] - ny * 10)]
        tsh += fill(blade, TB_D if i % 2 else TB)
        m = (root[0] + math.cos(a) * 80, root[1] + math.sin(a) * 80)
        tsh += fill([(m[0] + nx * 8, m[1] + ny * 8), tip, (m[0] - nx * 8, m[1] - ny * 8)], TB_GOLD)
        tsh += line([root, tip], TB_H, 1.6, ' opacity="0.7"')
    tsil.append((-96, 16))
    tsh += bolt(jag((-98, 0), (-190, 0), 6, 0.15, 11.0), 0.5)
    write(sp, "tail", part("-230 -80 150 160", "-96 0", "Thunderbird - broad fan of navy tail feathers, gold-brown tips, a bolt down the middle.",
                           d_of(tsil), TB, tsh, 9))


# =============================================================================================
# RAIJU - the thunder beast
# =============================================================================================
def raiju():
    sp = "raiju"
    # --- body: a big cat from above - broad shoulders, a narrow waist, powerful haunches, long; the fur stands
    # up in spiked tufts at the shoulders (the ruff) and the haunches, smooth along the waist
    pts = [(66, 0), (60, -22), (46, -38), (24, -44), (0, -38), (-24, -28), (-44, -28), (-66, -36), (-88, -36), (-106, -22), (-114, 0)]
    base = catmull(pts + mirror(pts[1:-1])[::-1], True, 4)
    sil = []
    m = len(base)
    for i, (x, y) in enumerate(base):
        sil.append((x, y))
        tuft = (x > 0 and abs(y) > 16) or (x < -56 and abs(y) > 14)
        if tuft and i % 2 == 0:
            nx_, ny_ = base[(i + 1) % m]
            mx, my = (x + nx_) / 2, (y + ny_) / 2
            sg = 1 if my > 0 else -1
            sil.append((mx - 7, my + sg * 11))
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(60, sg * 14), (40, sg * 40), (10, sg * 40), (-20, sg * 28), (-50, sg * 30), (-90, sg * 34), (-108, sg * 14),
                               (-80, sg * 20), (-40, sg * 18), (0, sg * 22), (40, sg * 22)]), RJ_D)
        shade += fill(catmull([(56, sg * 10), (42, sg * 34), (20, sg * 38), (16, sg * 16)]), RJ_L, ' opacity="0.85"')  # shoulder blade
        shade += fill(catmull([(-58, sg * 10), (-70, sg * 30), (-98, sg * 26), (-92, sg * 8)]), RJ_L, ' opacity="0.8"')  # haunch
    shade += fill(catmull([(62, 0), (30, -9), (-30, -7), (-110, 0), (-30, 7), (30, 9)]), RJ_H, ' opacity="0.6"')  # lit spine
    # gold markings: lightning-shaped stripes running from the spine down each flank (the reference's gold marks)
    for x0 in (40, 12, -18, -48, -78):
        for sg in (-1, 1):
            p = [(x0, sg * 8), (x0 - 7, sg * 16), (x0 + 1, sg * 20), (x0 - 8, sg * 31)]
            shade += line(p, GOLD_D, 5.6) + line(p, GOLD, 3.2) + line(p, GOLD_L, 1.2)
    write(sp, "body", part("-132 -62 214 124", "0 0", "ELYMON Raiju - big thunder cat: broad shoulders, narrow waist, strong haunches, spiked blue fur, gold lightning stripes.",
                           d_of(sil), RJ, shade, 10))
    # --- back: tufts of fur standing up along the spine (lit tips) and the gold bolt running down it
    back = ""
    for i, x in enumerate((48, 28, -62, -84)):
        h = 22 if i in (0, 2) else 17
        for sg in (-1, 1):
            t = [(x + 8, sg * 2), (x - 4, sg * (4 + h * 0.5)), (x - h * 0.7, sg * (6 + h * 0.6)), (x - 6, sg * 3)]
            back += f'  <path d="{d_of(t)}" fill="{RJ}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
            back += f'  <path d="{d_of([t[0], t[1], t[2]])}" fill="{RJ_H}" opacity="0.8"/>\n'
    back += bolt(jag((52, 0), (-108, 0), 12, 0.05, 5.0), 0.75, (GOLD_D, GOLD_E, GOLD_EL))
    write(sp, "back", plain("-130 -50 196 100", "0 0", "Raiju - spiked fur tufts along the spine, a gold bolt running down it.", back))
    # --- head: big feline head - wide cheek ruff in spikes, heavy brow, gold lightning mark, short strong muzzle
    hp = [(0, 0), (4, -26), (18, -40), (38, -46), (58, -40), (74, -28), (92, -18), (108, -10), (112, 0)]
    hb = catmull(hp + mirror(hp[1:-1])[::-1], True, 4)
    hsil = []
    m = len(hb)
    for i, (x, y) in enumerate(hb):
        hsil.append((x, y))
        if x < 64 and abs(y) > 12 and i % 2 == 0:  # the cheek ruff
            nx_, ny_ = hb[(i + 1) % m]
            mx, my = (x + nx_) / 2, (y + ny_) / 2
            sg = 1 if my > 0 else -1
            hsil.append((mx - 9, my + sg * 12))
    hsh = fill(catmull([(10, -28), (46, -36), (74, -20), (40, -12)]), RJ_L) + fill(mirror(catmull([(10, -28), (46, -36), (74, -20), (40, -12)])), RJ_D)
    hsh += fill(catmull([(76, -15), (100, -10), (112, 0), (100, 10), (76, 15), (68, 0)]), RJ_W)  # pale muzzle
    hsh += fill([(102, -5), (113, -4), (113, 4), (102, 5)], RJ_DD)  # nose
    for sg in (-1, 1):
        hsh += fill([(44, sg * 34), (84, sg * 10), (88, sg * 15), (54, sg * 38)], RJ_DD)  # heavy brow for the glare
        hsh += line([(80, sg * 13), (92, sg * 22), (104, sg * 26)], RJ_DD, 1.4)
    sig = [(14, 0), (30, -7), (38, 2), (54, -5), (62, 3), (80, 0)]  # the gold lightning mark down the brow
    hsh += line(sig, GOLD_D, 8) + line(sig, GOLD, 5) + line(sig, GOLD_L, 1.8)
    for sg in (-1, 1):  # gold bars on the cheeks
        cb = [(20, sg * 30), (34, sg * 25), (42, sg * 33), (56, sg * 29)]
        hsh += line(cb, GOLD_D, 6) + line(cb, GOLD, 3.6) + line(cb, GOLD_L, 1.3)
    after = ""
    for sg in (-1, 1):  # fangs
        after += f'  <path d="{d_of([(96, sg * 9), (103, sg * 9), (100, sg * 19)])}" fill="{CLAW}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
    write(sp, "head", part("-30 -70 160 140", "16 0", "Raiju - big feline head: spiked cheek ruff, heavy brow, gold lightning brow mark, fangs.", d_of(hsil), RJ, hsh, 10, after))
    glow_eyes(sp, 66, -18, 9.5, 26, "Raiju -", RJ_DD, GOLD, "#E07A10", GOLD_EL, "#5A2A00")
    # --- ear: a big pointed ear swept back and out, spiked tufts, gold flash inside
    esil = catmull([(50, -30), (40, -46), (20, -70), (12, -80), (10, -66), (22, -44), (30, -30)], True, 3)
    esh = fill(catmull([(44, -34), (34, -48), (18, -70), (24, -44)]), RJ_DD)
    esh += line([(40, -36), (28, -52), (18, -68)], GOLD, 2.8) + line([(40, -36), (28, -52)], GOLD_L, 1.0)
    eafter = bone_spike((14, -74), (10, -70), (2, -92), RJ_L, 2.2, RJ_W) + bone_spike((12, -64), (8, -60), (-4, -74), RJ_L, 2.0, RJ_W)
    write(sp, "ear", part("-14 -100 76 80", "40 -32", "Raiju - big pointed ear swept back, spiked fur tufts, gold flash inside.", d_of(esil), RJ, esh, 6, eafter))
    # --- crest: the crown of spiked fur standing up between the ears (static)
    crest = ""
    for k, (ang, ln, y0) in enumerate(((180, 54, 0), (194, 46, -10), (166, 46, 10), (206, 36, -18), (154, 36, 18))):
        a = math.radians(ang)
        root = (30, y0)
        tip = (root[0] + math.cos(a) * ln, root[1] + math.sin(a) * ln)
        nx, ny = -math.sin(a), math.cos(a)
        blade = [(root[0] + nx * 9, root[1] + ny * 9), tip, (root[0] - nx * 9, root[1] - ny * 9)]
        crest += f'  <path d="{d_of(blade)}" fill="{RJ_L if k == 0 else RJ}" stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"/>\n'
        crest += f'  <path d="{d_of([(root[0] + nx * 3, root[1] + ny * 3), tip, (root[0], root[1])])}" fill="{RJ_H}" opacity="0.8"/>\n'
    crest += bolt(jag((26, 0), (-20, -8), 4, 0.25, 9.0), 0.45, (GOLD_D, GOLD_E, GOLD_EL))
    write(sp, "crest", plain("-40 -50 100 100", "30 0", "Raiju - crown of spiked fur between the ears, a gold spark.", crest))
    # --- paw: a big cat paw, long pale claws out, a gold spark at the wrist
    pb = catmull([(-14, 0), (-10, -11), (4, -13), (15, -9), (19, 0), (15, 9), (4, 13), (-10, 11)], True, 4)
    psh = fill(catmull([(-8, -8), (4, -10), (12, -6), (2, -3)]), RJ_L)
    psh += fill(catmull([(-8, 7), (4, 10), (12, 6), (2, 3)]), RJ_DD)
    psh += line([(-12, -2), (-4, 2), (-10, 5)], GOLD, 2.2)
    pafter = ""
    for y in (-7.5, -2.5, 2.5, 7.5):
        pafter += f'  <path d="{d_of([(16, y - 2.2), (30, y * 1.4), (16, y + 2.2)])}" fill="{CLAW}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
    write(sp, "paw", part("-22 -20 58 40", "0 0", "Raiju - big cat paw, long pale claws, gold spark at the wrist.", d_of(pb), RJ_D, psh, 7, pafter))
    # --- tail: long and thick, fur spiking out along it, gold bands, a lightning-bolt tuft
    top, bot = [], []
    for i in range(16):
        t = i / 15
        x = -100 - t * 150
        w = 14 * (1 - t) ** 0.5 + 6
        top.append((x, -w))
        bot.append((x, w))
    tb = top + [(-262, 0)] + bot[::-1]
    tsil = spiky_outline(tb, 3, 7)
    tsh = fill([(-100, -4), (-250, -2), (-250, 2), (-100, 4)], RJ_H, ' opacity="0.7"')
    for i in range(5):
        x = -118 - i * 28
        tsh += line([(x, -16), (x - 8, -4), (x - 2, 4), (x - 10, 16)], GOLD_D, 5) + line([(x, -16), (x - 8, -4), (x - 2, 4), (x - 10, 16)], GOLD, 3)
    tafter = ""
    tuft = [(-246, -7), (-268, -24), (-262, -6), (-292, -12), (-268, 4), (-298, 16), (-258, 11), (-246, 8)]  # a bolt-shaped tuft
    tafter += f'  <path d="{d_of(tuft)}" fill="{GOLD}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    tafter += f'  <path d="{d_of([(-250, -2), (-266, -14), (-262, -4), (-284, -8)], False)}" fill="none" stroke="{GOLD_EL}" stroke-width="2"/>\n'
    write(sp, "tail", part("-310 -50 220 100", "-100 0", "Raiju - long spiked tail, gold bands, a lightning-bolt tuft.", d_of(tsil), RJ, tsh, 8, tafter))


# =============================================================================================
# STORM PEGASUS - the storm war steed
# =============================================================================================
def storm_pegasus():
    sp = "storm_pegasus"
    # --- body: a big warhorse barrel, silver-grey, storm-steel armour over the chest, lightning down the flanks
    sil = catmull([(70, 0), (62, -40), (32, -56), (-8, -54), (-48, -46), (-84, -34), (-104, 0), (-84, 34), (-48, 46),
                   (-8, 54), (32, 56), (62, 40)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-100, sg * 10), (-60, sg * 40), (0, sg * 50), (56, sg * 36), (0, sg * 30), (-60, sg * 24)]), PG_D)
        shade += fill(catmull([(58, sg * 14), (40, sg * 48), (4, sg * 46), (20, sg * 18)]), PG_L, ' opacity="0.85"')  # shoulders
        shade += fill(catmull([(-58, sg * 12), (-70, sg * 40), (-98, sg * 28), (-90, sg * 10)]), PG_L, ' opacity="0.75"')  # hindquarters
    shade += fill(catmull([(64, 0), (20, -14), (-60, -12), (-100, 0), (-60, 12), (20, 14)]), PG_H, ' opacity="0.7"')  # lit spine
    for k in range(6):  # dappled storm-grey marks
        x = 30 - k * 22
        for sg in (-1, 1):
            shade += f'    <circle cx="{x}" cy="{sg * (22 + (k % 2) * 8)}" r="{5 + (k % 3)}" fill="{PG_D}" opacity="0.45"/>\n'
    # storm-steel breastplate across the chest
    plate = catmull([(70, 0), (62, -34), (40, -46), (30, -30), (30, 30), (40, 46), (62, 34)])
    shade += fill(plate, STEEL) + fill(catmull([(64, -6), (56, -30), (42, -36), (38, -20)]), STEEL_L)
    for sg in (-1, 1):
        shade += line([(66, sg * 6), (46, sg * 20), (36, sg * 40)], STEEL_D, 2)
    shade += bolt(jag((60, 0), (34, 0), 3, 0.2, 2.0), 0.5)
    for sg in (-1, 1):
        shade += bolt(jag((20, sg * 30), (-80, sg * 26), 8, 0.12, 3.0 + sg), 0.45)
    after = ""
    for sg in (-1, 1):
        after += crystal(46, sg * 40, sg * 60, 1.0) + crystal(54, sg * 30, sg * 40, 0.8)
    write(sp, "body", part("-124 -76 210 152", "0 0", "ELYMON Storm Pegasus - silver-grey warhorse barrel, storm-steel breastplate with crystals, lightning flanks.",
                           d_of(sil), PG, shade, 12, after))
    # --- back: storm-steel shoulder pauldrons with crystals where the wings rise, a ridge of plates down the spine
    back = ""
    for sg in (-1, 1):
        pa = catmull([(36, sg * 18), (22, sg * 46), (-4, sg * 50), (-14, sg * 28), (4, sg * 16)], True, 4)
        back += f'  <path d="{d_of(pa)}" fill="{STEEL}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
        back += f'  <path d="{d_of(catmull([(30, sg * 20), (18, sg * 40), (0, sg * 42), (6, sg * 24)], True, 3))}" fill="{STEEL_L}"/>\n'
        back += crystal(4, sg * 40, 180 + sg * 30, 1.2)
    for i, x in enumerate((-26, -46, -66)):
        pl = [(x + 10, -7), (x - 8, -9), (x - 14, 0), (x - 8, 9), (x + 10, 7)]
        back += f'  <path d="{d_of(pl)}" fill="{STEEL}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
        back += f'  <path d="{d_of([(x + 8, -5), (x - 8, -6), (x - 10, 0), (x + 6, 0)])}" fill="{STEEL_H}" opacity="0.7"/>\n'
    write(sp, "back", plain("-100 -70 160 140", "0 0", "Storm Pegasus - storm-steel pauldrons with crystals at the wing roots, plates down the spine.", back))
    # --- head: long war-horse head, storm-steel chanfron, a glowing crystal brow crest (not a unicorn horn)
    hsil = catmull([(-16, 0), (-10, -30), (18, -40), (48, -38), (80, -24), (116, -17), (144, -20), (160, -12), (164, 0), (160, 12),
                    (144, 20), (116, 17), (80, 24), (48, 38), (18, 40), (-10, 30)], True, 5)
    hsh = fill(catmull([(6, -20), (44, -24), (96, -12), (44, -8)]), PG_H) + fill(mirror(catmull([(6, -20), (44, -24), (96, -12), (44, -8)])), PG_D)
    chanfron = catmull([(26, -12), (70, -14), (124, -9), (136, 0), (124, 9), (70, 14), (26, 12)], True, 3)
    hsh += fill(chanfron, STEEL_L) + fill(scale_about(chanfron, 0.78, -1), STEEL_H, ' opacity="0.75"')
    for x in (50, 76, 102):
        hsh += line([(x, -10), (x + 6, 0), (x, 10)], STEEL_D, 1.8)
    hsh += bolt(jag((40, 0), (124, 0), 6, 0.1, 6.0), 0.4)
    for sg in (-1, 1):
        hsh += fill([(140, sg * 6), (152, sg * 4), (152, sg * 9), (140, sg * 12)], PG_DD)  # nostrils
        hsh += fill([(30, sg * 22), (80, sg * 16), (84, sg * 22), (36, sg * 30)], PG_D)  # cheeks
    after = ""
    # the crystal brow crest: three storm-crystal blades rising back from the brow
    for ang, s, y0 in ((180, 1.6, 0), (196, 1.15, -8), (164, 1.15, 8)):
        after += crystal(54, y0, ang, s)
    after += f'  <path d="{d_of(tf([(0, -3), (6, -4), (12, 0), (6, 4), (0, 3)], 30, 0, 1.4, 180))}" fill="{XT_L}"/>\n'
    write(sp, "head", part("-30 -50 200 100", "24 0", "Storm Pegasus - long war-horse head, storm-steel chanfron, glowing crystal brow crest.",
                           d_of(hsil), PG, hsh, 11, after))
    glow_eyes(sp, 84, -16, 8, 24, "Storm Pegasus -", PG_DD, XT_L, XT, "#FFFFFF", "#123A66")
    # --- ear: a pointed horse ear, steel-tipped
    esil = catmull([(30, -26), (16, -40), (-4, -56), (-2, -44), (8, -30), (18, -22)], True, 3)
    esh = fill(catmull([(26, -28), (14, -38), (0, -50), (12, -32)]), PG_DD) + fill([(-4, -56), (2, -46), (-2, -44)], STEEL)
    write(sp, "ear", part("-30 -70 70 60", "26 -26", "Storm Pegasus - pointed horse ear, steel tip.", d_of(esil), PG, esh, 6))
    # --- crest: a mane like storm clouds billowing back down the neck, lightning flickering in it (no ink)
    crest = cloud_mass([(56, 0), (36, -4), (16, 3), (-4, -3), (-24, 4), (-44, -2), (-62, 3)], [15, 19, 21, 20, 17, 13, 9], 3)
    crest += bolt(jag((40, -2), (-30, -8), 6, 0.2, 21.0), 0.5) + bolt(jag((10, 6), (-56, 10), 5, 0.2, 22.0), 0.35)
    write(sp, "crest", plain("-100 -50 180 100", "24 0", "Storm Pegasus - mane of storm clouds billowing back, lightning flickering inside (no ink).", crest))
    # --- paw: an armoured hoof: storm-steel greave over a dark hoof, a crystal at the fetlock
    hoof = catmull([(-16, 0), (-12, -14), (6, -17), (20, -12), (25, 0), (20, 12), (6, 17), (-12, 14)], True, 4)
    fsh = fill(catmull([(6, -12), (18, -8), (22, 0), (18, 8), (6, 12), (12, 0)]), "#2A303C")
    fsh += fill(catmull([(-12, -12), (4, -14), (6, 14), (-12, 12)]), STEEL) + fill(catmull([(-10, -10), (2, -12), (2, -2), (-8, -2)]), STEEL_H)
    pafter = crystal(-12, 0, 180, 0.8)
    write(sp, "paw", part("-36 -20 64 40", "0 0", "Storm Pegasus - armoured hoof: storm-steel greave, crystal at the fetlock.", d_of(hoof), PG, fsh, 7, pafter))
    # --- wing: huge grey feathered wing, pale tips, lightning along the bone
    feathered_wing(128, 26, 76, 11,  # owner 2026-12-13: smaller against the body (was 205 / 118)
                   PG, "#7C8494", PG_H, "#E4E8EE", 0.22,
                   "Storm Pegasus - huge grey feathered wing: layered coverts, long flight feathers with pale tips, lightning along the bone.",
                   sp, "", "14 -40", root=(14, -40), fingers=0, bolt_tones=None, coverts=(PG_H, PG_D))
    # --- tail: a long flowing storm-cloud tail with lightning in it
    tail = ""
    for j, (y0, ln, ph, w) in enumerate(((-6, 150, 1.6, 12), (6, 150, 2.8, 12))):  # wisps streaming off the end
        tail += ribbon(wave((-150, y0), 180 + y0 * 0.6, ln * 0.7, 10, 12, ph), w, (CLOUD_D, CLOUD, CLOUD_L))
    tail += cloud_mass([(-96, 0), (-116, 3), (-136, -3), (-156, 3), (-176, -2), (-196, 2), (-214, 0)], [16, 18, 17, 15, 12, 10, 7], 5)
    tail += bolt(jag((-100, 0), (-220, 6), 8, 0.15, 31.0), 0.5)
    write(sp, "tail", plain("-290 -60 210 120", "-96 0", "Storm Pegasus - long flowing tail like storm clouds, lightning inside (no ink).", tail))


def main():
    thunderbird()
    raiju()
    storm_pegasus()
    print("thunder rigs written")


if __name__ == "__main__":
    main()
