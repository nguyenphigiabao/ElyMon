"""Layered sandstone, amber and succulent rigs for the Golden Dunes encounters."""
from pathlib import Path
from math import sin, cos, tau

ROOT = Path(__file__).resolve().parents[1] / "assets/svg/bosses"
INK = "#49302D"
GOLD = "#FFC65A"


def path(d, color, stroke=INK, width=3):
    return f'<path d="{d}" fill="{color}" stroke="{stroke}" stroke-width="{width}" stroke-linejoin="round" stroke-linecap="round"/>'


def line(d, color, width=3):
    return path(d, "none", color, width)


def eye(x, y, r, color):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}"/>'


def save(folder, name, box, shapes, pivot="0 0"):
    out = ROOT / folder / (name + ".svg")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{box}" data-units="4" data-pivot="{pivot}">\n'
                   + "\n".join(shapes) + '\n</svg>\n', encoding="utf-8")


def gem(x, y, r, green=False):
    colors = ("#21594C", "#4BA782", "#B4E8A4") if green else ("#AD5128", "#FFAD3A", "#FFF0A5")
    def facet(points, color, border):
        d = "M" + " L".join(f"{x+a*r:.2f},{y+b*r:.2f}" for a, b in points) + " Z"
        return path(d, color, INK if border else "none", 3)
    return [facet([(0,-1),(.75,-.25),(.68,.55),(0,1),(-.7,.45),(-.76,-.28)],colors[0],True),
            facet([(0,-.92),(.69,-.24),(0,.29),(-.69,-.27)],colors[1],False),
            facet([(0,-.92),(.04,-.19),(-.29,.03),(-.69,-.27)],colors[2],False),
            line(f"M{x},{y+.29*r} l0,{.58*r}",colors[1],2)]


SC = "sandscar_scorpion"
CO = "thorn_colossus"
FX = "dunes"
body = [path("M-98,-15 Q-99,-50 -56,-59 L-8,-67 Q22,-67 42,-54 L78,-42 Q103,-26 102,0 Q103,27 77,43 L40,53 Q8,72 -47,61 Q-90,55 -98,15 Z","#875038",width=5)]
for x, h in [(-81,42),(-53,54),(-22,60),(12,57)]:
    body += [path(f"M{x},-{h} q22,-10 40,5 l-7,20 q17,29 1,{2*h-41} l7,17 q-20,13 -40,3 l7,-19 q11,-28 0,-{2*h-43} Z","#D89A55"),
             line(f"M{x+3},-{h-2} q15,-6 29,1 l-5,13","#F8CC84",4),
             line(f"M{x+3},{h-6} l16,-6 8,2","#9A5D39",4)]
body += [path("M33,-40 Q53,-54 77,-40 L100,-28 L106,-13 L95,0 L106,14 L99,29 L72,44 Q45,50 32,39 L47,19 L42,0 L48,-18 Z","#DCAB6A"),
         line("M42,-28 L60,-20 L75,-23 M49,29 L66,21 L75,24","#925634")]
for sign in (-1,1):
    body += [eye(83,sign*22,9,INK),eye(84,sign*22,5,"#FF812E"),eye(86,sign*22-2,2,"#FFF5B0")]
for x in (-66, -36, -4):
    body += [path(f"M{x-8},-24 l8,-8 10,3 -7,4 -1,11 -6,5 2,-10 Z","#9A603C","none"),
             line(f"M{x-7},21 l7,4 4,-4 7,1","#EDBB77",2),
             *gem(x+4,0,8)]
save(SC,"body","-108 -75 224 150",body)
save(SC,"leg","-12 -10 103 78",[
    path("M-6,-2 Q7,-10 18,1 L45,24 L70,15 L85,25 L65,32 L48,59 L38,62 L46,37 L20,22 L-5,12 Z","#AE774D"),
    path("M7,2 L20,5 L48,24 L44,32 L19,17 Z","#E6B87E","none"),
    line("M49,31 L64,22 M43,51 L51,37","#765045",3)])
save(SC,"claw","-24 -54 154 108",[
    path("M-18,-7 Q-11,-22 14,-21 Q25,-45 61,-46 Q91,-51 114,-31 Q99,-32 84,-21 L69,-9 L54,-8 L64,4 L82,8 L116,-7 Q108,22 83,34 Q52,51 26,35 L9,20 Q-9,21 -18,9 Z","#BA743F",width=5),
    path("M3,-12 L18,-13 Q35,-39 61,-38 L94,-35 L76,-24 L53,-19 L42,-7 L20,1 Z","#E7AF67","none"),
    path("M24,12 Q42,19 59,13 L82,17 L100,8 Q81,32 53,34 L37,30 Z","#DEA05A","none"),
    line("M26,-18 L47,-28 L56,-25 M33,8 L47,1 L55,5","#865136"),
    line("M27,-23 Q44,-37 65,-35","#FBE0A2",4)])
save(SC,"tail","-115 -115 146 156",[
    path("M20,29 Q-38,34 -77,11 Q-103,-7 -101,-44 Q-96,-83 -63,-91 L-37,-86 L-22,-67 L-45,-55 Q-60,-64 -69,-49 Q-77,-32 -58,-20 Q-35,-6 13,-9 Z","#85503B",width=5),
    *[path(d,"#D89951") for d in ["M-15,-9 L8,-10 L19,25 L-13,24 L-25,11 Z","M-46,-17 L-25,-11 L-22,19 L-52,13 L-60,0 Z","M-67,-38 L-57,-23 L-65,0 L-83,-12 L-88,-30 Z","M-79,-66 L-66,-61 L-66,-44 L-93,-38 L-91,-54 Z","M-60,-86 L-43,-81 L-48,-65 L-68,-62 L-79,-73 Z"]],
    path("M-46,-85 Q-20,-94 -6,-71 L2,-43 L-17,-56 L-34,-56 L-48,-65 Z","#F89532",width=4),
    path("M-39,-80 L-20,-81 L-9,-66 L-24,-70 L-33,-60 Z","#FFE78E","none"),
    path("M-39,-80 L-27,-85 L-16,-75 L-13,-64 L-24,-68 L-31,-63 Z","#FFCA52","none"),
    line("M-35,-78 L-27,-81 L-20,-76","#FFF6C0",3),
    line("M-69,-77 L-61,-81 M-84,-56 L-80,-62 M-50,-9 L-38,-5","#FCE0A0",3)])
# A low, directional dune with a slip face, wake ridges and wind-cut streaks.
save(FX,"sand_wake","-135 -61 265 128",[
    path("M-126,17 Q-85,3 -71,-11 Q-38,-45 -5,-26 Q30,-59 70,-34 Q92,-25 112,-3 L124,7 Q97,8 80,24 Q46,49 11,36 Q-30,50 -58,34 Q-82,21 -126,26 Z","#B98953",width=3),
    path("M-118,18 Q-78,6 -62,-11 Q-30,-34 -7,-22 Q25,-51 65,-32 Q79,-23 87,-13 Q48,-26 21,-7 Q-7,-2 -26,-8 Q-62,-3 -78,11 Z","#EAC384","none"),
    path("M-83,23 Q-41,4 -15,9 Q10,16 40,-6 Q63,-19 102,-8 Q77,-7 49,11 Q18,30 -4,22 Q-34,17 -56,24 Z","#D8A86B","none"),
    line("M-96,14 Q-71,6 -58,-6 M-5,-23 Q29,-48 61,-31","#FFE2A7",3),
    line("M30,32 Q55,34 83,12 M-41,30 Q-29,33 -19,32","#956F4A",2)])
# Colossus rig is drawn upright. The arms pivot at the shoulders.
save(CO,"body","-114 -117 228 232",[
    path("M-101,-68 L-69,-91 L-42,-87 L-24,-104 L24,-106 L43,-87 L80,-92 L103,-65 L93,-23 L80,-9 L76,25 L52,46 L41,83 L15,97 L-23,96 L-53,76 L-57,48 L-82,31 L-90,0 L-104,-20 Z","#936746",width=5),
    path("M-94,-61 L-66,-80 L-38,-74 L-24,-51 L-37,-20 L-69,-9 L-85,-23 Z","#EAC28A"),
    path("M94,-61 L66,-80 L38,-74 L24,-51 L37,-20 L69,-9 L85,-23 Z","#D9AB70"),
    path("M-76,-1 L-40,-16 L-20,-3 L-34,24 L-57,34 L-72,23 Z M76,-1 L40,-16 L20,-3 L34,24 L57,34 L72,23 Z","#C28E5F"),
    path("M-50,46 L-22,35 L0,42 L22,35 L48,46 L35,75 L7,86 L-25,78 Z","#DCAB70"),
    line("M-79,-50 L-62,-58 L-53,-47 L-65,-37 L-53,-31 M78,-50 L61,-58 L52,-47 L64,-37 L52,-31",GOLD,4),
    path("M0,-63 L39,-30 L32,3 L0,39 L-32,6 L-40,-30 Z","#655344",width=5),
    path("M0,-55 L30,-28 L23,1 L0,29 L-24,3 L-30,-28 Z","#B48241"),
    path("M-92,-57 L-67,-76 L-44,-72 L-56,-65 L-72,-66 Z M41,-72 L77,-84 L93,-67 L74,-72 Z","#F9D9A0","none"),
    path("M-71,-12 L-41,-24 L-35,-19 L-45,-12 L-63,-6 Z M86,-22 L69,-9 L42,-18 L55,-20 L71,-16 Z","#A97650","none"),
    line("M-88,-56 L-82,-42 L-84,-35 M-83,-43 L-75,-40 M68,-78 L64,-70 L68,-65 M-63,13 L-49,9 L-47,4 M58,17 L65,11","#AC7D52",2),
    path("M-43,48 L-24,40 L1,49 L27,40 L41,48 L17,55 L0,61 L-20,53 Z","#F2C992","none"),
    line("M-33,52 L-17,58 L-9,52 M13,66 L25,55 L35,57","#835A41",3)])
save(CO,"core","-36 -49 72 90",gem(0,-6,34)+[line("M-10,-13 L0,-23 L11,-13 L0,0 Z","#FFF3B4",3)])
save(CO,"mask","-63 -54 126 108",[
    path("M-53,-28 L-32,-45 L-1,-37 L28,-46 L52,-29 L46,0 L29,27 L4,42 L-23,31 L-44,8 Z","#CD995F",width=5),
    path("M-49,-26 L-31,-39 L0,-31 L29,-40 L45,-27 L27,-15 L1,-7 L-28,-16 Z","#F0CD8F","none"),
    path("M-37,-9 L-6,-1 L0,9 L8,-1 L37,-10 L26,7 L7,13 L0,23 L-9,12 L-27,8 Z","#394A41"),
    line("M-29,-4 L-10,3 M11,3 L30,-5","#FFE27E",4),
    path("M-14,19 L0,26 L15,17 L10,31 L0,37 L-9,31 Z","#AD754C","none"),
    path("M-47,-25 L-31,-39 L-4,-33 L-18,-28 L-31,-31 Z M8,-32 L28,-39 L44,-27 L29,-30 Z","#FFE3A6","none"),
    line("M-39,2 L-32,14 L-23,15 M32,10 L23,17 M-20,-23 L-14,-20 M19,-24 L15,-22","#9F7048",2),
    *gem(0,-24,10,True)])
save(CO,"arm","-56 -35 116 185",[
    path("M-29,-23 L10,-28 L37,-9 L38,21 L28,42 L42,58 L49,100 L33,127 L6,141 L-29,128 L-45,112 L-47,78 L-33,51 L-40,24 L-47,2 Z","#966747",width=5),
    path("M-36,-4 L-23,-19 L8,-21 L26,-9 L16,15 L-17,25 L-35,17 Z","#E2B37B"),
    path("M-30,31 L10,22 L26,29 L20,44 L-18,57 L-31,48 Z","#B68051"),
    path("M-40,76 L-21,58 L17,48 L35,65 L26,85 L-8,97 L-35,90 Z","#E8BB7F"),
    path("M-38,96 L-13,104 L-8,126 L-25,121 L-39,110 Z M-8,102 L11,96 L19,119 L1,131 Z M15,95 L36,83 L40,100 L25,118 Z","#C6905B"),
    path("M-36,-4 L-22,-18 L8,-19 L-3,-12 L-19,-12 Z M-36,75 L-20,60 L16,52 L8,59 L-13,66 Z","#F9D59B","none"),
    path("M-24,29 L-13,24 L-5,32 L17,22 L12,31 L-5,41 L-18,40 Z","#547A59","none"),
    path("M-25,46 L-14,42 L-5,43 L17,31 L18,36 L-3,49 L-16,47 Z","#91A575","none"),
    path("M-31,-5 L-16,-15 L-8,-5 L-14,7 L-28,11 Z","#446F5C",width=2),
    path("M-28,-4 L-17,-12 L-13,-5 L-20,3 Z","#8BC0A3","none"),
    line("M5,-17 L2,-9 L7,-4 L4,2 M33,71 L22,78 L19,85 M-29,103 L-24,107 M7,110 L11,116","#AC764D",2),
    line("M-27,75 L-17,66 L-4,69 L-13,78 L-1,82 L13,71",GOLD,4)])
save(CO,"foot","-51 -29 103 79",[
    path("M-40,-15 L-11,-25 L20,-20 L39,-5 L45,23 L30,36 L-18,43 L-43,29 Z","#99704F",width=5),
    path("M-35,-9 L-11,-18 L15,-14 L29,-5 L16,12 L-17,18 L-33,10 Z","#D9AA76"),
    line("M-24,32 L-26,20 M-4,35 L-7,22 M18,31 L13,20","#77543E",4)])
cactus=[path("M-16,31 L-18,4 Q-42,3 -42,-20 L-42,-36 Q-38,-47 -30,-37 L-28,-18 Q-26,-11 -17,-11 L-17,-51 Q-15,-72 -3,-75 Q12,-72 13,-53 L13,-27 Q24,-26 25,-39 L25,-54 Q29,-66 38,-57 L39,-38 Q37,-12 13,-8 L16,29 L3,39 Z","#528966",width=4),
        line("M-4,29 L-6,-45 Q-6,-62 -2,-67","#A7C387",4),line("M5,25 L5,-49 M-35,-35 L-32,-17","#346955",3)]
for x,y in [(-13,-42),(10,-36),(-13,10),(9,4),(30,-43),(-34,-26),(-2,-58)]:
    cactus += [path(f"M{x-2},{y+2} l-5,-10 9,6 Z","#F9D69C","none")]
save(CO,"cactus","-49 -82 99 127",cactus)
save(FX,"shrine","-131 -116 262 232",[
    path("M-113,13 L-67,-53 L13,-81 L94,-36 L114,19 L68,67 L-15,83 L-90,58 Z","#997451",width=5),
    path("M-108,1 L-66,-59 L12,-85 L90,-44 L108,6 L65,54 L-14,69 L-87,44 Z","#E0BA84",width=4),
    path("M-70,0 L-39,-35 L8,-51 L62,-28 L77,6 L44,36 L-8,46 L-55,28 Z","#956D4B"),
    *[line(f"M{cos(i*tau/8)*81:.1f},{sin(i*tau/8)*55:.1f} l5,-6 7,1 -3,6",GOLD,3) for i in range(8)],
    *gem(0,-5,34)])
save(FX,"sunscar_relic","-66 -66 132 132",[
    path("M0,-57 L11,-40 L32,-45 L34,-26 L53,-19 L44,-2 L55,15 L36,23 L29,44 L9,39 L-4,55 L-17,38 L-39,39 L-39,18 L-55,7 L-42,-9 L-48,-27 L-27,-30 L-20,-50 L-5,-43 Z","#C68742",width=5),
    eye(0,0,33,INK),eye(0,0,27,"#DFB868"),*gem(0,0,23)])
save(FX,"sub_boss_core","-60 -60 120 120",[
    path("M-44,-8 L-31,-38 L0,-48 L34,-33 L47,-3 L30,35 L0,49 L-33,32 Z","#83583D",width=5),
    path("M-34,-11 L-24,-29 L-4,-37 L-19,-13 L-11,19 L-28,9 Z","#CC9C67","none"),*gem(4,-1,29)])
# ---- Animation / VFX round (Golden Dunes polish) ----
# A sandstone slab heaved out of the ground by Ancient Quake (upright, pivot at its foot).
save(FX,"slab","-62 -96 124 150",[
    '<ellipse cx="0" cy="38" rx="52" ry="14" fill="#5C3B27" opacity="0.4"/>',
    path("M-40,40 L-35,-24 L-12,-66 L20,-58 L38,-14 L36,40 Q0,50 -40,40 Z","#B98656",width=5),
    path("M-35,-24 L-12,-66 L-4,-24 L-14,38 L-38,36 Z","#E9C28A","none"),
    path("M20,-58 L38,-14 L36,38 L14,42 L10,-20 Z","#94633F","none"),
    path("M-12,-66 L20,-58 L10,-20 L-4,-24 Z","#F7DCA4","none"),
    line("M-4,-24 L-14,38 M10,-20 L14,42","#7E5536",3),
    line("M-22,-6 L-12,8 L-18,20 M22,0 L26,14","#6B4430",2),
    path("M-48,40 Q-30,26 -8,36 Q14,28 34,34 Q46,38 48,44 Q0,56 -48,44 Z","#E2B776","none"),
    line("M-40,40 Q0,52 40,40",INK,4)], pivot="0 40")
# An amber crystal pushed up by the Amber Pulse / Awakening rings (upright, pivot at its foot).
save(FX,"amber_shard","-46 -104 92 150",[
    '<ellipse cx="0" cy="34" rx="36" ry="11" fill="#5C3B27" opacity="0.4"/>',
    path("M-22,36 L-26,-18 L-4,-92 L18,-30 L24,36 Z","#B35A22",width=5),
    path("M-26,-18 L-4,-92 L-6,-12 L-12,34 L-22,36 Z","#FFB13E","none"),
    path("M-4,-92 L18,-30 L24,36 L4,36 L-6,-12 Z","#D97A2A","none"),
    path("M-16,-30 L-6,-80 L-8,-22 Z","#FFF0A5","none"),
    line("M-6,-12 L4,36",INK,2),
    path("M-34,36 Q-14,26 0,32 Q16,26 32,34 Q0,46 -34,40 Z","#E2B776","none")], pivot="0 34")
# A ground crack with an amber seam (flat decal, centred).
crack = "M-96,4 L-62,-6 L-40,8 L-12,-4 L14,10 L40,-2 L66,10 L96,0"
save(FX,"crack","-104 -34 208 68",[
    line(crack,"#4A2C1E",11),
    line("M-40,8 L-46,26 M14,10 L8,-22 L18,-30 M66,10 L72,26",  "#4A2C1E",7),
    line(crack,"#FF9A3A",4),
    line("M-62,-6 L-40,8 L-12,-4","#FFE08A",2)])
# A thorny cactus shoot stabbing up (Thorn Bloom), pivot at its foot.
spine=[ '<ellipse cx="0" cy="34" rx="30" ry="10" fill="#5C3B27" opacity="0.4"/>',
        path("M-14,36 L-12,-40 Q-6,-86 0,-96 Q8,-84 12,-40 L14,36 Z","#4F8A62",width=4),
        line("M-4,30 L-4,-64","#A9CC8C",4), line("M6,30 L6,-52","#2F6650",3)]
for x,y,s in [(-12,-50,-1),(12,-30,1),(-13,-10,-1),(13,12,1),(-12,22,-1),(10,-66,1)]:
    spine += [path(f"M{x},{y} l{s*14},-6 l{-s*12},10 Z","#F9D69C",INK,2)]
spine += [path("M-30,36 Q-14,26 0,32 Q14,26 30,34 Q0,46 -30,40 Z","#E2B776","none")]
save(FX,"spine","-40 -102 80 150",spine, pivot="0 34")
# Stone shutter over the Colossus core (left half; mirrored for the right). Pivot = the core centre.
save(CO,"shutter","-46 -52 50 96",[
    path("M-2,-46 L-24,-40 L-40,-14 L-40,14 L-24,38 L-2,44 L-8,20 L-4,0 L-10,-20 Z","#8E6444",width=5),
    path("M-6,-40 L-22,-35 L-34,-14 L-24,-12 L-14,-26 Z","#D9AB70","none"),
    path("M-34,10 L-22,32 L-8,38 L-12,18 Z","#6E4A33","none"),
    line("M-30,-2 L-18,-4 L-12,6 M-26,22 L-18,18",GOLD,3)], pivot="0 0")
