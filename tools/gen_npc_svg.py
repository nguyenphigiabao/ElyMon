"""ELYMON NPCs (2026-12-16): the 12 quest givers after the owner's "NPC CONCEPT DESIGN" sheet.

Standing chibi characters seen from the front (like the crystals and trees, drawn unrotated in the top-down world).
Each NPC gets four files in assets/svg/npcs/<id>/, all in one coordinate frame (canvas 160 x 200, feet at 80,194,
data-units 1.5 so the figure is ~130 world units tall):
  back.svg   tail / cape / wings / pack behind the body (sways; data-pivot = the point it sways round)
  body.svg   everything else, eyes open (data-pivot = the feet)
  blink.svg  closed eyelids over the eyes (viewBox round the face, data-pivot = the feet so it lines up)
  mouth.svg  an open mouth for talking (same)
The Dialogue portrait is a close crop of back + body + blink + mouth (src/gfx/NpcArt.cpp).
SvgLite rules: paths / circles / ellipses / polygons, <g data-layer> per part (shading inside a clip group is drawn
source-atop on that part only), no arcs, gradients, holes or text. Ink #2B1D1A.
Run: python tools/gen_npc_svg.py </dev/null
"""
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "npcs")
INK = "#2B1D1A"
FEET = (80, 194)


def f(v):
    return ("%.1f" % v).rstrip("0").rstrip(".")


def smooth(pts, closed=True):
    """Catmull-Rom through pts -> cubic path. A point given as (x, y, 'c') is a sharp corner."""
    P = [(p[0], p[1]) for p in pts]
    sharp = [len(p) > 2 for p in pts]
    n = len(P)
    d = "M%s,%s" % (f(P[0][0]), f(P[0][1]))
    segs = n if closed else n - 1
    for i in range(segs):
        p0, p1, p2, p3 = P[(i - 1) % n], P[i], P[(i + 1) % n], P[(i + 2) % n]
        if not closed:
            p0 = P[max(i - 1, 0)]
            p3 = P[min(i + 2, n - 1)]
        c1 = p1 if sharp[i] else (p1[0] + (p2[0] - p0[0]) / 6.0, p1[1] + (p2[1] - p0[1]) / 6.0)
        c2 = p2 if sharp[(i + 1) % n] else (p2[0] - (p3[0] - p1[0]) / 6.0, p2[1] - (p3[1] - p1[1]) / 6.0)
        d += " C%s,%s %s,%s %s,%s" % (f(c1[0]), f(c1[1]), f(c2[0]), f(c2[1]), f(p2[0]), f(p2[1]))
    return d + (" Z" if closed else "")


def mirror(half, cx=80):
    """Left half from top-centre down to bottom-centre -> the whole symmetric outline."""
    right = [((2 * cx - p[0]),) + tuple(p[1:]) for p in reversed(half[1:-1])]
    return list(half) + right


def mx(pts, cx=80):
    return [((2 * cx - p[0]),) + tuple(p[1:]) for p in pts]


def bbox(pts):
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    return min(xs), min(ys), max(xs), max(ys)


def E(cx, cy, rx, ry, fill, op=None):
    s = '<ellipse cx="%s" cy="%s" rx="%s" ry="%s" fill="%s"' % (f(cx), f(cy), f(rx), f(ry), fill)
    if op is not None:
        s += ' opacity="%s"' % f(op)
    return s + "/>"


def C(cx, cy, r, fill, op=None):
    return E(cx, cy, r, r, fill, op)


def PTH(d, fill, op=None):
    s = '<path d="%s" fill="%s"' % (d, fill)
    if op is not None:
        s += ' opacity="%s"' % f(op)
    return s + "/>"


def LN(d, stroke, w=1.6, op=None):
    s = '<path d="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" stroke-linejoin="round"' % (d, stroke, f(w))
    if op is not None:
        s += ' opacity="%s"' % f(op)
    return s + "/>"


def poly(pts):
    return "M" + " L".join("%s,%s" % (f(p[0]), f(p[1])) for p in pts) + " Z"


class Art:
    def __init__(self):
        self.parts = []
        self.n = 0

    def part(self, shape, fill, inner=(), extra=(), w=2.4, dark=None, light=None, op=None, ink=INK):
        """One part on its own layer: base fill, clipped shading, ink outline, then unclipped extras.
        shape: point list (smoothed) or a path string. dark/light: automatic cel shading from the bbox."""
        self.n += 1
        pid = "p%d" % self.n
        d = shape if isinstance(shape, str) else smooth(shape)
        shades = []
        if not isinstance(shape, str) and (dark or light):
            x0, y0, x1, y1 = bbox(shape)
            w_, h_ = x1 - x0, y1 - y0
            if dark:
                shades.append(E(x1 - w_ * 0.05, y1 - h_ * 0.02, w_ * 0.62, h_ * 0.55, dark))
            if light:
                shades.append(E(x0 + w_ * 0.3, y0 + h_ * 0.26, w_ * 0.22, h_ * 0.16, light))
        shades += list(inner)
        g = ['<g data-layer="%s"%s>' % (pid, (' opacity="%s"' % f(op)) if op is not None else "")]
        g.append('<defs><path id="%s" d="%s"/><clipPath id="c%s"><use href="#%s"/></clipPath></defs>' % (pid, d, pid, pid))
        g.append('<use href="#%s" fill="%s"/>' % (pid, fill))
        if shades:
            g.append('<g clip-path="url(#c%s)">%s</g>' % (pid, "".join(shades)))
        if w > 0:
            g.append('<use href="#%s" fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="round"/>' % (pid, ink, f(w)))
        g += list(extra)
        g.append("</g>")
        self.parts.append("".join(g))

    def flat(self, *elems):
        """Loose shapes on their own layer (glows, lines, small details)."""
        self.n += 1
        self.parts.append('<g data-layer="f%d">%s</g>' % (self.n, "".join(elems)))

    def svg(self, view, pivot, note):
        return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s" data-units="1.5" data-pivot="%s %s">\n'
                '  <!-- ELYMON NPC: %s -->\n  %s\n</svg>\n' % (view, f(pivot[0]), f(pivot[1]), note, "\n  ".join(self.parts)))


# --------------------------------------------------------------------------------------------- building blocks
def capsule(a, b, wa, wb):
    """Rounded limb from a (width wa) to b (width wb) as smooth points."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dy) or 1.0
    ux, uy = dx / L, dy / L
    nx, ny = -uy, ux
    return [(a[0] + nx * wa, a[1] + ny * wa), (b[0] + nx * wb, b[1] + ny * wb), (b[0] + ux * wb, b[1] + uy * wb),
            (b[0] - nx * wb, b[1] - ny * wb), (a[0] - nx * wa, a[1] - ny * wa), (a[0] - ux * wa * 0.6, a[1] - uy * wa * 0.6)]


def eye(x, y, iris, s=1.0, glow=False):
    """Big cartoon eye: dark almond, coloured iris low, two catch-lights."""
    out = [E(x, y, 5.6 * s, 7.2 * s, INK), E(x, y + 1.6 * s, 4.3 * s, 4.9 * s, iris),
           E(x, y + 2.6 * s, 2.6 * s, 2.8 * s, "#1A1012", 0.55)]
    if glow:
        out.insert(0, E(x, y, 8.5 * s, 10 * s, iris, 0.35))
    out += [C(x - 1.9 * s, y - 2.6 * s, 2.3 * s, "#FFFFFF"), C(x + 2.0 * s, y + 3.0 * s, 1.0 * s, "#FFFFFF", 0.85)]
    return out


def lid(x, y, skin, s=1.0):
    return [E(x, y, 6.6 * s, 8.2 * s, skin), LN("M%s,%s Q%s,%s %s,%s" % (f(x - 5.2 * s), f(y + 0.5), f(x), f(y + 4.2 * s), f(x + 5.2 * s), f(y + 0.5)), INK, 1.9 * s)]


def open_mouth(x, y, s=1.0):
    return [PTH(smooth([(x - 5 * s, y - 1), (x, y - 2.2 * s), (x + 5 * s, y - 1), (x + 3.4 * s, y + 4.4 * s), (x, y + 6 * s), (x - 3.4 * s, y + 4.4 * s)]), "#5C1A20"),
            E(x, y + 3.6 * s, 2.8 * s, 1.8 * s, "#E77E86"),
            LN(smooth([(x - 5 * s, y - 1), (x, y - 2.2 * s), (x + 5 * s, y - 1), (x + 3.4 * s, y + 4.4 * s), (x, y + 6 * s), (x - 3.4 * s, y + 4.4 * s)]), INK, 1.4)]


def boots(A, col, dark, light, y=184, spread=11, rx=11, ry=9, cuff=None):
    for side in (-1, 1):
        x = 80 + side * spread
        pts = [(x - rx * 0.8, y - ry * 1.5), (x + rx * 0.8, y - ry * 1.5), (x + rx, y + ry * 0.4), (x + side * 3 + rx * 0.4 * side, y + ry),
               (x - rx * 0.9, y + ry), (x - rx * 1.05, y + ry * 0.2)]
        if side > 0:
            pts = [(2 * x - p[0], p[1]) for p in pts]
        A.part(pts, col, dark=dark, light=light, w=2.2,
               extra=[LN("M%s,%s L%s,%s" % (f(x - rx * 0.75), f(y - ry * 0.9), f(x + rx * 0.75), f(y - ry * 0.9)), cuff, 2.2)] if cuff else [])


def arm(A, sh, hand, sleeve, sdark, paw, pdark, w=8.5, pr=6.6, paw_shape=None, cuff=None):
    A.part(capsule(sh, hand, w, w * 0.8), sleeve, dark=sdark, w=2.2,
           extra=[LN("M%s,%s L%s,%s" % (f(hand[0] - 7), f(hand[1] - 5), f(hand[0] + 7), f(hand[1] - 5)), cuff, 2.4)] if cuff else [])
    if paw is not None:
        A.part(paw_shape or [(hand[0] - pr, hand[1] + 1), (hand[0], hand[1] - pr * 0.8), (hand[0] + pr, hand[1] + 1),
                             (hand[0] + pr * 0.6, hand[1] + pr), (hand[0] - pr * 0.6, hand[1] + pr)], paw, dark=pdark, w=2.0)


def fold(x0, y0, x1, y1, col, w=1.4):
    return LN("M%s,%s Q%s,%s %s,%s" % (f(x0), f(y0), f((x0 + x1) / 2 + 2), f((y0 + y1) / 2), f(x1), f(y1)), col, w)


# canine head (fox / wolf / lynx), front view
def canine_head(A, fur, dark, light, mask, maskdark, ear_in, ear_tip, iris, cheek=True, tufts=False, glow=False, ear_round=False,
                stripe=None, cy=64):
    # ears first (behind the head)
    for s in (-1, 1):
        if ear_round:
            ear = [(80 + s * 16, cy - 24), (80 + s * 30, cy - 50, "c"), (80 + s * 42, cy - 22)]
        else:
            ear = [(80 + s * 15, cy - 26), (80 + s * 34, cy - 56, "c"), (80 + s * 42, cy - 20)]
        ear = ear if s < 0 else ear[::-1]
        inner_pts = [(80 + s * 21, cy - 26), (80 + s * 33, cy - 47, "c"), (80 + s * 37, cy - 24)]
        tip = [(80 + s * 28, cy - 44), (80 + s * 34, cy - 56, "c"), (80 + s * 39, cy - 42)]
        extra = []
        if tufts:
            extra.append(PTH(poly([(80 + s * 32, cy - 52), (80 + s * 33, cy - 72), (80 + s * 37, cy - 52)]), INK))
        A.part(ear, fur, inner=[PTH(smooth(inner_pts), ear_in), PTH(smooth(tip), ear_tip)], w=2.4, extra=extra)
    half = [(80, cy - 33), (64, cy - 31), (50, cy - 22), (43, cy - 8)]
    if cheek:
        half += [(42, cy + 6), (34, cy + 15, "c"), (46, cy + 18), (40, cy + 25, "c"), (55, cy + 27)]
    else:
        half += [(43, cy + 8), (49, cy + 22)]
    half += [(64, cy + 32), (80, cy + 35)]
    head = mirror(half)
    inner = [E(104, cy + 20, 34, 22, dark), E(80, cy + 18, 22, 15, mask), E(86, cy + 24, 14, 8, maskdark),
             E(62, cy - 18, 12, 7, light)]
    if stripe:
        inner += [PTH(smooth([(74, cy - 33), (80, cy - 18, "c"), (86, cy - 33)]), stripe)]
    extra = eye(66, cy + 1, iris, 1.18, glow) + eye(94, cy + 1, iris, 1.18, glow)
    extra += [PTH(smooth([(75, cy + 12), (85, cy + 12), (80, cy + 18, "c")]), INK), C(78, cy + 13, 1.2, "#FFFFFF", 0.7),
              LN("M74,%s Q77,%s 80,%s Q83,%s 86,%s" % (f(cy + 21), f(cy + 24.5), f(cy + 21), f(cy + 24.5), f(cy + 21)), INK, 1.6),
              E(57, cy + 13, 4.5, 2.6, "#F59AA0", 0.55), E(103, cy + 13, 4.5, 2.6, "#F59AA0", 0.55)]
    A.part(head, fur, inner=inner, extra=extra, w=2.6)
    return {"eyes": [(66, cy + 1, 1.18), (94, cy + 1, 1.18)], "mouth": (80, cy + 22), "skin": fur}


def fluffy_tail(pts, fur, dark, tip, tipcut):
    return pts, fur, dark, tip, tipcut


def write(npc, back, body, face, note):
    d = os.path.join(ROOT, npc)
    os.makedirs(d, exist_ok=True)

    def save(name, text):
        with open(os.path.join(d, name), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)

    back_art, back_pivot = back
    save("back.svg", back_art.svg("0 0 160 200", back_pivot, note + " - back"))
    save("body.svg", body.svg("0 0 160 200", FEET, note + " - body"))
    # blink / mouth: a small canvas round the face, pivot = feet (outside it) so it lines up with the body
    xs = [e[0] for e in face["eyes"]] + [face["mouth"][0]]
    ys = [e[1] for e in face["eyes"]] + [face["mouth"][1]]
    vb = "%s %s %s %s" % (f(min(xs) - 14), f(min(ys) - 14), f(max(xs) - min(xs) + 28), f(max(ys) - min(ys) + 28))
    blink = Art()
    els = []
    for (x, y, s), skin in zip(face["eyes"], face.get("lids", [face["skin"]] * len(face["eyes"]))):
        els += lid(x, y, skin, s)
    blink.flat(*els)
    save("blink.svg", blink.svg(vb, FEET, note + " - blink"))
    mouth = Art()
    mouth.flat(*open_mouth(face["mouth"][0], face["mouth"][1], face.get("mouthScale", 1.0)))
    save("mouth.svg", mouth.svg(vb, FEET, note + " - mouth"))


# =============================================================================================== the twelve
def forest_ranger():
    fur, fdark, flight = "#E8823A", "#C25F22", "#F6A866"
    cloak, cdark, clight = "#3F8B3C", "#2A6630", "#6DB55A"
    # back: bushy fox tail (white tip), quiver with arrows, small bow
    B = Art()
    B.part([(40, 150), (22, 138), (12, 116), (18, 98, "c"), (30, 112), (44, 128), (58, 142), (56, 156)], fur,
           inner=[PTH(smooth([(12, 116), (18, 98, "c"), (30, 112), (26, 124), (14, 126)]), "#FFF4E4"), E(50, 150, 14, 10, fdark)], w=2.6)
    B.part(capsule((112, 150), (128, 98), 7, 7), "#7A4A2A", dark="#5A3420", light="#A06A3E", w=2.2,
           extra=[LN("M114,140 L126,104", "#5A3420", 1.2)])
    for i, (x, y) in enumerate([(124, 92), (130, 94), (119, 90)]):
        B.flat(LN("M%s,%s L%s,%s" % (f(x - 3), f(y + 12), f(x), f(y)), "#8A5A30", 2.0),
               PTH(poly([(x - 4, y - 1), (x + 1, y - 9), (x + 4, y + 1)]), ["#E3E6EE", "#D8DCE6", "#C9CED8"][i]))
    B.flat(LN(smooth([(118, 104), (138, 124), (140, 150), (128, 172)], closed=False), "#A0642E", 3.2),
           LN("M118,104 L128,172", "#EDE3C8", 0.9))
    # body
    A = Art()
    boots(A, "#5B3A26", "#3E281A", "#7B5238", y=184, spread=12, cuff="#8A5A36")
    A.part(mirror([(80, 146), (66, 146), (60, 168), (68, 172), (80, 170)]), "#4B3A2A", dark="#35291D", w=2.2)  # trousers
    # cloak front panels (draped over the shoulders, open at the chest)
    A.part(mirror([(80, 98), (58, 100), (44, 116), (38, 150), (34, 168, "c"), (52, 162), (62, 170, "c"), (68, 132), (80, 124)]), cloak,
           inner=[E(46, 140, 10, 26, cdark), E(114, 140, 10, 26, cdark), E(60, 112, 10, 6, clight), E(100, 112, 10, 6, clight)], w=2.6,
           extra=[fold(48, 120, 44, 156, cdark), fold(112, 120, 116, 156, cdark)])
    A.part(mirror([(80, 106), (68, 108), (64, 130), (66, 152), (80, 154)]), "#8A5732", dark="#6A4026", light="#B07A4A", w=2.2,
           extra=[LN("M80,110 L80,150", "#5E3A22", 1.2)])  # tunic
    A.part(mirror([(80, 136), (63, 136), (62, 144), (80, 144)]), "#5A3420", w=1.8,
           extra=[E(80, 140, 4.5, 4.5, "#E3B24C"), C(80, 140, 2, "#FFF0B0")])  # belt + buckle
    A.part([(92, 140), (104, 138), (106, 152), (94, 154)], "#7A4A2A", dark="#5A3420", w=1.8,
           extra=[C(99, 144, 1.6, "#E3B24C")])  # tool pouch
    arm(A, (58, 108), (52, 146), cloak, cdark, fur, fdark)
    arm(A, (102, 108), (108, 146), cloak, cdark, fur, fdark)
    # hood bunched round the neck + leaf clasp
    A.part(mirror([(80, 92), (60, 94), (54, 104), (62, 110), (80, 108)]), cloak, dark=cdark, light=clight, w=2.4,
           extra=[PTH(smooth([(80, 100), (88, 96, "c"), (84, 106)]), "#8FD06A"), PTH(smooth([(80, 100), (72, 96, "c"), (76, 106)]), "#6DB55A"),
                  C(80, 102, 2.6, "#F2C14E")])
    face = canine_head(A, fur, fdark, flight, "#FFF4E4", "#EBD9C2", "#FFD9BE", "#3A2418", "#3E7A3A", cheek=True)
    # leaf tucked behind the left ear
    A.part([(56, 36), (46, 24, "c"), (60, 26)], "#7CC35A", dark="#4E9A3E", w=1.6, extra=[LN("M56,36 L51,28", "#3E7A2E", 1)])
    write("forest_ranger", (B, (46, 146)), A, face, "Forest Ranger (red fox)")


def herbalist():
    cap, capd, capl = "#5E9E4A", "#3F7A36", "#8CC66A"
    stalk, sdark = "#FBF6EC", "#E3D9C6"
    B = Art()
    # herb satchel behind the right hip and the staff behind (glowing lantern-crystal)
    B.part(capsule((124, 182), (122, 92), 3, 3), "#8A5A30", dark="#6A4022", w=2.0)
    B.flat(C(122, 86, 13, "#F4F08A", 0.35), C(122, 86, 8, "#FFF7B0", 0.5))
    B.part([(122, 72, "c"), (130, 86), (122, 100, "c"), (114, 86)], "#E8E25A", dark="#C2B83A", light="#FFFBD0", w=2.0)
    B.part(mirror([(80, 168), (60, 168), (50, 180), (80, 186)]), "#EAE2D0", w=0)  # soft ground glow under the foot
    A = Art()
    # little roots/feet
    for s in (-1, 1):
        A.part([(80 + s * 4, 176), (80 + s * 20, 178), (80 + s * 22, 190), (80 + s * 6, 192)] if s > 0 else
               [(80 + s * 22, 190), (80 + s * 20, 178), (80 + s * 4, 176), (80 + s * 6, 192)], "#C9B48E", dark="#A8916A", w=2.0)
    # round stalk body with a moss cape
    A.part(mirror([(80, 104), (60, 108), (48, 128), (46, 156), (54, 178), (80, 184)]), stalk,
           inner=[E(108, 160, 26, 30, sdark), E(62, 124, 8, 12, "#FFFFFF")], w=2.6,
           extra=[LN("M64,150 Q70,154 74,150", "#D8CCB4", 1.2), LN("M90,164 Q95,168 99,164", "#D8CCB4", 1.2)])
    A.part(mirror([(80, 104), (58, 106), (46, 118), (52, 128), (66, 122), (80, 126)]), "#4F8A3E", dark="#3A6A30", light="#79B25A", w=2.2,
           extra=[C(60, 116, 3, "#F49AC0"), C(100, 118, 3, "#F49AC0"), C(60, 116, 1.2, "#FFE36A"), C(100, 118, 1.2, "#FFE36A")])
    # herb satchel across the body
    A.part([(56, 140), (78, 138), (80, 158), (58, 160)], "#9A6A3A", dark="#77502A", light="#C08A52", w=2.0,
           extra=[LN("M58,147 L78,145", "#6A4424", 1.2), C(68, 152, 2, "#F2C14E")])
    A.flat(LN("M60,124 L100,150", "#77502A", 2.4))
    for lx, ly, c in [(60, 138, "#7CC35A"), (66, 134, "#5FA84A"), (73, 136, "#9AD86E")]:
        A.part([(lx, ly + 4), (lx - 4, ly - 6, "c"), (lx + 4, ly - 4)], c, w=1.4)
    arm(A, (56, 126), (46, 152), stalk, sdark, stalk, sdark, w=7.5)
    arm(A, (104, 126), (118, 140), stalk, sdark, stalk, sdark, w=7.5)
    # face (stalk top) under the cap
    face_pts = mirror([(80, 58), (60, 62), (52, 78), (58, 96), (80, 104)])
    A.part(face_pts, stalk, inner=[E(102, 92, 20, 14, sdark)], w=2.4,
           extra=eye(69, 80, "#4E9A3E", 1.05) + eye(91, 80, "#4E9A3E", 1.05) +
                 [LN("M76,92 Q80,95 84,92", INK, 1.6), E(61, 88, 4, 2.4, "#F59AA0", 0.6), E(99, 88, 4, 2.4, "#F59AA0", 0.6)])
    # the big mushroom cap with moss, spots, flowers
    capshape = mirror([(80, 10), (60, 12), (38, 22), (22, 40), (16, 56), (26, 66), (52, 64), (80, 66)])
    A.part(capshape, cap, inner=[E(110, 56, 44, 22, capd), E(54, 26, 22, 10, capl), E(80, 64, 60, 6, "#2E5A26")], w=2.8,
           extra=[E(46, 38, 6, 4, "#EAF5D2"), E(96, 26, 5, 3.5, "#EAF5D2"), E(118, 44, 7, 4.5, "#EAF5D2"), E(72, 32, 4, 3, "#EAF5D2"),
                  E(30, 52, 4, 3, "#EAF5D2")])
    for fx, fy, pc in [(42, 24, "#F49AC0"), (106, 18, "#FFFFFF"), (126, 34, "#F49AC0")]:
        A.flat(*[C(fx + 4 * math.cos(a), fy + 4 * math.sin(a), 3.2, pc) for a in [0, 1.26, 2.51, 3.77, 5.03]],
               C(fx, fy, 2.4, "#FFD45A"))
    face = {"eyes": [(69, 80, 1.05), (91, 80, 1.05)], "mouth": (80, 92), "skin": stalk, "mouthScale": 0.85}
    write("herbalist", (B, (122, 182)), A, face, "Herbalist (myconid)")


def arctic_explorer():
    fur, fdark, flight = "#EEF4FA", "#C3D2E2", "#FFFFFF"
    coat, codark, colight = "#2E4E86", "#1F3766", "#4C70AC"
    scarf, sdark = "#3A8FD8", "#2669A8"
    B = Art()
    B.part([(52, 148), (30, 150), (18, 134), (22, 114, "c"), (34, 128), (50, 134), (60, 142)], fur,
           inner=[E(30, 140, 16, 10, fdark)], w=2.6)  # fluffy tail
    B.part([(102, 104), (132, 102), (138, 150), (124, 160), (104, 156)], "#6A4E36", dark="#4A3424", light="#8E6A4A", w=2.4,
           extra=[LN("M106,124 L134,122", "#4A3424", 1.4)])  # backpack
    B.part([(98, 96), (140, 92), (142, 104), (100, 108)], "#B63A3A", dark="#8A2626", light="#D86060", w=2.2,
           extra=[LN("M110,95 L111,107", "#7A1E1E", 1.2), LN("M128,93 L129,105", "#7A1E1E", 1.2)])  # bedroll
    A = Art()
    boots(A, "#40362E", "#2A221C", "#5E5046", y=184, spread=12, rx=12, ry=9, cuff="#E9EEF4")
    A.part(mirror([(80, 150), (64, 150), (60, 172), (80, 172)]), "#3B4A66", dark="#2A3650", w=2.2)
    A.part(mirror([(80, 100), (58, 104), (46, 130), (46, 162), (80, 166)]), coat,
           inner=[E(108, 150, 24, 30, codark), E(62, 118, 8, 12, colight)], w=2.6,
           extra=[LN("M80,112 L80,164", "#18294C", 1.6), C(74, 128, 2.2, "#E3B24C"), C(74, 142, 2.2, "#E3B24C"), C(74, 156, 2.2, "#E3B24C")])
    A.part(mirror([(80, 160), (48, 158), (46, 170), (80, 172)]), "#F2F5F9", dark="#C8D4E2", w=2.2)  # fur hem
    A.part(mirror([(80, 136), (48, 134), (47, 142), (80, 144)]), "#5A4434", w=1.8, extra=[E(80, 140, 5, 4.5, "#C9CED8")])
    arm(A, (56, 110), (48, 148), coat, codark, "#5A6A84", "#3E4C64", cuff="#F2F5F9")
    arm(A, (104, 110), (112, 148), coat, codark, "#5A6A84", "#3E4C64", cuff="#F2F5F9")
    # thick scarf + trailing end
    A.part(mirror([(80, 92), (56, 94), (50, 104), (58, 112), (80, 110)]), scarf, dark=sdark, light="#6AB2EA", w=2.4,
           extra=[LN("M60,100 L100,100", sdark, 1.2)])
    A.part([(94, 104), (106, 104), (110, 128), (98, 132)], scarf, dark=sdark, w=2.2,
           extra=[LN("M99,128 L100,136", "#2669A8", 1.6), LN("M104,127 L106,135", "#2669A8", 1.6)])
    face = canine_head(A, fur, fdark, flight, "#FFFFFF", "#E1E9F2", "#D6E4F2", "#8FA4BC", "#3E8FE0", cheek=True, ear_round=False,
                       stripe="#C9D8E8")
    # snow goggles pushed up on the forehead
    A.part(mirror([(80, 36), (64, 34), (56, 42), (64, 50), (80, 46)]), "#4A5468", w=2.0,
           extra=[E(68, 42, 7, 5.5, "#8FD0F4"), E(92, 42, 7, 5.5, "#8FD0F4"), E(66, 40, 3, 2, "#FFFFFF", 0.8), E(90, 40, 3, 2, "#FFFFFF", 0.8)])
    write("arctic_explorer", (B, (52, 146)), A, face, "Arctic Explorer (arctic wolf)")


def crystal_researcher():
    fea, fdark, flight = "#F4F2FA", "#C9C4DE", "#FFFFFF"
    robe, rdark, rlight = "#5A4AB0", "#3E3286", "#7E6ED0"
    ice, icedark, icelight = "#8FD8F8", "#5AAEE0", "#E4F8FF"
    B = Art()
    # staff with the Glacial Crystal (held in the right hand), wing-cape behind
    B.part(mirror([(80, 100), (46, 106), (28, 140), (24, 176), (40, 168), (54, 178), (80, 170)]), rdark,
           inner=[E(40, 150, 10, 24, "#2E2466")], w=2.4)
    B.part(capsule((134, 186), (134, 74), 3.2, 3.2), "#7A5A3E", dark="#5A402A", w=2.0)
    B.flat(C(134, 56, 16, icelight, 0.3), C(134, 56, 10, "#B8ECFF", 0.45))
    B.part([(134, 32, "c"), (144, 50), (140, 70, "c"), (128, 70, "c"), (124, 50)], "#8ED0FF",
           inner=[PTH(poly([(134, 32), (134, 70), (124, 50)]), "#B8E6FF"), PTH(poly([(134, 32), (144, 50), (140, 70), (134, 70)]), "#5E9EE8")], w=2.2,
           extra=[LN("M130,46 L132,38", "#FFFFFF", 1.6)])
    B.part([(126, 64), (120, 52, "c"), (128, 60)], "#B8E6FF", w=1.4)
    B.part([(142, 64), (148, 52, "c"), (141, 60)], "#B8E6FF", w=1.4)
    A = Art()
    # talons
    for s in (-1, 1):
        x = 80 + s * 11
        A.part([(x - 8, 190), (x - 6, 182), (x + 6, 182), (x + 8, 190), (x, 192)], "#E8B84A", dark="#C2902E", w=1.8)
    # round fluffy owl body + robe
    A.part(mirror([(80, 92), (56, 98), (42, 124), (42, 156), (54, 178), (80, 184)]), robe,
           inner=[E(108, 156, 26, 34, rdark), E(60, 120, 8, 14, rlight)], w=2.6,
           extra=[fold(62, 150, 60, 176, rdark), fold(98, 150, 100, 176, rdark), LN("M50,170 Q80,180 110,170", "#C9B8FF", 1.6)])
    A.part(mirror([(80, 100), (66, 104), (62, 126), (68, 150), (80, 156)]), fea,
           inner=[E(92, 140, 12, 16, fdark)], w=2.2,
           extra=[LN("M72,118 Q76,121 80,118 Q84,121 88,118", "#BDB6D6", 1.2), LN("M72,132 Q76,135 80,132 Q84,135 88,132", "#BDB6D6", 1.2)])
    # wing-arms: feathered, the right one holds the staff
    A.part([(56, 104), (42, 120), (38, 148), (46, 156, "c"), (52, 146), (60, 122)], fea, dark=fdark, w=2.2,
           extra=[LN("M44,140 L50,128", "#BDB6D6", 1.2)])
    A.part([(104, 104), (120, 112), (132, 124), (128, 132, "c"), (114, 130), (100, 120)], fea, dark=fdark, w=2.2)
    # crystal growths on the shoulders + clasp
    for sx, sy, s in [(52, 100, -1), (108, 100, 1)]:
        A.flat(C(sx, sy - 6, 9, icelight, 0.35))
        A.part([(sx, sy, "c"), (sx + s * 4, sy - 16, "c"), (sx + s * 9, sy - 2, "c")], ice, dark=icedark, w=1.6)
        A.part([(sx + s * 6, sy + 2, "c"), (sx + s * 13, sy - 9, "c"), (sx + s * 14, sy + 3, "c")], icelight, dark=ice, w=1.4)
    A.part([(80, 98, "c"), (86, 106, "c"), (80, 114, "c"), (74, 106, "c")], ice, light="#FFFFFF", w=1.6)
    # owl head with ear tufts, facial disc, round research glasses, small beak
    half = [(80, 34), (60, 34), (46, 28, "c"), (44, 44), (40, 62), (44, 80), (60, 94), (80, 98)]
    A.part(mirror(half), fea, inner=[E(106, 84, 30, 18, fdark), E(80, 30, 26, 5, "#E2DDF0"), E(58, 46, 10, 6, flight)], w=2.6,
           extra=[E(66, 64, 15, 15, "#FFFFFF"), E(94, 64, 15, 15, "#FFFFFF")] + eye(66, 64, "#F2B33A", 1.15) + eye(94, 64, "#F2B33A", 1.15) +
                 [LN(smooth([(51, 64), (55, 52), (66, 49), (77, 52), (81, 64), (77, 76), (66, 79), (55, 76)]), "#7A6A9A", 2.2),
                  LN(smooth([(79, 64), (83, 52), (94, 49), (105, 52), (109, 64), (105, 76), (94, 79), (83, 76)]), "#7A6A9A", 2.2),
                  LN("M81,62 Q80,58 79,62", "#7A6A9A", 2),
                  PTH(smooth([(75, 72), (85, 72), (80, 84, "c")]), "#E8B84A"), LN(smooth([(75, 72), (85, 72), (80, 84, "c")]), INK, 1.4),
                  E(54, 82, 4, 2.4, "#F59AA0", 0.5), E(106, 82, 4, 2.4, "#F59AA0", 0.5)])
    face = {"eyes": [(66, 64, 1.15), (94, 64, 1.15)], "mouth": (80, 79), "skin": "#FFFFFF", "mouthScale": 0.7}
    write("crystal_researcher", (B, (80, 120)), A, face, "Crystal Researcher (snowy owl)")


def shadow_warden():
    fur, fdark, flight = "#2C2838", "#1B1824", "#4A4460"
    cloak, cdark = "#3A2466", "#24164A"
    glow = "#C68CFF"
    B = Art()
    # long tattered hooded cloak behind, short lynx tail
    B.part(mirror([(80, 96), (50, 100), (32, 130), (24, 170), (32, 184, "c"), (42, 174), (50, 188, "c"), (60, 176), (70, 186, "c"), (80, 178)]),
           cloak, inner=[E(80, 150, 40, 30, cdark), E(46, 120, 8, 20, "#4E3486")], w=2.6)
    B.part([(56, 158), (44, 164), (40, 154), (52, 148)], fur, inner=[E(42, 156, 6, 6, "#121018")], w=2.2)
    A = Art()
    boots(A, "#1E1A26", "#121018", "#3A3448", y=184, spread=11, cuff="#5A3E8A")
    A.part(mirror([(80, 148), (66, 148), (62, 172), (80, 172)]), "#2A2636", dark="#1A1822", w=2.2)
    # light armour: dark leather + steel pauldrons + violet trim
    A.part(mirror([(80, 100), (60, 104), (52, 126), (54, 156), (80, 160)]), "#3A3446",
           inner=[E(104, 146, 20, 24, "#26222E"), E(64, 118, 6, 12, "#55506A")], w=2.6,
           extra=[LN("M66,112 L80,130 L94,112", "#8A5ACC", 1.8), LN("M60,150 L100,150", "#8A5ACC", 1.6)])
    A.part(mirror([(80, 136), (55, 136), (55, 144), (80, 144)]), "#1E1A26", w=1.8, extra=[E(80, 140, 4, 4, glow), C(80, 140, 1.6, "#FFFFFF")])
    # curved dagger at the hip
    A.part([(102, 140), (110, 138), (118, 160), (114, 166, "c"), (108, 150)], "#C9CED8", dark="#9AA0B0", w=1.8)
    A.part(capsule((100, 136), (104, 142), 2.6, 2.6), "#4A3A2A", w=1.4)
    arm(A, (58, 108), (50, 146), "#2C2838", "#1B1824", "#3A3446", "#26222E", cuff="#8A5ACC")
    arm(A, (102, 108), (110, 146), "#2C2838", "#1B1824", "#3A3446", "#26222E", cuff="#8A5ACC")
    for s in (-1, 1):  # pauldrons
        A.part([(80 + s * 14, 100), (80 + s * 30, 100), (80 + s * 34, 112), (80 + s * 24, 116), (80 + s * 14, 110)] if s > 0 else
               [(80 + s * 14, 110), (80 + s * 24, 116), (80 + s * 34, 112), (80 + s * 30, 100), (80 + s * 14, 100)], "#6A6E80",
               dark="#484C5C", light="#9AA0B4", w=2.0)
    # hood down on the shoulders round the neck
    A.part(mirror([(80, 90), (58, 92), (52, 102), (62, 106), (80, 104)]), cloak, dark=cdark, w=2.4,
           extra=[C(80, 100, 3.4, glow), C(80, 100, 1.4, "#FFFFFF")])
    face = canine_head(A, fur, fdark, flight, "#4A4460", "#3A3450", "#5A4A70", "#121018", glow, cheek=True, tufts=True, glow=True)
    face["lids"] = [fur, fur]
    write("shadow_warden", (B, (80, 104)), A, face, "Shadow Warden (black lynx)")


def ancient_scholar():
    fea, fdark, flight = "#28304A", "#1A2034", "#46507A"
    robe, rdark = "#3E2E6A", "#2A1E4E"
    spirit = "#B98CFF"
    B = Art()
    for s in (-1, 1):  # spirit wings, violet light at the tips
        w = [(80 + s * 20, 104), (80 + s * 52, 88), (80 + s * 66, 96), (80 + s * 64, 120), (80 + s * 70, 134, "c"), (80 + s * 56, 132),
             (80 + s * 58, 150, "c"), (80 + s * 44, 142), (80 + s * 24, 140)]
        if s > 0:
            w = w[::-1]
        B.part(w, fea, inner=[E(80 + s * 62, 130, 14, 26, spirit, 0.75), E(80 + s * 58, 100, 10, 8, flight)], w=2.4)
        B.flat(C(80 + s * 66, 136, 6, spirit, 0.4), C(80 + s * 60, 152, 3, spirit, 0.6))
    A = Art()
    for s in (-1, 1):
        x = 80 + s * 10
        A.part([(x - 8, 190), (x - 6, 183), (x + 6, 183), (x + 8, 190), (x, 192)], "#3A3A44", dark="#26262E", w=1.8)
    A.part(mirror([(80, 98), (58, 104), (48, 134), (44, 176), (60, 186), (80, 184)]), robe,
           inner=[E(108, 160, 26, 36, rdark), E(62, 124, 7, 14, "#5A4A8E")], w=2.6,
           extra=[LN("M54,176 Q80,184 106,176", "#D8B04A", 1.8), fold(64, 150, 62, 178, rdark), fold(96, 150, 98, 178, rdark)])
    A.part(mirror([(80, 102), (70, 104), (66, 128), (80, 136)]), "#D8B04A", dark="#B08A30", w=1.8,
           extra=[C(80, 116, 3, spirit), C(80, 116, 1.2, "#FFFFFF")])  # stole
    arm(A, (58, 110), (62, 140), robe, rdark, fea, fdark)
    arm(A, (102, 110), (98, 140), robe, rdark, fea, fdark)
    # open glowing book held in both hands
    A.flat(E(80, 134, 30, 14, spirit, 0.35))
    A.part([(56, 128), (80, 132), (104, 128), (104, 146), (80, 150), (56, 146)], "#6A3A2A", dark="#4A2618", w=2.2)
    A.part([(58, 126), (79, 130), (79, 146), (58, 142)], "#F4EBD2", dark="#DCCDAA", w=1.6,
           extra=[LN("M62,132 L75,134", "#9A8A70", 1), LN("M62,136 L75,138", "#9A8A70", 1), LN("M62,140 L72,141", "#9A8A70", 1)])
    A.part([(81, 130), (102, 126), (102, 142), (81, 146)], "#F4EBD2", dark="#DCCDAA", w=1.6,
           extra=[C(92, 135, 4, spirit, 0.8), LN("M88,135 L96,135 M92,131 L92,139", "#7A4ACC", 1.2)])
    A.flat(C(70, 118, 2.2, spirit, 0.8), C(96, 112, 1.6, spirit, 0.7), C(104, 120, 2.4, spirit, 0.6))
    # raven head: round, long beak, eyes on the sides, glasses
    A.part(mirror([(80, 34), (62, 36), (48, 48), (44, 66), (52, 84), (66, 94), (80, 96)]), fea,
           inner=[E(104, 80, 26, 20, fdark), E(62, 46, 10, 6, flight)], w=2.6,
           extra=eye(64, 62, "#C8A0FF", 1.1, glow=True) + eye(96, 62, "#C8A0FF", 1.1, glow=True) +
                 [LN(smooth([(54, 62), (57, 53), (64, 50), (71, 53), (74, 62), (71, 71), (64, 74), (57, 71)]), "#D8B04A", 2.0),
                  LN(smooth([(86, 62), (89, 53), (96, 50), (103, 53), (106, 62), (103, 71), (96, 74), (89, 71)]), "#D8B04A", 2.0),
                  LN("M74,60 Q80,56 86,60", "#D8B04A", 1.8)])
    A.part([(72, 70), (88, 70), (82, 92, "c"), (78, 92, "c")], "#4A4E60", inner=[PTH(poly([(80, 70), (88, 70), (82, 92)]), "#33364A")], w=2.0)
    # tall scholar hat with a moon charm
    A.part([(50, 44), (110, 44), (100, 36), (94, 4, "c"), (72, 28), (60, 36)], "#2A2246", dark="#1A1432", light="#4A3E74", w=2.4,
           extra=[PTH(smooth([(86, 22), (92, 16), (90, 28)]), "#F2D06A")])
    A.part(mirror([(80, 40), (52, 40), (40, 46), (54, 50), (80, 49)]), "#2A2246", dark="#1A1432", w=2.2,
           extra=[LN("M54,45 L106,45", "#D8B04A", 2)])
    face = {"eyes": [(64, 62, 1.1), (96, 62, 1.1)], "mouth": (80, 88), "skin": fea, "mouthScale": 0.6}
    write("ancient_scholar", (B, (80, 120)), A, face, "Ancient Scholar (spirit raven)")


def human_face(A, skin, sdark, hair, hdark, iris, cy=66, brows=None):
    A.part(mirror([(80, cy - 28), (64, cy - 26), (54, cy - 12), (52, cy + 6), (58, cy + 20), (68, cy + 28), (80, cy + 31)]), skin,
           inner=[E(98, cy + 20, 20, 14, sdark)], w=2.4,
           extra=eye(70, cy + 4, iris, 1.0) + eye(90, cy + 4, iris, 1.0) +
                 [LN("M77,%s Q80,%s 83,%s" % (f(cy + 20), f(cy + 22.5), f(cy + 20)), INK, 1.6), LN("M80,%s L79,%s" % (f(cy + 11), f(cy + 15)), sdark, 1.4),
                  E(62, cy + 15, 4, 2.4, "#F08A80", 0.5), E(98, cy + 15, 4, 2.4, "#F08A80", 0.5)] +
                 ([LN("M64,%s Q70,%s 75,%s" % (f(cy - 5), f(cy - 8), f(cy - 5)), brows, 2), LN("M85,%s Q90,%s 96,%s" % (f(cy - 5), f(cy - 8), f(cy - 5)), brows, 2)] if brows else []))
    for s in (-1, 1):
        A.part([(80 + s * 26, cy), (80 + s * 31, cy + 2), (80 + s * 29, cy + 10), (80 + s * 25, cy + 10)], skin, dark=sdark, w=1.8)
    return {"eyes": [(70, cy + 4, 1.0), (90, cy + 4, 1.0)], "mouth": (80, cy + 20), "skin": skin, "mouthScale": 0.8}


def desert_merchant():
    skin, sdark = "#E2A878", "#C08458"
    wrap, wdark, wlight = "#E9D2A4", "#C9AE7A", "#FBEACB"
    vest, vdark = "#2F5E9E", "#1F4276"
    gold = "#E8B84A"
    B = Art()
    # huge pack of goods: frame, rolled rug, pots, a lantern
    B.part([(40, 30, "c"), (120, 30, "c"), (126, 150, "c"), (34, 150, "c")], "#8A5A34", dark="#6A4022", light="#B07A4A", w=2.6,
           extra=[LN("M38,70 L122,70", "#5A3418", 1.4), LN("M36,104 L124,104", "#5A3418", 1.4), LN("M35,128 L125,128", "#5A3418", 1.4)])
    B.part([(28, 14), (132, 14), (134, 30), (26, 30)], "#B8423A", dark="#8A2A26", w=2.2,
           extra=[LN("M28,22 L132,22", gold, 1.6), LN("M50,14 L50,30 M80,14 L80,30 M110,14 L110,30", "#7A1E1E", 1.0)])
    B.part([(22, 52), (38, 50), (42, 66), (36, 74), (24, 74), (18, 64)], "#C9743A", dark="#A0542A", light="#E8A060", w=2.0,
           extra=[E(30, 52, 7, 2.6, "#7A3E1E")])
    B.part([(122, 46), (138, 46), (142, 72), (118, 72)], "#4E8A7A", dark="#386A5C", light="#76B2A0", w=2.0,
           extra=[E(130, 46, 8, 2.6, "#2A4A40")])
    B.flat(C(126, 120, 10, "#FFD870", 0.35))
    B.part([(120, 110), (132, 110), (134, 128), (118, 128)], gold, dark="#C2902E", w=1.8, extra=[C(126, 119, 3.5, "#FFF2B0")])
    A = Art()
    boots(A, "#7A5A3A", "#5A3E26", "#9A7A52", y=184, spread=12, cuff=gold)
    A.part(mirror([(80, 140), (60, 140), (54, 174), (68, 176), (80, 168)]), "#D8C49A", dark="#B8A276", w=2.2,
           extra=[fold(64, 150, 62, 170, "#B8A276"), fold(96, 150, 98, 170, "#B8A276")])  # baggy trousers
    A.part(mirror([(80, 100), (60, 104), (52, 128), (54, 146), (80, 148)]), "#F2E6CE", dark="#D8C8A6", w=2.4)
    A.part(mirror([(80, 104), (62, 104), (56, 128), (60, 148), (70, 150), (72, 112)]), vest, dark=vdark, light="#4A7AC0", w=2.4,
           extra=[LN("M70,112 L70,148 M90,112 L90,148", gold, 1.8), C(66, 126, 1.6, gold), C(94, 126, 1.6, gold)])
    A.part(mirror([(80, 132), (54, 132), (54, 142), (80, 142)]), "#B8423A", w=1.8, extra=[E(80, 137, 4.5, 4, gold)])  # sash
    A.part([(96, 142), (108, 140), (110, 156), (98, 158)], "#8A5A34", dark="#6A4022", w=1.8, extra=[C(103, 147, 2.4, gold)])  # coin purse
    A.flat(LN("M60,104 L104,140", "#6A4022", 2.6))  # pack strap
    arm(A, (58, 108), (50, 144), "#F2E6CE", "#D8C8A6", skin, sdark, cuff=gold)
    arm(A, (102, 108), (110, 144), "#F2E6CE", "#D8C8A6", skin, sdark, cuff=gold)
    # blue scarf round the neck
    A.part(mirror([(80, 92), (60, 94), (56, 102), (64, 108), (80, 106)]), "#3A7AC8", dark="#2A5A98", w=2.2)
    face = human_face(A, skin, sdark, "#2A1E16", "#1A120C", "#6A4A2A", brows="#3A2A1E")
    # head wrap (turban hood) with a gold jewel + earrings
    A.part(mirror([(80, 26), (60, 28), (48, 40), (46, 58), (52, 64), (58, 50), (68, 46), (80, 46)]), wrap,
           inner=[E(108, 56, 22, 16, wdark), E(62, 34, 12, 6, wlight)], w=2.6,
           extra=[LN("M52,52 Q80,38 108,52", wdark, 1.6), LN("M56,42 Q80,30 104,42", wdark, 1.4)])
    A.part([(80, 34, "c"), (85, 40, "c"), (80, 46, "c"), (75, 40, "c")], "#3AB0C8", light="#B8F0FF", w=1.6)
    A.flat(C(53, 79, 2.6, gold), C(107, 79, 2.6, gold))
    A.flat(LN("M60,58 Q66,52 74,56", "#2A1E16", 3), LN("M86,56 Q94,52 100,58", "#2A1E16", 3))  # hair at the brow
    write("desert_merchant", (B, (80, 110)), A, face, "Desert Merchant (human)")


def treasure_hunter():
    shell, shdark, shlight = "#C88A2E", "#9A5E1A", "#F2C25A"
    body, bdark = "#7A4E2A", "#5A361C"
    B = Art()
    # iridescent wing-case shell on the back
    B.part(mirror([(80, 92), (54, 96), (36, 120), (34, 156), (48, 176), (80, 180)]), shell,
           inner=[E(108, 156, 28, 30, shdark), E(56, 116, 12, 20, shlight), E(80, 136, 3, 44, "#6A3A10")], w=2.6,
           extra=[LN("M80,94 L80,178", "#5A2E0A", 1.6), E(58, 128, 4, 8, "#8FE0C8", 0.5), E(102, 128, 4, 8, "#8FE0C8", 0.5)])
    # the shovel, held upright in the right hand
    B.part(capsule((120, 164), (122, 84), 3, 3), "#8A5A30", dark="#6A4022", w=2.0)
    B.part([(112, 160), (132, 160), (130, 182), (122, 192, "c"), (114, 182)], "#9AA4B4", dark="#6E7888", light="#D8DEE8", w=2.2)
    B.part([(116, 82), (128, 82), (128, 88), (116, 88)], "#6A4022", w=1.6)
    A = Art()
    for s in (-1, 1):  # stubby beetle legs
        x = 80 + s * 12
        A.part([(x - 7, 192), (x - 5, 176), (x + 5, 176), (x + 7, 192)], "#3A2A1A", dark="#24180E", w=2.0)
    # round body + leather explorer vest
    A.part(mirror([(80, 98), (60, 102), (50, 124), (50, 160), (60, 178), (80, 182)]), "#E8C27A",
           inner=[E(104, 160, 22, 28, "#C9A05A")], w=2.6,
           extra=[LN("M64,150 Q80,156 96,150", "#C9A05A", 1.4), LN("M66,164 Q80,170 94,164", "#C9A05A", 1.4)])
    A.part(mirror([(80, 104), (62, 104), (54, 126), (58, 150), (72, 154), (74, 112)]), body, dark=bdark, light="#9A6A3E", w=2.4,
           extra=[C(66, 122, 1.8, "#E3B24C"), C(94, 122, 1.8, "#E3B24C"), LN("M66,138 L74,138 M86,138 L94,138", "#4A2A14", 1.4)])
    A.part(mirror([(80, 140), (52, 140), (52, 148), (80, 148)]), "#4A2E18", w=1.8, extra=[E(80, 144, 4, 4, "#E8B84A")])
    A.part([(56, 148), (68, 146), (68, 162), (56, 162)], "#6A4022", dark="#4A2A14", w=1.6, extra=[C(62, 152, 1.6, "#E8B84A")])
    # four arms: the lower pair small, the upper pair holds the shovel / a gold coin
    arm(A, (60, 112), (52, 142), "#E8C27A", "#C9A05A", "#3A2A1A", "#24180E", w=7)
    arm(A, (100, 112), (114, 126), "#E8C27A", "#C9A05A", "#3A2A1A", "#24180E", w=7)
    arm(A, (60, 150), (50, 166), "#E8C27A", "#C9A05A", "#3A2A1A", "#24180E", w=5, pr=5)
    A.part([(44, 142), (50, 136), (56, 142), (50, 148)], "#F2C94A", light="#FFF2B0", w=1.6,
           extra=[LN("M48,142 L52,142", "#B8862A", 1.2)])
    # scarab head: rounded, horn, antennae, mandibles
    A.part(mirror([(80, 44), (62, 46), (50, 58), (48, 76), (56, 92), (80, 100)]), shell,
           inner=[E(102, 88, 22, 16, shdark), E(62, 56, 10, 6, shlight)], w=2.6,
           extra=eye(68, 72, "#3AC8B0", 1.15) + eye(92, 72, "#3AC8B0", 1.15) +
                 [LN("M76,90 Q80,93 84,90", INK, 1.6)])
    for s in (-1, 1):
        A.part([(80 + s * 6, 96), (80 + s * 14, 98), (80 + s * 16, 106, "c"), (80 + s * 8, 102)] if s > 0 else
               [(80 + s * 8, 102), (80 + s * 16, 106, "c"), (80 + s * 14, 98), (80 + s * 6, 96)], "#5A3A1A", w=1.6)
        A.flat(LN(smooth([(80 + s * 10, 48), (80 + s * 18, 30), (80 + s * 30, 22)], closed=False), INK, 2.2),
               C(80 + s * 31, 21, 3.5, shlight), LN("M%s,21 m0,0" % f(80 + s * 31), INK, 0))
    A.part([(74, 50), (86, 50), (88, 30), (84, 16, "c"), (78, 30)], shell, dark=shdark, light=shlight, w=2.2)
    # explorer hat + goggles
    A.part(mirror([(80, 26), (64, 28), (58, 44), (80, 46)]), "#7A5434", dark="#5A3A22", light="#9A7450", w=2.4,
           extra=[LN("M60,40 L100,40", "#4A2E18", 3)])
    A.part(mirror([(80, 44), (46, 46), (40, 52), (80, 54)]), "#6A4628", dark="#4A3018", w=2.2)
    A.part(mirror([(80, 34), (68, 30), (60, 36), (66, 44), (80, 42)]), "#5A5E6E", w=1.8,
           extra=[E(68, 37, 6, 5, "#F2C25A"), E(92, 37, 6, 5, "#F2C25A"), E(66, 35, 2.4, 1.6, "#FFFFFF", 0.8), E(90, 35, 2.4, 1.6, "#FFFFFF", 0.8)])
    face = {"eyes": [(68, 72, 1.15), (92, 72, 1.15)], "mouth": (80, 91), "skin": shell, "mouthScale": 0.75}
    write("treasure_hunter", (B, (80, 136)), A, face, "Treasure Hunter (desert scarab)")


def sea_explorer():
    fur, fdark, flight = "#8A5A3A", "#6A4028", "#AE7A54"
    cream = "#F2DCC2"
    navy, ndark, nlight = "#24387A", "#16265A", "#3A56A4"
    B = Art()
    B.part([(56, 166), (34, 170), (18, 160), (20, 146, "c"), (36, 152), (58, 154)], fur, dark=fdark, w=2.6)  # thick otter tail
    A = Art()
    boots(A, "#3A2A22", "#241A14", "#5A4438", y=185, spread=11, rx=10.5, ry=8.5)
    A.part(mirror([(80, 150), (66, 150), (62, 172), (80, 172)]), "#E9ECF2", dark="#C8CEDA", w=2.2)  # white trousers
    A.part(mirror([(80, 100), (58, 104), (48, 130), (48, 162), (80, 164)]), navy,
           inner=[E(106, 152, 22, 26, ndark), E(62, 118, 7, 12, nlight)], w=2.6,
           extra=[LN("M80,108 L80,162", "#0E1A40", 1.4)] + [C(x, y, 2.2, "#E8B84A") for x in (72, 88) for y in (122, 136, 150)])
    A.part(mirror([(80, 140), (49, 140), (49, 147), (80, 147)]), "#5A3A22", w=1.8, extra=[E(80, 143.5, 4.5, 4, "#E8B84A")])
    A.part(mirror([(80, 98), (62, 100), (60, 108), (72, 116), (80, 112)]), "#FFFFFF", dark="#D8DEE8", w=2.2,
           extra=[PTH(poly([(76, 112), (84, 112), (80, 124)]), "#D84A4A"), LN(poly([(76, 112), (84, 112), (80, 124)]), INK, 1.4)])
    arm(A, (58, 108), (50, 144), navy, ndark, fur, fdark, cuff="#E8B84A")
    # right arm raised: spyglass to the side
    arm(A, (102, 108), (118, 120), navy, ndark, fur, fdark, cuff="#E8B84A")
    A.part(capsule((116, 124), (140, 104), 4.2, 5.5), "#C99A3A", dark="#9A6E22", light="#F2D07A", w=2.0,
           extra=[LN("M124,119 L127,123 M131,113 L134,117", "#7A5018", 1.6), E(140, 104, 4, 5, "#8FD0F4")])
    # otter head: round, small round ears, cream muzzle, whiskers
    for s in (-1, 1):
        A.part([(80 + s * 28, 44), (80 + s * 36, 36), (80 + s * 42, 46), (80 + s * 36, 54)], fur, inner=[E(80 + s * 36, 45, 4, 4, "#5A3420")], w=2.2)
    A.part(mirror([(80, 32), (62, 34), (48, 46), (44, 64), (50, 82), (64, 94), (80, 97)]), fur,
           inner=[E(104, 82, 26, 20, fdark), E(80, 80, 22, 15, cream), E(62, 46, 10, 6, flight)], w=2.6,
           extra=eye(67, 62, "#3A2A1E", 1.1) + eye(93, 62, "#3A2A1E", 1.1) +
                 [E(80, 74, 6, 4, INK), C(78, 72.5, 1.4, "#FFFFFF", 0.7), LN("M74,82 Q77,85 80,82 Q83,85 86,82", INK, 1.6),
                  LN("M66,78 L52,76 M66,81 L52,82", "#5A4030", 1), LN("M94,78 L108,76 M94,81 L108,82", "#5A4030", 1),
                  E(58, 72, 4, 2.4, "#F59AA0", 0.5), E(102, 72, 4, 2.4, "#F59AA0", 0.5)])
    # navy expedition cap with a gold anchor
    A.part(mirror([(80, 22), (62, 24), (52, 34), (50, 44), (80, 46)]), navy, dark=ndark, light=nlight, w=2.4,
           extra=[LN("M52,40 L108,40", "#E8B84A", 2)])
    A.part(mirror([(80, 42), (56, 42), (50, 48), (80, 50)]), "#1A1A24", w=2.0)
    A.flat(LN("M80,26 L80,36 M76,29 L84,29 M75,34 Q80,38 85,34", "#E8B84A", 1.6))
    face = {"eyes": [(67, 62, 1.1), (93, 62, 1.1)], "mouth": (80, 83), "skin": fur, "lids": [fur, fur], "mouthScale": 0.8}
    write("sea_explorer", (B, (56, 160)), A, face, "Sea Explorer (sea otter)")


def marine_researcher():
    water, wdark, wlight = "#6FD2E8", "#3FA8CC", "#C8F4FF"
    hair, hdark = "#8C8AF0", "#6A62D2"
    B = Art()
    # long wave hair behind + floating tidal shards
    B.part(mirror([(80, 34), (54, 40), (38, 70), (34, 110), (40, 138), (30, 152, "c"), (48, 146), (56, 120), (80, 110)]), hair,
           inner=[E(46, 110, 10, 30, hdark), E(114, 110, 10, 30, hdark)], w=2.4, op=0.95)
    for sx, sy, s in [(30, 96, 1.0), (132, 90, 0.8), (138, 126, 0.6)]:
        B.flat(C(sx, sy, 8 * s, wlight, 0.35))
        B.part([(sx, sy - 10 * s, "c"), (sx + 5 * s, sy, "c"), (sx, sy + 10 * s, "c"), (sx - 5 * s, sy, "c")], "#9AE6FF", light="#FFFFFF", w=1.4)
    A = Art()
    # flowing wave skirt that turns to droplets
    A.part(mirror([(80, 136), (60, 136), (48, 160), (40, 182), (52, 178), (58, 190, "c"), (68, 180), (80, 188)]), water,
           inner=[E(104, 172, 22, 18, wdark), E(62, 150, 8, 10, wlight)], w=2.4, op=0.9,
           extra=[LN("M48,170 Q56,164 64,170 Q72,176 80,170 Q88,164 96,170 Q104,176 112,170", "#FFFFFF", 1.6, 0.8)])
    A.flat(C(48, 192, 2.4, water, 0.8), C(108, 192, 3, water, 0.8), C(96, 196, 1.8, water, 0.7))
    A.part(mirror([(80, 98), (66, 102), (60, 120), (62, 140), (80, 142)]), water,
           inner=[E(96, 132, 12, 14, wdark), E(70, 110, 5, 7, wlight)], w=2.4, op=0.92)
    A.part(mirror([(80, 108), (66, 108), (62, 126), (80, 128)]), "#F4FAFF", dark="#D2E4F2", w=2.0,
           extra=[LN("M66,118 Q80,124 94,118", "#9ACCE8", 1.2)])  # white researcher's blouse
    arm(A, (66, 108), (70, 134), water, wdark, water, wdark, w=6.5)
    arm(A, (94, 108), (90, 134), water, wdark, water, wdark, w=6.5)
    # the Tidal Crystal cupped in both hands
    A.flat(C(80, 130, 14, wlight, 0.45))
    A.part([(80, 116, "c"), (88, 130, "c"), (80, 144, "c"), (72, 130, "c")], "#5EC8F4",
           inner=[PTH(poly([(80, 116), (80, 144), (72, 130)]), "#A8EAFF")], w=1.8, extra=[LN("M77,124 L79,120", "#FFFFFF", 1.4)])
    # water-drop head with glowing eyes and bangs like breaking waves
    A.part(mirror([(80, 34), (64, 40), (54, 56), (54, 76), (62, 90), (80, 98)]), water,
           inner=[E(98, 86, 18, 14, wdark), E(66, 50, 8, 6, wlight)], w=2.4, op=0.95,
           extra=eye(70, 70, "#2A6AD8", 1.15, glow=True) + eye(90, 70, "#2A6AD8", 1.15, glow=True) +
                 [LN("M77,86 Q80,88.5 83,86", INK, 1.5), E(61, 80, 4, 2.2, "#F59AA0", 0.45), E(99, 80, 4, 2.2, "#F59AA0", 0.45)])
    A.part([(54, 62), (58, 44), (72, 36), (88, 36), (102, 44), (106, 62), (98, 52, "c"), (92, 60, "c"), (84, 50, "c"), (76, 60, "c"), (68, 50, "c"), (62, 60, "c")],
           hair, dark=hdark, light="#B8B6FF", w=2.2)
    # wide white sun hat with a red band and a shell
    A.part(mirror([(80, 40), (52, 40), (28, 46), (24, 52), (44, 56), (80, 54)]), "#F6F4EE", dark="#D8D2C6", w=2.4)
    A.part(mirror([(80, 12), (64, 14), (56, 26), (54, 42), (80, 44)]), "#F6F4EE", dark="#D8D2C6", light="#FFFFFF", w=2.4,
           extra=[PTH(smooth(mirror([(80, 34), (55, 35), (54, 42), (80, 44)])), "#D84A4A")])
    A.part([(96, 30), (104, 24), (110, 32), (104, 38)], "#F8C8D8", dark="#E09AB4", w=1.4,
           extra=[LN("M100,30 L106,30 M101,34 L106,33", "#C87A98", 0.9)])
    face = {"eyes": [(70, 70, 1.15), (90, 70, 1.15)], "mouth": (80, 86), "skin": water, "mouthScale": 0.75}
    write("marine_researcher", (B, (80, 60)), A, face, "Marine Researcher (tide sprite)")


def flame_sentinel():
    sc, scd, scl = "#D2382E", "#A0221E", "#F0685A"
    basalt, bdark, blight = "#3A3236", "#262024", "#5A5056"
    lava = "#FF9A30"
    B = Art()
    for s in (-1, 1):  # small bat wings
        w = [(80 + s * 18, 104), (80 + s * 44, 76), (80 + s * 66, 70, "c"), (80 + s * 62, 92), (80 + s * 70, 108, "c"), (80 + s * 56, 108),
             (80 + s * 58, 124, "c"), (80 + s * 40, 118), (80 + s * 22, 124)]
        if s > 0:
            w = w[::-1]
        B.part(w, sc, inner=[E(80 + s * 56, 100, 18, 22, "#8A1E2A"), E(80 + s * 40, 86, 8, 6, scl)], w=2.4,
               extra=[LN("M%s,104 L%s,74" % (f(80 + s * 22), f(80 + s * 62)), "#7A1820", 1.4)])
    B.part([(62, 166), (40, 176), (26, 172), (14, 158, "c"), (32, 164), (56, 156)], sc, dark=scd, w=2.4)  # tail
    B.flat(C(16, 154, 8, lava, 0.4))
    B.part([(14, 160, "c"), (8, 146, "c"), (18, 150), (22, 140, "c"), (24, 156)], "#FFB040", light="#FFF2A0", w=1.4)
    A = Art()
    boots(A, basalt, bdark, blight, y=184, spread=12, rx=12, ry=9)
    A.part(mirror([(80, 148), (64, 148), (60, 172), (80, 172)]), scd, dark="#7A1818", w=2.2)
    # volcanic stone armour with glowing lava cracks
    A.part(mirror([(80, 98), (56, 102), (46, 128), (50, 156), (80, 160)]), basalt,
           inner=[E(106, 146, 22, 26, bdark), E(62, 116, 8, 12, blight)], w=2.6,
           extra=[LN("M64,112 L70,124 L66,136 L72,150", lava, 1.6), LN("M96,110 L90,122 L96,134", lava, 1.6),
                  LN("M64,112 L70,124 L66,136 L72,150", "#FFE070", 0.6), C(80, 122, 5, lava), C(80, 122, 2.4, "#FFF2A0")])
    A.part(mirror([(80, 136), (50, 136), (50, 144), (80, 144)]), "#6A2A1A", w=1.8, extra=[E(80, 140, 4.5, 4, "#E8B84A")])
    A.part(mirror([(80, 144), (66, 144), (64, 164), (80, 168)]), "#8A1E20", dark="#6A1418", w=2.0)  # tabard
    arm(A, (56, 108), (48, 146), basalt, bdark, sc, scd)
    arm(A, (104, 108), (114, 132), basalt, bdark, sc, scd)
    for s in (-1, 1):  # spiked pauldrons
        pts = [(80 + s * 14, 100), (80 + s * 34, 96), (80 + s * 40, 84, "c"), (80 + s * 40, 106), (80 + s * 26, 114), (80 + s * 14, 110)]
        A.part(pts if s > 0 else pts[::-1], basalt, dark=bdark, light=blight, w=2.2, extra=[LN("M%s,104 L%s,108" % (f(80 + s * 24), f(80 + s * 32)), lava, 1.4)])
    # halberd with an ember blade (right hand)
    A.part(capsule((116, 188), (118, 52), 2.8, 2.8), "#4A3428", dark="#2E2018", w=1.8)
    A.flat(C(122, 58, 14, lava, 0.3))
    A.part([(118, 46, "c"), (134, 52), (132, 70, "c"), (120, 66)], "#FFB040", dark="#E06A1E", light="#FFF2A0", w=2.0)
    A.part([(118, 30, "c"), (122, 46), (114, 46)], "#C9CED8", dark="#9AA0B0", w=1.6)
    # drake head: horns, cheek frills, snout
    for s in (-1, 1):
        horn = [(80 + s * 18, 42), (80 + s * 34, 24), (80 + s * 46, 4, "c"), (80 + s * 40, 26), (80 + s * 28, 46)]
        A.part(horn if s > 0 else horn[::-1], "#2A2228", light="#6A5A60", w=2.2)
        frill = [(80 + s * 30, 66), (80 + s * 48, 58, "c"), (80 + s * 40, 72), (80 + s * 50, 80, "c"), (80 + s * 32, 82)]
        A.part(frill if s > 0 else frill[::-1], "#E8B84A", dark="#C2902E", w=1.8)
    A.part(mirror([(80, 36), (62, 38), (50, 50), (48, 68), (56, 84), (68, 94), (80, 96)]), sc,
           inner=[E(104, 84, 26, 18, scd), E(80, 85, 13, 8, "#E8705A"), E(62, 48, 10, 6, scl)], w=2.6,
           extra=eye(66, 64, "#FFC23A", 1.1) + eye(94, 64, "#FFC23A", 1.1) +
                 [LN("M66,58 L66,70", INK, 2.2), LN("M94,58 L94,70", INK, 2.2),
                  E(76, 83, 1.2, 0.8, INK), E(84, 83, 1.2, 0.8, INK), LN("M72,88 Q80,92 88,88", INK, 1.6),
                  LN("M60,54 L72,58", INK, 2), LN("M100,54 L88,58", INK, 2)])
    face = {"eyes": [(66, 64, 1.1), (94, 64, 1.1)], "mouth": (80, 89), "skin": sc, "mouthScale": 0.85}
    write("flame_sentinel", (B, (80, 104)), A, face, "Flame Sentinel (ember drake)")


def dragon_hunter():
    skin, sdark = "#D99A70", "#B87850"
    steel, stdark, stlight = "#4A4E5C", "#30333E", "#7A808E"
    cape, cdark = "#7A1A20", "#561014"
    B = Art()
    B.part(mirror([(80, 96), (50, 100), (34, 134), (26, 180), (40, 188, "c"), (52, 178), (66, 188, "c"), (80, 180)]), cape,
           inner=[E(80, 160, 40, 30, cdark), E(48, 124, 7, 18, "#9A2A2E")], w=2.6)
    # great glaive with a dragon-fang blade, held upright in the left hand
    B.part(capsule((40, 190), (38, 40), 3, 3), "#5A3E2A", dark="#3A281A", w=2.0)
    B.part([(38, 10, "c"), (50, 30), (46, 52), (38, 46), (30, 52), (26, 30)], "#E8E2D2", dark="#C2B89E", light="#FFFFFF", w=2.2,
           extra=[LN("M38,16 L38,44", "#B8AE94", 1.2)])
    B.part([(28, 50), (48, 50), (46, 58), (30, 58)], "#C9A040", w=1.6)
    A = Art()
    boots(A, "#3A2A22", "#241A14", "#5A4438", y=184, spread=12, rx=12, ry=9, cuff="#C9A040")
    A.part(mirror([(80, 148), (64, 148), (60, 172), (80, 172)]), "#4A3A30", dark="#342820", w=2.2)
    # heat-proof armour: dark steel plates over orange quilted cloth
    A.part(mirror([(80, 100), (58, 104), (50, 130), (52, 158), (80, 162)]), "#C8642A",
           inner=[E(104, 150, 20, 26, "#A04A1E")], w=2.6,
           extra=[LN("M56,140 L104,140 M56,150 L104,150", "#8A3A16", 1.2)])
    A.part(mirror([(80, 102), (62, 104), (58, 132), (80, 136)]), steel, dark=stdark, light=stlight, w=2.4,
           extra=[LN("M66,116 L94,116 M64,126 L96,126", "#24262E", 1.2), C(80, 110, 3, "#C9A040")])
    A.part(mirror([(80, 136), (52, 136), (52, 144), (80, 144)]), "#3A2418", w=1.8, extra=[E(80, 140, 4.5, 4, "#C9A040")])
    # hunting bag + a fang trophy
    A.part([(94, 144), (110, 142), (112, 160), (96, 162)], "#6A4A30", dark="#4A3220", w=1.8,
           extra=[PTH(smooth([(100, 160), (104, 172, "c"), (106, 160)]), "#F2ECDC"), LN(smooth([(100, 160), (104, 172, "c"), (106, 160)]), INK, 1.2)])
    A.flat(LN("M62,104 L108,142", "#4A3220", 2.4))
    arm(A, (58, 108), (42, 140), steel, stdark, "#4A3A30", "#342820")
    arm(A, (102, 108), (110, 146), steel, stdark, "#4A3A30", "#342820")
    for s in (-1, 1):  # pauldron made from dragon scale
        pts = [(80 + s * 14, 98), (80 + s * 34, 98), (80 + s * 38, 110), (80 + s * 28, 116), (80 + s * 14, 108)]
        A.part(pts if s > 0 else pts[::-1], "#8A1E22", dark="#5A1014", light="#C2443E", w=2.2,
               extra=[LN("M%s,104 Q%s,108 %s,110" % (f(80 + s * 20), f(80 + s * 26), f(80 + s * 32)), "#5A1014", 1.2)])
    # red scarf
    A.part(mirror([(80, 90), (60, 92), (56, 102), (64, 108), (80, 106)]), "#C2302E", dark="#8A1E20", w=2.2)
    face = human_face(A, skin, sdark, "#1E1A22", "#121016", "#C2582A", brows="#1E1A22")
    A.flat(LN("M95,58 L100,70", "#A85A40", 1.6))  # a scar over the right eye
    # spiky dark hair + headband
    A.part([(50, 54), (52, 36), (60, 22), (66, 30), (74, 14, "c"), (80, 28), (90, 14, "c"), (94, 28), (104, 22, "c"), (106, 40), (110, 56),
            (100, 46), (90, 48), (80, 44), (68, 48), (58, 46)], "#26222C", dark="#16141A", light="#4A4456", w=2.4)
    A.part(mirror([(80, 44), (54, 46), (52, 52), (80, 50)]), "#C2302E", w=1.8)
    write("dragon_hunter", (B, (80, 110)), A, face, "Dragon Hunter (human)")


if __name__ == "__main__":
    for fn in (forest_ranger, herbalist, arctic_explorer, crystal_researcher, shadow_warden, ancient_scholar,
               desert_merchant, treasure_hunter, sea_explorer, marine_researcher, flame_sentinel, dragon_hunter):
        fn()
    print("wrote 12 NPCs to", ROOT)
