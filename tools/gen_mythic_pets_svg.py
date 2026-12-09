"""Mythical Pets, MAGMA batch (2026-12-09): rigs of Phoenix, Magma Chimera and Cerberus.

assets/svg/pets/<id>/a/<part>.svg, same rig format as every pet (gen_wildlife_svg.py): pet-centred,
facing +X, +Y = the pet's right, data-units 4 (art radius 30 = 120 units), pivots in pet space,
shading clipped to the silhouette, one ink outline (#2B1D1A) drawn last. Only the left ear / eye /
wing / side head is authored; the game mirrors the right one.

Owner brief: near Sub-Boss size, fierce (always angry), spiky, armoured, horns, strongly glowing
eyes, never cute, each with its own silhouette. Solids (obsidian armour, horns, claws) are cel
shaded with ink; the magma in the cracks and the fire are flat glowing tones without ink.

Mythical-only parts (gfx/PetRig.cpp):
  head2  a side head (Cerberus: the left of the three; mirrored for the right one), pivot = its neck.
  back   a rigid piece over the body (Chimera: the goat head rising from the back + the dorsal
         spikes; Cerberus: the volcanic spine ridge).

Run:  python tools/gen_mythic_pets_svg.py </dev/null
"""
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "pets")
INK = "#2B1D1A"

# Obsidian / basalt armour and molten magma
OBS = "#2E2226"
OBS_D = "#1C1416"
OBS_L = "#4A383C"
OBS_H = "#6E565A"
MAG_D = "#8E1A10"
MAG = "#E2401C"
MAG_O = "#FF8A1E"
MAG_G = "#FFD25A"
WHITE_HOT = "#FFF6C8"


# ---------------------------------------------------------------------------------------------
# Geometry helpers
# ---------------------------------------------------------------------------------------------
def write(species, part, text):
    d = os.path.join(ROOT, species, "a")
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, part + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def part(view, pivot, comment, sil, base, shading, outline=13, after="", under=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{pivot}">\n'
            f'  <!-- {comment} -->\n'
            f'  <defs>\n    <path id="sil" d="{sil}"/>\n    <clipPath id="clip"><use href="#sil"/></clipPath>\n  </defs>\n'
            f'{under}'
            f'  <use href="#sil" fill="{base}"/>\n'
            f'  <g clip-path="url(#clip)">\n{shading}  </g>\n'
            f'  <use href="#sil" fill="none" stroke="{INK}" stroke-width="{outline}"/>\n{after}</svg>\n')


def plain(view, pivot, comment, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}" data-units="4" data-pivot="{pivot}">\n'
            f'  <!-- {comment} -->\n{body}</svg>\n')


def catmull(pts, closed=True, n=6):
    """Smooth a polygon through its points (Catmull-Rom), returned as many points."""
    out = []
    m = len(pts)
    rng = range(m) if closed else range(m - 1)
    for i in rng:
        p0 = pts[(i - 1) % m] if closed or i > 0 else pts[0]
        p1 = pts[i]
        p2 = pts[(i + 1) % m]
        p3 = pts[(i + 2) % m] if closed or i + 2 < m else pts[-1]
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            x = 0.5 * (2 * p1[0] + (-p0[0] + p2[0]) * t + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
            y = 0.5 * (2 * p1[1] + (-p0[1] + p2[1]) * t + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
            out.append((x, y))
    if not closed:
        out.append(pts[-1])
    return out


def d_of(pts, close=True):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + (" Z" if close else "")


def fill(pts, color, extra=""):
    return f'    <path d="{d_of(pts)}" fill="{color}"{extra}/>\n'


def inked(pts, color, w=5, extra=""):
    return f'  <path d="{d_of(pts)}" fill="{color}" stroke="{INK}" stroke-width="{w}" stroke-linejoin="round"{extra}/>\n'


def line(pts, color, w, extra=""):
    return f'    <path d="{d_of(pts, False)}" fill="none" stroke="{color}" stroke-width="{w:g}" stroke-linecap="round" stroke-linejoin="round"{extra}/>\n'


def mirror(pts):
    return [(x, -y) for x, y in pts]


def tf(pts, ox=0.0, oy=0.0, s=1.0, rot=0.0):
    c, sn = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    return [(ox + (x * c - y * sn) * s, oy + (x * sn + y * c) * s) for x, y in pts]


def scale_about(pts, k, sg=0):
    """Shrink a shape about its centre, nudged toward the spine (overhead key light) for the lit top."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts) - sg * 4
    return [(cx + (x - cx) * k, cy + (y - cy) * k) for x, y in pts]


def crack(pts, w=1.0):
    """A glowing magma crack: dark red bed, orange, gold core (flat, no ink)."""
    return line(pts, MAG_D, 7 * w) + line(pts, MAG, 4.6 * w) + line(pts, MAG_G, 1.8 * w)


def spike(base_a, base_b, tip, color=OBS_L, glow=True, w=4):
    """One volcanic spike / horn blade (solid, inked) with a hot edge toward the tip."""
    mid = ((base_a[0] + base_b[0]) / 2, (base_a[1] + base_b[1]) / 2)
    s = inked([base_a, tip, base_b], color, w)
    s += f'  <path d="{d_of([base_a, tip, mid])}" fill="{OBS_H}" opacity="0.55"/>\n'
    if glow:
        a = (mid[0] + (tip[0] - mid[0]) * 0.55, mid[1] + (tip[1] - mid[1]) * 0.55)
        s += f'  <path d="{d_of([mid, a], False)}" fill="none" stroke="{MAG}" stroke-width="2.6" stroke-linecap="round"/>\n'
        s += f'  <path d="{d_of([mid, a], False)}" fill="none" stroke="{MAG_G}" stroke-width="1" stroke-linecap="round"/>\n'
    return s


def flame(x, y, s, ang=180.0, tones=(MAG_D, MAG, MAG_O, MAG_G)):
    """A flame tongue (energy, no ink) pointing along `ang` degrees."""
    out = ""
    for i, c in enumerate(tones):
        k = 1.0 - i * 0.22
        pts = [(-0.5 * s * k, 0), (0.2 * s * k, -0.5 * s * k), (1.0 * s * k, -0.42 * s * k), (2.0 * s * k, -0.05 * s * k),
               (1.3 * s * k, 0.1 * s * k), (1.7 * s * k, 0.34 * s * k), (0.6 * s * k, 0.5 * s * k)]
        pts = tf(catmull(pts, True, 4), x + i * 0.12 * s * math.cos(math.radians(ang)), y + i * 0.12 * s * math.sin(math.radians(ang)), 1.0, ang)
        out += f'  <path d="{d_of(pts)}" fill="{c}"/>\n'
    return out


def fierce_eyes(species, cx, cy, r, slant=24.0, note="", iris=MAG_G, rim=MAG):
    """Angry glowing eyes: a dark socket under a heavy brow, a slanted burning slit, no highlights."""
    view = f"{cx - 30} {cy - 30} 60 60"
    piv = f"{cx} {cy}"
    a = math.radians(slant)

    def almond(w, h):
        pts = [(-w, 0), (-w * 0.3, -h), (w * 0.6, -h * 0.8), (w, -h * 0.1), (w * 0.4, h * 0.6), (-w * 0.5, h * 0.55)]
        return tf(catmull(pts, True, 4), cx, cy, 1.0, slant)

    def brow(dy):
        pts = [(-r * 1.5, -r * 0.4 + dy), (r * 1.3, -r * 1.1 + dy), (r * 1.4, -r * 0.55 + dy), (-r * 1.2, r * 0.05 + dy)]
        return tf(pts, cx, cy, 1.0, slant)

    socket = f'  <path d="{d_of(almond(r * 1.25, r * 0.95))}" fill="{INK}"/>\n'
    glow = (f'  <path d="{d_of(almond(r * 1.05, r * 0.72))}" fill="{rim}"/>\n'
            f'  <path d="{d_of(almond(r * 0.85, r * 0.5))}" fill="{iris}"/>\n')
    pupil = f'  <path d="{d_of(tf([(-r * 0.12, -r * 0.42), (r * 0.12, -r * 0.42), (r * 0.08, r * 0.38), (-r * 0.08, r * 0.38)], cx + r * 0.2, cy, 1.0, slant))}" fill="{MAG_D}"/>\n'
    brow_svg = f'  <path d="{d_of(brow(-r * 0.25))}" fill="{OBS}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    write(species, "eye_open", plain(view, piv, f"{note} left eye: burning slit under a heavy brow.", socket + glow + pupil + brow_svg))
    # "Closed" is a narrow burning line: they never look sleepy or cute.
    closed = (f'  <path d="{d_of(almond(r * 1.25, r * 0.55))}" fill="{INK}"/>\n'
              f'  <path d="{d_of(almond(r * 1.0, r * 0.26))}" fill="{rim}"/>\n'
              f'  <path d="{d_of(almond(r * 0.8, r * 0.12))}" fill="{iris}"/>\n')
    write(species, "eye_closed", plain(view, piv, f"{note} left eye, narrowed (blink).", closed + f'  <path d="{d_of(brow(r * 0.05))}" fill="{OBS}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'))
    write(species, "eye_happy", plain(view, piv, f"{note} left eye: same glare (no happy face).", socket + glow + pupil + brow_svg))
    focus = (socket + f'  <path d="{d_of(almond(r * 1.1, r * 0.8))}" fill="{MAG_O}"/>\n'
             f'  <path d="{d_of(almond(r * 0.9, r * 0.58))}" fill="{MAG_G}"/>\n'
             f'  <path d="{d_of(almond(r * 0.55, r * 0.3))}" fill="{WHITE_HOT}"/>\n' + brow_svg)
    write(species, "eye_focus", plain(view, piv, f"{note} left eye, attacking: white-hot.", focus))


def static_eye(cx, cy, r, slant):
    """A fixed glowing eye drawn inside another part (the side heads, the goat, the serpent)."""
    def almond(w, h):
        pts = [(-w, 0), (-w * 0.3, -h), (w * 0.6, -h * 0.8), (w, -h * 0.1), (w * 0.4, h * 0.6), (-w * 0.5, h * 0.55)]
        return tf(catmull(pts, True, 4), cx, cy, 1.0, slant)
    return (f'  <path d="{d_of(almond(r * 1.25, r * 0.95))}" fill="{INK}"/>\n'
            f'  <path d="{d_of(almond(r * 1.0, r * 0.66))}" fill="{MAG}"/>\n'
            f'  <path d="{d_of(almond(r * 0.8, r * 0.44))}" fill="{MAG_G}"/>\n')


def claw_paw(species, base, claw, note, k=1.0, toes=4, length=13):
    """Big armoured paw: obsidian pad plates, hot claws (inked)."""
    ys = (-10.5, -3.5, 3.5, 10.5) if toes == 4 else (-9, 0, 9)
    sil = catmull([(-20 * k, 0), (-14 * k, -15 * k), (4 * k, -19 * k), (20 * k, -13 * k), (25 * k, 0), (20 * k, 13 * k), (4 * k, 19 * k), (-14 * k, 15 * k)])
    shade = (fill(catmull([(-12 * k, -10 * k), (2 * k, -14 * k), (14 * k, -8 * k), (2 * k, -4 * k)]), OBS_L)
             + line([(-6 * k, 6 * k), (4 * k, 2 * k), (14 * k, 6 * k)], MAG, 2.4 * k) + line([(-6 * k, 6 * k), (4 * k, 2 * k)], MAG_G, 1.0 * k))
    after = ""
    for y in ys:
        a, b = (21 * k, (y - 2.6) * k), (21 * k, (y + 2.6) * k)
        tip = ((21 + length) * k, y * 1.35 * k)
        after += f'  <path d="{d_of([a, tip, b])}" fill="{claw}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    write(species, "paw", part(f"{-28 * k:.0f} {-28 * k:.0f} {68 * k:.0f} {56 * k:.0f}", "0 0", note, d_of(sil), OBS, shade, 9, after))


# =============================================================================================
# CERBERUS - three-headed hellhound
# =============================================================================================
def hound_head_shapes(T, s, horns=True, eye=None):
    """Silhouette + shading + after-ink layers of one hellhound head in local space (pivot at the
    neck, facing +X); T maps local points into the part."""
    sil = catmull([(-6, 0), (0, -30), (24, -44), (52, -44), (78, -30), (100, -22), (132, -16), (142, -6),
                   (142, 6), (132, 16), (100, 22), (78, 30), (52, 44), (24, 44), (0, 30)], True, 5)
    sil = T(sil)
    shade = ""
    shade += fill(T(catmull([(10, -40), (54, -42), (84, -26), (60, -18), (20, -24)])), OBS_L)  # lit crown
    shade += fill(T(mirror(catmull([(10, -40), (54, -42), (84, -26), (60, -18), (20, -24)]))), OBS_L)
    shade += fill(T([(100, -20), (142, -8), (142, 8), (100, 20), (112, 0)]), OBS_D)  # dark muzzle
    shade += fill(T([(126, -7), (146, -5), (146, 5), (126, 7)]), "#140C0C")  # nose
    # brow plates forming the angry V toward the snout
    for sg in (-1, 1):
        shade += fill(T([(46, sg * 40), (90, sg * 10), (96, sg * 16), (56, sg * 46)]), OBS_H)
    shade += crack(T([(16, 0), (40, -4), (62, 2), (88, 0)]), s)
    shade += crack(T([(30, -30), (44, -20), (40, -8)]), s * 0.7) + crack(T([(30, 30), (44, 20), (40, 8)]), s * 0.7)
    after = ""
    for sg in (-1, 1):  # fangs at the lips
        for fx in (108, 120):
            after += f'  <path d="{d_of(T([(fx - 4, sg * 18), (fx + 4, sg * 18), (fx, sg * 28)]))}" fill="#F4E6D0" stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    if horns:
        for sg in (-1, 1):
            after += horn_world(T, (30, sg * 36), sg, s)
    if eye:
        after += eye
    return d_of(sil), shade, after


def horn_world(T, root, sg, s):
    """A horn rooted at `root` in head-local space, mapped through T (so side heads get theirs)."""
    pts_c = []
    x, y = root
    ang = math.pi + sg * 0.75  # back and out
    L = 112
    for i in range(16):
        t = i / 15
        pts_c.append((x, y))
        a = ang + sg * (1.9 * t * t)  # sweeps back, then hooks out and forward at the tip
        x += math.cos(a) * L / 15
        y += math.sin(a) * L / 15
    left, right = [], []
    for i, (px, py) in enumerate(pts_c):
        t = i / 15
        if i < 15:
            dx, dy = pts_c[i + 1][0] - px, pts_c[i + 1][1] - py
        else:
            dx, dy = px - pts_c[i - 1][0], py - pts_c[i - 1][1]
        n = math.hypot(dx, dy) or 1
        nx, ny = -dy / n, dx / n
        w = 22 * (1 - t) ** 0.9 + 1.5
        left.append((px + nx * w / 2, py + ny * w / 2))
        right.append((px - nx * w / 2, py - ny * w / 2))
    out = f'  <path d="{d_of(T(left + right[::-1]))}" fill="{OBS_L}" stroke="{INK}" stroke-width="{4.2 * s:.1f}" stroke-linejoin="round"/>\n'
    out += f'  <path d="{d_of(T(left[:12] + pts_c[:12][::-1]))}" fill="{OBS_H}" opacity="0.6"/>\n'
    for k in (3, 6, 9, 12):
        out += f'  <path d="{d_of(T([left[k], right[k]]), False)}" fill="none" stroke="{OBS_D}" stroke-width="{2 * s:.1f}"/>\n'
    out += f'  <path d="{d_of(T(pts_c[1:10]), False)}" fill="none" stroke="{MAG}" stroke-width="{2.2 * s:.1f}" stroke-linecap="round"/>\n'
    return out


def cerberus():
    sp = "cerberus"
    # --- body: deep-chested hound in black volcanic armour, magma seams between the plates
    # deep chest at the front, a tucked waist, heavy haunches
    sil = catmull([(44, 0), (36, -40), (8, -66), (-30, -64), (-66, -48), (-96, -50), (-130, -56), (-152, -34), (-158, 0),
                   (-152, 34), (-130, 56), (-96, 50), (-66, 48), (-30, 64), (8, 66), (36, 40)], True, 5)
    shade = ""
    for sg in (-1, 1):
        # flank shadow under the plates
        shade += fill(catmull([(-156, sg * 26), (-120, sg * 60), (-70, sg * 54), (-30, sg * 70), (24, sg * 60), (-20, sg * 50), (-80, sg * 40),
                               (-130, sg * 44)]), OBS_D)
        # three big armour plates per side (cel-lit tops), magma glowing only in the seams between them
        plates = [[(-8, sg * 18), (28, sg * 26), (30, sg * 50), (4, sg * 62), (-26, sg * 50)],
                  [(-34, sg * 16), (-66, sg * 22), (-70, sg * 44), (-40, sg * 54), (-30, sg * 36)],
                  [(-86, sg * 18), (-128, sg * 22), (-140, sg * 42), (-112, sg * 54), (-84, sg * 42)]]
        for pl in plates:
            c = catmull(pl, True, 4)
            shade += fill(c, OBS_L) + fill(scale_about(c, 0.62, sg), OBS_H, ' opacity="0.7"')
        shade += crack([(-28, sg * 22), (-30, sg * 42), (-24, sg * 60)], 0.7)
        shade += crack([(-76, sg * 22), (-80, sg * 46)], 0.7)
    # spine: a dark furrow with one molten seam
    shade += fill(catmull([(34, 0), (0, -12), (-70, -10), (-148, -6), (-148, 6), (-70, 10), (0, 12)]), OBS_D)
    shade += crack([(26, 0), (-40, 1), (-100, -1), (-146, 0)], 0.6)
    write(sp, "body", part("-162 -72 210 144", "0 0", "ELYMON Cerberus - deep-chested hellhound in black volcanic armour, magma seams.",
                           d_of(sil), OBS, shade, 13))
    # --- back: the volcanic spine ridge (rigid, drawn over the body)
    back = ""
    xs = [8, -14, -36, -58, -80, -102, -122]
    for i, x in enumerate(xs):
        h = 30 - i * 2.6 + (4 if i % 2 else 0)
        off = 5 if i % 2 else -5
        back += spike((x + 8, off - 8), (x + 8, off + 8), (x - h, off * 1.6), OBS_L)
    for sg in (-1, 1):  # a ruff of spikes round the necks, spikes off the haunches
        for (bx, by, tx, ty) in ((24, 50, -2, 84), (6, 58, -24, 86), (-14, 60, -44, 80)):
            back += spike((bx, sg * (by - 8)), (bx - 14, sg * by), (tx, sg * ty), OBS_L)
        back += spike((-96, sg * 44), (-112, sg * 50), (-138, sg * 76), OBS_L)
    write(sp, "back", plain("-170 -100 210 200", "0 0", "Cerberus - volcanic spine ridge and shoulder spikes (glowing edges).", back))
    # --- main (middle) head
    T = lambda pts: tf(pts, 22, 0, 1.0)  # noqa: E731
    s_d, s_sh, s_af = hound_head_shapes(T, 1.0)
    write(sp, "head", part("-70 -120 250 240", "22 0", "Cerberus - middle head: wedge skull, brow plates in an angry V, fangs, curved horns.",
                           s_d, OBS, s_sh, 12, s_af))
    # --- side head (the left one; mirrored for the right). Pivot at its neck on the shoulder.
    hx, hy = 12, -40
    T2 = lambda pts: tf(pts, hx, hy, 0.8)  # noqa: E731
    eye = static_eye(*T2([(76, -16)])[0], 9.5, 20) + static_eye(*T2([(76, 16)])[0], 9.5, -20)
    s2_d, s2_sh, s2_af = hound_head_shapes(T2, 0.8, True, eye)
    # Its own flames from the jaws (per-head fire) and its pointed ears
    for sg in (-1, 1):
        ear = T2([(26, sg * 26), (-12, sg * 60), (4, sg * 20)])
        s2_af = f'  <path d="{d_of(ear)}" fill="{OBS_L}" stroke="{INK}" stroke-width="3.5" stroke-linejoin="round"/>\n' + s2_af
    write(sp, "head2", part("-60 -150 240 240", f"{hx} {hy}", "Cerberus - side head (left; mirrored right): its own horns, fangs and burning eyes.",
                            s2_d, OBS, s2_sh, 10, s2_af))
    # --- ears of the middle head: pointed, spiked, magma inside
    write(sp, "ear", part("-30 -100 90 90", "34 -36", "Cerberus - pointed armoured ear, magma inside.",
                          d_of([(42, -30), (16, -84), (-14, -44), (8, -30)]), OBS_L,
                          fill([(30, -34), (16, -70), (2, -42)], MAG_D) + fill([(26, -38), (16, -62), (8, -42)], MAG), 9))
    # --- crest: the fire burning between the horns (flickers in game)
    write(sp, "crest", plain("-20 -26 80 52", "40 0", "Cerberus - fire of the middle head, between the horns (flickers).",
                             flame(46, 0, 22, 180)))
    # --- eyes (middle head)
    fierce_eyes(sp, 92, -18, 11, 22, "Cerberus -")
    # --- tail: armoured, spiked, a magma tip
    tail = []
    for i in range(14):
        t = i / 13
        x = -124 - t * 140
        w = 18 * (1 - t) + 3
        tail.append((x, -w - (7 if i % 3 == 1 else 0)))
    top = tail
    bot = [(x, -y) for x, y in tail]
    tail_sil = top + bot[::-1]
    tsh = fill([(x, y * 0.4) for x, y in top] + [(x, -y * 0.1) for x, y in top[::-1]], OBS_L)
    tsh += crack([(-130, 0), (-170, 4), (-210, -2), (-250, 0)], 0.8)
    tafter = flame(-262, 0, 14, 180)
    write(sp, "tail", part("-290 -40 176 80", "-128 0", "Cerberus - armoured spiked tail, magma seam, burning tip.", d_of(tail_sil), OBS, tsh, 9, tafter))
    claw_paw(sp, OBS, MAG_O, "Cerberus - armoured paw, burning claws.", 1.05)


# =============================================================================================
# MAGMA CHIMERA - volcanic lion, goat head on the back, serpent tail
# =============================================================================================
def chimera():
    sp = "magma_chimera"
    sil = catmull([(46, 0), (38, -44), (6, -70), (-46, -74), (-100, -66), (-140, -48), (-160, -20), (-160, 20),
                   (-140, 48), (-100, 66), (-46, 74), (6, 70), (38, 44)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-156, sg * 26), (-110, sg * 64), (-40, sg * 76), (20, sg * 66), (-20, sg * 54), (-110, sg * 50)]), OBS_D)
        # big volcanic armour plates, magma between them
        for (cx, cy, rx, ry) in ((4, 44, 30, 22), (-50, 48, 30, 20), (-106, 44, 28, 20)):
            pts = [(cx - rx, sg * cy), (cx - rx * 0.3, sg * (cy - ry)), (cx + rx * 0.8, sg * (cy - ry * 0.8)), (cx + rx, sg * (cy + ry * 0.2)),
                   (cx + rx * 0.2, sg * (cy + ry)), (cx - rx * 0.8, sg * (cy + ry * 0.7))]
            shade += fill(pts, OBS_L)
            shade += fill(pts[:3] + [(cx, sg * cy)], OBS_H, ' opacity="0.55"')
        shade += crack([(-22, sg * 26), (-24, sg * 46), (-16, sg * 70)])
        shade += crack([(-78, sg * 22), (-80, sg * 48), (-72, sg * 70)])
        shade += crack([(-132, sg * 24), (-140, sg * 44)], 0.8)
    shade += crack([(30, 0), (-20, 4), (-70, -3), (-120, 3), (-150, 0)], 1.1)  # molten spine seam
    write(sp, "body", part("-170 -84 226 168", "0 0", "ELYMON Magma Chimera - massive volcanic lion body, armour plates, molten seams.",
                           d_of(sil), OBS, shade, 14))
    # --- head: lion face inside a heavy mane of obsidian blades swept back, lava glowing between them
    lava = catmull([(-4 + math.cos(t) * (62 if math.cos(t) < 0.2 else 50), math.sin(t) * 64) for t in [i / 18 * math.tau for i in range(18)]], True, 4)
    mane_under = (f'  <path d="{d_of(lava)}" fill="{MAG_D}" stroke="{INK}" stroke-width="9" stroke-linejoin="round"/>\n'
                  f'  <path d="{d_of(scale_about(lava, 0.84))}" fill="{MAG}"/>\n')
    blades = []
    for i in range(22):
        t = i / 21
        a0 = math.radians(64 + t * 232)  # from the right cheek round the back to the left cheek
        r_out = 80 + 10 * math.sin(i * 2.3) + (8 if abs(math.cos(a0)) < 0.5 else 0)
        sweep = 0.35  # tips swept toward the tail
        tip_a = a0 + (sweep if math.sin(a0) > 0 else -sweep) * (1 - abs(math.cos(a0)) * 0.3)
        base = [(math.cos(a0 - 0.12) * 34, math.sin(a0 - 0.12) * 34), (math.cos(a0 + 0.12) * 34, math.sin(a0 + 0.12) * 34)]
        tip = (math.cos(tip_a) * r_out - 6, math.sin(tip_a) * r_out)
        mid_out = (math.cos((a0 + tip_a) / 2 + 0.12) * r_out * 0.66 - 4, math.sin((a0 + tip_a) / 2 + 0.12) * r_out * 0.66)
        blades.append((math.cos(a0), base, mid_out, tip))
    blades.sort(key=lambda b: b[0])  # back blades first, the ones near the face on top
    for _, base, mid_out, tip in blades:
        pts = catmull([base[0], mid_out, tip, base[1]], True, 3)
        mane_under += f'  <path d="{d_of(pts)}" fill="{OBS}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
        mane_under += f'  <path d="{d_of([base[0], mid_out, tip])}" fill="{OBS_L}" opacity="0.8"/>\n'
    face = catmull([(10, 0), (16, -32), (44, -42), (78, -34), (104, -22), (128, -14), (132, 0), (128, 14), (104, 22), (78, 34), (44, 42), (16, 32)], True, 5)
    fsh = fill(catmull([(20, -32), (64, -38), (96, -20), (60, -16)]), OBS_L) + fill(mirror(catmull([(20, -32), (64, -38), (96, -20), (60, -16)])), OBS_L)
    for sg in (-1, 1):
        fsh += fill([(50, sg * 36), (92, sg * 10), (98, sg * 16), (58, sg * 44)], OBS_H)
    fsh += fill([(108, -14), (134, -6), (134, 6), (108, 14)], OBS_D)
    fsh += crack([(24, 0), (52, -3), (80, 2), (104, 0)], 1.0)
    after = ""
    for sg in (-1, 1):
        for fx in (104, 116):
            after += f'  <path d="{d_of([(fx - 4, sg * 18), (fx + 4, sg * 18), (fx, sg * 29)])}" fill="#F4E6D0" stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    write(sp, "head", part("-80 -100 240 200", "16 0", "Magma Chimera - lion face in a mane of obsidian blades over lava, brow plates, fangs.",
                           d_of(face), OBS, fsh, 12, after, mane_under))
    write(sp, "crest", plain("-30 -30 100 60", "30 0", "Magma Chimera - lava welling up through the mane (flickers).", flame(20, 0, 24, 180)))
    fierce_eyes(sp, 84, -18, 11, 24, "Magma Chimera -")
    # --- back: the goat head rising from the back, curled ram horns, burning eyes + dorsal spikes
    back = ""
    for i, x in enumerate((-4, -34, -96, -126)):
        h = 24 - i * 2
        back += spike((x + 8, -7), (x + 8, 7), (x - h, 0), OBS_L)
    gx, gy = -92, -20
    G = lambda pts: tf(pts, gx, gy, 1.0, -78)  # noqa: E731  # the goat rears up out of the left flank
    neck = G(catmull([(-12, -15), (20, -17), (40, -14), (44, 0), (40, 14), (20, 17), (-12, 15)], True, 4))
    back += f'  <path d="{d_of(neck)}" fill="{OBS}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
    goat = G(catmull([(14, -17), (40, -20), (66, -15), (88, -8), (96, 0), (88, 8), (66, 15), (40, 20), (14, 17), (8, 0)], True, 4))
    back += f'  <path d="{d_of(goat)}" fill="{OBS_L}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
    back += f'  <path d="{d_of(G(catmull([(22, -12), (60, -11), (84, -4), (56, -3)])))}" fill="{OBS_H}" opacity="0.6"/>\n'
    back += f'  <path d="{d_of(G([(84, -6), (97, 0), (84, 6)]))}" fill="{OBS_D}"/>\n'
    back += line(G([(24, 0), (50, 1), (76, 0)]), MAG, 3) + line(G([(24, 0), (50, 1), (76, 0)]), MAG_G, 1.2)
    for sg in (-1, 1):  # ram horns: thick ridged coils curling back and round beside the skull
        c = (16, sg * 30)
        pts = []
        for i in range(30):
            t = i / 29
            ang = math.radians(sg * (-60) - sg * t * 300)  # from the skull, back and round
            r = 20 - 9 * t
            pts.append((c[0] + math.cos(ang) * r * 1.15, c[1] + math.sin(ang) * r))
        wpts = G(pts)
        for seg, w in ((wpts[:12], 15), (wpts[11:22], 12), (wpts[21:], 8)):
            back += f'  <path d="{d_of(seg, False)}" fill="none" stroke="{INK}" stroke-width="{w + 4}" stroke-linecap="round" stroke-linejoin="round"/>\n'
        for seg, w in ((wpts[:12], 15), (wpts[11:22], 12), (wpts[21:], 8)):
            back += f'  <path d="{d_of(seg, False)}" fill="none" stroke="{OBS_L}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>\n'
        back += f'  <path d="{d_of(wpts[:20], False)}" fill="none" stroke="{OBS_H}" stroke-width="3" stroke-linecap="round"/>\n'
        for k in range(2, 27, 3):  # ridges across the horn
            (x0, y0), (x1, y1) = wpts[k], wpts[k + 1]
            dx, dy = x1 - x0, y1 - y0
            n = math.hypot(dx, dy) or 1
            w = (15 if k < 12 else (12 if k < 22 else 8)) * 0.5
            back += f'  <path d="M {x0 - dy / n * w:.1f},{y0 + dx / n * w:.1f} L {x0 + dy / n * w:.1f},{y0 - dx / n * w:.1f}" stroke="{OBS_D}" stroke-width="2"/>\n'
        back += static_eye(*G([(58, sg * 10)])[0], 6.5, -78 + sg * 22)
    write(sp, "back", plain("-176 -160 236 236", "-92 -20", "Magma Chimera - goat head rising from the back (ram horns, burning eyes) + dorsal spikes.", back))
    # --- tail: a serpent, scales of obsidian, a fanged head at the end looking back
    pts_t, pts_b = [], []
    for i in range(16):
        t = i / 15
        x = -126 - t * 118
        w = 13 * (1 - t) + 5
        pts_t.append((x, -w))
        pts_b.append((x, w))
    head = catmull([(-240, -9), (-254, -16), (-276, -14), (-294, -5), (-298, 0), (-294, 5), (-276, 14), (-254, 16), (-240, 9)], False, 4)
    t_sil = pts_t + head + pts_b[::-1]
    tsh = ""
    for i in range(1, 15, 2):  # scale bands
        x = -126 - i / 15 * 118
        tsh += line([(x, -18), (x - 6, 0), (x, 18)], OBS_L, 3)
    tsh += crack([(-130, 0), (-180, 2), (-236, 0)], 0.7)
    tsh += fill([(-250, -12), (-280, -10), (-294, -3), (-276, -4)], OBS_H, ' opacity="0.6"')
    tafter = static_eye(-272, -9, 5, 200) + static_eye(-272, 9, 5, 160)
    for sg in (-1, 1):
        tafter += f'  <path d="{d_of([(-292, sg * 3), (-300, sg * 2), (-298, sg * 10)])}" fill="#F4E6D0" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    write(sp, "tail", part("-314 -40 196 80", "-128 0", "Magma Chimera - serpent tail, obsidian scales, a fanged head with burning eyes.",
                           d_of(t_sil), OBS, tsh, 9, tafter))
    claw_paw(sp, OBS, MAG_O, "Magma Chimera - huge armoured paw, burning claws.", 1.15)


# =============================================================================================
# PHOENIX - firebird with huge burning wings
# =============================================================================================
PH_BASE = "#B3261A"
PH_DARK = "#6E1410"
PH_MID = "#E2501C"
PH_LIGHT = "#FF9A2E"


def phoenix():
    sp = "phoenix"
    sil = catmull([(48, 0), (40, -26), (14, -40), (-30, -42), (-80, -32), (-112, -12), (-116, 0), (-112, 12), (-80, 32),
                   (-30, 42), (14, 40), (40, 26)], True, 5)
    shade = ""
    for sg in (-1, 1):
        shade += fill(catmull([(-110, sg * 12), (-70, sg * 36), (-10, sg * 44), (30, sg * 34), (-10, sg * 26), (-70, sg * 22)]), PH_DARK)
    for row in range(5):  # rows of fiery feather scales, lighter toward the spine
        x0 = 20 - row * 26
        for k in (-2, -1, 0, 1, 2):
            y = k * 13
            c = PH_LIGHT if abs(k) == 0 else (PH_MID if abs(k) == 1 else PH_BASE)
            shade += fill([(x0, y - 6), (x0 - 18, y), (x0, y + 6), (x0 - 6, y)], c)
    # obsidian breastplate with magma seams (the armour)
    shade += fill(catmull([(48, 0), (36, -24), (10, -30), (-6, -18), (-6, 18), (10, 30), (36, 24)]), OBS)
    shade += fill(catmull([(40, -6), (28, -22), (10, -24), (4, -10)]), OBS_L)
    shade += crack([(34, 0), (14, -4), (-2, 0)], 0.9) + crack([(24, -18), (16, -8)], 0.6) + crack([(24, 18), (16, 8)], 0.6)
    write(sp, "body", part("-124 -52 180 104", "0 0", "ELYMON Phoenix - firebird body, burning feather scales, obsidian breastplate.",
                           d_of(sil), PH_BASE, shade, 12))
    # --- head: raptor skull, hooked beak, armour plate brow
    hsil = catmull([(-4, 0), (2, -22), (22, -32), (46, -30), (66, -20), (80, -12), (84, 0), (80, 12), (66, 20), (46, 30), (22, 32), (2, 22)], True, 5)
    hsh = fill(catmull([(10, -24), (40, -28), (64, -16), (36, -12)]), PH_MID) + fill(mirror(catmull([(10, -24), (40, -28), (64, -16), (36, -12)])), PH_MID)
    for sg in (-1, 1):
        hsh += fill([(34, sg * 30), (70, sg * 8), (76, sg * 13), (44, sg * 34)], OBS)
    hsh += crack([(10, 0), (34, -2), (58, 0)], 0.7)
    beak = catmull([(70, -14), (96, -12), (122, -6), (132, 4), (120, 2), (96, 8), (70, 12)], True, 4)
    after = f'  <path d="{d_of(beak)}" fill="#E8B04A" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
    after += f'  <path d="{d_of([(110, -4), (132, 4), (118, 1)])}" fill="{OBS_D}"/>\n'
    after += f'  <path d="{d_of([(74, -8), (100, -7), (120, -3)], False)}" fill="none" stroke="#FFE6A0" stroke-width="2.4"/>\n'
    write(sp, "head", part("-30 -60 180 120", "12 0", "Phoenix - raptor head, obsidian brow plates, hooked beak of hot gold.", d_of(hsil), PH_BASE, hsh, 11, after))
    fierce_eyes(sp, 54, -15, 9.5, 26, "Phoenix -", iris=WHITE_HOT, rim=MAG_G)
    # --- crest: a plume of flame sweeping back off the skull (flickers)
    crest = flame(22, -10, 26, 192) + flame(22, 10, 26, 168) + flame(28, 0, 30, 180)
    write(sp, "crest", plain("-90 -50 140 100", "26 0", "Phoenix - flame plume sweeping back from the crown (flickers).", crest))
    # --- wing (left; mirrored): huge, obsidian leading edge, burning primaries swept back
    lead = [(4, -36), (-6, -70), (-22, -112), (-48, -150), (-74, -172)]
    trail = [(-100, -168), (-92, -148), (-120, -150), (-112, -128), (-140, -126), (-128, -104), (-150, -98), (-132, -80), (-150, -66),
             (-122, -58), (-126, -44), (-86, -42), (-40, -36)]
    wsil = catmull(lead + trail, True, 3)
    wsh = ""
    wsh += fill(catmull([(-30, -40), (-60, -70), (-100, -100), (-140, -120), (-150, -64), (-90, -44)]), PH_MID)
    wsh += fill(catmull([(-60, -44), (-100, -64), (-140, -80), (-148, -60), (-100, -46)]), PH_LIGHT)
    for k in range(6):  # feather vanes
        a = (-20 - k * 22, -40 - k * 4)
        b = (-60 - k * 16, -150 + k * 18)
        wsh += line([a, b], PH_DARK, 3)
    edge = catmull([(4, -36), (-6, -70), (-22, -112), (-48, -150), (-74, -172), (-62, -140), (-36, -104), (-16, -66), (-4, -42)], True, 3)
    wsh += fill(edge, OBS) + line([(-2, -50), (-14, -84), (-34, -122), (-60, -156)], MAG, 3) + line([(-2, -50), (-14, -84), (-34, -122)], MAG_G, 1.2)
    wafter = ""
    for (x, y, a) in ((-100, -170, 200), (-124, -150, 195), (-144, -128, 190), (-154, -100, 186), (-154, -68, 182), (-130, -46, 178)):
        wafter += flame(x, y, 16, a, (MAG, MAG_O, MAG_G))
    for (bx, by, tx, ty) in ((-20, -98, -6, -120), (-40, -136, -30, -160)):  # obsidian barbs on the leading edge
        wafter += spike((bx, by), (bx + 10, by + 8), (tx, ty), OBS_L, glow=True, w=3.5)
    write(sp, "wing", part("-200 -210 220 190", "-4 -38", "Phoenix - huge wing: obsidian leading edge with barbs, burning primaries swept back.",
                           d_of(wsil), PH_BASE, wsh, 11, wafter))
    # --- tail: three long burning tail feathers with flame streamers
    t_sil = catmull([(-96, -14), (-150, -34), (-200, -44), (-226, -40), (-190, -22), (-232, 0), (-190, 22), (-226, 40), (-200, 44),
                     (-150, 34), (-96, 14)], True, 3)
    tsh = fill(catmull([(-100, -6), (-160, -16), (-210, -8), (-210, 8), (-160, 16), (-100, 6)]), PH_LIGHT)
    tsh += line([(-100, 0), (-170, 0), (-220, 0)], PH_DARK, 3) + line([(-100, -8), (-170, -28), (-212, -38)], PH_DARK, 2.5) + line([(-100, 8), (-170, 28), (-212, 38)], PH_DARK, 2.5)
    tafter = flame(-232, 0, 20, 180) + flame(-224, -40, 16, 196) + flame(-224, 40, 16, 164)
    write(sp, "tail", part("-290 -70 210 140", "-96 0", "Phoenix - three long burning tail feathers, flame streamers.", d_of(t_sil), PH_BASE, tsh, 9, tafter))


def main():
    cerberus()
    chimera()
    phoenix()
    print("mythic rigs written to", ROOT)


if __name__ == "__main__":
    main()
