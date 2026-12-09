"""Skill icon plates of the Mythical Magma element (2026-12-09): the fire plates recoloured to obsidian
with a molten-red heart, so lava art reads on them. Writes assets/svg/icons/plates/magma_<kind>.svg.

Run:  python tools/gen_magma_plates.py </dev/null
"""
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "icons", "plates")
REMAP = {
    "#6E1E12": "#24161A",  # backdrop: obsidian
    "#7E2616": "#2E1A1C",
    "#8E2E19": "#3C1E1C",
    "#9C371D": "#5A2216",  # molten heart behind the subject
    "#3A0C06": "#0E0606",  # cel shadow
    "#B24A2A": "#7A3A2E",  # lit rim
    "#A8401E": "#D0521E",  # embers
    "#8E3018": "#A8401E",
}

for kind in ("square", "round", "basic"):
    with open(os.path.join(ROOT, f"fire_{kind}.svg"), encoding="utf-8") as f:
        s = f.read()
    for a, b in REMAP.items():
        s = s.replace(a, b)
    s = s.replace("Fire,", "Magma (Mythical),").replace("Deep ember backdrop", "Obsidian backdrop with a molten heart")
    with open(os.path.join(ROOT, f"magma_{kind}.svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(s)
print("magma plates written")
