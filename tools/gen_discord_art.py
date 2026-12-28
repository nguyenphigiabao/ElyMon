"""Discord Rich Presence art: the logo and one icon per biome (docs/discord/<asset key>.png, 1024x1024).

Run: python tools/gen_discord_art.py </dev/null   (needs Microsoft Edge to draw the SVG)
Discord crops the biome icons to a small circle, so each one is a single big subject in the middle.
"""
import pathlib
import subprocess
import tempfile

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT = pathlib.Path(__file__).resolve().parent.parent / "docs" / "discord"
INK = "#2B1D1A"


def p(d, fill, w=0, extra=""):
    line = f'stroke="{INK}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"' if w else ""
    return f'<path d="{d}" fill="{fill}" {line} {extra}/>'


def c(x, y, r, fill, w=0, extra=""):
    line = f'stroke="{INK}" stroke-width="{w}"' if w else ""
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}" {line} {extra}/>'


def flip(s):
    return f'<g transform="translate(1024 0) scale(-1 1)">{s}</g>'


def both(s):
    return s + flip(s)


def sky(inner, outer, cy=45):
    return (f'<defs><radialGradient id="sky" cx="50%" cy="{cy}%" r="72%"><stop offset="0" stop-color="{inner}"/>'
            f'<stop offset="1" stop-color="{outer}"/></radialGradient></defs><rect width="1024" height="1024" fill="url(#sky)"/>')


def clipped(name, d, fill, shade, w=22):
    """A solid shape: flat fill, shading kept inside it, ink outline last."""
    return f'<defs><clipPath id="{name}"><path d="{d}"/></clipPath></defs>' + p(d, fill) + f'<g clip-path="url(#{name})">{shade}</g>' + p(d, "none", w)


def logo():
    s = sky("#4E8A3A", "#142A1B", 40)
    s += both(c(80, 700, 190, "#1C3F24", 0) + c(40, 480, 130, "#1F4727") + c(250, 860, 170, "#1A3921"))
    for x, y, col in ((92, 640, "#F26A2E"), (112, 500, "#7FD8F0"), (196, 384, "#3A86F0"), (828, 384, "#B77B48"), (912, 500, "#F2CC35"), (932, 640, "#9B55D8")):
        s += c(x, y, 66, col, 0, 'opacity=".28"') + c(x, y, 42, col, 12) + c(x - 13, y - 14, 11, "#fff", 0, 'opacity=".85"')
    # The Red Fox, face on: ears, cheeks, pale mask, ember mark on the brow.
    s += '<g transform="translate(0 226)">'
    s += both(p("M300 430 C268 320 268 230 306 170 C390 214 450 280 474 356 Z", "#E8622A", 22) + p("M326 380 C310 312 312 262 326 232 C372 264 404 304 420 346 Z", "#5A2320"))
    face = "M512 300 C640 300 742 352 772 448 L838 520 L776 536 L806 606 L730 604 C684 676 600 742 512 754 C424 742 340 676 294 604 L218 606 L248 536 L186 520 L252 448 C282 352 384 300 512 300 Z"
    shade = p("M180 400 L300 400 C300 560 400 700 512 760 L180 780 Z", "#C94A20") + flip(p("M180 400 L300 400 C300 560 400 700 512 760 L180 780 Z", "#C94A20"))
    shade += both(p("M512 560 C470 500 400 494 330 530 C300 548 262 560 200 560 L300 800 L512 800 Z", "#FFF0D8") + p("M512 700 C440 700 360 660 300 590 L240 800 L512 800 Z", "#F2D3AE"))
    shade += p("M420 300 C450 330 574 330 604 300 Z", "#F98B45")
    s += clipped("face", face, "#F0702F", shade)
    s += p("M512 322 C560 380 560 420 512 482 C464 420 464 380 512 322 Z", "#FFC94A") + p("M512 372 C534 402 534 424 512 454 C490 424 490 402 512 372 Z", "#FFF3BE")
    s += both(p("M330 500 C362 454 424 456 456 512 C420 536 366 538 330 500 Z", INK) + c(400, 500, 25, "#46D6C8") + c(400, 500, 12, "#12302E") + c(408, 490, 8, "#fff"))
    s += p("M470 612 C486 594 538 594 554 612 C550 640 528 652 512 654 C496 652 474 640 470 612 Z", INK) + c(498, 614, 7, "#fff", 0, 'opacity=".6"')
    s += p("M512 652 L512 674 M452 672 C474 696 500 694 512 674 C524 694 550 696 572 672", "none", 13) + "</g>"
    # The title as in the Main Menu: thick dark outline, two-tone gold. On top: the biome circle covers the bottom right.
    t = 'x="512" y="258" text-anchor="middle" textLength="880" lengthAdjust="spacingAndGlyphs" font-family="Segoe UI Black" font-weight="900" font-size="236"'
    s += (f'<defs><linearGradient id="gold" x1="0" y1="0" x2="0" y2="1"><stop offset=".56" stop-color="#FFE896"/><stop offset=".56" stop-color="#FFC448"/></linearGradient></defs>'
          f'<text {t} transform="translate(0 16)" fill="#0B0A08" stroke="#0B0A08" stroke-width="46" stroke-linejoin="round" opacity=".55">ELYMON</text>'
          f'<text {t} fill="#28180A" stroke="#28180A" stroke-width="46" stroke-linejoin="round">ELYMON</text><text {t} fill="url(#gold)">ELYMON</text>')
    return s


def verdant():
    s = sky("#C9EE8A", "#3E8F45") + c(512, 1230, 520, "#2F7236", 0) + c(512, 1260, 500, "#3F8D3F")
    s += clipped("trunk", "M446 560 C460 680 448 760 392 846 L632 846 C576 760 564 680 578 560 Z", "#8A5630", p("M380 560 L490 560 C500 700 480 780 440 860 L380 860 Z", "#64391F"))
    leaf = "M512 150 C610 130 690 186 706 262 C800 276 852 356 822 440 C850 536 776 616 680 604 C632 664 556 666 512 630 C468 666 392 664 344 604 C248 616 174 536 202 440 C172 356 224 276 318 262 C334 186 414 130 512 150 Z"
    s += clipped("leaf", leaf, "#4FA63F", c(420, 330, 400, "#6CC24C") + c(380, 290, 210, "#8FDC62") + c(350, 250, 66, "#C2F28F"))
    for x, y in ((360, 470), (640, 380), (560, 540), (470, 300)):
        s += c(x, y, 40, "#E0403A", 13) + c(x - 12, y - 13, 10, "#FFC4B4")
    return s


def tundra():
    s = sky("#D8F4FF", "#3C78B8") + c(512, 1240, 520, "#EAF8FF")
    peak = "M512 170 L640 372 L700 340 L880 800 L144 800 L330 400 L404 446 Z"
    shade = p("M512 150 L560 430 L500 560 L590 820 L900 820 L700 320 Z", "#4A86C4")
    shade += p("M512 130 L660 390 L596 376 L566 470 L512 396 L452 500 L420 420 L370 480 L320 380 Z", "#F6FCFF") + p("M640 372 L700 320 L786 560 L724 500 L690 560 Z", "#D6EEFC")
    s += clipped("peak", peak, "#7DB6E4", shade)
    tree = "M260 560 L340 690 L306 690 L376 800 L144 800 L214 690 L180 690 Z"
    s += '<g transform="translate(-46 0)">' + clipped("pine", tree, "#2F7F86", p("M260 560 L300 690 L280 800 L400 800 L340 640 Z", "#1F5D6B") + p("M260 540 L306 636 L262 612 L216 640 Z", "#F6FCFF"), 18) + "</g>"
    s += '<g transform="translate(46 0)">' + flip(clipped("pine2", tree, "#2F7F86", p("M260 560 L300 690 L280 800 L400 800 L340 640 Z", "#1F5D6B") + p("M260 540 L306 636 L262 612 L216 640 Z", "#F6FCFF"), 18)) + "</g>"
    s += clipped("snow", "M60 850 C200 760 340 790 512 780 C700 770 840 770 964 850 L964 1100 L60 1100 Z", "#F6FCFF", p("M60 930 C300 860 700 870 964 930 L964 1100 L60 1100 Z", "#CDE8F7"))
    for x, y, r in ((260, 270, 20), (770, 230, 24), (190, 420, 14), (850, 420, 16), (400, 210, 13), (640, 180, 13)):
        s += c(x, y, r, "#fff")
    return s


def shadow():
    s = sky("#6A3C9C", "#150D28") + both(p("M0 0 L170 0 C120 260 190 520 90 1024 L0 1024 Z", "#1B1033"))
    s += c(512, 420, 370, "#B26BFF", 0, 'opacity=".18"') + c(512, 1240, 500, "#22143C")
    s += clipped("stem", "M440 480 C456 640 440 740 400 830 C470 862 554 862 624 830 C584 740 568 640 584 480 Z", "#E6D4F2", p("M390 480 L490 480 C500 650 490 760 450 870 L380 870 Z", "#AF92CE"))
    s += clipped("gill", "M232 500 C330 596 694 596 792 500 C700 450 324 450 232 500 Z", "#F1B8FF", "".join(p(f"M512 440 L{x} 610", "none", 0, 'stroke="#A85BD0" stroke-width="10"') for x in range(240, 800, 56)), 20)
    cap = "M212 500 C196 306 342 160 512 160 C682 160 828 306 812 500 C700 440 324 440 212 500 Z"
    s += clipped("cap", cap, "#7A34C4", p("M212 500 C200 300 330 160 512 160 C380 240 330 340 330 520 Z", "#A65CF0") + p("M812 500 C826 380 780 280 700 210 C752 320 740 420 690 520 Z", "#542091"))
    for x, y, r in ((420, 300, 46), (590, 250, 34), (650, 388, 44), (510, 400, 26), (316, 416, 26)):
        s += c(x, y, r + 14, "#7DFFE3", 0, 'opacity=".3"') + c(x, y, r, "#7DFFE3") + c(x - r * .25, y - r * .25, r * .4, "#E9FFFA")
    small = clipped("ms", "M262 760 L254 846 L318 846 L310 760 Z", "#D9C3EA", "", 14) + clipped("mc", "M200 764 C202 680 246 650 286 650 C326 650 370 680 372 764 C320 740 252 740 200 764 Z", "#36B8A6", c(262, 690, 34, "#7DFFE3"), 16)
    s += small + flip(small)
    for x, y in ((190, 260), (850, 230), (240, 580), (806, 590), (512, 92)):
        s += c(x, y, 24, "#D8FF7A", 0, 'opacity=".3"') + c(x, y, 11, "#F2FFB8")
    return s


def dunes():
    s = sky("#FFE9A0", "#EE9136", 35) + c(512, 380, 300, "#FFF6CE", 0, 'opacity=".55"') + c(512, 380, 236, "#FFF3B8")
    s += p("M-20 690 C200 540 380 640 560 700 C740 600 900 580 1044 680 L1044 1044 L-20 1044 Z", "#E0913C")
    body = "M430 850 L430 700 C330 706 262 660 262 570 L262 470 C262 408 354 408 354 470 L354 556 C354 592 384 606 430 602 L430 300 C430 186 594 186 594 300 L594 526 C640 530 670 514 670 478 L670 400 C670 338 762 338 762 400 L762 490 C762 580 694 630 594 624 L594 850 Z"
    ribs = p("M240 380 L300 380 L300 600 L440 720 L470 880 L380 880 Z", "#2F7A48") + p("M420 160 L476 160 L476 880 L420 880 Z", "#2F7A48")
    ribs += "".join(p(d, "none", 0, 'stroke="#8FDB7A" stroke-width="13" stroke-linecap="round"') for d in ("M530 260 L530 800", "M716 400 L716 490", "M316 470 L316 580"))
    s += clipped("cactus", body, "#4FA85A", ribs)
    for x, y in ((512, 206), (716, 346)):
        s += "".join(c(x + dx, y + dy, 26, "#FF6F91", 9) for dx, dy in ((-32, 4), (32, 4), (0, -26))) + c(x, y + 2, 17, "#FFE27A", 8)
    s += clipped("dune", "M-40 860 C180 740 380 800 560 850 C740 780 900 760 1064 830 L1064 1064 L-40 1064 Z", "#F6BE62", p("M-40 960 C240 850 440 900 620 960 C800 890 940 890 1064 930 L1064 1064 L-40 1064 Z", "#E39C44"))
    return s


def coast():
    s = sky("#FFF4C4", "#58C4E6", 34) + c(856, 330, 84, "#FFD24A") + c(856, 330, 122, "#FFE27A", 0, 'opacity=".35"')
    wave = "M-60 1090 L-60 760 C80 720 130 560 190 420 C270 236 470 150 640 226 C780 290 826 420 770 520 C736 424 640 384 566 430 C470 492 510 660 660 716 C800 766 920 730 1084 690 L1084 1090 Z"
    shade = p("M-60 1090 L-60 860 C130 820 200 660 268 500 C330 360 420 310 520 316 C400 380 360 520 420 660 C490 810 760 860 1084 800 L1084 1090 Z", "#1F7FCB")
    shade += p("M-60 1090 L-60 960 C200 920 400 900 560 930 C760 960 920 930 1084 900 L1084 1090 Z", "#155FA6")
    shade += "".join(p(d, "none", 0, 'stroke="#9FEAF6" stroke-width="20" stroke-linecap="round"') for d in ("M230 520 C276 390 360 300 470 280", "M300 680 C290 570 320 460 380 392", "M540 760 C640 810 760 820 880 800"))
    s += clipped("wave", wave, "#37B2E2", shade)
    foam = "M200 400 C176 330 236 264 292 270 C300 196 392 160 444 196 C486 134 590 134 628 190 C704 170 784 230 782 300 C846 330 868 420 826 466 C846 520 800 574 758 546 C722 560 690 520 706 484 C690 436 650 452 632 418 C596 432 556 404 562 366 C520 372 486 340 498 306 C440 330 392 306 376 330 C330 330 300 420 250 440 Z"
    s += clipped("foam", foam, "#FFFFFF", p("M560 366 C600 400 660 410 720 480 C760 520 800 500 840 440 L860 600 L600 560 Z", "#C8EEF8"))
    for x, y, r in ((880, 560, 26), (616, 560, 20), (906, 440, 16), (150, 300, 20), (680, 610, 14)):
        s += c(x, y, r, "#fff", 9)
    return s


def inferno():
    s = sky("#FF9A3C", "#3A0E14", 34)
    s += c(512, 240, 250, "#FFD24A", 0, 'opacity=".35"')
    for x, y, r in ((330, 200, 96), (700, 190, 104), (430, 130, 84), (590, 120, 90)):
        s += c(x, y, r, "#4A2230") + c(x - 16, y - 18, r * .7, "#6B3340")
    s += p("M420 420 C400 330 440 290 450 220 C480 260 490 270 500 170 C540 230 550 270 572 230 C590 300 624 330 604 420 Z", "#FF6A22", 20) + p("M462 420 C450 360 484 340 500 284 C530 340 572 360 562 420 Z", "#FFD95A")
    cone = "M392 390 C440 420 584 420 632 390 C680 560 790 720 930 860 L94 860 C234 720 344 560 392 390 Z"
    shade = p("M632 380 C600 560 660 740 700 880 L960 880 L640 380 Z", "#3A1C26") + p("M392 380 C360 540 280 700 160 880 L60 880 L380 380 Z", "#8A4A48")
    lava = "M380 380 L640 380 C650 480 600 520 616 600 C640 690 720 740 700 880 L590 880 C600 780 530 740 530 650 C500 700 520 760 470 800 C440 830 450 850 440 880 L330 880 C330 780 420 740 430 640 C440 540 380 480 380 380 Z"
    shade += p(lava, "#F2481E") + p("M430 380 L590 380 C590 480 552 520 566 610 C584 700 650 760 646 880 L620 880 C620 780 550 730 536 620 C500 640 500 730 430 790 C400 820 394 850 390 880 L372 880 C374 790 462 740 474 640 C480 540 430 480 430 380 Z", "#FFC53D")
    s += clipped("cone", cone, "#5E2E38", shade)
    s += p("M-20 850 C200 800 320 870 512 850 C700 830 840 800 1044 850 L1044 1044 L-20 1044 Z", "#2A1219", 22) + p("M140 940 C300 900 420 960 560 930 C700 900 800 950 900 930", "none", 0, 'stroke="#FF7A2A" stroke-width="20" stroke-linecap="round"')
    for x, y, r in ((250, 430, 17), (800, 420, 20), (196, 580, 12), (850, 590, 13), (330, 340, 13), (706, 350, 14)):
        s += c(x, y, r * 2, "#FF9A3C", 0, 'opacity=".35"') + c(x, y, r, "#FFE27A")
    return s


ART = {"elymon_logo": logo, "biome_verdant_forest": verdant, "biome_frozen_tundra": tundra, "biome_shadow_woods": shadow,
       "biome_golden_dunes": dunes, "biome_azure_coast": coast, "biome_inferno_highlands": inferno}


def shoot(html, png, w, h, tmp, *flags):
    page = pathlib.Path(tmp) / "page.html"
    page.write_text(f"<!doctype html><meta charset=utf-8><style>body{{margin:0;overflow:hidden}}svg{{display:block}}</style>{html}", encoding="utf-8")
    subprocess.run([EDGE, "--headless", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1", f"--user-data-dir={tmp}/edge",
                    f"--window-size={w},{h}", f"--screenshot={png}", *flags, page.as_uri()], check=True, capture_output=True, timeout=40)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        for key, draw in ART.items():
            shoot(f'<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">{draw()}</svg>', OUT / f"{key}.png", 1024, 1024, tmp)
            print(key)
        # Preview only: large, then as Discord shows them (logo with the biome in a small circle).
        cells = "".join(f'<img src="{(OUT / (k + ".png")).as_uri()}" width=380 height=380 style="margin:6px;border-radius:{"16px" if k == "elymon_logo" else "50%"}">' for k in ART)
        small = "".join(f'<span style="position:relative;display:inline-block;margin:14px"><img src="{(OUT / "elymon_logo.png").as_uri()}" width=80 style="border-radius:8px">'
                        f'<img src="{(OUT / (k + ".png")).as_uri()}" width=28 style="position:absolute;right:-8px;bottom:-4px;border-radius:50%;border:3px solid #232428"></span>' for k in list(ART)[1:])
        prev = OUT.parent.parent / "outputs" / "discord" / "art_preview.png"
        prev.parent.mkdir(parents=True, exist_ok=True)
        shoot(f'<div style="background:#232428;height:940px">{cells}<br>{small}</div>', prev, 1580, 940, tmp)
