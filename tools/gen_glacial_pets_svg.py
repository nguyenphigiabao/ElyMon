"""Mythical Pets, GLACIAL batch (2026-12-10): rigs of the Yeti, the Glacial Qilin and the Frost Wyrm.

Same rig format as every pet (see gen_mythic_pets_svg.py, whose geometry helpers this reuses):
assets/svg/pets/<id>/a/<part>.svg, pet-centred, facing +X, +Y = the pet's right, data-units 4
(art radius 30 = 120 units), pivots in pet space, shading clipped to the silhouette, one ink outline
(#2B1D1A) drawn last. Only the left ear / eye / wing is authored; the game mirrors the right one.

Owner references (2026-12-10): (1) Yeti - white-grey shaggy ape, curled grey horns, blue-grey face,
gaping fanged mouth, huge dark clawed hands, ice armour on shoulders / back / forearms, crystals on the
back. (2) Glacial Qilin - lion-maned head, branching pale antlers + a long ice horn, iridescent dragon
scales, ice-ribbon mane and tail tuft, spikes along the back, clawed feet. (3) Frost Wyrm - dark steel-blue
spiky dragon, crown of ice spikes, glowing cyan eye and jaws, wide wings with cyan membranes, long
serpentine body and tail.

Solids (fur, scales, glacier ice, crystals, horns, claws) are cel shaded with ink; the cold light in the
cracks, the jaws and the ribbons is flat glowing tones without ink. Crystals follow the owner's rule:
clusters of wide-based shards of uneven height with chipped, slanted tops (never one long spike between
two short ones).

Run:  python tools/gen_glacial_pets_svg.py </dev/null
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mythic_pets_svg import (INK, catmull, d_of, fill, inked, line, mirror, part, plain, scale_about, tf,  # noqa: E402
                                 write)

# Glacier ice and cold light
ICE_W = "#F4FBFF"
ICE_L = "#CDEFFF"
ICE_M = "#8FCDF0"
ICE_D = "#5A9AD6"
ICE_DD = "#3A6EAE"
DEEP = "#22447E"
CYAN = "#7FF0FF"
CORE = "#E8FFFF"
# Yeti fur, face and hands
FUR = "#E2E9EF"
FUR_L = "#F8FBFF"
FUR_D = "#AEBBC8"
FUR_DD = "#7E8C9C"
FACE = "#6E8296"
FACE_D = "#4E6074"
HAND = "#3C4452"
HAND_L = "#59647A"
HORN = "#8C939C"
HORN_L = "#B4BAC2"
HORN_D = "#5E646C"
# Qilin scales (pale, iridescent toward lilac and teal)
QS = "#D8EAF6"
QS_L = "#F2FAFF"
QS_D = "#9EBCD8"
QS_V = "#B9B4E6"
QS_T = "#A6E2E0"
# Wyrm armour (steel blue)
ST = "#3E5A7E"
ST_D = "#263A58"
ST_DD = "#182844"
ST_L = "#5E7EA6"
ST_H = "#86A6CC"


# ---------------------------------------------------------------------------------------------
# Glacial helpers
# ---------------------------------------------------------------------------------------------
def glow_line(pts, w=1.0):
    """A crack of cold light (flat, no ink): deep blue bed, cyan, white core."""
    return line(pts, DEEP, 6 * w) + line(pts, CYAN, 3.6 * w) + line(pts, CORE, 1.4 * w)


def crystal(cx, cy, ang, h, w, light=ICE_L, mid=ICE_M, stroke=3.2, chip=0.3):
    """One ice crystal growing from (cx, cy) along `ang` degrees: wide base, chipped slanted top."""
    pts = [(0, -w / 2), (h * (0.72 + chip * 0.1), -w * 0.42), (h, -w * 0.05), (h * (0.86 - chip * 0.2), w * 0.36), (0, w / 2)]
    pts = tf(pts, cx, cy, 1.0, ang)
    facet = tf([(0, -w / 2), (h * 0.72, -w * 0.42), (h, -w * 0.05), (h * 0.3, 0)], cx, cy, 1.0, ang)
    s = f'  <path d="{d_of(pts)}" fill="{mid}" stroke="{INK}" stroke-width="{stroke}" stroke-linejoin="round"/>\n'
    s += f'  <path d="{d_of(facet)}" fill="{light}" opacity="0.9"/>\n'
    s += f'  <path d="{d_of(tf([(h * 0.15, 0), (h * 0.7, -w * 0.12)], cx, cy, 1.0, ang), False)}" fill="none" stroke="{CORE}" stroke-width="1.4" stroke-linecap="round"/>\n'
    return s


def cluster(cx, cy, ang, size, seed=0, count=3):
    """A cluster of crystals of uneven height fanning out from one root (owner rule: no 1-long-2-short)."""
    heights = [0.78, 1.0, 0.6, 0.88, 0.52][seed % 2:seed % 2 + count]
    spread = [-24, 6, 30, -8, 18]
    out = ""
    order = sorted(range(count), key=lambda i: heights[i])  # short ones behind
    for i in order:
        a = ang + spread[(i + seed) % 5]
        out += crystal(cx + math.cos(math.radians(a)) * size * 0.1, cy + math.sin(math.radians(a)) * size * 0.1, a,
                       size * heights[i], size * (0.46 + 0.08 * ((i + seed) % 2)), chip=0.2 + 0.25 * ((i + seed) % 3))
    return out


def shaggy(pts, amp, every=1):
    """Fur edge: push every other point of a smooth outline outward (tufts) along its normal."""
    out = []
    n = len(pts)
    cx = sum(x for x, _ in pts) / n
    cy = sum(y for _, y in pts) / n
    for i, (x, y) in enumerate(pts):
        if i % (2 * every) == 0:
            dx, dy = x - cx, y - cy
            d = math.hypot(dx, dy) or 1
            out.append((x + dx / d * amp, y + dy / d * amp))
        else:
            out.append((x, y))
    return out


def ice_eyes(species, cx, cy, r, slant=24.0, note="", brow=FUR_DD):
    """Fierce glowing ice-blue eyes under a heavy brow: never sleepy, never cute."""
    view = f"{cx - 30} {cy - 30} 60 60"
    piv = f"{cx} {cy}"

    def almond(w, h):
        pts = [(-w, 0), (-w * 0.3, -h), (w * 0.6, -h * 0.8), (w, -h * 0.1), (w * 0.4, h * 0.6), (-w * 0.5, h * 0.55)]
        return tf(catmull(pts, True, 4), cx, cy, 1.0, slant)

    def brow_pts(dy):
        pts = [(-r * 1.5, -r * 0.4 + dy), (r * 1.3, -r * 1.1 + dy), (r * 1.4, -r * 0.55 + dy), (-r * 1.2, r * 0.05 + dy)]
        return tf(pts, cx, cy, 1.0, slant)

    socket = f'  <path d="{d_of(almond(r * 1.25, r * 0.95))}" fill="{INK}"/>\n'
    glow = (f'  <path d="{d_of(almond(r * 1.05, r * 0.72))}" fill="{ICE_D}"/>\n'
            f'  <path d="{d_of(almond(r * 0.85, r * 0.5))}" fill="{CYAN}"/>\n')
    pupil = f'  <path d="{d_of(tf([(-r * 0.12, -r * 0.42), (r * 0.12, -r * 0.42), (r * 0.08, r * 0.38), (-r * 0.08, r * 0.38)], cx + r * 0.2, cy, 1.0, slant))}" fill="{DEEP}"/>\n'
    brow_svg = f'  <path d="{d_of(brow_pts(-r * 0.25))}" fill="{brow}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    write(species, "eye_open", plain(view, piv, f"{note} left eye: ice-blue glare under a heavy brow.", socket + glow + pupil + brow_svg))
    closed = (f'  <path d="{d_of(almond(r * 1.25, r * 0.55))}" fill="{INK}"/>\n'
              f'  <path d="{d_of(almond(r * 1.0, r * 0.26))}" fill="{ICE_D}"/>\n'
              f'  <path d="{d_of(almond(r * 0.8, r * 0.12))}" fill="{CYAN}"/>\n')
    write(species, "eye_closed", plain(view, piv, f"{note} left eye, narrowed (blink).",
                                       closed + f'  <path d="{d_of(brow_pts(r * 0.05))}" fill="{brow}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'))
    write(species, "eye_happy", plain(view, piv, f"{note} left eye: same glare (no happy face).", socket + glow + pupil + brow_svg))
    focus = (socket + f'  <path d="{d_of(almond(r * 1.1, r * 0.8))}" fill="{CYAN}"/>\n'
             f'  <path d="{d_of(almond(r * 0.9, r * 0.58))}" fill="{CORE}"/>\n'
             f'  <path d="{d_of(almond(r * 0.5, r * 0.28))}" fill="#FFFFFF"/>\n' + brow_svg)
    write(species, "eye_focus", plain(view, piv, f"{note} left eye, attacking: white-cold.", focus))


def fang(a, b, tip, color="#F2F6FA", w=2.4):
    return f'  <path d="{d_of([a, tip, b])}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"/>\n'


# =============================================================================================
# YETI - huge shaggy ape of the glacier
# =============================================================================================
def yeti():
    sp = "yeti"
    # --- body: hunched, massive shoulders and chest at the front, narrower hips, shaggy edge
    smooth = catmull([(48, 0), (40, -54), (12, -92), (-30, -90), (-70, -68), (-106, -50), (-126, -22), (-130, 0),
                      (-126, 22), (-106, 50), (-70, 68), (-30, 90), (12, 92), (40, 54)], True, 4)
    sil = shaggy(smooth, 6)
    shade = ""
    for sg in (-1, 1):  # flanks in shadow, fur strands
        shade += fill(catmull([(-128, sg * 20), (-100, sg * 56), (-40, sg * 92), (24, sg * 90), (-10, sg * 70), (-80, sg * 46)]), FUR_D)
        shade += fill(catmull([(-118, sg * 40), (-80, sg * 64), (-30, sg * 90), (-20, sg * 86), (-76, sg * 58)]), FUR_DD, ' opacity="0.35"')
        for k in range(7):
            x = 20 - k * 20
            shade += line([(x, sg * 34), (x - 12, sg * 54), (x - 10, sg * 72)], FUR_D, 2.2)
    shade += fill(catmull([(40, 0), (20, -34), (-40, -34), (-110, -14), (-110, 14), (-40, 34), (20, 34)]), FUR_L)  # lit spine
    for k in range(6):
        x = 24 - k * 24
        shade += line([(x, -8), (x - 14, 0), (x, 8)], FUR_D, 2.0, ' opacity="0.7"')
    # ice armour plates: big glacier pauldrons on the shoulders and on the upper back (inked, on top)
    after = ""
    for sg in (-1, 1):
        pl = catmull([(30, sg * 62), (18, sg * 92), (-6, sg * 100), (-24, sg * 88), (-18, sg * 66), (6, sg * 56)], True, 4)
        after += f'  <path d="{d_of(pl)}" fill="{ICE_M}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
        after += f'  <path d="{d_of(scale_about(pl, 0.66, sg))}" fill="{ICE_L}"/>\n'
        after += glow_line([(22, sg * 68), (4, sg * 78), (-12, sg * 88)], 0.7)
        after += cluster(-4, sg * 94, sg * 100, 24, 0 if sg < 0 else 1)
        # forearm-plates sit on the hands (paw part); haunch fur tuft
        after += line([(-108, sg * 46), (-122, sg * 58)], FUR_DD, 3)
    write(sp, "body", part("-150 -120 220 240", "0 0", "ELYMON Yeti - massive shaggy ape body, glacier pauldrons with crystals, cold cracks.",
                           d_of(sil), FUR, shade, 10, after))
    # --- back: ice armour down the spine and a ridge of crystal clusters (rigid, over the body)
    back = ""
    plate = catmull([(-6, -16), (-30, -22), (-70, -18), (-84, 0), (-70, 18), (-30, 22), (-6, 16), (2, 0)], True, 4)
    back += f'  <path d="{d_of(plate)}" fill="{ICE_M}" stroke="{INK}" stroke-width="4.5" stroke-linejoin="round"/>\n'
    back += f'  <path d="{d_of(scale_about(plate, 0.62, -1))}" fill="{ICE_L}"/>\n'
    back += glow_line([(-8, 0), (-34, 3), (-58, -2), (-78, 0)], 0.6)
    for i, x in enumerate((-16, -44, -70)):
        back += cluster(x, -5 if i % 2 else 5, 180 + (16 if i % 2 else -16), 26 - i * 3, i)
    write(sp, "back", plain("-150 -90 190 180", "0 0", "Yeti - glacier plate down the spine with crystal clusters and a cold crack.", back))
    # --- head: shaggy crown, blue-grey ape face, heavy brow, gaping fanged mouth
    hs = shaggy(catmull([(-8, 0), (-2, -34), (20, -46), (46, -42), (66, -30), (80, -16), (84, 0), (80, 16), (66, 30), (46, 42),
                         (20, 46), (-2, 34)], True, 4), 5)
    hsh = fill(catmull([(-4, -26), (24, -38), (40, -30), (30, 0), (40, 30), (24, 38), (-4, 26), (4, 0)]), FUR_L)
    face = catmull([(26, -30), (56, -34), (78, -22), (88, 0), (78, 22), (56, 34), (26, 30), (20, 0)], True, 4)
    hsh += fill(face, FACE) + fill(catmull([(40, -20), (58, -24), (70, -14), (52, -8)]), "#8296AA")
    hsh += fill(mirror(catmull([(40, -20), (58, -24), (70, -14), (52, -8)])), FACE_D)
    for sg in (-1, 1):  # heavy brow ridges (angry V)
        hsh += fill([(36, sg * 30), (64, sg * 6), (70, sg * 10), (44, sg * 34)], FUR_DD)
    after = ""
    mouth = catmull([(70, -16), (84, -14), (94, 0), (84, 14), (70, 16), (76, 0)], True, 4)
    after += f'  <path d="{d_of(mouth)}" fill="#1E2632" stroke="{INK}" stroke-width="3.5" stroke-linejoin="round"/>\n'
    after += f'  <path d="{d_of(scale_about(mouth, 0.55))}" fill="#36506E"/>\n'
    for sg in (-1, 1):
        after += fang((76, sg * 12), (82, sg * 12), (82, sg * 2))
        after += fang((86, sg * 10), (91, sg * 7), (88, sg * 1))
    write(sp, "head", part("-30 -70 150 140", "28 0", "Yeti - shaggy crown, blue-grey ape face, heavy brow, gaping mouth with fangs.",
                           d_of(hs), FUR, hsh, 11, after))
    # --- crest: curled grey horns at the sides of the skull (static, turn with the head)
    crest = ""
    for sg in (-1, 1):
        c = (4, sg * 44)
        pts = []
        for i in range(28):
            t = i / 27
            ang = math.radians(sg * (-30) + sg * t * 290)  # out and back, curling round
            r = 22 - 10 * t
            pts.append((c[0] + math.cos(ang) * r * 1.1 - 6, c[1] + math.sin(ang) * r))
        for seg, w in ((pts[:11], 15), (pts[10:20], 12), (pts[19:], 8)):
            crest += f'  <path d="{d_of(seg, False)}" fill="none" stroke="{INK}" stroke-width="{w + 4}" stroke-linecap="round" stroke-linejoin="round"/>\n'
        for seg, w in ((pts[:11], 15), (pts[10:20], 12), (pts[19:], 8)):
            crest += f'  <path d="{d_of(seg, False)}" fill="none" stroke="{HORN}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>\n'
        crest += f'  <path d="{d_of(pts[:18], False)}" fill="none" stroke="{HORN_L}" stroke-width="3" stroke-linecap="round"/>\n'
        for k in range(2, 25, 3):
            (x0, y0), (x1, y1) = pts[k], pts[k + 1]
            dx, dy = x1 - x0, y1 - y0
            n = math.hypot(dx, dy) or 1
            w = (15 if k < 11 else (12 if k < 20 else 8)) * 0.5
            crest += f'  <path d="M {x0 - dy / n * w:.1f},{y0 + dx / n * w:.1f} L {x0 + dy / n * w:.1f},{y0 - dx / n * w:.1f}" stroke="{HORN_D}" stroke-width="2"/>\n'
    write(sp, "crest", plain("-30 -80 90 160", "28 0", "Yeti - curled grey ridged horns at the sides of the skull (static).", crest))
    ice_eyes(sp, 58, -15, 8.5, 22, "Yeti -", FUR_DD)
    # --- paw: a huge dark clawed hand under an ice forearm plate
    k = 1.0
    hand = catmull([(-22, 0), (-16, -18), (4, -24), (22, -18), (30, 0), (22, 18), (4, 24), (-16, 18)], True, 4)
    hsh2 = fill(catmull([(-12, -12), (6, -18), (18, -10), (4, -4)]), HAND_L)
    for y in (-12, -4, 4, 12):
        hsh2 += line([(10, y), (24, y * 1.15)], "#262C38", 2.2)
    pafter = ""
    for y in (-13, -4.5, 4.5, 13):
        pafter += fang((26 * k, (y - 3) * k), (26 * k, (y + 3) * k), ((26 + 15) * k, y * 1.35 * k), ICE_L, 3)
    arm = catmull([(-30, -16), (-6, -20), (0, 0), (-6, 20), (-30, 16), (-36, 0)], True, 3)  # ice forearm plate
    under = f'  <path d="{d_of(arm)}" fill="{ICE_M}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
    under += f'  <path d="{d_of(scale_about(arm, 0.6, -1))}" fill="{ICE_L}"/>\n'
    write(sp, "paw", part("-40 -34 90 68", "0 0", "Yeti - huge dark clawed hand, ice-blue claws, glacier forearm plate.",
                          d_of(hand), HAND, hsh2, 9, pafter, under))


# =============================================================================================
# GLACIAL QILIN - tall dragon-scaled beast, ice antlers and horn, ribbon mane
# =============================================================================================
def ribbon(pts, w0, tones=(ICE_D, ICE_M, CYAN, CORE)):
    """A flowing ice ribbon (energy, no ink): a tapering strip along a curve, layered tones."""
    out = ""
    for i, c in enumerate(tones):
        k = 1.0 - i * 0.24
        left, right = [], []
        for j, (x, y) in enumerate(pts):
            t = j / (len(pts) - 1)
            if j < len(pts) - 1:
                dx, dy = pts[j + 1][0] - x, pts[j + 1][1] - y
            else:
                dx, dy = x - pts[j - 1][0], y - pts[j - 1][1]
            n = math.hypot(dx, dy) or 1
            w = w0 * k * (1 - t) ** 0.8 * (0.6 + 0.4 * math.sin(t * math.pi + 0.4)) + 0.6
            left.append((x - dy / n * w / 2, y + dx / n * w / 2))
            right.append((x + dy / n * w / 2, y - dx / n * w / 2))
        out += f'  <path d="{d_of(left + right[::-1])}" fill="{c}"/>\n'
    return out


def wave(p0, ang, length, amp, n=12, phase=0.0):
    pts = []
    for i in range(n):
        t = i / (n - 1)
        d = length * t
        side = math.sin(t * math.pi * 2.0 + phase) * amp * t
        a = math.radians(ang)
        pts.append((p0[0] + math.cos(a) * d - math.sin(a) * side, p0[1] + math.sin(a) * d + math.cos(a) * side))
    return pts


def qilin():
    sp = "glacial_qilin"
    sil = catmull([(54, 0), (46, -32), (20, -48), (-30, -46), (-80, -42), (-118, -30), (-132, 0), (-118, 30), (-80, 42),
                   (-30, 46), (20, 48), (46, 32)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-130, sg * 14), (-90, sg * 40), (-20, sg * 48), (40, sg * 36), (-10, sg * 30), (-90, sg * 28)]), QS_D)
    # dragon scale rows, iridescent: lilac and teal glints
    for row in range(7):
        x0 = 36 - row * 22
        for kk in (-3, -2, -1, 0, 1, 2, 3):
            y = kk * 12 + (6 if row % 2 else 0)
            if abs(y) > 42:
                continue
            c = QS_L if abs(kk) <= 1 else (QS_V if (row + kk) % 3 == 0 else (QS_T if (row + kk) % 3 == 1 else QS))
            sc = catmull([(x0, y - 7), (x0 - 14, y - 4), (x0 - 18, y + 2), (x0 - 10, y + 7), (x0 + 2, y + 2)], True, 3)
            shade += fill(sc, c) + line([(x0 - 16, y + 2), (x0 - 10, y + 6), (x0, y + 2)], QS_D, 1.6)
    shade += glow_line([(40, 0), (0, 2), (-50, -2), (-110, 0)], 0.6)  # an energy line down the spine
    for sg in (-1, 1):
        shade += glow_line([(10, sg * 18), (-20, sg * 34), (-60, sg * 36)], 0.45)
    after = ""
    for sg in (-1, 1):  # crystal armour on the shoulders and haunches
        for (cx, cy, rx, ry) in ((20, 38, 24, 14), (-96, 32, 22, 12)):
            pts = [(cx - rx, sg * cy), (cx - rx * 0.3, sg * (cy - ry)), (cx + rx * 0.8, sg * (cy - ry * 0.8)), (cx + rx, sg * (cy + ry * 0.2)),
                   (cx + rx * 0.2, sg * (cy + ry)), (cx - rx * 0.8, sg * (cy + ry * 0.7))]
            after += f'  <path d="{d_of(pts)}" fill="{ICE_M}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
            after += f'  <path d="{d_of(pts[:3] + [(cx, sg * cy)])}" fill="{ICE_L}"/>\n'
    write(sp, "body", part("-150 -70 220 140", "0 0", "ELYMON Glacial Qilin - tall dragon-scaled body, iridescent scales, crystal armour, energy lines.",
                           d_of(sil), QS, shade, 12, after))
    # --- back: ice-ribbon mane streaming back over the shoulders + a row of crystal spikes on the spine
    back = ""
    for sg in (-1, 1):
        for j, (y0, ln, ph) in enumerate(((10, 120, 0.0), (22, 100, 1.4), (32, 84, 2.6))):
            back += ribbon(wave((40, sg * y0), 180 + sg * (10 + j * 8), ln, 10, 12, ph), 18 - j * 3)
    for i, x in enumerate((0, -26, -52, -78, -104)):
        back += cluster(x, 0, 180, 24 - i * 2.2, i, 2)
    write(sp, "back", plain("-170 -90 230 180", "0 0", "Glacial Qilin - ice-ribbon mane streaming back (no ink) and crystal spikes on the spine.", back))
    # --- head: long dragon-lion head in a ruff of ice ribbons, fangs, glowing lines
    ruff = ""
    for i in range(14):
        a = 100 + i * (160 / 13)
        a = a if i % 2 else a + 4
        for sg in (-1, 1):
            p0 = (4 + math.cos(math.radians(a)) * 20, sg * math.sin(math.radians(a)) * 26)
            ruff += ribbon(wave(p0, 180 + sg * (a - 180) * 0.6, 46 + (i % 3) * 8, 6, 8, i), 14, (ICE_D, ICE_M, CYAN))
    hsil = catmull([(-6, 0), (0, -26), (22, -34), (50, -28), (76, -18), (110, -12), (124, -6), (126, 0), (124, 6), (110, 12),
                    (76, 18), (50, 28), (22, 34), (0, 26)], True, 5)
    hsh = fill(catmull([(6, -20), (40, -26), (74, -12), (40, -8)]), QS_L) + fill(mirror(catmull([(6, -20), (40, -26), (74, -12), (40, -8)])), QS_D)
    for sg in (-1, 1):
        hsh += fill([(36, sg * 28), (78, sg * 8), (84, sg * 13), (44, sg * 32)], ICE_D)  # brow plates
        hsh += line([(90, sg * 10), (112, sg * 6)], QS_D, 2)
    hsh += glow_line([(10, 0), (40, -1), (70, 0)], 0.6)
    hsh += fill([(112, -6), (128, -3), (128, 3), (112, 6)], QS_D)
    after = ""
    for sg in (-1, 1):
        after += fang((98, sg * 10), (104, sg * 10), (101, sg * 19), ICE_W)
        after += fang((108, sg * 8), (113, sg * 8), (110, sg * 15), ICE_W)
        after += ribbon(wave((112, sg * 8), 180 + sg * 150, 50, 6, 10, 0.5), 7, (ICE_M, CYAN, CORE))  # whiskers
    write(sp, "head", part("-60 -90 200 180", "24 0", "Glacial Qilin - dragon-lion head in a ruff of ice ribbons, brow plates, fangs, ribbon whiskers.",
                           d_of(hsil), QS, hsh, 11, after, ruff))
    # --- crest: branching pale ice antlers + the long ice horn on the brow (static)
    crest = ""
    for sg in (-1, 1):
        trunk = [(18, sg * 14), (-6, sg * 30), (-36, sg * 46), (-66, sg * 54)]
        crest += f'  <path d="{d_of(trunk, False)}" fill="none" stroke="{INK}" stroke-width="12" stroke-linecap="round" stroke-linejoin="round"/>\n'
        for (a, b) in (((-6, sg * 30), (6, sg * 52)), ((-36, sg * 46), (-28, sg * 70)), ((-36, sg * 46), (-54, sg * 36))):
            crest += f'  <path d="{d_of([a, b], False)}" fill="none" stroke="{INK}" stroke-width="10" stroke-linecap="round"/>\n'
        crest += f'  <path d="{d_of(trunk, False)}" fill="none" stroke="{ICE_M}" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>\n'
        for (a, b) in (((-6, sg * 30), (6, sg * 52)), ((-36, sg * 46), (-28, sg * 70)), ((-36, sg * 46), (-54, sg * 36))):
            crest += f'  <path d="{d_of([a, b], False)}" fill="none" stroke="{ICE_M}" stroke-width="5" stroke-linecap="round"/>\n'
        crest += f'  <path d="{d_of(trunk[:3], False)}" fill="none" stroke="{ICE_W}" stroke-width="2.2" stroke-linecap="round"/>\n'
        crest += crystal(-66, sg * 54, 180 + sg * 14, 18, 11)  # tines end in crystals
        crest += crystal(6, sg * 52, sg * 60, 14, 9)
        crest += crystal(-28, sg * 70, sg * 80, 14, 9)
    horn = [(30, -6), (100, -2), (114, 0), (100, 2), (30, 6)]
    crest += f'  <path d="{d_of(horn)}" fill="{ICE_M}" stroke="{INK}" stroke-width="3.5" stroke-linejoin="round"/>\n'
    crest += f'  <path d="{d_of([(30, -6), (100, -2), (114, 0), (32, 0)])}" fill="{ICE_L}"/>\n'
    for x in (46, 62, 78, 94):
        crest += line([(x, -4.5), (x + 5, 4.5)], ICE_D, 1.6)
    crest += line([(36, 0), (108, 0)], CORE, 1.2)
    write(sp, "crest", plain("-60 -100 190 200", "24 0", "Glacial Qilin - branching ice antlers ending in crystals + the long spiralled ice horn (static).", crest))
    ice_eyes(sp, 62, -14, 8, 24, "Glacial Qilin -", ICE_D)
    # --- paw: scaled clawed foot (dragon) with ice claws
    foot = catmull([(-18, 0), (-12, -14), (4, -17), (18, -12), (24, 0), (18, 12), (4, 17), (-12, 14)], True, 4)
    fsh = fill(catmull([(-10, -10), (6, -13), (14, -6), (2, -3)]), QS_L)
    for x in (-8, 2, 12):
        fsh += line([(x, -12), (x - 4, 0), (x, 12)], QS_D, 1.6)
    pafter = ""
    for y in (-9, 0, 9):
        pafter += fang((20, y - 2.6), (20, y + 2.6), (33, y * 1.35), ICE_L, 3)
    write(sp, "paw", part("-26 -24 64 48", "0 0", "Glacial Qilin - scaled dragon foot, ice claws.", d_of(foot), QS, fsh, 8, pafter))
    # --- tail: long scaled tail ending in a tuft of ice ribbons
    pts_t, pts_b = [], []
    for i in range(16):
        t = i / 15
        x = -120 - t * 120
        w = 13 * (1 - t) + 4
        pts_t.append((x, -w))
        pts_b.append((x, w))
    tsil = pts_t + pts_b[::-1]
    tsh = ""
    for i in range(1, 15, 2):
        x = -120 - i / 15 * 120
        tsh += line([(x, -16), (x - 7, 0), (x, 16)], QS_D, 2.2)
    tsh += glow_line([(-124, 0), (-190, 1), (-236, 0)], 0.45)
    tafter = ""
    for j, (ang, ln) in enumerate(((180, 56), (162, 46), (198, 46), (172, 40), (190, 40))):
        tafter += ribbon(wave((-236, 0), ang, ln, 6, 10, j), 16 - j, (ICE_D, ICE_M, CYAN, CORE))
    write(sp, "tail", part("-310 -50 200 100", "-122 0", "Glacial Qilin - long scaled tail with a tuft of ice ribbons.", d_of(tsil), QS, tsh, 8, tafter))


# =============================================================================================
# FROST WYRM - ancient ice dragon, wings with cyan membranes
# =============================================================================================
def wyrm():
    sp = "frost_wyrm"
    sil = catmull([(60, 0), (50, -26), (20, -40), (-30, -44), (-90, -40), (-140, -26), (-160, 0), (-140, 26), (-90, 40),
                   (-30, 44), (20, 40), (50, 26)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-158, sg * 8), (-120, sg * 34), (-40, sg * 46), (40, sg * 34), (-20, sg * 28), (-110, sg * 22)]), ST_D)
        for k in range(8):  # belly-side plates
            x = 40 - k * 24
            shade += line([(x, sg * 24), (x - 10, sg * 38)], ST_DD, 2.4)
    # thick ice armour plates down the back, glowing cracks
    for k in range(6):
        x = 40 - k * 32
        pl = catmull([(x, -18), (x - 22, -22), (x - 30, 0), (x - 22, 22), (x, 18), (x + 6, 0)], True, 3)
        shade += fill(pl, ST_L) + fill(scale_about(pl, 0.6, -1), ST_H, ' opacity="0.7"')
    shade += glow_line([(50, 0), (10, 2), (-40, -2), (-100, 2), (-150, 0)], 0.7)
    for sg in (-1, 1):
        shade += glow_line([(0, sg * 22), (-20, sg * 34)], 0.45) + glow_line([(-70, sg * 22), (-90, sg * 34)], 0.45)
    write(sp, "body", part("-170 -60 240 120", "0 0", "ELYMON Frost Wyrm - long steel-blue body, ice armour plates, glowing cracks.",
                           d_of(sil), ST, shade, 12))
    # --- back: crystal spikes along the spine (uneven clusters, growing then shrinking)
    back = ""
    for i, x in enumerate((30, 4, -22, -50, -78, -106, -134)):
        size = 30 - abs(i - 2) * 3.2
        back += cluster(x, 0, 180, size, i, 3 if i % 2 == 0 else 2)
    write(sp, "back", plain("-180 -70 250 140", "0 0", "Frost Wyrm - crystal spike clusters along the spine.", back))
    # --- head: long angular dragon head, open jaws glowing cyan, brow plates
    hsil = catmull([(-6, 0), (0, -24), (24, -32), (54, -28), (84, -18), (118, -12), (134, -4), (136, 0), (134, 4), (118, 12),
                    (84, 18), (54, 28), (24, 32), (0, 24)], True, 5)
    hsh = fill(catmull([(6, -20), (44, -26), (80, -12), (44, -8)]), ST_L) + fill(mirror(catmull([(6, -20), (44, -26), (80, -12), (44, -8)])), ST_D)
    for sg in (-1, 1):
        hsh += fill([(38, sg * 26), (84, sg * 8), (90, sg * 13), (46, sg * 30)], ST_H)  # brow plates
    hsh += glow_line([(10, 0), (46, -1), (80, 0)], 0.6)
    # the jaws open at the front: a glowing cyan gullet between the upper and lower teeth rows
    jaw = catmull([(92, -10), (120, -9), (138, -3), (140, 0), (138, 3), (120, 9), (92, 10), (100, 0)], True, 4)
    hsh += fill(jaw, DEEP) + fill(scale_about(jaw, 0.7), ICE_D) + fill(scale_about(jaw, 0.42), CYAN) + fill(scale_about(jaw, 0.2), CORE)
    after = ""
    for sg in (-1, 1):
        for fx in (100, 112, 124):
            after += fang((fx - 3, sg * 11), (fx + 3, sg * 11), (fx, sg * 4), ICE_W, 2.2)
    write(sp, "head", part("-30 -60 190 120", "22 0", "Frost Wyrm - long angular dragon head, brow plates, jaws open on a glowing cyan gullet.",
                           d_of(hsil), ST, hsh, 11, after))
    # --- crest: crown of ice spikes and two great swept-back horns (static)
    crest = ""
    for sg in (-1, 1):
        horn = [(26, sg * 22), (-10, sg * 40), (-52, sg * 54), (-76, sg * 56), (-50, sg * 46), (-14, sg * 28)]
        crest += f'  <path d="{d_of(catmull(horn, True, 3))}" fill="{ST_L}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
        crest += f'  <path d="{d_of(catmull([(20, sg * 24), (-12, sg * 38), (-50, sg * 50), (-16, sg * 32)], True, 3))}" fill="{ST_H}" opacity="0.7"/>\n'
        crest += glow_line([(10, sg * 28), (-20, sg * 38), (-46, sg * 48)], 0.4)
        for j, (x, y, a, h) in enumerate(((36, 20, 120, 22), (18, 28, 140, 26), (0, 32, 160, 18), (-24, 40, 170, 20))):
            crest += crystal(x, sg * y, sg * a, h, 11, chip=0.2 + 0.2 * (j % 3))
    write(sp, "crest", plain("-90 -80 160 160", "22 0", "Frost Wyrm - crown of ice spikes and great swept-back horns (static).", crest))
    ice_eyes(sp, 66, -16, 9, 26, "Frost Wyrm -", ST_H)
    # --- wing (left; mirrored): dark bones, cyan membranes, ice spikes at the joints
    arm = [(0, -30), (-14, -80), (-34, -140), (-60, -176)]
    fingers = [(-60, -176), (-110, -170), (-150, -140), (-168, -96), (-170, -60)]
    wsil = catmull([(0, -30), (-14, -80), (-34, -140), (-60, -176), (-100, -158), (-110, -170), (-128, -134), (-150, -140),
                    (-150, -104), (-168, -96), (-150, -72), (-170, -60), (-120, -46), (-60, -36)], True, 3)
    wsh = ""
    wsh += fill(catmull([(-20, -40), (-50, -90), (-100, -130), (-150, -110), (-150, -60), (-80, -42)]), "#4FC6E6")
    wsh += fill(catmull([(-40, -50), (-80, -96), (-130, -110), (-140, -70), (-90, -50)]), "#86E6F6")
    wsh += fill(catmull([(-70, -60), (-110, -96), (-128, -80), (-100, -58)]), "#C6F6FF")
    for tip in fingers[1:]:  # finger bones
        wsh += line([(-60, -176), tip], ST_DD, 7) + line([(-60, -176), tip], ST_L, 3)
    wsh += line(arm, ST_DD, 12) + line(arm, ST_L, 6) + line(arm[:3], ST_H, 2.2)
    wafter = ""
    for (x, y, a) in ((-60, -176, 250), (-34, -140, 210), (-14, -80, 200)):
        wafter += cluster(x, y, a, 18, int(-x) % 3, 2)
    write(sp, "wing", part("-190 -210 210 190", "-2 -32", "Frost Wyrm - huge wing: steel bones, cyan ice membranes, crystals at the joints.",
                           d_of(wsil), "#3DAFD8", wsh, 10, wafter))
    # --- tail: long serpentine tail with crystal spikes, a crystal blade at the tip
    pts_t, pts_b = [], []
    for i in range(18):
        t = i / 17
        x = -150 - t * 150
        w = 16 * (1 - t) + 3
        pts_t.append((x, -w))
        pts_b.append((x, w))
    tsil = pts_t + pts_b[::-1]
    tsh = ""
    for i in range(1, 17, 2):
        x = -150 - i / 17 * 150
        tsh += line([(x, -18), (x - 8, 0), (x, 18)], ST_L, 2.4)
    tsh += glow_line([(-152, 0), (-230, 1), (-292, 0)], 0.45)
    tafter = ""
    for i, x in enumerate((-176, -214, -252)):
        tafter += cluster(x, 0, 180, 18 - i * 3, i, 2)
    tafter += crystal(-298, 0, 180, 26, 16, chip=0.3)
    write(sp, "tail", part("-340 -50 200 100", "-152 0", "Frost Wyrm - long serpentine tail, crystal spikes, a crystal blade at the tip.",
                           d_of(tsil), ST, tsh, 9, tafter))


def main():
    yeti()
    qilin()
    wyrm()
    print("glacial rigs written")


if __name__ == "__main__":
    main()
