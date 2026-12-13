"""Mythical Pets, THUNDER batch (2026-12-10): VFX sprites, assets/svg/vfx/thunder/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c): lightning, storm
cloud, wind and the storm spirits = energy, flat tones (white-hot core, electric blue, storm navy, a dark storm
rim), NO ink; storm crystal = SOLID, cel shaded with the ink #2B1D1A. Owner rules kept: no generic rings, no flat
discs; lightning is always branching and jagged, never a straight zig-zag.

  storm_cloud        Top-down: a heavy thundercloud, lobed and uneven, dark underside, light caught on the tops.
  lightning_scorch   Top-down: the branching burn a bolt leaves on the ground (Lichtenberg figure), no disc.
  thunder_burst      The flash of a bolt striking (front): a jagged white-hot star of light with forks.
  thunder_claw       Three claw rakes made of lightning, pointing up-right (Raiju claws, Thunder Talons).
  thunder_quill      A storm feather (pointing +X): navy vane, white shaft, lightning crawling over it.
  storm_cyclone      A storm cyclone (foot at the bottom): spiralling grey-blue bands, dust skirt, bolts inside.
  thunderbird_spirit The Thunderbird (front view, wings spread): white head, golden beak, navy wings veined with
                     lightning, golden-brown underwings, blazing eyes.
  raiju_spirit       The Raiju's face roaring (front view): storm-blue spiked fur, golden lightning marks on the
                     brow, burning golden eyes, arcs of gold and blue lightning off the ruff.
  pegasus_spirit     The Storm Pegasus rearing (side view, facing +X): silver-grey war steed, storm-grey wings
                     raised high, thundercloud mane and tail, glowing crystal horn, lightning down the legs.
  storm_crystal      A shard of storm crystal (solid, inked): debris of the Pegasus' hooves, the Thunderbird dive.

Run:  python tools/gen_thunder_vfx_svg.py </dev/null
"""
import colorsys
import math
import os
import random
import re

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "thunder")
INK = "#2B1D1A"
RIM = "#0E1430"
NAVY = "#1E2C66"
STORM = "#3550A8"
BLUE = "#4F8CF0"
ELEC = "#8CCBFF"
PALE = "#CDEBFF"
CORE = "#F4FBFF"
GOLD = "#FFCF3A"
GOLD_HI = "#FFF1A8"
CLOUD = ("#1C2136", "#2E3550", "#4A5474", "#7A86A8", "#B4BED6")


def golden(hex_color):
    """Owner (2026-12-11): every Thunder skill effect is gold. Blues (lightning, storm navy, spirits) turn into the
    same lightness of gold and bronze; blue-tinted greys and whites become warm; ink, reds and golds stay."""
    r, g, b = (int(hex_color[i:i + 2], 16) / 255 for i in (1, 3, 5))
    h, l, s = colorsys.rgb_to_hls(r, g, b)
    if not (0.42 < h < 0.78):
        return hex_color
    h = 0.115 if l > 0.3 else 0.09  # bright gold; the darks lean to bronze
    s = max(s, 0.85) if s > 0.36 else s * 0.3 + 0.04  # greys (clouds, wind, the steed) stay near-neutral greys
    r, g, b = colorsys.hls_to_rgb(h, l, s)
    return "#%02X%02X%02X" % (round(r * 255), round(g * 255), round(b * 255))


def write(name, body, view):
    body = re.sub(r"#[0-9A-Fa-f]{6}", lambda m: golden(m.group(0)), body)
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


def jag(a, b, rng, rough=0.22, depth=4):
    """Midpoint-displaced jagged line from a to b (natural lightning)."""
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


def bolt(a, b, rng, w, forks=2, glow=ELEC, core=CORE, rough=0.22, depth=4, glow_op=0.55):
    """A branching bolt: glow stroke + white core, forks that thin out."""
    main = jag(a, b, rng, rough, depth)
    out = stroke(main, glow, w * 2.4, f' opacity="{glow_op}"') + stroke(main, core, w)
    for _ in range(forks):
        i = rng.randrange(len(main) // 5, max(len(main) // 5 + 1, len(main) * 4 // 5))
        p = main[i]
        dx, dy = b[0] - a[0], b[1] - a[1]
        ang = math.atan2(dy, dx) + rng.choice((-1, 1)) * rng.uniform(0.4, 0.95)
        ln = math.hypot(dx, dy) * rng.uniform(0.18, 0.4)
        q = (p[0] + math.cos(ang) * ln, p[1] + math.sin(ang) * ln)
        sub = jag(p, q, rng, rough, max(2, depth - 1))
        out += stroke(sub, glow, w * 1.3, f' opacity="{glow_op * 0.8:.2f}"') + stroke(sub, core, w * 0.5)
    return out


# ---------------------------------------------------------------------------------------------
def storm_cloud():
    S = 260
    c = S / 2
    rng = random.Random(51)
    out = ""
    lobes = [(c + math.cos(a) * r, c + math.sin(a) * r * 0.8, s) for a, r, s in
             ((0.2, 70, 46), (1.3, 62, 50), (2.3, 74, 44), (3.3, 66, 52), (4.3, 72, 46), (5.3, 60, 48), (0, 0, 62), (2.8, 30, 44), (5.9, 34, 40))]
    for (x, y, r) in lobes:
        out += path(poly(blob(x, y + 6, r * 1.05, 16, rng, 0.14)), CLOUD[0], ' opacity="0.85"')
    for (x, y, r) in lobes:
        out += path(poly(blob(x, y, r * 0.92, 16, rng, 0.14)), CLOUD[1])
    for (x, y, r) in lobes:
        out += path(poly(blob(x - r * 0.12, y - r * 0.16, r * 0.64, 14, rng, 0.16)), CLOUD[2])
    for (x, y, r) in lobes[:7]:
        out += path(poly(blob(x - r * 0.26, y - r * 0.3, r * 0.3, 12, rng, 0.2)), CLOUD[3], ' opacity="0.9"')
    # a faint electric glow caught inside the cloud
    out += path(poly(blob(c + 10, c + 8, 40, 14, rng, 0.2)), BLUE, ' opacity="0.22"')
    write("storm_cloud", out, f"0 0 {S} {S}")


def lightning_scorch():
    S = 260
    c = S / 2
    rng = random.Random(52)
    out = ""
    # dark soot core (lobed), then branching burnt veins with a faint blue edge
    out += path(poly(blob(c, c, 26, 14, rng, 0.3)), "#0E101C", ' opacity="0.85"')
    veins = []
    for k in range(7):
        a = k / 7 * math.tau + rng.uniform(-0.3, 0.3)
        end = (c + math.cos(a) * rng.uniform(90, 122), c + math.sin(a) * rng.uniform(90, 122))
        veins.append(jag((c, c), end, rng, 0.28, 4))
    for v in veins:
        out += stroke(v, "#151A34", 9, ' opacity="0.85"') + stroke(v, "#3D63C8", 2.2, ' opacity="0.6"')
        for _ in range(2):
            i = rng.randrange(3, len(v) - 3)
            p = v[i]
            a = math.atan2(p[1] - c, p[0] - c) + rng.choice((-1, 1)) * rng.uniform(0.5, 1.0)
            q = (p[0] + math.cos(a) * rng.uniform(24, 46), p[1] + math.sin(a) * rng.uniform(24, 46))
            sub = jag(p, q, rng, 0.3, 3)
            out += stroke(sub, "#151A34", 5, ' opacity="0.8"') + stroke(sub, "#3D63C8", 1.4, ' opacity="0.5"')
    out += path(poly(blob(c, c, 12, 10, rng, 0.3)), "#2A3A78", ' opacity="0.7"')
    write("lightning_scorch", out, f"0 0 {S} {S}")


def thunder_burst():
    S = 260
    c = S / 2
    rng = random.Random(53)
    out = ""
    # jagged star of light: dark blue rim, blue, pale, white core
    def star(r_out, r_in, n, rot, jitter):
        pts = []
        for i in range(n * 2):
            a = rot + i / (n * 2) * math.tau
            r = (r_out if i % 2 == 0 else r_in) * (1 + rng.uniform(-jitter, jitter))
            pts.append((c + math.cos(a) * r, c + math.sin(a) * r))
        return pts
    out += path(poly(star(118, 44, 9, 0.1, 0.25)), STORM, ' opacity="0.55"')
    out += path(poly(star(96, 40, 9, 0.3, 0.25)), BLUE, ' opacity="0.8"')
    out += path(poly(star(70, 30, 7, 0.0, 0.2)), ELEC)
    out += path(poly(star(46, 22, 7, 0.25, 0.2)), PALE)
    out += path(poly(blob(c, c, 20, 12, rng, 0.18)), CORE)
    for k in range(5):
        a = k / 5 * math.tau + rng.uniform(-0.3, 0.3)
        out += bolt((c + math.cos(a) * 30, c + math.sin(a) * 30), (c + math.cos(a) * 124, c + math.sin(a) * 124), rng, 3.0, 1)
    write("thunder_burst", out, f"0 0 {S} {S}")


def thunder_claw():
    S = 260
    rng = random.Random(54)
    out = ""
    for k in range(3):
        off = (k - 1) * 46
        a = (40 + off - 30, 220 + off * 0.2)
        b = (210 + off * 0.3, 40 + off - 10)
        centre = jag(a, b, rng, 0.06, 4)
        n = len(centre)
        widths = [3 + 15 * math.sin(math.pi * i / (n - 1)) for i in range(n)]
        out += path(poly(band(centre, [w * 1.7 for w in widths])), NAVY, ' opacity="0.6"')
        out += path(poly(band(centre, widths)), BLUE)
        out += path(poly(band(centre, [w * 0.5 for w in widths])), CORE)
        out += bolt(centre[n // 3], (centre[n // 3][0] + rng.uniform(20, 40), centre[n // 3][1] + rng.uniform(10, 30)), rng, 1.8, 0)
    write("thunder_claw", out, f"0 0 {S} {S}")


def thunder_quill():
    W, H = 220, 90
    rng = random.Random(55)
    out = ""
    cy = H / 2
    # vane: navy outer, storm blue inner, white tip; the shaft white
    vane = [(10, cy), (40, cy - 20), (110, cy - 30), (176, cy - 22), (212, cy), (176, cy + 22), (110, cy + 30), (40, cy + 20)]
    out += path(poly(vane), RIM, ' opacity="0.9"')
    out += path(poly([(18, cy), (44, cy - 16), (110, cy - 25), (172, cy - 18), (204, cy), (172, cy + 18), (110, cy + 25), (44, cy + 16)]), NAVY)
    out += path(poly([(60, cy), (110, cy - 16), (170, cy - 11), (196, cy), (170, cy + 11), (110, cy + 16)]), STORM)
    out += path(poly([(150, cy), (180, cy - 8), (204, cy), (180, cy + 8)]), PALE)
    # barbs
    for k in range(9):
        x = 50 + k * 16
        out += stroke([(x, cy), (x - 12, cy - 18 + abs(k - 4))], ELEC, 1.4, ' opacity="0.5"')
        out += stroke([(x, cy), (x - 12, cy + 18 - abs(k - 4))], ELEC, 1.4, ' opacity="0.5"')
    out += stroke([(4, cy), (206, cy)], CORE, 3.2)
    # lightning crawling over the feather
    out += bolt((30, cy - 6), (200, cy + 4), rng, 2.2, 2, rough=0.12)
    write("thunder_quill", out, f"0 0 {W} {H}")


def storm_cyclone():
    W, H = 220, 340
    rng = random.Random(56)
    out = ""
    cx = W / 2
    # funnel: wide at the top, narrow at the foot (y = H - 14), leaning and twisting
    def half(y):
        t = (H - 14 - y) / (H - 30)
        return 12 + 92 * t ** 1.25
    def lean(y):
        t = (H - 14 - y) / (H - 30)
        return 14 * math.sin(t * 2.4)
    pts_l, pts_r = [], []
    for k in range(24):
        y = 16 + k * (H - 30) / 23
        pts_l.append((cx + lean(y) - half(y), y))
        pts_r.append((cx + lean(y) + half(y), y))
    out += path(poly(pts_l + pts_r[::-1]), CLOUD[1], ' opacity="0.92"')
    inner_l = [(x + (cx + lean(y) - x) * 0.3, y) for x, y in pts_l]
    inner_r = [(x - (x - cx - lean(y)) * 0.3, y) for x, y in pts_r]
    out += path(poly(inner_l + inner_r[::-1]), CLOUD[2], ' opacity="0.9"')
    # spiralling bands wrapping round the funnel
    for k in range(11):
        y0 = 26 + k * 27
        h0 = half(y0)
        band_pts = []
        for j in range(12):
            t = j / 11
            y = y0 + t * 22
            band_pts.append((cx + lean(y) - half(y) + 2 * half(y) * t, y - 8 * math.sin(t * math.pi)))
        col = CLOUD[3] if k % 2 == 0 else CLOUD[4]
        out += stroke(band_pts, col, max(2.0, h0 * 0.09), ' opacity="0.8"')
    # a bolt flickering inside
    out += bolt((cx - 30, 40), (cx + 10, 220), rng, 2.4, 2, rough=0.25)
    # dust skirt at the foot
    for _ in range(10):
        x = cx + rng.uniform(-60, 60)
        y = H - 20 + rng.uniform(-10, 8)
        out += path(poly(blob(x, y, rng.uniform(8, 18), 10, rng, 0.25)), "#8C8A9A", ' opacity="0.7"')
    write("storm_cyclone", out, f"0 0 {W} {H}")


def spirit_layers(pts, tones=(RIM, NAVY, STORM, BLUE)):
    """Energy shape in flat tones (no ink)."""
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)

    def sc(k, dy=0.0):
        return [(cx + (x - cx) * k, cy + (y - cy) * k + dy) for x, y in pts]
    return (path(poly(pts), tones[0], ' opacity="0.9"') + path(poly(sc(0.9, -2)), tones[1]) + path(poly(sc(0.74, -4)), tones[2])
            + path(poly(sc(0.5, -6)), tones[3], ' opacity="0.75"'))


def thunderbird_spirit():
    W, H = 400, 260
    c = W / 2
    rng = random.Random(57)
    out = ""
    # wings: a vast spread of blade feathers, golden-brown underside, navy and storm blue on top
    for sg in (-1, 1):
        a0, a1 = (math.radians(-28), math.radians(46)) if sg > 0 else (math.radians(-152), math.radians(-226))
        out += feather_wing((c + sg * 28, 112), a0, a1, 12, 172, ("#5E3E18", "#B07A2E", "#E0A848", "#F0C870"), rng, -sg)
        a0, a1 = (math.radians(-34), math.radians(30)) if sg > 0 else (math.radians(-146), math.radians(-210))
        out += feather_wing((c + sg * 26, 108), a0, a1, 11, 150, (RIM, NAVY, STORM, BLUE), rng, -sg)
        out += bolt((c + sg * 36, 108), (c + sg * 190, 64), rng, 2.6, 3, rough=0.14)
        out += bolt((c + sg * 40, 120), (c + sg * 150, 160), rng, 1.8, 1, rough=0.16)
    # body and tail
    body = [(c - 30, 100), (c + 30, 100), (c + 36, 150), (c + 22, 196), (c - 22, 196), (c - 36, 150)]
    out += spirit_layers(body)
    tail = [(c - 22, 190), (c + 22, 190), (c + 34, 236), (c + 10, 228), (c, 248), (c - 10, 228), (c - 34, 236)]
    out += path(poly(tail), RIM) + path(poly([(c - 16, 192), (c + 16, 192), (c + 22, 228), (c, 238), (c - 22, 228)]), "#E8EEF6")
    # talons hanging below
    for sg in (-1, 1):
        out += stroke([(c + sg * 14, 190), (c + sg * 20, 214)], "#E0A830", 7)
        for k in range(3):
            out += stroke([(c + sg * 20, 214), (c + sg * (14 + k * 7), 228)], "#2A2A30", 3)
    # white head, spiky crest of blade feathers, golden hooked beak, blazing eyes
    for k in range(5):
        a = math.radians(-150 + k * 30)
        out += path(poly([(c + math.cos(a) * 16, 70 + math.sin(a) * 14), (c + math.cos(a) * 44, 64 + math.sin(a) * 40),
                          (c + math.cos(a + 0.2) * 18, 70 + math.sin(a + 0.2) * 16)]), "#DDE6F2")
    head = blob(c, 78, 30, 16, rng, 0.08, sy=0.9)
    out += path(poly(head), "#B9C6D8") + path(poly(blob(c, 74, 26, 14, rng, 0.06, sy=0.9)), "#F4F8FC")
    out += path(poly([(c - 10, 88), (c + 10, 88), (c + 6, 106), (c, 116), (c - 6, 106)]), "#E9A824")
    out += path(poly([(c - 6, 90), (c + 6, 90), (c, 104)]), "#FFD25A")
    for sg in (-1, 1):
        out += path(poly([(c + sg * 6, 74), (c + sg * 24, 68), (c + sg * 22, 78), (c + sg * 8, 80)]), "#1A1430")
        out += path(poly([(c + sg * 9, 75), (c + sg * 21, 71), (c + sg * 19, 77)]), "#7FE8FF")
        out += path(poly([(c + sg * 13, 75), (c + sg * 17, 73), (c + sg * 16, 76)]), CORE)
    write("thunderbird_spirit", out, f"0 0 {W} {H}")


def raiju_spirit():
    S = 300
    c = S / 2
    rng = random.Random(58)
    out = ""
    # spiked ruff of storm-blue fur standing on end
    spikes = []
    for k in range(22):
        a = k / 22 * math.tau
        r = 132 if k % 2 == 0 else 92
        r *= 1 + rng.uniform(-0.08, 0.08)
        spikes.append((c + math.cos(a) * r, c + 12 + math.sin(a) * r * 0.9))
    out += path(poly(spikes), RIM, ' opacity="0.95"')
    out += path(poly([(c + (x - c) * 0.88, c + 12 + (y - c - 12) * 0.88) for x, y in spikes]), NAVY)
    out += path(poly([(c + (x - c) * 0.72, c + 6 + (y - c - 12) * 0.72) for x, y in spikes]), STORM)
    # ears: tall, pointed, tufted
    for sg in (-1, 1):
        ear = [(c + sg * 30, c - 52), (c + sg * 78, c - 128), (c + sg * 82, c - 40)]
        out += path(poly(ear), NAVY) + path(poly([(c + sg * 44, c - 56), (c + sg * 74, c - 108), (c + sg * 72, c - 50)]), "#2A3E8A")
    # face
    face = blob(c, c + 6, 70, 18, rng, 0.06, sy=0.95)
    out += path(poly(face), "#3D66C8") + path(poly(blob(c, c + 2, 56, 16, rng, 0.06)), "#5A8CE8")
    # golden lightning marks on the brow and cheeks
    out += path(poly([(c - 6, c - 64), (c + 10, c - 64), (c + 2, c - 40), (c + 14, c - 40), (c - 8, c - 6), (c - 2, c - 34), (c - 14, c - 34)]), GOLD)
    for sg in (-1, 1):
        out += path(poly([(c + sg * 40, c + 8), (c + sg * 66, c - 4), (c + sg * 56, c + 10), (c + sg * 70, c + 12), (c + sg * 46, c + 24)]), GOLD)
    # burning golden eyes
    for sg in (-1, 1):
        out += path(poly([(c + sg * 14, c - 14), (c + sg * 50, c - 26), (c + sg * 46, c - 6), (c + sg * 18, c - 2)]), "#0E1430")
        out += path(poly([(c + sg * 19, c - 13), (c + sg * 46, c - 22), (c + sg * 42, c - 8), (c + sg * 22, c - 5)]), "#FFB21E")
        out += path(poly([(c + sg * 26, c - 12), (c + sg * 38, c - 16), (c + sg * 36, c - 9), (c + sg * 28, c - 8)]), GOLD_HI)
    # roaring muzzle: pale mask, open jaws, fangs
    out += path(poly(blob(c, c + 40, 34, 14, rng, 0.06, sx=1.1)), "#DCE8FA")
    out += path(poly([(c - 30, c + 44), (c + 30, c + 44), (c + 22, c + 84), (c, c + 94), (c - 22, c + 84)]), "#12102A")
    out += path(poly([(c - 16, c + 60), (c + 16, c + 60), (c, c + 80)]), "#C8405A", ' opacity="0.8"')
    for sg in (-1, 1):
        out += path(poly([(c + sg * 20, c + 44), (c + sg * 28, c + 44), (c + sg * 22, c + 68)]), CORE)
        out += path(poly([(c + sg * 14, c + 86), (c + sg * 20, c + 84), (c + sg * 18, c + 70)]), CORE)
    out += path(poly([(c - 8, c + 22), (c + 8, c + 22), (c, c + 32)]), "#14122A")
    # arcs of gold and blue lightning off the ruff
    for k in range(6):
        a = k / 6 * math.tau + 0.3
        p0 = (c + math.cos(a) * 96, c + 12 + math.sin(a) * 86)
        p1 = (c + math.cos(a + 0.25) * 146, c + 12 + math.sin(a + 0.25) * 132)
        if k % 2 == 0:
            out += bolt(p0, p1, rng, 2.4, 1, glow=GOLD, core=GOLD_HI)
        else:
            out += bolt(p0, p1, rng, 2.4, 1)
    write("raiju_spirit", out, f"0 0 {S} {S}")


def ellipse_pts(cx, cy, rx, ry, rot=0.0, n=22):
    ca, sa = math.cos(rot), math.sin(rot)
    return [(cx + math.cos(a) * rx * ca - math.sin(a) * ry * sa, cy + math.cos(a) * rx * sa + math.sin(a) * ry * ca)
            for a in (i / n * math.tau for i in range(n))]


def feather_wing(root, a0, a1, n, length, tones, rng, spread=1.0):
    """A wing as a fan of long feathers from `root` between angles a0..a1 (radians): primaries then coverts."""
    out = ""
    for layer, (lk, wk, tone) in enumerate(((1.0, 1.0, tones[0]), (0.98, 0.78, tones[1]), (0.62, 0.95, tones[2]), (0.36, 1.1, tones[3]))):
        for i in range(n):
            t = i / (n - 1)
            a = a0 + (a1 - a0) * t
            ln = length * lk * (0.62 + 0.38 * math.sin(math.pi * (0.25 + 0.6 * t))) * rng.uniform(0.94, 1.04)
            base = (root[0] + math.cos(a + 1.2) * 8 * t, root[1] + math.sin(a + 1.2) * 8 * t)
            pts, widths = [], []
            for k in range(8):
                u = k / 7
                bend = 0.12 * u * u * spread
                pts.append((base[0] + math.cos(a + bend) * ln * u, base[1] + math.sin(a + bend) * ln * u))
                # a pointed, curved blade (not a blunt strip): widest a third of the way out, tapering to a point
                widths.append(((5 + 10 * math.sin(math.pi * min(1.0, 0.2 + u * 0.9))) * (1 - u ** 2.2) + 0.6) * wk * (0.9 if layer else 1.15))
            out += path(poly(band(pts, widths)), tone)
    return out


def arm_wing(shoulder, wrist, tip, ang0, ang1, len0, len1, n, tones, rng):
    """A raised wing: an arm (shoulder -> wrist -> tip) with feathers hanging off it, longer toward the tip."""
    arm = []
    for k in range(n):
        t = k / (n - 1)
        if t < 0.5:
            u = t / 0.5
            arm.append((shoulder[0] + (wrist[0] - shoulder[0]) * u, shoulder[1] + (wrist[1] - shoulder[1]) * u))
        else:
            u = (t - 0.5) / 0.5
            arm.append((wrist[0] + (tip[0] - wrist[0]) * u, wrist[1] + (tip[1] - wrist[1]) * u))
    out = ""
    for layer, (lk, wk, tone) in enumerate(((1.0, 1.15, tones[0]), (0.97, 0.9, tones[1]), (0.55, 1.0, tones[2]), (0.3, 1.1, tones[3]))):
        for k in reversed(range(n)):
            t = k / (n - 1)
            a = ang0 + (ang1 - ang0) * t
            ln = (len0 + (len1 - len0) * t ** 1.3) * lk * rng.uniform(0.95, 1.05)
            b = arm[k]
            pts = [(b[0] + math.cos(a + 0.08 * u * u) * ln * u, b[1] + math.sin(a + 0.08 * u * u) * ln * u) for u in (i / 7 for i in range(8))]
            widths = [((6 + 9 * math.sin(math.pi * min(1.0, 0.2 + u * 0.9))) * (1 - u ** 2.2) + 0.6) * wk for u in (i / 7 for i in range(8))]
            out += path(poly(band(pts, widths)), tone)
    # the leading edge of the arm
    out += path(poly(band(arm, [12 - 8 * k / (n - 1) for k in range(n)])), tones[2]) + stroke(arm[:n // 2 + 2], tones[3], 3, ' opacity="0.8"')
    return out


def pegasus_spirit():
    W, H = 380, 320
    rng = random.Random(59)
    out = ""
    silver = ("#323A50", "#6E7A94", "#A3AEC4", "#D4DCEA")
    dark = ("#1C2136", "#2E3550", "#4A5474", "#7A86A8")
    # far wing (darker) then near wing: raised high over the back, feathers fanning up and back
    out += arm_wing((214, 146), (196, 64), (120, 16), math.radians(128), math.radians(178), 40, 118, 13, dark, rng)
    out += arm_wing((190, 152), (160, 70), (56, 26), math.radians(132), math.radians(186), 44, 132, 14, silver, rng)
    out += bolt((186, 140), (58, 34), rng, 2.4, 3, rough=0.14)
    # tail of thundercloud streaming back
    for k in range(5):
        pts = [(118, 182)]
        for j in range(6):
            pts.append((pts[-1][0] - 15, pts[-1][1] + 5 + 9 * math.sin(j * 0.9 + k * 0.8)))
        out += stroke(pts, dark[1 + k % 3], 15 - k * 2, ' opacity="0.95"')
    # legs: hind legs planted, forelegs raised in a rear; lightning down them; storm-crystal hooves
    legs = (((140, 196), (124, 236), (134, 290), 15), ((164, 206), (172, 246), (160, 292), 14),
            ((248, 196), (286, 222), (300, 196), 13), ((262, 186), (302, 192), (322, 164), 13))
    for k, (a, b, c2, w) in enumerate(legs):
        pts = [a, ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2), b, ((b[0] + c2[0]) / 2, (b[1] + c2[1]) / 2), c2]
        widths = [w, w * 0.9, w * 0.62, w * 0.5, w * 0.5]
        out += path(poly(band(pts, [x + 3 for x in widths])), silver[0]) + path(poly(band(pts, widths)), silver[1] if k % 2 else silver[2])
        hx, hy = c2
        ang = math.atan2(c2[1] - b[1], c2[0] - b[0])
        hoof = [(hx + math.cos(ang + d) * r, hy + math.sin(ang + d) * r) for d, r in ((-1.9, 11), (-0.6, 13), (0.6, 13), (1.9, 11), (math.pi, 8))]
        out += inked(hoof, "#5AA8F0", 2.2)
        out += bolt(a, c2, rng, 1.5, 0, rough=0.18, depth=3, glow_op=0.45)
    # body: hindquarter, barrel and deep chest as overlapping masses (rims first, then fills, then light)
    masses = [(144, 178, 42, 36, 0.2), (196, 182, 58, 32, 0.0), (250, 168, 42, 38, -0.3)]
    for (x, y, rx, ry, r) in masses:
        out += path(poly(ellipse_pts(x, y, rx + 4, ry + 4, r)), silver[0])
    for (x, y, rx, ry, r) in masses:
        out += path(poly(ellipse_pts(x, y, rx, ry, r)), silver[1])
    for (x, y, rx, ry, r) in masses:
        out += path(poly(ellipse_pts(x - 4, y - ry * 0.3, rx * 0.8, ry * 0.5, r)), silver[2])
    out += path(poly(ellipse_pts(186, 166, 40, 10, 0.0)), silver[3], ' opacity="0.8"')
    # storm-crystal armour on the shoulder and chest
    out += inked([(240, 140), (270, 136), (286, 158), (262, 176), (240, 164)], "#5E9EF0", 2.4)
    out += path(poly([(246, 144), (266, 142), (274, 156), (256, 164)]), "#BEE4FF")
    out += inked([(150, 150), (170, 146), (176, 160), (158, 166)], "#5E9EF0", 2.0)
    # neck: thick arched neck of a war horse, head lowered forward and fierce
    neck = [(250, 160), (262, 128), (280, 100), (302, 84), (326, 82)]
    out += path(poly(band(neck, [30, 27, 22, 18, 16])), silver[0])
    out += path(poly(band(neck, [26, 23, 18, 15, 13])), silver[1])
    out += path(poly(band(neck[1:], [12, 10, 8, 6])), silver[2])
    head = [(312, 70), (338, 66), (362, 82), (368, 98), (356, 106), (336, 102), (318, 98), (306, 86)]
    out += path(poly([(x, y + 1) for x, y in head]), silver[0]) + path(poly([(x * 0.98 + 6.5, y * 0.96 + 3.5) for x, y in head]), silver[2])
    out += path(poly([(350, 94), (366, 96), (360, 104), (348, 102)]), silver[1])
    out += path(poly([(356, 96), (362, 96), (360, 99)]), "#1A1E30")
    # ears laid back, fierce glowing eye under a heavy brow, crystal crest on the brow
    out += path(poly([(318, 70), (306, 44), (326, 66)]), silver[1]) + path(poly([(326, 68), (318, 46), (334, 66)]), silver[0])
    out += path(poly([(326, 76), (346, 72), (342, 82), (328, 82)]), "#0E1430")
    out += path(poly([(330, 77), (343, 74), (340, 80)]), "#9EEBFF") + path(poly([(334, 77), (339, 76), (338, 79)]), CORE)
    out += path(poly([(322, 72), (350, 66), (348, 72), (326, 76)]), silver[0])
    for (bx, by, tx, ty) in ((334, 68, 342, 40), (342, 68, 356, 48), (328, 70, 326, 48)):
        out += path(poly([(bx - 5, by), (tx, ty), (bx + 5, by)]), "#7CC8FF") + path(poly([(bx - 1, by), (tx, ty), (bx + 3, by)]), CORE)
    # mane of storm cloud streaming back along the neck, sparks in it
    for j in range(7):
        sx, sy = 262 + j * 9, 120 - j * 6
        pts = [(sx, sy)]
        for k in range(5):
            pts.append((pts[-1][0] - 15, pts[-1][1] - 4 + 8 * math.sin(k + j)))
        out += stroke(pts, dark[1 + j % 3], 13 - j, ' opacity="0.95"')
    out += bolt((292, 96), (214, 70), rng, 1.8, 1, rough=0.2, depth=3)
    write("pegasus_spirit", out, f"0 0 {W} {H}")


def storm_crystal():
    S = 80
    c = S / 2
    out = ""
    shard = [(c - 8, c + 26), (c - 16, c - 2), (c - 2, c - 30), (c + 12, c - 12), (c + 12, c + 22)]
    out += inked(shard, "#4A86E8", 3.0)
    out += path(poly([(c - 2, c - 28), (c + 10, c - 11), (c + 4, c + 18), (c - 6, c + 24)]), "#9ED2FF")
    out += path(poly([(c, c - 22), (c + 6, c - 12), (c + 1, c + 4)]), "#F0FAFF")
    write("storm_crystal", out, f"0 0 {S} {S}")


def main():
    storm_cloud()
    lightning_scorch()
    thunder_burst()
    thunder_claw()
    thunder_quill()
    storm_cyclone()
    thunderbird_spirit()
    raiju_spirit()
    pegasus_spirit()
    storm_crystal()
    print("thunder vfx written to", ROOT)


if __name__ == "__main__":
    main()
