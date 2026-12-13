"""Mythical Pets, VENOM batch (2026-12-13): VFX sprites, assets/svg/vfx/venom/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c): spikes, fangs, the
serpent head and the stinger = SOLIDS, cel shaded with the ink #2B1D1A; toxic mist, clouds, corrosive liquid, the
glow of venom, the eye and the three spirits = ENERGY, flat tones, NO ink (a dark violet rim where it must stand
out from the grass). Owner rules kept: no generic rings, no flat discs. Palette: acid green + venom violet, dark
chitin, a little blood red for the Manticore.

  toxic_cloud      A billow of toxic gas (violet body, sickly green lights).
  acid_pool        Top-down: an uneven pool of corrosive venom, a dark violet rim, bubbles and foam.
  corrode_mark     Top-down: ground eaten by acid, charred in the middle, glowing green where it still eats.
  venom_splash     Top-down: a splat of venom with droplets thrown out at uneven lengths.
  venom_drop       A drop of venom streaming along +X (falling drips, flying droplets).
  venom_glob       A glob of spat venom flying along +X with its streaming tail.
  venom_spike      A venom spike flying along +X: black chitin, a glowing green tip, a drip.
  plague_spike     A giant venom spike driven into the ground (front, foot at the bottom), venom running down it.
  fang_mark        Top-down: two deep fang punctures in a violet bruise, venom running out.
  venom_rake       Three claw slashes (up-right), dark red edges with venom in them.
  serpent_head     A Hydra head striking along +X, jaws wide, fangs, venom (inked).
  stinger          The Manticore's stinger (curving, pointing up-right), venom beading at the tip (inked).
  gaze_eye         A huge serpent's eye of toxic light, slit pupil (the Basilisk's stare).
  hydra_spirit     The Hydra rearing (front view): five heads on their necks, jaws open, frills.
  basilisk_spirit  The Basilisk's head (front view): red comb crown, beak, wattle, burning green eyes.
  manticore_spirit The Manticore pouncing (front view): spiked mane, snarl, the scorpion tail arched over it.

Run:  python tools/gen_venom_vfx_svg.py </dev/null
"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_quake_vfx_svg import blob, fill, inked, jagline, outline, path, poly, stroke  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "venom")
INK = "#2B1D1A"
TOX = ("#1C3410", "#3A7418", "#66BE2A", "#A2EA46", "#E0FF9E")      # acid green dark .. hot
VIO = ("#200C2A", "#46195E", "#7430A2", "#A458D6", "#D8AAF6")      # venom violet dark .. light
CHI = ("#141016", "#28222E", "#403848", "#605668", "#8A7E92")      # chitin
RED = ("#3A0C0C", "#6E1818", "#A42A22", "#D24A34")
BONE = ("#B8AE96", "#E2D8BE", "#F8F2E0")


def write(name, body, view):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}">\n{body}</svg>\n')


def circle(cx, cy, r, color, extra=""):
    return f'  <circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}" fill="{color}"{extra}/>\n'


def scaled(pts, k, dx=0.0, dy=0.0):
    cx = sum(x for x, _ in pts) / len(pts)
    cy = sum(y for _, y in pts) / len(pts)
    return [(cx + (x - cx) * k + dx, cy + (y - cy) * k + dy) for x, y in pts]


def liquid(pts, tones=(VIO[1], TOX[1], TOX[2], TOX[3]), dy=-3.0):
    """Corrosive liquid in flat layers: a dark violet rim, then greens brightening toward the lit top."""
    return (fill(pts, tones[0]) + fill(scaled(pts, 0.88, 0, dy * 0.5), tones[1]) + fill(scaled(pts, 0.72, 0, dy), tones[2])
            + fill(scaled(pts, 0.42, 0, dy * 1.6), tones[3], ' opacity="0.8"'))


def teardrop(length, width, cx, cy):
    """A drop along +X, round head at the right, tail tapering to the left."""
    pts = []
    for i in range(24):
        a = math.pi * 0.5 - i / 23 * math.pi
        pts.append((cx + math.cos(a) * width, cy - math.sin(a) * width))
    pts.append((cx - length, cy))
    return pts


# ---------------------------------------------------------------------------------------------
def toxic_cloud():
    S = 200
    rng = random.Random(601)
    out = ""
    for k, (cx, cy, r) in enumerate([(70, 112, 44), (126, 104, 48), (98, 78, 46), (150, 130, 34), (54, 138, 32), (104, 132, 40)]):
        pts = blob(cx, cy, r, 22, rng, 0.14)
        out += fill(pts, VIO[1], ' opacity="0.62"')
        out += fill(scaled(pts, 0.82, -3, -5), VIO[2], ' opacity="0.55"')
        out += fill(scaled(pts, 0.5, -6, -10), TOX[2] if k % 2 else VIO[3], ' opacity="0.42"')
    for _ in range(7):  # sickly motes of venom in the gas
        out += circle(rng.uniform(40, 160), rng.uniform(60, 150), rng.uniform(2.5, 5), TOX[3], ' opacity="0.75"')
    write("toxic_cloud", out, f"0 0 {S} {S}")


def acid_pool():
    S = 240
    rng = random.Random(602)
    c = S / 2
    pts = blob(c, c, 96, 40, rng, 0.2)
    out = fill(blob(c, c, 108, 40, rng, 0.22), VIO[0], ' opacity="0.55"')  # the stain round it
    out += liquid(pts)
    for _ in range(4):  # little offshoot puddles
        a = rng.uniform(0, math.tau)
        d = rng.uniform(96, 112)
        q = blob(c + math.cos(a) * d, c + math.sin(a) * d, rng.uniform(10, 16), 14, rng, 0.25)
        out += fill(q, VIO[1]) + fill(scaled(q, 0.7, 0, -1), TOX[2])
    for _ in range(12):  # bubbles: dark ring, lit cap
        x, y = c + rng.uniform(-60, 60), c + rng.uniform(-55, 55)
        r = rng.uniform(4, 10)
        out += circle(x, y, r, TOX[1]) + circle(x - r * 0.2, y - r * 0.25, r * 0.7, TOX[3]) + circle(x - r * 0.35, y - r * 0.4, r * 0.25, TOX[4])
    for _ in range(5):  # foam streaks
        x, y = c + rng.uniform(-50, 50), c + rng.uniform(-50, 50)
        out += stroke([(x - 14, y), (x - 4, y - 3), (x + 10, y - 1)], TOX[4], 3, ' opacity="0.7"')
    write("acid_pool", out, f"0 0 {S} {S}")


def corrode_mark():
    S = 240
    rng = random.Random(603)
    c = S / 2
    outer = blob(c, c, 100, 36, rng, 0.26)
    out = fill(outer, "#1A1414", ' opacity="0.72"')
    out += fill(scaled(outer, 0.72), "#2A1E24", ' opacity="0.8"')
    out += fill(scaled(outer, 0.4), "#140E10", ' opacity="0.85"')
    # the edge still eating: glowing green rims on parts of the border
    n = len(outer)
    for k in range(0, n, 6):
        seg = outer[k:k + 4]
        if len(seg) >= 2:
            out += stroke(seg, TOX[2], 4, ' opacity="0.8"') + stroke(seg, TOX[4], 1.4, ' opacity="0.9"')
    for _ in range(9):  # pits eaten into the ground
        x, y = c + rng.uniform(-70, 70), c + rng.uniform(-70, 70)
        r = rng.uniform(4, 9)
        out += circle(x, y, r, "#0C0808") + circle(x + 1, y + 1, r * 0.55, TOX[1], ' opacity="0.8"')
    write("corrode_mark", out, f"0 0 {S} {S}")


def venom_splash():
    S = 200
    rng = random.Random(604)
    c = S / 2
    out = ""
    body = blob(c, c, 46, 28, rng, 0.3)
    for i in range(11):  # streams thrown out at uneven lengths
        a = i / 11 * math.tau + rng.uniform(-0.2, 0.2)
        L = rng.uniform(52, 90)
        tip = (c + math.cos(a) * L, c + math.sin(a) * L)
        nx, ny = -math.sin(a), math.cos(a)
        w = rng.uniform(6, 10)
        out += fill([(c + nx * w, c + ny * w), tip, (c - nx * w, c - ny * w)], VIO[1])
        out += fill([(c + nx * w * 0.5, c + ny * w * 0.5), (tip[0] - math.cos(a) * 4, tip[1] - math.sin(a) * 4), (c - nx * w * 0.5, c - ny * w * 0.5)], TOX[2])
        out += circle(tip[0] + math.cos(a) * 8, tip[1] + math.sin(a) * 8, rng.uniform(3, 6), TOX[2])
    out += liquid(body)
    write("venom_splash", out, f"0 0 {S} {S}")


def venom_drop():
    W, H = 120, 60
    d = teardrop(90, 18, 96, 30)
    out = fill(d, VIO[1]) + fill(scaled(d, 0.8, 1, -1), TOX[2]) + fill(scaled(d, 0.45, 6, -4), TOX[3])
    out += circle(100, 24, 4, TOX[4])
    write("venom_drop", out, f"0 0 {W} {H}")


def venom_glob():
    W, H = 200, 100
    rng = random.Random(605)
    out = ""
    for k in range(4):  # the streaming tail
        y = 50 + (k - 1.5) * 10
        out += stroke([(150, y), (110, y + rng.uniform(-4, 4)), (60 - k * 10, y + rng.uniform(-6, 6))], VIO[2], 8 - k, ' opacity="0.7"')
        out += circle(50 - k * 12 + rng.uniform(-6, 6), y + rng.uniform(-8, 8), 4, TOX[2])
    g = blob(150, 50, 32, 26, rng, 0.12, sx=1.15)
    out += liquid(g)
    out += circle(160, 40, 7, TOX[4], ' opacity="0.85"')
    write("venom_glob", out, f"0 0 {W} {H}")


def venom_spike():
    W, H = 200, 70
    spike = [(196, 35), (150, 24), (70, 20), (20, 28), (8, 35), (20, 42), (70, 50), (150, 46)]
    out = fill([(196, 35), (150, 28), (150, 42)], TOX[3])  # glowing tip under the ink
    out += inked(spike, CHI[2], 3.0)
    out += fill([(190, 34), (150, 27), (70, 23), (22, 30), (70, 31), (150, 33)], CHI[4])  # lit ridge
    for x in (60, 95, 125):  # chitin segments
        out += stroke([(x, 21), (x - 4, 35), (x, 49)], CHI[0], 2.2)
    out += fill([(196, 35), (160, 29), (156, 35), (160, 41)], TOX[2]) + fill([(194, 35), (170, 32), (170, 35)], TOX[4])
    out += circle(176, 46, 4, TOX[2]) + circle(172, 54, 3, TOX[3])
    write("venom_spike", out, f"0 0 {W} {H}")


def plague_spike():
    W, H = 110, 260
    c = W / 2
    spike = [(c, 6), (c + 18, 70), (c + 28, 170), (c + 34, 240), (c - 34, 240), (c - 26, 170), (c - 16, 70)]
    out = fill(blob(c, 244, 46, 20, random.Random(606), 0.2, sy=0.35), VIO[1], ' opacity="0.85"')  # venom pooled at the foot
    out += inked(spike, CHI[2], 3.4)
    out += fill([(c, 10), (c + 4, 70), (c + 10, 170), (c + 14, 236), (c - 4, 236), (c - 8, 170), (c - 6, 70)], CHI[4])
    for y in (90, 130, 175, 215):
        w = 18 + (y - 70) * 0.11
        out += stroke([(c - w, y), (c, y + 6), (c + w, y)], CHI[0], 2.6)
    out += fill([(c, 6), (c + 9, 40), (c - 7, 40)], TOX[3]) + fill([(c, 8), (c + 4, 34), (c - 2, 34)], TOX[4])
    for x0, y0, L in ((c + 6, 46, 70), (c - 10, 60, 100), (c + 14, 120, 60)):  # venom running down
        out += stroke([(x0, y0), (x0 + 2, y0 + L * 0.5), (x0, y0 + L)], TOX[2], 5) + circle(x0, y0 + L + 4, 4, TOX[2])
    out += fill(blob(c, 244, 30, 18, random.Random(607), 0.2, sy=0.3), TOX[2], ' opacity="0.9"')
    write("plague_spike", out, f"0 0 {W} {H}")


def fang_mark():
    S = 160
    c = S / 2
    rng = random.Random(608)
    out = fill(blob(c, c, 52, 24, rng, 0.18), VIO[1], ' opacity="0.5"') + fill(blob(c, c, 34, 20, rng, 0.2), VIO[2], ' opacity="0.45"')
    for sg in (-1, 1):
        x = c + sg * 26
        hole = blob(x, c - 6, 9, 12, rng, 0.15, sy=1.4)
        out += fill(hole, "#120810") + fill(scaled(hole, 0.5, 0, -2), RED[1])
        out += stroke([(x, c + 4), (x + sg * 3, c + 26), (x + sg * 1, c + 44)], TOX[2], 5) + circle(x + sg, c + 48, 5, TOX[2])
        out += stroke([(x, c + 6), (x + sg * 2, c + 24)], TOX[4], 1.6)
    write("fang_mark", out, f"0 0 {S} {S}")


def venom_rake():
    S = 200
    out = ""
    for k in range(3):
        off = (k - 1) * 30
        a = (40 + off, 160 + off * 0.3)
        b = (160 + off * 0.3, 40 + off)
        mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        nx, ny = 0.7, 0.7
        w = 9 - abs(k - 1) * 2
        slash = [a, (mid[0] + nx * w, mid[1] + ny * w), b, (mid[0] - nx * w * 0.5, mid[1] - ny * w * 0.5)]
        out += fill(slash, RED[0]) + fill(scaled(slash, 0.75), RED[2]) + fill(scaled(slash, 0.4), TOX[3])
        for t in (0.35, 0.6):  # venom running out of the cut
            p = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
            out += stroke([p, (p[0] + 3, p[1] + 16)], TOX[2], 4) + circle(p[0] + 3, p[1] + 20, 3.5, TOX[2])
    write("venom_rake", out, f"0 0 {S} {S}")


def serpent_head():
    W, H = 220, 150
    out = ""
    upper = [(30, 70), (60, 40), (110, 26), (160, 30), (200, 46), (214, 58), (176, 64), (120, 66), (60, 74)]
    lower = [(30, 82), (60, 84), (120, 92), (172, 104), (204, 118), (180, 126), (120, 118), (60, 104), (30, 96)]
    mouth = [(56, 76), (120, 68), (178, 66), (176, 102), (120, 90), (60, 84)]
    out += fill(mouth, RED[1]) + fill([(70, 78), (130, 74), (172, 74), (170, 96), (128, 86)], RED[2])
    out += stroke([(90, 80), (140, 82), (168, 88)], "#E0607A", 5)  # the forked tongue
    out += stroke([(168, 88), (184, 80)], "#E0607A", 3) + stroke([(168, 88), (184, 96)], "#E0607A", 3)
    for x0, y0, x1, y1 in ((150, 64, 156, 92), (120, 66, 124, 86), (160, 104, 162, 80), (132, 92, 132, 74)):  # fangs
        out += inked([(x0 - 4, y0), (x0 + 4, y0), (x1, y1)], BONE[1], 2.0)
    out += inked(upper, "#3E5A34", 3.2) + fill([(40, 66), (70, 44), (120, 32), (170, 36), (200, 50), (150, 50), (90, 58)], "#6A8A4E")
    out += inked(lower, "#4A5E3A", 3.2) + fill([(50, 96), (120, 108), (176, 118), (120, 112)], "#8A9A68")
    for x in (80, 110, 140):  # frills / scales on the brow
        out += inked([(x - 10, 40 - (x - 80) * 0.05), (x - 2, 14 - (x - 80) * 0.08), (x + 8, 36)], "#2E4628", 2.2)
    out += fill([(150, 42), (168, 38), (166, 48), (152, 50)], "#1A1008") + fill([(153, 43), (165, 40), (163, 47), (154, 48)], "#F2D23A")
    out += fill([(159, 41), (161, 41), (160, 48)], "#1A1008")
    out += circle(176, 120, 5, TOX[2]) + stroke([(176, 108), (178, 132)], TOX[2], 4)  # venom off the lower fangs
    write("serpent_head", out, f"0 0 {W} {H}")


def stinger():
    W, H = 160, 180
    seg = []
    for i in range(18):
        t = i / 17
        a = math.radians(200 - t * 150)
        r = 70 - t * 10
        seg.append((60 + math.cos(a) * r, 120 + math.sin(a) * r))
    body = [(x + 0, y - 10 * (1 - i / 17) - 3) for i, (x, y) in enumerate(seg)] + [(x, y + 10 * (1 - i / 17) + 3) for i, (x, y) in enumerate(seg)][::-1]
    out = inked(body, CHI[2], 3.0)
    out += stroke([(x, y - 4) for x, y in seg[:-2]], CHI[4], 3)
    tip = seg[-1]
    bulb = blob(tip[0] - 4, tip[1] + 10, 16, 18, random.Random(609), 0.1, sy=1.2)
    out += inked(bulb, CHI[3], 3.0) + fill(scaled(bulb, 0.5, -3, -3), VIO[2])
    barb = [(tip[0] + 4, tip[1] - 2), (tip[0] + 34, tip[1] - 40), (tip[0] + 14, tip[1] + 6)]
    out += inked(barb, CHI[1], 2.6) + fill([(tip[0] + 20, tip[1] - 20), (tip[0] + 34, tip[1] - 40), (tip[0] + 24, tip[1] - 16)], TOX[3])
    out += circle(tip[0] + 34, tip[1] - 34, 5, TOX[2]) + circle(tip[0] + 36, tip[1] - 26, 3.5, TOX[3])
    write("stinger", out, f"0 0 {W} {H}")


def gaze_eye():
    W, H = 240, 150
    c = W / 2
    eye = []
    for i in range(40):
        a = i / 40 * math.tau
        eye.append((c + math.cos(a) * 110, 75 + math.sin(a) * 52 * (0.55 + 0.45 * abs(math.cos(a)) ** 0.4)))
    out = fill(scaled(eye, 1.08), VIO[0], ' opacity="0.75"')
    out += fill(eye, TOX[1]) + fill(scaled(eye, 0.82, 0, -2), TOX[2]) + fill(scaled(eye, 0.56, 0, -4), TOX[3])
    out += fill(scaled(eye, 0.3, 0, -4), TOX[4], ' opacity="0.8"')
    out += fill([(c, 26), (c + 12, 75), (c, 124), (c - 12, 75)], "#0E0A08")  # the slit pupil
    out += fill([(c - 46, 46), (c - 30, 40), (c - 36, 52)], "#FFFFFF", ' opacity="0.7"')
    write("gaze_eye", out, f"0 0 {W} {H}")


# --- spirits (energy: flat venom tones, no ink) ----------------------------------------------
SP = ("#1A0A22", "#3E1856", "#6A2C92", "#8ED23A", "#D4FF8A")


def spirit_layers(pts, tones=(SP[0], SP[1], SP[2], "#9A4ACA"), dy=-3.0):
    return (fill(pts, tones[0], ' opacity="0.9"') + fill(scaled(pts, 0.9, 0, dy), tones[1]) + fill(scaled(pts, 0.74, 0, dy * 2), tones[2])
            + fill(scaled(pts, 0.5, 0, dy * 3), tones[3], ' opacity="0.75"'))


def spirit_head(cx, cy, s, ang, out_eyes=True):
    """A serpent head seen from the front-ish, jaws open, pointing along `ang` degrees."""
    a = math.radians(ang)
    ca, sa = math.cos(a), math.sin(a)

    def T(x, y):
        return (cx + (x * ca - y * sa) * s, cy + (x * sa + y * ca) * s)
    head = [T(*p) for p in [(-14, -16), (10, -20), (30, -14), (40, -4), (24, 0), (40, 6), (30, 16), (8, 20), (-14, 14)]]
    o = spirit_layers(head, dy=-1.5)
    o += fill([T(24, -1), T(40, -4), T(40, 6), T(24, 2)], RED[1])
    for fy in (-3, 3):
        o += fill([T(34, fy * 0.5), T(38, fy * 0.5), T(36, fy * 2.4)], BONE[2])
    for k in range(3):  # spiked frill
        o += fill([T(-14, -16 + k * 4), T(-30, -26 + k * 12), T(-10, -8 + k * 6)], SP[1])
    if out_eyes:
        o += fill([T(10, -12), T(18, -14), T(16, -8), T(10, -8)], SP[3]) + fill([T(12, -11), T(16, -12), T(15, -9)], SP[4])
        o += fill([T(10, 12), T(18, 14), T(16, 8), T(10, 8)], SP[3]) + fill([T(12, 11), T(16, 12), T(15, 9)], SP[4])
    return o


def hydra_spirit():
    W, H = 460, 400
    c = W / 2
    out = ""
    body = blob(c, 330, 130, 30, random.Random(610), 0.1, sy=0.5)
    out += spirit_layers(body)
    for k, (ang, L, w) in enumerate(((-150, 230, 26), (-120, 250, 28), (-90, 270, 32), (-60, 250, 28), (-30, 230, 26))):
        a = math.radians(ang)
        base = (c + math.cos(a) * 40, 300)
        pts = []
        for i in range(12):
            t = i / 11
            bend = math.sin(t * math.pi) * 30 * (1 if k % 2 else -1)
            x = base[0] + math.cos(a) * L * t + math.cos(a + math.pi / 2) * bend
            y = base[1] + math.sin(a) * L * t * 0.95 + math.sin(a + math.pi / 2) * bend
            pts.append((x, y))
        top = [(x - w * (1 - 0.4 * i / 11), y) for i, (x, y) in enumerate(pts)]
        bot = [(x + w * (1 - 0.4 * i / 11), y) for i, (x, y) in enumerate(pts)]
        neck = top + bot[::-1]
        out += fill(neck, SP[1]) + fill(scaled(neck, 0.7), SP[2])
        out += stroke(pts, SP[3], 4, ' opacity="0.55"')
        out += spirit_head(pts[-1][0], pts[-1][1], 1.6 if k == 2 else 1.25, ang)
    write("hydra_spirit", out, f"0 0 {W} {H}")


def basilisk_spirit():
    W, H = 420, 360
    c = W / 2
    out = ""
    # the comb crown: tall red blades fanning up
    for k in range(7):
        a = math.radians(-160 + k * 23.3)
        L = 150 - abs(k - 3) * 18
        base = (c + math.cos(a) * 40, 150)
        tip = (c + math.cos(a) * L, 150 + math.sin(a) * L)
        nx, ny = -math.sin(a) * 18, math.cos(a) * 18
        out += fill([(base[0] + nx, base[1] + ny), tip, (base[0] - nx, base[1] - ny)], RED[1]) + fill([(base[0] + nx * 0.4, base[1] + ny * 0.4), tip, base], RED[3])
    head = [(c - 110, 160), (c - 70, 110), (c, 96), (c + 70, 110), (c + 110, 160), (c + 90, 230), (c + 40, 290), (c, 316), (c - 40, 290), (c - 90, 230)]
    out += spirit_layers(head, (SP[0], "#24401E", "#3E6A2E", "#6C9A44"))
    out += fill([(c - 40, 250), (c + 40, 250), (c + 18, 316), (c, 334), (c - 18, 316)], "#D8A43A") + fill([(c - 20, 262), (c + 20, 262), (c, 324)], "#F2CC5A")  # the beak
    out += fill([(c - 30, 300), (c + 30, 300), (c + 22, 350), (c - 22, 350)], RED[2], ' opacity="0.9"')  # wattle
    for sg in (-1, 1):  # burning green eyes
        e = [(c + sg * 22, 170), (c + sg * 82, 158), (c + sg * 74, 196), (c + sg * 26, 196)]
        out += fill(e, "#0E0A08") + fill(scaled(e, 0.78), TOX[3]) + fill(scaled(e, 0.42), TOX[4])
        out += fill([(c + sg * 48, 164), (c + sg * 54, 164), (c + sg * 52, 196), (c + sg * 46, 196)], "#0E0A08")
        for k in range(3):  # spines behind the head
            out += fill([(c + sg * (90 + k * 8), 180 + k * 26), (c + sg * (150 + k * 6), 160 + k * 30), (c + sg * (96 + k * 8), 200 + k * 26)], SP[1])
    write("basilisk_spirit", out, f"0 0 {W} {H}")


def manticore_spirit():
    W, H = 460, 400
    c = W / 2
    out = ""
    # the scorpion tail arched up over everything, stinger aimed forward
    seg = []
    for i in range(14):
        t = i / 13
        a = math.radians(160 - t * 230)
        seg.append((c + 40 + math.cos(a) * 150, 190 + math.sin(a) * 150))
    for i, (x, y) in enumerate(seg):
        r = 26 - i * 1.2
        out += fill(blob(x, y, r, 14, random.Random(611 + i), 0.08), CHI[1]) + fill(blob(x - 2, y - 4, r * 0.6, 12, random.Random(640 + i), 0.08), "#5A3A78")
    tip = seg[-1]
    out += fill([(tip[0] - 10, tip[1] - 6), (tip[0] - 70, tip[1] + 40), (tip[0] + 6, tip[1] + 14)], CHI[2]) + fill([(tip[0] - 40, tip[1] + 20), (tip[0] - 70, tip[1] + 40), (tip[0] - 36, tip[1] + 28)], TOX[3])
    # the spiked mane
    mane = []
    for k in range(30):
        a = k / 30 * math.tau
        r = 150 if k % 2 == 0 else 110
        mane.append((c + math.cos(a) * r, 230 + math.sin(a) * r * 0.9))
    out += spirit_layers(mane, ("#1E0A0A", "#4A1A14", "#7A2C1E", "#A8462A"))
    face = [(c - 80, 190), (c - 40, 160), (c + 40, 160), (c + 80, 190), (c + 70, 270), (c + 30, 320), (c - 30, 320), (c - 70, 270)]
    out += spirit_layers(face, ("#3A1A10", "#6A3A20", "#946034", "#B88048"))
    for sg in (-1, 1):  # red eyes under a heavy snarl
        e = [(c + sg * 18, 210), (c + sg * 60, 200), (c + sg * 54, 222), (c + sg * 22, 224)]
        out += fill(e, "#120606") + fill(scaled(e, 0.7), RED[3]) + fill(scaled(e, 0.35), "#FFB090")
    out += fill([(c - 46, 270), (c + 46, 270), (c + 30, 312), (c - 30, 312)], "#1A0606")  # the snarling mouth
    for sg in (-1, 1):
        out += fill([(c + sg * 34, 270), (c + sg * 26, 270), (c + sg * 30, 300)], BONE[2]) + fill([(c + sg * 30, 312), (c + sg * 22, 312), (c + sg * 26, 290)], BONE[1])
    write("manticore_spirit", out, f"0 0 {W} {H}")


def main():
    toxic_cloud()
    acid_pool()
    corrode_mark()
    venom_splash()
    venom_drop()
    venom_glob()
    venom_spike()
    plague_spike()
    fang_mark()
    venom_rake()
    serpent_head()
    stinger()
    gaze_eye()
    hydra_spirit()
    basilisk_spirit()
    manticore_spirit()
    print("venom vfx written")


if __name__ == "__main__":
    main()
