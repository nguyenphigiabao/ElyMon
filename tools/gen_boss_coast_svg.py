"""Azure Coast encounters: Reefbreaker (a giant tide ray) and the Abyssal Kraken, plus the Tidal Altar,
coral for the arena ring, ink, and the Abyssal Conch item. Run: python tools/gen_boss_coast_svg.py </dev/null

Reefbreaker is drawn top-down and rotated with its facing (+X forward, +Y its right side); only the left wing
is authored, the renderer mirrors it. The Kraken is drawn upright like the Colossus: mantle, face and one eye
(mirrored) share one space whose origin is the waterline under the head."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "assets/svg/bosses"
INK = "#2B1D1A"
GLOW = "#7DF4FF"
GLOW_SOFT = "#C4FCFF"


def path(d, color, stroke=INK, width=3):
    return f'<path d="{d}" fill="{color}" stroke="{stroke}" stroke-width="{width}" stroke-linejoin="round" stroke-linecap="round"/>'


def fill(d, color):
    return f'<path d="{d}" fill="{color}"/>'


def line(d, color, width=3):
    return path(d, "none", color, width)


def circle(x, y, r, color, stroke=None, width=3):
    s = f' stroke="{stroke}" stroke-width="{width}"' if stroke else ""
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}"{s}/>'


def ellipse(x, y, rx, ry, color, stroke=None, width=3):
    s = f' stroke="{stroke}" stroke-width="{width}"' if stroke else ""
    return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{color}"{s}/>'


def save(folder, name, box, shapes, pivot="0 0"):
    out = ROOT / folder / (name + ".svg")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{box}" data-units="4" data-pivot="{pivot}">\n'
                   + "\n".join(shapes) + '\n</svg>\n', encoding="utf-8")


RAY = "reefbreaker"
KR = "abyssal_kraken"
FX = "coast"

# --- Reefbreaker -------------------------------------------------------------------------------------------
TEAL, TEAL_DEEP, TEAL_LIT, TEAL_TOP = "#2A8FA3", "#1D6A82", "#5CC4D0", "#9FE6EC"
BELLY = "#E6F8F5"

body = [
    # cephalic lobes curling forward either side of the mouth
    path("M58,-24 Q80,-50 106,-40 Q112,-34 104,-28 Q88,-28 74,-14 Z", TEAL_DEEP, width=4),
    path("M58,24 Q80,50 106,40 Q112,34 104,28 Q88,28 74,14 Z", TEAL_DEEP, width=4),
    line("M66,-28 Q84,-42 102,-37 M66,28 Q84,42 102,37", TEAL_LIT, 3),
    # the torso: a broad rounded diamond
    path("M88,-20 Q96,0 88,20 Q62,46 10,50 Q-40,48 -74,18 Q-84,0 -74,-18 Q-40,-48 10,-50 Q62,-46 88,-20 Z", TEAL, width=5),
    fill("M64,-20 Q12,-36 -52,-14 Q-62,0 -52,14 Q12,36 64,20 Q74,0 64,-20 Z", TEAL_DEEP),
    fill("M78,-16 Q50,-38 10,-42 Q50,-30 70,-8 Z M78,16 Q50,38 10,42 Q50,30 70,8 Z", TEAL_LIT),
    line("M74,0 Q4,-7 -66,0", TEAL_TOP, 4),
    # pale shoulder patches (the manta's markings)
    ellipse(26, -30, 11, 6, BELLY), ellipse(26, 30, 11, 6, BELLY),
    ellipse(-6, -34, 7, 4, BELLY), ellipse(-6, 34, 7, 4, BELLY),
    # glowing tide runes along the back
    line("M44,-12 L56,0 L44,12 M8,-16 L22,0 L8,16 M-26,-12 L-14,0 L-26,12", GLOW, 4),
    circle(-46, 0, 5, GLOW_SOFT),
    # mouth line and eyes on the sides of the head
    line("M88,-14 Q93,0 88,14", "#123A4A", 3),
]
for s in (-1, 1):
    body += [circle(70, s * 31, 10, INK), circle(70, s * 31, 7, GLOW), circle(72, s * 31 - 2, 3, "#FFFFFF")]
save(RAY, "body", "-90 -60 205 120", body)

wing = [
    path("M66,-30 C60,-90 30,-150 -8,-182 Q-18,-189 -23,-176 C-25,-140 -42,-100 -72,-70 Q-82,-50 -68,-30 Z", TEAL, width=5),
    fill("M58,-42 C52,-94 26,-146 -6,-174 C0,-140 8,-98 22,-46 Z", TEAL_DEEP),
    fill("M-22,-172 C-26,-138 -44,-100 -68,-72 Q-60,-80 -52,-82 C-40,-104 -31,-136 -22,-172 Z", BELLY),
    line("M60,-46 C54,-92 30,-142 -4,-176", TEAL_TOP, 3),
    line("M38,-56 Q22,-100 0,-140", GLOW, 3),
    circle(30, -78, 4, GLOW_SOFT), circle(14, -110, 3.5, GLOW_SOFT), circle(-4, -60, 6, BELLY),
    line("M-30,-48 Q-34,-74 -48,-92", "#16566A", 3),
]
save(RAY, "wing", "-88 -194 160 170", wing, pivot="0 -40")

tail = [
    path("M-50,-9 Q-140,-6 -236,-1 L-240,0 L-236,1 Q-140,6 -50,9 Z", TEAL_DEEP, width=4),
    path("M-150,-3 L-176,-16 L-170,-2 Z", "#E6F8F5", width=3),
    line("M-56,0 L-200,0", TEAL_LIT, 2),
    circle(-120, 0, 3, GLOW_SOFT), circle(-160, 0, 2.5, GLOW_SOFT),
]
save(RAY, "tail", "-246 -22 205 44", tail, pivot="-54 0")

# --- Abyssal Kraken ----------------------------------------------------------------------------------------
NAVY, NAVY_DEEP, NAVY_LIT, NAVY_TOP = "#24346C", "#18234C", "#3A519A", "#5A76C2"
RUNE = "#6FF2FF"

mantle = [
    path("M-104,12 C-124,-62 -94,-158 0,-170 C94,-158 124,-62 104,12 Q52,32 0,30 Q-52,32 -104,12 Z", NAVY, width=6),
    fill("M40,-160 C96,-140 120,-62 104,10 Q86,18 70,20 C92,-40 82,-110 40,-160 Z", NAVY_DEEP),
    ellipse(-34, -118, 44, 26, NAVY_LIT), ellipse(-42, -126, 22, 12, NAVY_TOP),
    # bands of darker skin and pale spots, the way an octopus mantle is mottled
    fill("M-96,-40 Q-60,-58 -20,-50 Q-58,-44 -92,-28 Z M96,-40 Q60,-58 20,-50 Q58,-44 92,-28 Z", NAVY_DEEP),
    circle(-70, -78, 6, NAVY_TOP), circle(-82, -50, 4, NAVY_TOP), circle(66, -88, 5, NAVY_LIT), circle(80, -60, 4, NAVY_LIT),
    # glowing abyssal runes
    line("M0,-160 L0,-118 M-14,-134 L0,-118 L14,-134 M0,-104 L0,-84", RUNE, 5),
    line("M-86,-46 Q-66,-78 -34,-92 M86,-46 Q66,-78 34,-92", RUNE, 4),
    circle(-56, -100, 6, RUNE), circle(56, -100, 6, RUNE),
    line("M-30,-70 L-18,-60 L-30,-50 M30,-70 L18,-60 L30,-50", RUNE, 4),
    circle(0, -62, 7, RUNE), circle(0, -62, 3, "#E8FFFF"),
]
save(KR, "mantle", "-130 -178 260 214", mantle)

face = [
    path("M-98,4 Q-66,-40 0,-38 Q66,-40 98,4 Q60,34 0,36 Q-60,34 -98,4 Z", "#2C4284", width=5),
    fill("M-90,2 Q-60,-28 0,-28 Q60,-28 90,2 Q62,-12 0,-14 Q-62,-12 -90,2 Z", "#3A55A0"),
    # heavy brows over the eyes
    path("M-84,-22 Q-52,-44 -16,-30 L-22,-20 Q-50,-32 -76,-12 Z", NAVY_DEEP, width=4),
    path("M84,-22 Q52,-44 16,-30 L22,-20 Q50,-32 76,-12 Z", NAVY_DEEP, width=4),
    # the siphon and the beak hidden under it
    path("M-12,14 Q0,4 12,14 Q10,30 0,32 Q-10,30 -12,14 Z", "#1C2A5A", width=4),
    line("M-6,20 Q0,24 6,20", RUNE, 3),
    line("M-66,16 Q-46,24 -26,20 M66,16 Q46,24 26,20", "#1C2A5A", 3),
]
save(KR, "face", "-106 -48 212 90", face)

eye = [
    path("M-28,0 Q0,-21 28,0 Q0,21 -28,0 Z", "#9AF8FF", width=4),
    circle(0, 0, 12, "#2BD6F2"),
    path("M-3,-11 Q-0.5,0 -3,11 L3,11 Q0.5,0 3,-11 Z", INK, "none", 0),
    circle(6, -6, 3.5, "#FFFFFF"),
]
save(KR, "eye", "-34 -26 68 52", eye)

# --- Coast props -------------------------------------------------------------------------------------------
STONE, STONE_LIT, STONE_DEEP = "#7F95A0", "#B4C7CC", "#56697A"
shrine = [
    ellipse(0, 6, 150, 98, STONE_DEEP, INK, 5),
    ellipse(0, 0, 146, 92, STONE, INK, 5),
    ellipse(-24, -18, 104, 56, STONE_LIT),
    ellipse(0, 0, 100, 62, "#3F7F95", INK, 4),
    ellipse(0, 0, 86, 52, "#1F5F7A"),
    ellipse(-18, -10, 50, 22, "#3B9AB0"),
    # rune ring carved in the inner basin
    line("M-70,-22 Q-40,-44 0,-46 Q40,-44 70,-22 M-70,22 Q-40,44 0,46 Q40,44 70,22", RUNE, 4),
    circle(-82, 0, 6, RUNE), circle(82, 0, 6, RUNE), circle(0, -50, 5, RUNE), circle(0, 50, 5, RUNE),
    # the conch cradle at the centre
    path("M-26,6 Q-28,-24 0,-30 Q28,-24 26,6 Q14,16 0,16 Q-14,16 -26,6 Z", "#D9C6E8", width=4),
    fill("M-16,-2 Q-10,-20 6,-22 Q-2,-12 -4,4 Z", "#F4EAFB"),
    line("M-14,4 Q0,-14 14,4", "#8B6FB0", 3),
    # shells and starfish on the rim
    path("M-120,-40 l8,-12 l8,12 l12,2 l-10,8 l3,12 l-13,-6 l-13,6 l3,-12 l-10,-8 Z", "#F2A24F", width=3),
    path("M110,30 q12,-16 24,0 q-12,10 -24,0 Z", "#F3D9C2", width=3),
    line("M114,30 l8,-6 M122,30 l0,-8 M130,30 l-6,-6", "#B88A6E", 2),
    path("M-60,62 q10,-14 20,0 q-10,8 -20,0 Z", "#F7C9D6", width=3),
]
save(FX, "shrine", "-160 -106 320 216", shrine)

coral = [
    path("M-4,40 Q-8,10 -24,-6 Q-34,-16 -30,-30 Q-22,-34 -16,-24 Q-10,-12 -4,-2 Q-2,-24 -8,-40 Q-4,-52 6,-48 Q10,-36 6,-12 Q14,-22 22,-36 Q32,-40 34,-30 Q30,-16 16,0 Q8,14 8,40 Z",
         "#F07A6C", width=4),
    fill("M-22,-22 Q-14,-14 -6,4 L-4,30 Q-8,8 -20,-10 Z M2,-42 Q6,-30 2,-6 L0,-6 Q2,-26 -2,-42 Z", "#FFB3A0"),
    circle(-24, -26, 4, "#FFD7CC"), circle(2, -44, 4, "#FFD7CC"), circle(28, -32, 4, "#FFD7CC"),
]
save(FX, "coral", "-40 -56 80 100", coral, pivot="0 38")

ink_pool = [
    fill("M-92,-8 Q-96,-48 -46,-58 Q-8,-72 34,-56 Q84,-54 94,-14 Q102,26 66,46 Q28,70 -18,58 Q-70,58 -88,28 Q-98,12 -92,-8 Z", "#141A33"),
    fill("M-70,-14 Q-66,-42 -30,-46 Q6,-56 40,-42 Q72,-36 76,-8 Q46,-26 4,-24 Q-40,-28 -70,-14 Z", "#232C52"),
    fill("M88,40 q14,-6 20,4 q-6,12 -20,-4 Z M-104,-34 q-10,-8 -2,-16 q12,4 2,16 Z", "#141A33"),
    ellipse(-30, -30, 20, 7, "#5A6AA6"), ellipse(26, -36, 10, 4, "#8D9BD0"), ellipse(50, 20, 8, 3, "#3E4C86"),
]
save(FX, "ink_pool", "-112 -76 226 150", ink_pool)

ink_blob = [
    fill("M-30,0 Q-26,-22 0,-24 Q24,-24 30,-4 Q34,16 12,24 Q-8,30 -22,18 Q-32,10 -30,0 Z", "#171E3C"),
    fill("M-20,-8 Q-14,-18 4,-18 Q-6,-10 -10,2 Z", "#3A4682"),
    circle(10, -10, 4, "#9AA8DE"),
]
save(FX, "ink_blob", "-36 -30 72 62", ink_blob)

conch = [
    path("M-40,22 Q-44,-6 -20,-26 Q4,-44 34,-34 Q48,-26 44,-10 Q40,10 18,22 Q-4,34 -26,32 Q-38,30 -40,22 Z", "#5B4BA8", width=4),
    fill("M-30,18 Q-30,-4 -10,-18 Q12,-30 32,-24 Q14,-16 2,0 Q-12,16 -30,18 Z", "#7B6BCB"),
    path("M18,22 Q34,16 46,30 Q40,40 24,36 Z", "#E9D7F8", width=3),
    line("M-24,10 Q-8,-14 22,-22 M-14,20 Q2,0 30,-8 M-2,26 Q14,10 36,6", "#3A2E7A", 3),
    line("M-20,-6 Q-6,-20 12,-24", GLOW, 3),
    circle(-30, 18, 5, GLOW_SOFT), circle(36, -26, 4, GLOW),
]
save(FX, "abyssal_conch", "-50 -48 102 92", conch)
print("coast svgs written")
