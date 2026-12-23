"""ELYMON mouse cursor (2026-12-22): a chubby fantasy arrow, ivory blade in a warm gold rim with a celestial crystal.

Writes assets/svg/ui/cursor.svg (default) and cursor_hover.svg (same outline, brighter: cross-faded over a control).
data-pivot = the outer edge of the point = the hotspot; both share one viewBox, so the states never shift.
Drawn by src/ui/Cursor.cpp.
SvgLite rules: paths only, no arcs, no gradients. Ink #2B1D1A.
Run: python tools/gen_cursor_svg.py </dev/null
"""
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "ui")
INK = "#2B1D1A"
VIEW = "-26 -26 144 144"

# Upright arrow, point at (0,0), 1 unit = 1 SVG unit; the group is turned so it points up-left.
RIM = ("M0,0 C4.5,0 7,4 10,10 C19,30 30,49 41,67 C47,78 39,87 28,83 C23,81 18.5,79.5 15,78.5 L15,103 "
       "C15,117 -15,117 -15,103 L-15,78.5 C-18.5,79.5 -23,81 -28,83 C-39,87 -47,78 -41,67 C-30,49 -19,30 -10,10 C-7,4 -4.5,0 0,0 Z")
RIM_RIGHT = RIM.split(" C-14")[0].split(" C15,117")[0] + " C15,112 7,113.5 0,113.5 Z"  # its shaded half
BLADE = ("M0,9 C2.6,9 4,12 5.6,15.5 C14,35 24.5,53.5 35,70.5 C38,76 34.5,78.5 29,76.5 C21,73.5 12,71 8.5,70.5 L8.5,102 "
         "C8.5,109 -8.5,109 -8.5,102 L-8.5,70.5 C-12,71 -21,73.5 -29,76.5 C-34.5,78.5 -38,76 -35,70.5 C-24.5,53.5 -14,35 -5.6,15.5 C-4,12 -2.6,9 0,9 Z")
GEM = "M0,36 L11.5,52 L0,70 L-11.5,52 Z"


def p(d, fill="none", stroke=None, w=0.0):
    s = '<path d="%s" fill="%s"' % (d, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g" stroke-linejoin="round" stroke-linecap="round"' % (stroke, w)
    return s + "/>\n"


def arrow(c):
    b = p(RIM, INK, INK, 12)                                             # ink edge: reads on light ground
    b += p(RIM, c["gold"])
    b += p(RIM_RIGHT, c["gold_dark"])
    b += p("M-5,9 C-15,31 -26,50 -38,69", stroke=c["gold_light"], w=3.4)     # lit left edge
    b += p(BLADE, c["ivory"], c["seam"], 2.2)
    b += p("M0,10 C2,10 3.4,12.5 5,16 C13.4,35.5 24,54 34.3,71 C36.6,75.4 34,77 29,75.4 C21,72.5 12,70 7.4,69.5 L7.4,102 C7,105.5 3,106.2 0,106.2 Z", c["ivory_dark"])
    b += p("M-6,25 C-13,41 -21,55 -28,67", stroke=c["white"], w=4.5)        # gloss on the lit cheek
    b += p(GEM, INK, INK, 8.5)                                             # crystal: gold setting, four facets
    b += p(GEM, c["gold"], c["gold"], 4.5)
    b += p("M0,36 L-11.5,52 L0,52 Z", c["gem_light"])
    b += p("M0,36 L11.5,52 L0,52 Z", c["gem"])
    b += p("M-11.5,52 L0,70 L0,52 Z", c["gem"])
    b += p("M11.5,52 L0,70 L0,52 Z", c["gem_dark"])
    b += p("M-2,42 L-6,49", stroke="#FFFFFF", w=2.4)
    return b


def save(name, body):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s" data-units="4" data-pivot="-3.2 -5">\n' % VIEW)
        f.write('<g transform="rotate(-32) scale(0.92 1)">\n' + body + "</g>\n</svg>\n")


NORMAL = dict(gold="#EAB04A", gold_dark="#CB8A30", gold_light="#FFDE8A", ivory="#FFF3DA", ivory_dark="#E9D2A6", seam="#8A5A1E",
              white="#FFFFFF", gem="#3CC4F0", gem_light="#A6F0FF", gem_dark="#1B7FC4")
BRIGHT = dict(gold="#FFC654", gold_dark="#E09A34", gold_light="#FFF0B4", ivory="#FFFDF2", ivory_dark="#FFEBC2", seam="#A56C22",
              white="#FFFFFF", gem="#6CE4FF", gem_light="#E2FCFF", gem_dark="#38A8F0")

save("cursor", arrow(NORMAL))
save("cursor_hover", arrow(BRIGHT))
print("cursor SVGs written")
