"""Base Pet Expansion, VFX review 2026-12-07: signature sprites for single beasts.

assets/svg/vfx/beast/<name>.svg, baked into the VFX atlas (render/VfxAtlas.cpp, longest side 128 px).
Two groups as everywhere (ART_DIRECTION 9c): solids (the eagle's feather, the silk cocoon) are cel
shaded with the ink #2B1D1A; energy and liquids (the eel's plasma, the dart frog's toxin) are flat
tones with a dark element rim and no ink.

  storm_feather  Golden Eagle / Peregrine Falcon: a golden flight feather pointing +X, a blue-white
                 lightning crackle running down the shaft (Talon Feather, Feather Volley, Gale Feathers).
  plasma         Electric Eel: a jagged ball of blue-white plasma with a hot core (Shock Pulse).
  silk_wrap      Tarantula: a silk cocoon wrapped round a stunned target (Silk Cocoon).
  frog_drop      Poison Dart Frog: a falling drop of azure toxin with black spots (Toxic Monsoon).
  frog_splat     Poison Dart Frog: the drop's spotted splat on the ground.
  tiger_spirit   Bengal Tiger: a roaring fire tiger face, front view, halo of flame (Infernal Maul, Tiger Roar).
  flame_claw     Bengal Tiger: three claw rakes made of fire (Rending Swipe, Infernal Maul, Blazing Pounce).
  stripe_scorch  Bengal Tiger: tiger stripes seared into the ground.
  komodo_jaw     Komodo Dragon: open scaly jaws with serrated teeth and septic drool (Primal Frenzy).
  hair_tuft      Tarantula: a tuft of barbed urticating hairs (Hair Flick).
  storm_eagle    Golden Eagle: the eagle's storm spirit, wings spread, golden feathers edged with lightning
                 (Tempest Wings).
  falcon_stoop   Peregrine Falcon: a falcon of lightning in a stoop, wings tucked (Thunder Stoop afterimages).
  jaguar_spirit  Jaguar: a roaring jaguar face of storm light, rosettes, a crown of lightning (Thunder Ambush).
  salamander_spirit  Fire Salamander: a salamander made of flame, top view, ember spots (Firestorm).
  fire_whirl     Fire Salamander: a whirl of flame seen from above (Firestorm field).
  frost_spike    Ice Ultimates: a cluster of ice slabs breaking out of snow, uneven heights, cel shaded + ink.
  stone_spike    Earth Ultimates: a cluster of rock slabs heaved out of cracked ground, cel shaded + ink.
  geyser         Water Ultimates: a wide burst of water, a fan of curling jets out of a splash (liquid group).
  death_skull    Poison Ultimates: a skull of dark miasma, sunken sockets glowing lime, a smoky tail.
  fire_hound     African Wild Dog: a running hound of flame, side view, huge round ears (Pack Blitz).
  sun_lion       Lion: a roaring lion face of fire with a sun mane of rays (Pride Sunfall).
  ice_bear       Polar Bear: a roaring polar bear face of ice, a crown of ice spikes (Glacier Crush).
  tentacle       Octopus: one tentacle rearing up out of the water, suckers on its inner curve (Kraken Embrace).

Run:  python tools/gen_beast_vfx_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "beast")
INK = "#2B1D1A"


def write(name, body, view):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}">\n{body}</svg>\n')


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def storm_feather():
    # Vane: tip at the right, quill at the left; small notches where the barbs part.
    up = [(20, 28), (30, 20), (48, 13), (64, 11), (70, 15), (74, 10), (98, 9), (118, 11), (126, 16), (131, 12), (146, 20), (156, 28)]
    lo = [(146, 36), (128, 43), (120, 40), (104, 46), (80, 47), (60, 45), (54, 41), (40, 42), (28, 37)]
    vane = poly(up + lo)
    light = poly([(24, 27), (34, 20), (50, 15), (64, 13), (98, 12), (126, 17), (148, 24), (150, 27)])
    dark = poly([(30, 31), (150, 30), (128, 41), (104, 44), (80, 45), (60, 43), (40, 40)])
    body = (f'<path d="{vane}" fill="#B8823A"/>\n'
            f'<path d="{light}" fill="#E8B85A"/>\n'
            f'<path d="{dark}" fill="#7E5224"/>\n'
            '<path d="M 118,14 L 146,22 L 152,27 L 132,22 Z" fill="#FFD86A"/>\n'
            # barb lines (thin, tinted, not ink)
            + "".join(f'<path d="M {x},{27} L {x + 14},{14 + (x % 3)}" fill="none" stroke="#9A6A2E" stroke-width="1.4"/>\n' for x in range(40, 130, 16))
            + "".join(f'<path d="M {x},{31} L {x + 12},{42 - (x % 3)}" fill="none" stroke="#5E3A16" stroke-width="1.4"/>\n' for x in range(44, 130, 16))
            + f'<path d="{vane}" fill="none" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
            # quill (cream) sticking out of the vane
            + f'<path d="M 4,29 L 150,28" fill="none" stroke="{INK}" stroke-width="5.5" stroke-linecap="round"/>\n'
            '<path d="M 5,29 L 149,28" fill="none" stroke="#F4E6C4" stroke-width="2.6" stroke-linecap="round"/>\n')
    # The lightning charge: a zigzag riding the shaft, energy group (no ink).
    zig = [(14, 28), (30, 22), (42, 33), (58, 23), (72, 34), (88, 22), (102, 33), (118, 23), (132, 31), (148, 27)]
    d = "M " + " L ".join(f"{x},{y}" for x, y in zig)
    body += (f'<path d="{d}" fill="none" stroke="#2C7FD8" stroke-width="7" stroke-linejoin="round" stroke-linecap="round" opacity="0.55"/>\n'
             f'<path d="{d}" fill="none" stroke="#6FD0FF" stroke-width="4" stroke-linejoin="round" stroke-linecap="round"/>\n'
             f'<path d="{d}" fill="none" stroke="#F4FFFF" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round"/>\n'
             '<path d="M 150,22 L 154,27 L 150,32 L 146,27 Z" fill="#FFFFFF"/>\n')
    write("storm_feather", body, "0 0 160 56")


def plasma():
    rng = random.Random(7)
    c = 64.0

    def star(n, r0, r1, rot, jitter):
        pts = []
        for i in range(n * 2):
            a = rot + i * math.pi / n
            r = (r1 if i % 2 == 0 else r0) * (1.0 + rng.uniform(-jitter, jitter))
            pts.append((c + math.cos(a) * r, c + math.sin(a) * r))
        return poly(pts)

    body = (f'<path d="{star(11, 30, 58, 0.1, 0.18)}" fill="#1F5FC8" opacity="0.75"/>\n'
            f'<path d="{star(9, 24, 44, 0.5, 0.2)}" fill="#4FA8FF"/>\n'
            f'<path d="{star(7, 17, 30, 0.2, 0.15)}" fill="#A8E6FF"/>\n'
            f'<circle cx="{c}" cy="{c}" r="14" fill="#F4FFFF"/>\n'
            f'<circle cx="{c + 4}" cy="{c - 4}" r="5" fill="#FFF4B0"/>\n')
    # Short forked tendrils leaving the ball.
    for k in range(4):
        a = k * math.pi / 2 + 0.6
        pts = [(c + math.cos(a) * 18, c + math.sin(a) * 18)]
        for s in range(1, 4):
            r = 18 + s * 13
            b = a + (0.22 if s % 2 else -0.22)
            pts.append((c + math.cos(b) * r, c + math.sin(b) * r))
        d = "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
        body += (f'<path d="{d}" fill="none" stroke="#6FD0FF" stroke-width="4" stroke-linejoin="round" stroke-linecap="round"/>\n'
                 f'<path d="{d}" fill="none" stroke="#FFFFFF" stroke-width="1.5" stroke-linejoin="round" stroke-linecap="round"/>\n')
    write("plasma", body, "0 0 128 128")


def silk_wrap():
    cx, cy, rx, ry = 48.0, 64.0, 32.0, 50.0

    def on(t):
        return cx + rx * math.cos(t), cy + ry * math.sin(t)

    body = (f'<ellipse cx="{cx}" cy="{cy}" rx="{rx}" ry="{ry}" fill="#DCD8E6"/>\n'
            f'<ellipse cx="{cx + 7}" cy="{cy + 9}" rx="{rx - 9}" ry="{ry - 10}" fill="#B9B3CC"/>\n'
            f'<ellipse cx="{cx - 8}" cy="{cy - 12}" rx="{rx - 16}" ry="{ry - 22}" fill="#F4F2FA"/>\n')
    # Wrapping strands: chords across the cocoon, bowed a little.
    for i in range(9):
        t0 = -2.2 + i * 0.42
        a, b = on(t0), on(t0 + math.pi * 0.82)
        mx, my = (a[0] + b[0]) / 2 + (6 if i % 2 else -6), (a[1] + b[1]) / 2 + 4
        body += f'<path d="M {a[0]:.1f},{a[1]:.1f} Q {mx:.1f},{my:.1f} {b[0]:.1f},{b[1]:.1f}" fill="none" stroke="#9E97B4" stroke-width="2.2"/>\n'
        body += f'<path d="M {a[0]:.1f},{a[1] - 1:.1f} Q {mx:.1f},{my - 1:.1f} {b[0]:.1f},{b[1] - 1:.1f}" fill="none" stroke="#FFFFFF" stroke-width="1.1" opacity="0.8"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy}" rx="{rx}" ry="{ry}" fill="none" stroke="{INK}" stroke-width="3.5"/>\n'
    # Loose silk tails at both ends and two venom beads caught in the wrap.
    body += (f'<path d="M {cx - 2},{cy - ry} Q {cx - 10},{cy - ry - 8} {cx - 4},{cy - ry - 13}" fill="none" stroke="#E8E6F0" stroke-width="2.4" stroke-linecap="round"/>\n'
             f'<path d="M {cx + 3},{cy + ry} Q {cx + 12},{cy + ry + 7} {cx + 6},{cy + ry + 12}" fill="none" stroke="#E8E6F0" stroke-width="2.4" stroke-linecap="round"/>\n'
             f'<circle cx="{cx + 12}" cy="{cy - 6}" r="4.2" fill="#5E2A8E"/>\n<circle cx="{cx + 12}" cy="{cy - 6}" r="2.8" fill="#B6F05A"/>\n'
             f'<circle cx="{cx + 11}" cy="{cy - 7}" r="1.1" fill="#FFFFFF"/>\n'
             f'<circle cx="{cx - 13}" cy="{cy + 20}" r="3.4" fill="#5E2A8E"/>\n<circle cx="{cx - 13}" cy="{cy + 20}" r="2.2" fill="#B6F05A"/>\n')
    write("silk_wrap", body, "0 0 96 128")


def frog_drop():
    # Falling drop pointing +X (round front, pointed tail at the left).
    d = "M 92,32 C 92,46 80,54 66,54 C 46,54 22,42 4,32 C 22,22 46,10 66,10 C 80,10 92,18 92,32 Z"
    body = (f'<path d="{d}" fill="#2F6FE0" stroke="#1A1050" stroke-width="3.5"/>\n'
            '<path d="M 86,26 C 84,18 76,14 66,14 C 54,14 40,20 26,28 C 44,24 62,22 86,26 Z" fill="#6AA8FF"/>\n'
            '<ellipse cx="58" cy="38" rx="7" ry="5" fill="#141824"/>\n<ellipse cx="76" cy="40" rx="5" ry="4" fill="#141824"/>\n'
            '<ellipse cx="40" cy="31" rx="4" ry="3" fill="#141824"/>\n'
            '<ellipse cx="74" cy="22" rx="8" ry="3.4" fill="#FFE04A"/>\n<circle cx="80" cy="21" r="2" fill="#FFFFFF"/>\n')
    write("frog_drop", body, "0 0 96 64")


def frog_splat():
    rng = random.Random(23)
    c = 64.0
    pts = []
    n = 48
    for i in range(n):
        a = i * 2 * math.pi / n
        r = 42 + 7 * math.sin(5 * a + 0.7) + 4 * math.sin(9 * a + 2.0) + rng.uniform(-1.5, 1.5)
        pts.append((c + math.cos(a) * r, c + math.sin(a) * r * 0.92))
    outer = poly(pts)
    inner = poly([(c + (x - c) * 0.72 - 3, c + (y - c) * 0.72 - 3) for x, y in pts])
    body = (f'<path d="{outer}" fill="#2F6FE0" stroke="#1A1050" stroke-width="3.5" stroke-linejoin="round"/>\n'
            f'<path d="{inner}" fill="#4E92F8"/>\n')
    for (x, y, r) in [(52, 56, 8), (76, 62, 6), (62, 80, 7), (44, 74, 4.5), (82, 46, 4), (66, 44, 3.5)]:
        body += f'<ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r * 0.8:.1f}" fill="#141824"/>\n'
    # Satellite droplets, the gold sheen of the frog's skin and a wet highlight.
    for k in range(7):
        a = k * 0.9 + 0.3
        r = 56 + rng.uniform(0, 6)
        body += f'<circle cx="{c + math.cos(a) * r:.1f}" cy="{c + math.sin(a) * r * 0.92:.1f}" r="{rng.uniform(2.5, 4.5):.1f}" fill="#2F6FE0" stroke="#1A1050" stroke-width="2"/>\n'
    body += ('<path d="M 40,44 C 48,36 60,34 70,36" fill="none" stroke="#FFE04A" stroke-width="4" stroke-linecap="round"/>\n'
             '<circle cx="46" cy="46" r="2.4" fill="#FFFFFF"/>\n')
    write("frog_splat", body, "0 0 128 128")


# ---------------------------------------------------------------------------------------------
# Hit signatures (review 2 of 2026-12-07): one personal mark per Base Pet instead of the shared
# spark burst. White sprites are tinted per pet in code; coloured ones are drawn with a white tint.
# ---------------------------------------------------------------------------------------------

def gash(x0, y0, cx, cy, x1, y1, width, n=18):
    """Tapered curved streak along a quadratic curve (thin ends, wide middle)."""
    left, right = [], []
    for i in range(n + 1):
        t = i / n
        x = (1 - t) ** 2 * x0 + 2 * (1 - t) * t * cx + t * t * x1
        y = (1 - t) ** 2 * y0 + 2 * (1 - t) * t * cy + t * t * y1
        dx = 2 * (1 - t) * (cx - x0) + 2 * t * (x1 - cx)
        dy = 2 * (1 - t) * (cy - y0) + 2 * t * (y1 - cy)
        l = math.hypot(dx, dy) or 1.0
        nx, ny = -dy / l, dx / l
        w = width * math.sin(math.pi * t) ** 0.8
        left.append((x + nx * w, y + ny * w))
        right.append((x - nx * w, y - ny * w))
    return poly(left + right[::-1])


def claw_marks():
    # Three raking gashes, white core over a grey rim (tinted per pet: tiger fire, leopard frost...).
    body = ""
    for i, off in enumerate((-30, 0, 30)):
        body += f'<path d="{gash(22 + off, 14, 70 + off * 0.4, 52, 104 + off, 114, 11)}" fill="#8E8E8E"/>\n'
    for i, off in enumerate((-30, 0, 30)):
        body += f'<path d="{gash(24 + off, 18, 70 + off * 0.4, 54, 102 + off, 110, 6.5)}" fill="#FFFFFF"/>\n'
    write("claw_marks", body, "0 0 128 128")


def bite_marks():
    # Two jaw arcs of tooth punctures pointing inward.
    body = ""
    for jaw in (-1, 1):
        for i in range(6):
            a = math.pi * (0.18 + 0.64 * i / 5)
            cx = 64 - math.cos(a) * 46
            cy = 64 + jaw * (math.sin(a) * 40 - 6)
            tip = (cx, cy - jaw * 20)
            pts = [(cx - 8, cy), tip, (cx + 8, cy)]
            body += f'<path d="{poly(pts)}" fill="#8E8E8E" stroke="#8E8E8E" stroke-width="5" stroke-linejoin="round"/>\n'
            body += f'<path d="{poly(pts)}" fill="#FFFFFF"/>\n'
    write("bite_marks", body, "0 0 128 128")


def paw_print():
    body = ('<ellipse cx="64" cy="80" rx="27" ry="22" fill="#E6E6E6"/>\n'
            '<ellipse cx="64" cy="83" rx="19" ry="14" fill="#FFFFFF"/>\n')
    for x, y, r in ((30, 50, 11), (50, 32, 12), (78, 32, 12), (98, 50, 11)):
        body += f'<ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r * 1.25:.1f}" fill="#E6E6E6"/>\n'
        body += f'<ellipse cx="{x}" cy="{y + 1}" rx="{r * 0.62:.1f}" ry="{r * 0.85:.1f}" fill="#FFFFFF"/>\n'
    write("paw_print", body, "0 0 128 128")


def hoof_print():
    body = ""
    for sx in (-1, 1):
        pts = []
        for i in range(25):
            t = i / 24 * math.pi
            x = 64 + sx * (6 + 22 * math.sin(t) ** 0.9)
            y = 112 - 96 * (i / 24)
            pts.append((x, y))
        pts.append((64 + sx * 4, 16))
        pts.append((64 + sx * 4, 112))
        body += f'<path d="{poly(pts)}" fill="#E6E6E6"/>\n'
        body += f'<ellipse cx="{64 + sx * 18}" cy="70" rx="9" ry="26" fill="#FFFFFF"/>\n'
    write("hoof_print", body, "0 0 128 128")


def round_print():
    body = ('<ellipse cx="64" cy="66" rx="52" ry="48" fill="#E0E0E0"/>\n'
            '<ellipse cx="64" cy="70" rx="38" ry="34" fill="#FFFFFF"/>\n'
            '<ellipse cx="64" cy="72" rx="22" ry="18" fill="#EDEDED"/>\n')
    for i in range(5):
        a = math.pi * (1.15 + 0.7 * i / 4)
        x, y = 64 + math.cos(a) * 44, 64 + math.sin(a) * 40
        body += f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="9" ry="7" fill="#BDBDBD"/>\n'
    write("round_print", body, "0 0 128 128")


def rosette():
    # Jaguar rosette: a broken ring of blobs around a centre spot.
    rng = random.Random(5)
    body = '<circle cx="64" cy="64" r="15" fill="#FFFFFF"/>\n'
    for i in range(5):
        a0 = i * math.tau / 5 + 0.25
        a1 = a0 + math.tau / 5 * 0.72
        pts_o, pts_i = [], []
        for k in range(9):
            a = a0 + (a1 - a0) * k / 8
            r = 46 + rng.uniform(-2, 2)
            pts_o.append((64 + math.cos(a) * r, 64 + math.sin(a) * r))
            pts_i.append((64 + math.cos(a) * 30, 64 + math.sin(a) * 30))
        body += f'<path d="{poly(pts_o + pts_i[::-1])}" fill="#FFFFFF" stroke="#FFFFFF" stroke-width="6" stroke-linejoin="round"/>\n'
    write("rosette", body, "0 0 128 128")


def aurora():
    # Reindeer: three waving ribbons of northern light (energy, flat tones, no ink).
    body = ""
    for color, off, amp, w in (("#7B4FD6", -8, 12, 16), ("#3FD8A8", 0, 14, 13), ("#C8FFF0", 2, 14, 5)):
        top, bot = [], []
        for i in range(41):
            x = 6 + 148 * i / 40
            y = 32 + off + amp * math.sin(i / 40 * math.tau * 1.3)
            taper = math.sin(math.pi * i / 40) ** 0.6
            top.append((x, y - w * taper))
            bot.append((x, y + w * taper))
        body += f'<path d="{poly(top + bot[::-1])}" fill="{color}" opacity="0.85"/>\n'
    write("aurora", body, "0 0 160 64")


def sucker():
    body = ('<circle cx="64" cy="64" r="52" fill="#D9D9D9"/>\n'
            '<circle cx="64" cy="64" r="40" fill="#FFFFFF"/>\n'
            '<circle cx="64" cy="64" r="22" fill="#C4C4C4"/>\n'
            '<circle cx="64" cy="64" r="12" fill="#EFEFEF"/>\n')
    write("sucker", body, "0 0 128 128")


def tusk():
    # Boar tusk: an ivory crescent pointing +X (solid: cel shade + ink).
    outer = gash(8, 52, 70, -6, 150, 30, 15)
    body = (f'<path d="{outer}" fill="#EDE0C0"/>\n'
            f'<path d="{gash(12, 50, 70, -2, 148, 30, 7)}" fill="#FFF8E6"/>\n'
            f'<path d="{gash(40, 40, 90, 14, 140, 32, 4)}" fill="#C9B184"/>\n'
            f'<path d="{outer}" fill="none" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n')
    write("tusk", body, "0 0 160 64")


def mane_flare():
    # Lion: a ring of curling flame locks like a burning mane (energy, no ink).
    body = ""
    for layer, (col, r0, r1, curl) in enumerate((("#C8361A", 30, 60, 0.55), ("#FF8A2A", 28, 52, 0.5), ("#FFD45A", 26, 40, 0.45))):
        for i in range(11):
            a = i * math.tau / 11 + layer * 0.12
            x0, y0 = 64 + math.cos(a - 0.18) * r0, 64 + math.sin(a - 0.18) * r0
            cx, cy = 64 + math.cos(a + curl * 0.6) * (r0 + r1) * 0.55, 64 + math.sin(a + curl * 0.6) * (r0 + r1) * 0.55
            x1, y1 = 64 + math.cos(a + curl) * r1, 64 + math.sin(a + curl) * r1
            body += f'<path d="{gash(x0, y0, cx, cy, x1, y1, 7 - layer * 1.5)}" fill="{col}"/>\n'
    body += '<circle cx="64" cy="64" r="20" fill="#FFF2B0" opacity="0.8"/>\n'
    write("mane_flare", body, "0 0 128 128")


def hex_shell():
    # Sea turtle: a patch of shell plates flashing up as a ward (solid: cel shade + ink).
    body = ""
    def hexagon(cx, cy, r):
        return poly([(cx + math.cos(math.pi / 6 + k * math.pi / 3) * r, cy + math.sin(math.pi / 6 + k * math.pi / 3) * r) for k in range(6)])
    cells = [(64, 64)] + [(64 + math.cos(k * math.pi / 3) * 36, 64 + math.sin(k * math.pi / 3) * 36) for k in range(6)]
    for i, (x, y) in enumerate(cells):
        body += f'<path d="{hexagon(x, y, 19)}" fill="{"#3E9E8C" if i else "#57B8A0"}"/>\n'
        body += f'<path d="{hexagon(x - 2, y - 2, 11)}" fill="#8FE0C4" opacity="0.8"/>\n'
        body += f'<path d="{hexagon(x, y, 19)}" fill="none" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    write("hex_shell", body, "0 0 128 128")


def pincer():
    # A crab's claw pointing +X, open, about to shut (solid: cel shade + ink). Pale shell: the pet tints it. The left
    # claw is the same one mirrored, so a pair closes from both sides.
    palm = "M 10,74 C 2,48 18,30 42,30 C 58,30 72,40 78,54 C 84,70 74,94 52,100 C 32,104 16,94 10,74 Z"
    lower = "M 40,96 C 58,112 104,112 146,72 C 152,66 150,58 142,62 C 122,74 104,78 90,72 C 82,68 74,66 66,70 Z"
    upper = "M 46,34 C 58,6 112,0 148,40 C 153,46 150,54 142,50 C 124,40 104,40 92,52 C 84,60 74,60 66,54 Z"
    teeth = "M 98,75 L 103,65 L 109,77 L 115,64 L 121,73 L 126,61 L 132,67 Z"
    teeth2 = "M 98,46 L 104,56 L 109,42 L 115,53 L 121,41 L 126,51 L 131,44 Z"
    shade = ("M 14,80 C 20,98 38,104 54,99 C 74,92 84,74 78,56 C 76,74 58,88 38,88 C 28,88 20,86 14,80 Z",
             "M 48,100 C 74,110 112,102 146,72 C 128,84 96,92 70,86 Z", "M 60,46 C 74,24 112,18 144,44 C 122,34 102,36 90,50 C 80,58 70,56 60,46 Z")
    light = '<path d="M 20,62 C 20,46 32,38 46,38" fill="none" stroke="#FFFFFF" stroke-width="6" stroke-linecap="round"/>\n' \
            '<path d="M 70,24 C 88,12 112,14 130,28" fill="none" stroke="#FFFFFF" stroke-width="5" stroke-linecap="round"/>\n' \
            '<path d="M 74,96 C 92,98 112,92 126,82" fill="none" stroke="#FFFFFF" stroke-width="4" stroke-linecap="round"/>\n'
    spots = "".join(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#B9C2CE"/>\n' for x, y, r in ((38, 58, 5), (54, 70, 4), (44, 82, 3.4)))
    body = ""
    for d in (lower, upper, palm):
        body += f'<path d="{d}" fill="#E6EBF1"/>\n'
    for d in shade:
        body += f'<path d="{d}" fill="#A9B4C2"/>\n'
    body += light + spots
    for d in (teeth, teeth2):
        body += f'<path d="{d}" fill="#FFF6E2" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
    for d in (lower, upper, palm):
        body += f'<path d="{d}" fill="none" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>\n'
    write("pincer", body, "0 -4 160 120")
    write("pincer_left", f'<g transform="translate(0,112) scale(1,-1)">\n{body}</g>\n', "0 -4 160 120")


def stinger():
    # The scorpion's last two tail rings, the swollen gland and the hooked barb, striking +X (solid + a bead of venom).
    ring1 = "M 4,36 C 8,20 28,18 36,30 C 42,42 34,58 20,58 C 8,58 0,48 4,36 Z"
    ring2 = "M 30,30 C 40,14 62,16 68,32 C 72,46 60,58 46,56 C 32,54 24,42 30,30 Z"
    gland = "M 60,34 C 66,10 104,8 116,30 C 124,46 112,64 90,64 C 70,64 56,52 60,34 Z"
    barb = "M 104,20 C 132,14 152,34 156,66 C 157,72 152,72 149,67 C 140,50 128,46 110,52 C 118,42 116,28 104,20 Z"
    body = ""
    for d, c0, c1 in ((ring1, "#6E2C86", "#4A1C5E"), (ring2, "#7E3498", "#562268"), (barb, "#F2D6A0", "#C08A4A"), (gland, "#A446BE", "#6E2A88")):
        body += f'<path d="{d}" fill="{c0}"/>\n'
    body += ('<path d="M 6,44 C 14,54 28,54 36,44 C 34,56 24,60 16,57 C 10,54 6,50 6,44 Z" fill="#4A1C5E"/>\n'
             '<path d="M 32,44 C 42,54 58,52 68,42 C 66,54 54,58 46,56 C 38,54 34,50 32,44 Z" fill="#562268"/>\n'
             '<path d="M 62,46 C 76,60 104,58 118,42 C 114,60 100,66 88,64 C 72,64 64,56 62,46 Z" fill="#6E2A88"/>\n'
             '<path d="M 122,46 C 138,46 148,56 154,70 C 146,54 136,50 112,52 Z" fill="#C08A4A"/>\n'
             '<path d="M 70,28 C 76,18 92,16 102,22" fill="none" stroke="#F0A8F4" stroke-width="5" stroke-linecap="round"/>\n'
             '<path d="M 12,32 C 16,27 22,26 27,29 M 38,29 C 44,23 52,23 58,28" fill="none" stroke="#C878DC" stroke-width="4" stroke-linecap="round"/>\n')
    for d in (ring1, ring2, barb, gland):
        body += f'<path d="{d}" fill="none" stroke="{INK}" stroke-width="3.6" stroke-linejoin="round"/>\n'
    body += '<circle cx="153" cy="76" r="6" fill="#F6A6EA" stroke="#6A146E" stroke-width="2.4"/>\n'
    write("stinger", body, "0 0 164 88")


# ---------------------------------------------------------------------------------------------
# Skill shapes (2026-12-08): the owner asked for skill effects with more character than rings and
# arcs, the Bengal Tiger first. Energy group (fire): flat tones, dark red rim, no ink. Baked at
# 256 px (render/VfxAtlas.cpp kBigCell) because they are drawn large.
# ---------------------------------------------------------------------------------------------

def mirror(pts, cy=64):
    return [(x, 2 * cy - y) for x, y in pts]


def tiger_spirit():
    # A roaring fire tiger's face (front view, drawn upright), a halo of flame round it.
    body = ""
    cx, cy = 80, 88
    # Flame halo: tongues rise round the head, longest on top.
    for col, w, grow in (("#B8301A", 8.5, 1.0), ("#FF7A2E", 5.8, 0.9), ("#FFD25A", 2.8, 0.78)):
        for i in range(15):
            a = -math.pi / 2 + (i - 7) * 0.36
            up = 1.0 - abs(i - 7) / 9.0
            r0, r1 = 34, (52 + 26 * up) * grow + 6
            curl = 0.32 if i < 7 else -0.32 if i > 7 else 0.0
            x0, y0 = cx + math.cos(a) * r0, cy + math.sin(a) * r0
            mx, my = cx + math.cos(a + curl * 0.4) * (r0 + r1) * 0.55, cy + math.sin(a + curl * 0.4) * (r0 + r1) * 0.55
            x1, y1 = cx + math.cos(a + curl) * r1, cy + math.sin(a + curl) * r1
            body += f'<path d="{gash(x0, y0, mx, my, x1, y1, w)}" fill="{col}"/>\n'
    # Ears.
    for sgn in (-1, 1):
        ear = [(cx + sgn * 22, cy - 34), (cx + sgn * 40, cy - 58), (cx + sgn * 46, cy - 26)]
        inner = [(cx + sgn * 27, cy - 34), (cx + sgn * 38, cy - 49), (cx + sgn * 41, cy - 31)]
        body += f'<path d="{poly(ear)}" fill="#B8301A" stroke="#B8301A" stroke-width="5" stroke-linejoin="round"/>\n'
        body += f'<path d="{poly(inner)}" fill="#FFD25A"/>\n'
    # Head with cheek ruffs (jagged fur at the sides).
    half = [(0, -44), (20, -42), (36, -32), (44, -16), (46, 0), (58, 8), (48, 14), (60, 24), (46, 28), (52, 38), (34, 40),
            (22, 50), (0, 54)]
    pts = [(cx + x, cy + y) for x, y in half] + [(cx - x, cy + y) for x, y in half[::-1][1:-1]]
    rim = [(cx + (x - cx) * 1.06, cy + (y - cy) * 1.06) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#B8301A"/>\n<path d="{poly(pts)}" fill="#FF7A2E"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy - 14}" rx="24" ry="20" fill="#FFA040"/>\n'
    # Pale muzzle lobes and chin.
    for sgn in (-1, 1):
        body += f'<ellipse cx="{cx + sgn * 13}" cy="{cy + 20}" rx="17" ry="14" fill="#FFE29A"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy + 40}" rx="16" ry="10" fill="#FFE29A"/>\n'
    # Stripes: three bars on the brow, curved bars from the temples, cheek bars.
    for k, (y, half_w) in enumerate(((cy - 38, 7), (cy - 30, 10), (cy - 22, 7))):
        body += f'<path d="{gash(cx - half_w, y + 1, cx, y - 1, cx + half_w, y + 1, 2.6)}" fill="#7A1E10"/>\n'
    for sgn in (-1, 1):
        for k in range(3):
            y = cy - 30 + k * 9
            body += f'<path d="{gash(cx + sgn * (40 - k * 2), y - 4, cx + sgn * (30 - k), y, cx + sgn * (20 - k), y + 6, 2.8)}" fill="#7A1E10"/>\n'
        for k in range(2):
            y = cy + 10 + k * 10
            body += f'<path d="{gash(cx + sgn * 56, y - 2, cx + sgn * 46, y + 2, cx + sgn * 36, y + 2, 2.4)}" fill="#7A1E10"/>\n'
    # Eyes: slanted, white-hot, slit pupils.
    for sgn in (-1, 1):
        eye = [(cx + sgn * 8, cy - 4), (cx + sgn * 18, cy - 12), (cx + sgn * 30, cy - 10), (cx + sgn * 20, cy - 2)]
        body += f'<path d="{poly(eye)}" fill="#FFF6C8" stroke="#7A1E10" stroke-width="1.6" stroke-linejoin="round"/>\n'
        body += f'<path d="{poly([(cx + sgn * 19, cy - 11), (cx + sgn * 21, cy - 7), (cx + sgn * 19, cy - 3), (cx + sgn * 17, cy - 7)])}" fill="#B8301A"/>\n'
    # Nose.
    body += f'<path d="{poly([(cx - 9, cy + 6), (cx + 9, cy + 6), (cx, cy + 14)])}" fill="#7A1E10" stroke="#7A1E10" stroke-width="2" stroke-linejoin="round"/>\n'
    # Roaring mouth: dark throat, tongue, four fangs.
    mouth = [(cx - 20, cy + 22), (cx - 8, cy + 18), (cx, cy + 20), (cx + 8, cy + 18), (cx + 20, cy + 22), (cx + 16, cy + 38),
             (cx, cy + 46), (cx - 16, cy + 38)]
    body += f'<path d="{poly(mouth)}" fill="#5A1008" stroke="#B8301A" stroke-width="2" stroke-linejoin="round"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy + 39}" rx="10" ry="5" fill="#FF5A1A"/>\n'
    for sgn in (-1, 1):
        body += f'<path d="{poly([(cx + sgn * 16, cy + 22), (cx + sgn * 9, cy + 21), (cx + sgn * 13, cy + 33)])}" fill="#FFFBEA"/>\n'
        body += f'<path d="{poly([(cx + sgn * 13, cy + 40), (cx + sgn * 7, cy + 43), (cx + sgn * 11, cy + 33)])}" fill="#FFFBEA"/>\n'
    write("tiger_spirit", body, "0 0 160 160")


def flame_claw():
    # Three huge raking gashes made of fire with flame licks peeling off them (Infernal Maul, Rending Swipe).
    body = ""
    rakes = [(-34, 0.9), (0, 1.0), (34, 0.9)]
    for col, w in (("#B8301A", 15), ("#FF7A2E", 10.5), ("#FFD25A", 6), ("#FFF6D8", 2.4)):
        for off, k in rakes:
            body += f'<path d="{gash(26 + off, 12, 72 + off * 0.35, 56, 104 + off, 120, w * k)}" fill="{col}"/>\n'
    # Licks: small flame tongues leaving the outer side of each gash.
    for off, k in rakes:
        for t in (0.3, 0.5, 0.7):
            x = (1 - t) ** 2 * (26 + off) + 2 * (1 - t) * t * (72 + off * 0.35) + t * t * (104 + off)
            y = (1 - t) ** 2 * 12 + 2 * (1 - t) * t * 56 + t * t * 120
            for col, w in (("#FF7A2E", 3.6), ("#FFD25A", 1.8)):
                body += f'<path d="{gash(x + 4, y - 2, x + 14, y - 6, x + 18, y - 16, w)}" fill="{col}"/>\n'
    write("flame_claw", body, "0 0 128 128")


def stripe_scorch():
    # Tiger stripes seared into the ground: dark wavy bars with a dying ember line.
    body = ""
    for k, (y, ln) in enumerate(((18, 70), (38, 96), (60, 110), (82, 96), (104, 72))):
        x0 = 64 - ln / 2
        x1 = 64 + ln / 2
        bend = 10 if k % 2 else -10
        body += f'<path d="{gash(x0, y + 4, 64, y + bend, x1, y - 4, 7.5)}" fill="#2E120A"/>\n'
        body += f'<path d="{gash(x0 + 10, y + 3, 64, y + bend, x1 - 10, y - 3, 1.8)}" fill="#FF6A20" opacity="0.65"/>\n'
    write("stripe_scorch", body, "0 0 128 128")


# ---------------------------------------------------------------------------------------------
# 2026-12-08 (round 4): the owner found Komodo R and Tarantula F too plain.
# ---------------------------------------------------------------------------------------------

def komodo_jaw():
    # Komodo Dragon: the open jaws seen from above, snout +X, olive scaly jaws with serrated
    # white teeth, a yellow-green gum line and septic drool strung between them (solid + liquid).
    body = ""
    for side in (-1, 1):
        cy = 64
        outer = [(10, cy + side * 10), (34, cy + side * 34), (66, cy + side * 48), (100, cy + side * 46),
                 (124, cy + side * 34), (120, cy + side * 24), (96, cy + side * 28), (66, cy + side * 28),
                 (38, cy + side * 20), (18, cy + side * 8)]
        body += f'<path d="{poly(outer)}" fill="#6E7A3A"/>\n'
        # light along the top of the jaw, scale bumps
        ridge = [(22, cy + side * 18), (50, cy + side * 38), (86, cy + side * 44), (116, cy + side * 36)]
        body += ('<path d="M ' + " L ".join(f"{x:.1f},{y:.1f}" for x, y in ridge) +
                 '" fill="none" stroke="#9AA556" stroke-width="5" stroke-linecap="round"/>\n')
        for k in range(5):
            x = 34 + k * 18
            y = cy + side * (30 + 8 * math.sin(k * 0.9 + 0.5))
            body += f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.2" fill="#4E5826"/>\n'
        # gum line along the inner edge
        gum = [(20, cy + side * 9), (40, cy + side * 19), (66, cy + side * 26), (96, cy + side * 26), (118, cy + side * 23)]
        body += ('<path d="M ' + " L ".join(f"{x:.1f},{y:.1f}" for x, y in gum) +
                 '" fill="none" stroke="#D8C060" stroke-width="5" stroke-linecap="round"/>\n')
        # serrated teeth pointing into the mouth
        for k in range(7):
            t = k / 6.0
            x = 28 + t * 86
            y = cy + side * (14 + 12 * math.sin(t * math.pi * 0.9))
            tip = (x + 3, y - side * 13)
            body += f'<path d="{poly([(x - 5, y), tip, (x + 6, y)])}" fill="#FFFDF2" stroke="{INK}" stroke-width="1.6" stroke-linejoin="round"/>\n'
        body += f'<path d="{poly(outer)}" fill="none" stroke="{INK}" stroke-width="3.2" stroke-linejoin="round"/>\n'
    # drool strings and drops between the jaws
    for x0, x1, sag in ((40, 58, 6), (70, 92, 9), (100, 114, 5)):
        body += (f'<path d="M {x0},{64 - 14} Q {(x0 + x1) / 2},{64 + sag} {x1},{64 + 14}" fill="none" '
                 'stroke="#C8DC5A" stroke-width="3" stroke-linecap="round" opacity="0.9"/>\n')
    for cx, cy, r in ((52, 66, 4.5), (84, 70, 5.5), (108, 62, 3.5)):
        body += f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#D2E85E" stroke="#6E7A1E" stroke-width="1.5"/>\n'
    write("komodo_jaw", body, "0 0 128 128")


def hair_tuft():
    # Tarantula: a tuft of urticating hairs, thin barbed bristles fanned out +X from a dark base,
    # rust brown with pale tips; tiny barbs along each bristle (solid group, thin ink).
    body = ""
    rnd = random.Random(7)
    base = (14, 32)
    bristles = []
    for k in range(7):
        a = math.radians(-34 + k * 11.3 + rnd.uniform(-3, 3))
        length = rnd.uniform(70, 104)
        bend = rnd.uniform(-8, 8)
        tip = (base[0] + math.cos(a) * length, base[1] + math.sin(a) * length)
        mid = (base[0] + math.cos(a) * length * 0.55 - math.sin(a) * bend, base[1] + math.sin(a) * length * 0.55 + math.cos(a) * bend)
        bristles.append((tip, mid, a, length))
    for tip, mid, a, length in bristles:
        d = f"M {base[0]},{base[1]} Q {mid[0]:.1f},{mid[1]:.1f} {tip[0]:.1f},{tip[1]:.1f}"
        body += f'<path d="{d}" fill="none" stroke="{INK}" stroke-width="5.2" stroke-linecap="round"/>\n'
    for tip, mid, a, length in bristles:
        d = f"M {base[0]},{base[1]} Q {mid[0]:.1f},{mid[1]:.1f} {tip[0]:.1f},{tip[1]:.1f}"
        body += f'<path d="{d}" fill="none" stroke="#9A5A2C" stroke-width="3" stroke-linecap="round"/>\n'
        # pale tip third
        tx = mid[0] + (tip[0] - mid[0]) * 0.45
        ty = mid[1] + (tip[1] - mid[1]) * 0.45
        body += f'<path d="M {tx:.1f},{ty:.1f} L {tip[0]:.1f},{tip[1]:.1f}" fill="none" stroke="#E8C690" stroke-width="2.2" stroke-linecap="round"/>\n'
        # barbs pointing back towards the base
        for f in (0.45, 0.65, 0.82):
            bx = base[0] + (tip[0] - base[0]) * f
            by = base[1] + (tip[1] - base[1]) * f
            for side in (-1, 1):
                ba = a + math.pi - side * 0.55
                body += (f'<path d="M {bx:.1f},{by:.1f} L {bx + math.cos(ba) * 7:.1f},{by + math.sin(ba) * 7:.1f}" '
                         f'fill="none" stroke="#7A4420" stroke-width="1.6" stroke-linecap="round"/>\n')
    body += f'<circle cx="{base[0]}" cy="{base[1]}" r="7" fill="#4A2A18" stroke="{INK}" stroke-width="2"/>\n'
    write("hair_tuft", body, "0 0 128 64")


def zigzag(pts, w_glow=7, w_mid=4, w_core=1.6, glow="#2C7FD8", mid="#6FD0FF", core="#F4FFFF", glow_op=0.55):
    d = "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    return (f'<path d="{d}" fill="none" stroke="{glow}" stroke-width="{w_glow}" stroke-linejoin="round" stroke-linecap="round" opacity="{glow_op}"/>\n'
            f'<path d="{d}" fill="none" stroke="{mid}" stroke-width="{w_mid}" stroke-linejoin="round" stroke-linecap="round"/>\n'
            f'<path d="{d}" fill="none" stroke="{core}" stroke-width="{w_core}" stroke-linejoin="round" stroke-linecap="round"/>\n')


def storm_eagle():
    # Spread-winged eagle spirit seen from above, head +X. Broad wings held straight out, the five
    # primaries spread like fingers at each tip, a scalloped trailing edge, a fanned tail; golden plumage
    # with a dark amber rim, a white-hot body, lightning crackling along the leading edges (energy: no ink).
    body = ""
    cx, cy = 140, 128
    RIM, DARK, MID, LIGHT, HOT = "#7A4A12", "#B87A24", "#E2A640", "#F6D27A", "#FFF4C8"
    for side in (-1, 1):
        Y = lambda v: cy + side * v
        # Primaries: five separated "fingers" fanning out from the wing tip.
        for k in range(5):
            t = k / 4.0
            rx, ry = cx + 6 - 26 * t, Y(92 + 8 * t)
            ang = math.atan2(side * (1.0 - 0.25 * t), -0.15 - 0.75 * t)
            ln = 44 - 6 * t
            tx, ty = rx + math.cos(ang) * ln, ry + math.sin(ang) * ln
            mx, my = (rx + tx) / 2, (ry + ty) / 2
            body += f'<path d="{gash(rx, ry, mx, my, tx, ty, 9.5, 14)}" fill="{RIM}"/>\n'
            body += f'<path d="{gash(rx, ry, mx, my, tx, ty, 7.2, 14)}" fill="{DARK}"/>\n'
            body += f'<path d="{gash(rx, ry, mx + 1, my, tx, ty, 2.4, 14)}" fill="{LIGHT}"/>\n'
        # Main wing: leading edge straight out, trailing edge scalloped.
        lead = [(cx + 14, Y(12)), (cx + 20, Y(40)), (cx + 20, Y(70)), (cx + 12, Y(96))]
        trail = [(cx - 22, Y(104)), (cx - 34, Y(80)), (cx - 40, Y(56)), (cx - 38, Y(32)), (cx - 26, Y(12))]
        wing = lead + trail
        body += f'<path d="{poly(wing)}" fill="{DARK}" stroke="{RIM}" stroke-width="4" stroke-linejoin="round"/>\n'
        # Secondaries: scallops along the trailing edge.
        for k in range(5):
            t = k / 4.0
            x, y = cx - 30 - 8 * math.sin(t * math.pi), Y(22 + 76 * t)
            body += f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="13" ry="9" fill="{MID}" stroke="{RIM}" stroke-width="2.4"/>\n'
        # Coverts: a light band along the leading edge, then a mid band.
        cov = [(cx + 12, Y(14)), (cx + 16, Y(40)), (cx + 16, Y(70)), (cx + 8, Y(92)), (cx - 6, Y(92)), (cx - 4, Y(66)),
               (cx - 2, Y(38)), (cx - 6, Y(14))]
        body += f'<path d="{poly(cov)}" fill="{MID}"/>\n'
        band = [(cx + 12, Y(16)), (cx + 14, Y(40)), (cx + 14, Y(70)), (cx + 8, Y(88)), (cx + 4, Y(88)), (cx + 6, Y(66)),
                (cx + 6, Y(38)), (cx + 4, Y(16))]
        body += f'<path d="{poly(band)}" fill="{LIGHT}"/>\n'
        # Lightning along the leading edge.
        edge = [(cx + 16, Y(10)), (cx + 26, Y(28)), (cx + 18, Y(44)), (cx + 28, Y(62)), (cx + 16, Y(80)), (cx + 20, Y(98)),
                (cx + 4, Y(118))]
        body += zigzag(edge, 7, 4, 1.6)
    # Tail fan.
    for k in range(5):
        a = math.pi + (k - 2) * 0.2
        x0, y0 = cx - 52, cy
        tx, ty = x0 + math.cos(a) * 54, y0 + math.sin(a) * 54
        body += f'<path d="{gash(x0, y0, x0 + math.cos(a) * 27, y0 + math.sin(a) * 27, tx, ty, 11, 14)}" fill="{RIM}"/>\n'
        body += f'<path d="{gash(x0, y0, x0 + math.cos(a) * 27, y0 + math.sin(a) * 27, tx, ty, 8.5, 14)}" fill="{MID}"/>\n'
    # Body and head: white-hot core.
    body += f'<ellipse cx="{cx - 14}" cy="{cy}" rx="46" ry="21" fill="{RIM}"/>\n'
    body += f'<ellipse cx="{cx - 14}" cy="{cy}" rx="42" ry="17" fill="{MID}"/>\n'
    body += f'<ellipse cx="{cx - 10}" cy="{cy}" rx="28" ry="9" fill="{HOT}"/>\n'
    body += f'<ellipse cx="{cx + 36}" cy="{cy}" rx="17" ry="14" fill="#F8F4E8" stroke="{RIM}" stroke-width="3"/>\n'
    beak = [(cx + 48, cy - 6), (cx + 68, cy - 2), (cx + 62, cy + 6), (cx + 48, cy + 6)]
    body += f'<path d="{poly(beak)}" fill="#FFD040" stroke="{RIM}" stroke-width="2.4" stroke-linejoin="round"/>\n'
    for side in (-1, 1):
        body += f'<ellipse cx="{cx + 42}" cy="{cy + side * 7}" rx="4" ry="3" fill="#6FD0FF"/>\n'
        body += f'<ellipse cx="{cx + 43}" cy="{cy + side * 7}" rx="1.6" ry="1.4" fill="#FFFFFF"/>\n'
    body += zigzag([(cx - 60, cy), (cx - 40, cy - 7), (cx - 22, cy + 6), (cx - 2, cy - 6), (cx + 18, cy + 4)], 6, 3.4, 1.4)
    write("storm_eagle", body, "0 0 256 256")


def falcon_stoop():
    # A falcon in a stoop made of lightning (energy group): wings tucked into a teardrop, head +X,
    # a white-hot core, blue rim, a gold eye, crackles along the body.
    body = ""
    outer = [(150, 32), (136, 20), (108, 14), (70, 12), (34, 18), (8, 26), (34, 32), (8, 40), (34, 46), (70, 52), (108, 50), (136, 44)]
    mid = [(146, 32), (132, 23), (106, 18), (72, 17), (40, 22), (24, 27), (44, 32), (24, 37), (40, 42), (72, 47), (106, 46), (132, 41)]
    core = [(140, 32), (126, 26), (100, 23), (74, 23), (52, 28), (52, 36), (74, 41), (100, 41), (126, 38)]
    body += f'<path d="{poly(outer)}" fill="#1E5AB8"/>\n<path d="{poly(mid)}" fill="#6FC4FF"/>\n<path d="{poly(core)}" fill="#EAFBFF"/>\n'
    # Folded wing feathers: slanted lighter bands.
    for k in range(4):
        x = 60 + k * 18
        body += f'<path d="{gash(x, 16, x - 8, 24, x - 22, 30, 2.6)}" fill="#B8E6FF"/>\n'
        body += f'<path d="{gash(x, 48, x - 8, 40, x - 22, 34, 2.6)}" fill="#B8E6FF"/>\n'
    # Head: dark malar stripe of a peregrine, gold eye, hooked beak.
    body += f'<ellipse cx="136" cy="32" rx="14" ry="11" fill="#2C4C8C"/>\n'
    body += f'<ellipse cx="138" cy="32" rx="10" ry="7" fill="#DDF4FF"/>\n'
    body += f'<path d="{poly([(148, 28), (158, 32), (150, 37), (146, 33)])}" fill="#FFD040" stroke="#1E5AB8" stroke-width="1.6" stroke-linejoin="round"/>\n'
    for side in (-1, 1):
        body += f'<circle cx="140" cy="{32 + side * 5}" r="2.6" fill="#FFD040"/>\n'
    body += zigzag([(10, 32), (30, 26), (46, 36), (64, 27), (82, 37), (100, 28), (120, 34)], 5, 3, 1.2)
    write("falcon_stoop", body, "0 0 160 64")


def jaguar_spirit():
    # A roaring jaguar face (front view, upright) made of storm light: amber-gold fur, rosettes,
    # electric blue eyes and a crown of lightning instead of the tiger's flame halo.
    body = ""
    cx, cy = 80, 88
    rng = random.Random(11)
    # Crown of lightning bolts round the head.
    for i in range(11):
        a = -math.pi / 2 + (i - 5) * 0.42
        up = 1.0 - abs(i - 5) / 7.0
        r0, r1 = 40, 66 + 18 * up
        pts = [(cx + math.cos(a) * r0, cy + math.sin(a) * r0)]
        for k in range(1, 4):
            t = k / 3.0
            rr = r0 + (r1 - r0) * t
            aa = a + (0.12 if k % 2 else -0.12)
            pts.append((cx + math.cos(aa) * rr, cy + math.sin(aa) * rr))
        body += zigzag(pts, 8, 4.4, 1.8)
    # Ears (rounded, jaguar).
    for sgn in (-1, 1):
        body += f'<ellipse cx="{cx + sgn * 34}" cy="{cy - 38}" rx="13" ry="12" fill="#B87418" stroke="#7A4A10" stroke-width="3"/>\n'
        body += f'<ellipse cx="{cx + sgn * 34}" cy="{cy - 36}" rx="7" ry="6" fill="#3A2A20"/>\n'
    # Head: broad, heavy jaw.
    half = [(0, -44), (22, -42), (38, -30), (46, -12), (50, 6), (48, 22), (40, 36), (24, 48), (0, 54)]
    pts = [(cx + x, cy + y) for x, y in half] + [(cx - x, cy + y) for x, y in half[::-1][1:-1]]
    rim = [(cx + (x - cx) * 1.06, cy + (y - cy) * 1.06) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#7A4A10"/>\n<path d="{poly(pts)}" fill="#E0A23A"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy - 16}" rx="26" ry="20" fill="#F4C25A"/>\n'
    for sgn in (-1, 1):
        body += f'<ellipse cx="{cx + sgn * 13}" cy="{cy + 20}" rx="17" ry="14" fill="#FFEFC8"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy + 40}" rx="16" ry="10" fill="#FFEFC8"/>\n'
    # Rosettes on the brow and cheeks: broken dark rings with an amber centre.
    spots = [(cx - 18, cy - 32, 6), (cx + 18, cy - 32, 6), (cx, cy - 36, 5), (cx - 34, cy - 14, 6), (cx + 34, cy - 14, 6),
             (cx - 38, cy + 8, 5), (cx + 38, cy + 8, 5), (cx - 8, cy - 26, 3.5), (cx + 8, cy - 26, 3.5)]
    for x, y, r in spots:
        for k in range(4):
            a0 = k * math.tau / 4 + rng.uniform(0, 0.4)
            a1 = a0 + math.tau / 4 * 0.65
            p0 = (x + math.cos(a0) * r, y + math.sin(a0) * r)
            p1 = (x + math.cos(a1) * r, y + math.sin(a1) * r)
            mx, my = x + math.cos((a0 + a1) / 2) * r * 1.15, y + math.sin((a0 + a1) / 2) * r * 1.15
            body += f'<path d="{gash(p0[0], p0[1], mx, my, p1[0], p1[1], 1.8, 10)}" fill="#3A2A20"/>\n'
        body += f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r * 0.45:.1f}" fill="#C07A1E"/>\n'
    # Eyes: electric blue, slanted.
    for sgn in (-1, 1):
        eye = [(cx + sgn * 8, cy - 4), (cx + sgn * 18, cy - 12), (cx + sgn * 30, cy - 10), (cx + sgn * 20, cy - 2)]
        body += f'<path d="{poly(eye)}" fill="#BFF0FF" stroke="#1E5AB8" stroke-width="1.8" stroke-linejoin="round"/>\n'
        body += f'<path d="{poly([(cx + sgn * 19, cy - 11), (cx + sgn * 21, cy - 7), (cx + sgn * 19, cy - 3), (cx + sgn * 17, cy - 7)])}" fill="#1E3A7A"/>\n'
    body += f'<path d="{poly([(cx - 9, cy + 6), (cx + 9, cy + 6), (cx, cy + 14)])}" fill="#3A2A20" stroke="#3A2A20" stroke-width="2" stroke-linejoin="round"/>\n'
    mouth = [(cx - 20, cy + 22), (cx - 8, cy + 18), (cx, cy + 20), (cx + 8, cy + 18), (cx + 20, cy + 22), (cx + 16, cy + 38),
             (cx, cy + 46), (cx - 16, cy + 38)]
    body += f'<path d="{poly(mouth)}" fill="#2A1430" stroke="#7A4A10" stroke-width="2" stroke-linejoin="round"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy + 39}" rx="10" ry="5" fill="#D85A6A"/>\n'
    for sgn in (-1, 1):
        body += f'<path d="{poly([(cx + sgn * 16, cy + 22), (cx + sgn * 9, cy + 21), (cx + sgn * 13, cy + 34)])}" fill="#FFFBEA"/>\n'
        body += f'<path d="{poly([(cx + sgn * 13, cy + 40), (cx + sgn * 7, cy + 43), (cx + sgn * 11, cy + 33)])}" fill="#FFFBEA"/>\n'
    # A crackle across the mouth: the roar is thunder.
    body += zigzag([(cx - 14, cy + 30), (cx - 5, cy + 26), (cx + 2, cy + 34), (cx + 12, cy + 28)], 4, 2.4, 1.0)
    write("jaguar_spirit", body, "0 0 160 160")


def salamander_spirit():
    # A fire salamander made of flame, top view, head +X: a long S body, four splayed legs, a tapering tail,
    # rows of dark ember spots, white-hot spine (energy group: no ink, dark red rim).
    body = ""
    # Spine curve.
    spine = []
    for i in range(41):
        t = i / 40.0
        x = 230 - t * 210
        y = 64 + math.sin(t * math.pi * 1.6 + 0.3) * 18 * (0.4 + t)
        w = (16 if t < 0.12 else 20 * (1 - (t - 0.12) * 0.15)) if t < 0.55 else 18 * (1 - (t - 0.55) / 0.45) ** 0.9 + 1.0
        spine.append((x, y, w))

    def band(scale, extra=0.0):
        left, right = [], []
        for k, (x, y, w) in enumerate(spine):
            x2, y2, _ = spine[min(k + 1, len(spine) - 1)]
            x1, y1, _ = spine[max(k - 1, 0)]
            dx, dy = x2 - x1, y2 - y1
            l = math.hypot(dx, dy) or 1.0
            nx, ny = -dy / l, dx / l
            ww = w * scale + extra
            left.append((x + nx * ww, y + ny * ww))
            right.append((x - nx * ww, y - ny * ww))
        return poly(left + right[::-1])

    # Legs: splayed, with toes, flame coloured.
    for t, side in ((0.18, -1), (0.18, 1), (0.5, -1), (0.5, 1)):
        k = int(t * 40)
        x, y, w = spine[k]
        fwd = 1 if t < 0.3 else -1
        kx, ky = x + fwd * 10, y + side * (w + 18)
        fx_, fy_ = x + fwd * 22, y + side * (w + 30)
        body += f'<path d="{gash(x, y, kx, ky, fx_, fy_, 7)}" fill="#B8301A"/>\n'
        body += f'<path d="{gash(x, y, kx, ky, fx_, fy_, 4.5)}" fill="#FF8A2E"/>\n'
        for d in (-0.6, 0.0, 0.6):
            a = math.atan2(fy_ - ky, fx_ - kx) + d
            body += f'<path d="{gash(fx_, fy_, fx_ + math.cos(a) * 5, fy_ + math.sin(a) * 5, fx_ + math.cos(a) * 10, fy_ + math.sin(a) * 10, 2.2, 8)}" fill="#FFB040"/>\n'
    body += f'<path d="{band(1.18, 2)}" fill="#8A1E10"/>\n'
    body += f'<path d="{band(1.0)}" fill="#FF6A1E"/>\n'
    body += f'<path d="{band(0.62)}" fill="#FFB33A"/>\n'
    body += f'<path d="{band(0.22)}" fill="#FFF3B0"/>\n'
    # Flame licks rising off the back.
    for k in range(4, 36, 4):
        x, y, w = spine[k]
        for side in (-1, 1):
            body += f'<path d="{gash(x, y + side * w * 0.7, x - 6, y + side * (w + 6), x - 16, y + side * (w + 12), 3.4, 10)}" fill="#FF8A2E"/>\n'
    # Ember spots (dark, like the salamander's black patches but glowing at the rim).
    rng = random.Random(7)
    for k in range(6, 34, 3):
        x, y, w = spine[k]
        for side in (-1, 1):
            if rng.random() < 0.7:
                px, py = x + rng.uniform(-3, 3), y + side * w * rng.uniform(0.45, 0.7)
                r = rng.uniform(3.0, 4.6)
                body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r + 1.4:.1f}" fill="#FFD25A"/>\n'
                body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r:.1f}" fill="#5A1008"/>\n'
    # Head: rounded, eyes white-hot.
    hx, hy, _ = spine[0]
    body += f'<ellipse cx="{hx + 4:.1f}" cy="{hy:.1f}" rx="20" ry="17" fill="#8A1E10"/>\n'
    body += f'<ellipse cx="{hx + 4:.1f}" cy="{hy:.1f}" rx="17" ry="14" fill="#FF7A2E"/>\n'
    body += f'<ellipse cx="{hx + 8:.1f}" cy="{hy:.1f}" rx="9" ry="6" fill="#FFD25A"/>\n'
    for side in (-1, 1):
        body += f'<circle cx="{hx + 6:.1f}" cy="{hy + side * 10:.1f}" r="4.2" fill="#5A1008"/>\n'
        body += f'<circle cx="{hx + 7:.1f}" cy="{hy + side * 10:.1f}" r="2.2" fill="#FFF6C8"/>\n'
    write("salamander_spirit", body, "0 0 256 128")


def fire_whirl():
    # A whirl of flame from above: curved tongues spiralling into a hot core (energy group).
    body = ""
    cx = cy = 64
    for col, w, sc in (("#B8301A", 9.0, 1.0), ("#FF7A2E", 6.2, 0.92), ("#FFD25A", 3.0, 0.8)):
        for i in range(6):
            a0 = i * math.tau / 6
            r0, r1 = 10 * sc, 56 * sc
            x0, y0 = cx + math.cos(a0) * r0, cy + math.sin(a0) * r0
            mx, my = cx + math.cos(a0 + 0.9) * (r1 * 0.62), cy + math.sin(a0 + 0.9) * (r1 * 0.62)
            x1, y1 = cx + math.cos(a0 + 1.9) * r1, cy + math.sin(a0 + 1.9) * r1
            body += f'<path d="{gash(x0, y0, mx, my, x1, y1, w)}" fill="{col}"/>\n'
    body += f'<circle cx="{cx}" cy="{cy}" r="14" fill="#FF9A3A"/>\n<circle cx="{cx}" cy="{cy}" r="8" fill="#FFF3B0"/>\n'
    write("fire_whirl", body, "0 0 128 128")


def shard(bx, by, w, h, lean, peak, cut, rng):
    """One angular slab broken out of the ground, base centre (bx, by): a wide foot, a chiselled top cut
    at a slant (`peak` = where the high corner sits, -1 left .. 1 right; `cut` = how far the low corner
    drops), never a needle tip. Returns (outline, lit facet, shade facet)."""
    bl, br = (bx - w, by), (bx + w, by)
    hi = (bx + lean + w * 0.55 * peak, by - h)
    lo_side = -1 if peak > 0 else 1
    lo = (bx + lean + w * 0.62 * lo_side, by - h * (1.0 - cut))
    mid = (bx + lean * 0.5 + w * 0.08, by - h * 0.5)
    # Side corners half way up, nudged so the slab looks broken rather than drawn with a ruler.
    lside = (bx - w * 0.92 + lean * 0.5 + rng.uniform(-2, 1), by - h * rng.uniform(0.42, 0.56))
    rside = (bx + w * 0.92 + lean * 0.5 + rng.uniform(-1, 2), by - h * rng.uniform(0.42, 0.56))
    top_l, top_r = (hi, lo) if peak < 0 else (lo, hi)
    outline = [bl, lside, top_l, top_r, rside, br]
    ridge_b = (bx + w * 0.12, by)
    ridge_t = hi
    lit = [bl, lside, top_l] + ([] if top_l == ridge_t else [ridge_t]) + [mid, ridge_b]
    shade = [ridge_b, mid, ridge_t] + ([top_r] if top_r != ridge_t else []) + [rside, br]
    return outline, lit, shade, top_l, top_r


def shard_cluster(name, seed, shards, tones, ink_w, foot):
    """A cluster of slabs erupting from the ground, wider than tall, heights uneven, the tallest off
    centre (owner 2026-12-09: never one long spike flanked by two short ones)."""
    rng = random.Random(seed)
    base, lit_c, shade_c, top_c, vein_c = tones
    body = ""
    for bx, by, w, h, lean, peak, cut in shards:
        outline, lit, shade, tl, tr = shard(bx, by, w, h, lean, peak, cut, rng)
        body += f'<path d="{poly(outline)}" fill="{base}"/>\n'
        body += f'<path d="{poly(lit)}" fill="{lit_c}"/>\n'
        body += f'<path d="{poly(shade)}" fill="{shade_c}"/>\n'
        # The broken top face catches the light: a thin bevel just under the cut.
        bev = [tl, tr, (tr[0] - 1.5, tr[1] + 5), (tl[0] + 1.5, tl[1] + 5)]
        body += f'<path d="{poly(bev)}" fill="{top_c}"/>\n'
        # A crack running down from the broken top, tinted (not black), and a chipped notch on the lit side.
        cx0 = (tl[0] + tr[0]) * 0.5 + rng.uniform(-3, 3)
        cy0 = (tl[1] + tr[1]) * 0.5 + 3
        zz = [(cx0, cy0)]
        for k in range(3):
            zz.append((zz[-1][0] + rng.choice((-1, 1)) * rng.uniform(2.5, 4.5), zz[-1][1] + h * rng.uniform(0.1, 0.14)))
        crack = zz + [(x + 1.6, y) for x, y in reversed(zz)]
        body += f'<path d="{poly(crack)}" fill="{vein_c}" fill-opacity="0.85"/>\n'
        body += f'<path d="{poly(outline)}" fill="none" stroke="{INK}" stroke-width="{ink_w}" stroke-linejoin="round"/>\n'
    body += foot(rng)
    return body


def frost_spike():
    # Ice Ultimates: a cluster of ice slabs breaking out of the snow, uneven heights, chiselled tops
    # (solid group: cel + ink).
    shards = [  # bx, by, half width, height, lean, peak (-1 left .. 1 right), cut
        (30, 103, 19, 54, -9, -0.55, 0.3),
        (67, 106, 21, 80, -3, 0.65, 0.36),
        (105, 102, 18, 62, 10, -0.5, 0.28),
        (86, 111, 12, 32, 3, 0.5, 0.4),
    ]
    tones = ("#BFE9FF", "#F2FCFF", "#86C6EE", "#FFFFFF", "#5A9AD6")

    def foot(rng):
        out = ""
        heaps = ((20, 104, 9), (42, 108, 11), (66, 111, 10), (92, 108, 11), (118, 105, 8))
        for x, y, r in heaps:
            out += f'<ellipse cx="{x}" cy="{y}" rx="{r + 1.5}" ry="{r * 0.5 + 1.5}" fill="{INK}"/>\n'
        for x, y, r in heaps:
            out += f'<ellipse cx="{x}" cy="{y}" rx="{r}" ry="{r * 0.5}" fill="#F4FBFF"/>\n'
        return out

    write("frost_spike", shard_cluster("frost_spike", 21, shards, tones, 3, foot), "0 0 140 116")


def stone_spike():
    # Earth Ultimates: a cluster of rock slabs heaved out of cracked ground, uneven heights, broken
    # chiselled tops, rubble at the foot (solid group: cel + ink).
    shards = [  # bx, by, half width, height, lean, peak (-1 left .. 1 right), cut
        (30, 103, 21, 52, -8, -0.5, 0.36),
        (68, 106, 23, 76, -2, 0.6, 0.42),
        (106, 102, 19, 60, 9, -0.45, 0.32),
        (88, 111, 13, 30, 3, 0.5, 0.45),
    ]
    tones = ("#9C8569", "#CDB492", "#6F5B46", "#E6D3B0", "#4E3E32")

    def foot(rng):
        out = ""
        for x, y, r in ((12, 105, 6), (36, 109, 7), (60, 112, 6), (92, 110, 8), (124, 106, 6), (78, 113, 5)):
            pts = [(x + math.cos(a) * r * rng.uniform(0.75, 1.1), y + math.sin(a) * r * 0.7 * rng.uniform(0.75, 1.1))
                   for a in [i * math.tau / 6 for i in range(6)]]
            out += f'<path d="{poly(pts)}" fill="#A07A4C" stroke="{INK}" stroke-width="2" stroke-linejoin="round"/>\n'
        return out

    write("stone_spike", shard_cluster("stone_spike", 33, shards, tones, 3, foot), "0 0 140 116")


def geyser():
    # A burst of water out of the ground, wider than it is tall: a fan of curling jets thrown up and out
    # from a broad splash, droplets flying off the tips (liquid group: flat tones, dark blue rim, no ink).
    # (2026-12-08: the first version was one tall column with a crown, which read badly; no single shaft.)
    body = ""
    cx, base = 80, 120
    rng = random.Random(17)
    # Broad splash pool at the foot.
    body += f'<ellipse cx="{cx}" cy="{base}" rx="62" ry="9" fill="#1F5FB8"/>\n'
    body += f'<ellipse cx="{cx}" cy="{base - 1}" rx="54" ry="6.5" fill="#3F96EE"/>\n'
    body += f'<ellipse cx="{cx - 8}" cy="{base - 2}" rx="30" ry="3" fill="#BDF2FF"/>\n'
    # Jets fanning out, the outer ones reaching furthest; each curls outward at its tip.
    jets = []
    n = 11
    for i in range(n):
        t = i / (n - 1)
        ang = math.radians(-160 + 140 * t)
        side = abs(t - 0.5) * 2.0
        length = (52 + 40 * side) * rng.uniform(0.85, 1.05)
        x0 = cx + (t - 0.5) * 70
        y0 = base - 2
        curl = 0.45 if t < 0.5 else -0.45
        mx, my = x0 + math.cos(ang) * length * 0.55, y0 + math.sin(ang) * length * 0.55
        x1, y1 = x0 + math.cos(ang - curl) * length, y0 + math.sin(ang - curl) * length
        width = 7.5 - 2.5 * side
        jets.append((x0, y0, mx, my, x1, y1, width))
    for col, k in (("#1F5FB8", 1.0), ("#3F96EE", 0.66), ("#BDF2FF", 0.3)):
        for x0, y0, mx, my, x1, y1, w in jets:
            body += f'<path d="{gash(x0, y0, mx, my, x1, y1, w * k + (1.5 if k == 1.0 else 0.0), 12)}" fill="{col}"/>\n'
    # Droplets flung off the tips and a scatter of spray.
    for x0, y0, mx, my, x1, y1, w in jets:
        dx, dy = x1 - mx, y1 - my
        l = math.hypot(dx, dy) or 1.0
        for k in range(2):
            d = 7 + k * 9 + rng.uniform(0, 3)
            px, py = x1 + dx / l * d + rng.uniform(-3, 3), y1 + dy / l * d + rng.uniform(-3, 3)
            r = 3.2 - k * 1.0
            body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r + 1.1:.1f}" fill="#1F5FB8"/>\n'
            body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r:.1f}" fill="#BDF2FF"/>\n'
    write("geyser", body, "0 0 160 128")


def death_skull():
    # A skull of dark miasma: a smoky violet shroud trailing below, a pale sickly skull, sunken sockets
    # with lime embers for eyes, a row of teeth (energy group: no ink, deep violet rim).
    body = ""
    cx, cy = 64, 54
    rng = random.Random(5)
    # Smoke shroud: puffs round the skull and a tail of wisps below.
    puffs = [(cx - 30, cy - 4, 20), (cx + 30, cy - 4, 20), (cx - 20, cy - 26, 20), (cx + 20, cy - 26, 20), (cx, cy - 34, 20),
             (cx - 30, cy + 22, 17), (cx + 30, cy + 22, 17), (cx - 16, cy + 44, 15), (cx + 16, cy + 44, 15), (cx, cy + 60, 14),
             (cx - 6, cy + 74, 10), (cx + 8, cy + 84, 7)]
    for x, y, r in puffs:
        body += f'<circle cx="{x}" cy="{y}" r="{r + 3}" fill="#24082F"/>\n'
    for x, y, r in puffs:
        body += f'<circle cx="{x}" cy="{y}" r="{r}" fill="#4A1A66"/>\n'
    for x, y, r in puffs[:8]:
        body += f'<circle cx="{x - 3}" cy="{y - 4}" r="{r * 0.55}" fill="#6A2E8E"/>\n'
    # Skull: cranium + cheekbones + jaw.
    skull = [(cx, cy - 34), (cx + 20, cy - 30), (cx + 31, cy - 16), (cx + 32, cy + 2), (cx + 26, cy + 14), (cx + 20, cy + 16),
             (cx + 18, cy + 30), (cx + 8, cy + 34), (cx, cy + 35)]
    pts = skull + [(2 * cx - x, y) for x, y in skull[::-1][1:-1]]
    rim = [(cx + (x - cx) * 1.07, cy + (y - cy) * 1.06) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#2E0F3E"/>\n<path d="{poly(pts)}" fill="#C8D49A"/>\n'
    body += f'<ellipse cx="{cx - 6}" cy="{cy - 18}" rx="18" ry="11" fill="#E6EEC0"/>\n'
    # Sockets with lime embers.
    for sgn in (-1, 1):
        sock = [(cx + sgn * 4, cy - 6), (cx + sgn * 12, cy - 13), (cx + sgn * 23, cy - 10), (cx + sgn * 24, cy + 1),
                (cx + sgn * 15, cy + 6), (cx + sgn * 6, cy + 3)]
        body += f'<path d="{poly(sock)}" fill="#1A0624"/>\n'
        body += f'<circle cx="{cx + sgn * 14}" cy="{cy - 3}" r="5.2" fill="#7BC62A"/>\n'
        body += f'<circle cx="{cx + sgn * 14}" cy="{cy - 3}" r="2.6" fill="#E6FF9A"/>\n'
    # Nose hole and teeth.
    body += f'<path d="{poly([(cx, cy + 6), (cx + 5, cy + 16), (cx, cy + 14), (cx - 5, cy + 16)])}" fill="#1A0624"/>\n'
    body += f'<path d="{poly([(cx - 16, cy + 20), (cx + 16, cy + 20), (cx + 14, cy + 29), (cx - 14, cy + 29)])}" fill="#1A0624"/>\n'
    for k in range(6):
        x = cx - 13 + k * 5.2
        body += f'<path d="{poly([(x, cy + 20), (x + 4.2, cy + 20), (x + 3.6, cy + 26), (x + 0.6, cy + 26)])}" fill="#E6EEC0"/>\n'
    # A crack down the cranium.
    body += f'<path d="{poly([(cx + 8, cy - 33), (cx + 4, cy - 24), (cx + 9, cy - 18), (cx + 6, cy - 12), (cx + 4.5, cy - 12), (cx + 7, cy - 18), (cx + 2.2, cy - 24), (cx + 6.4, cy - 33)])}" fill="#4A1A66"/>\n'
    write("death_skull", body, "0 0 128 152")


def fire_hound():
    # An African wild dog of flame at full gallop, seen from above, head +X (it turns with its run, so it is
    # symmetric about its spine): huge round ears, legs stretched fore and aft, mottled ember patches, a
    # flame tail streaming behind (energy group: no ink, dark red rim).
    body = ""
    cy = 48
    # Flame tail and trail.
    for col, w in (("#8A1E10", 11.0), ("#FF6A1E", 7.5), ("#FFC44A", 3.6)):
        body += f'<path d="{gash(62, cy, 34, cy - 6, 6, cy - 2, w, 16)}" fill="{col}"/>\n'
        for sgn in (-1, 1):
            body += f'<path d="{gash(66, cy + sgn * 6, 44, cy + sgn * 16, 18, cy + sgn * 22, w * 0.55, 12)}" fill="{col}"/>\n'
    # Legs: forelegs reaching forward, hind legs kicked back.
    for sgn in (-1, 1):
        for (a0, a1, a2) in (((126, 10), (144, 20), (160, 22)), ((80, 12), (66, 22), (50, 26))):
            p0 = (a0[0], cy + sgn * a0[1])
            p1 = (a1[0], cy + sgn * a1[1])
            p2 = (a2[0], cy + sgn * a2[1])
            body += f'<path d="{gash(p0[0], p0[1], p1[0], p1[1], p2[0], p2[1], 8.0, 12)}" fill="#8A1E10"/>\n'
            body += f'<path d="{gash(p0[0], p0[1], p1[0], p1[1], p2[0], p2[1], 5.0, 12)}" fill="#FF7A2E"/>\n'
            body += f'<circle cx="{p2[0]}" cy="{p2[1]}" r="3.6" fill="#FFB33A"/>\n'
    # Body: lean, deep chest, narrow loins.
    half = [(60, 3), (72, 10), (92, 13), (112, 15), (130, 14), (142, 9), (146, 0)]
    pts = [(x, cy - y) for x, y in half] + [(x, cy + y) for x, y in half[::-1]]
    rim = [(x, cy + (y - cy) * 1.3) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#8A1E10"/>\n<path d="{poly(pts)}" fill="#FF6A1E"/>\n'
    inner = [(x, cy + (y - cy) * 0.55) for x, y in pts]
    body += f'<path d="{poly(inner)}" fill="#FFB33A"/>\n'
    body += f'<path d="{gash(66, cy, 104, cy - 1, 140, cy, 2.4, 14)}" fill="#FFF3B0"/>\n'
    # Mottled ember patches on the flanks.
    for x, dy, r in ((84, 9, 4.2), (102, -10, 4.6), (118, 9, 4.0), (130, -7, 3.2), (94, 2, 2.6), (74, -6, 3.0)):
        body += f'<circle cx="{x}" cy="{cy + dy}" r="{r + 1.4}" fill="#FFD25A"/>\n<circle cx="{x}" cy="{cy + dy}" r="{r}" fill="#5A1008"/>\n'
    # Head and muzzle.
    head = [(140, cy - 11), (156, cy - 12), (170, cy - 8), (184, cy - 4), (186, cy), (184, cy + 4), (170, cy + 8), (156, cy + 12),
            (140, cy + 11)]
    hrim = [(x + (x - 160) * 0.05, cy + (y - cy) * 1.18) for x, y in head]
    body += f'<path d="{poly(hrim)}" fill="#8A1E10"/>\n<path d="{poly(head)}" fill="#FF7A2E"/>\n'
    body += f'<path d="{poly([(168, cy - 5), (184, cy - 3), (186, cy), (184, cy + 3), (168, cy + 5)])}" fill="#5A1008"/>\n'
    for sgn in (-1, 1):
        body += f'<circle cx="164" cy="{cy + sgn * 6}" r="2.6" fill="#FFF6C8"/>\n'
    # Huge round ears, splayed sideways.
    for sgn in (-1, 1):
        ex, ey = 150, cy + sgn * 20
        body += f'<ellipse cx="{ex}" cy="{ey}" rx="11" ry="13" fill="#8A1E10"/>\n'
        body += f'<ellipse cx="{ex}" cy="{ey}" rx="8.6" ry="10.6" fill="#FF8A2E"/>\n'
        body += f'<ellipse cx="{ex}" cy="{ey + sgn * 1}" rx="4.2" ry="6" fill="#5A1008"/>\n'
    # Flame licks streaming off the back.
    for x in (80, 98, 116, 132):
        for sgn in (-1, 1):
            body += f'<path d="{gash(x, cy + sgn * 8, x - 10, cy + sgn * 14, x - 20, cy + sgn * 16, 3.2, 10)}" fill="#FF8A2E"/>\n'
    write("fire_hound", body, "0 0 192 96")


def sun_lion():
    # A roaring lion face of fire with a sun mane: sharp golden rays, flame tongues and a white-hot rim
    # (energy group: no ink, dark red rim).
    body = ""
    cx, cy = 80, 84
    # Sun rays.
    for col, w, k in (("#C2501A", 1.0, 1.0), ("#FFB830", 0.72, 0.94), ("#FFF0A0", 0.34, 0.86)):
        for i in range(16):
            a = i * math.tau / 16 + (0.1 if i % 2 else 0.0)
            r0, r1 = 40, (76 if i % 2 == 0 else 62) * k
            half = 0.16 * w
            pts = [(cx + math.cos(a - half) * r0, cy + math.sin(a - half) * r0), (cx + math.cos(a) * r1, cy + math.sin(a) * r1),
                   (cx + math.cos(a + half) * r0, cy + math.sin(a + half) * r0)]
            body += f'<path d="{poly(pts)}" fill="{col}"/>\n'
    # Mane of flame tongues.
    for col, w, grow in (("#B8301A", 9.0, 1.0), ("#FF7A2E", 6.0, 0.9), ("#FFD25A", 3.0, 0.78)):
        for i in range(18):
            a = i * math.tau / 18
            r0, r1 = 30, 54 * grow
            x0, y0 = cx + math.cos(a) * r0, cy + math.sin(a) * r0
            mx, my = cx + math.cos(a + 0.18) * (r0 + r1) * 0.55, cy + math.sin(a + 0.18) * (r0 + r1) * 0.55
            x1, y1 = cx + math.cos(a + 0.36) * r1, cy + math.sin(a + 0.36) * r1
            body += f'<path d="{gash(x0, y0, mx, my, x1, y1, w)}" fill="{col}"/>\n'
    # Face.
    half = [(0, -36), (18, -34), (30, -24), (36, -8), (36, 10), (30, 26), (18, 38), (0, 44)]
    pts = [(cx + x, cy + y) for x, y in half] + [(cx - x, cy + y) for x, y in half[::-1][1:-1]]
    rim = [(cx + (x - cx) * 1.07, cy + (y - cy) * 1.06) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#9A3A12"/>\n<path d="{poly(pts)}" fill="#F0A83A"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy - 14}" rx="20" ry="16" fill="#FFC85A"/>\n'
    for sgn in (-1, 1):
        body += f'<ellipse cx="{cx + sgn * 11}" cy="{cy + 16}" rx="14" ry="12" fill="#FFE8B0"/>\n'
        eye = [(cx + sgn * 6, cy - 4), (cx + sgn * 14, cy - 11), (cx + sgn * 25, cy - 9), (cx + sgn * 17, cy - 1)]
        body += f'<path d="{poly(eye)}" fill="#FFFBE0" stroke="#9A3A12" stroke-width="1.6" stroke-linejoin="round"/>\n'
        body += f'<circle cx="{cx + sgn * 16}" cy="{cy - 6}" r="2.4" fill="#C2501A"/>\n'
    body += f'<path d="{poly([(cx - 8, cy + 4), (cx + 8, cy + 4), (cx, cy + 12)])}" fill="#6A2410" stroke="#6A2410" stroke-width="2" stroke-linejoin="round"/>\n'
    mouth = [(cx - 17, cy + 20), (cx - 6, cy + 16), (cx, cy + 18), (cx + 6, cy + 16), (cx + 17, cy + 20), (cx + 13, cy + 34),
             (cx, cy + 40), (cx - 13, cy + 34)]
    body += f'<path d="{poly(mouth)}" fill="#5A1008" stroke="#9A3A12" stroke-width="2" stroke-linejoin="round"/>\n'
    body += f'<ellipse cx="{cx}" cy="{cy + 33}" rx="8" ry="4" fill="#FF5A1A"/>\n'
    for sgn in (-1, 1):
        body += f'<path d="{poly([(cx + sgn * 14, cy + 20), (cx + sgn * 8, cy + 19), (cx + sgn * 11, cy + 30)])}" fill="#FFFBEA"/>\n'
        body += f'<path d="{poly([(cx + sgn * 11, cy + 35), (cx + sgn * 6, cy + 38), (cx + sgn * 9, cy + 29)])}" fill="#FFFBEA"/>\n'
    write("sun_lion", body, "0 0 160 160")


def ice_bear():
    # A roaring polar bear face of ice (front view, upright) with a crown of ice spikes behind it
    # (spirit light: flat tones, deep blue rim, no ink).
    body = ""
    cx, cy = 80, 90
    rng = random.Random(9)
    # Crown of ice spikes.
    for i in range(11):
        a = -math.pi / 2 + (i - 5) * 0.34
        up = 1.0 - abs(i - 5) / 7.0
        r0, r1 = 36, 62 + 22 * up
        half = 0.13
        base_l = (cx + math.cos(a - half) * r0, cy + math.sin(a - half) * r0)
        base_r = (cx + math.cos(a + half) * r0, cy + math.sin(a + half) * r0)
        tip = (cx + math.cos(a) * r1, cy + math.sin(a) * r1)
        mid = (cx + math.cos(a) * r0, cy + math.sin(a) * r0)
        body += f'<path d="{poly([base_l, tip, base_r])}" fill="#2C5E9E" stroke="#2C5E9E" stroke-width="4" stroke-linejoin="round"/>\n'
        body += f'<path d="{poly([base_l, tip, mid])}" fill="#EAF8FF"/>\n'
        body += f'<path d="{poly([mid, tip, base_r])}" fill="#8CCBF0"/>\n'
    # Round ears.
    for sgn in (-1, 1):
        body += f'<circle cx="{cx + sgn * 34}" cy="{cy - 36}" r="13" fill="#2C5E9E"/>\n'
        body += f'<circle cx="{cx + sgn * 34}" cy="{cy - 36}" r="10" fill="#DFF4FF"/>\n'
        body += f'<circle cx="{cx + sgn * 34}" cy="{cy - 35}" r="5" fill="#8CCBF0"/>\n'
    # Head: broad, round.
    half = [(0, -44), (24, -40), (40, -26), (46, -6), (46, 14), (38, 32), (22, 46), (0, 52)]
    pts = [(cx + x, cy + y) for x, y in half] + [(cx - x, cy + y) for x, y in half[::-1][1:-1]]
    rim = [(cx + (x - cx) * 1.06, cy + (y - cy) * 1.06) for x, y in pts]
    body += f'<path d="{poly(rim)}" fill="#2C5E9E"/>\n<path d="{poly(pts)}" fill="#CDEBFF"/>\n'
    body += f'<ellipse cx="{cx - 6}" cy="{cy - 18}" rx="26" ry="18" fill="#F4FBFF"/>\n'
    # Facets of ice across the brow and cheeks.
    for x0, y0, x1, y1, x2, y2 in ((cx - 40, cy - 6, cx - 26, cy - 22, cx - 22, cy + 4), (cx + 40, cy - 6, cx + 26, cy - 22, cx + 22, cy + 4),
                                   (cx - 38, cy + 18, cx - 24, cy + 10, cx - 26, cy + 34), (cx + 38, cy + 18, cx + 24, cy + 10, cx + 26, cy + 34)):
        body += f'<path d="{poly([(x0, y0), (x1, y1), (x2, y2)])}" fill="#9CD4F4"/>\n'
    # Muzzle.
    body += f'<ellipse cx="{cx}" cy="{cy + 22}" rx="22" ry="18" fill="#EAF8FF"/>\n'
    # Eyes: glowing cyan.
    for sgn in (-1, 1):
        eye = [(cx + sgn * 10, cy - 6), (cx + sgn * 18, cy - 12), (cx + sgn * 27, cy - 8), (cx + sgn * 19, cy - 2)]
        body += f'<path d="{poly(eye)}" fill="#7FF2FF" stroke="#1E4E8E" stroke-width="1.8" stroke-linejoin="round"/>\n'
        body += f'<circle cx="{cx + sgn * 18.5}" cy="{cy - 7}" r="2.2" fill="#FFFFFF"/>\n'
    # Nose.
    body += f'<ellipse cx="{cx}" cy="{cy + 8}" rx="8" ry="5.5" fill="#1E3A6E"/>\n'
    body += f'<ellipse cx="{cx - 2}" cy="{cy + 6.5}" rx="3" ry="1.6" fill="#8CCBF0"/>\n'
    # Roaring mouth with icicle fangs.
    mouth = [(cx - 16, cy + 18), (cx, cy + 16), (cx + 16, cy + 18), (cx + 13, cy + 34), (cx, cy + 40), (cx - 13, cy + 34)]
    body += f'<path d="{poly(mouth)}" fill="#14305E" stroke="#2C5E9E" stroke-width="2" stroke-linejoin="round"/>\n'
    for sgn in (-1, 1):
        body += f'<path d="{poly([(cx + sgn * 13, cy + 18), (cx + sgn * 7, cy + 17), (cx + sgn * 10, cy + 30)])}" fill="#F4FFFF"/>\n'
        body += f'<path d="{poly([(cx + sgn * 10, cy + 36), (cx + sgn * 5, cy + 38), (cx + sgn * 8, cy + 28)])}" fill="#F4FFFF"/>\n'
    write("ice_bear", body, "0 0 160 160")


def tentacle():
    # One octopus tentacle rearing up out of the water, curling over at the top: coral pink with a dark
    # rim, a paler belly lined with suckers (solid group: cel + ink), water ringing its foot.
    body = ""
    spine = []
    for i in range(31):
        t = i / 30.0
        x = 40 + math.sin(t * 2.2) * 22 - t * t * 10
        y = 176 - t * 150
        if t > 0.75:
            k = (t - 0.75) / 0.25
            x += k * k * 26
            y += k * k * 18
        w = 15 * (1 - t) ** 0.8 + 2.2
        spine.append((x, y, w))

    def side(scale, sgn):
        pts = []
        for k, (x, y, w) in enumerate(spine):
            x2, y2, _ = spine[min(k + 1, len(spine) - 1)]
            x1, y1, _ = spine[max(k - 1, 0)]
            dx, dy = x2 - x1, y2 - y1
            l = math.hypot(dx, dy) or 1.0
            pts.append((x - dy / l * w * scale * sgn, y + dx / l * w * scale * sgn))
        return pts

    outline = side(1.0, 1) + side(1.0, -1)[::-1]
    body += f'<path d="{poly(outline)}" fill="#D85A8A"/>\n'
    belly = side(1.0, 1) + side(0.1, 1)[::-1]
    body += f'<path d="{poly(belly)}" fill="#F7B8CC"/>\n'
    back = side(-0.55, 1) + side(-1.0, 1)[::-1]
    body += f'<path d="{poly(back)}" fill="#A8386A"/>\n'
    body += f'<path d="{poly(outline)}" fill="none" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>\n'
    # Suckers along the belly.
    for k in range(2, 28, 3):
        x, y, w = spine[k]
        x2, y2, _ = spine[k + 1]
        dx, dy = x2 - x, y2 - y
        l = math.hypot(dx, dy) or 1.0
        px, py = x - dy / l * w * 0.58, y + dx / l * w * 0.58
        r = max(1.6, w * 0.32)
        body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r:.1f}" fill="#FFE6EE" stroke="{INK}" stroke-width="1.2"/>\n'
        body += f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r * 0.45:.1f}" fill="#C04A7A"/>\n'
    # Water at the foot.
    for col, w in (("#1F5FB8", 6.0), ("#3F96EE", 4.0), ("#BDF2FF", 1.8)):
        for sgn in (-1, 1):
            body += f'<path d="{gash(40 + sgn * 10, 178, 40 + sgn * 22, 166, 40 + sgn * 34, 170, w, 10)}" fill="{col}"/>\n'
    write("tentacle", body, "0 0 96 184")


def main():
    storm_feather()
    plasma()
    silk_wrap()
    frog_drop()
    frog_splat()
    for f in (claw_marks, bite_marks, paw_print, hoof_print, round_print, rosette, aurora, sucker, tusk,
              mane_flare, hex_shell, pincer, stinger, tiger_spirit, flame_claw, stripe_scorch, komodo_jaw,
              hair_tuft, storm_eagle, falcon_stoop, jaguar_spirit, salamander_spirit, fire_whirl,
              frost_spike, stone_spike, geyser, death_skull, fire_hound, sun_lion, ice_bear, tentacle):
        f()
    print("beast vfx sprites ->", ROOT)


if __name__ == "__main__":
    main()
