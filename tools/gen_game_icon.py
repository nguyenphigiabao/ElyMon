"""ELYMON game icon: the Red Fox mascot ringed by the six element emblems (branding/icon/).

Run: python tools/gen_game_icon.py [folder] </dev/null   (needs Microsoft Edge to draw the PNGs)
"""
import math
import pathlib
import struct
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from gen_discord_art import INK, both, c, clipped, p, shoot

OUT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parent.parent / "branding" / "icon"
# bg, deep, mid, light, pale: the element colours of include/gfx/Palette.h, spread into five tones.
TONES = {
    "fire": ("#4A1710", "#C2341A", "#FF7A30", "#FFB03A", "#FFEB9C"),
    "ice": ("#143A54", "#3A93C4", "#84E0FF", "#BDF0FF", "#F6FEFF"),
    "water": ("#10275E", "#1F57CC", "#3A8CFF", "#74C6FF", "#DDF6FF"),
    "earth": ("#3B2415", "#7A4B27", "#B0804E", "#D8AC72", "#F7E0B4"),
    "lightning": ("#6B470A", "#D6920F", "#FFD63A", "#FFE978", "#FFFBD6"),
    "poison": ("#2C1548", "#6C30B4", "#A660E0", "#CF9BFF", "#F2E0FF"),
}


def pol(r, a):
    a = math.radians(a)
    return r * math.sin(a), -r * math.cos(a)


def path(cmds):
    return " ".join(k + " ".join(f"{v:.1f}" for pt in pts for v in pt) for k, *pts in cmds) + "Z"


def poly(pts, fill):
    return p(path([("M", pts[0])] + [("L", q) for q in pts[1:]]), fill)


def hole(r):
    return f" M{r} 0A{r} {r} 0 1 0 {-r} 0A{r} {r} 0 1 0 {r} 0Z"


def ringed(d, fill, r):  # an outline with a round hole
    return f'<path d="{d}{hole(r)}" fill-rule="evenodd" fill="{fill}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>'


def turn(s, a):
    return f'<g transform="rotate({a})">{s}</g>'


def bubble(x, y, r, t):
    return c(x, y, r, t[2], 2.5) + c(x - r * .3, y - r * .3, r * .36, t[4])


def fire(t):
    def tongues(r0, r1, n=9):
        w = 360 / n
        cmds = [("M", pol(r0, 0))]
        for k in range(n):
            a = k * w
            cmds += [("C", pol(r0 + (r1 - r0) * .75, a + w * .15), pol(r1, a + w * .5), pol(r1, a + w * 1.05)), ("Q", pol(r0 + 3, a + w * .72), pol(r0, a + w))]
        return path(cmds)
    s = ringed(tongues(68, 84), t[1], 56) + ringed(tongues(64, 76), t[2], 58).replace('stroke-width="3"', 'stroke-width="0"') + c(0, 0, 60, "none", 0, f'stroke="{t[3]}" stroke-width="3.5"')
    flame = "M-4 -54C12 -38 6 -26 17 -13C23 -20 24 -27 21 -36C39 -20 46 0 42 17C38 38 20 49 0 49C-22 49 -42 36 -42 12C-42 -2 -36 -13 -27 -22C-28 -12 -25 -5 -18 -2C-21 -20 -17 -39 -4 -54Z"
    inner = "M2 -24C12 -14 8 -4 17 4C21 0 22 -4 22 -9C32 4 32 18 27 27C21 38 10 42 0 42C-14 42 -28 34 -28 18C-28 9 -24 2 -19 -3C-18 4 -14 8 -8 8C-10 -4 -7 -15 2 -24Z"
    hot = "M3 6C10 12 8 18 14 21C20 28 13 38 1 38C-10 38 -17 32 -16 24C-15 19 -13 17 -10 15C-9 19 -6 20 -3 19C-4 14 -2 10 3 6Z"
    shade = p("M21 -60L60 -40L60 60L0 60C26 40 34 10 21 -36Z", "#E2501F") + p("M-34 14C-34 4 -31 -4 -27 -9M-11 -18C-10 -28 -8 -36 -4 -42", "none", 0, f'stroke="{t[3]}" stroke-width="4.5" stroke-linecap="round"')
    return s + clipped("flame", flame, t[2], shade, 5) + p(inner, t[3]) + p(hot, t[4])


def ice(t):
    pts = [(a, r) for k in range(6) for a, r in ((k * 60, 85), (k * 60 + 14, 70), (k * 60 + 30, 77), (k * 60 + 46, 70))]
    s = p(path([("M", pol(pts[0][1], 0))] + [("L", pol(r, a)) for a, r in pts[1:]]), INK, 5) + c(0, 0, 57, t[0])
    for i, (a, r) in enumerate(pts):
        a2, r2 = pts[(i + 1) % len(pts)]
        a2 = a2 or 360
        lit = math.cos(math.radians((a + a2) / 2 + 45)) + (.35 if i % 2 else -.35)
        s += poly([pol(r, a), pol(r2, a2), pol(57, a2), pol(57, a)], t[4] if lit > .75 else t[3] if lit > .1 else t[2] if lit > -.7 else t[1])
    arm = p("M0 -52L10 -30L5 -8L-5 -8L-10 -30Z", INK, 5) + "".join(turn(p("M0 -22L7 -14L0 -4L-7 -14Z", INK, 5), a) for a in (30,))
    lite = poly([(0, -52), (0, -8), (-5, -8), (-10, -30)], t[4]) + poly([(0, -52), (10, -30), (5, -8), (0, -8)], t[2]) + turn(poly([(0, -24), (7, -14), (0, -4), (-7, -14)], t[1]), 30)
    barbs = p("M0 -26L13 -40M0 -26L-13 -40", "none", 0, f'stroke="{INK}" stroke-width="10" stroke-linecap="round"') + p("M0 -26L13 -40M0 -26L-13 -40", "none", 0, f'stroke="{t[3]}" stroke-width="5" stroke-linecap="round"')
    s += "".join(turn(barbs, k * 60) for k in range(6)) + "".join(turn(arm, k * 60) for k in range(6)) + "".join(turn(lite, k * 60) for k in range(6))
    return s + p(path([("M", pol(12, 30))] + [("L", pol(12, 30 + k * 60)) for k in range(1, 6)]), t[4], 3) + c(-3, -3, 3, "#fff")


def water(t):
    def crests(r0, r1, n=5):
        w = 360 / n
        cmds = [("M", pol(r0, 0))]
        for k in range(n):
            a = k * w
            cmds += [("C", pol(r0 + 1, a + w * .3), pol(r1, a + w * .4), pol(r1, a + w * .74)), ("C", pol(r1, a + w * .92), pol(r1 - 9, a + w * .96), pol(r1 - 10, a + w * .82)),
                     ("C", pol(r0, a + w * .8), pol(r0, a + w * .9), pol(r0, a + w))]
        return path(cmds)
    s = ringed(crests(66, 85), t[1], 56) + ringed(crests(62, 78), t[2], 58).replace('stroke-width="3"', 'stroke-width="0"') + c(0, 0, 60, "none", 0, f'stroke="{t[3]}" stroke-width="3.5"')
    s += "".join(c(*pol(80, k * 72 + 50), 3.2, t[4]) + c(*pol(76, k * 72 + 40), 2, t[4]) for k in range(5))
    half = "M4 -51C32 -50 50 -27 48 2C46 30 26 49 2 47C-16 45 -23 25 -12 11C-4 1 11 1 15 -10C19 -24 9 -38 4 -51Z"
    core = "M20 -38C36 -28 42 -12 40 3C37 24 22 38 5 37C-6 35 -10 23 -4 16C4 8 18 8 23 -6C27 -17 24 -28 20 -38Z"
    a = p(half, t[2], 4) + p(core, t[3]) + p("M33 -16C38 -2 34 16 22 26", "none", 0, f'stroke="{t[4]}" stroke-width="5" stroke-linecap="round"') + c(7, 25, 7, t[4])
    b = p(half, t[1], 4) + p(core, t[2]) + p("M33 -16C38 -2 34 16 22 26", "none", 0, f'stroke="{t[3]}" stroke-width="5" stroke-linecap="round"') + c(7, 25, 7, t[3])
    return s + a + turn(b, 180)


def earth(t):
    s = ""
    for k in range(8):
        a, w, ro, ri = k * 45 + 3, 39, 81 + (k * 5 % 4), 57 - (k * 3 % 3)
        block = [pol(ri, a), pol(ro - 6, a), pol(ro, a + 9), pol(ro - (k % 3), a + w - 8), pol(ro - 8, a + w), pol(ri, a + w)]
        up = math.cos(math.radians(a + w / 2 + 45))
        s += p(path([("M", block[0])] + [("L", q) for q in block[1:]]), t[2] if up > -.4 else t[1], 4.5)
        s += poly([pol(ro - 8, a + 2), pol(ro - 1, a + 9), pol(ro - 1 - k % 3, a + w - 9), pol(ro - 9, a + w - 2), pol(ro - 11, a + w / 2)], t[4] if up > .5 else t[3] if up > -.5 else t[2])
        if k in (0, 3, 6):  # moss
            s += p(path([("M", pol(ro - 2, a + 5)), ("L", pol(ro + 2, a + 10)), ("L", pol(ro + 1, a + w - 7)), ("Q", pol(ro - 13, a + w - 7), pol(ro - 10, a + w * .62)), ("Q", pol(ro - 20, a + w * .42), pol(ro - 9, a + w * .3)), ("Q", pol(ro - 12, a + 5), pol(ro - 2, a + 5))]), "#7CC443", 3)
    crag = "M-50 36L-38 2L-26 8L-4 -48L14 -14L26 -24L50 36C30 46 -30 46 -50 36Z"
    cut = poly([(-4, -50), (18, -8), (6, 10), (20, 50), (60, 50), (30, -30)], t[1]) + poly([(26, -26), (14, 4), (24, 14), (18, 30), (34, 20)], t[2]) + poly([(-4, -50), (-28, 14), (-14, 6), (-10, 22), (0, -4)], t[4])
    cut += poly([(-38, 0), (-52, 40), (-36, 38), (-34, 18), (-26, 10)], t[3]) + p("M-56 50C-44 24 -28 34 -18 28C-8 20 6 36 18 28C30 22 44 26 58 50Z", "#5BA035") + p("M-54 44C-40 28 -30 38 -18 33C-6 26 6 40 18 33", "none", 0, 'stroke="#A5E05C" stroke-width="4" stroke-linecap="round"')
    return s + clipped("crag", crag, t[2], cut, 5)


def lightning(t):
    s = ""
    for r, fill, w in ((0, t[1], 4.5), (0, t[2], 0)):  # three bolts chase each other round the plate
        for k in range(3):
            a0, m = k * 120 + 8, 7
            wide = 17 if w else 10
            line = [(a0 + i * 104 / m, (62, 80)[i % 2] if 0 < i < m else 72) for i in range(m + 1)]
            top = [pol(q + (wide / 2 if 0 < i < m else 0), a) for i, (a, q) in enumerate(line)]
            low = [pol(q - (wide / 2 if 0 < i < m else 0), a) for i, (a, q) in enumerate(line)][::-1]
            s += p(path([("M", top[0])] + [("L", q) for q in top[1:] + low]), fill, w)
    s += "".join(p(path([("M", pol(r + 5, a)), ("L", pol(r, a + 4)), ("L", pol(r - 5, a)), ("L", pol(r, a - 4))]), t[4]) for r, a in ((54, 66), (54, 246), (46, 88), (46, 268)))
    s += '<g transform="scale(1.12)">'
    s += p("M18 -54L-32 8L-6 7L-18 54L32 -8L6 -7Z", t[1], 7) + poly([(18, -54), (-32, 8), (-6, 7), (4, -4)], t[4]) + poly([(18, -54), (4, -4), (6, -7), (32, -8), (-6, 7)], t[2])
    return s + poly([(32, -8), (6, -7), (-6, 7), (-18, 54)], t[2]) + poly([(6, -7), (-6, 7), (-18, 54), (12, 2)], t[3]) + p("M18 -54L-32 8L-6 7L-18 54L32 -8L6 -7Z", "none", 5) + "</g>"


def poison(t):
    def blob(r, k):
        return path([("M", pol(r + k * math.sin(1), 0))] + [("L", pol(r + k * math.sin(math.radians(5 * a)) + k * .7 * math.sin(math.radians(3 * a) + 1), a)) for a in range(3, 360, 3)])
    s = ringed(blob(72, 6), t[1], 56) + ringed(blob(67, 4), t[2], 58).replace('stroke-width="3"', 'stroke-width="0"') + c(0, 0, 60, "none", 0, f'stroke="{t[3]}" stroke-width="3.5"')
    lime = (0, 0, "#A6E83A", 0, "#F1FFC4")
    s += "".join(bubble(*pol(r, a), z, lime) for r, a, z in ((76, 50, 8), (81, 68, 4.5), (75, 172, 6.5), (77, 286, 8), (82, 268, 4.5)))
    drop = "M2 -54C8 -34 40 -16 40 12C40 36 22 49 0 49C-22 49 -40 36 -40 12C-40 -14 -4 -30 2 -54Z"
    inside = p("M2 -54C8 -34 40 -16 40 12C40 36 22 49 0 49C20 34 28 18 22 0C16 -16 4 -30 2 -54Z", t[1]) + p("M-32 14C-32 0 -22 -10 -12 -18", "none", 0, f'stroke="{t[4]}" stroke-width="5" stroke-linecap="round"')
    skull = "M0 -11C15 -11 24 -1 24 11C24 19 20 24 14 26L14 36L-14 36L-14 26C-20 24 -24 19 -24 11C-24 -1 -15 -11 0 -11Z"
    s += clipped("drop", drop, t[2], inside, 5) + p(skull, t[4], 3.5) + both0(c(-10, 11, 6.5, INK) + c(-10, 11, 2.6, "#A6E83A")) + p("M0 17L4 24L-4 24Z", INK) + p("M-5 29L-5 36M5 29L5 36", "none", 3)
    return s + bubble(33, -31, 7, lime) + bubble(-33, -28, 4.5, lime)


def both0(s):
    return s + f'<g transform="scale(-1 1)">{s}</g>'


def emblem(el):
    """One element, 200 units wide round 0,0: ink edge, gold rim, dark plate, the element's own ring and mark."""
    t = TONES[el]
    s = f'<defs><radialGradient id="pl_{el}"><stop offset="0" stop-color="{t[1]}"/><stop offset="1" stop-color="{t[0]}"/></radialGradient></defs>'
    s += c(0, 0, 100, INK) + c(0, 0, 94, "#C07F22") + p("M-66 -66A93.5 93.5 0 0 1 66 -66A93.5 93.5 0 0 1 -66 66A93.5 93.5 0 0 1 -66 -66Z", "#F3C04D")
    s += p("M-84 -30A89.5 89.5 0 0 1 -30 -84", "none", 0, 'stroke="#FFF2B8" stroke-width="5" stroke-linecap="round"') + c(0, 0, 87, INK) + f'<circle r="85" fill="url(#pl_{el})"/>'
    return f'<g id="{el}">{s}{globals()[el](t)}</g>'


def sym(d0, segs):
    """A closed outline mirrored on x=512: the right half as cubics from the top point to the bottom point."""
    m = lambda q: (1024 - q[0], q[1])
    ends, back = [d0] + [g[2] for g in segs], []
    for i in range(len(segs) - 1, -1, -1):
        back.append(("C", m(segs[i][1]), m(segs[i][0]), m(ends[i])))
    return path([("M", d0)] + [("C", *g) for g in segs] + back)


def fox():
    """The Red Fox, face on, in the space of docs/discord/elymon_logo.png (186..838 wide, 160..758 tall)."""
    ear = "M306 442C262 338 252 236 292 158C382 200 452 272 486 362Z"
    fur = p("M292 158C240 240 262 350 306 442L340 420C304 330 300 240 330 190Z", "#FF9A4A") + p("M292 158C382 200 452 272 486 362L440 380C420 300 360 230 292 158Z", "#C2421C") + p("M250 150L420 150L420 262C380 232 330 226 262 262Z", "#5A2320")
    fur += p("M286 170C296 186 292 216 276 240L262 250L262 170Z", "#7E3A32")
    inner = p("M328 400C300 326 298 262 314 212C372 246 420 300 444 360Z", "#4A1A1C", 8) + p("M330 404C312 346 312 304 326 266C330 292 336 306 346 316C348 300 354 288 364 278C370 304 388 332 436 366Z", "#FFE9CC") + p("M340 404C330 360 332 338 340 320C346 336 354 344 364 350C368 340 372 334 380 328C386 346 400 360 428 372Z", "#F0C194")
    s = both(clipped("ear", ear, "#EE6A2C", fur) + inner)
    face = sym((512, 294), [((646, 294), (742, 346), (772, 444)), ((790, 474), (820, 500), (862, 516)), ((836, 532), (812, 538), (792, 540)), ((802, 568), (820, 594), (846, 612)), ((818, 620), (792, 618), (768, 610)),
                            ((770, 634), (778, 654), (790, 672)), ((758, 670), (732, 658), (712, 642)), ((662, 704), (594, 746), (512, 762))])
    side = "M170 380L318 372C262 470 300 600 420 690L340 780L170 780Z"
    shade = both(p(side, "#D4521F") + p("M170 470L262 474C254 520 262 560 286 600L170 640Z", "#A93A18"))
    shade += p("M330 330C420 280 604 280 694 330C640 372 384 372 330 330Z", "#FF9A4A") + p("M400 304C460 288 564 288 624 304C590 326 434 326 400 304Z", "#FFC27A")
    # cream mask with fur edges, then its shaded chin
    mask = sym((512, 574), [((530, 530), (580, 500), (640, 500)), ((690, 500), (730, 530), (766, 548)), ((752, 560), (740, 566), (726, 570)), ((748, 586), (764, 594), (790, 604)), ((760, 618), (740, 618), (722, 614)),
                            ((740, 640), (770, 680), (800, 700)), ((720, 790), (600, 800), (512, 800))])
    shade += p(mask, "#FFF3E0") + sym_p((512, 716), [((590, 716), (680, 672), (728, 608)), ((760, 640), (800, 660), (820, 660)), ((760, 800), (600, 800), (512, 800))], "#EDCBA2")
    shade += both(p("M300 548C318 540 330 540 344 546C330 552 316 556 300 548Z", "#F6D9B2"))
    # ember stripes on the cheeks, as on the in-game Red Fox
    shade += both(p("M232 452C262 458 292 470 312 492C286 486 254 482 226 486Z", "#E0311F") + p("M222 502C252 502 276 510 294 526C270 522 246 522 214 528Z", "#E0311F"))
    s += clipped("fur", face, "#F4762F", shade)
    s += both(p("M398 384C420 372 446 376 462 392C442 396 420 396 398 384Z", "#FFD08A") + p("M330 392C340 384 352 380 366 380C356 390 344 394 330 392Z", "#FF9A4A"))
    # the living ember on the brow
    s += p("M514 304C530 334 562 356 564 402C566 444 540 474 512 488C484 474 458 444 460 402C461 382 470 368 482 356C484 368 488 376 496 380C492 350 500 324 514 304Z", "#D9301C", 7)
    s += p("M514 330C526 356 550 372 551 406C552 438 532 462 512 473C492 462 472 438 473 406C473 398 476 390 480 384C486 394 494 398 504 398C500 372 504 350 514 330Z", "#FF9A2A") + p("M514 372C520 388 536 396 536 418C536 440 524 454 512 461C500 454 487 440 488 420C496 422 504 418 508 410C511 400 510 386 514 372Z", "#FFD54A") + p("M513 412C518 422 526 426 525 436C524 446 518 452 512 455C506 452 499 446 500 436C506 434 511 426 513 412Z", "#FFF8D0")
    # eyes: heavy lid, lit iris, two highlights
    lid = "M318 492C352 440 428 438 464 512C456 520 446 526 436 530C398 546 350 538 318 492Z"
    eye = p("M320 440L470 440L470 550L320 550Z", INK) + c(394, 496, 40, "#0E7F88") + c(394, 498, 35, "#2CC9C2") + p("M362 508A34 34 0 0 0 426 508C412 522 378 522 362 508Z", "#A5FFE6") + p("M394 470C409 483 409 511 394 524C379 511 379 483 394 470Z", "#0B2A30") + c(410, 485, 10.5, "#fff") + c(380, 513, 5.5, "#E6FFF8")
    s += both('<g transform="translate(396 506) scale(1.17) translate(-396 -506)">' + p(lid, INK) + f'<defs><clipPath id="eye"><path d="M334 496C362 456 420 456 448 510C414 534 364 530 334 496Z"/></clipPath></defs><g clip-path="url(#eye)">{eye}<path d="M320 480C360 446 424 446 460 510L460 440L320 440Z" fill="{INK}" opacity=".35"/></g>' + p("M318 492C309 488 304 482 301 474C312 478 324 479 336 476Z", INK) + "</g>")
    # nose, mouth, whisker dots
    s += p("M512 660L512 682M450 676C474 704 500 702 512 682C524 702 550 704 574 676", "none", 12) + p("M468 616C486 594 538 594 556 616C552 646 530 660 512 664C494 660 472 646 468 616Z", INK) + p("M484 613C498 603 520 603 532 609C518 614 500 616 484 613Z", "#8A6A66")
    s += both(c(420, 640, 5, "#C99A6C") + c(396, 624, 5, "#C99A6C") + c(400, 654, 5, "#C99A6C"))
    return f'<g id="fox">{s}</g>'


def sym_p(d0, segs, fill):
    return p(sym(d0, segs), fill)


def ruff():
    """Chest fur below the head, for the version whose bottom edge cuts the mascot."""
    o = "M280 560C236 660 214 740 146 806C186 812 214 806 240 792C228 860 196 916 142 964C188 966 220 958 246 942C240 1010 230 1080 216 1180L512 1180L512 560Z"
    s = both(p(o, "#EE6A2C", 22) + p("M150 806C190 800 226 780 252 740C258 860 250 1000 290 1180L216 1180L246 942L150 964C200 916 228 860 240 792Z", "#B93E1A"))
    chest = sym((512, 560), [((620, 560), (720, 570), (764, 600)), ((772, 690), (752, 770), (722, 824)), ((706, 818), (694, 806), (684, 792)), ((688, 860), (674, 910), (650, 952)),
                             ((636, 944), (624, 930), (616, 916)), ((616, 980), (606, 1030), (590, 1080)), ((580, 1180), (540, 1200), (512, 1200))])
    return s + both(p("M512 560L400 560L330 1180L512 1180Z", "#F4762F")) + clipped("chest", chest, "#FFF3E0", p("M230 560L794 560L794 720C660 850 364 850 230 720Z", "#E2BC92") + both(p("M440 900C452 940 470 966 492 984C470 984 452 978 436 966C440 1000 452 1030 470 1050C436 1036 418 1000 440 900Z", "#E2BC92")), 16)


def ring(cx, cy, r, *spans):
    arc = lambda q: "".join(f"M{cx + pol(q, a)[0]:.1f} {cy + pol(q, a)[1]:.1f}A{q} {q} 0 {int(b - a > 180)} 1 {cx + pol(q, b)[0]:.1f} {cy + pol(q, b)[1]:.1f}" for a, b in spans)
    return "".join(p(arc(q), "none", 0, f'stroke="{col}" stroke-width="{w}"') for q, col, w in ((r, INK, 42), (r, "#B87420", 22), (r + 4, "#F6C955", 10)))


def ground(spots, cx, cy):
    """Deep forest, lit from the middle, with a soft beam of each element's colour running out to its emblem."""
    s = ('<defs><radialGradient id="wood" gradientUnits="userSpaceOnUse" cx="%d" cy="%d" r="700"><stop offset="0" stop-color="#B9E468"/><stop offset=".25" stop-color="#6DB64A"/><stop offset=".55" stop-color="#2C7442"/><stop offset="1" stop-color="#0B2328"/></radialGradient></defs>' % (cx, cy)
         + '<rect width="1024" height="1024" fill="url(#wood)"/>')
    s += '<defs><filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="16"/></filter></defs><g filter="url(#soft)" style="mix-blend-mode:screen">'
    for el, x, y in spots:
        a, col = math.atan2(x - cx, cy - y), TONES[el][2]
        tip = [(cx + 1000 * math.sin(a + d), cy - 1000 * math.cos(a + d)) for d in (-.30, .30)]
        s += f'<defs><radialGradient id="b_{el}" gradientUnits="userSpaceOnUse" cx="{x}" cy="{y}" r="360"><stop offset="0" stop-color="{col}" stop-opacity=".72"/><stop offset=".5" stop-color="{col}" stop-opacity=".32"/><stop offset="1" stop-color="{col}" stop-opacity="0"/></radialGradient></defs>'
        s += p(path([("M", (cx, cy)), ("L", tip[0]), ("L", tip[1])]), f"url(#b_{el})") + c(x, y, 165, f"url(#b_{el})")
    s += "</g>"
    leaf = "M0 0C26 -30 74 -34 104 -6C74 20 28 24 0 0Z"
    frond = lambda x, y, a, k, col: f'<g transform="translate({x} {y}) rotate({a}) scale({k})">' + "".join(turn(p(leaf, col) + p("M8 -1C40 -10 70 -10 96 -6", "none", 0, 'stroke="#000" stroke-opacity=".18" stroke-width="4"'), b) for b in (-62, -31, 0, 31, 62)) + "</g>"
    s += both(frond(-14, 1040, -50, 2.5, "#0F3B2E") + frond(-20, 1040, -42, 1.7, "#1C5A38") + frond(-24, 20, 48, 1.9, "#0F3B2E"))
    return s


def place(spots, k):
    return "".join(f'<g transform="translate({x:.0f} {y:.0f}) scale({k})">{emblem(el)}</g>' for el, x, y in spots)


LETTERS = {  # own lettering, 200 tall: no font to license or to ship
    "E": (128, "M0 0H128V50H58V76H114V122H58V150H128V200H0Z"), "L": (122, "M0 0H60V148H122V200H0Z"), "Y": (172, "M0 0H66L86 60L106 0H172L116 124V200H56V124Z"),
    "M": (204, "M0 200V0H58L102 92L146 0H204V200H148V98L116 164H88L56 98V200Z"), "O": (184, "M92 -4C150 -4 184 40 184 100C184 160 150 204 92 204C34 204 0 160 0 100C0 40 34 -4 92 -4ZM92 50C72 50 60 70 60 100C60 130 72 150 92 150C112 150 124 130 124 100C124 70 112 50 92 50Z"),
    "N": (168, "M0 200V0H56L110 102V0H168V200H112L58 98V200Z")}


def title(y, width):
    gap = {"L": -14}
    x, items = 0, []
    for ch in "ELYMON":
        w, d = LETTERS[ch]
        items.append((x, w, d))
        x += w + 24 + gap.get(ch, 0)
    total = x - 24
    k = width / total
    out = {n: "" for n in ("shadow", "ink", "face")}
    for i, (x, w, d) in enumerate(items):
        u = (x + w / 2) / total * 2 - 1  # a slight arch
        t = f'<g transform="translate({512 - width / 2 + x * k:.1f} {y + 26 * u * u:.1f}) scale({k:.3f}) rotate({u * 4:.1f} {w / 2} 100)">'
        out["shadow"] += t + f'<path d="{d}" transform="translate(0 26)" stroke="#0A0F0C" stroke-width="64" stroke-linejoin="round" opacity=".5"/></g>'
        out["ink"] += t + f'<path d="{d}" fill="#28180A" stroke="#28180A" stroke-width="58" stroke-linejoin="round"/><path d="{d}" fill="none" stroke="#8A4E12" stroke-width="22" stroke-linejoin="round" transform="translate(0 7)"/></g>'
        out["face"] += t + (f'<defs><clipPath id="l{i}"><path d="{d}" clip-rule="evenodd"/></clipPath></defs><path d="{d}" fill="#FFC53F" fill-rule="evenodd" stroke="#FFF0B0" stroke-width="7" stroke-linejoin="round"/><g clip-path="url(#l{i})">'
                            f'<path d="M-20 -20H{w + 20}V84L{w * .5:.0f} 108L-20 84Z" fill="#FFE78F"/><path d="M-20 -20H{w + 20}V22L-20 40Z" fill="#FFF8D2"/><path d="M-20 158L{w * .5:.0f} 176L{w + 20} 158V230H-20Z" fill="#F0902A"/></g></g>')
    return '<g id="title">' + out["shadow"] + out["ink"] + out["face"] + "</g>"


ORDER = ["ice", "lightning", "poison", "earth", "water", "fire"]


def icon():
    """No words: the six emblems on a gold ring, the fox's ears and cheeks in the gaps between them."""
    spots = [(el, 512 + 378 * math.sin(math.radians(k * 60)), 512 - 378 * math.cos(math.radians(k * 60))) for k, el in enumerate(ORDER)]
    s = ground(spots, 512, 512) + ring(512, 512, 378, (0, 180), (180, 360)) + place(spots, 1.08)
    s += '<g transform="translate(512 514) scale(.84) translate(-512 -516)">' + fox() + "</g>"
    frame = "M190 14H834C940 14 1010 84 1010 190V834C1010 940 940 1010 834 1010H190C84 1010 14 940 14 834V190C14 84 84 14 190 14Z"
    line = lambda col, w: p(frame, "none", 0, f'stroke="{col}" stroke-width="{w}"')
    return f'<defs><clipPath id="card"><path d="{frame}"/></clipPath></defs><g clip-path="url(#card)">{s}</g>' + line(INK, 28) + line("#D9962E", 12) + line("#FFE08A", 4)


def small():
    """16-32 px: the fox alone, fewer and bolder shapes than fox()."""
    s = both(p("M306 442C250 330 232 226 268 132C376 172 462 262 500 372Z", "#EE6A2C", 34) + p("M318 400C286 316 286 256 304 214C364 254 412 308 440 360Z", "#5A2320"))
    face = sym((512, 290), [((660, 290), (750, 344), (780, 444)), ((800, 480), (832, 506), (878, 526)), ((848, 548), (826, 560), (808, 566)), ((812, 600), (826, 634), (848, 662)), ((800, 668), (760, 664), (728, 650)), ((668, 722), (594, 766), (512, 784))])
    mask = sym((512, 600), [((540, 540), (600, 520), (660, 540)), ((730, 560), (790, 560), (880, 540)), ((880, 700), (760, 820), (512, 820))])
    s += clipped("small", face, "#F4762F", both(p("M130 380L300 380C250 460 260 560 300 640L130 700Z", "#C9471C")) + p("M330 330C420 270 604 270 694 330C640 380 384 380 330 330Z", "#FFA050") + p(mask, "#FFF3E0"), 34)
    s += p("M512 306C540 352 566 380 566 420C566 456 540 482 512 498C484 482 458 456 458 420C458 380 484 352 512 306Z", "#FFD54A")
    s += both(p("M304 484C346 420 440 428 474 520C430 566 336 556 304 484Z", INK) + c(396, 500, 36, "#3FE0D6") + c(410, 484, 13, "#fff"))
    s += p("M456 622C478 594 546 594 568 622C562 660 536 676 512 680C488 676 462 660 456 622Z", INK)
    frame = "M210 24H814C930 24 1000 94 1000 210V814C1000 930 930 1000 814 1000H210C94 1000 24 930 24 814V210C24 94 94 24 210 24Z"
    # the fox breaks out of the frame, so it stays large
    return p(frame, "#3F9A4A") + p(frame, "none", 0, 'stroke="#F0B43C" stroke-width="48"') + f'<g transform="translate(512 516) scale(1.23) translate(-512 -458)">{s}</g>'


def logo():
    """As docs/discord/elymon_logo.png: the name on top, three emblems on each side."""
    spots = [(el, 512 + 400 * math.sin(math.radians(a)), 650 - 400 * math.cos(math.radians(a))) for el, a in (("water", -58), ("ice", -90), ("fire", -122), ("earth", 58), ("lightning", 90), ("poison", 122))]
    s = ground(spots, 512, 640) + ring(512, 650, 400, (58, 122), (238, 302))
    s += '<g transform="translate(512 668) scale(.84) translate(-512 -516)">' + ruff() + "</g>" + place(spots, .98)
    return s + '<g transform="translate(512 668) scale(.84) translate(-512 -516)">' + fox() + "</g>" + title(76, 868)


def doc(body, w, h, view=None):
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="{view or f"0 0 {w} {h}"}">{body}</svg>'


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        arts = {"elymon_icon": (icon(), 1024, None), "elymon_logo": (logo(), 1024, None), "elymon_icon_small": (small(), 1024, None)} | {f"elements/{el}": (emblem(el), 512, "-102 -102 204 204") for el in TONES}
        (OUT / "elements").mkdir(exist_ok=True)

        def save(item):
            name, (art, size, view) = item
            svg = doc(art, size, size, view)
            (OUT / f"{name}.svg").write_text(svg, encoding="utf-8")
            work = pathlib.Path(tmp) / name.replace("/", "_")  # Edge needs a profile of its own per picture
            work.mkdir()
            shoot(svg, OUT / f"{name}.png", size, size, work, "--default-background-color=00000000")
        with ThreadPoolExecutor(4) as pool:
            list(pool.map(save, arts.items()))

            def frame(size):  # one .ico picture, drawn at its real size: the fox alone up to 32 px
                work = pathlib.Path(tmp) / f"ico{size}"
                work.mkdir()
                shoot(doc(small() if size <= 32 else icon(), size, size, "0 0 1024 1024"), work / "f.png", size, size, work, "--default-background-color=00000000")
                png = (work / "f.png").read_bytes()
                assert struct.unpack(">II", png[16:24]) == (size, size), f"Edge drew {size}px at another size"
                return size, png
            frames = list(pool.map(frame, (16, 24, 32, 48, 64, 128, 256)))
        head, at = struct.pack("<HHH", 0, 1, len(frames)), 6 + 16 * len(frames)
        for size, png in frames:
            head += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(png), at)
            at += len(png)
        (OUT / "elymon.ico").write_bytes(head + b"".join(png for _, png in frames))
