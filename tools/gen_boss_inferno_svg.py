"""Phase 4G Inferno Highlands bosses: Cindermaw and the Infernal Dragon (assets/svg/bosses/<boss>/<part>.svg).

Original designs for the top-down view:
  * Cindermaw - a huge, low salamander / volcano dragon in black volcanic-rock armour split by glowing cracks,
    magma rock spikes along its back, a broad lava-lit maw, a heavy tail ending in a smoking volcanic club.
  * Infernal Dragon - obsidian scales veined with magma, a molten core in the chest behind two armour plates that
    swing open, great crimson wings whose trailing edges burn, sweeping horns, gold-flame eyes, a stone-spiked tail.
Same conventions as gen_boss_tundra_svg.py: facing +X, data-units 4, art radius 30 = 120 units, data-pivot =
rotation point, one ink, overhead dome light (spine lit, flanks shaded). Only the left (-y) side of mirrored parts
is authored. Fire is the energy group (flat flame tones, no ink); obsidian / molten rock is the solid group (cel
shading + ink, glowing from inside its cracks).

Run:  python tools/gen_boss_inferno_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "bosses")
INK = "#2B1D1A"
OBS, OBS_D, OBS_L, OBS_X = "#3A2F36", "#211A21", "#5D4E57", "#140E14"   # obsidian black
LAVA, LAVA_R, EMBER, HOT = "#FF7A1F", "#D8331C", "#FFC23A", "#FFF1B8"     # molten orange, lava red, ember yellow
CRIM, CRIM_D, CRIM_L = "#8E1C22", "#5C1018", "#B8332C"                   # deep crimson
GOLD = "#FFB424"                                                          # golden flame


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


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def clipped(sil, base, shading, outline=10, ink=INK, after=""):
    return (f'  <defs>\n    <path id="sil" d="{sil}"/>\n    <clipPath id="clip"><use href="#sil"/></clipPath>\n  </defs>\n'
            f'  <use href="#sil" fill="{base}"/>\n  <g clip-path="url(#clip)">\n{shading}  </g>\n'
            f'  <use href="#sil" fill="none" stroke="{ink}" stroke-width="{outline}"/>\n{after}')


def crack(d, w=5.0):
    """A glowing magma crack: dark red bed, molten orange, a hot yellow thread."""
    return path(d, "none", LAVA_R, w * 1.9) + path(d, "none", LAVA, w) + path(d, "none", EMBER, w * 0.38)


def jag(x0, y0, x1, y1, n, amp, seed):
    """A zig-zag polyline from (x0, y0) to (x1, y1) (crack shapes)."""
    rnd = random.Random(seed)
    dx, dy = x1 - x0, y1 - y0
    ln = math.hypot(dx, dy) or 1.0
    nx, ny = -dy / ln, dx / ln
    pts = [(x0, y0)]
    for i in range(1, n):
        t = i / n
        o = (rnd.random() - 0.5) * 2 * amp
        pts.append((x0 + dx * t + nx * o, y0 + dy * t + ny * o))
    pts.append((x1, y1))
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)


def spike(x, y, length, width, deg, w=6, hot=True, base=OBS, shade=OBS_D, light=OBS_L):
    """An obsidian rock spike from its root (x, y) along deg: dark facet, lit facet, a molten seam and a glowing tip."""
    a = math.radians(deg)

    def pt(u, v):
        rx, ry = rot(u * length, v * width, a)
        return f"{x + rx:.1f},{y + ry:.1f}"
    full = f"M {pt(0, -0.5)} L {pt(0.55, -0.36)} L {pt(1, 0)} L {pt(0.55, 0.36)} L {pt(0, 0.5)} Z"
    dark = f"M {pt(0, 0.02)} L {pt(1, 0)} L {pt(0.55, 0.36)} L {pt(0, 0.5)} Z"
    lit = f"M {pt(0.06, -0.36)} L {pt(0.5, -0.28)} L {pt(0.84, -0.05)} L {pt(0.08, -0.06)} Z"
    s = path(full, base, INK, w) + path(dark, shade) + path(lit, light, None, 0, ' opacity="0.85"')
    if hot:
        s += path(f"M {pt(0.12, 0.04)} L {pt(0.5, 0.0)} L {pt(0.8, 0.02)}", "none", LAVA, max(2.0, width * 0.1))
        s += path(f"M {pt(0.78, -0.08)} L {pt(1, 0)} L {pt(0.78, 0.08)} Z", EMBER, None, 0, ' opacity="0.9"')
    return s


def flame(x, y, length, width, deg, outer=LAVA, inner=EMBER, core=HOT):
    """A flat flame tongue rooted at (x, y), licking along deg (energy group: no ink)."""
    a = math.radians(deg)

    def pt(u, v):
        rx, ry = rot(u * length, v * width, a)
        return f"{x + rx:.1f},{y + ry:.1f}"
    o = f"M {pt(0, -0.5)} C {pt(0.3, -0.62)} {pt(0.6, -0.2)} {pt(1, -0.05)} C {pt(0.7, 0.1)} {pt(0.45, 0.6)} {pt(0, 0.5)} Z"
    i = f"M {pt(0.02, -0.3)} C {pt(0.28, -0.36)} {pt(0.5, -0.1)} {pt(0.72, 0.0)} C {pt(0.48, 0.12)} {pt(0.3, 0.36)} {pt(0.02, 0.3)} Z"
    c = f"M {pt(0.04, -0.14)} C {pt(0.2, -0.16)} {pt(0.32, -0.04)} {pt(0.42, 0.0)} C {pt(0.3, 0.06)} {pt(0.18, 0.16)} {pt(0.04, 0.14)} Z"
    return path(o, outer, None, 0, ' opacity="0.95"') + path(i, inner) + path(c, core, None, 0, ' opacity="0.9"')


# =============================================================================================
# Cindermaw
# =============================================================================================
def cindermaw():
    b = "cindermaw"
    # Torso seen from above: long, low and broad at the shoulders and hips, armoured in rock plates.
    sil = ("M 86,0 C 86,-30 74,-56 48,-62 C 22,-68 2,-56 -20,-54 C -48,-52 -84,-62 -104,-42 C -118,-26 -118,26 -104,42 "
           "C -84,62 -48,52 -20,54 C 2,56 22,68 48,62 C 74,56 86,30 86,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(-14, 58 * s, 112, 24, OBS_D) + el(-14, 66 * s, 100, 10, OBS_X)
    sh += el(-12, 0, 92, 30, OBS_L) + el(-14, 0, 70, 14, "#6E5E66")
    # armour plates: rounded slabs with dark seams between them
    for x in (54, 18, -18, -54, -88):
        for s in (-1, 1):
            sh += path(f"M {x + 14},{6 * s} Q {x + 4},{40 * s} {x - 14},{58 * s}", "none", OBS_X, 5)
    sh += path("M 70,0 L -110,0", "none", OBS_X, 4, ' opacity="0.6"')
    # glowing cracks running between the plates
    sh += crack(jag(60, -18, 24, -44, 4, 6, 1), 5) + crack(jag(60, 18, 24, 44, 4, 6, 2), 5)
    sh += crack(jag(10, -30, -40, -40, 5, 7, 3), 5) + crack(jag(10, 30, -40, 40, 5, 7, 4), 5)
    sh += crack(jag(-50, -14, -96, -30, 4, 6, 5), 4.5) + crack(jag(-50, 14, -96, 30, 4, 6, 6), 4.5)
    sh += crack(jag(-26, -42, -70, -56, 3, 5, 7), 4) + crack(jag(-26, 42, -70, 56, 3, 5, 8), 4)
    write(b, "body", "-130 -80 230 160", "0 0", clipped(sil, OBS, sh, 11), "Cindermaw - armoured volcanic torso with magma cracks.")

    # Magma rock spikes along the spine (drawn over the body, glowing tips).
    sp = ""
    for x, ln, wd in ((-98, 30, 18), (-74, 42, 24), (-48, 54, 28), (-20, 60, 30), (8, 52, 28), (34, 38, 22)):
        for s in (-1, 1):
            sp += spike(x, 14 * s, ln * 0.62, wd * 0.72, 180 - 52 * s, w=5)
        sp += spike(x + 6, 0, ln, wd, 180, w=6)
    write(b, "spikes", "-150 -64 210 128", "0 0", sp, "Cindermaw - magma rock spikes along the back.")

    # Head: broad and flat like a salamander, heavy brow plates, a wide lava-lit maw, ember eyes.
    sil = ("M 112,0 C 112,-20 104,-34 90,-42 C 72,-52 48,-56 24,-52 C 4,-48 -12,-36 -16,-18 C -18,-6 -18,6 -16,18 "
           "C -12,36 4,48 24,52 C 48,56 72,52 90,42 C 104,34 112,20 112,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(40, 46 * s, 70, 12, OBS_D)
    sh += el(36, 0, 66, 22, OBS_L) + el(30, 0, 44, 10, "#6E5E66")
    sh += crack(jag(-10, -10, 30, -24, 3, 4, 11), 4) + crack(jag(-10, 10, 30, 24, 3, 4, 12), 4)
    sh += crack("M 2,0 L 36,0", 3.5)
    after = ""
    # the lip seam: the maw glows between upper and lower jaw all round the snout
    for s in (-1, 1):
        after += path(f"M 104,{-4 * -s} C 100,{26 * s} 84,{38 * s} 62,{42 * s}", "none", LAVA_R, 9)
        after += path(f"M 104,{-4 * -s} C 100,{26 * s} 84,{38 * s} 62,{42 * s}", "none", LAVA, 5)
        after += path(f"M 104,{-4 * -s} C 100,{26 * s} 84,{38 * s} 62,{42 * s}", "none", EMBER, 2)
        for k, (tx, ty) in enumerate(((96, 22), (86, 32), (74, 38))):  # teeth along the seam
            after += path(f"M {tx - 4},{ty * s} L {tx},{(ty + 8) * s} L {tx + 4},{ty * s} Z", "#F3E1C8", INK, 2)
        # brow plates and eyes
        after += path(f"M 30,{14 * s} L 64,{12 * s} L 72,{22 * s} L 38,{30 * s} Z", OBS_X, INK, 4)
        after += path(f"M 46,{20 * s} L 66,{17 * s} L 70,{24 * s} L 54,{28 * s} Z", "#1A0A08", INK, 3)
        after += path(f"M 50,{21 * s} L 64,{19 * s} L 66,{23.5 * s} L 55,{26 * s} Z", LAVA)
        after += path(f"M 56,{21 * s} L 63,{20 * s} L 64,{22.5 * s} Z", HOT)
        after += el(106, 8 * s, 3.5, 2.5, "#1A0A08")  # nostrils
        after += spike(0, 34 * s, 34, 18, 180 + 30 * -s, w=4)  # cheek horns
        after += spike(4, 18 * s, 26, 14, 180 + 10 * -s, w=4)
    write(b, "head", "-56 -70 182 140", "-4 0", clipped(sil, OBS, sh, 10, after=after), "Cindermaw - broad salamander head, lava maw, ember eyes.")

    # Sprawled leg (left): rock-plated limb to the side, four claws.
    sil = "M -18,4 C -20,-16 -14,-40 -4,-58 C 4,-72 22,-78 34,-70 C 44,-62 42,-44 30,-34 C 18,-24 14,-8 16,6 C 10,14 -14,14 -18,4 Z"
    sh = el(10, -40, 20, 30, OBS_L) + crack(jag(4, -6, 20, -56, 3, 4, 20), 3.5)
    after = ""
    for dx, dy, dg in ((40, -74, -40), (44, -60, -10), (38, -46, 20), (18, -80, -80)):
        after += spike(dx - 6, dy, 22, 9, dg, w=3, hot=False, base="#E9D9C2", shade="#9C8670", light="#FFF6E6")
    write(b, "leg", "-30 -100 100 120", "0 0", clipped(sil, OBS, sh, 7, after=after), "Cindermaw - sprawled rock-plated leg with claws (left).")

    # Tail segment (along -X), plated, a crack down the middle, small spikes.
    sil = "M 4,-34 C -30,-34 -76,-28 -104,-20 C -118,-14 -120,-6 -120,0 C -120,6 -118,14 -104,20 C -76,28 -30,34 4,34 C 12,22 12,-22 4,-34 Z"
    sh = el(-58, -26, 72, 9, OBS_D) + el(-58, 26, 72, 9, OBS_D) + el(-58, 0, 60, 11, OBS_L)
    for x in (-24, -60, -96):
        sh += path(f"M {x},-30 Q {x - 8},0 {x},30", "none", OBS_X, 4)
    sh += crack(jag(-4, 0, -116, 0, 6, 5, 30), 4)
    after = spike(-30, 0, 30, 16, 180, w=4) + spike(-72, 0, 26, 14, 180, w=4)
    write(b, "tail", "-136 -46 152 92", "0 0", clipped(sil, OBS, sh, 9, after=after), "Cindermaw - plated tail segment.")

    # Tail club: a lump of volcanic rock with a smoking vent and spikes.
    club = path(blob(-44, 0, 50, 40, 12, 0.18, 40), OBS, INK, 8) + path(blob(-48, -6, 34, 24, 10, 0.2, 41), OBS_L)
    club += el(-46, 0, 14, 12, LAVA_R) + el(-46, 0, 9, 8, LAVA) + el(-47, -1, 4, 3.5, HOT)
    club += crack(jag(-46, 0, -82, -22, 3, 4, 42), 4) + crack(jag(-46, 0, -80, 24, 3, 4, 43), 4) + crack(jag(-46, 0, -14, -26, 3, 4, 44), 3.5)
    for dg, ln in ((180, 40), (215, 30), (145, 30), (250, 22), (110, 22)):
        a = math.radians(dg)
        club += spike(-44 + math.cos(a) * 40, math.sin(a) * 32, ln, 16, dg, w=4)
    write(b, "tail_tip", "-130 -70 140 140", "0 0", club, "Cindermaw - volcanic tail club with a smoking vent.")


# =============================================================================================
# Infernal Dragon
# =============================================================================================
def infernal_dragon():
    t = "infernal_dragon"
    # Torso seen from above: massive and broad in the shoulders, scaled, veined with magma.
    sil = ("M 98,0 C 98,-34 80,-64 52,-78 C 24,-92 -16,-92 -50,-80 C -84,-66 -110,-40 -118,0 "
           "C -110,40 -84,66 -50,80 C -16,92 24,92 52,78 C 80,64 98,34 98,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(-10, 78 * s, 116, 28, OBS_D) + el(-10, 88 * s, 100, 12, OBS_X)
        for row in range(4):  # rows of scales on the flanks
            for k in range(7):
                x = 66 - k * 26 - (row % 2) * 13
                y = (26 + row * 14) * s
                sh += path(f"M {x - 10},{y} Q {x},{y + 10 * s} {x + 10},{y}", "none", OBS_X if row > 1 else OBS_D, 3.5)
    sh += el(-14, 0, 104, 36, OBS_L) + el(-16, 0, 80, 18, "#6E5E66")
    # the magma veins all run back from the core between the shoulders
    for s in (-1, 1):
        sh += crack(jag(30, 18 * s, 0, 46 * s, 4, 6, 50 + s), 5) + crack(jag(0, 46 * s, -60, 58 * s, 5, 8, 52 + s), 4.5)
        sh += crack(jag(20, 24 * s, -40, 26 * s, 5, 6, 54 + s), 4.5) + crack(jag(-40, 26 * s, -104, 20 * s, 5, 6, 56 + s), 4)
        sh += crack(jag(60, 28 * s, 74, 56 * s, 3, 4, 58 + s), 4)
    # the chest well the core sits in
    sh += el(26, 0, 40, 34, "#1A0A08") + el(26, 0, 32, 26, LAVA_R) + el(26, 0, 22, 18, "#3A0A0A", 0.7)
    write(t, "body", "-132 -106 244 212", "0 0", clipped(sil, OBS, sh, 12), "Infernal Dragon - obsidian torso, magma veins, the core well.")

    # Dorsal stone spikes behind the core (drawn over the body).
    c = ""
    for x, ln, wd in ((-112, 34, 18), (-90, 48, 24), (-66, 60, 28), (-40, 64, 30), (-16, 46, 24)):
        for s in (-1, 1):
            c += spike(x, 12 * s, ln * 0.66, wd * 0.76, 180 - 48 * s, w=5)
        c += spike(x + 6, 0, ln, wd, 180, w=6)
    for s in (-1, 1):  # shoulder horns
        c += spike(64, 58 * s, 44, 22, -40 * -s if s < 0 else 40, w=5)
        c += spike(40, 70 * s, 34, 18, (-70 if s < 0 else 70), w=5)
    write(t, "spines", "-196 -118 300 236", "0 0", c, "Infernal Dragon - dorsal stone spikes and shoulder horns.")

    # Molten core: a seething orb of magma inside a cage of rock.
    core = el(0, 0, 30, 30, LAVA_R) + el(-2, -2, 24, 24, LAVA) + el(-4, -4, 15, 15, EMBER) + el(-6, -6, 7, 7, HOT)
    core += path("M -26,-12 C -10,-4 10,-6 26,-14 M -24,14 C -8,8 12,10 26,16", "none", LAVA_R, 3, ' opacity="0.8"')
    for dg in range(0, 360, 60):  # the cage of rock round it
        a = math.radians(dg + 15)
        x, y = math.cos(a) * 30, math.sin(a) * 30
        core += spike(x * 1.2, y * 1.2, 14, 12, dg + 195, w=3, hot=False)
    write(t, "core", "-44 -44 88 88", "0 0", core, "Infernal Dragon - molten core (weak point when the plates open).")

    # Chest plate (left half): a heavy obsidian shield covering the core, swung open when exposed.
    sil = "M 40,0 C 40,-20 30,-40 10,-46 C -10,-50 -30,-42 -38,-26 C -44,-14 -44,-4 -40,0 Z"
    sh = el(4, -30, 30, 14, OBS_L) + path("M 30,-10 L -32,-10", "none", OBS_X, 3) + path("M 26,-26 L -26,-28", "none", OBS_X, 3)
    after = crack("M 38,-2 L -38,-2", 3) + spike(10, -44, 20, 12, -90, w=3) + spike(-16, -40, 16, 10, -110, w=3)
    write(t, "plate", "-50 -70 100 76", "0 0", clipped(sil, OBS, sh, 7, after=after), "Infernal Dragon - chest armour plate (left), opens to bare the core.")

    # Neck segment along +X.
    sil = "M -10,0 C -10,-38 10,-42 40,-34 C 70,-28 100,-24 120,-20 C 132,-16 134,-6 134,0 C 134,6 132,16 120,20 C 100,24 70,28 40,34 C 10,42 -10,38 -10,0 Z"
    sh = el(60, -30, 80, 10, OBS_D) + el(60, 30, 80, 10, OBS_D) + el(60, 0, 70, 12, OBS_L)
    for x in range(10, 130, 22):
        sh += path(f"M {x},-24 Q {x + 9},0 {x},24", "none", OBS_X, 3)
    sh += crack(jag(-6, 0, 128, 0, 7, 4, 60), 4)
    after = spike(20, 0, 30, 16, 180, w=4) + spike(60, 0, 26, 14, 180, w=4) + spike(98, 0, 20, 12, 180, w=4)
    write(t, "neck", "-26 -50 172 100", "0 0", clipped(sil, OBS, sh, 10, after=after), "Infernal Dragon - neck segment.")

    # Head: long horned skull, heavy jaw, gold-flame eyes, sweeping horns, a burning throat seam.
    sil = ("M 140,0 C 140,-12 132,-18 120,-20 C 104,-22 90,-30 74,-40 C 58,-50 36,-52 18,-48 C 0,-44 -14,-30 -18,-14 "
           "C -22,-6 -22,6 -18,14 C -14,30 0,44 18,48 C 36,52 58,50 74,40 C 90,30 104,22 120,20 C 132,18 140,12 140,0 Z")
    sh = ""
    for s in (-1, 1):
        sh += el(36, 42 * s, 62, 12, OBS_D)
        sh += path(f"M 72,{28 * s} C 92,{20 * s} 112,{17 * s} 132,{10 * s}", "none", LAVA_R, 6)
        sh += path(f"M 72,{28 * s} C 92,{20 * s} 112,{17 * s} 132,{10 * s}", "none", LAVA, 3)
    sh += el(40, 0, 68, 18, OBS_L) + el(92, 0, 42, 8, "#6E5E66")
    sh += crack(jag(-10, 0, 60, 0, 4, 4, 70), 3.5)
    after = ""
    for s in (-1, 1):  # great swept horns, brow horns, cheek spikes, eyes
        after += spike(2, 32 * s, 116, 30, 180 + 24 * -s, w=6, base="#4A3D45", light="#7A6A72")
        after += spike(-4, 16 * s, 70, 20, 180 + 8 * -s, w=5)
        after += spike(44, 42 * s, 32, 14, 180 - 52 * s, w=4)
        after += path(f"M 50,{20 * s} L 76,{13 * s} L 84,{20 * s} L 66,{29 * s} Z", "#1A0A08", INK, 5)
        after += path(f"M 54,{20.5 * s} L 75,{15.5 * s} L 80,{20.5 * s} L 65,{26 * s} Z", GOLD)
        after += path(f"M 63,{19.5 * s} L 73,{17.5 * s} L 74,{20.5 * s} Z", HOT)
        after += path(f"M 44,{12 * s} L 80,{7 * s} L 88,{14 * s} L 52,{19 * s} Z", OBS_X, INK, 4)
        after += el(130, 7 * s, 4, 3, "#1A0A08")
    write(t, "head", "-130 -100 280 200", "-6 0", clipped(sil, OBS, sh, 10, after=after), "Infernal Dragon - horned head, gold-flame eyes.")

    # Wing (left): obsidian bone arm, crimson membrane veined with magma, the trailing edge on fire.
    fingers = [(44, -160), (-8, -262), (-76, -244), (-128, -200), (-148, -126)]
    mem = ("M 0,0 L 36,-74 L 44,-160 L 22,-242 L -8,-262 Q -40,-236 -76,-244 Q -96,-210 -128,-200 "
           "Q -130,-158 -148,-126 Q -108,-84 -92,-30 Q -44,-24 0,0 Z")
    w = ""
    # the burning trailing edge: flame tongues licking backwards off the membrane scallops
    for (x0, y0), (x1, y1) in zip(fingers[1:], fingers[2:] + [(-92, -30)]):
        for k in range(3):
            u = (k + 0.5) / 3
            x, y = x0 + (x1 - x0) * u, y0 + (y1 - y0) * u
            out = math.degrees(math.atan2(y, x)) + 8
            w += flame(x, y, 46 + 14 * ((k + int(abs(x0))) % 2), 26, out)
    w += path(mem, CRIM, INK, 8)
    w += path("M 0,0 L 36,-74 L 44,-160 L 22,-242 L -8,-262 Q -40,-236 -76,-244 Q -54,-160 0,0 Z", CRIM_L, None, 0, ' opacity="0.75"')
    w += path("M 0,0 Q -54,-160 -76,-244 Q -96,-210 -128,-200 Q -84,-116 0,0 Z", CRIM_D, None, 0, ' opacity="0.7"')
    for fx_, fy_ in fingers[1:]:  # magma veins through the membrane, along the finger bones
        mx, my = (44 + fx_) / 2 + 6, (-160 + fy_) / 2
        w += crack(jag(44, -150, mx, my, 3, 5, int(fx_ * 7 + fy_)), 3)
    for fx_, fy_ in fingers[1:]:
        w += path(f"M 44,-160 L {fx_},{fy_}", "none", INK, 12) + path(f"M 44,-160 L {fx_},{fy_}", "none", OBS, 7) + path(f"M 42,-162 L {fx_ + 2},{fy_}", "none", OBS_L, 2.5)
    w += path("M 0,0 L 36,-74 L 44,-160 L 22,-242", "none", INK, 20) + path("M 0,0 L 36,-74 L 44,-160 L 22,-242", "none", OBS, 12) + path("M 2,-2 L 34,-74 L 41,-160", "none", OBS_L, 4)
    for fx_, fy_ in fingers[1:]:  # a claw at every finger tip
        ang = math.degrees(math.atan2(fy_ + 160, fx_ - 44))
        w += spike(fx_, fy_, 30, 14, ang, w=4)
    w += spike(22, -242, 46, 20, -100, w=5) + spike(36, -74, 28, 14, -20, w=4) + spike(44, -160, 32, 15, -40, w=4)
    write(t, "wing", "-210 -320 290 336", "0 0", w, "Infernal Dragon - fire wing, left (mirrored for the right).")

    # Leg: a clawed foot.
    leg = clipped("M -26,0 C -26,-24 -8,-30 12,-28 C 32,-26 42,-12 42,0 C 42,12 32,26 12,28 C -8,30 -26,24 -26,0 Z", OBS,
                  el(-2, 0, 22, 22, OBS_L) + crack(jag(-18, 0, 30, 0, 3, 4, 80), 3), 8,
                  after="".join(spike(34, y, 28, 10, y * 1.6, w=4, hot=False, base="#E9D9C2", shade="#9C8670", light="#FFF6E6") for y in (-15, 0, 15)))
    write(t, "leg", "-38 -38 112 76", "0 0", leg, "Infernal Dragon - clawed foot.")

    # Tail segment and stone-spiked tip.
    sil = "M 0,-32 C -30,-32 -70,-26 -100,-19 C -116,-15 -120,-6 -120,0 C -120,6 -116,15 -100,19 C -70,26 -30,32 0,32 C 8,20 8,-20 0,-32 Z"
    sh = el(-60, -26, 70, 8, OBS_D) + el(-60, 26, 70, 8, OBS_D) + el(-60, 0, 56, 10, OBS_L) + crack(jag(-2, 0, -116, 0, 6, 4, 90), 3.5)
    after = spike(-30, 0, 30, 16, 180, w=4) + spike(-70, 0, 26, 14, 180, w=4)
    for s in (-1, 1):
        after += spike(-50, 22 * s, 22, 11, 180 - 60 * s, w=3)
    write(t, "tail", "-136 -50 150 100", "0 0", clipped(sil, OBS, sh, 10, after=after), "Infernal Dragon - tail segment.")
    tip = ""
    for dg, ln, wd in ((180, 100, 40), (205, 66, 26), (155, 66, 26), (240, 44, 20), (120, 44, 20)):
        tip += spike(-10, 0, ln, wd, dg, w=6)
    tip += path(blob(-10, 0, 22, 20, 9, 0.2, 95), OBS, INK, 6) + crack("M -24,-6 L -10,0 L 4,8", 3)
    write(t, "tail_tip", "-124 -76 140 152", "0 0", tip, "Infernal Dragon - stone-spiked tail mace.")


# =============================================================================================
# Shared Inferno pieces: Inferno Altar, lava pool, coal, meteor, magma rock, fissure, Inferno Heart
# =============================================================================================
def common():
    v = "inferno"
    # Inferno Altar: a cracked basalt dais, lava running in channels to a socket at its heart, obsidian pillars.
    h = el(4, 12, 156, 122, "#140A0A", 0.35) + path(blob(0, 4, 142, 110, 18, 0.10, 150), "#4A3B3E", INK, 7)
    h += path(blob(-4, 0, 122, 92, 16, 0.12, 151), "#5E4E52")
    for r, rr in ((98, 74), (66, 50)):
        h += path(blob(0, 0, r, rr, 16, 0.06, 152 + r), "none", "#2E2226", 5)
    for i in range(6):  # lava channels from the rim to the socket
        a = 2 * math.pi * i / 6 + 0.3
        h += crack(jag(math.cos(a) * 112, math.sin(a) * 84, math.cos(a) * 40, math.sin(a) * 30, 4, 6, 160 + i), 6)
    for i in range(8):  # obsidian pillars round the rim
        a = 2 * math.pi * i / 8 + 0.1
        x, y = math.cos(a) * 122, math.sin(a) * 94
        tall = i % 2 == 0
        h += spike(x, y + 12, 74 if tall else 48, 30 if tall else 24, -90 + (x / 122) * 14, w=6)
    h += path(blob(0, 0, 46, 36, 14, 0.1, 170), "#2E2226", INK, 8) + path(blob(0, -2, 36, 27, 12, 0.1, 171), LAVA_R)
    h += path(blob(0, -3, 26, 19, 10, 0.12, 172), LAVA) + path(blob(-2, -5, 14, 10, 9, 0.15, 173), EMBER)
    write(v, "shrine", "-176 -160 352 300", "0 0", h, "Inferno - Inferno Altar (Infernal Dragon summoning site).")

    # Lava pool: a molten slick with a cooling crust (flat decal; the renderer adds the glow).
    lp = path(blob(0, 0, 100, 92, 16, 0.2, 180), "#3A1410", INK, 5, ' opacity="0.95"') + path(blob(-2, -2, 90, 82, 16, 0.2, 181), LAVA_R)
    lp += path(blob(-6, -6, 70, 62, 14, 0.25, 182), LAVA) + path(blob(-10, -10, 40, 34, 12, 0.3, 183), EMBER, None, 0, ' opacity="0.9"')
    for k, (x, y, r) in enumerate(((-50, 30, 22), (46, -40, 18), (40, 44, 26), (-40, -50, 16))):  # floating crust
        lp += path(blob(x, y, r, r * 0.7, 8, 0.4, 190 + k), "#3A2A2E", INK, 3) + path(blob(x - 3, y - 3, r * 0.6, r * 0.4, 7, 0.4, 195 + k), "#5A4448")
    lp += el(20, 10, 6, 6, HOT, 0.85) + el(-24, 4, 4, 4, HOT, 0.85)
    write(v, "lava_pool", "-110 -104 220 208", "0 0", lp, "Inferno - lava pool (burns, slows).")

    # A glowing coal: a chunk of rock burning through its cracks.
    co = path(blob(0, 0, 36, 30, 10, 0.3, 200), "#2E2226", INK, 7) + path(blob(-6, -6, 22, 16, 9, 0.3, 201), "#4E3E44")
    co += crack(jag(-26, 6, 24, -4, 4, 6, 202), 5) + crack(jag(-4, -22, 6, 22, 3, 5, 203), 4)
    write(v, "coal", "-46 -42 92 84", "0 0", co, "Inferno - burning coal spat by Cindermaw.")

    # Meteor: a molten boulder (the renderer adds the fire trail).
    me = path(blob(0, 0, 54, 50, 13, 0.22, 210), OBS, INK, 9) + path(blob(-10, -10, 34, 28, 11, 0.25, 211), OBS_L)
    me += path(blob(16, 14, 20, 16, 9, 0.3, 212), LAVA_R) + path(blob(16, 14, 12, 9, 8, 0.3, 213), EMBER)
    me += crack(jag(-40, 14, 30, -30, 5, 8, 214), 6) + crack(jag(-20, -40, 10, 40, 5, 8, 215), 5)
    write(v, "meteor", "-66 -62 132 124", "0 0", me, "Inferno - molten meteor.")

    # Magma rock: a basalt outcrop with a molten seam (arena dressing), upright, light from the top-left.
    mr = el(0, 34, 60, 18, "#140A0A", 0.4)
    mr += spike(-30, 34, 70, 34, -100, w=7) + spike(26, 34, 56, 30, -78, w=7) + spike(0, 36, 104, 44, -90, w=8)
    write(v, "magma_rock", "-80 -90 160 140", "0 34", mr, "Inferno - basalt outcrop with molten seams.")

    # Fissure: a split in the ground glowing from below (the dragon climbs out of it).
    fi = path(blob(0, 0, 150, 70, 14, 0.25, 220), "#1E1214", None, 0, ' opacity="0.85"')
    fi += path("M -140,0 L -90,-14 L -40,6 L 0,-10 L 40,8 L 90,-6 L 140,4 L 92,18 L 40,26 L 0,10 L -40,24 L -92,12 Z", LAVA_R, INK, 6)
    fi += path("M -110,2 L -80,-6 L -40,10 L 0,-2 L 40,14 L 84,4 L 112,6 L 80,12 L 40,20 L 0,8 L -40,18 L -84,8 Z", LAVA)
    fi += crack("M -100,2 L -40,12 L 0,2 L 50,14 L 100,6", 4)
    for x, y, dg in ((-120, -30, 200), (-40, -40, 250), (60, -36, 290), (110, 34, 20), (-70, 40, 140), (20, 44, 100)):
        fi += crack(jag(x * 0.6, y * 0.3, x, y, 3, 6, int(x + y + 300)), 3)
    write(v, "crack", "-170 -90 340 180", "0 0", fi, "Inferno - glowing fissure.")

    # Inferno Heart (item icon): a molten heart beating inside a split obsidian shell.
    ih = path("M 0,40 C -30,22 -48,2 -48,-18 C -48,-36 -32,-46 -18,-46 C -8,-46 -2,-40 0,-32 C 2,-40 8,-46 18,-46 C 32,-46 48,-36 48,-18 C 48,2 30,22 0,40 Z", OBS, INK, 8)
    ih += path("M -40,-20 C -40,-34 -28,-40 -18,-40 C -10,-40 -4,-34 -4,-28", "none", OBS_L, 6)
    ih += path("M 0,34 C -14,24 -24,14 -26,0 C -14,4 -6,-6 0,-18 C 6,-6 14,4 26,0 C 24,14 14,24 0,34 Z", LAVA_R)
    ih += path("M 0,26 C -8,18 -14,10 -16,2 C -8,4 -3,-2 0,-8 C 3,-2 8,4 16,2 C 14,10 8,18 0,26 Z", LAVA)
    ih += el(0, 8, 6, 8, EMBER) + el(-1, 6, 2.5, 3.5, HOT)
    ih += crack(jag(-30, -30, -10, -6, 3, 3, 230), 3) + crack(jag(30, -26, 12, -4, 3, 3, 231), 3)
    ih += flame(0, -30, 34, 18, -90)
    write(v, "inferno_heart", "-60 -72 120 124", "0 0", ih, "Inferno Heart - offered at the Inferno Altar to call the Infernal Dragon.")


cindermaw()
infernal_dragon()
common()
print("ok")
