"""Mythical Pets, VENOM batch (2026-12-13): rigs of the Hydra, the Basilisk and the Manticore.

assets/svg/pets/<id>/a/<part>.svg, same rig format as every pet (gen_mythic_pets_svg.py): pet-centred, facing +X,
+Y = the pet's right, data-units 4 (art radius 30 = 120 units), pivots in pet space, shading clipped to the
silhouette, one ink outline (#2B1D1A) drawn last.

After the owner's three reference images:
  Hydra      a colossal swamp serpent: dark grey-green scales, a pale olive ribbed belly, spiked frills, yellow
             eyes, red open mouths with long fangs; four heads on long necks from one long python body (owner 2026-12-13). Brief adds
             glowing venom sacs. Each head is its own shape (no copy-paste): the centre head is the biggest, horned,
             with a wide frill; the inner pair are slender with long fangs; the outer pair blunt, crested, jaws wide.
  Basilisk   a long green serpent-king: a red rooster comb, a hooked yellow beak of a snout, a red wattle, fangs,
             two clawed forelimbs, spines behind the head; eyes glow toxic green (brief; the image eye is orange).
  Manticore  a lion: brown shaggy fur, a spiky dark-red mane, a snarling face, red eyes; a huge dark segmented
             scorpion tail arched over its back, the stinger forward. No wings (as in the image). Brief adds dark
             chitin armour plates and venom spikes on the shoulders and back, colours dark red, black, venom violet.

Venom-only parts (gfx/PetRig.cpp, render/PetRenderer.cpp):
  neck   (Hydra) one long neck, root at the right (x = 0) reaching -X, drawn five times on its own springs.
  head   (Hydra) the centre head, pivot = its neck joint at (0, 0); head2 = the inner left head, head3 = the outer
         left head (both mirrored for the right side).
  tail   (Manticore) the scorpion tail: drawn over the body, from the rump forward over the back.

Run:  python tools/gen_venom_pets_svg.py </dev/null
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mythic_pets_svg import INK, catmull, d_of, fill, inked, line, mirror, part, plain, scale_about, tf, write  # noqa: E402
from gen_tidal_pets_svg import glow_eyes, hooked, scale_rows  # noqa: E402

# venom glow (energy, no ink)
TOX_D = "#3A7418"
TOX = "#8ED23A"
TOX_L = "#C8F27A"
TOX_C = "#EFFFC8"
VIO_D = "#3E1856"
VIO = "#7430A2"
VIO_L = "#B070E6"
VIO_C = "#E8C8FF"
BONE = "#E4DCC2"
BONE_L = "#F8F2E0"
MOUTH = "#9A1E26"
MOUTH_L = "#D2404A"
TONGUE = "#E2607A"
# Hydra: dark grey-green scales, pale olive belly
HY = "#46533A"
HY_D = "#2E3826"
HY_DD = "#1C2416"
HY_L = "#61714C"
HY_H = "#86946A"
HY_BELLY = "#A8A878"
FRILL = "#34402A"
FRILL_L = "#56664A"
# Basilisk: serpent green, red comb, yellow beak
BS = "#3E6E2E"
BS_D = "#28501E"
BS_DD = "#173214"
BS_L = "#5C9240"
BS_H = "#8CBC5C"
BS_BELLY = "#CEC67E"
COMB = "#C42A28"
COMB_D = "#7E1418"
COMB_L = "#F05A48"
BEAK = "#D8A23A"
BEAK_D = "#9C6A1E"
BEAK_L = "#F4CC5E"
# Manticore: brown lion fur, dark red mane, black chitin with a violet sheen
MF = "#7E4C2A"
MF_D = "#56321C"
MF_DD = "#38200F"
MF_L = "#A06C3E"
MF_H = "#C48E58"
MANE = "#5A2218"
MANE_D = "#36120C"
MANE_L = "#843424"
MANE_H = "#A84A2E"
CHI = "#2C2434"
CHI_D = "#18121E"
CHI_L = "#48394F"
CHI_H = "#6E5A7C"


def glow_spot(x, y, rx, ry, tones=(TOX_D, TOX, TOX_L, TOX_C), rot=0.0):
    """A glowing venom sac / gland (energy, flat tones, no ink)."""
    out = ""
    for i, c in enumerate(tones):
        k = 1.0 - i * 0.24
        pts = tf(catmull([(-rx * k, 0), (0, -ry * k), (rx * k, 0), (0, ry * k)], True, 5), x - i * rx * 0.06, y - i * ry * 0.08, 1.0, rot)
        out += fill(pts, c, ' opacity="0.9"' if i == 0 else "")
    return out


def venom_line(pts, w=1.0, tones=(VIO_D, VIO, VIO_L)):
    return line(pts, tones[0], 6 * w) + line(pts, tones[1], 3.4 * w) + line(pts, tones[2], 1.3 * w)


def fang(a, b, tip, color=BONE_L, w=2.2):
    return f'  <path d="{d_of([a, tip, b])}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'


def drip(x, y, length, w=3.0):
    """A drop of venom hanging off a fang (energy)."""
    return (line([(x, y), (x + length * 0.4, y + length * 0.1), (x + length, y + length * 0.05)], TOX_D, w * 1.6)
            + line([(x, y), (x + length * 0.4, y + length * 0.1), (x + length, y + length * 0.05)], TOX, w)
            + f'    <circle cx="{x + length + 1.5:.1f}" cy="{y + length * 0.05:.1f}" r="{w * 0.9:.1f}" fill="{TOX_L}"/>\n')


def strip(n, length, w0, w1, wobble=0.0, root_x=0.0):
    """A tapering strip from x = root_x reaching -X: centre line and half widths."""
    cen, widths = [], []
    for i in range(n):
        t = i / (n - 1)
        cen.append((root_x - t * length, wobble * math.sin(t * math.pi * 1.5) * t))
        widths.append(w0 + (w1 - w0) * t)
    return cen, widths


def strip_sil(cen, widths):
    top = [(x, y - w) for (x, y), w in zip(cen, widths)]
    bot = [(x, y + w) for (x, y), w in zip(cen, widths)]
    return top + bot[::-1]


# =============================================================================================
# HYDRA - the many-headed swamp serpent
# =============================================================================================
def hydra_head(sp, name, length, width, frill, horns, jaw, crest, fangs, note):
    """One serpent head (pivot = the neck joint at 0,0, facing +X). Every head is built from the same anatomy
    with its own proportions: `length`/`width` of the skull, `frill` = size of the spiked frill behind the jaws,
    `horns` = backswept horn length (0 = none), `jaw` = how wide the jaws gape, `crest` = tall spikes on the crown,
    `fangs` = fang length."""
    L, W = length, width
    under = ""
    # the spiked frill fanning behind the jaws (solid, inked; under the skull)
    if frill > 0:
        n = 7
        for i in range(n):
            a = math.radians(110 + i * (140 / (n - 1)))
            rr = frill * (1.0 if i % 2 == 0 else 0.78)
            base = (L * 0.08, 0)
            tip = (base[0] + math.cos(a) * rr * 0.55 - 4, math.sin(a) * rr)
            wa = math.radians(110 + (i - 0.45) * (140 / (n - 1)))
            wb = math.radians(110 + (i + 0.45) * (140 / (n - 1)))
            pa = (base[0] + math.cos(wa) * W * 0.6, math.sin(wa) * W * 0.85)
            pb = (base[0] + math.cos(wb) * W * 0.6, math.sin(wb) * W * 0.85)
            under += inked([pa, tip, pb], FRILL if i % 2 else FRILL_L, 3)
            under += line([((pa[0] + pb[0]) / 2, (pa[1] + pb[1]) / 2), tip], HY_DD, 1.6, ' opacity="0.7"')
        under += inked(catmull([(L * 0.2, -W * 0.9), (-W * 0.3, -W * 0.7), (-W * 0.42, 0), (-W * 0.3, W * 0.7), (L * 0.2, W * 0.9)], False, 4)
                       + [(L * 0.3, 0)], FRILL, 3)
    # gaping jaws: the red mouth and the lower jaw showing round the snout, fangs, the forked tongue
    gape = jaw * W
    mouth = catmull([(L * 0.45, -W * 0.42 - gape * 0.4), (L * 0.98, -W * 0.18 - gape), (L * 1.12, 0), (L * 0.98, W * 0.18 + gape),
                     (L * 0.45, W * 0.42 + gape * 0.4), (L * 0.6, 0)], True, 4)
    under += inked(mouth, MOUTH, 3) + fill(scale_about(mouth, 0.7), MOUTH_L)
    under += line([(L * 0.62, 0), (L * 1.05, 0), (L * 1.22, -5)], TONGUE, 3.6) + line([(L * 1.05, 0), (L * 1.22, 5)], TONGUE, 3.6)
    for sg in (-1, 1):
        under += fang((L * 0.86, sg * (W * 0.2 + gape * 0.8)), (L * 0.94, sg * (W * 0.16 + gape * 0.8)), (L * 0.98 + fangs, sg * (W * 0.05 + gape * 0.5)))
        under += fang((L * 0.62, sg * (W * 0.32 + gape * 0.6)), (L * 0.68, sg * (W * 0.3 + gape * 0.6)), (L * 0.72 + fangs * 0.5, sg * (W * 0.22 + gape * 0.5)), BONE)
        under += drip(L * 0.98 + fangs, sg * (W * 0.05 + gape * 0.5), 7, 2.2)
    # the skull: a broad wedge, brows over the eyes, nostrils at the snout
    sil = catmull([(-4, 0), (2, -W * 0.82), (L * 0.35, -W), (L * 0.72, -W * 0.72), (L * 0.98, -W * 0.3), (L * 1.04, 0), (L * 0.98, W * 0.3),
                   (L * 0.72, W * 0.72), (L * 0.35, W), (2, W * 0.82)], True, 5)
    sh = ""
    for sg in (-1, 1):
        sh += fill(catmull([(0, sg * W * 0.5), (L * 0.4, sg * W * 0.95), (L * 0.95, sg * W * 0.35), (L * 0.5, sg * W * 0.55)]), HY_D)
    sh += fill(catmull([(4, -W * 0.3), (L * 0.5, -W * 0.38), (L * 0.95, -W * 0.08), (L * 0.5, W * 0.1), (4, W * 0.15)]), HY_L)
    sh += fill(catmull([(L * 0.15, -W * 0.18), (L * 0.55, -W * 0.2), (L * 0.85, -W * 0.05), (L * 0.5, 0)]), HY_H, ' opacity="0.7"')
    for k in range(5):  # scale plates down the skull
        x = L * (0.12 + k * 0.16)
        sh += line([(x, -W * 0.3), (x + L * 0.07, 0), (x, W * 0.3)], HY_DD, 1.6, ' opacity="0.6"')
    after = ""
    for sg in (-1, 1):  # brows, yellow eyes with a slit, nostrils
        ex, ey = L * 0.56, sg * W * 0.52
        after += inked([(ex - W * 0.42, ey - sg * W * 0.06), (ex + W * 0.38, ey + sg * W * 0.16), (ex + W * 0.1, ey - sg * W * 0.2)], HY_DD, 2.2)
        eye = tf(catmull([(-W * 0.24, 0), (0, -W * 0.13), (W * 0.24, 0), (0, W * 0.13)], True, 4), ex, ey + sg * W * 0.06, 1.0, sg * 18)
        after += f'  <path d="{d_of(eye)}" fill="#F2D23A" stroke="{INK}" stroke-width="2"/>\n'
        after += f'  <path d="{d_of(tf([(-1.6, -W * 0.11), (1.6, -W * 0.11), (1.0, W * 0.11), (-1.0, W * 0.11)], ex + 1, ey + sg * W * 0.06, 1.0, sg * 18))}" fill="{INK}"/>\n'
        after += f'    <circle cx="{L * 0.92:.1f}" cy="{sg * W * 0.16:.1f}" r="1.8" fill="{HY_DD}"/>\n'
    for sg in (-1, 1):  # backswept horns
        if horns > 0:
            after += hooked((L * 0.22, sg * W * 0.62), 180 + sg * 30, horns, 9, "#CFC6A8", -sg * 24, 2.4)
    for i in range(crest):  # tall spikes along the crown
        x = L * (0.1 + 0.18 * i)
        after += inked([(x - 6, -3), (x - 16 - crest * 2, 0), (x - 6, 3)], FRILL_L, 2)
        after += inked([(x + 4, -4), (x - 10, -W * 0.18 - 8), (x + 8, -1)], FRILL, 1.8)
    write(sp, name, part(f"{-frill - 20:.0f} {-W - frill - 16:.0f} {L * 1.3 + fangs + frill + 40:.0f} {2 * (W + frill + 16):.0f}", "0 0",
                         f"Hydra - {note}", d_of(sil), HY, sh, 6, after, under))


def hydra():
    sp = "hydra"
    # --- body (owner 2026-12-13: long and slender like a real python, not a fat trunk): a long torpedo of a body,
    #     dark grey-green with the irregular dark saddles of a python down the back, a pale olive belly showing
    #     along both flanks, small venom sacs glowing low on the flanks; the four necks grow from its front.
    sil = catmull([(66, 0), (60, -26), (36, -36), (-10, -38), (-70, -36), (-128, -32), (-164, -24), (-178, 0), (-164, 24),
                   (-128, 32), (-70, 36), (-10, 38), (36, 36), (60, 26)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-176, sg * 6), (-130, sg * 28), (-40, sg * 36), (50, sg * 30), (-10, sg * 26), (-120, sg * 20)]), HY_D)
        shade += fill(catmull([(-160, sg * 22), (-100, sg * 32), (-20, sg * 37), (44, sg * 32), (-20, sg * 34), (-100, sg * 30)]), HY_BELLY, ' opacity="0.85"')
    shade += scale_rows(60, -172, 34, 11, HY, HY_L, HY_D, HY_DD, 0.85)
    for i, x in enumerate((44, 10, -26, -62, -98, -134, -164)):  # python saddles: irregular dark blotches with a pale rim
        w = 15 - (i % 2) * 3
        h = 20 - (i % 3) * 3 - max(0, i - 4) * 3
        blot = catmull([(x + w, (i % 2) * 2), (x + w * 0.4, -h), (x - w * 0.6, -h * 0.8), (x - w, -2), (x - w * 0.5, h * 0.85), (x + w * 0.5, h)], True, 4)
        shade += fill(scale_about(blot, 1.18), HY_H, ' opacity="0.55"') + fill(blot, HY_DD, ' opacity="0.9"')
        shade += fill(scale_about(blot, 0.45), "#3A4630")
    for sg in (-1, 1):  # glowing venom sacs low on the flanks
        for x in (24, -54, -126):
            shade += glow_spot(x, sg * 29, 8, 4.5)
    write(sp, "body", part("-190 -52 270 104", "0 0", "ELYMON Hydra - long python body, dark saddles, olive belly, glowing venom sacs.",
                           d_of(sil), HY, shade, 10))
    # --- back: a low ridge of small dorsal spikes down the spine
    back = ""
    for i, x in enumerate((50, 22, -6, -34, -62, -90, -118, -146)):
        back += hooked((x, 0), 180, 18 - i * 0.8, 8, FRILL_L, 22 if i % 2 else -22, 2.4)
    write(sp, "back", plain("-190 -50 270 100", "0 0", "Hydra - a low ridge of dorsal spikes.", back))
    # --- tail: a long python tail, tapering to a point, saddles continuing on it
    cen, widths = strip(30, 240, 28, 3, 8, -170)
    tsil = strip_sil(cen, widths)
    tsh = fill([(x, y - w * 0.15) for (x, y), w in zip(cen, widths)] + [(x, y - w) for (x, y), w in zip(cen, widths)][::-1], HY_L)
    tsh += fill([(x, y + w * 0.45) for (x, y), w in zip(cen, widths)] + [(x, y + w) for (x, y), w in zip(cen, widths)][::-1], HY_BELLY, ' opacity="0.75"')
    for i in range(1, len(cen) - 1, 2):
        (x, y), w = cen[i], widths[i]
        tsh += line([(x + w * 0.4, y - w * 0.8), (x, y), (x + w * 0.4, y + w * 0.8)], HY_DD, 1.4, ' opacity="0.5"')
    for i in range(2, len(cen) - 4, 4):
        (x, y), w = cen[i], widths[i]
        tsh += fill(catmull([(x + w * 0.7, y), (x, y - w * 0.75), (x - w * 0.8, y - w * 0.1), (x, y + w * 0.7)], True, 3), HY_DD, ' opacity="0.85"')
    tafter = ""
    for i in range(2, len(cen) - 6, 4):
        (x, y), w = cen[i], widths[i]
        tafter += inked([(x + 5, y - 2), (x - w * 0.3 - 7, y), (x + 5, y + 2)], FRILL_L, 1.8)
    write(sp, "tail", part("-430 -44 270 88", "-170 0", "Hydra - long python tail tapering to a point.", d_of(tsil), HY, tsh, 7, tafter))
    # --- neck: one long neck (root at the right reaching -X): scales, a frill of spikes down its back, a pale
    #     belly showing on one side, a glowing gland near the root
    cen, widths = strip(24, 180, 32, 22)
    nsil = strip_sil(cen, widths)
    nsh = fill([(x, y - w * 0.1) for (x, y), w in zip(cen, widths)] + [(x, y - w) for (x, y), w in zip(cen, widths)][::-1], HY_L)
    nsh += fill([(x, y + w * 0.45) for (x, y), w in zip(cen, widths)] + [(x, y + w) for (x, y), w in zip(cen, widths)][::-1], HY_BELLY)
    for i in range(1, len(cen) - 1):
        (x, y), w = cen[i], widths[i]
        if i % 2 == 0:
            nsh += line([(x, y + w * 0.55), (x, y + w * 0.95)], "#8A8A62", 1.2, ' opacity="0.7"')  # belly ribs
        if i % 2:
            nsh += line([(x + w * 0.5, y - w * 0.7), (x, y - w * 0.1), (x + w * 0.5, y + w * 0.3)], HY_DD, 1.6, ' opacity="0.6"')
    nsh += glow_spot(-20, 4, 10, 6)
    nafter = ""
    for i in range(1, len(cen) - 1, 2):
        (x, y), w = cen[i], widths[i]
        nafter += inked([(x + 7, y - w * 0.15 - 2), (x - 2, y - w * 0.15 - 12 - (i % 4) * 2), (x - 7, y - w * 0.15)], FRILL_L if i % 4 == 1 else FRILL, 1.8)
    write(sp, "neck", part("-192 -54 200 108", "0 0", "Hydra - one long neck (drawn five times): scales, spine frill, pale ribbed belly, a glowing gland.",
                           d_of(nsil), HY, nsh, 6, nafter))
    # --- the heads (each its own shape)
    hydra_head(sp, "head", 118, 46, 48, 40, 0.42, 0, 14, "inner left head: the biggest, horned, wide spiked frill, jaws agape.")
    hydra_head(sp, "head2", 112, 32, 30, 0, 0.3, 0, 20, "inner right head: slender and long, small frill, very long fangs.")
    hydra_head(sp, "head3", 86, 38, 26, 22, 0.62, 3, 10, "outer left head: short and blunt, crown spikes, jaws gaping widest.")
    hydra_head(sp, "head4", 100, 40, 36, 28, 0.5, 2, 16, "outer right head: a crown of horns and two crest spikes, jaws half open.")


# =============================================================================================
# BASILISK - the serpent king
# =============================================================================================
def basilisk():
    sp = "basilisk"
    # --- body: a long thick serpent trunk (shoulders where the forelimbs grow, tapering back)
    sil = catmull([(70, 0), (60, -36), (30, -48), (-30, -46), (-90, -40), (-140, -32), (-164, 0), (-140, 32), (-90, 40), (-30, 46),
                   (30, 48), (60, 36)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-160, sg * 8), (-110, sg * 36), (-30, sg * 46), (50, sg * 36), (-20, sg * 30), (-100, sg * 24)]), BS_D)
        shade += fill(catmull([(-150, sg * 26), (-90, sg * 40), (-20, sg * 46), (40, sg * 42), (-20, sg * 42), (-90, sg * 36)]), BS_BELLY, ' opacity="0.6"')
    shade += scale_rows(60, -160, 40, 13, BS, BS_L, BS_D, BS_DD, 1.0)
    for i in range(7):  # the venom marking down the spine: violet chevrons with toxic light
        x = 46 - i * 30
        shade += venom_line([(x - 12, -10), (x, 0), (x - 12, 10)], 0.6)
    write(sp, "body", part("-180 -64 270 128", "0 0", "ELYMON Basilisk - long serpent trunk, green scales, venom chevrons down the spine.",
                           d_of(sil), BS, shade, 11))
    # --- back: spines - a crown of long spines behind the head and a ridge down the back
    back = ""
    for sg in (-1, 1):
        for i in range(3):
            back += hooked((56 - i * 10, sg * (10 + i * 8)), 180 + sg * (34 + i * 12), 40 - i * 6, 10, "#2E3A22", -sg * 20, 2.6)
    for i, x in enumerate((24, -6, -36, -66, -96, -126)):
        back += hooked((x, 0), 180, 26 - i * 2, 10, "#3A4A28", 22 if i % 2 else -22, 2.6)
    write(sp, "back", plain("-180 -90 280 180", "0 0", "Basilisk - long spines behind the head and a spine ridge.", back))
    # --- tail: long, scaled, a barbed tip
    cen, widths = strip(30, 260, 30, 4, 8, -150)
    tsil = strip_sil(cen, widths)
    tsh = fill([(x, y - w * 0.15) for (x, y), w in zip(cen, widths)] + [(x, y - w) for (x, y), w in zip(cen, widths)][::-1], BS_L)
    tsh += fill([(x, y + w * 0.45) for (x, y), w in zip(cen, widths)] + [(x, y + w) for (x, y), w in zip(cen, widths)][::-1], BS_BELLY, ' opacity="0.7"')
    for i in range(1, 28, 2):
        (x, y), w = cen[i], widths[i]
        tsh += line([(x + w * 0.4, y - w * 0.8), (x, y), (x + w * 0.4, y + w * 0.8)], BS_DD, 1.6, ' opacity="0.6"')
    for i in range(3, 24, 5):
        (x, y), w = cen[i], widths[i]
        tsh += venom_line([(x - 6, y - w * 0.3), (x, y), (x - 6, y + w * 0.3)], 0.4)
    tafter = ""
    tip = cen[-1]
    for sg in (-1, 1):
        tafter += inked([(tip[0] + 18, tip[1] + sg * 3), (tip[0] - 10, tip[1] + sg * 14), (tip[0] + 4, tip[1] + sg * 2)], "#2E3A22", 2)
    write(sp, "tail", part("-430 -44 290 88", "-150 0", "Basilisk - long scaled tail, venom marks, barbed tip.", d_of(tsil), BS, tsh, 7, tafter))
    # --- paw: a clawed forelimb (only two are drawn: the Basilisk crawls on its forelimbs and its belly)
    psil = catmull([(-22, -8), (0, -16), (22, -12), (30, 0), (22, 12), (0, 16), (-22, 8)], True, 4)
    psh = fill(catmull([(-20, -4), (0, -12), (20, -8), (10, -2)]), BS_L) + scale_rows(20, -18, 10, 7, BS, BS_L, BS_D, BS_DD, 0.8)
    pafter = ""
    for a in (-34, 0, 34):
        r = math.radians(a)
        bx, by = 26 + math.cos(r) * 4, math.sin(r) * 10
        pafter += hooked((bx, by), a, 20, 7, "#E2D8BC", a * 0.4 + 18, 2)
    write(sp, "paw", part("-30 -32 82 64", "0 0", "Basilisk - scaled forelimb with three hooked claws.", d_of(psil), BS, psh, 5, pafter))
    # --- head: a fearsome wedge, the snout a hooked yellow beak, fangs, the red wattle on both sides of the jaw
    under = ""
    for sg in (-1, 1):  # wattle lobes hanging out under the jaw
        wl = catmull([(34, sg * 28), (52, sg * 50), (72, sg * 52), (80, sg * 34), (64, sg * 24)], True, 4)
        under += inked(wl, COMB, 3) + fill(scale_about(wl, 0.55), COMB_L)
    hsil = catmull([(-10, 0), (-4, -32), (24, -40), (58, -34), (84, -22), (96, 0), (84, 22), (58, 34), (24, 40), (-4, 32)], True, 5)
    hsh = ""
    for sg in (-1, 1):
        hsh += fill(catmull([(-6, sg * 20), (30, sg * 40), (80, sg * 22), (36, sg * 26)]), BS_D)
    hsh += fill(catmull([(0, -16), (40, -22), (80, -8), (40, 6), (0, 6)]), BS_L)
    hsh += scale_rows(76, -6, 26, 9, BS, BS_L, BS_D, BS_DD, 0.9)
    hsh += venom_line([(6, 0), (30, 0), (56, 0)], 0.45)
    after = ""
    beak = catmull([(78, -22), (106, -16), (126, -4), (132, 6), (118, 4), (104, 14), (80, 20)], True, 4)  # the hooked beak
    after += inked(beak, BEAK, 3) + fill([(82, -18), (106, -12), (124, -3), (104, 0), (84, -6)], BEAK_L)
    after += line([(84, 4), (108, 2), (122, 3)], BEAK_D, 2.4)
    for sg in (-1, 1):
        after += fang((86, sg * 18), (92, sg * 18), (98, sg * 30))
        after += drip(98, sg * 30, 6, 2.0)
        after += f'    <circle cx="110" cy="{sg * 6:.1f}" r="2" fill="{BEAK_D}"/>\n'
        after += hooked((10, sg * 30), 180 + sg * 24, 30, 9, "#2E3A22", -sg * 18, 2.4)  # horns swept back
    write(sp, "head", part("-50 -80 200 160", "40 0", "Basilisk - wedge head, hooked yellow beak, fangs, red wattle, swept horns.",
                           d_of(hsil), BS, hsh, 6, after, under))
    # --- crest: the red rooster comb along the crown (static)
    comb = ""
    comb += inked(catmull([(76, 0), (40, -10), (-12, -9), (-20, 0), (-12, 9), (40, 10)], True, 4), COMB_D, 2.4)  # the comb's base
    for i in range(5):  # five round lobes, tallest in the middle, leaning back
        x = 62 - i * 18
        h = 12 + 9 * math.sin((i + 0.5) / 5 * math.pi)
        lobe = catmull([(x + 9, 0), (x + 8, -h * 0.55), (x + 1, -h), (x - 8, -h * 0.85), (x - 11, -h * 0.3), (x - 8, 2)], True, 4)
        comb += inked(lobe, COMB, 2.4) + fill(scale_about(lobe, 0.55), COMB_L) + f'    <circle cx="{x - 1:.1f}" cy="{-h * 0.7:.1f}" r="2.2" fill="#FF9A86"/>\n'
        lobe2 = [(px, -py) for (px, py) in lobe]  # the comb seen from above stands up on both sides of the crown
        comb += inked(lobe2, COMB, 2.4) + fill(scale_about(lobe2, 0.55), COMB_L)
    write(sp, "crest", plain("-30 -50 120 70", "40 0", "Basilisk - the red rooster comb along the crown.", comb))
    glow_eyes(sp, 62, -20, 8, 22, "Basilisk -", BS_DD, "#7CFF5A", "#2E8A1E", "#E6FFC8", "#0E1A08")


# =============================================================================================
# MANTICORE - the lion with the scorpion's tail
# =============================================================================================
def manticore():
    sp = "manticore"
    # --- body: a muscular lion torso with dark chitin plates over the back (violet sheen)
    sil = catmull([(60, 0), (50, -44), (16, -58), (-40, -56), (-92, -48), (-122, -26), (-130, 0), (-122, 26), (-92, 48), (-40, 56),
                   (16, 58), (50, 44)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-128, sg * 8), (-96, sg * 44), (-30, sg * 56), (44, sg * 42), (-20, sg * 40), (-90, sg * 30)]), MF_D)
    shade += fill(catmull([(40, -24), (-20, -36), (-110, -18), (-110, 18), (-20, 36), (40, 24)]), MF_L)
    for k in range(18):  # shaggy fur strokes
        x = 40 - (k * 23) % 160
        y = ((k * 41) % 90) - 45
        shade += line([(x, y), (x - 10, y + 3)], MF_DD, 2.0, ' opacity="0.55"')
    for i in range(4):  # chitin armour plates down the back, violet edges
        x = 20 - i * 34
        w = 30 - abs(i - 1.2) * 4
        pl = catmull([(x, -w * 0.7), (x - 26, -w * 0.8), (x - 32, 0), (x - 26, w * 0.8), (x, w * 0.7), (x + 6, 0)], True, 3)
        shade += fill(pl, CHI) + fill(scale_about(pl, 0.72, -1), CHI_L) + fill(scale_about(pl, 0.35, -1), CHI_H, ' opacity="0.6"')
        shade += line([(x + 4, -w * 0.6), (x + 7, 0), (x + 4, w * 0.6)], VIO_L, 1.6)
    write(sp, "body", part("-150 -76 230 152", "0 0", "ELYMON Manticore - lion torso, shaggy brown fur, black chitin plates with a venom sheen.",
                           d_of(sil), MF, shade, 11))
    # --- back: venom spikes on the shoulders and down the spine (glowing violet tips)
    back = ""
    for sg in (-1, 1):
        for i in range(3):
            root = (30 - i * 14, sg * (40 + i * 2))
            back += hooked(root, sg * (110 + i * 12) if sg > 0 else -(110 + i * 12), 30 - i * 4, 11, CHI_L, sg * 26, 2.6)
            a = math.radians(sg * (110 + i * 12) if sg > 0 else -(110 + i * 12))
            back += f'  <circle cx="{root[0] + math.cos(a) * (24 - i * 4):.1f}" cy="{root[1] + math.sin(a) * (24 - i * 4):.1f}" r="3.2" fill="{VIO_L}"/>\n'
    for i, x in enumerate((-8, -42, -76)):
        back += hooked((x, 0), 180, 22, 9, CHI_L, 24 if i % 2 else -24, 2.4)
    write(sp, "back", plain("-160 -110 240 220", "0 0", "Manticore - venom spikes on the shoulders and the spine (violet tips).", back))
    # --- paw: a big lion paw, claws out
    psil = catmull([(-18, -14), (8, -18), (26, -10), (30, 0), (26, 10), (8, 18), (-18, 14), (-24, 0)], True, 4)
    psh = fill(catmull([(-16, -8), (6, -14), (24, -6), (6, -2)]), MF_L) + fill(catmull([(-18, 10), (8, 16), (24, 8), (4, 8)]), MF_D)
    pafter = ""
    for y in (-11, -4, 4, 11):
        pafter += hooked((28, y), y * 1.5, 14, 5, BONE, 26, 1.8)
    write(sp, "paw", part("-30 -30 80 60", "0 0", "Manticore - lion paw with hooked claws.", d_of(psil), MF, psh, 5, pafter))
    # --- head: a snarling lion face inside a spiky dark-red mane; red eyes, fangs bared
    under = ""
    n = 22
    for i in range(n):  # the spiky mane (solid tufts, inked) all round the head
        a = math.radians(100 + i * (160 / (n - 1)))
        r0 = 34
        r1 = (78 if i % 2 == 0 else 62) + (6 if i % 3 == 0 else 0)
        wa, wb = a - 0.12, a + 0.12
        cx = 20
        tuft = [(cx + math.cos(wa) * r0, math.sin(wa) * r0 * 1.1), (cx + math.cos(a) * r1, math.sin(a) * r1 * 1.05),
                (cx + math.cos(wb) * r0, math.sin(wb) * r0 * 1.1)]
        under += inked(tuft, MANE if i % 2 else MANE_L, 2.6)
    for sg in (-1, 1):  # side tufts sweeping back
        for k in range(3):
            under += inked([(30 - k * 4, sg * 30), (-10 - k * 12, sg * (54 + k * 8)), (14 - k * 8, sg * 40)], MANE_D if k % 2 else MANE, 2.4)
    hsil = catmull([(-6, 0), (0, -34), (26, -42), (56, -36), (78, -20), (86, 0), (78, 20), (56, 36), (26, 42), (0, 34)], True, 5)
    hsh = ""
    for sg in (-1, 1):
        hsh += fill(catmull([(0, sg * 24), (30, sg * 42), (74, sg * 22), (36, sg * 28)]), MF_D)
    hsh += fill(catmull([(4, -18), (40, -24), (76, -8), (40, 6), (4, 6)]), MF_L)
    hsh += fill(catmull([(50, -16), (84, -8), (88, 0), (84, 8), (50, 16), (60, 0)]), MF_H)  # muzzle
    for sg in (-1, 1):  # snarl wrinkles
        hsh += line([(60, sg * 6), (72, sg * 12), (80, sg * 10)], MF_DD, 1.8)
    after = ""
    after += inked(catmull([(80, -12), (96, -8), (100, 0), (96, 8), (80, 12), (86, 0)], True, 3), MOUTH, 2.4)  # the snarling mouth
    for sg in (-1, 1):
        after += fang((86, sg * 9), (90, sg * 9), (100, sg * 15))
        after += fang((82, sg * 5), (85, sg * 5), (92, sg * 2), BONE)
        after += f'  <path d="{d_of([(84, sg * 3), (92, sg * 3), (88, sg * 7)])}" fill="{MANE_D}"/>\n'  # nose leather edge
        after += hooked((12, sg * 30), 180 + sg * 40, 20, 8, CHI_L, -sg * 20, 2.2)  # short horns in the mane
    after += inked([(84, -5), (92, -4), (94, 0), (92, 4), (84, 5)], "#3A1A14", 2)
    write(sp, "head", part("-70 -100 200 200", "30 0", "Manticore - snarling lion face in a spiky dark-red mane, fangs, short horns.",
                           d_of(hsil), MF, hsh, 6, after, under))
    glow_eyes(sp, 58, -18, 7.5, 20, "Manticore -", MF_DD, "#FF3A2E", "#8A0E0E", "#FFC0A0", "#200404")
    # --- tail: the scorpion tail (root at the rump, reaching -X; drawn over the body from the rump forward):
    #     chitin segments swelling in the middle (it arches up toward the viewer), a bulb of venom, a hooked barb
    n = 9
    segs = ""
    total = 250.0
    x = -120.0
    pts = []
    for i in range(n):
        t = i / (n - 1)
        w = 16 + 10 * math.sin(t * math.pi) - 6 * t
        seg_len = total / (n + 1.5)
        pts.append((x, w, seg_len))
        x -= seg_len
    sil_top, sil_bot = [], []
    for (sx, w, sl) in pts:
        sil_top += [(sx, -w), (sx - sl * 0.85, -w * 0.82)]
        sil_bot += [(sx, w), (sx - sl * 0.85, w * 0.82)]
    bx = pts[-1][0] - pts[-1][2] * 0.85
    bulb = catmull([(bx + 4, -14), (bx - 18, -18), (bx - 34, -8), (bx - 36, 6), (bx - 20, 16), (bx + 4, 12)], True, 4)
    tsil = sil_top + [(bx, -12), (bx, 12)] + sil_bot[::-1]
    tsh = ""
    for (sx, w, sl) in pts:  # each segment: lit centre, dark rims, a violet seam
        seg = [(sx, -w), (sx - sl * 0.85, -w * 0.82), (sx - sl * 0.85, w * 0.82), (sx, w)]
        tsh += fill(scale_about(seg, 0.8, 1), CHI_L) + fill(scale_about(seg, 0.4, 1), CHI_H, ' opacity="0.7"')
        tsh += line([(sx, -w), (sx + 2, 0), (sx, w)], CHI_D, 2.4) + line([(sx - 1, -w * 0.7), (sx + 1, 0), (sx - 1, w * 0.7)], VIO, 1.4)
    tafter = inked(bulb, CHI, 3) + fill(scale_about(bulb, 0.65), VIO) + fill(scale_about(bulb, 0.35), VIO_L)
    tafter += glow_spot(bx - 18, -2, 8, 6, (VIO_D, VIO, VIO_L, VIO_C))
    barb = [(bx - 30, -6), (bx - 58, -30), (bx - 72, -26), (bx - 52, -12), (bx - 34, 6)]  # the hooked stinger, curving forward
    tafter += inked(barb, "#1A141E", 2.6) + fill([(bx - 40, -6), (bx - 58, -26), (bx - 66, -25), (bx - 48, -10)], CHI_H)
    tafter += f'    <circle cx="{bx - 70:.1f}" cy="{-24:.1f}" r="3.2" fill="{TOX}"/>\n'
    for (sx, w, sl) in pts[1:-1:2]:  # spikes along the tail
        tafter += hooked((sx - sl * 0.4, -w * 0.9), -100, 14, 6, CHI_L, -30, 1.8)
    write(sp, "tail", part(f"{bx - 90:.0f} -60 {-120 - bx + 110:.0f} 120", "-120 0",
                           "Manticore - the great scorpion tail: arched chitin segments, a venom bulb, a hooked stinger.",
                           d_of(tsil), CHI, tsh, 6, tafter))


def main():
    hydra()
    basilisk()
    manticore()
    print("venom rigs written")


if __name__ == "__main__":
    main()
