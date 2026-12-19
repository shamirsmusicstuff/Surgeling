#!/usr/bin/env python3
"""Generate the Surge Seedling colourway skins from the stock Surge Dark skin.

Usage: python3 scripts/seedling/make_skins.py   (run from the repo root)

Every colourway is a role -> hex table; the script swaps the stock skin's colours
(in skin.xml and in the SVG art) role by role, renames the skin, and writes
resources/data/skins/Seedling-<Name>.surge-skin. Edit PALETTES to add more.
"""
import os, re, shutil, sys

SRC = "resources/data/skins/dark-mode.surge-skin"
OUT = "resources/data/skins"

# stock colour (upper-case hex) -> role
ROLES = {
    "#242424": "bg", "#202020": "bg_dark", "#1F1F1F": "bg_dark", "#131313": "bg_dark",
    "#151515": "bg_dark", "#0F0F0F": "bg_dark", "#050505": "bg_dark", "#3C3C3C": "bg_mid",
    "#2D2D2D": "bg_mid", "#28282A": "bg_mid", "#303030": "bg_mid", "#4F4F4F": "bg_mid",
    "#525252": "bg_mid",
    "#EEEEEE": "light", "#E5E5E5": "light", "#E0E0E0": "light", "#D4D4D4": "light",
    "#B4B4B4": "muted", "#A0A0A0": "muted", "#808080": "muted", "#737373": "muted",
    "#979797": "muted",
    "#FF9000": "accent", "#FF9300": "accent", "#FFBF00": "accent",
    "#399DFF": "accent2", "#2E86FE": "accent2", "#0269F7": "accent2", "#2471DB": "accent2",
    "#005CB6": "accent2_dark", "#0B58A6": "accent2_dark",
    "#043367": "accent2_darker", "#001E3C": "accent2_darker",
}

def mix(a, b, t):
    pa = [int(a[i:i + 2], 16) for i in (1, 3, 5)]
    pb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return "#%02X%02X%02X" % tuple(round(x + (y - x) * t) for x, y in zip(pa, pb))

def pal(name, bg, dark, light, muted, accent, accent2, mid=None, a2d=None, a2dd=None):
    mid = mid or mix(bg, light, 0.12)
    a2d = a2d or mix(accent2, bg, 0.45)
    a2dd = a2dd or mix(accent2, bg, 0.75)
    return name, dict(bg=bg, bg_dark=dark, bg_mid=mid, light=light, muted=muted, accent=accent,
                      accent2=accent2, accent2_dark=a2d, accent2_darker=a2dd)

PALETTES = [
    # Indigo / Ember / Moss / Orchid / Mono / Daylight: hexes are approximations
    pal("Indigo", "#1B1A3A", "#121129", "#E8E6FF", "#A9A6D6", "#8F8CFF", "#6C63FF"),
    pal("Ember", "#2A1512", "#1C0D0B", "#FFE9DC", "#D9A58F", "#FF8A3D", "#E0522E"),
    pal("Moss", "#17231A", "#0E1710", "#EAF3E0", "#A6BF98", "#B8D86A", "#7FB069"),
    pal("Orchid", "#2A1A33", "#1A0F22", "#F6E8FF", "#C9A6DC", "#E08FE9", "#B45BD6"),
    pal("Mono", "#242424", "#151515", "#F0F0F0", "#9A9A9A", "#F0F0F0", "#9A9A9A"),
    # coolors.co palette 0c120c-c20114-6d7275-c7d6d5-ecebf3 on a light ground
    pal("Daylight", "#ECEBF3", "#D3DAD9", "#0C120C", "#6D7275", "#C20114", "#6D7275",
        mid="#C7D6D5"),
    # coolors.co 151e3f-030027-f2f3d9-dc9e82-c16e70
    pal("Dusk", "#151E3F", "#030027", "#F2F3D9", "#DC9E82", "#DC9E82", "#C16E70"),
    # coolors.co 363636-242f40-cca43b-e5e5e5-ffffff
    pal("Gilt", "#242F40", "#1A222F", "#E5E5E5", "#A9ADB3", "#CCA43B", "#B38B2A", mid="#363636"),
    # coolors.co 0a0908-49111c-f2f4f3-a9927d-5e503f
    pal("Bark", "#0A0908", "#050404", "#F2F4F3", "#A9927D", "#A9927D", "#C07B5A", mid="#49111C",
        a2d="#5E503F", a2dd="#2A2018"),
]

HEX = re.compile(r"#([0-9A-Fa-f]{6})([0-9A-Fa-f]{2})?(?![0-9A-Fa-f])")

def recolour(text, colours):
    def sub(m):
        h = "#" + m.group(1).upper()
        role = ROLES.get(h)
        if not role:
            return m.group(0)
        return colours[role] + (m.group(2) or "")
    return HEX.sub(sub, text)

def main():
    if not os.path.isdir(SRC):
        sys.exit("run from the repo root (missing %s)" % SRC)
    for name, colours in PALETTES:
        dst = os.path.join(OUT, "Seedling-%s.surge-skin" % name)
        if os.path.isdir(dst):
            shutil.rmtree(dst)
        shutil.copytree(SRC, dst)
        for root, _, files in os.walk(dst):
            for f in files:
                if f.endswith((".xml", ".svg")):
                    p = os.path.join(root, f)
                    t = open(p, encoding="utf-8").read()
                    t = recolour(t, colours)
                    if f == "skin.xml":
                        t = re.sub(r'<surge-skin name="[^"]*" author="[^"]*"',
                                   '<surge-skin name="Seedling %s" author="Surge Seedling (based on Surge Dark by the Surge Synth Team)"' % name,
                                   t, count=1)
                    open(p, "w", encoding="utf-8").write(t)
        print("wrote", dst)

main()
