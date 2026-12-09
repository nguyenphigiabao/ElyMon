"""Base Pet Expansion rigs (24 new Base Pets, 14 new wild species). assets/svg/pets/<id>/a/.

Same rig format as tools/gen_wildlife_svg.py / gen_wildlife2_svg.py: pet-centred, facing +X,
data-units 4 (art radius 30 = 120 units), pivots in pet space, shading clipped to the silhouette,
one ink outline drawn last. Two looks per species:

  * wild_<species>: the natural animal (Wildlife, tameable).
  * <pet id>: the "Spirit series" pet (ART_DIRECTION 10c) - the same body plan with element
    markings drawn without outline, one glowing element sigil on the brow (the crest part, it
    flickers in game), a richer element-tinted coat and contrasting eyes.

The ten species that already roam the world (tiger, lion, salamander, polar bear, reindeer, sea
turtle, crocodile, boar, scorpion) get their Spirit form from their wild rig. The fourteen
new species are drawn here (elephant, rhino, armadillo, golden eagle, peregrine falcon, electric
eel, octopus, poison dart frog, komodo dragon, African wild dog, arctic fox, snow leopard, blue
crab, tarantula, jaguar), each once with a natural and once with an element palette.

Run (after gen_wildlife_svg.py and gen_wildlife2_svg.py):  python tools/gen_base_pets_svg.py </dev/null
"""
import colorsys
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_wildlife_svg as g  # noqa: E402

ROOT, INK, write, part, eyes = g.ROOT, g.INK, g.write, g.part, g.eyes

# ---------------------------------------------------------------------------------------------
# Colour helpers
# ---------------------------------------------------------------------------------------------


def rgb(c):
    return tuple(int(c[i:i + 2], 16) / 255.0 for i in (1, 3, 5))


def hexc(r, g_, b):
    return "#%02X%02X%02X" % tuple(max(0, min(255, int(round(v * 255)))) for v in (r, g_, b))


def shift(c, hue=None, amount=0.0, sat=None, light=0.0, sat_mul=1.0):
    """Moves a colour's hue toward `hue` (degrees) by `amount`, saturation toward `sat`."""
    h, l, s = colorsys.rgb_to_hls(*rgb(c))
    if hue is not None:
        d = ((hue / 360.0 - h + 0.5) % 1.0) - 0.5
        h = (h + d * amount) % 1.0
    if sat is not None:
        s = s + (sat - s) * amount
    s = max(0.0, min(1.0, s * sat_mul))
    l = max(0.0, min(1.0, l + light))
    return hexc(*colorsys.hls_to_rgb(h, l, s))


def recolor(text, fn, keep=(INK, "#FFFFFF")):
    keep = {k.upper() for k in keep}
    return re.sub(r"#[0-9A-Fa-f]{6}", lambda m: m.group(0) if m.group(0).upper() in keep else fn(m.group(0).upper()), text)


def read(species, name):
    p = os.path.join(ROOT, species, "a", name + ".svg")
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8") as f:
        return f.read()


def sil_of(species, name):
    return re.search(r'<path id="sil" d="([^"]+)"', read(species, name), re.S).group(1)


def view_of(species, name):
    s = read(species, name)
    return (re.search(r'viewBox="([^"]+)"', s).group(1), re.search(r'data-pivot="([^"]+)"', s).group(1))


def inject(text, extra):
    """Adds shapes at the end of the first clipped shading group (they stay inside the silhouette)."""
    return text.replace("  </g>\n", extra + "  </g>\n", 1) if extra else text


def eye_spec(species):
    s = read(species, "eye_open")
    m = re.search(r'<ellipse cx="([-\d.]+)" cy="([-\d.]+)" rx="([-\d.]+)"', s)
    return float(m.group(1)), float(m.group(2)), float(m.group(3)) - 2.0


def mirror_y(d):
    return re.sub(r"(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)", lambda m: f"{m.group(1)},{-float(m.group(2)):g}", d)


# ---------------------------------------------------------------------------------------------
# Element language of the Spirit series
# ---------------------------------------------------------------------------------------------
EL = {
    "fire": dict(dark="#D9362B", mark="#FF8A2A", light="#FFC24A", glow="#FFE27A", eye="#3FC7BE", eyeLight="#8BE8DD", pupil="#123B3A"),
    "ice": dict(dark="#3C8FD8", mark="#7FD0F5", light="#B4ECFF", glow="#E2FAFF", eye="#F2B430", eyeLight="#FFE08A", pupil="#3A2408"),
    "water": dict(dark="#1F6FC0", mark="#3FA8E8", light="#7FE0F8", glow="#D2FCFF", eye="#F2A630", eyeLight="#FFD98A", pupil="#3A2008"),
    "earth": dict(dark="#4E8A2E", mark="#7DB64A", light="#F2B04E", glow="#FFF0B8", eye="#8BE05A", eyeLight="#D2FF9A", pupil="#1E3008"),
    "lightning": dict(dark="#2C7FB8", mark="#4FC8FF", light="#9AEBFF", glow="#F2FFFF", eye="#FFD23A", eyeLight="#FFF2A0", pupil="#3A2A00"),
    "poison": dict(dark="#5E2A8E", mark="#8E52C8", light="#B6F05A", glow="#EAFFB0", eye="#F2D23A", eyeLight="#FFF2A0", pupil="#2A1240"),
}


def mark(elem, x, y, s, ang=180.0):
    """One element marking (no outline), pointing along `ang` degrees (180 = toward the tail)."""
    e = EL[elem]
    t = f'transform="translate({x:g} {y:g}) rotate({ang:g})"'
    if elem == "fire":  # ember lick
        o = f"M {-s * 0.5:g},0 C 0,{-s * 0.55:g} {s * 1.1:g},{-s * 0.5:g} {s * 1.8:g},{-s * 0.1:g} C {s * 1.1:g},{s * 0.2:g} {s * 0.4:g},{s * 0.5:g} {-s * 0.5:g},0 Z"
        i = f"M {-s * 0.2:g},0 C {s * 0.2:g},{-s * 0.25:g} {s * 0.8:g},{-s * 0.25:g} {s * 1.2:g},{-s * 0.06:g} C {s * 0.8:g},{s * 0.1:g} {s * 0.3:g},{s * 0.25:g} {-s * 0.2:g},0 Z"
        return f'    <path {t} d="{o}" fill="{e["dark"]}"/>\n    <path {t} d="{i}" fill="{e["light"]}"/>\n'
    if elem == "ice":  # crystal streak with a twin spark
        o = f"M {-s * 0.4:g},0 L {s * 0.5:g},{-s * 0.32:g} L {s * 1.7:g},0 L {s * 0.5:g},{s * 0.32:g} Z"
        i = f"M {-s * 0.1:g},0 L {s * 0.5:g},{-s * 0.14:g} L {s * 1.2:g},0 L {s * 0.5:g},{s * 0.14:g} Z"
        return (f'    <path {t} d="{o}" fill="{e["dark"]}"/>\n    <path {t} d="{i}" fill="{e["light"]}"/>\n'
                f'    <path {t} d="M {s * 0.2:g},{-s * 0.62:g} L {s * 0.32:g},{-s * 0.42:g} L {s * 0.2:g},{-s * 0.3:g} L {s * 0.08:g},{-s * 0.42:g} Z" fill="{e["glow"]}"/>\n')
    if elem == "water":  # wave curl
        d = f"M {-s * 0.4:g},{s * 0.1:g} C {s * 0.1:g},{-s * 0.5:g} {s * 0.7:g},{-s * 0.5:g} {s * 0.9:g},{-s * 0.05:g} C {s * 1.1:g},{s * 0.35:g} {s * 1.6:g},{s * 0.3:g} {s * 1.9:g},{-s * 0.1:g}"
        return (f'    <path {t} d="{d}" fill="none" stroke="{e["dark"]}" stroke-width="{s * 0.36:g}" stroke-linecap="round"/>\n'
                f'    <path {t} d="{d}" fill="none" stroke="{e["light"]}" stroke-width="{s * 0.15:g}" stroke-linecap="round"/>\n')
    if elem == "earth":  # moss patch with an amber seam
        return (f'    <ellipse {t} cx="{s * 0.6:g}" cy="0" rx="{s * 0.95:g}" ry="{s * 0.42:g}" fill="{e["dark"]}"/>\n'
                f'    <ellipse {t} cx="{s * 0.4:g}" cy="{-s * 0.08:g}" rx="{s * 0.6:g}" ry="{s * 0.22:g}" fill="{e["mark"]}"/>\n'
                f'    <path {t} d="M {s * 1.0:g},{s * 0.08:g} L {s * 1.35:g},{-s * 0.12:g} L {s * 1.7:g},{s * 0.12:g} L {s * 2.0:g},{-s * 0.05:g}" fill="none" stroke="{e["light"]}" stroke-width="{s * 0.16:g}" stroke-linecap="round"/>\n')
    if elem == "lightning":  # zigzag bolt
        d = f"M {-s * 0.4:g},{-s * 0.2:g} L {s * 0.5:g},{s * 0.18:g} L {s * 0.7:g},{-s * 0.22:g} L {s * 1.8:g},{s * 0.2:g}"
        return (f'    <path {t} d="{d}" fill="none" stroke="{e["dark"]}" stroke-width="{s * 0.34:g}" stroke-linecap="round" stroke-linejoin="round"/>\n'
                f'    <path {t} d="{d}" fill="none" stroke="{e["light"]}" stroke-width="{s * 0.14:g}" stroke-linecap="round" stroke-linejoin="round"/>\n')
    # poison: toxic ring spot
    return (f'    <circle cx="{x:g}" cy="{y:g}" r="{s * 0.62:g}" fill="{e["dark"]}"/>\n'
            f'    <circle cx="{x:g}" cy="{y:g}" r="{s * 0.38:g}" fill="{e["light"]}"/>\n'
            f'    <circle cx="{x - s * 0.1:g}" cy="{y - s * 0.12:g}" r="{s * 0.14:g}" fill="{e["glow"]}"/>\n')


def marks(elem, pts, s, mirror=True, ang=180.0):
    out = ""
    for p in pts:
        x, y = p[0], p[1]
        a = p[2] if len(p) > 2 else ang
        out += mark(elem, x, y, s, a)
        if mirror and abs(y) > 0.5:
            out += mark(elem, x, -y, s, -a if elem != "poison" else a)
    return out


def crest(species, elem, bx, s=1.0, note=""):
    """Glowing element sigil on the brow (Spirit series signature). It flickers in game (crestMode 0)."""
    e = EL[elem]
    k = s
    if elem == "fire":
        shapes = (f'  <path d="M {bx + 8 * k:g},0 C {bx + 4 * k:g},{-8 * k:g} {bx - 10 * k:g},{-10 * k:g} {bx - 24 * k:g},{-4 * k:g} C {bx - 16 * k:g},{-1 * k:g} {bx - 16 * k:g},{1 * k:g} {bx - 24 * k:g},{4 * k:g} C {bx - 10 * k:g},{10 * k:g} {bx + 4 * k:g},{8 * k:g} {bx + 8 * k:g},0 Z" fill="{e["dark"]}"/>\n'
                  f'  <path d="M {bx + 5 * k:g},0 C {bx + 2 * k:g},{-5 * k:g} {bx - 6 * k:g},{-6 * k:g} {bx - 15 * k:g},{-2 * k:g} C {bx - 10 * k:g},0 {bx - 10 * k:g},0 {bx - 15 * k:g},{2 * k:g} C {bx - 6 * k:g},{6 * k:g} {bx + 2 * k:g},{5 * k:g} {bx + 5 * k:g},0 Z" fill="{e["light"]}"/>\n'
                  f'  <ellipse cx="{bx + 1 * k:g}" cy="0" rx="{3.2 * k:g}" ry="{2.4 * k:g}" fill="{e["glow"]}"/>\n')
    elif elem == "ice":
        shapes = (f'  <path d="M {bx + 9 * k:g},0 L {bx - 2 * k:g},{-7 * k:g} L {bx - 20 * k:g},0 L {bx - 2 * k:g},{7 * k:g} Z" fill="{e["dark"]}"/>\n'
                  f'  <path d="M {bx - 4 * k:g},{-5 * k:g} L {bx - 8 * k:g},{-13 * k:g} L {bx - 12 * k:g},{-5 * k:g} Z M {bx - 4 * k:g},{5 * k:g} L {bx - 8 * k:g},{13 * k:g} L {bx - 12 * k:g},{5 * k:g} Z" fill="{e["mark"]}"/>\n'
                  f'  <path d="M {bx + 5 * k:g},0 L {bx - 2 * k:g},{-3.5 * k:g} L {bx - 14 * k:g},0 L {bx - 2 * k:g},{3.5 * k:g} Z" fill="{e["glow"]}"/>\n')
    elif elem == "water":
        shapes = (f'  <path d="M {bx + 8 * k:g},0 C {bx + 8 * k:g},{-7 * k:g} {bx + 2 * k:g},{-10 * k:g} {bx - 6 * k:g},{-9 * k:g} C {bx - 14 * k:g},{-7 * k:g} {bx - 20 * k:g},{-3 * k:g} {bx - 26 * k:g},0 C {bx - 20 * k:g},{3 * k:g} {bx - 14 * k:g},{7 * k:g} {bx - 6 * k:g},{9 * k:g} C {bx + 2 * k:g},{10 * k:g} {bx + 8 * k:g},{7 * k:g} {bx + 8 * k:g},0 Z" fill="{e["dark"]}"/>\n'
                  f'  <path d="M {bx + 4 * k:g},{2 * k:g} C {bx + 2 * k:g},{-4 * k:g} {bx - 6 * k:g},{-5 * k:g} {bx - 10 * k:g},{-1 * k:g}" fill="none" stroke="{e["light"]}" stroke-width="{2.6 * k:g}" stroke-linecap="round"/>\n'
                  f'  <ellipse cx="{bx + 2 * k:g}" cy="{-3 * k:g}" rx="{2.4 * k:g}" ry="{1.8 * k:g}" fill="{e["glow"]}"/>\n')
    elif elem == "earth":
        shapes = (f'  <path d="M {bx - 14 * k:g},{-3 * k:g} C {bx - 22 * k:g},{-12 * k:g} {bx - 30 * k:g},{-10 * k:g} {bx - 32 * k:g},{-6 * k:g} C {bx - 26 * k:g},{-3 * k:g} {bx - 20 * k:g},{-2 * k:g} {bx - 14 * k:g},{-3 * k:g} Z M {bx - 14 * k:g},{3 * k:g} C {bx - 22 * k:g},{12 * k:g} {bx - 30 * k:g},{10 * k:g} {bx - 32 * k:g},{6 * k:g} C {bx - 26 * k:g},{3 * k:g} {bx - 20 * k:g},{2 * k:g} {bx - 14 * k:g},{3 * k:g} Z" fill="{e["mark"]}"/>\n'
                  f'  <path d="M {bx + 8 * k:g},0 L {bx + 2 * k:g},{-8 * k:g} L {bx - 10 * k:g},{-8 * k:g} L {bx - 16 * k:g},0 L {bx - 10 * k:g},{8 * k:g} L {bx + 2 * k:g},{8 * k:g} Z" fill="#B8641E"/>\n'
                  f'  <path d="M {bx + 4 * k:g},0 L {bx},{-5 * k:g} L {bx - 8 * k:g},{-5 * k:g} L {bx - 12 * k:g},0 L {bx - 8 * k:g},{5 * k:g} L {bx},{5 * k:g} Z" fill="{e["light"]}"/>\n'
                  f'  <ellipse cx="{bx - 2 * k:g}" cy="{-2 * k:g}" rx="{2.6 * k:g}" ry="{1.8 * k:g}" fill="{e["glow"]}"/>\n')
    elif elem == "lightning":
        shapes = (f'  <path d="M {bx + 2 * k:g},{-3 * k:g} L {bx - 12 * k:g},{-8 * k:g} L {bx - 14 * k:g},{-2 * k:g} L {bx - 32 * k:g},{-6 * k:g} L {bx - 20 * k:g},{4 * k:g} L {bx - 18 * k:g},{-1 * k:g} L {bx},{5 * k:g} Z" fill="{e["dark"]}"/>\n'
                  f'  <path d="M {bx},{-2 * k:g} L {bx - 11 * k:g},{-5 * k:g} L {bx - 13 * k:g},0 L {bx - 26 * k:g},{-3 * k:g} L {bx - 18 * k:g},{2 * k:g} L {bx - 17 * k:g},{-1 * k:g} L {bx - 2 * k:g},{3 * k:g} Z" fill="{e["light"]}"/>\n')
    else:  # poison: venom drop with a slit eye
        shapes = (f'  <path d="M {bx + 8 * k:g},0 C {bx + 8 * k:g},{-7 * k:g} {bx + 2 * k:g},{-9 * k:g} {bx - 4 * k:g},{-8 * k:g} C {bx - 12 * k:g},{-6 * k:g} {bx - 20 * k:g},{-2 * k:g} {bx - 24 * k:g},0 C {bx - 20 * k:g},{2 * k:g} {bx - 12 * k:g},{6 * k:g} {bx - 4 * k:g},{8 * k:g} C {bx + 2 * k:g},{9 * k:g} {bx + 8 * k:g},{7 * k:g} {bx + 8 * k:g},0 Z" fill="{e["dark"]}"/>\n'
                  f'  <ellipse cx="{bx:g}" cy="0" rx="{5 * k:g}" ry="{4.4 * k:g}" fill="{e["light"]}"/>\n'
                  f'  <ellipse cx="{bx + 0.5 * k:g}" cy="0" rx="{1.2 * k:g}" ry="{3.4 * k:g}" fill="#2A1240"/>\n')
    pad = 36 * k
    write(species, "crest",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{bx - pad:g} {-16 * k:g} {pad + 12 * k:g} {32 * k:g}" data-units="4" data-pivot="{bx:g} 0">\n'
          f'  <!-- {note} glowing {elem} sigil on the brow (Spirit series signature). Flickers. -->\n{shapes}</svg>\n')


def spirit_eyes(species, cx, cy, r, elem, note):
    e = EL[elem]
    eyes(species, cx, cy, e["eye"], e["eyeLight"], e["pupil"], r=r, note=note)


def spirit_clone(src, dst, elem, fn, inj=None, after=None, replace=None, skip=(), note="", rename=None):
    """Spirit form of an existing wild rig: element coat (fn), markings (inj), new eyes."""
    sdir = os.path.join(ROOT, src, "a")
    for f in sorted(os.listdir(sdir)):
        if not f.endswith(".svg"):
            continue
        name = f[:-4]
        if name.startswith("eye_") or name in skip:
            continue
        s = recolor(read(src, name), fn)
        if rename:
            s = s.replace(rename[0], rename[1], 1)
        if replace and name in replace:
            for a, b in replace[name]:
                s = s.replace(a, b)
        if inj and name in inj:
            s = inject(s, inj[name])
        if after and name in after:
            s = s.replace("</svg>\n", after[name] + "</svg>\n")
        write(dst, name, s)
    cx, cy, r = eye_spec(src)
    spirit_eyes(dst, cx, cy, r, elem, note)


# ---------------------------------------------------------------------------------------------
# Small shape helpers
# ---------------------------------------------------------------------------------------------


def ell(cx, cy, rx, ry, fill, extra=""):
    return f'    <ellipse cx="{cx:g}" cy="{cy:g}" rx="{rx:g}" ry="{ry:g}" fill="{fill}"{extra}/>\n'


def both(cx, cy, rx, ry, fill, extra=""):
    return ell(cx, cy, rx, ry, fill, extra) + ell(cx, -cy, rx, ry, fill, extra)


def stroke(d, color, w, extra=""):
    return f'    <path d="{d}" fill="none" stroke="{color}" stroke-width="{w:g}" stroke-linecap="round"{extra}/>\n'


def legs(spec, color, width=7, ink=12):
    d = ""
    for (a, k, f) in spec:
        for sgn in (-1, 1):
            d += f"M {a[0]},{a[1] * sgn} L {k[0]},{k[1] * sgn} L {f[0]},{f[1] * sgn} "
    return (f'  <path d="{d}" fill="none" stroke="{INK}" stroke-width="{ink}" stroke-linecap="round" stroke-linejoin="round"/>\n'
            f'  <path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"/>\n')


def part_under(view, pivot, comment, under, sil, base, shading, outline=13, after=""):
    s = part(view, pivot, comment, sil, base, shading, outline, after)
    return s.replace("  </defs>\n", "  </defs>\n" + under, 1)


def claw_paw(species, base, claw, note, k=1.0, toes=3, length=10):
    ys = (-9, 0, 9) if toes == 3 else (-10, -3.5, 3.5, 10)
    write(species, "paw", part(f"{-30 * k:.0f} {-26 * k:.0f} {66 * k:.0f} {52 * k:.0f}", "0 0", note,
                               f"M {-18 * k:g},0 C {-18 * k:g},{-14 * k:g} {-6 * k:g},{-17 * k:g} {5 * k:g},{-16 * k:g} C {13 * k:g},{-17 * k:g} {20 * k:g},{-13 * k:g} {22 * k:g},{-7 * k:g} "
                               f"C {25 * k:g},{-3 * k:g} {25 * k:g},{3 * k:g} {22 * k:g},{7 * k:g} C {20 * k:g},{13 * k:g} {13 * k:g},{17 * k:g} {5 * k:g},{16 * k:g} C {-6 * k:g},{17 * k:g} {-18 * k:g},{14 * k:g} {-18 * k:g},0 Z",
                               base, f'    <ellipse cx="{-4 * k:g}" cy="{-5 * k:g}" rx="{9 * k:g}" ry="{4 * k:g}" fill="#FFFFFF" opacity="0.16"/>\n',
                               outline=9,
                               after="".join(f'  <path d="M {20 * k:g},{y * k:g} L {(20 + length) * k:g},{y * 1.25 * k:g}" stroke="{INK}" stroke-width="6" stroke-linecap="round"/>\n'
                                             f'  <path d="M {20 * k:g},{y * k:g} L {(19 + length) * k:g},{y * 1.25 * k:g}" stroke="{claw}" stroke-width="3" stroke-linecap="round"/>\n'
                                             for y in ys)))


def stump_foot(species, base, nail, note, k=1.0, nails=3):
    """Round elephant / rhino foot with pale toenails along the front."""
    ys = (-10, 0, 10) if nails == 3 else (-12, -4, 4, 12)
    nails_svg = "".join(f'  <path d="M {14 * k:g},{(y - 4) * k:g} C {21 * k:g},{(y - 3) * k:g} {21 * k:g},{(y + 3) * k:g} {14 * k:g},{(y + 4) * k:g} Z" fill="{nail}" stroke="{INK}" stroke-width="3"/>\n' for y in ys)
    write(species, "paw", part(f"{-28 * k:.0f} {-28 * k:.0f} {56 * k:.0f} {56 * k:.0f}", "0 0", note,
                               f"M {-20 * k:g},0 C {-20 * k:g},{-14 * k:g} {-10 * k:g},{-22 * k:g} {2 * k:g},{-22 * k:g} C {14 * k:g},{-22 * k:g} {22 * k:g},{-12 * k:g} {22 * k:g},0 "
                               f"C {22 * k:g},{12 * k:g} {14 * k:g},{22 * k:g} {2 * k:g},{22 * k:g} C {-10 * k:g},{22 * k:g} {-20 * k:g},{14 * k:g} {-20 * k:g},0 Z",
                               base, f'    <ellipse cx="{-5 * k:g}" cy="{-6 * k:g}" rx="{10 * k:g}" ry="{5 * k:g}" fill="#FFFFFF" opacity="0.15"/>\n',
                               outline=9, after=nails_svg))


def arm(angle, length, w0, bend, tip=3.0, steps=14):
    """Tapered curling tentacle from the origin as a closed path (octopus)."""
    a = math.radians(angle)
    ca, sa = math.cos(a), math.sin(a)
    left, right, centre = [], [], []
    for i in range(steps + 1):
        t = i / steps
        lx, ly = t * length, bend * length * t * t * 0.45
        dx, dy = length, bend * length * t * 0.9
        n = math.hypot(dx, dy)
        nx, ny = -dy / n, dx / n
        w = w0 * (1 - t) + tip * t
        px, py = lx * ca - ly * sa, lx * sa + ly * ca
        qx, qy = nx * ca - ny * sa, nx * sa + ny * ca
        left.append((px + qx * w * 0.5, py + qy * w * 0.5))
        right.append((px - qx * w * 0.5, py - qy * w * 0.5))
        centre.append((px, py, qx, qy, w))
    pts = left + right[::-1]
    d = "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"
    return d, centre


# =============================================================================================
# New species (natural + Spirit palettes)
# =============================================================================================


def elephant(dst, P, elem=None):
    sp = elem is not None
    wrinkles = "".join(stroke(f"M {x},-54 Q {x - 7},-32 {x - 2},-14", P["deep"], 3) + stroke(f"M {x},54 Q {x - 7},32 {x - 2},14", P["deep"], 3)
                       for x in (-14, -44, -74, -104, -128))
    body_marks = marks(elem, [(-30, -30), (-70, -34), (-110, -26)], 14) + marks(elem, [(-50, 0, 180), (-96, 0, 180)], 12, mirror=False) if sp else ""
    write(dst, "body", part("-160 -74 200 148", "0 0", "ELYMON Elephant - huge round body, wrinkled grey skin.",
        "M 34,0 C 34,-38 12,-60 -36,-64 C -96,-68 -144,-48 -150,0 C -144,48 -96,68 -36,64 C 12,60 34,38 34,0 Z", P["base"],
        both(-56, -54, 98, 14, P["shade"]) + both(-60, -64, 90, 7, P["deep"]) + ell(-62, 0, 80, 20, P["light"]) + wrinkles
        + ell(24, 0, 14, 40, P["deep"], ' opacity="0.35"') + body_marks))
    rings = "".join(stroke(f"M {x},-10 Q {x - 3},1 {x},12", P["deep"], 2.5) for x in range(96, 152, 9))
    head_marks = (marks(elem, [(24, -24, 200)], 10) if sp else "")
    tusk = "".join(f'  <path d="M 80,{s * 16} C 96,{s * 24} 112,{s * 31} 126,{s * 27} C 120,{s * 22} 104,{s * 18} 86,{s * 11} Z" fill="{P["tusk"]}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n'
                   for s in (-1, 1))
    if sp:
        tusk += "".join(f'  <path d="M 112,{s * 28} C 118,{s * 29} 122,{s * 28} 125,{s * 27}" fill="none" stroke="{EL[elem]["glow"]}" stroke-width="3" stroke-linecap="round"/>\n' for s in (-1, 1))
    write(dst, "head", part("-14 -58 180 116", "8 0", "Elephant - domed head, wrinkled trunk reaching forward, ivory tusks.",
        "M -8,0 C -8,-34 12,-50 40,-50 C 66,-50 82,-34 86,-14 C 104,-12 124,-11 142,-10 C 154,-9 160,-4 160,2 "
        "C 160,9 152,14 142,12 C 124,11 104,12 86,14 C 82,34 66,50 40,50 C 12,50 -8,34 -8,0 Z", P["base"],
        both(36, -46, 46, 13, P["shade"]) + ell(34, 0, 32, 24, P["light"]) + ell(70, 0, 18, 30, P["shade"], ' opacity="0.5"') + rings
        + ell(156, 2, 4, 7, P["deep"]) + head_marks, outline=12, after=tusk))
    ear_glow = (stroke("M 18,-40 C 6,-58 -14,-70 -34,-70", EL[elem]["light"], 3) + stroke("M 6,-36 C -10,-48 -30,-54 -44,-52", EL[elem]["light"], 2.5)) if sp else ""
    write(dst, "ear", part("-64 -118 108 96", "30 -38", "Elephant - huge fan ear (flaps back when running).",
        "M 34,-34 C 40,-62 28,-98 -2,-106 C -30,-112 -58,-92 -56,-64 C -54,-46 -34,-36 -8,-31 C 10,-28 28,-28 34,-34 Z", P["base"],
        ell(-8, -68, 32, 28, P["skin"]) + stroke("M 26,-40 C 10,-60 -10,-80 -36,-84", P["deep"], 2.5)
        + stroke("M 20,-36 C 0,-46 -24,-52 -46,-50", P["deep"], 2.5) + ear_glow
        + f'    <path d="M 40,-110 C 0,-118 -52,-100 -62,-60 L -70,-60 L -70,-120 L 40,-120 Z" fill="{P["shade"]}"/>\n', outline=10))
    write(dst, "tail", part("-238 -16 100 32", "-146 0", "Elephant - thin rope tail with a dark tuft.",
        "M -144,-4 C -170,-5 -196,-5 -212,-3 L -226,-8 C -233,-4 -233,4 -226,8 L -212,3 C -196,5 -170,5 -144,4 Z", P["base"],
        f'    <path d="M -210,-12 L -240,-12 L -240,12 L -210,12 Z" fill="{P["deep"]}"/>\n', outline=7))
    stump_foot(dst, P["shade"], P["tusk"] if not sp else EL[elem]["glow"], "Elephant - round foot, pale toenails.", 1.1, 4)
    if sp:
        spirit_eyes(dst, 48, -28, 7.5, elem, "Elephant spirit -")
        crest(dst, elem, 30, 1.2, "Elephant -")
    else:
        eyes(dst, 48, -28, "#4A3220", "#8A6440", "#140C06", r=7.5, note="Elephant -")


def rhino(dst, P, elem=None):
    sp = elem is not None
    folds = (stroke("M -6,-58 C -20,-30 -20,30 -6,58", P["deep"], 4) + stroke("M -104,-56 C -118,-28 -118,28 -104,56", P["deep"], 4)
             + stroke("M 18,-44 C 10,-24 10,24 18,44", P["deep"], 2.5))
    dots = "".join(ell(x, y, 3, 2.4, P["shade"]) for x in range(-130, 20, 22) for y in (-40, -20, 20, 40))
    glow = ""
    if sp:
        e = EL[elem]
        glow = (stroke("M -6,-58 C -20,-30 -20,30 -6,58", e["light"], 1.8) + stroke("M -104,-56 C -118,-28 -118,28 -104,56", e["light"], 1.8)
                + marks(elem, [(-40, -34), (-80, -30), (-136, -20)], 13) + marks(elem, [(-60, 0), (-120, 0)], 12, mirror=False))
    write(dst, "body", part("-162 -68 204 136", "0 0", "ELYMON Rhinoceros - massive barrel body with armour-like skin folds.",
        "M 36,0 C 36,-34 18,-54 -14,-58 C -64,-62 -122,-54 -144,-34 C -152,-24 -154,-12 -154,0 C -154,12 -152,24 -144,34 "
        "C -122,54 -64,62 -14,58 C 18,54 36,34 36,0 Z", P["base"],
        both(-60, -50, 100, 13, P["shade"]) + both(-60, -60, 92, 6, P["deep"]) + ell(-60, 0, 86, 18, P["light"]) + dots + folds
        + ell(26, 0, 12, 36, P["deep"], ' opacity="0.35"') + glow))
    horn_fill = P["horn"]
    horns = (f'  <path d="M 110,-10 C 128,-9 150,-4 168,0 C 150,4 128,9 110,10 Z" fill="{horn_fill}" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/>\n'
             f'  <path d="M 80,-8 C 90,-6 102,-3 112,0 C 102,3 90,6 80,8 Z" fill="{horn_fill}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>\n')
    if sp:
        horns += f'  <path d="M 130,-3 C 144,-2 156,-1 164,0 C 156,1 144,2 130,3 Z" fill="{EL[elem]["glow"]}"/>\n'
    write(dst, "head", part("-14 -48 186 96", "6 0", "Rhinoceros - long heavy wedge head, two horns on the nose.",
        "M 132,0 C 132,-12 124,-20 112,-22 C 94,-26 74,-32 52,-36 C 24,-40 -6,-28 -6,0 C -6,28 24,40 52,36 C 74,32 94,26 112,22 "
        "C 124,20 132,12 132,0 Z", P["base"],
        both(50, -32, 54, 10, P["shade"]) + ell(60, 0, 50, 14, P["light"]) + stroke("M 30,-30 C 40,-20 40,20 30,30", P["deep"], 3)
        + both(118, -14, 8, 5, P["deep"]) + (marks(elem, [(30, -18, 200)], 9) if sp else ""), outline=12, after=horns))
    write(dst, "ear", part("-14 -74 50 56", "20 -30", "Rhinoceros - tubular ear with a bristle rim.",
        "M 26,-28 C 22,-42 14,-58 4,-66 C -4,-68 -8,-60 -6,-50 C -2,-40 6,-30 16,-24 C 22,-22 28,-24 26,-28 Z", P["base"],
        stroke("M 18,-30 C 12,-40 6,-50 0,-58", P["deep"], 3) + ell(4, -60, 8, 6, P["shade"]), outline=8))
    write(dst, "tail", part("-216 -14 72 28", "-150 0", "Rhinoceros - short tail with a bristle tuft.",
        "M -150,-5 L -194,-3 L -204,-8 C -212,-4 -212,4 -204,8 L -194,3 L -150,5 Z", P["base"],
        f'    <path d="M -192,-12 L -214,-12 L -214,12 L -192,12 Z" fill="{P["deep"]}"/>\n', outline=7))
    stump_foot(dst, P["shade"], P["horn"], "Rhinoceros - three-toed stumpy foot.", 1.05, 3)
    if sp:
        spirit_eyes(dst, 56, -30, 6.5, elem, "Rhino spirit -")
        crest(dst, elem, 34, 1.1, "Rhino -")
    else:
        eyes(dst, 56, -30, "#3A2818", "#7A5A38", "#100804", r=6.5, note="Rhinoceros -")


def armadillo(dst, P, elem=None):
    sp = elem is not None
    bands = "".join(stroke(f"M {x},-54 Q {x - 8},0 {x},54", P["deep"], 4) for x in (-6, -22, -38, -54, -70, -86))
    scutes = "".join(ell(x - 8, y, 3.2, 2.6, P["light"]) for x in (-14, -30, -46, -62, -78) for y in (-34, -16, 0, 16, 34))
    seams = ""
    if sp:
        e = EL[elem]
        seams = "".join(stroke(f"M {x},-54 Q {x - 8},0 {x},54", e["light"], 1.6) for x in (-6, -22, -38, -54, -70, -86))
        seams += "".join(mark(elem, x, y * s, 8, 90 * s) for x in (-30, -62) for y in (44,) for s in (-1, 1))
    write(dst, "body", part("-124 -60 164 120", "0 0", "ELYMON Armadillo - banded armour shell over a small body.",
        "M 32,0 C 32,-30 16,-48 -10,-50 C -50,-52 -94,-44 -110,-24 C -116,-14 -118,-6 -118,0 C -118,6 -116,14 -110,24 "
        "C -94,44 -50,52 -10,50 C 16,48 32,30 32,0 Z", P["base"],
        both(-40, -46, 84, 10, P["shade"]) + ell(-40, 0, 70, 22, P["light"], ' opacity="0.55"') + ell(14, 0, 16, 40, P["shade"])
        + ell(-102, 0, 14, 36, P["shade"]) + bands + scutes + seams, outline=12))
    write(dst, "head", part("-12 -38 132 76", "6 0", "Armadillo - small armoured head, long pointed snout.",
        "M 112,0 C 112,-6 106,-9 98,-10 C 80,-14 58,-26 32,-30 C 10,-32 -6,-20 -6,0 C -6,20 10,32 32,30 C 58,26 80,14 98,10 "
        "C 106,9 112,6 112,0 Z", P["skin"],
        ell(34, 0, 28, 20, P["base"]) + stroke("M 22,-16 L 46,-12 M 22,16 L 46,12 M 26,0 L 52,0", P["deep"], 2.5)
        + both(70, -10, 26, 5, P["shade"]) + (mark(elem, 36, 0, 8, 180) if sp else ""), outline=10,
        after=f'  <ellipse cx="111" cy="0" rx="4" ry="5" fill="#8A5A50"/>\n'))
    write(dst, "ear", part("-8 -64 44 48", "22 -22", "Armadillo - upright oval ear, pink inside.",
        "M 28,-24 C 30,-38 24,-54 14,-58 C 6,-60 2,-52 4,-42 C 6,-32 12,-24 20,-20 C 24,-18 28,-20 28,-24 Z", P["skin"],
        ell(16, -40, 6, 12, "#E2A898"), outline=8))
    rings = "".join(stroke(f"M {x},-12 L {x},12", P["deep"], 3) for x in range(-124, -196, -12))
    tail_glow = "".join(stroke(f"M {x - 2},-10 L {x - 2},10", EL[elem]["light"], 1.4) for x in range(-124, -196, -12)) if sp else ""
    write(dst, "tail", part("-214 -16 108 32", "-112 0", "Armadillo - thick armoured tail with rings.",
        "M -112,-11 C -140,-10 -170,-7 -196,-3 C -204,-2 -206,0 -206,0 C -206,0 -204,2 -196,3 C -170,7 -140,10 -112,11 Z", P["base"],
        ell(-150, -6, 40, 3, P["light"]) + rings + tail_glow, outline=8))
    claw_paw(dst, P["skin"], "#F2E6D2", "Armadillo - digging paw with long claws.", 0.9, 4, 13)
    if sp:
        spirit_eyes(dst, 54, -16, 5.5, elem, "Armadillo spirit -")
        crest(dst, elem, 28, 0.9, "Armadillo -")
    else:
        eyes(dst, 54, -16, "#1E140E", "#4E3A2A", "#060402", r=5.5, note="Armadillo -")


def raptor(dst, P, kind, elem=None):
    """Golden eagle (kind='eagle') or peregrine falcon (kind='falcon'): body, head, folded wings, tail."""
    sp = elem is not None
    eagle = kind == "eagle"
    if eagle:
        body = ("M 40,0 C 40,-24 24,-40 0,-42 C -40,-44 -84,-34 -104,-16 C -110,-10 -112,-4 -112,0 C -112,4 -110,10 -104,16 "
                "C -84,34 -40,44 0,42 C 24,40 40,24 40,0 Z")
        view = "-120 -52 170 104"
    else:
        body = ("M 36,0 C 36,-20 22,-32 0,-34 C -34,-36 -72,-28 -94,-14 C -100,-8 -102,-4 -102,0 C -102,4 -100,8 -94,14 "
                "C -72,28 -34,36 0,34 C 22,32 36,20 36,0 Z")
        view = "-110 -44 152 88"
    scallops = "".join(stroke(f"M {x},{y - 7} Q {x - 7},{y} {x},{y + 7}", P["deep"], 2.5) for x in range(-80, 10, 16) for y in (-18, 0, 18))
    bars = "" if eagle else "".join(stroke(f"M {x},-26 Q {x - 6},0 {x},26", P["deep"], 3) for x in range(-84, 0, 14))
    bmarks = (marks(elem, [(-30, -18), (-66, -14)], 12) + marks(elem, [(-46, 0), (-86, 0)], 11, mirror=False)) if sp else ""
    write(dst, "body", part(view, "0 0", f"ELYMON {'Golden Eagle' if eagle else 'Peregrine Falcon'} - streamlined feathered body.",
        body, P["base"],
        both(-40, -34 if eagle else -28, 80, 10, P["shade"]) + ell(-40, 0, 60, 16, P["light"], ' opacity="0.6"') + scallops + bars
        + (ell(16, 0, 26, 30, P["gold"]) if eagle else ell(20, 0, 18, 26, P["light"])) + bmarks, outline=12))
    if eagle:
        hs = "M 84,0 C 84,-20 70,-34 48,-34 C 24,-34 6,-22 6,0 C 6,22 24,34 48,34 C 70,34 84,20 84,0 Z"
        shading = ell(36, 0, 32, 26, P["gold"]) + both(50, -30, 34, 8, P["shade"]) + ell(30, 0, 14, 10, P["light"], ' opacity="0.5"')
        beak = ('  <path d="M 78,-11 C 96,-10 110,-4 118,3 C 110,6 98,9 78,11 Z" fill="#4A4440" stroke="#2B1D1A" stroke-width="5" stroke-linejoin="round"/>\n'
                '  <path d="M 104,-3 C 112,-1 116,1 118,3 C 112,4 108,4 104,3 Z" fill="#2A2420"/>\n'
                f'  <path d="M 74,-12 C 84,-12 90,-6 90,0 C 90,6 84,12 74,12 Z" fill="{P["cere"]}" stroke="#2B1D1A" stroke-width="4"/>\n')
        hv, hp, ex, ey, er = "-6 -40 130 80", "14 0", 58, -18, 7.5
    else:
        hs = "M 70,0 C 70,-16 58,-28 40,-28 C 20,-28 6,-18 6,0 C 6,18 20,28 40,28 C 58,28 70,18 70,0 Z"
        shading = (ell(34, 0, 30, 24, P["cap"]) + both(54, -20, 14, 10, P["cheek"])
                   + f'    <path d="M 48,-28 C 52,-18 52,-12 46,-6 L 42,-8 C 46,-14 46,-20 42,-28 Z M 48,28 C 52,18 52,12 46,6 L 42,8 C 46,14 46,20 42,28 Z" fill="{P["cap"]}"/>\n')
        beak = ('  <path d="M 64,-7 C 76,-6 84,-2 88,2 C 82,5 74,7 64,7 Z" fill="#3E4048" stroke="#2B1D1A" stroke-width="4.5" stroke-linejoin="round"/>\n'
                f'  <path d="M 62,-8 C 68,-8 72,-4 72,0 C 72,4 68,8 62,8 Z" fill="{P["cere"]}" stroke="#2B1D1A" stroke-width="3.5"/>\n')
        hv, hp, ex, ey, er = "-4 -34 100 68", "12 0", 46, -14, 6.5
    if sp:
        shading += mark(elem, 30, 0, 9, 180)
    write(dst, "head", part(hv, hp, f"{'Golden Eagle - golden nape, heavy hooked bill' if eagle else 'Falcon - dark hood, white cheeks, moustache stripe, small hooked bill'}.",
        hs, P["base"] if eagle else P["base"], shading, outline=11, after=beak))
    if eagle:
        wsil = ("M 2,-40 C -20,-60 -70,-72 -120,-70 L -150,-80 L -146,-70 L -168,-74 L -158,-62 L -176,-60 L -156,-50 "
                "C -120,-40 -70,-34 -30,-30 C -12,-30 6,-34 2,-40 Z")
        wv, wp = "-182 -88 192 66", "-4 -38"
    else:
        wsil = ("M 4,-30 C -18,-50 -80,-62 -166,-66 C -150,-56 -120,-44 -90,-36 C -60,-28 -30,-24 -10,-24 C -2,-24 6,-26 4,-30 Z")
        wv, wp = "-172 -74 182 56", "-2 -30"
    wshade = (f'    <path d="M 20,-90 C -40,-86 -100,-84 -190,-76 L -190,-58 C -100,-62 -40,-62 20,-60 Z" fill="{P["light"]}" opacity="0.5"/>\n'
              f'    <path d="M -96,-100 Q -110,-60 -96,-20 L -200,-20 L -200,-100 Z" fill="{P["deep"]}"/>\n')
    wshade += "".join(stroke(f"M {x},-60 Q {x - 10},-50 {x - 4},-38", P["deep"], 2.5) for x in range(-20, -96, -16))
    if sp:
        e = EL[elem]
        wshade += mark(elem, -60, -48, 13, 180) + stroke("M -100,-62 C -120,-64 -140,-66 -160,-66", e["light"], 2.4)
    write(dst, "wing", part(wv, wp, f"{'Golden Eagle - broad folded wing, fingered primaries' if eagle else 'Falcon - long pointed wing'}.",
        wsil, P["base"], wshade, outline=11))
    if eagle:
        tsil = "M -104,-12 C -130,-22 -152,-28 -168,-24 C -172,-10 -172,10 -168,24 C -152,28 -130,22 -104,12 Z"
        tv, tp = "-178 -34 82 68", "-104 0"
    else:
        tsil = "M -96,-9 L -150,-12 C -155,-6 -155,6 -150,12 L -96,9 Z"
        tv, tp = "-162 -22 72 44", "-96 0"
    tb = "".join(stroke(f"M {x},-26 L {x},26", P["deep"], 3) for x in range(-118, -170, -12))
    if sp:
        tb += stroke("M -112,0 L -160,0", EL[elem]["light"], 2.2)
    write(dst, "tail", part(tv, tp, f"{'Golden Eagle - broad fan tail' if eagle else 'Falcon - narrow barred tail'}.", tsil, P["shade"], tb, outline=9))
    if sp:
        spirit_eyes(dst, ex, ey, er, elem, "Raptor spirit -")
        crest(dst, elem, 26 if eagle else 24, 1.0 if eagle else 0.85, "Raptor -")
    else:
        eyes(dst, ex, ey, P["iris"], "#F0C060", "#140A04", r=er, note=f"{kind.capitalize()} -")


def eel(dst, P, elem=None):
    sp = elem is not None
    rows = ""
    if sp:
        e = EL[elem]
        rows = "".join(mark(elem, x, -12, 9, 180) + mark(elem, x, 12, 9, 180) for x in (-20, -60, -100))
    write(dst, "body", part("-132 -34 172 68", "0 0", "ELYMON Electric Eel - long smooth body (the tail continues it).",
        "M 34,0 C 34,-14 26,-22 12,-24 C -30,-26 -80,-24 -124,-20 L -124,20 C -80,24 -30,26 12,24 C 26,22 34,14 34,0 Z", P["base"],
        both(-44, -22, 90, 6, P["belly"]) + ell(-44, 0, 86, 8, P["deep"]) + ell(-40, -4, 70, 3, P["light"], ' opacity="0.6"') + rows, outline=11))
    write(dst, "head", part("8 -30 100 60", "24 0", "Electric Eel - flat broad head, small eyes, wide mouth.",
        "M 98,0 C 98,-12 90,-22 74,-24 C 54,-26 32,-22 22,-14 C 16,-8 16,8 22,14 C 32,22 54,26 74,24 C 90,22 98,12 98,0 Z", P["base"],
        both(60, -20, 34, 5, P["belly"]) + ell(56, 0, 30, 8, P["deep"]) + (mark(elem, 46, 0, 8, 180) if sp else ""), outline=10,
        after=(f'  <path d="M 96,-6 C 88,-12 78,-14 66,-14 M 96,6 C 88,12 78,14 66,14" fill="none" stroke="{INK}" stroke-width="3"/>\n'
               f'  <ellipse cx="94" cy="-4" rx="1.6" ry="1.4" fill="{INK}"/>\n  <ellipse cx="94" cy="4" rx="1.6" ry="1.4" fill="{INK}"/>\n')))
    tail_rows = ""
    if sp:
        tail_rows = "".join(mark(elem, x, -8, 8, 180) + mark(elem, x, 8, 8, 180) for x in (-150, -190, -230, -270))
    write(dst, "tail", part("-336 -30 228 60", "-116 0", "Electric Eel - long tapering tail with a rippling fin.",
        "M -114,-20 C -170,-18 -240,-12 -300,-6 C -318,-4 -326,-2 -326,0 C -326,2 -318,4 -300,6 C -240,12 -170,18 -114,20 Z", P["base"],
        both(-200, -14, 100, 4, P["belly"]) + ell(-200, 0, 110, 6, P["deep"]) + tail_rows
        + stroke("M -130,0 C -180,4 -240,-4 -310,0", P["fin"], 3), outline=9))
    if sp:
        spirit_eyes(dst, 78, -14, 4.5, elem, "Eel spirit -")
        crest(dst, elem, 54, 0.8, "Eel -")
    else:
        eyes(dst, 78, -14, "#C88A2A", "#F0C060", "#140A04", r=4.5, note="Electric Eel -")


def octopus(dst, P, elem=None):
    sp = elem is not None
    arms = [(30, 120, 46, 0.5), (-30, 120, 46, -0.5), (72, 128, 46, 0.7), (-72, 128, 46, -0.7), (118, 120, 42, 0.8), (-118, 120, 42, -0.8)]
    paths, suckers = [], ""
    for ang, ln, w, b in arms:
        d, c = arm(ang, ln, w, b, tip=9.0)
        paths.append(d)
        for i in range(3, 13, 2):
            px, py, qx, qy, ww = c[i]
            side = 1 if b > 0 else -1
            suckers += f'    <circle cx="{px + qx * ww * 0.2 * side:.1f}" cy="{py + qy * ww * 0.2 * side:.1f}" r="{max(1.6, ww * 0.16):.1f}" fill="{P["sucker"]}"/>\n'
    # SvgLite fills one contour per <path>: each arm is its own inked path (drawn under the mantle/head part).
    arm_svg = "".join(f'  <path d="{d}" fill="{P["base"]}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n' for d in paths)
    for ang, ln, w, b in arms:
        hi, _c = arm(ang, ln * 0.92, w * 0.42, b)
        arm_svg += f'  <path d="{hi}" fill="{P["light"]}" opacity="0.55"/>\n'
    sil = "M 30,0 C 30,-20 18,-32 0,-32 C -18,-32 -30,-20 -30,0 C -30,20 -18,32 0,32 C 18,32 30,20 30,0 Z"
    write(dst, "body", part("-140 -150 260 300", "0 0", "ELYMON Octopus - six splayed arms with suckers (the mantle is the head part).",
        sil, P["base"], ell(0, 0, 40, 40, P["shade"]), outline=10, after=arm_svg + suckers))
    ring = ""
    if sp:
        e = EL[elem]
        ring = (stroke("M -60,-20 C -40,-34 -10,-36 14,-26", e["mark"], 4.5) + stroke("M -60,20 C -40,34 -10,36 14,26", e["mark"], 4.5)
                + stroke("M -64,0 C -44,-6 -24,-6 -4,0", e["light"], 3) + ell(-36, -12, 5, 4, e["glow"]) + ell(-36, 12, 5, 4, e["glow"]))
    write(dst, "head", part("-94 -50 146 100", "0 0", "Octopus - big soft mantle, eyes at the front.",
        "M 44,0 C 44,-26 30,-40 4,-42 C -30,-44 -70,-30 -82,-10 C -86,-4 -86,4 -82,10 C -70,30 -30,44 4,42 C 30,40 44,26 44,0 Z", P["base"],
        both(-14, -34, 60, 12, P["shade"]) + ell(-24, 0, 50, 16, P["light"]) + ell(-30, -6, 22, 6, "#FFFFFF", ' opacity="0.25"')
        + "".join(ell(x, y, 3, 2.4, P["deep"]) for x, y in [(-50, -14), (-40, 18), (-60, 4), (-20, -24), (-10, 22)]) + ring, outline=11))
    t1 = "M -50,-12 C -90,-18 -140,-22 -190,-16 C -198,-14 -200,-9 -196,-6 C -150,-7 -100,-4 -50,-2 Z"
    t2 = "M -50,2 C -100,4 -150,7 -196,6 C -200,9 -198,14 -190,16 C -140,22 -90,18 -50,12 Z"
    ts = "".join(f'  <path d="{d}" fill="{P["base"]}" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/>\n' for d in (t1, t2))
    ts += "".join(f'  <circle cx="{x}" cy="{s * 9}" r="2.4" fill="{P["sucker"]}"/>\n' for x in range(-70, -186, -18) for s in (-1, 1))
    write(dst, "tail", part("-204 -26 160 52", "-50 0", "Octopus - two trailing arms.",
        "M -44,0 C -44,-10 -52,-14 -60,-14 C -68,-14 -72,-8 -72,0 C -72,8 -68,14 -60,14 C -52,14 -44,10 -44,0 Z", P["base"], "", outline=7, after=ts))
    if sp:
        spirit_eyes(dst, 28, -22, 8.5, elem, "Octopus spirit -")
        crest(dst, elem, 10, 1.0, "Octopus -")
    else:
        eyes(dst, 28, -22, "#E8C23A", "#FFF0A0", "#1A1206", r=8.5, note="Octopus -")


def dart_frog(dst, P, elem=None):
    sp = elem is not None
    spots = [(-10, -18, 6), (-34, -24, 7), (-52, -10, 6), (-30, 2, 8), (-56, 16, 6), (-14, 20, 7), (-42, 28, 5), (6, -2, 5)]
    if sp:
        e = EL[elem]
        spot_svg = "".join(ell(x, y, r, r * 0.9, P["spot"]) + ell(x, y, r * 0.55, r * 0.5, e["light"]) for x, y, r in spots)
    else:
        spot_svg = "".join(ell(x, y, r, r * 0.85, P["spot"]) for x, y, r in spots)
    write(dst, "body", part("-86 -46 120 92", "0 0", "ELYMON Poison Dart Frog - small glossy body with dark spots.",
        "M 24,0 C 24,-22 12,-34 -8,-36 C -36,-38 -62,-28 -72,-12 C -76,-6 -76,6 -72,12 C -62,28 -36,38 -8,36 C 12,34 24,22 24,0 Z",
        P["base"], both(-24, -30, 50, 10, P["shade"]) + ell(-24, 0, 40, 14, P["light"]) + spot_svg
        + ell(-20, -8, 22, 5, "#FFFFFF", ' opacity="0.3"'), outline=10))
    hspots = (ell(30, 0, 6, 5, P["spot"]) + ell(14, -14, 5, 4, P["spot"]) + ell(14, 14, 5, 4, P["spot"]))
    if sp:
        hspots = ell(30, 0, 6, 5, P["spot"]) + ell(30, 0, 3.4, 2.8, EL[elem]["light"])
    write(dst, "head", part("-6 -46 78 92", "10 0", "Poison Dart Frog - wide round head, bulging eyes on top.",
        "M 62,0 C 62,-18 52,-34 30,-36 C 12,-38 0,-26 0,0 C 0,26 12,38 30,36 C 52,34 62,18 62,0 Z", P["base"],
        both(30, -32, 30, 8, P["shade"]) + ell(36, 0, 20, 14, P["light"]) + hspots, outline=10,
        after=(f'  <path d="M 60,-14 C 65,-4 65,4 60,14" fill="none" stroke="{INK}" stroke-width="3"/>\n'
               f'  <circle cx="58" cy="-5" r="1.6" fill="{INK}"/>\n  <circle cx="58" cy="5" r="1.6" fill="{INK}"/>\n')))
    pads = [(26, -16), (32, -6), (32, 6), (26, 16)]
    toes = "".join(f'  <path d="M 6,0 L {x - 4},{y}" stroke="{INK}" stroke-width="7" stroke-linecap="round"/>\n'
                   f'  <path d="M 6,0 L {x - 4},{y}" stroke="{P["base"]}" stroke-width="3.5" stroke-linecap="round"/>\n'
                   f'  <circle cx="{x}" cy="{y}" r="4.6" fill="{P["light"]}" stroke="{INK}" stroke-width="3"/>\n' for x, y in pads)
    write(dst, "paw", part("-20 -26 60 52", "0 0", "Poison Dart Frog - thin foot with round toe pads.",
        "M -12,0 C -12,-6 -6,-9 2,-9 C 10,-9 14,-5 14,0 C 14,5 10,9 2,9 C -6,9 -12,6 -12,0 Z", P["shade"], "", outline=7, after=toes))
    if sp:
        spirit_eyes(dst, 34, -26, 9.5, elem, "Dart frog spirit -")
        crest(dst, elem, 18, 0.8, "Dart frog -")
    else:
        eyes(dst, 34, -26, "#14141C", "#3A3A4A", "#000000", r=9.5, note="Poison Dart Frog -")


def komodo(dst, P, elem=None):
    sp = elem is not None
    beads = "".join(ell(x + (8 if (y // 14) % 2 else 0), y, 4, 3.2, P["light"] if (x // 16 + y // 14) % 3 == 0 else P["shade"])
                    for x in range(-132, 20, 16) for y in range(-36, 40, 14))
    vm = (marks(elem, [(-20, 0), (-60, 0), (-100, 0)], 10, mirror=False) + marks(elem, [(-40, -26), (-84, -24)], 9)) if sp else ""
    write(dst, "body", part("-152 -56 196 112", "0 0", "ELYMON Komodo Dragon - heavy scaly body, bead-like scales.",
        "M 38,0 C 38,-24 24,-40 0,-44 C -40,-48 -100,-44 -132,-30 C -142,-22 -146,-10 -146,0 C -146,10 -142,22 -132,30 "
        "C -100,44 -40,48 0,44 C 24,40 38,24 38,0 Z", P["base"],
        both(-54, -40, 100, 10, P["shade"]) + ell(-54, 0, 90, 18, P["light"], ' opacity="0.5"') + beads
        + stroke("M 22,-36 C 16,-14 16,14 22,36", P["deep"], 3) + vm, outline=12))
    drool = (f'  <path d="M 108,6 C 110,12 108,18 104,22 C 102,16 104,10 106,6 Z" fill="{EL[elem]["light"]}"/>\n' if sp else "")
    write(dst, "head", part("-12 -42 132 84", "8 0", "Komodo Dragon - broad flat head, rounded snout, loose throat skin.",
        "M 112,0 C 112,-12 104,-20 92,-24 C 76,-30 54,-34 32,-34 C 10,-34 -6,-22 -6,0 C -6,22 10,34 32,34 C 54,34 76,30 92,24 "
        "C 104,20 112,12 112,0 Z", P["base"],
        both(40, -30, 50, 9, P["shade"]) + ell(58, 0, 44, 12, P["light"])
        + "".join(ell(x, y, 3, 2.4, P["deep"]) for x, y in [(30, -14), (30, 14), (50, -18), (50, 18), (70, -10), (70, 10), (20, 0)])
        + (mark(elem, 30, 0, 9, 180) if sp else ""), outline=11,
        after=(f'  <path d="M 110,-8 C 100,-14 86,-18 70,-20 M 110,8 C 100,14 86,18 70,20" fill="none" stroke="{INK}" stroke-width="3"/>\n'
               f'  <ellipse cx="108" cy="-5" rx="1.8" ry="1.4" fill="{INK}"/>\n  <ellipse cx="108" cy="5" rx="1.8" ry="1.4" fill="{INK}"/>\n' + drool)))
    write(dst, "crest",
          f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="106 -12 48 24" data-units="4" data-pivot="110 0">\n'
          f'  <!-- Komodo Dragon - long forked tongue (flicks in and out). -->\n'
          f'  <path d="M 110,-2 L 136,-2 L 148,-9 L 140,0 L 148,9 L 136,2 L 110,2 Z" fill="{P["tongue"]}" stroke="{INK}" stroke-width="2.5" stroke-linejoin="round"/>\n</svg>\n')
    tb = "".join(ell(x, 0, 6, 9, P["deep"]) + ell(x - 8, -12, 4, 3, P["light"]) + ell(x - 8, 12, 4, 3, P["light"]) for x in range(-160, -320, -20))
    if sp:
        tb += "".join(mark(elem, x, 0, 7, 180) for x in (-180, -240, -290))
    write(dst, "tail", part("-348 -34 216 68", "-140 0", "Komodo Dragon - very long thick tail.",
        "M -138,-26 C -190,-24 -260,-16 -320,-6 C -332,-4 -338,-2 -338,0 C -338,2 -332,4 -320,6 C -260,16 -190,24 -138,26 Z", P["base"],
        both(-230, -16, 100, 6, P["shade"]) + tb, outline=10))
    claw_paw(dst, P["shade"], "#EDE4D0", "Komodo Dragon - sprawling clawed foot.", 1.0, 4, 11)
    if sp:
        spirit_eyes(dst, 50, -22, 6, elem, "Komodo spirit -")
    else:
        eyes(dst, 50, -22, "#C08A2A", "#F0C060", "#140A04", r=6, note="Komodo Dragon -")


def wild_dog(dst, P, elem=None):
    sp = elem is not None
    blotches = [(-20, -30, 16, 10, "dark"), (-56, -38, 18, 9, "cream"), (-92, -30, 16, 11, "dark"), (-120, -36, 12, 8, "cream"),
                (-38, -12, 14, 8, "dark"), (-76, -14, 16, 8, "cream"), (-110, -8, 12, 7, "dark"), (4, -24, 12, 8, "cream")]
    bl = ""
    for x, y, rx, ry, k in blotches:
        bl += both(x, y, rx, ry, P[k])
    if sp:
        bl += marks(elem, [(-40, -30), (-90, -24)], 13) + mark(elem, -64, 0, 12, 180)
    write(dst, "body", part(*view_of("wild_wolf", "body"), "ELYMON African Wild Dog - lean painted coat of black, tan and cream patches.",
        sil_of("wild_wolf", "body"), P["base"],
        both(-60, -46, 90, 10, P["shade"]) + ell(-60, 0, 80, 14, P["light"]) + bl, outline=13))
    write(dst, "head", part(*view_of("wild_wolf", "head"), "African Wild Dog - tan crown, black muzzle and a dark brow stripe.",
        sil_of("wild_wolf", "head"), P["base"],
        both(40, -40, 40, 12, P["shade"]) + f'    <path d="M 140,-24 C 110,-22 90,-18 74,-14 C 70,-6 70,6 74,14 C 90,18 110,22 140,24 Z" fill="{P["dark"]}"/>\n'
        + stroke("M 20,0 L 70,0", P["dark"], 6) + (mark(elem, 30, -20, 8, 200) + mark(elem, 30, 20, 8, 160) if sp else ""), outline=13,
        after='  <path d="M 118,-7 C 126,-7 130,-3 130,0 C 130,3 126,7 118,7 C 115,4 115,-4 118,-7 Z" fill="#1E1612"/>\n'))
    inner = EL[elem]["light"] if sp else P["cream"]
    write(dst, "ear", part("-34 -90 70 74", "20 -34", "African Wild Dog - huge rounded ear, dark rim.",
        "M 30,-30 C 32,-52 22,-74 2,-80 C -16,-84 -28,-70 -24,-52 C -20,-38 -6,-28 10,-24 C 20,-22 30,-24 30,-30 Z", P["dark"],
        ell(2, -54, 14, 18, P["base"]) + ell(4, -54, 8, 11, inner), outline=10))
    tail_sil = sil_of("wild_wolf", "tail")
    tv, tp = view_of("wild_wolf", "tail")
    write(dst, "tail", part(tv, tp, "African Wild Dog - bushy tail, dark middle, white tip.", tail_sil, P["base"],
        f'    <path d="M -170,-40 L -205,-40 L -205,40 L -170,40 Z" fill="{P["dark"]}"/>\n'
        f'    <path d="M -205,-40 L -270,-40 L -270,40 L -205,40 Z" fill="{EL[elem]["glow"] if sp else "#FFFFFF"}"/>\n', outline=10))
    s = read("wild_wolf", "paw")
    write(dst, "paw", recolor(s, lambda c: P["shade"] if c != "#FFFFFF" else c))
    cx, cy, r = eye_spec("wild_wolf")
    if sp:
        spirit_eyes(dst, cx, cy, r, elem, "Wild dog spirit -")
        crest(dst, elem, 34, 1.0, "Wild dog -")
    else:
        eyes(dst, cx, cy, "#7A4A1E", "#C08A48", "#140A04", r=r, note="African Wild Dog -")


def arctic_fox(dst, elem=None):
    sp = elem is not None

    def white(c):
        h, l, s = colorsys.rgb_to_hls(*rgb(c))
        l = 0.70 + 0.30 * l
        s = s * 0.10
        if sp:
            h, s = 0.56, 0.35 + s
            l = 0.66 + 0.32 * (l - 0.70) / 0.30
        return hexc(*colorsys.hls_to_rgb(h, l, s))

    src = "wild_fox"
    for name in ["body", "head", "tail", "paw"]:
        s = recolor(read(src, name), white)
        s = s.replace("Wild Fox (Red Fox C silhouette, natural coat)", "Arctic Fox (fox silhouette, thick winter coat)")
        if sp and name == "body":
            s = inject(s, marks(elem, [(-30, -30), (-74, -26)], 12) + mark(elem, -52, 0, 12, 180))
        if sp and name == "tail":
            s = inject(s, marks(elem, [(-200, -14), (-250, -10)], 12, ang=180))
        if name == "head":
            s = s.replace('fill="#2B1D1A"/>', 'fill="#2B1D1A"/>', 1)
        write(dst, name, s)
    base = white("#D86A2C")
    write(dst, "ear", part("-16 -72 46 52", "14 -38", "Arctic Fox - small rounded ear (keeps the heat in).",
        "M 24,-36 C 22,-52 12,-64 0,-66 C -10,-66 -14,-56 -10,-46 C -6,-38 4,-32 14,-30 C 20,-29 24,-32 24,-36 Z", base,
        ell(6, -48, 6, 9, EL[elem]["light"] if sp else "#E6E2DA"), outline=9))
    cx, cy, r = eye_spec(src)
    if sp:
        spirit_eyes(dst, cx, cy, r, elem, "Arctic fox spirit -")
        crest(dst, elem, 36, 1.0, "Arctic fox -")
    else:
        eyes(dst, cx, cy, "#8A6A3A", "#C8A870", "#1A1208", r=r, note="Arctic Fox -")


def snow_leopard(dst, P, elem=None):
    sp = elem is not None
    ring_col = EL[elem]["mark"] if sp else P["spot"]
    ros = "".join(f'    <path d="M {x - 7},{y} A 7 7 0 0 1 {x + 7},{y}" fill="none"/>\n' for x, y in [])  # (no arcs in SvgLite)
    rosettes = ""
    for x in range(-126, 20, 22):
        for y in (-34, -14, 14, 34):
            xx = x + (11 if y in (-14, 14) else 0)
            rosettes += (f'    <circle cx="{xx}" cy="{y}" r="7" fill="{ring_col}"/>\n'
                         f'    <circle cx="{xx + 1}" cy="{y}" r="4" fill="{P["base"]}"/>\n')
    if sp:
        rosettes += "".join(f'    <circle cx="{x + 1}" cy="{y}" r="1.8" fill="{EL[elem]["glow"]}"/>\n' for x in range(-126, 20, 44) for y in (-34, 34))
    write(dst, "body", part(*view_of("wild_tiger", "body"), "ELYMON Snow Leopard - smoky pale coat with dark rosettes.",
        sil_of("wild_tiger", "body"), P["base"],
        both(-56, -44, 96, 12, P["shade"]) + both(-58, -52, 86, 6, "#FFFFFF") + ell(-60, 0, 74, 10, P["light"]) + rosettes + ros, outline=13))
    hs = "".join(f'    <circle cx="{x}" cy="{y}" r="3" fill="{ring_col}"/>\n' for x, y in [(20, -20), (28, -30), (14, -8), (20, 20), (28, 30), (14, 8), (36, -12), (36, 12)])
    write(dst, "head", part(*view_of("wild_tiger", "head"), "Snow Leopard - pale head, small dark spots, white muzzle.",
        sil_of("wild_tiger", "head"), P["base"],
        both(36, -48, 40, 14, "#FFFFFF") + ell(88, 0, 24, 26, "#FFFFFF") + ell(40, 0, 26, 14, P["light"]) + hs, outline=13,
        after='  <path d="M 100,-7 C 108,-7 112,-3 112,0 C 112,3 108,7 100,7 C 97,4 97,-4 100,-7 Z" fill="#A88A88"/>\n'))
    write(dst, "ear", recolor(read("wild_tiger", "ear"), lambda c: P["shade"] if c == "#2E1C14" else ("#FFFFFF" if c == "#F7EEE0" else c)))
    rings = "".join(f'    <path d="M {x},-18 L {x - 6},18 L {x - 13},18 L {x - 7},-18 Z" fill="{ring_col}"/>\n' for x in range(-150, -250, -22))
    write(dst, "tail", part("-272 -22 154 44", "-128 0", "Snow Leopard - very long, very thick tail.",
        "M -126,-12 C -170,-16 -214,-16 -246,-12 C -258,-10 -264,-5 -264,0 C -264,5 -258,10 -246,12 C -214,16 -170,16 -126,12 Z", P["base"],
        ell(-190, -8, 64, 4, P["light"]) + rings + f'    <path d="M -246,-20 L -270,-20 L -270,20 L -246,20 Z" fill="{ring_col}"/>\n', outline=10))
    claw_paw(dst, P["shade"], "#FFFFFF", "Snow Leopard - wide furry snowshoe paw.", 1.05)
    cx, cy, r = eye_spec("wild_tiger")
    if sp:
        spirit_eyes(dst, cx, cy, r, elem, "Snow leopard spirit -")
        crest(dst, elem, 36, 1.0, "Snow leopard -")
    else:
        eyes(dst, cx, cy, "#9AB89A", "#D2E6CC", "#141A12", r=r, note="Snow Leopard -")


def jaguar(dst, P, elem=None):
    """Jaguar (owner review 2026-12-07, replaces the Gray Wolf): a stocky, deep-chested big cat with a massive
    broad head and true rosettes (a broken black ring round a deeper-gold centre with dots inside). Built to be
    read apart from the Cheetah: no lean racing frame, no solid spots, no tear lines."""
    sp = elem is not None
    import random as _r
    rng = _r.Random(41 if sp else 17)

    def rosette(x, y, r):
        out = f'    <ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{r * 0.78:.1f}" ry="{r * 0.66:.1f}" fill="{P["center"]}"/>\n'
        n = 5
        rot = rng.uniform(0, 72)
        for i in range(n):
            if rng.random() < 0.14:
                continue  # broken ring
            a = math.radians(rot + i * 360.0 / n + rng.uniform(-10, 10))
            bx, by = x + math.cos(a) * r, y + math.sin(a) * r * 0.9
            out += (f'    <ellipse transform="translate({bx:.1f} {by:.1f}) rotate({math.degrees(a) + 90:.0f})" cx="0" cy="0" '
                    f'rx="{r * 0.46:.1f}" ry="{r * 0.27:.1f}" fill="{P["ring"]}"/>\n')
        for _ in range(rng.choice((1, 2, 2))):
            out += f'    <circle cx="{x + rng.uniform(-r * 0.3, r * 0.3):.1f}" cy="{y + rng.uniform(-r * 0.25, r * 0.25):.1f}" r="{r * 0.17:.1f}" fill="{P["dot"]}"/>\n'
        return out

    body_sil = ("M 32,0 C 32,-30 18,-48 -8,-52 C -54,-56 -100,-52 -124,-34 C -136,-24 -140,-12 -140,0 "
                "C -140,12 -136,24 -124,34 C -100,52 -54,56 -8,52 C 18,48 32,30 32,0 Z")
    ros = ""
    for x in range(-118, 18, 24):
        for y in (-34, -14, 14, 34):
            xx = x + (12 if y in (-14, 14) else 0) + rng.uniform(-3, 3)
            if xx > 14 or xx < -124:
                continue
            ros += rosette(xx, y + rng.uniform(-3, 3), 9.5 if abs(y) == 14 else 8.5)
    spine = "".join(f'    <ellipse cx="{x}" cy="0" rx="5.5" ry="3.6" fill="{P["ring"]}"/>\n' for x in range(-128, 14, 16))
    flank = "".join(f'    <circle cx="{x + rng.uniform(-4, 4):.1f}" cy="{s * rng.uniform(46, 52):.1f}" r="3.2" fill="{P["ring"]}"/>\n'
                    for x in range(-116, 10, 14) for s in (-1, 1))
    extra = ""
    if sp:
        e = EL[elem]
        extra = marks(elem, [(-20, 0, 180), (-76, 0, 180)], 12, mirror=False)
        extra += "".join(f'    <circle cx="{x}" cy="{y}" r="2" fill="{e["glow"]}"/>\n' for x, y in ((-40, -24), (-88, 24), (-64, -40), (-112, 30), (-6, 28)))
    write(dst, "body", part("-152 -66 196 132", "0 0",
        "ELYMON Jaguar - stocky deep-chested body, golden coat, black rosettes with dotted centres.",
        body_sil, P["base"],
        both(-56, -50, 98, 13, P["shade"]) + both(-58, -58, 88, 6, P["belly"]) + ell(-58, 0, 80, 12, P["light"]) + ros + flank + spine + extra,
        outline=14))
    head_sil = ("M 104,0 C 104,-14 96,-22 84,-26 C 78,-42 62,-54 42,-56 Q 26,-64 12,-52 C -6,-44 -14,-26 -14,0 "
                "C -14,26 -6,44 12,52 Q 26,64 42,56 C 62,54 78,42 84,26 C 96,22 104,14 104,0 Z")
    head_spots = "".join(f'    <circle cx="{x}" cy="{y}" r="{r}" fill="{P["ring"]}"/>\n'
                         for x, y, r in [(10, -10, 3.6), (18, -22, 3.2), (6, -28, 2.8), (10, 10, 3.6), (18, 22, 3.2), (6, 28, 2.8),
                                         (28, -8, 2.6), (28, 8, 2.6), (40, -16, 2.2), (40, 16, 2.2), (0, 0, 3.0), (-6, -16, 2.6), (-6, 16, 2.6)])
    whisker = "".join(f'    <circle cx="{x}" cy="{s * y}" r="1.6" fill="{P["ring"]}"/>\n' for x, y in ((80, 12), (86, 16), (78, 20), (88, 9)) for s in (-1, 1))
    head_extra = ""
    if sp:
        head_extra = mark(elem, 24, -36, 9, 200) + mark(elem, 24, 36, 9, 160)
    write(dst, "head", part("-22 -68 136 136", "4 0",
        "Jaguar - massive broad head, heavy jaw, pale muzzle and cheeks, small black forehead spots.",
        head_sil, P["base"],
        both(30, -54, 36, 13, P["belly"]) + ell(84, 0, 25, 29, P["belly"]) + ell(36, 0, 28, 16, P["light"]) + head_spots + whisker + head_extra,
        outline=14,
        after=(f'  <path d="M 98,-9 C 108,-9 112,-4 112,0 C 112,4 108,9 98,9 C 94,5 94,-5 98,-9 Z" fill="{P["nose"]}" stroke="{INK}" stroke-width="3"/>\n'
               f'  <path d="M 96,0 L 84,0" stroke="{INK}" stroke-width="3" stroke-linecap="round"/>\n')))
    ear = read("wild_tiger", "ear").replace("Tiger - rounded ear, black back with a white spot.", "Jaguar - short rounded ear, black back with a pale spot.")
    if sp:
        ear = ear.replace('fill="#F7EEE0"', f'fill="{EL[elem]["light"]}"')
    write(dst, "ear", ear)
    tail_ros = "".join(rosette(x, 0, 7.0) for x in (-140, -162))
    rings = "".join(f'    <path d="M {x},-14 L {x - 6},14 L {x - 13},14 L {x - 7},-14 Z" fill="{P["ring"]}"/>\n' for x in range(-182, -226, -16))
    write(dst, "tail", part("-246 -26 132 52", "-124 0", "Jaguar - medium thick tail, rosettes near the base, black rings and tip.",
        "M -122,-10 C -160,-13 -196,-12 -222,-9 C -232,-7 -236,-3 -236,0 C -236,3 -232,7 -222,9 C -196,12 -160,13 -122,10 Z", P["base"],
        ell(-176, -7, 54, 3.5, P["light"]) + tail_ros + rings + f'    <path d="M -222,-16 L -240,-16 L -240,16 L -222,16 Z" fill="{P["ring"]}"/>\n'
        + (mark(elem, -200, 0, 8, 180) if sp else ""), outline=11))
    claw_paw(dst, P["shade"], "#F4EEDC", "Jaguar - broad heavy paw, pale hooked claws.", 1.15)
    cx, cy, r = eye_spec("wild_tiger")
    cy = round(cy * 1.12, 1)
    if sp:
        spirit_eyes(dst, cx, cy, r, elem, "Jaguar spirit -")
        crest(dst, elem, 40, 1.1, "Jaguar -")
    else:
        eyes(dst, cx, cy, "#D8A020", "#F4D060", "#140A04", r=r, note="Jaguar -")


def blue_crab(dst, elem=None):
    sp = elem is not None
    cmap = {"#D8583A": "#4E7A9A", "#B0402A": "#3A6080", "#7E2A1C": "#284460", "#F07A54": "#6E9AB8", "#F8B08E": "#A8CCE0"}
    if sp:
        cmap = {"#D8583A": "#2A5EB0", "#B0402A": "#1E4890", "#7E2A1C": "#14306A", "#F07A54": "#4A86D8", "#F8B08E": "#9FE6FF"}
    for name in ["body", "head"]:
        s = recolor(read("wild_crab", name), lambda c: cmap.get(c, c))
        s = s.replace("ELYMON Crab", "ELYMON Blue Crab").replace("Crab -", "Blue Crab -")
        claw_fill = "#3E86E8" if not sp else "#3FA8E8"
        if name == "head":
            base = cmap["#D8583A"]
            s = s.replace(f'fill="{base}" stroke="#2B1D1A" stroke-width="7"', f'fill="{claw_fill}" stroke="#2B1D1A" stroke-width="7"')
            tips = "".join(f'  <path d="M 116,{s_ * 56} C 122,{s_ * 58} 126,{s_ * 62} 124,{s_ * 66} C 120,{s_ * 64} 116,{s_ * 60} 116,{s_ * 56} Z" fill="{"#E8603A" if not sp else EL[elem]["glow"]}"/>\n'
                           for s_ in (-1, 1))
            s = s.replace("</svg>\n", tips + "</svg>\n")
        if sp and name == "body":
            s = inject(s, marks(elem, [(-30, -30, 180), (0, -40, 160)], 11) + mark(elem, -40, 0, 11, 180))
        write(dst, name, s)
    cx, cy, r = eye_spec("wild_crab")
    if sp:
        spirit_eyes(dst, cx, cy, r, elem, "Blue crab spirit -")
        crest(dst, elem, 40, 0.75, "Blue crab -")
    else:
        eyes(dst, cx, cy, "#1E1410", "#4A3A30", "#0A0604", r=r, note="Blue Crab -")


def tarantula(dst, P, elem=None):
    sp = elem is not None
    spec = [((24, 18), (78, 70), (118, 108)), ((12, 24), (44, 100), (58, 150)), ((-2, 24), (-28, 100), (-40, 150)),
            ((-12, 20), (-64, 80), (-98, 124))]
    under = legs(spec, P["hair"], 11, 17)
    for (a, k, f) in spec:
        for sg in (-1, 1):
            under += f'  <circle cx="{k[0]}" cy="{k[1] * sg}" r="6.5" fill="{P["band"]}" stroke="{INK}" stroke-width="3"/>\n'
            mx, my = (k[0] + f[0]) / 2, (k[1] + f[1]) / 2 * sg
            under += f'  <circle cx="{mx:g}" cy="{my:g}" r="4.6" fill="{P["band"]}"/>\n'
            for t in (0.3, 0.6):
                hx_, hy_ = a[0] + (k[0] - a[0]) * t, (a[1] + (k[1] - a[1]) * t) * sg
                under += f'  <path d="M {hx_:g},{hy_:g} l -5,{-6 * sg}" stroke="{P["hair"]}" stroke-width="2.5" stroke-linecap="round"/>\n'
    hair = "".join(stroke(f"M {x},{y} l -7,{4 if y > 0 else -4}", P["light"], 2.2) for x in range(-150, -20, 14) for y in (-36, -20, 20, 36))
    pat = ""
    if sp:
        pat = (marks(elem, [(-70, 0), (-110, 0)], 13, mirror=False) + marks(elem, [(-90, -28), (-50, -30)], 10))
    else:
        pat = ell(-90, 0, 30, 14, P["light"]) + stroke("M -60,0 L -130,0", P["band"], 3)
    write(dst, "body", part_under("-174 -164 284 328", "0 0", "ELYMON Tarantula - big hairy abdomen, eight thick banded legs.",
        under, "M 36,0 C 36,-22 24,-32 8,-32 C -2,-32 -10,-26 -16,-20 C -36,-50 -90,-58 -124,-46 C -150,-36 -164,-18 -164,0 "
        "C -164,18 -150,36 -124,46 C -90,58 -36,50 -16,20 C -10,26 -2,32 8,32 C 24,32 36,22 36,0 Z", P["base"],
        both(-90, -40, 70, 14, P["shade"]) + hair + pat + ell(10, -4, 18, 8, P["light"]), outline=12))
    palps = "M 66,-14 L 88,-24 M 66,14 L 88,24"
    write(dst, "head", part("14 -36 92 72", "26 0", "Tarantula - hairy head, short pedipalps, fangs.",
        "M 74,0 C 74,-14 64,-22 50,-22 C 36,-22 26,-14 26,0 C 26,14 36,22 50,22 C 64,22 74,14 74,0 Z", P["base"],
        ell(46, 0, 16, 10, P["light"]), outline=10,
        after=(f'  <path d="{palps}" fill="none" stroke="{INK}" stroke-width="12" stroke-linecap="round"/>\n'
               f'  <path d="{palps}" fill="none" stroke="{P["hair"]}" stroke-width="6" stroke-linecap="round"/>\n'
               f'  <circle cx="88" cy="-24" r="4" fill="{P["band"]}"/>\n  <circle cx="88" cy="24" r="4" fill="{P["band"]}"/>\n'
               f'  <path d="M 72,-6 L 82,-3 L 72,0 M 72,6 L 82,3 L 72,0" fill="none" stroke="{INK}" stroke-width="4" stroke-linecap="round"/>\n')))
    if sp:
        spirit_eyes(dst, 54, -8, 5.0, elem, "Tarantula spirit -")
        crest(dst, elem, 44, 0.65, "Tarantula -")
    else:
        eyes(dst, 54, -8, "#1A1418", "#4A3A44", "#060406", r=5.0, note="Tarantula -")


# =============================================================================================
# Spirit forms of species that already roam the world
# =============================================================================================


def spirits_from_wild():
    # Bengal Tiger (Fire): blazing orange coat, crimson stripes, ember licks along the spine.
    spirit_clone("wild_tiger", "bengal_tiger", "fire",
                 lambda c: {"#2E1C14": "#4A1410", "#E2782A": "#EE6A22", "#C4601E": "#C8441A", "#F4A45A": "#FF9A4A",
                            "#984818": "#8A2A12"}.get(c, shift(c, 18, 0.3)),
                 inj={"body": marks("fire", [(-30, -26), (-80, -24), (-122, -20)], 13) + mark("fire", -50, 0, 13, 180),
                      "tail": "".join(mark("fire", x, 0, 9, 180) for x in (-170, -214))},
                 note="Bengal Tiger spirit -", rename=("ELYMON Tiger", "ELYMON Bengal Tiger (Spirit)"))
    crest("bengal_tiger", "fire", 40, 1.0, "Bengal Tiger -")
    # Lion (Fire): golden coat, the mane burns red-orange.
    spirit_clone("wild_lion", "lion", "fire",
                 lambda c: shift(c, 22, 0.55, sat=0.8) if c not in ("#6A3E18", "#8E5826", "#835E2C") else
                 {"#6A3E18": "#B8301E", "#8E5826": "#E0581E", "#835E2C": "#F08A2A"}[c],
                 inj={"body": marks("fire", [(-40, -28), (-96, -24)], 13) + mark("fire", -70, 0, 13, 180),
                      "head": marks("fire", [(-20, -50, 200), (-30, -20, 190)], 12)},
                 note="Lion spirit -", rename=("ELYMON Lion", "ELYMON Lion (Spirit)"))
    crest("lion", "fire", 44, 1.1, "Lion -")
    # Fire Salamander (Fire): glossy black with vivid ember-yellow stripes.
    spirit_clone("wild_salamander", "fire_salamander", "fire",
                 lambda c: shift(c, 230, 0.2, sat=0.1, light=-0.08) if rgb(c)[0] + rgb(c)[1] + rgb(c)[2] < 1.4 else shift(c, 38, 0.6, sat=1.0, light=0.08),
                 inj={"body": marks("fire", [(-20, -12, 180), (-60, -14, 180), (-96, -12, 180)], 11),
                      "tail": "".join(mark("fire", x, 0, 8, 180) for x in (-130, -170, -204))},
                 note="Fire Salamander spirit -", rename=("ELYMON Salamander", "ELYMON Fire Salamander (Spirit)"))
    crest("fire_salamander", "fire", 36, 0.8, "Fire Salamander -")
    # Polar Bear (Ice): frost-white coat with blue shadows and crystal streaks.
    spirit_clone("wild_polar_bear", "polar_bear", "ice",
                 lambda c: shift(c, 205, 0.9, sat=0.45, light=0.02),
                 inj={"body": marks("ice", [(-30, -30), (-80, -32), (-120, -24)], 15) + mark("ice", -60, 0, 14, 180)},
                 note="Polar Bear spirit -", rename=("Polar Bear", "Polar Bear (Spirit)"))
    crest("polar_bear", "ice", 36, 1.1, "Polar Bear -")
    # Reindeer (Ice): frosty grey-blue coat, antlers of living ice.
    spirit_clone("wild_reindeer", "reindeer", "ice",
                 lambda c: {"#E4D6BC": "#9FE6FF", "#F2EEE6": "#F2FCFF"}.get(c, shift(c, 210, 0.6, sat=0.16, light=0.14)),
                 inj={"body": marks("ice", [(-40, -24), (-90, -22)], 12)},
                 replace={"crest": [('stroke="#9FE6FF" stroke-width="8"', 'stroke="#9FE6FF" stroke-width="8"')]},
                 after={"crest": "".join(f'  <circle cx="{x + 16}" cy="{y * s}" r="3" fill="#FFFFFF"/>\n' for x, y in [(-20, -104), (30, -104), (46, -70)] for s in (1, -1))},
                 note="Reindeer spirit -", rename=("Reindeer", "Reindeer (Spirit)"))
    # Sea Turtle (Water): deep ocean shell, glowing aqua scute seams.
    spirit_clone("wild_sea_turtle", "sea_turtle", "water",
                 lambda c: {"#3A5428": "#7FE0F8"}.get(c, shift(c, 200, 0.75, sat=0.55)),
                 inj={"body": marks("water", [(-60, -40, 180), (0, -40, 160)], 10), "paw": mark("water", 20, -2, 8, 0)},
                 note="Sea Turtle spirit -", rename=("Sea Turtle", "Sea Turtle (Spirit)"))
    crest("sea_turtle", "water", 70, 0.8, "Sea Turtle -")
    # Crocodile (Water): river-blue scales, navy scutes, wave markings.
    spirit_clone("wild_crocodile", "crocodile", "water",
                 lambda c: shift(c, 195, 0.7, sat=0.45),
                 inj={"body": marks("water", [(-40, -26), (-100, -24)], 12), "tail": "".join(mark("water", x, 12, 9, 180) for x in (-190, -250))},
                 note="Crocodile spirit -", rename=("ELYMON Crocodile", "ELYMON Crocodile (Spirit)"))
    crest("crocodile", "water", 56, 0.9, "Crocodile -")
    # Wild Boar (Earth): earthy coat, moss bristle ridge, amber tusks.
    spirit_clone("wild_boar", "boar", "earth",
                 lambda c: shift(c, 32, 0.4, sat=0.4, light=0.03),
                 inj={"body": marks("earth", [(-30, -30), (-80, -28)], 13) + mark("earth", -60, 0, 12, 180)},
                 note="Boar spirit -", rename=("Wild Boar", "Wild Boar (Spirit)"))
    crest("boar", "earth", 40, 1.0, "Boar -")
    # Scorpion (Poison): violet carapace, lime rings, glowing stinger.
    spirit_clone("wild_scorpion", "scorpion", "poison",
                 lambda c: shift(c, 280, 0.85, sat=0.45, light=-0.08),
                 inj={"body": marks("poison", [(-30, 0), (-70, 0)], 13, mirror=False) + marks("poison", [(-50, -20)], 9)},
                 after={"tail": '  <circle cx="-252" cy="-14" r="7" fill="#B6F05A"/>\n  <circle cx="-253" cy="-15" r="3.5" fill="#EAFFB0"/>\n'},
                 note="Scorpion spirit -", rename=("ELYMON Scorpion", "ELYMON Scorpion (Spirit)"))
    crest("scorpion", "poison", 34, 0.75, "Scorpion -")


# =============================================================================================
# Palettes and main
# =============================================================================================


def main():
    # --- Earth
    elephant("wild_elephant", dict(base="#8E8A88", shade="#6E6A6A", deep="#56524F", light="#A8A4A0", skin="#B48E8A", tusk="#F2EAD8"))
    elephant("elephant", dict(base="#8C8070", shade="#6C6052", deep="#4C4238", light="#AEA08A", skin="#A6907A", tusk="#FFE7A8"), "earth")
    rhino("wild_rhino", dict(base="#8C8478", shade="#6C645A", deep="#4E473F", light="#A89E90", horn="#C9BFA8"))
    rhino("rhinoceros", dict(base="#B08A62", shade="#8E6A46", deep="#5E4428", light="#CCA87E", horn="#F2B04E"), "earth")
    armadillo("wild_armadillo", dict(base="#B4947A", shade="#94765E", deep="#6A503E", light="#D2B698", skin="#E2B4A0"))
    armadillo("armadillo", dict(base="#7C6E5C", shade="#5E5244", deep="#3E3428", light="#A09078", skin="#C8A488"), "earth")
    # --- Lightning
    raptor("wild_golden_eagle", dict(base="#6E4A2C", shade="#54361E", deep="#3A2412", light="#8E6438", gold="#E0A848",
                                     cere="#F2C23A", iris="#C07A1E"), "eagle")
    raptor("golden_eagle", dict(base="#8E6230", shade="#6E4A22", deep="#463014", light="#B88A4C", gold="#FFD23A",
                                cere="#FFE27A", iris="#4FC8FF"), "eagle", "lightning")
    raptor("wild_peregrine", dict(base="#5E6E80", shade="#46556A", deep="#2E3A4C", light="#8696AA", cap="#24262E", cheek="#F2EEE6",
                                  cere="#F2C23A", iris="#2A1E18"), "falcon")
    raptor("peregrine_falcon", dict(base="#3A6A9C", shade="#2A5080", deep="#1A3458", light="#6A9CD0", cap="#16203A", cheek="#E6F8FF",
                                    cere="#9AEBFF", iris="#FFD23A"), "falcon", "lightning")
    eel("wild_electric_eel", dict(base="#4A4A3A", shade="#36362A", deep="#24241A", light="#6A6A52", belly="#D88A3A", fin="#5E5E48"))
    eel("electric_eel", dict(base="#1E2A4E", shade="#141E3A", deep="#0C1228", light="#34467A", belly="#FFD23A", fin="#4FC8FF"), "lightning")
    jaguar("wild_jaguar", dict(base="#D9A441", shade="#B07C2C", light="#EBC170", belly="#F4E4C4", ring="#1E1410",
                               center="#C08A34", dot="#1E1410", nose="#8E5A4A"))
    jaguar("jaguar", dict(base="#E2A436", shade="#B4761E", light="#F6C860", belly="#FBEED2", ring="#141A30",
                          center="#2C7FB8", dot="#0E1428", nose="#7A4A40"), "lightning")
    # --- Water
    octopus("wild_octopus", dict(base="#C8604A", shade="#A4483A", deep="#7A3228", light="#E88A6E", sucker="#F4C8B0"))
    octopus("octopus", dict(base="#3A6AD0", shade="#2A50A8", deep="#1C3A80", light="#6AA4F0", sucker="#BFF4FF"), "water")
    blue_crab("wild_blue_crab")
    blue_crab("blue_crab", "water")
    # --- Poison
    dart_frog("wild_dart_frog", dict(base="#2F78E8", shade="#2258B8", deep="#16388A", light="#7AB4FF", spot="#141824"))
    dart_frog("poison_dart_frog", dict(base="#6E34B8", shade="#52248E", deep="#36146A", light="#9C66E6", spot="#141022"), "poison")
    komodo("wild_komodo", dict(base="#7A6E58", shade="#5E5444", deep="#40392E", light="#9A8E74", tongue="#E8C23A"))
    komodo("komodo_dragon", dict(base="#5A5070", shade="#443A58", deep="#2C243C", light="#7A6E94", tongue="#B6F05A"), "poison")
    tarantula("wild_tarantula", dict(base="#3A2C24", shade="#2A1E18", light="#5A4636", band="#D97A2A", hair="#6E5240"))
    tarantula("tarantula", dict(base="#2E2240", shade="#1E1630", light="#4E3A6A", band="#B6F05A", hair="#5A4478"), "poison")
    # --- Fire
    wild_dog("wild_painted_dog", dict(base="#B8925A", shade="#94723E", light="#D2B07A", dark="#2A221C", cream="#E8DCC0"))
    wild_dog("african_wild_dog", dict(base="#D8743A", shade="#B4562A", light="#F0964E", dark="#2A1C18", cream="#F7E6C8"), "fire")
    # --- Ice
    arctic_fox("wild_arctic_fox")
    arctic_fox("arctic_fox", "ice")
    snow_leopard("wild_snow_leopard", dict(base="#D8D4CC", shade="#B4B0A8", light="#ECE8E2", spot="#4A4440"))
    snow_leopard("snow_leopard", dict(base="#E2E8F0", shade="#B8C6D8", light="#F4F8FC", spot="#3C8FD8"), "ice")
    # --- Spirit forms of existing wild species
    spirits_from_wild()


if __name__ == "__main__":
    main()
