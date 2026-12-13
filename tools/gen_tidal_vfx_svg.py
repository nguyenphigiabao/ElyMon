"""Mythical Pets, TIDAL batch (2026-12-10): VFX sprites, assets/svg/vfx/tidal/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c): sea water,
foam, spray and abyssal light = flat tones (foam white, aqua, sea blue, a deep navy rim), NO ink; the
Kraken's armoured arm and sea crystals = SOLIDS, cel shaded with the ink #2B1D1A. Owner rules kept: no
generic rings, no flat discs, no stiff upright column ending in a cap (the water column of the Wrath of the
Deep is a twisting waterspout that flares out into spray), ground patches with uneven lobes.

  tidal_wave        A great wave front seen from above travelling +X: a curling crest of foam over a band
                    of deep water, ragged spray along the lip, uneven along its length (tsunami, Tidal Surge).
  water_spout       A twisting waterspout (foot at the bottom): spiralling bands of water, a skirt of spray at
                    the foot, flaring out into spray at the top (Wrath of the Deep, Leviathan evolution).
  whirlpool         Top-down: spiral arms of foam and dark water winding into a deep eye (Maelstrom, Prison).
  kraken_arm        A giant armoured kraken tentacle rearing out of the water (foot at the bottom): plated
                    outer side with hooked spikes, suckers on the inner curl, a curled tip.
  tide_spear        Tidal Spear: a spear of high-pressure water pointing +X, twisting jet, foaming head.
  pressure_burst    A crown of water flung up by a burst of pressure (foot at the bottom): uneven sheets, drops.
  wet_ground        Top-down: a soaked patch of ground, puddles and foam flecks, lobed (no disc).
  leviathan_spirit  The Leviathan's head (front view): bony horned crown, jaws gaping, deep-blue glowing eyes.
  kraken_spirit     The Kraken rising (front view): armoured mantle, burning eyes, great arms spread out.
  hippocampus_spirit The Hippocampus (side view, facing +X): a charging warhorse of water, fin crest, mane of
                    living water streaming back, the fish tail curling behind.
  sea_crystal       A shard of coral / sea crystal (solid, inked): debris of the Hippocampus' hooves.

Run:  python tools/gen_tidal_vfx_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "tidal")
INK = "#2B1D1A"
FOAM = "#F2FDFF"
SPRAY = "#BFF0FF"
AQUA = "#5CC8EE"
SEA = "#2588C8"
DEEP = "#16508E"
ABYSS = "#0C2A55"
RIM = "#0A1E44"
TURQ = "#4FE6D6"
GLOW = "#8AF6FF"
CORE = "#EAFFFF"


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


def drop(cx, cy, r, ang):
    """A teardrop pointing along `ang` (tail away from the travel)."""
    pts = []
    for i in range(14):
        a = i / 14 * math.tau
        rr = r * (1.0 + 1.3 * max(0.0, -math.cos(a)) ** 3)
        pts.append((cx + math.cos(a + ang) * rr, cy + math.sin(a + ang) * rr))
    return pts


def band(center, widths):
    """Closed outline around a centre line with per-point half widths."""
    left, right = [], []
    for i, (x, y) in enumerate(center):
        if i == 0:
            dx, dy = center[1][0] - x, center[1][1] - y
        elif i == len(center) - 1:
            dx, dy = x - center[i - 1][0], y - center[i - 1][1]
        else:
            dx, dy = center[i + 1][0] - center[i - 1][0], center[i + 1][1] - center[i - 1][1]
        ln = math.hypot(dx, dy) or 1.0
        nx, ny = -dy / ln, dx / ln
        w = widths[i]
        left.append((x + nx * w, y + ny * w))
        right.append((x - nx * w, y - ny * w))
    return left + right[::-1]


# ---------------------------------------------------------------------------------------------
def tidal_wave():
    W, H = 200, 340
    rng = random.Random(3)
    out = ""
    # the body of the wave: a long crescent bowing toward +X, uneven along its length
    n = 26
    front, back = [], []
    for i in range(n + 1):
        t = i / n
        y = 14 + t * (H - 28)
        bow = math.sin(t * math.pi)
        wob = 7 * math.sin(t * 9.0 + 1.3) + 4 * math.sin(t * 17.0)
        fx = 118 + 44 * bow + wob
        thick = 16 + 70 * bow ** 0.8 + 6 * math.sin(t * 11.0)
        front.append((fx, y))
        back.append((fx - thick, y + 2 * math.sin(t * 7)))
    body = front + back[::-1]
    out += path(poly(body), RIM, ' opacity="0.85"')
    inner = [(x - 4, y) for x, y in front] + [(x + 6, y) for x, y in back[::-1]]
    out += path(poly(inner), DEEP)
    mid = [(x - 6, y) for x, y in front] + [((fx + bx) / 2 + 4, by) for (fx, _), (bx, by) in zip(front[::-1], back[::-1])]
    out += path(poly(mid), SEA)
    # the face of the wave rising to the lip
    face = [(x - 3, y) for x, y in front] + [(x - 16 - 10 * math.sin(i / n * math.pi), y) for i, (x, y) in enumerate(front)][::-1]
    out += path(poly(face), AQUA)
    # the curling crest of foam along the lip (ragged, overhanging toward +X)
    lip = []
    for i, (x, y) in enumerate(front):
        t = i / n
        lip.append((x + 6 + 8 * math.sin(t * math.pi) + 3 * math.sin(i * 1.7), y))
    lip_back = [(x - 12 - 6 * math.sin(i / n * math.pi), y + 2) for i, (x, y) in enumerate(front)]
    out += path(poly(lip + lip_back[::-1]), SPRAY)
    out += path(poly([(x - 2, y) for x, y in lip] + [(x + 4, y) for x, y in lip_back[::-1]]), FOAM)
    # foam claws hanging over the face (the curl)
    for i in range(2, n - 1, 2):
        x, y = lip[i]
        h = 10 + 12 * math.sin(i / n * math.pi)
        out += path(poly([(x - 2, y - 6), (x + h * 0.7, y - 2), (x + h * 0.3, y + 3), (x - 6, y + 5)]), FOAM)
    # spray thrown off the lip
    for _ in range(26):
        t = rng.random()
        i = int(t * n)
        x, y = lip[i]
        r = 2 + rng.random() * 4.5
        out += path(poly(blob(x + 6 + rng.random() * 26, y + rng.uniform(-6, 6), r, 8, rng, 0.25)), FOAM, f' opacity="{0.55 + 0.45 * rng.random():.2f}"')
    # streaks of foam on the back of the wave
    for k in range(5):
        pts = [(back[i][0] + 14 + 10 * k + 4 * math.sin(i), back[i][1]) for i in range(3 + k, n - 3 - k)]
        out += stroke(pts, SPRAY, 2.4, ' opacity="0.55"')
    write("tidal_wave", out, f"0 0 {W} {H}")


def water_spout():
    W, H = 220, 400
    cx, foot = 110, 384
    rng = random.Random(5)
    out = ""
    # the skirt of spray churning at the foot (wide, low, uneven)
    skirt = []
    for i in range(22):
        a = math.pi + i / 21 * math.pi
        r = 92 + 14 * math.sin(i * 1.9) + rng.random() * 8
        skirt.append((cx + math.cos(a) * r, foot - 10 + math.sin(a) * r * 0.32))
    skirt += [(cx + 88, foot), (cx - 88, foot)]
    out += path(poly(skirt), SEA, ' opacity="0.85"')
    out += path(poly([(cx + (x - cx) * 0.8, foot - 6 + (y - foot + 6) * 0.75) for x, y in skirt]), AQUA)
    # the twisting funnel: narrow waist low, widening toward the top where it flares into spray
    def half(y):
        t = (foot - 20 - y) / (foot - 70)
        return 26 + 20 * t + 48 * max(0.0, t - 0.7) ** 1.6 * 4

    left, right = [], []
    for k in range(24):
        y = foot - 20 - k * (foot - 70) / 23
        h = half(y)
        sway = 6 * math.sin(k * 0.55)
        left.append((cx - h + sway, y))
        right.append((cx + h + sway, y))
    funnel = left + right[::-1]
    out += path(poly(funnel), DEEP, ' opacity="0.9"')
    out += path(poly([(x + 6, y) for x, y in left] + [(x - 14, y) for x, y in right[::-1]]), SEA)
    # spiral bands winding up the funnel (the twist)
    for j in range(5):
        pts = []
        for k in range(40):
            t = k / 39
            y = foot - 24 - t * (foot - 80)
            h = half(y)
            a = t * 6.0 + j * 1.25
            x = cx + math.sin(a) * h * 0.92 + 6 * math.sin(t * 13)
            if math.cos(a) > -0.1:  # only the front faces of the twist
                pts.append((x, y))
            elif len(pts) > 1:
                out += stroke(pts, AQUA if j % 2 else SPRAY, 7 - j * 0.6, ' opacity="0.85"')
                pts = []
        if len(pts) > 1:
            out += stroke(pts, AQUA if j % 2 else SPRAY, 7 - j * 0.6, ' opacity="0.85"')
    # the bright core of rushing water
    core = [(cx - 8 + 3 * math.sin(k), foot - 30 - k * 14) for k in range(20)]
    out += stroke(core, GLOW, 7, ' opacity="0.5"')
    # the crown flaring out into spray (sheets bending outward, no cap)
    top = foot - 70 - (foot - 70) + 70
    for sg in (-1, 1):
        for k in range(4):
            base = (cx + sg * (40 + k * 12), 96 + k * 8)
            tip = (cx + sg * (92 + k * 14), 36 + k * 18 + rng.random() * 10)
            mid = (cx + sg * (70 + k * 10), 52 + k * 10)
            pts = [base, mid, tip]
            out += stroke(pts, SPRAY if k % 2 else FOAM, 10 - k * 1.5, ' opacity="0.9"')
    for _ in range(46):
        a = rng.uniform(-math.pi * 0.95, -math.pi * 0.05)
        r = rng.uniform(40, 108)
        x = cx + math.cos(a) * r
        y = 92 + math.sin(a) * r * 0.75
        out += path(poly(blob(x, y, 2 + rng.random() * 4, 8, rng, 0.25)), FOAM, f' opacity="{0.5 + 0.5 * rng.random():.2f}"')
    _ = top
    write("water_spout", out, f"0 0 {W} {H}")


def whirlpool():
    S = 300
    c = S / 2
    rng = random.Random(7)
    out = ""
    # the churned water of the pool (lobed, not a disc)
    out += path(poly(blob(c, c, 132, 40, rng, 0.08)), DEEP, ' opacity="0.7"')
    out += path(poly(blob(c, c, 112, 36, rng, 0.1)), SEA, ' opacity="0.75"')
    # dark spiral arms winding into the eye
    arms = 5
    for j in range(arms):
        pts_w = []
        widths = []
        for k in range(36):
            t = k / 35
            a = j * math.tau / arms + t * 4.2
            r = 128 * (1 - t) ** 0.9 + 6
            pts_w.append((c + math.cos(a) * r, c + math.sin(a) * r))
            widths.append(3 + 12 * math.sin(t * math.pi) * (1 - 0.5 * t))
        out += path(poly(band(pts_w, widths)), ABYSS, ' opacity="0.85"')
    # foam spirals between them
    for j in range(arms):
        pts_w = []
        widths = []
        for k in range(34):
            t = k / 33
            a = j * math.tau / arms + 0.6 + t * 4.2
            r = 124 * (1 - t) ** 0.9 + 10
            pts_w.append((c + math.cos(a) * r, c + math.sin(a) * r))
            widths.append(1.5 + 6 * math.sin(t * math.pi))
        out += path(poly(band(pts_w, widths)), FOAM, ' opacity="0.9"')
        out += stroke(pts_w[:20], AQUA, 2.5, ' opacity="0.7"')
    # the eye: a deep hole with a glowing abyssal heart
    out += path(poly(blob(c, c, 26, 18, rng, 0.15)), RIM)
    out += path(poly(blob(c, c, 15, 14, rng, 0.2)), "#061430")
    out += path(poly(blob(c + 2, c - 2, 7, 10, rng, 0.2)), GLOW, ' opacity="0.55"')
    for _ in range(30):  # foam flecks
        a = rng.random() * math.tau
        r = 30 + rng.random() * 100
        out += path(poly(blob(c + math.cos(a) * r, c + math.sin(a) * r, 1.5 + rng.random() * 3, 7, rng, 0.2)), FOAM,
                    f' opacity="{0.5 + 0.5 * rng.random():.2f}"')
    write("whirlpool", out, f"0 0 {S} {S}")


def kraken_arm():
    W, H = 200, 400
    rng = random.Random(9)
    out = ""
    # centre line: rises from the foot, bows, curls over at the top
    cen = []
    for k in range(30):
        t = k / 29
        if t < 0.72:
            u = t / 0.72
            x = 96 + 18 * math.sin(u * 2.4) - 10 * u
            y = 382 - u * 290
        else:
            u = (t - 0.72) / 0.28
            a = math.pi + u * 2.6
            x = 112 + math.cos(a) * (34 - 14 * u) + 12
            y = 92 + math.sin(a) * (34 - 14 * u) - 2 - 10 * u
        cen.append((x, y))
    widths = [32 * (1 - k / 29) ** 0.75 + 4 for k in range(30)]
    outline = band(cen, widths)
    out += inked(outline, "#3E2C5E", 4.0)
    # lit spine side (left), dark inner side (right) with suckers
    lit = band([(x - widths[i] * 0.35, y) for i, (x, y) in enumerate(cen)], [w * 0.5 for w in widths])
    out += path(poly(lit), "#6A4E92")
    out += path(poly(band([(x - widths[i] * 0.45, y) for i, (x, y) in enumerate(cen)], [w * 0.18 for w in widths])), "#9B7CC4")
    # the inner (sucker) side, pale
    inner = band([(x + widths[i] * 0.45, y) for i, (x, y) in enumerate(cen)], [w * 0.4 for w in widths])
    out += path(poly(inner), "#C9A9C8")
    for i in range(2, 27, 2):
        x, y = cen[i]
        r = widths[i] * 0.32
        sx = x + widths[i] * 0.5
        out += f'  <ellipse cx="{sx:.1f}" cy="{y:.1f}" rx="{r:.1f}" ry="{r * 0.8:.1f}" fill="#F1D9E4" stroke="{INK}" stroke-width="1.6"/>\n'
        out += f'  <ellipse cx="{sx:.1f}" cy="{y + 0.6:.1f}" rx="{r * 0.45:.1f}" ry="{r * 0.36:.1f}" fill="#8B5A7E"/>\n'
    # armour plates along the outer side, each with a hooked spike
    for i in range(3, 24, 3):
        x, y = cen[i]
        w = widths[i]
        px = x - w * 0.95
        plate = [(px - 2, y - w * 0.55), (px + w * 0.5, y - w * 0.4), (px + w * 0.55, y + w * 0.45), (px - 3, y + w * 0.5)]
        out += inked(plate, "#2C3E66", 2.2)
        out += path(poly([(px, y - w * 0.4), (px + w * 0.35, y - w * 0.3), (px + w * 0.3, y)]), "#4C6A9E")
        spike = [(px - 1, y - w * 0.3), (px - w * 0.75 - 6, y - w * 0.55 - 8), (px - 2, y + w * 0.2)]
        out += inked(spike, "#D8E4EE", 2.0)
        out += path(poly([(px - 2, y - w * 0.25), (px - w * 0.6 - 4, y - w * 0.5 - 6), (px - 3, y)]), "#9FB4CC")
    # glowing abyssal veins along the spine
    vein = [(x - widths[i] * 0.3, y) for i, (x, y) in enumerate(cen[:22])]
    out += stroke(vein, GLOW, 2.6, ' opacity="0.65"')
    # water sheeting off the foot
    for sg in (-1, 1):
        pts = [(96 + sg * 30, 380), (96 + sg * 52, 362), (96 + sg * 66, 372)]
        out += stroke(pts, SPRAY, 7, ' opacity="0.85"') + stroke(pts, FOAM, 3)
    for _ in range(16):
        x = 96 + rng.uniform(-60, 60)
        y = 340 + rng.uniform(-30, 30)
        out += path(poly(blob(x, y, 2 + rng.random() * 3, 7, rng, 0.2)), FOAM, ' opacity="0.8"')
    write("kraken_arm", out, f"0 0 {W} {H}")


def tide_spear():
    W, H = 320, 90
    rng = random.Random(11)
    cy = 45
    out = ""
    # the jet: long tapered body, thicker toward the head
    body = [(10, cy - 4), (180, cy - 14), (262, cy - 18), (292, cy - 10), (312, cy), (292, cy + 10), (262, cy + 18), (180, cy + 14), (10, cy + 4)]
    out += path(poly(body), DEEP, ' opacity="0.85"')
    out += path(poly([(x, cy + (y - cy) * 0.78) for x, y in body]), SEA)
    out += path(poly([(x + 4, cy + (y - cy) * 0.5) for x, y in body]), AQUA)
    # twisting strands of water spiralling along it
    for j in range(3):
        pts = []
        for k in range(60):
            x = 20 + k * 4.7
            amp = 2 + 12 * (x / 300) ** 1.2
            pts.append((x, cy + math.sin(x * 0.07 + j * 2.1) * amp))
        out += stroke(pts, SPRAY if j else FOAM, 2.6 + j * 0.4, ' opacity="0.85"')
    # the pressure core
    out += path(poly([(40, cy - 1.5), (270, cy - 5), (300, cy), (270, cy + 5), (40, cy + 1.5)]), GLOW, ' opacity="0.8"')
    out += path(poly([(120, cy - 1), (280, cy - 2.5), (296, cy), (280, cy + 2.5), (120, cy + 1)]), CORE)
    # the foaming head: water pushed aside in a bow
    for sg in (-1, 1):
        pts = [(312, cy), (296, cy + sg * 20), (272, cy + sg * 30), (250, cy + sg * 34)]
        out += stroke(pts, FOAM, 5, ' opacity="0.9"')
    for _ in range(18):
        x = 240 + rng.random() * 70
        y = cy + rng.uniform(-34, 34)
        out += path(poly(blob(x, y, 1.6 + rng.random() * 3, 7, rng, 0.2)), FOAM, f' opacity="{0.6 + 0.4 * rng.random():.2f}"')
    write("tide_spear", out, f"0 0 {W} {H}")


def pressure_burst():
    W, H = 300, 220
    cx, foot = 150, 206
    rng = random.Random(13)
    out = ""
    # sheets of water flung up and out in a crown (uneven heights, splitting into drops)
    sheets = 11
    for i in range(sheets):
        u = (i + 0.5) / sheets
        a = math.pi + u * math.pi
        h = 90 + 70 * math.sin(u * math.pi) + rng.uniform(-24, 24)
        bx = cx + math.cos(a) * 70 * 0.9
        tx = cx + math.cos(a) * (120 + rng.uniform(-10, 14))
        ty = foot - h
        w = 16 + rng.random() * 8
        sheet = [(bx - w * 0.5, foot - 8), (tx - w * 0.3, ty + 20), (tx, ty), (tx + w * 0.3, ty + 18), (bx + w * 0.5, foot - 8)]
        out += path(poly(sheet), SEA if i % 3 == 0 else AQUA, ' opacity="0.9"')
        out += path(poly([(bx - w * 0.15, foot - 10), (tx - w * 0.1, ty + 18), (tx + w * 0.15, ty + 22), (bx + w * 0.2, foot - 10)]), SPRAY)
        for k in range(3):  # drops breaking off the tip
            dx = tx + math.cos(a) * (12 + k * 10) + rng.uniform(-4, 4)
            dy = ty - 8 - k * 12 + rng.uniform(-4, 4)
            out += path(poly(drop(dx, dy, 3.4 - k * 0.6, a + math.pi)), FOAM)
    # the burst at the foot: churned foam, low and wide
    base = []
    for i in range(20):
        a = math.pi + i / 19 * math.pi
        r = 96 + 10 * math.sin(i * 2.3)
        base.append((cx + math.cos(a) * r, foot - 4 + math.sin(a) * r * 0.22))
    base += [(cx + 92, foot), (cx - 92, foot)]
    out += path(poly(base), SPRAY)
    out += path(poly([(cx + (x - cx) * 0.7, foot - 3 + (y - foot + 3) * 0.6) for x, y in base]), FOAM)
    write("pressure_burst", out, f"0 0 {W} {H}")


def wet_ground():
    S = 260
    c = S / 2
    rng = random.Random(17)
    out = ""
    # soaked ground: dark lobed patch (several overlapping lobes, never a disc)
    for k in range(6):
        a = k / 6 * math.tau + rng.random()
        r = 40 + rng.random() * 26
        lx, ly = c + math.cos(a) * 48, c + math.sin(a) * 40
        out += path(poly(blob(lx, ly, r, 16, rng, 0.25)), "#173A5A", ' opacity="0.5"')
    out += path(poly(blob(c, c, 60, 20, rng, 0.3)), "#173A5A", ' opacity="0.5"')
    # puddles catching the sky
    for k in range(5):
        a = rng.random() * math.tau
        r = rng.uniform(10, 70)
        px, py = c + math.cos(a) * r, c + math.sin(a) * r * 0.8
        pr = rng.uniform(10, 22)
        out += path(poly(blob(px, py, pr, 14, rng, 0.3, 0, 1.0, 0.7)), SEA, ' opacity="0.8"')
        out += path(poly(blob(px - pr * 0.2, py - pr * 0.15, pr * 0.5, 10, rng, 0.3, 0, 1.0, 0.55)), AQUA, ' opacity="0.7"')
        out += stroke([(px - pr * 0.5, py - pr * 0.25), (px + pr * 0.1, py - pr * 0.4)], FOAM, 1.6, ' opacity="0.8"')
    # foam flecks left by the water
    for _ in range(24):
        a = rng.random() * math.tau
        r = rng.uniform(10, 110)
        out += path(poly(blob(c + math.cos(a) * r, c + math.sin(a) * r * 0.85, 1.6 + rng.random() * 2.6, 7, rng, 0.25)), FOAM,
                    f' opacity="{0.45 + 0.4 * rng.random():.2f}"')
    write("wet_ground", out, f"0 0 {S} {S}")


def spirit_layers(pts):
    """Energy shape in flat tones: navy rim, sea blue, aqua, spray (no ink)."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)

    def sc(k, dy=0.0):
        return [(cx + (x - cx) * k, cy + (y - cy) * k + dy) for x, y in pts]
    return (path(poly(pts), RIM, ' opacity="0.9"') + path(poly(sc(0.9, -2)), DEEP) + path(poly(sc(0.76, -4)), SEA)
            + path(poly(sc(0.56, -6)), AQUA, ' opacity="0.8"'))


def leviathan_spirit():
    S = 280
    c = S / 2
    out = ""
    # crown of bone horns sweeping back (wide-based, uneven, curving)
    for sg in (-1, 1):
        for k, (bx, by, tx, ty, w) in enumerate(((52, -44, 112, -118, 16), (34, -58, 66, -128, 12), (70, -26, 128, -70, 12))):
            mid = (c + sg * (bx + tx) / 2 + sg * 8, c + (by + ty) / 2 - 10)
            pts = [(c + sg * (bx - w), c + by + 6), mid, (c + sg * tx, c + ty), (c + sg * (bx + w * 0.6), c + by - 2)]
            out += path(poly(pts), RIM) + path(poly([pts[0], mid, pts[2]]), "#C8D6E0" if k == 0 else "#9DB2C8")
    # skull: broad, armoured brow, long jaws hanging wide open (front view)
    skull = [(c - 76, c - 26), (c - 46, c - 66), (c + 46, c - 66), (c + 76, c - 26), (c + 66, c + 14), (c + 32, c + 24), (c - 32, c + 24),
             (c - 66, c + 14)]
    out += spirit_layers(skull)
    # bony plates on the brow
    for sg in (-1, 1):
        out += path(poly([(c + sg * 8, c - 58), (c + sg * 44, c - 60), (c + sg * 60, c - 34), (c + sg * 18, c - 40)]), RIM, ' opacity="0.8"')
    jaw = [(c - 62, c + 14), (c + 62, c + 14), (c + 50, c + 100), (c, c + 126), (c - 50, c + 100)]
    out += path(poly(jaw), RIM, ' opacity="0.9"') + path(poly([(c - 54, c + 12), (c + 54, c + 12), (c + 42, c + 94), (c, c + 116), (c - 42, c + 94)]), DEEP)
    # the abyss in the throat
    out += path(poly([(c - 40, c + 26), (c + 40, c + 26), (c + 28, c + 88), (c, c + 104), (c - 28, c + 88)]), "#04102A")
    rng = random.Random(21)
    out += path(poly(blob(c, c + 62, 18, 14, rng, 0.2)), SEA, ' opacity="0.8"') + path(poly(blob(c, c + 62, 8, 10, rng, 0.2)), GLOW, ' opacity="0.8"')
    # rows of needle teeth
    for x in (-46, -32, -18, 18, 32, 46):
        out += path(poly([(c + x - 5, c + 18), (c + x + 5, c + 18), (c + x, c + 46)]), CORE)
        out += path(poly([(c + x * 0.82 - 5, c + 100), (c + x * 0.82 + 5, c + 98), (c + x * 0.82, c + 74)]), CORE)
    # deep sea-blue glowing eyes under the brow
    for sg in (-1, 1):
        out += path(poly([(c + sg * 20, c - 26), (c + sg * 62, c - 40), (c + sg * 56, c - 20), (c + sg * 26, c - 14)]), "#04102A")
        out += path(poly([(c + sg * 26, c - 24), (c + sg * 56, c - 34), (c + sg * 50, c - 21)]), "#2E8CFF")
        out += path(poly([(c + sg * 34, c - 25), (c + sg * 48, c - 30), (c + sg * 45, c - 24)]), GLOW)
    # water streaming off the jaws
    for sg in (-1, 1):
        out += stroke([(c + sg * 60, c + 20), (c + sg * 78, c + 56), (c + sg * 72, c + 96)], SPRAY, 5, ' opacity="0.75"')
    write("leviathan_spirit", out, f"0 0 {S} {S}")


def kraken_spirit():
    S = 300
    c = S / 2
    out = ""
    # great arms spread out behind and around (energy ribbons, suckers as pale dots)
    for i in range(8):
        a = math.radians(-180 + i * 25.7 + 12)
        pts = []
        widths = []
        for k in range(18):
            t = k / 17
            r = 50 + t * 96
            aa = a + 0.5 * math.sin(t * 3.0 + i) * t
            pts.append((c + math.cos(aa) * r, c + 26 + math.sin(aa) * r * 0.85))
            widths.append(16 * (1 - t) + 2.5)
        out += path(poly(band(pts, widths)), RIM, ' opacity="0.9"') + path(poly(band(pts, [w * 0.7 for w in widths])), DEEP)
        out += path(poly(band(pts[:12], [w * 0.35 for w in widths[:12]])), SEA)
        for k in range(2, 14, 3):
            x, y = pts[k]
            out += f'  <circle cx="{x:.1f}" cy="{y:.1f}" r="{max(1.5, widths[k] * 0.22):.1f}" fill="{SPRAY}" opacity="0.8"/>\n'
    # the armoured mantle (front view): a heavy dome with ridged plates
    mantle = [(c - 58, c + 10), (c - 66, c - 40), (c - 40, c - 92), (c, c - 112), (c + 40, c - 92), (c + 66, c - 40), (c + 58, c + 10),
              (c + 30, c + 34), (c - 30, c + 34)]
    out += spirit_layers(mantle)
    for k in range(3):
        y = c - 78 + k * 26
        out += stroke([(c - 44 + k * 4, y + 8), (c, y - 4), (c + 44 - k * 4, y + 8)], RIM, 5, ' opacity="0.8"')
    # burning, intelligent eyes
    for sg in (-1, 1):
        out += path(poly([(c + sg * 16, c - 8), (c + sg * 54, c - 18), (c + sg * 50, c + 4), (c + sg * 22, c + 8)]), "#04102A")
        out += path(poly([(c + sg * 22, c - 6), (c + sg * 50, c - 14), (c + sg * 46, c + 2), (c + sg * 26, c + 4)]), "#FFB347")
        out += path(poly([(c + sg * 32, c - 8), (c + sg * 40, c - 10), (c + sg * 38, c + 2), (c + sg * 33, c + 2)]), "#2B0A00")
        out += path(poly([(c + sg * 10, c - 24), (c + sg * 58, c - 34), (c + sg * 56, c - 24), (c + sg * 14, c - 16)]), RIM)
    # beak glimpsed between the arms
    out += path(poly([(c - 12, c + 30), (c + 12, c + 30), (c, c + 52)]), "#3A2A40")
    write("kraken_spirit", out, f"0 0 {S} {S}")


def hippocampus_spirit():
    W, H = 340, 240
    out = ""
    # the fish tail curling behind (left), then the body, the head and the raised forelegs (facing +X)
    tail = []
    widths = []
    for k in range(22):
        t = k / 21
        x = 150 - t * 120
        y = 140 + math.sin(t * 3.4) * 34 - t * 20
        tail.append((x, y))
        widths.append(32 * (1 - t) ** 0.8 + 4)
    out += path(poly(band(tail, widths)), RIM, ' opacity="0.9"') + path(poly(band(tail, [w * 0.72 for w in widths])), DEEP)
    out += path(poly(band(tail, [w * 0.36 for w in widths])), SEA)
    tx, ty = tail[-1]
    fin = [(tx + 6, ty - 4), (tx - 36, ty - 40), (tx - 22, ty - 2), (tx - 40, ty + 30), (tx + 6, ty + 6)]
    out += path(poly(fin), DEEP) + path(poly([(tx, ty - 2), (tx - 28, ty - 30), (tx - 16, ty)]), AQUA, ' opacity="0.8"')
    # body (chest of a warhorse)
    body = [(130, 112), (176, 88), (226, 92), (246, 120), (234, 162), (190, 176), (146, 168), (124, 146)]
    out += spirit_layers(body)
    # raised forelegs with hooves
    for k, (bx, by, kx, ky, hx, hy) in enumerate(((214, 160, 248, 176, 276, 160), (196, 168, 220, 196, 252, 196))):
        leg = [(bx, by), (kx, ky), (hx, hy)]
        out += stroke(leg, RIM, 15) + stroke(leg, SEA if k else AQUA, 9)
        out += path(poly([(hx - 6, hy - 8), (hx + 10, hy - 6), (hx + 8, hy + 8), (hx - 6, hy + 6)]), "#D8F4FF")
    # neck and head (long muzzle forward, ears like fins)
    neck = [(210, 96), (238, 58), (270, 40), (300, 50), (318, 70), (312, 84), (284, 82), (262, 96), (244, 124)]
    out += spirit_layers(neck)
    for k, (ex, ey) in enumerate(((262, 40), (250, 46))):
        out += path(poly([(ex, ey), (ex - 6 - k * 4, ey - 34), (ex + 12, ey - 6)]), RIM if k else DEEP)
    out += path(poly([(282, 52), (296, 50), (292, 58)]), "#04102A")
    out += path(poly([(285, 53), (294, 52), (291, 56)]), GLOW)
    # mane of living water streaming back along the neck
    for j in range(6):
        sx, sy = 236 + j * 7, 62 - j * 3
        pts = [(sx, sy)]
        for k in range(6):
            pts.append((pts[-1][0] - 14, pts[-1][1] - 4 + 7 * math.sin(k + j)))
        out += stroke(pts, TURQ, 7 - j * 0.5, ' opacity="0.85"') + stroke(pts[:4], FOAM, 2.4)
    # spray off the charge
    rng = random.Random(23)
    for _ in range(24):
        x = rng.uniform(120, 330)
        y = rng.uniform(150, 226)
        out += path(poly(blob(x, y, 1.6 + rng.random() * 3.2, 7, rng, 0.2)), FOAM, f' opacity="{0.5 + 0.5 * rng.random():.2f}"')
    write("hippocampus_spirit", out, f"0 0 {W} {H}")


def sea_crystal():
    S = 80
    c = S / 2
    out = ""
    shard = [(c - 6, c + 26), (c - 16, c - 4), (c - 4, c - 30), (c + 10, c - 16), (c + 14, c + 20)]
    out += inked(shard, "#3CC9C0", 3.0)
    out += path(poly([(c - 4, c - 28), (c + 8, c - 15), (c + 2, c + 18), (c - 6, c + 24)]), "#9CF3EA")
    out += path(poly([(c - 2, c - 22), (c + 4, c - 14), (c - 1, c + 4)]), "#E8FFFC")
    # a twig of coral off the side
    out += inked([(c + 10, c + 6), (c + 26, c - 8), (c + 30, c - 4), (c + 16, c + 12)], "#F27A6B", 2.4)
    write("sea_crystal", out, f"0 0 {S} {S}")


def kraken_maelstrom():
    """Kraken's Wrath (owner 2026-12-11: the whirlpool was too small): a giant maelstrom pit that fills the zone.
    Churning water at the rim (lobed, broken by foam crests, never a clean ring), the water darkening step by step
    toward a deep hole, seven spiral arms winding in, foam riding the arms, spray streaks, and the abyss at the eye."""
    S = 512
    c = S / 2
    rng = random.Random(21)
    out = ""
    # the sea surface churned round the pit (lobed), then the funnel walls darkening as they sink
    tones = [(246, SEA, 0.55, 0.07), (226, "#1E6FB0", 0.7, 0.08), (196, DEEP, 0.8, 0.09), (160, "#123F76", 0.85, 0.1),
             (122, ABYSS, 0.9, 0.11), (84, "#0A2348", 0.95, 0.12), (50, RIM, 1.0, 0.14)]
    for r, col, op, wob in tones:
        out += path(poly(blob(c, c, r, 56, rng, wob)), col, f' opacity="{op}"')
    arms = 7
    # dark troughs between the arms (the water drops away into the pit)
    for j in range(arms):
        pts_w, widths = [], []
        for k in range(48):
            t = k / 47
            a = j * math.tau / arms + 0.45 + t * 5.0
            r = 232 * (1 - t) ** 0.85 + 10
            pts_w.append((c + math.cos(a) * r, c + math.sin(a) * r))
            widths.append(4 + 22 * math.sin(t * math.pi) * (1 - 0.55 * t))
        out += path(poly(band(pts_w, widths)), "#071A3A", ' opacity="0.7"')
    # the spiral arms of moving water, lit on their crest
    for j in range(arms):
        pts_w, widths = [], []
        for k in range(48):
            t = k / 47
            a = j * math.tau / arms + t * 5.0
            r = 236 * (1 - t) ** 0.85 + 12
            pts_w.append((c + math.cos(a) * r, c + math.sin(a) * r))
            widths.append(3 + 16 * math.sin(t * math.pi) * (1 - 0.45 * t))
        out += path(poly(band(pts_w, widths)), AQUA, ' opacity="0.75"')
        crest = [(x, y) for x, y in pts_w[3:34]]
        out += stroke(crest, FOAM, 4.0, ' opacity="0.85"')
        out += stroke(pts_w[8:28], CORE, 1.6, ' opacity="0.7"')
    # foam crests breaking on the rim (separate scallops, not a ring)
    for i in range(22):
        a = i / 22 * math.tau + rng.random() * 0.15
        r = 220 + rng.random() * 22
        sweep = []
        for k in range(10):
            u = k / 9
            sweep.append((c + math.cos(a + u * 0.32) * (r - 10 * u), c + math.sin(a + u * 0.32) * (r - 10 * u)))
        out += stroke(sweep, FOAM, 3 + rng.random() * 4, f' opacity="{0.55 + 0.4 * rng.random():.2f}"')
    # spray streaks racing round
    for i in range(40):
        a = rng.random() * math.tau
        r = 60 + rng.random() * 170
        streak = [(c + math.cos(a + u * 0.25) * r, c + math.sin(a + u * 0.25) * r) for u in (0, 0.33, 0.66, 1.0)]
        out += stroke(streak, SPRAY, 1.2 + rng.random() * 2, f' opacity="{0.35 + 0.45 * rng.random():.2f}"')
    # foam flecks
    for _ in range(70):
        a = rng.random() * math.tau
        r = 40 + rng.random() * 200
        out += path(poly(blob(c + math.cos(a) * r, c + math.sin(a) * r, 2 + rng.random() * 4, 7, rng, 0.2)), FOAM,
                    f' opacity="{0.45 + 0.5 * rng.random():.2f}"')
    # the eye: a black hole with a faint abyssal glow far down
    out += path(poly(blob(c, c, 34, 22, rng, 0.15)), "#04102A")
    out += path(poly(blob(c, c, 20, 18, rng, 0.2)), "#020818")
    out += path(poly(blob(c + 3, c - 2, 9, 12, rng, 0.2)), GLOW, ' opacity="0.35"')
    write("kraken_maelstrom", out, f"0 0 {S} {S}")


def main():
    tidal_wave()
    water_spout()
    whirlpool()
    kraken_maelstrom()
    kraken_arm()
    tide_spear()
    pressure_burst()
    wet_ground()
    leviathan_spirit()
    kraken_spirit()
    hippocampus_spirit()
    sea_crystal()
    print("tidal vfx written to", ROOT)


if __name__ == "__main__":
    main()
