"""Mythical Pets, TIDAL batch (2026-12-10): rigs of the Leviathan, the Kraken and the Hippocampus.

Same rig format as every pet (see gen_mythic_pets_svg.py, whose geometry helpers this reuses):
assets/svg/pets/<id>/a/<part>.svg, pet-centred, facing +X, +Y = the pet's right, data-units 4
(art radius 30 = 120 units), pivots in pet space, shading clipped to the silhouette, one ink outline
(#2B1D1A) drawn last. Only the left ear / eye / wing is authored; the game mirrors the right one.

Owner brief (2026-12-10): near Sub-Boss size, spiky, armoured, always angry, strongly glowing eyes, never
cute, each with its own silhouette.
  Leviathan    a long armoured sea serpent: great dorsal spines, a horned bony head, terrifying jaws,
               deep sea-blue glowing eyes and photophores; an ancient creature of the abyss.
  Kraken       a giant kraken: an armoured mantle and brow, burning intelligent eyes, great spiked arms
               with clear suckers; the arms are one `arm` part the game draws 8 times, each moving on its
               own (gfx/PetRig.cpp `arms`, render/PetRenderer.cpp).
  Hippocampus  a sea warhorse: a muscular horse front in sea-scale armour, fin ears, a mane of living
               water, sharp fins, coral and sea-crystal growths, a great fish tail.

Solids (scales, armour, bone, horns, spikes, coral, crystal, hooves) are cel shaded with ink; sea water,
the mane and the abyssal light are flat tones without ink.

Run:  python tools/gen_tidal_pets_svg.py </dev/null
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mythic_pets_svg import (INK, catmull, d_of, fill, inked, line, mirror, part, plain, scale_about, tf,  # noqa: E402
                                 write)
from gen_glacial_pets_svg import ribbon, wave  # noqa: E402

# Leviathan: abyssal armour, bone, deep-blue light
LV = "#1E4C6E"
LV_D = "#13334E"
LV_DD = "#0A1E32"
LV_L = "#2F6E92"
LV_H = "#5A9CBE"
BELLY = "#6FA49A"
BONE = "#DCD4BC"
BONE_L = "#F2ECD8"
BONE_D = "#A89C80"
ABYSS = "#2E8CFF"
ABYSS_L = "#7CC4FF"
ABYSS_C = "#D8F2FF"
GULLET = "#061A3A"
# Kraken: plum flesh, steel-blue armour plates, pale suckers, amber eyes
KR = "#4E2E62"
KR_D = "#321C44"
KR_DD = "#20102E"
KR_L = "#6E4C8A"
KR_H = "#9474B2"
PLATE = "#2E4268"
PLATE_L = "#4E6A9C"
PLATE_H = "#7C98C8"
SUCK = "#EED2E2"
SUCK_D = "#8E5C80"
AMBER = "#FFB347"
AMBER_C = "#FFE8B0"
# Hippocampus: teal sea-scale armour, coral, sea crystal, turquoise water
HP = "#1D6F82"
HP_D = "#124C5E"
HP_DD = "#0A3040"
HP_L = "#33A0AE"
HP_H = "#74D2CC"
CORAL = "#F07A68"
CORAL_L = "#FFB2A2"
CORAL_D = "#B04A44"
XTAL = "#5CE0D8"
XTAL_L = "#BDF8F2"
TURQ = "#4FE6D6"
AQUA = "#2EA8D8"
FOAM = "#E8FFFF"


# ---------------------------------------------------------------------------------------------
# Tidal helpers
# ---------------------------------------------------------------------------------------------
def glow_line(pts, w=1.0, tones=(LV_DD, ABYSS, ABYSS_C)):
    """A line of abyssal light (flat, no ink)."""
    return line(pts, tones[0], 6 * w) + line(pts, tones[1], 3.6 * w) + line(pts, tones[2], 1.4 * w)


def photophore(x, y, r, tones=(ABYSS, ABYSS_L, ABYSS_C)):
    """A glowing deep-sea light spot (flat, no ink)."""
    out = f'    <circle cx="{x:.1f}" cy="{y:.1f}" r="{r * 1.6:.1f}" fill="{tones[0]}" opacity="0.45"/>\n'
    out += f'    <circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{tones[1]}"/>\n'
    out += f'    <circle cx="{x - r * 0.25:.1f}" cy="{y - r * 0.25:.1f}" r="{r * 0.45:.1f}" fill="{tones[2]}"/>\n'
    return out


def bone_spike(base_a, base_b, tip, color=BONE, w=3.5, shade=BONE_L):
    mid = ((base_a[0] + base_b[0]) / 2, (base_a[1] + base_b[1]) / 2)
    s = f'  <path d="{d_of([base_a, tip, base_b])}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'
    s += f'  <path d="{d_of([base_a, tip, mid])}" fill="{shade}" opacity="0.7"/>\n'
    return s


def hooked(root, ang, length, width, color=BONE, curl=28.0, w=3.0):
    """A hooked spike growing from `root` along `ang` degrees, its tip bending by `curl` degrees."""
    a = math.radians(ang)
    b = math.radians(ang + curl)
    nx, ny = -math.sin(a), math.cos(a)
    mid = (root[0] + math.cos(a) * length * 0.6, root[1] + math.sin(a) * length * 0.6)
    tip = (mid[0] + math.cos(b) * length * 0.45, mid[1] + math.sin(b) * length * 0.45)
    pts = [(root[0] + nx * width / 2, root[1] + ny * width / 2), (mid[0] + nx * width * 0.2, mid[1] + ny * width * 0.2), tip,
           (mid[0] - nx * width * 0.25, mid[1] - ny * width * 0.25), (root[0] - nx * width / 2, root[1] - ny * width / 2)]
    s = f'  <path d="{d_of(pts)}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'
    s += f'  <path d="{d_of([pts[0], pts[1], tip, mid])}" fill="#FFFFFF" opacity="0.28"/>\n'
    return s


def scale_rows(x0, x1, ymax, step, base, light, dark, rows_dark=None, size=1.0):
    """Overlapping armour scales (rounded shields) in offset rows; the ones off the spine darker."""
    out = ""
    row = 0
    x = x0
    while x > x1:
        for k in range(-6, 7):
            y = k * step * 0.9 + (step * 0.45 if row % 2 else 0)
            if abs(y) > ymax:
                continue
            c = light if abs(y) < step * 0.8 else (dark if abs(y) > ymax * 0.62 else base)
            s = size * step
            sc = catmull([(x, y - s * 0.55), (x - s * 0.9, y - s * 0.45), (x - s * 1.1, y), (x - s * 0.9, y + s * 0.45), (x, y + s * 0.55),
                          (x + s * 0.2, y)], True, 3)
            out += fill(sc, c) + line([(x - s * 1.05, y + s * 0.1), (x - s * 0.7, y + s * 0.45), (x, y + s * 0.5)], rows_dark or dark, 1.4)
        x -= step * 0.95
        row += 1
    return out


def glow_eyes(species, cx, cy, r, slant, note, brow, iris, rim, core, pupil, slit_h=False):
    """Fierce glowing eyes under a heavy brow (never sleepy, never cute)."""
    view = f"{cx - 30} {cy - 30} 60 60"
    piv = f"{cx} {cy}"

    def almond(w, h):
        pts = [(-w, 0), (-w * 0.3, -h), (w * 0.6, -h * 0.8), (w, -h * 0.1), (w * 0.4, h * 0.6), (-w * 0.5, h * 0.55)]
        return tf(catmull(pts, True, 4), cx, cy, 1.0, slant)

    def brow_pts(dy):
        pts = [(-r * 1.5, -r * 0.4 + dy), (r * 1.3, -r * 1.1 + dy), (r * 1.4, -r * 0.55 + dy), (-r * 1.2, r * 0.05 + dy)]
        return tf(pts, cx, cy, 1.0, slant)

    if slit_h:  # the Kraken's wide horizontal bar of a pupil
        pup = tf([(-r * 0.55, -r * 0.12), (r * 0.6, -r * 0.16), (r * 0.6, r * 0.12), (-r * 0.55, r * 0.14)], cx + r * 0.1, cy, 1.0, slant)
    else:
        pup = tf([(-r * 0.12, -r * 0.42), (r * 0.12, -r * 0.42), (r * 0.08, r * 0.38), (-r * 0.08, r * 0.38)], cx + r * 0.2, cy, 1.0, slant)
    socket = f'  <path d="{d_of(almond(r * 1.25, r * 0.95))}" fill="{INK}"/>\n'
    glow = (f'  <path d="{d_of(almond(r * 1.05, r * 0.72))}" fill="{rim}"/>\n'
            f'  <path d="{d_of(almond(r * 0.85, r * 0.5))}" fill="{iris}"/>\n')
    pupil_svg = f'  <path d="{d_of(pup)}" fill="{pupil}"/>\n'
    brow_svg = f'  <path d="{d_of(brow_pts(-r * 0.25))}" fill="{brow}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    write(species, "eye_open", plain(view, piv, f"{note} left eye: glowing glare under a heavy brow.", socket + glow + pupil_svg + brow_svg))
    closed = (f'  <path d="{d_of(almond(r * 1.25, r * 0.55))}" fill="{INK}"/>\n'
              f'  <path d="{d_of(almond(r * 1.0, r * 0.26))}" fill="{rim}"/>\n'
              f'  <path d="{d_of(almond(r * 0.8, r * 0.12))}" fill="{iris}"/>\n')
    write(species, "eye_closed", plain(view, piv, f"{note} left eye, narrowed (blink).",
                                       closed + f'  <path d="{d_of(brow_pts(r * 0.05))}" fill="{brow}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'))
    write(species, "eye_happy", plain(view, piv, f"{note} left eye: same glare (no happy face).", socket + glow + pupil_svg + brow_svg))
    focus = (socket + f'  <path d="{d_of(almond(r * 1.1, r * 0.8))}" fill="{iris}"/>\n'
             f'  <path d="{d_of(almond(r * 0.9, r * 0.58))}" fill="{core}"/>\n'
             f'  <path d="{d_of(almond(r * 0.5, r * 0.28))}" fill="#FFFFFF"/>\n' + brow_svg)
    write(species, "eye_focus", plain(view, piv, f"{note} left eye, attacking: blazing.", focus))


def fang(a, b, tip, color=BONE_L, w=2.4):
    return f'  <path d="{d_of([a, tip, b])}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'


# =============================================================================================
# LEVIATHAN - the ancient serpent of the abyss
# =============================================================================================
def leviathan():
    sp = "leviathan"
    sil = catmull([(58, 0), (48, -30), (16, -44), (-40, -46), (-100, -40), (-150, -26), (-168, 0), (-150, 26), (-100, 40),
                   (-40, 46), (16, 44), (48, 30)], True, 5)
    shade = ""
    for sg in (-1, 1):  # the pale belly showing at the flanks, the dark sides
        shade += fill(catmull([(-166, sg * 12), (-120, sg * 40), (-40, sg * 50), (40, sg * 38), (-30, sg * 40), (-110, sg * 32)]), BELLY)
        shade += fill(catmull([(-160, sg * 6), (-110, sg * 30), (-40, sg * 38), (36, sg * 28), (-30, sg * 26), (-110, sg * 18)]), LV_D)
    shade += scale_rows(50, -165, 34, 14, LV, LV_L, LV_D, LV_DD)
    # bony armour plates down the spine (under the dorsal spines)
    for k in range(7):
        x = 44 - k * 30
        pl = catmull([(x, -12), (x - 22, -15), (x - 28, 0), (x - 22, 15), (x, 12), (x + 6, 0)], True, 3)
        shade += fill(pl, BONE_D) + fill(scale_about(pl, 0.62, -1), BONE, ' opacity="0.85"')
    # photophores: rows of abyssal lights down each flank
    for sg in (-1, 1):
        for k in range(8):
            x = 34 - k * 25
            shade += photophore(x, sg * (30 - abs(k - 3) * 1.2), 3.2)
    shade += glow_line([(52, 0), (10, 1), (-60, -1), (-150, 0)], 0.5)
    write(sp, "body", part("-180 -70 250 140", "0 0", "ELYMON Leviathan - long armoured serpent body: abyssal scales, bone plates, photophores.",
                           d_of(sil), LV, shade, 12))
    # --- back: the great dorsal spines (bone rays, dark webbing between them), sweeping back
    back = ""
    # a row of great hooked bone spines, alternating to either side of the spine, biggest over the shoulders
    for i, x in enumerate((30, 2, -26, -54, -82, -110, -138)):
        sg = 1 if i % 2 else -1
        size = 64 - abs(i - 1.5) * 6
        back += hooked((x, sg * 4), 180 + sg * 56, size, 18 - i * 0.9, BONE, -sg * 30, 3.6)
    write(sp, "back", plain("-230 -60 300 120", "0 0", "Leviathan - great dorsal spines: bone rays, dark webbing, abyssal light.", back))
    # --- head: long bony head, terrifying jaws lined with fangs, glowing seam where the jaws meet
    hsil = catmull([(-8, 0), (0, -32), (24, -46), (54, -48), (90, -32), (126, -20), (150, -10), (158, 0), (150, 10), (126, 20),
                    (90, 32), (54, 48), (24, 46), (0, 32)], True, 5)
    hsh = fill(catmull([(6, -24), (50, -30), (100, -16), (50, -10)]), LV_L) + fill(mirror(catmull([(6, -24), (50, -30), (100, -16), (50, -10)])), LV_D)
    for sg in (-1, 1):
        hsh += fill([(36, sg * 30), (92, sg * 12), (98, sg * 17), (44, sg * 36)], BONE_D)  # brow ridges of bone
        hsh += fill([(40, sg * 29), (92, sg * 13), (94, sg * 15), (44, sg * 32)], BONE)
        for k in range(5):  # jaw scutes
            x = 70 + k * 16
            hsh += line([(x, sg * (22 - k * 2)), (x + 8, sg * (16 - k * 2))], LV_DD, 1.8)
    hsh += glow_line([(14, 0), (60, -1), (110, 0)], 0.55)
    # the mouth seam glowing between the jaws, nostril ridges at the snout
    for sg in (-1, 1):
        hsh += glow_line([(64, sg * 26), (110, sg * 17), (148, sg * 7)], 0.5)
        hsh += fill([(132, sg * 4), (146, sg * 3), (146, sg * 6), (132, sg * 8)], LV_DD)
    after = ""
    for sg in (-1, 1):  # fangs jutting out over the lips
        for i, x in enumerate((76, 92, 108, 122, 136)):
            y = sg * (24 - i * 3.6)
            after += fang((x - 4, y), (x + 4, y - sg * 0.5), (x + 1, y + sg * (9 - i)), BONE_L, 2.2)
    write(sp, "head", part("-40 -60 210 120", "22 0", "Leviathan - long bony head: brow ridges, fangs over the lips, glowing jaw seam.",
                           d_of(hsil), LV, hsh, 11, after))
    # --- crest: crown of bone horns sweeping back + spines on the jaw hinge (static)
    crest = ""
    for sg in (-1, 1):
        # a great ridged horn sweeping out from the brow then back, well clear of the skull
        horn = catmull([(50, sg * 30), (30, sg * 62), (0, sg * 84), (-40, sg * 96), (-12, sg * 76), (12, sg * 52), (26, sg * 34)], True, 3)
        crest += f'  <path d="{d_of(horn)}" fill="{BONE}" stroke="{INK}" stroke-width="4.5" stroke-linejoin="round"/>\n'
        crest += f'  <path d="{d_of(catmull([(46, sg * 32), (26, sg * 62), (-4, sg * 82), (16, sg * 56)], True, 3))}" fill="{BONE_L}" opacity="0.85"/>\n'
        crest += f'  <path d="{d_of(catmull([(-16, sg * 86), (-40, sg * 96), (-20, sg * 80)], True, 3))}" fill="{BONE_D}"/>\n'
        for k in range(5):  # ridges on the horn
            t = 0.15 + k * 0.16
            px, py = 46 - t * 80, sg * (32 + t * 60)
            crest += line([(px - 6, py - sg * 2), (px + 4, py + sg * 6)], BONE_D, 2.0)
        crest += hooked((18, sg * 34), sg * 140 if sg > 0 else -140, 30, 9)
        crest += hooked((-2, sg * 30), sg * 160 if sg > 0 else -160, 26, 8)
    crest += hooked((4, 0), 180, 34, 10)
    write(sp, "crest", plain("-100 -110 170 220", "22 0", "Leviathan - two great ridged bone horns sweeping out and back, hooked spines (static).", crest))
    glow_eyes(sp, 74, -20, 9, 26, "Leviathan -", BONE_D, ABYSS, "#123C8C", ABYSS_C, GULLET)
    # --- wing: a spiny pectoral fin (rays + translucent abyss-blue webbing)
    rays = [(-60, -70), (-84, -78), (-108, -74), (-126, -60), (-136, -44)]
    wsil = catmull([(-40, -30), (-48, -52)] + rays + [(-120, -36), (-80, -30)], True, 3)
    wsh = fill(catmull([(-48, -38), (-72, -66), (-112, -68), (-128, -48), (-96, -36)]), "#2A6EA0")
    wsh += fill(catmull([(-60, -42), (-84, -62), (-112, -58), (-104, -42)]), "#4C98C8", ' opacity="0.8"')
    for tip in rays:
        wsh += line([(-44, -34), tip], LV_DD, 5) + line([(-44, -34), tip], BONE_D, 2.2)
    wafter = ""
    for tip in rays:
        wafter += bone_spike((tip[0] + 5, tip[1] + 3), (tip[0] - 4, tip[1] + 6), (tip[0] - 10, tip[1] - 12), BONE, 2.6)
    write(sp, "wing", part("-190 -130 170 120", "-42 -32", "Leviathan - spiny pectoral fin: bone rays, abyss-blue webbing, hooked tips.",
                           d_of(wsil), "#1F5A88", wsh, 9, wafter))
    # --- tail: long serpentine tail with a fin ridge and a spiked fluke
    pts_t, pts_b = [], []
    for i in range(18):
        t = i / 17
        x = -150 - t * 170
        w = 22 * (1 - t) ** 0.9 + 4
        pts_t.append((x, -w))
        pts_b.append((x, w))
    tsil = pts_t + pts_b[::-1]
    tsh = scale_rows(-150, -320, 20, 11, LV, LV_L, LV_D, LV_DD)
    tsh += glow_line([(-152, 0), (-250, 1), (-316, 0)], 0.45)
    for k in range(5):
        tsh += photophore(-168 - k * 30, (-1) ** k * 12, 2.4)
    tafter = ""
    for i, x in enumerate((-176, -206, -236, -266)):
        tafter += bone_spike((x + 6, -2), (x + 6, 2), (x - 26 + i * 3, (-1) ** i * 6), BONE, 2.8)
    fluke = catmull([(-312, 0), (-336, -34), (-366, -42), (-350, -8), (-372, 0), (-350, 8), (-366, 42), (-336, 34)], True, 3)
    tafter += f'  <path d="{d_of(fluke)}" fill="#1F5A88" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
    tafter += f'  <path d="{d_of(catmull([(-318, 0), (-338, -24), (-356, -30), (-344, -6)], True, 3))}" fill="#4C98C8" opacity="0.8"/>\n'
    for (tx, ty) in ((-366, -42), (-372, 0), (-366, 42)):
        tafter += line([(-318, 0), (tx + 6, ty * 0.85)], BONE_D, 2.2)
    write(sp, "tail", part("-390 -60 250 120", "-152 0", "Leviathan - long armoured tail: fin spines, photophores, a spiked fluke.",
                           d_of(tsil), LV, tsh, 9, tafter))


# =============================================================================================
# KRAKEN - the terror of the deep
# =============================================================================================
def kraken():
    sp = "kraken"
    # --- body: the armoured mantle, swelling back behind the head
    sil = catmull([(46, 0), (40, -38), (14, -54), (-34, -58), (-86, -48), (-124, -26), (-136, 0), (-124, 26), (-86, 48),
                   (-34, 58), (14, 54), (40, 38)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-134, sg * 8), (-100, sg * 40), (-34, sg * 56), (30, sg * 42), (-30, sg * 34), (-96, sg * 24)]), KR_D)
    for k in range(14):  # mottled flesh
        x = 30 - (k * 37) % 150
        y = ((k * 53) % 90) - 45
        shade += fill(catmull([(x, y - 4), (x - 6, y), (x, y + 4), (x + 5, y)], True, 3), KR_DD, ' opacity="0.6"')
    # overlapping armour plates (a nautilus-like helmet down the mantle), abyssal light in the seams
    for k in range(5):
        x = 34 - k * 34
        w = 44 - abs(k - 1.5) * 6
        pl = catmull([(x, -w * 0.6), (x - 30, -w * 0.75), (x - 40, 0), (x - 30, w * 0.75), (x, w * 0.6), (x + 8, 0)], True, 3)
        shade += fill(pl, PLATE) + fill(scale_about(pl, 0.7, -1), PLATE_L) + fill(scale_about(pl, 0.35, -1), PLATE_H, ' opacity="0.6"')
        shade += glow_line([(x + 6, -w * 0.5), (x + 9, 0), (x + 6, w * 0.5)], 0.45)
    write(sp, "body", part("-150 -70 210 140", "0 0", "ELYMON Kraken - armoured mantle: plum flesh, steel nautilus plates, abyssal seams.",
                           d_of(sil), KR, shade, 12))
    # --- back: a ridge of hooked spikes down the mantle + spikes on the flanks of the plates
    back = ""
    for i, x in enumerate((20, -14, -48, -82, -112)):
        back += hooked((x, 0), 180, 34 - abs(i - 1.5) * 4, 12, "#D8E4EE", 30 if i % 2 else -30)
    for sg in (-1, 1):
        for i, x in enumerate((0, -40, -80)):
            back += hooked((x, sg * 40), sg * 120 if sg > 0 else -120, 22, 8, "#C4D2E2", sg * 26)
    write(sp, "back", plain("-180 -90 240 180", "0 0", "Kraken - hooked spikes down the mantle and on the armour plates.", back))
    # --- head: the armoured brow over the arms; a hooked beak at the front
    hsil = catmull([(-10, 0), (-4, -38), (20, -52), (52, -46), (76, -28), (86, 0), (76, 28), (52, 46), (20, 52), (-4, 38)], True, 5)
    hsh = fill(catmull([(0, -30), (30, -42), (64, -30), (40, -14)]), KR_L) + fill(mirror(catmull([(0, -30), (30, -42), (64, -30), (40, -14)])), KR_D)
    for sg in (-1, 1):  # heavy brow plates over the eyes
        bp = [(16, sg * 22), (54, sg * 42), (70, sg * 30), (34, sg * 14)]
        hsh += fill(bp, PLATE) + fill([(18, sg * 22), (52, sg * 38), (58, sg * 34), (30, sg * 20)], PLATE_L)
    hsh += fill(catmull([(10, -12), (40, -16), (60, 0), (40, 16), (10, 12)]), PLATE)
    hsh += fill(catmull([(14, -8), (40, -11), (52, 0), (40, 4), (14, 4)]), PLATE_H, ' opacity="0.6"')
    hsh += glow_line([(0, 0), (30, 0), (56, 0)], 0.45)
    after = ""
    beak = [(76, -9), (98, -3), (104, 4), (92, 2), (78, 9)]  # the hooked beak
    after += f'  <path d="{d_of(beak)}" fill="#2A1C26" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    after += f'  <path d="{d_of([(78, -7), (96, -2), (100, 2), (82, -1)])}" fill="#5A4458"/>\n'
    for sg in (-1, 1):
        after += hooked((48, sg * 44), sg * 110 if sg > 0 else -110, 22, 9, "#D8E4EE", sg * 30)
    write(sp, "head", part("-40 -80 170 160", "24 0", "Kraken - armoured brow plates over the eyes, abyssal seam, hooked beak.",
                           d_of(hsil), KR, hsh, 11, after))
    glow_eyes(sp, 52, -30, 10, 18, "Kraken -", PLATE, AMBER, "#C2561C", AMBER_C, "#2B0A00", True)
    # --- arm: one great tentacle (root at the right, reaching -X): armour plates and hooked spikes on the top
    #     edge, a row of big suckers along the bottom edge, a curled tip
    n = 26
    cen = []
    widths = []
    for i in range(n):
        t = i / (n - 1)
        x = -t * 200
        y = 6 * math.sin(t * 3.0) * t
        if t > 0.85:  # the curled tip
            u = (t - 0.85) / 0.15
            x = -170 - math.sin(u * 2.2) * 26
            y = y - (1 - math.cos(u * 2.2)) * 16
        cen.append((x, y))
        widths.append(19 * (1 - t) ** 0.8 + 2.5)
    top = [(x, y - w) for (x, y), w in zip(cen, widths)]
    bot = [(x, y + w) for (x, y), w in zip(cen, widths)]
    asil = top + bot[::-1]
    ash = ""
    ash += fill([(x, y - w * 0.2) for (x, y), w in zip(cen, widths)] + [(x, y - w) for (x, y), w in zip(cen, widths)][::-1], KR_L)
    ash += fill([(x, y + w * 0.35) for (x, y), w in zip(cen, widths)] + [(x, y + w) for (x, y), w in zip(cen, widths)][::-1], "#C8A6C2")
    ash += glow_line([(x, y - w * 0.1) for (x, y), w in zip(cen[:20], widths[:20])], 0.4)
    aafter = ""
    for i in range(1, n - 3, 2):  # suckers along the underside
        (x, y), w = cen[i], widths[i]
        r = w * 0.36
        aafter += f'  <ellipse cx="{x:.1f}" cy="{y + w * 0.62:.1f}" rx="{r:.1f}" ry="{r * 0.82:.1f}" fill="{SUCK}" stroke="{INK}" stroke-width="1.6"/>\n'
        aafter += f'  <ellipse cx="{x:.1f}" cy="{y + w * 0.62 + 0.4:.1f}" rx="{r * 0.46:.1f}" ry="{r * 0.36:.1f}" fill="{SUCK_D}"/>\n'
    for i in range(2, n - 6, 3):  # armour plates with hooked spikes on top
        (x, y), w = cen[i], widths[i]
        plate = [(x + w * 0.6, y - w * 0.95), (x - w * 0.7, y - w * 1.05), (x - w * 0.8, y - w * 0.35), (x + w * 0.5, y - w * 0.3)]
        aafter += f'  <path d="{d_of(plate)}" fill="{PLATE}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
        aafter += f'  <path d="{d_of(plate[:2] + [(x - w * 0.4, y - w * 0.7)])}" fill="{PLATE_L}"/>\n'
        aafter += hooked((x - w * 0.1, y - w * 1.0), -120, w * 1.1 + 4, w * 0.5 + 2, "#D8E4EE", -30, 2.0)
    write(sp, "arm", part("-230 -50 240 100", "0 0", "Kraken - one great arm (drawn 8 times, each on its own): plates, hooked spikes, suckers, curled tip.",
                          d_of(asil), KR, ash, 7, aafter))


# =============================================================================================
# HIPPOCAMPUS - the sea warhorse
# =============================================================================================
def coral(x, y, ang, s):
    """A coral / sea-crystal growth (solid, inked): a crystal blade and a forked twig of coral."""
    a = math.radians(ang)
    out = ""
    blade = tf([(0, -4 * s), (14 * s, -3 * s), (20 * s, 0), (14 * s, 3 * s), (0, 4 * s)], x, y, 1.0, ang)
    out += f'  <path d="{d_of(blade)}" fill="{XTAL}" stroke="{INK}" stroke-width="2.2" stroke-linejoin="round"/>\n'
    out += f'  <path d="{d_of(blade[:3] + [(x + math.cos(a) * 4 * s, y + math.sin(a) * 4 * s)])}" fill="{XTAL_L}"/>\n'
    twig = tf([(0, 3 * s), (8 * s, 8 * s), (12 * s, 14 * s), (10 * s, 6 * s), (16 * s, 9 * s), (8 * s, 2 * s)], x, y, 1.0, ang)
    out += f'  <path d="{d_of(twig)}" fill="{CORAL}" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    return out


def hippocampus():
    sp = "hippocampus"
    # --- body: the warhorse chest and barrel (the fish tail grows out of the back of it)
    sil = catmull([(66, 0), (58, -40), (30, -58), (-6, -56), (-40, -40), (-70, -24), (-80, 0), (-70, 24), (-40, 40),
                   (-6, 56), (30, 58), (58, 40)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-78, sg * 8), (-50, sg * 36), (0, sg * 48), (50, sg * 34), (0, sg * 30), (-50, sg * 22)]), HP_D)
        # the muscles of the shoulders
        shade += fill(catmull([(54, sg * 16), (34, sg * 48), (0, sg * 46), (20, sg * 18)]), HP_L, ' opacity="0.8"')
    shade += scale_rows(56, -78, 36, 12, HP, HP_L, HP_D, HP_DD)
    shade += glow_line([(56, 0), (10, 1), (-76, 0)], 0.5, (HP_DD, TURQ, FOAM))
    for sg in (-1, 1):
        shade += glow_line([(40, sg * 24), (0, sg * 34), (-40, sg * 30)], 0.4, (HP_DD, TURQ, FOAM))
    after = ""
    for sg in (-1, 1):  # sea-crystal and coral growths on the shoulders and flanks (dangerous)
        after += coral(30, sg * 52, sg * 100 if sg > 0 else -100, 1.0)
        after += coral(-24, sg * 48, sg * 120 if sg > 0 else -120, 0.85)
    write(sp, "body", part("-100 -80 180 160", "0 0", "ELYMON Hippocampus - warhorse chest in sea-scale armour, turquoise light, coral and crystal growths.",
                           d_of(sil), HP, shade, 12, after))
    # --- back: crystal blades along the spine
    back = ""
    for i, x in enumerate((30, 6, -18, -44, -68)):
        back += coral(x, 0, 180 + (-1) ** i * 10, 1.25 - i * 0.08)
    write(sp, "back", plain("-120 -50 180 100", "0 0", "Hippocampus - sea-crystal blades and coral along the spine.", back))
    # --- head: a long horse head seen from above, armoured face plate, flared nostrils
    # a horse head from above: broad jowls behind the eyes, a long face tapering to a flared muzzle
    hsil = catmull([(-16, 0), (-10, -30), (18, -40), (48, -38), (80, -24), (116, -17), (144, -20), (160, -12), (164, 0), (160, 12),
                    (144, 20), (116, 17), (80, 24), (48, 38), (18, 40), (-10, 30)], True, 5)
    hsh = fill(catmull([(6, -20), (44, -24), (96, -12), (44, -8)]), HP_L) + fill(mirror(catmull([(6, -20), (44, -24), (96, -12), (44, -8)])), HP_D)
    chanfron = catmull([(20, -10), (70, -12), (120, -8), (130, 0), (120, 8), (70, 12), (20, 10)], True, 3)  # face armour
    hsh += fill(chanfron, HP_D) + fill(scale_about(chanfron, 0.8, -1), HP_H, ' opacity="0.55"')
    for x in (40, 62, 84, 106):
        hsh += line([(x, -9), (x + 6, 0), (x, 9)], HP_DD, 1.6)
    hsh += glow_line([(24, 0), (70, 0), (118, 0)], 0.45, (HP_DD, TURQ, FOAM))
    for sg in (-1, 1):
        hsh += fill([(128, sg * 6), (140, sg * 4), (140, sg * 9), (128, sg * 12)], HP_DD)  # nostrils
        hsh += fill([(30, sg * 22), (80, sg * 16), (84, sg * 22), (36, sg * 30)], HP_D)  # cheek plates
    after = coral(64, 0, 180, 0.9)  # a crystal blade on the brow
    write(sp, "head", part("-30 -50 190 100", "24 0", "Hippocampus - long warhorse head: armoured face plate, cheek plates, flared nostrils.",
                           d_of(hsil), HP, hsh, 11, after))
    # --- ear: a spiky fin ear swept back (left; mirrored)
    esil = catmull([(30, -26), (10, -44), (-20, -62), (-12, -46), (-30, -50), (-10, -38), (-24, -36), (4, -24)], True, 3)
    esh = fill(catmull([(24, -28), (4, -42), (-14, -54), (2, -34)]), HP_H)
    esh += line([(28, -27), (-18, -60)], HP_DD, 1.8) + line([(22, -28), (-26, -48)], HP_DD, 1.6) + line([(16, -27), (-20, -36)], HP_DD, 1.4)
    eafter = bone_spike((-14, -58), (-20, -54), (-28, -70), CORAL_L, 2.2, "#FFFFFF")
    write(sp, "ear", part("-40 -80 80 64", "26 -26", "Hippocampus - big fin ear at the poll, spiked rays swept back, coral tip.", d_of(esil), HP_L, esh, 6, eafter))
    # --- crest: a mane of living water flowing back from the brow down the neck (energy, no ink)
    crest = ""
    for j, (y0, ln, ph, w) in enumerate(((0, 140, 0.0, 22), (-8, 120, 1.2, 16), (8, 120, 2.4, 16), (-14, 96, 0.6, 12), (14, 96, 1.8, 12))):
        crest += ribbon(wave((40, y0), 180 + (y0 * 0.6), ln, 10, 14, ph), w, (AQUA, TURQ, "#9AF4EC", FOAM))
    for k in range(10):  # droplets flicking off the mane
        x = 20 - k * 13
        y = ((-1) ** k) * (10 + (k % 3) * 6)
        crest += f'  <circle cx="{x:.1f}" cy="{y:.1f}" r="{2.6 - (k % 3) * 0.5:.1f}" fill="{FOAM}" opacity="0.85"/>\n'
    write(sp, "crest", plain("-110 -50 200 100", "24 0", "Hippocampus - mane of living water streaming back over the neck (no ink).", crest))
    glow_eyes(sp, 84, -16, 8, 24, "Hippocampus -", HP_D, TURQ, "#0E7A80", FOAM, HP_DD)
    # --- paw: an armoured hoof with a fin at the fetlock
    hoof = catmull([(-16, 0), (-12, -14), (6, -17), (20, -12), (25, 0), (20, 12), (6, 17), (-12, 14)], True, 4)
    fsh = fill(catmull([(4, -12), (16, -8), (20, 0), (16, 8), (4, 12), (10, 0)]), "#2A3A44")
    fsh += fill(catmull([(-8, -8), (4, -11), (8, -4), (-4, -2)]), HP_H)
    pafter = f'  <path d="{d_of([(-12, -6), (-28, -14), (-22, 0), (-28, 14), (-12, 6)])}" fill="{HP_L}" stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    write(sp, "paw", part("-32 -20 60 40", "0 0", "Hippocampus - armoured hoof, fetlock fin.", d_of(hoof), HP, fsh, 7, pafter))
    # --- wing: a sharp pectoral fin (teal webbing, coral-tipped spines)
    rays = [(-70, -64), (-92, -70), (-112, -62), (-124, -46)]
    wsil = catmull([(-44, -30), (-54, -50)] + rays + [(-108, -36), (-76, -30)], True, 3)
    wsh = fill(catmull([(-52, -36), (-78, -58), (-108, -56), (-116, -42), (-86, -34)]), "#3CB8C4", ' opacity="0.9"')
    for tip in rays:
        wsh += line([(-48, -32), tip], HP_DD, 4.5) + line([(-48, -32), tip], HP_H, 2)
    wafter = ""
    for tip in rays:
        wafter += bone_spike((tip[0] + 4, tip[1] + 3), (tip[0] - 3, tip[1] + 5), (tip[0] - 9, tip[1] - 10), CORAL_L, 2.4, "#FFFFFF")
    write(sp, "wing", part("-150 -90 120 70", "-46 -32", "Hippocampus - sharp flank fin behind the front legs: teal webbing, coral-tipped spines.",
                           d_of(wsil), "#2A98A8", wsh, 8, wafter))
    # --- tail: the great fish tail (scaled, a fin ridge) ending in a wide forked fluke
    pts_t, pts_b = [], []
    for i in range(18):
        t = i / 17
        x = -60 - t * 190
        w = 34 * (1 - t) ** 0.85 + 7
        pts_t.append((x, -w))
        pts_b.append((x, w))
    tsil = pts_t + pts_b[::-1]
    tsh = scale_rows(-60, -250, 30, 11, HP, HP_L, HP_D, HP_DD)
    tsh += glow_line([(-62, 0), (-170, 1), (-246, 0)], 0.45, (HP_DD, TURQ, FOAM))
    tafter = ""
    for i, x in enumerate((-90, -126, -162, -198)):
        tafter += coral(x, 0, 180 + (-1) ** i * 8, 0.95 - i * 0.12)
    fluke = catmull([(-244, 0), (-270, -36), (-310, -60), (-296, -18), (-318, 0), (-296, 18), (-310, 60), (-270, 36)], True, 3)
    tafter += f'  <path d="{d_of(fluke)}" fill="#2A98A8" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
    tafter += f'  <path d="{d_of(catmull([(-250, 0), (-272, -28), (-300, -44), (-286, -10)], True, 3))}" fill="{HP_H}" opacity="0.7"/>\n'
    for (tx, ty) in ((-310, -60), (-300, -30), (-318, 0), (-300, 30), (-310, 60)):
        tafter += line([(-250, 0), (tx + 4, ty * 0.9)], HP_DD, 2)
    for (tx, ty) in ((-310, -60), (-310, 60)):
        tafter += bone_spike((tx + 6, ty * 0.92), (tx + 2, ty * 0.98), (tx - 10, ty * 1.08), CORAL, 2.2, CORAL_L)
    write(sp, "tail", part("-330 -70 280 140", "-62 0", "Hippocampus - great fish tail: sea scales, coral blades, a wide forked fluke.",
                           d_of(tsil), HP, tsh, 9, tafter))


def main():
    leviathan()
    kraken()
    hippocampus()
    print("tidal rigs written")


if __name__ == "__main__":
    main()
