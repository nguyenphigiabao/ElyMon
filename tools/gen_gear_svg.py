"""Equipment art (Phase 4G buff round): DuckFeed Boots, Pet Float, Serpent Fang, Execution Cleaver (icons + held weapons).

Writes assets/svg/items/*.svg. SvgLite rules: paths/circles/ellipses only, no arcs, no gradients, no holes
(the float ring is a wide stroke). Ink #2B1D1A. Run: python tools/gen_gear_svg.py </dev/null
"""
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "items")
INK = "#2B1D1A"


def save(name, view, body, pivot="0 0"):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s" data-units="4" data-pivot="%s">\n' % (view, pivot))
        f.write(body)
        f.write("</svg>\n")


def p(d, fill="none", stroke=None, w=0, extra=""):
    s = '<path d="%s" fill="%s"' % (d, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g" stroke-linejoin="round" stroke-linecap="round"' % (stroke, w)
    return s + extra + "/>\n"


def circle(cx, cy, r, fill="none", stroke=None, w=0):
    s = '<circle cx="%g" cy="%g" r="%g" fill="%s"' % (cx, cy, r, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g"' % (stroke, w)
    return s + "/>\n"


def arc(r, a0, a1, steps=3):
    """Quadratic pieces along a circle of radius r from a0 to a1 (degrees)."""
    out = []
    for i in range(steps):
        b0 = math.radians(a0 + (a1 - a0) * i / steps)
        b1 = math.radians(a0 + (a1 - a0) * (i + 1) / steps)
        mid = (b0 + b1) / 2
        k = r / math.cos((b1 - b0) / 2)
        if i == 0:
            out.append("M%.1f,%.1f" % (r * math.cos(b0), r * math.sin(b0)))
        out.append("Q%.1f,%.1f %.1f,%.1f" % (k * math.cos(mid), k * math.sin(mid), r * math.cos(b1), r * math.sin(b1)))
    return " ".join(out)


# --- DuckFeed Boots: a yellow rain boot over an orange webbed duck foot (two of them) -----------------
def boot(dx, dy, shaft, cuff, foot, toe):
    t = 'transform="translate(%g,%g)"' % (dx, dy)
    b = '<g %s>\n' % t
    # webbed foot first (under the shaft)
    b += p("M-4,-4 L24,-4 L44,-7 Q40,2 48,8 Q40,13 45,23 Q34,18 28,25 Q12,23 -2,18 Q-9,8 -4,-4 Z", foot, INK, 3.5)
    b += p("M20,4 L40,-2 M20,9 L43,9 M20,14 L39,20", "none", toe, 2.6)
    # shaft + cuff
    b += p("M1,-40 L27,-40 L28,2 Q14,6 0,2 Z", shaft, INK, 3.5)
    b += p("M5,-34 L8,-6", "none", "#FFF3C4", 3)
    b += p("M-2,-46 L30,-46 Q33,-46 33,-42 L33,-36 L-5,-36 L-5,-42 Q-5,-46 -2,-46 Z", cuff, INK, 3.5)
    b += "</g>\n"
    return b


boots = '<g transform="translate(-6,8)">\n'
boots += boot(-30, 6, "#E3A934", "#F4CF6C", "#E4781C", "#A9500F")
boots += boot(2, -2, "#F6C445", "#FFE08A", "#F59A2E", "#B85A12")
boots += "</g>\n"
save("duckfeed_boots", "-50 -50 100 100", boots)

# --- Pet Float: a red and white life ring with a rope -------------------------------------------------
ring = circle(0, 0, 30, "none", INK, 24)          # outline under everything
ring += circle(0, 0, 30, "none", "#F7F3EC", 17)  # white body
for a in (-20, 70, 160, 250):                    # four red bands
    ring += p(arc(30, a, a + 50), "none", "#E2453C", 17)
ring += p(arc(30, 200, 245), "none", "#FFFFFF", 4)  # shine
ring += p(arc(30, 290, 330), "none", "#F9B8B0", 3)
for a in (25, 115, 205, 295):                    # rope loops between the bands
    c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
    ring += p("M%.1f,%.1f Q%.1f,%.1f %.1f,%.1f" % (c * 41 - s * 6, s * 41 + c * 6, c * 47, s * 47, c * 41 + s * 6, s * 41 - c * 6),
              "none", "#C9A06A", 3)
save("pet_float", "-50 -50 100 100", ring)


# --- Serpent Fang ---------------------------------------------------------------------------------------
def fang_parts(held):
    grip_end = -34 if held else -36
    b = ""
    # grip wrapped in green scale leather
    b += p("M-14,-4.5 L%d,-4.5 Q%d,0 %d,4.5 L-14,4.5 Z" % (grip_end, grip_end - 3, grip_end), "#3B5A3A", INK, 2.4)
    for x in range(-18, grip_end, -5):
        b += p("M%d,-4 L%d,4" % (x, x - 2), "none", "#24391F", 1.6)
    b += circle(grip_end - 2, 0, 4.6, "#2E7D6B", INK, 2.2)
    b += circle(grip_end - 2, 0, 1.6, "#8FF5D8")
    # guard: a serpent's jaws opening round the blade
    b += p("M-12,-15 Q-5,-9 -8,0 Q-5,9 -12,15 Q-17,8 -16,0 Q-17,-8 -12,-15 Z", "#2E7D6B", INK, 2.4)
    b += p("M-9,-12 L-1,-14 L-6,-7 Z M-9,12 L-1,14 L-6,7 Z", "#EDE6D0", INK, 1.6)
    b += circle(-12, -8, 1.6, "#FFE27A")
    # the fang blade: bone white, curving to a hooked point, a venom channel down its middle
    b += p("M-8,-7 Q14,-12 30,-8 Q41,-5 47,5 Q36,0 26,2 Q10,6 -8,7 Z", "#EDE6D0", INK, 2.6)
    b += p("M-6,-4 Q14,-9 30,-6 Q38,-3 42,2", "none", "#FFFFFF", 1.6)
    b += p("M-4,1 Q14,-2 33,-1", "none", "#2FAE94", 2.4)
    b += p("M-2,4 Q12,4 24,2", "none", "#C7BDA0", 1.4)
    b += circle(36, -1, 1.8, "#8FF5D8")
    return b


save("serpent_fang", "-50 -50 100 100", '<g transform="translate(-2,2) rotate(-40) scale(0.98)">\n' + fang_parts(False) + "</g>\n")
# Held: along +X like the procedural sword, 92 x 46 world units (x4 = SVG units), pivot on the grip.
save("serpent_fang_held", "-184 -92 368 184", '<g transform="translate(-24,0) scale(4)">\n' + fang_parts(True) + "</g>\n",
     pivot="-124 0")

# --- Execution Cleaver (2026-12-05) ----------------------------------------------------------------------
# A heavy dark-iron war cleaver: a broad crescent blade with a pale steel edge, a hooked back blade curling
# towards the haft, a ribbed bone mount with a crimson "crush" stone, and a long banded haft.
# Local frame: haft along +X (grip at the left), main blade on -Y.
IRON, IRON_HI, IRON_LO = "#4A4552", "#7A7385", "#2C2832"
BLADE, BLADE_LO = "#8FA9B4", "#6B8793"  # blue-grey steel faces
STEEL, STEEL_HI, STEEL_SHEEN = "#CFE2E8", "#F7FCFD", "#A7C9D3"


def cleaver_parts():
    b = ""
    # haft: wrapped grip, iron bands, a spiked pommel
    b += p("M-46,-3.6 L30,-3.6 L30,3.6 L-46,3.6 Z", IRON, INK, 2.4)
    b += p("M-44,-3.4 L-16,-3.4 L-16,3.4 L-44,3.4 Z", "#1E1B21")
    for x in range(-42, -16, 5):
        b += p("M%d,-3.2 L%d,3.2" % (x, x + 3), "none", "#4A4550", 1.4)
    b += p("M-12,-1.6 L26,-1.6", "none", IRON_HI, 1.2)
    for x in (-16, -4, 10):
        b += p("M%g,-5.2 L%g,-5.2 L%g,5.2 L%g,5.2 Z" % (x - 2.2, x + 2.2, x + 2.2, x - 2.2), IRON_HI, INK, 1.8)
    b += p("M-46,-5 L-52,0 L-46,5 Z", IRON_HI, INK, 2)
    b += circle(-47, 0, 4.2, IRON, INK, 2)
    # hooked back blade (+Y), curling back towards the haft
    b += p("M18,6 Q26,20 8,38 Q22,36 32,24 Q37,14 36,6 Z", BLADE, INK, 2.6)
    b += p("M8,38 Q22,36 32,24 Q37,14 36,6 Q31,20 21,29 Q15,34 8,38 Z", STEEL, INK, 1.6)
    b += p("M12,35 Q24,31 31,18", "none", STEEL_HI, 1.4)
    # main crescent blade (-Y): concave throat, broad convex edge between two horns
    b += p("M18,-6 Q12,-28 -8,-46 Q20,-66 56,-42 Q40,-26 36,-6 Z", BLADE, INK, 2.8)
    b += p("M18,-6 Q14,-20 6,-30 Q22,-34 40,-24 Q38,-14 36,-6 Z", IRON)       # dark iron cheek by the mount
    b += p("M10,-16 Q8,-30 -2,-42 M44,-24 Q38,-16 34,-8", "none", BLADE_LO, 2)
    b += p("M-8,-46 Q20,-66 56,-42 Q22,-54 -8,-46 Z", STEEL, INK, 1.8)       # the honed edge
    b += p("M-2,-48 Q20,-62 48,-45", "none", STEEL_HI, 1.6)
    b += p("M4,-48 Q20,-54 36,-49", "none", STEEL_SHEEN, 2.2)
    b += p("M8,-40 L14,-34 M24,-44 L27,-37 M38,-40 L38,-33", "none", "#6A6472", 1.4)  # battle nicks
    # spike past the head
    b += p("M34,-5 L47,0 L34,5 Z", IRON_HI, INK, 2)
    # ribbed bone mount with the crimson crush stone
    b += p("M16,-10 Q26,-14 36,-10 Q39,0 36,10 Q26,14 16,10 Q13,0 16,-10 Z", "#D9D2C1", INK, 2.2)
    for y in (-7, -3.5, 3.5, 7):
        b += p("M18,%g Q26,%g 34,%g" % (y, y * 1.25, y), "none", "#9E9584", 1.3)
    b += circle(26, 0, 3.4, "#C2302B", INK, 1.6)
    b += circle(25.2, -0.9, 1.1, "#FF9A86")
    return b


save("execution_cleaver", "-50 -50 100 100",
     '<g transform="translate(-2,8) rotate(-45) scale(0.78) translate(-3,14)">\n' + cleaver_parts() + "</g>\n")
# Held: along +X like the swords, pivot on the grip (local x -30).
save("execution_cleaver_held", "-216 -216 432 432", '<g transform="translate(-12,56) scale(4)">\n' + cleaver_parts() + "</g>\n",
     pivot="-132 56")
print("ok")


# --- Saddle (2026-12-19): seen from above, facing +X (it is also drawn on a ridden Mythical pet's back) ----
saddle = ""
saddle += p("M-36,-30 Q-40,0 -36,30 L22,30 Q34,30 34,18 L34,-18 Q34,-30 22,-30 Z", "#6B2A4A", INK, 3.5)   # blanket
saddle += p("M-31,-25 Q-34,0 -31,25 L20,25 Q29,25 29,16 L29,-16 Q29,-25 20,-25 Z", "none", "#E8B64C", 2.5)  # gold trim
# (straps and stirrup rings removed 2026-12-19: the owner found them bulky on the pet's back)
saddle += p("M-26,-19 Q-36,0 -26,19 L10,16 Q26,12 28,0 Q26,-12 10,-16 Z", "#9A6234", INK, 3.5)            # seat
saddle += p("M-20,-12 Q-26,0 -20,12 L6,10 Q16,7 18,0 Q16,-7 6,-10 Z", "#B87A44")                          # seat top
saddle += p("M-14,-6 Q-8,-9 4,-6", "none", "#E2B07A", 2.5)                                                # shine
saddle += p("M-26,-19 Q-36,0 -26,19 Q-30,0 -26,-19 Z", "#6E4220", INK, 3)                                 # cantle
saddle += p("M-21,-14 Q-28,0 -21,14", "none", "#F0D9A8", 1.4, ' stroke-dasharray="3 3"')                  # stitching
saddle += circle(24, 0, 6, "#D9A441", INK, 3)                                                             # pommel horn
saddle += circle(23, -2, 2.2, "#FFF0B8")
save("saddle", "-50 -50 100 100", saddle)
